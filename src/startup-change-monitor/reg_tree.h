// Selects a key in a Registry Editor window that this process started. The key
// is a sequence of tree labels, never an argument of regedit.
namespace regTree {
using taskOpen::Parts;

static bool equal(const std::wstring& a, PCWSTR b) {
    return CompareStringOrdinal(a.data(), static_cast<int>(a.size()), b, -1,
                                TRUE) == CSTR_EQUAL;
}

static Parts parse(const std::wstring& key) {
    if (key.empty() || key.size() > 3072) {
        return {};
    }
    Parts path;
    for (size_t i = 0;;) {
        size_t j = key.find(L'\\', i);
        std::wstring part = key.substr(i, j - i);
        if (part.empty() || part.size() > 255 || path.size() >= 64 ||
            part == L"." || part == L".." ||
            part.find_first_of(L"\"/:") != std::wstring::npos ||
            part.back() == L' ' || part.back() == L'.') {
            return {};
        }
        for (wchar_t c : part) {
            if (c < 32 || (c >= 127 && c < 160) ||
                (c >= 0x2028 && c <= 0x202e) || (c >= 0x2066 && c <= 0x2069) ||
                c == 0x200e || c == 0x200f) {
                return {};
            }
        }
        path.push_back(std::move(part));
        if (j == std::wstring::npos) {
            break;
        }
        i = j + 1;
    }
    if (path.size() < 2) {
        return {};
    }
    if (path.front() == L"HKEY_LOCAL_MACHINE") {
        if (!equal(path[1], L"SOFTWARE") && !equal(path[1], L"SYSTEM")) {
            return {};
        }
    } else if (path.front() == L"HKEY_USERS") {
        if (path.size() < 3 || !equal(path[2], L"SOFTWARE") ||
            path[1].find(L"S-1-") != 0 ||
            path[1].find_first_not_of(L"0123456789-", 4) !=
                std::wstring::npos ||
            path[1].back() == L'-' ||
            path[1].find(L"--") != std::wstring::npos) {
            return {};
        }
    } else {
        return {};
    }
    return path;
}

struct Windows {
    DWORD pid;
    HWND root = nullptr, tree = nullptr;
    bool ambiguous = false;

    static BOOL CALLBACK scan(HWND w, LPARAM param) {
        auto& q = *reinterpret_cast<Windows*>(param);
        DWORD owner = 0;
        if (!GetWindowThreadProcessId(w, &owner) || owner != q.pid ||
            !IsWindowVisible(w) || !IsWindowEnabled(w)) {
            return TRUE;
        }
        WCHAR cls[96]{};
        if (!GetClassNameW(w, cls, ARRAYSIZE(cls))) {
            return TRUE;
        }
        HWND* out = nullptr;
        if (!wcscmp(cls, L"RegEdit_RegEdit") && !GetWindow(w, GW_OWNER)) {
            out = &q.root;
        } else if (q.root && GetAncestor(w, GA_ROOT) == q.root &&
                   !wcscmp(cls, L"SysTreeView32")) {
            out = &q.tree;
        }
        if (out) {
            if (*out) {
                q.ambiguous = true;
            } else {
                *out = w;
            }
        }
        return TRUE;
    }
};

static bool navigate(HANDLE process, DWORD pid, const Parts& path) {
    taskOpen::View v(process, pid, 11000);
    if (path.empty() || !v.live() ||
        FAILED(CoCreateInstance(__uuidof(CUIAutomation8), nullptr,
                                CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&v.ui))) ||
        !v.ui || FAILED(v.ui->put_ConnectionTimeout(350)) ||
        FAILED(v.ui->put_TransactionTimeout(500))) {
        return false;
    }
    do {
        Windows w{pid};
        EnumWindows(Windows::scan, reinterpret_cast<LPARAM>(&w));
        if (!w.root || w.ambiguous) {
            continue;
        }
        EnumChildWindows(w.root, Windows::scan, reinterpret_cast<LPARAM>(&w));
        if (!w.tree || w.ambiguous) {
            continue;
        }
        v.frame = w.root;
        v.tree = w.tree;
        auto item = v.child(v.control(w.tree), UIA_TreeItemControlTypeId);
        if (!item) {
            continue;
        }
        for (const auto& part : path) {
            if (!v.expand(item)) {
                item.Reset();
                break;
            }
            item = v.child(item, UIA_TreeItemControlTypeId, part.c_str(),
                           nullptr, true);
            if (!item) {
                break;
            }
        }
        if (!item) {
            continue;
        }
        auto selected = v.selectItem(item, w.tree);
        return selected && v.again(90) && v.selected(selected);
    } while (v.again(160));
    return false;
}
}  // namespace regTree
#ifndef TASK_VIEW_ONLY
std::wstring selectRegistryKey(const std::wstring& key) {
    auto parts = regTree::parse(key);
    if (parts.empty()) {
        return Tr(Str::InvalidKeyPath);
    }
    WCHAR base[MAX_PATH]{};
    UINT size = GetSystemWindowsDirectoryW(base, ARRAYSIZE(base));
    if (!size || size >= ARRAYSIZE(base)) {
        return Tr(Str::WindowsFolderMissing);
    }
    std::wstring tool = std::wstring(base) + L"\\regedit.exe";
    std::wstring line = L"\"" + tool + L"\" /m";
    STARTUPINFOW startup{sizeof(startup)};
    PROCESS_INFORMATION pi{};
    if (const DWORD error = native::start(tool, line, base, startup, pi)) {
        if (error == ERROR_ELEVATION_REQUIRED) {
#ifdef EXT_TASK_SELECT
            return taskSelector::launch(key, base, true);
#else
            // UI Automation can't reach an elevated window from here.
            return Tr(native::openThroughExplorer(tool, L"/m", base)
                          ? Str::SelectKey
                          : Str::RegistryOpenFailed);
#endif
        }
        return Tr(Str::RegistryOpenFailed);
    }
    CloseHandle(pi.hThread);

    struct Close {
        HANDLE h;

        ~Close() { CloseHandle(h); }
    } close{pi.hProcess};

    if (taskOpen::standard(pi.hProcess) &&
        regTree::navigate(pi.hProcess, pi.dwProcessId, parts)) {
        return {};
    }
    return Tr(Str::SelectKey);
}
#endif
