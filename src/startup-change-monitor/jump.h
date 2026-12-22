// Opens the location of a history entry. The registered program is never run.
namespace jump {
struct Apartment {
    HRESULT hr =
        CoInitializeEx(nullptr,
                       COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

    ~Apartment() {
        if (SUCCEEDED(hr)) {
            CoUninitialize();
        }
    }

    bool usable() const { return SUCCEEDED(hr) || hr == RPC_E_CHANGED_MODE; }
};

bool safeText(const std::wstring& s) {
    if (s.empty() || s.find(L'"') != std::wstring::npos) {
        return false;
    }
    for (auto c : s) {
        if (c < 32 || (c >= 127 && c <= 159) || (c >= 0x2028 && c <= 0x202e) ||
            (c >= 0x2066 && c <= 0x2069) || c == 0x200e || c == 0x200f) {
            return false;
        }
    }
    return true;
}

bool leaf(const std::wstring& name) {
    return safeText(name) && name.size() <= 255 && name != L"." &&
           name != L".." && name.find_first_of(L"\\/:") == std::wstring::npos &&
           name.back() != L' ' && name.back() != L'.';
}

bool prefix(const std::wstring& path, PCWSTR root) {
    int n = int(wcslen(root));
    return path.size() >= size_t(n) &&
           (path.size() == size_t(n) || path[n] == L'\\') &&
           CompareStringOrdinal(path.c_str(), n, root, n, TRUE) == CSTR_EQUAL;
}

// These are display paths for 64-bit Regedit, not paths for reading the
// registry. Probe logical names with the same KEY_WOW64_* flag as the watch.
std::wstring displayKey(const std::wstring& path, bool user, bool wow32) {
    if (!wow32 || !prefix(path, L"SOFTWARE")) {
        return path;
    }
    if (prefix(path, L"SOFTWARE\\Classes\\CLSID")) {
        return std::wstring(L"SOFTWARE\\Classes\\Wow6432Node") +
               path.substr(16);
    }
    if (user || prefix(path, L"SOFTWARE\\Classes") ||
        prefix(path, L"SOFTWARE\\Policies") ||
        prefix(path,
               LR"(SOFTWARE\Microsoft\Windows\CurrentVersion\Policies)")) {
        return path;
    }
    return std::wstring(L"SOFTWARE\\Wow6432Node") + path.substr(8);
}

struct Target {
    std::wstring relative, reason;
};

template <class Present>
Target registryTarget(Kind mode,
                      const std::wstring& path,
                      const std::wstring& name,
                      bool removed,
                      Present present) {
    if ((mode != Kind::Values && mode != Kind::Approval &&
         mode != Kind::Subkeys && mode != Kind::Services) ||
        !safeText(path) || path.size() > 2048 || path.back() == L'\\' ||
        path.find_first_of(L"/:") != std::wstring::npos ||
        path.find(L"\\\\") != std::wstring::npos ||
        (!prefix(path, L"SOFTWARE") && !prefix(path, L"SYSTEM"))) {
        return {{}, Tr(Str::CannotFindKey)};
    }
    // A value's name is never a path component, even when it contains slashes.
    std::wstring key = path, reason;
    if (removed) {
        reason = Tr(Str::RemovedKey);
    } else if (mode == Kind::Subkeys || mode == Kind::Services) {
        if (leaf(name)) {
            key += L"\\" + name;
        } else {
            reason = Tr(Str::UnsafeKeyName);
        }
    }
    while (!present(key)) {
        auto split = key.rfind(L'\\');
        if (split == std::wstring::npos || split <= 8) {
            return {{}, Tr(Str::MissingKey)};
        }
        key.resize(split);
        reason = Tr(Str::ParentKey);
    }
    return {key, reason};
}

std::wstring currentUserRoot() {
    // UAC may elevate with a different account. Preserve the original HKCU.
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
        return {};
    }
    alignas(TOKEN_USER)
        BYTE bytes[sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE]{};
    DWORD size = 0;
    BOOL ok =
        GetTokenInformation(token, TokenUser, bytes, sizeof(bytes), &size);
    CloseHandle(token);
    LPWSTR sid = nullptr;
    if (!ok || !ConvertSidToStringSidW(
                   reinterpret_cast<TOKEN_USER*>(bytes)->User.Sid, &sid)) {
        return {};
    }

    struct FreeSidText {
        LPWSTR p;

        ~FreeSidText() { LocalFree(p); }
    } release{sid};

    return std::wstring(L"HKEY_USERS\\") + sid;
}

bool readable(HKEY root, const std::wstring& path, REGSAM view) {
    HKEY h = nullptr;
    if (RegOpenKeyExW(root, path.c_str(), 0, KEY_QUERY_VALUE | view, &h) !=
        ERROR_SUCCESS) {
        return false;
    }
    RegCloseKey(h);
    return true;
}

std::wstring openKey(Kind mode,
                     const std::wstring& path,
                     bool user,
                     bool wow32,
                     const std::wstring& name,
                     bool removed) {
    const HKEY root = user ? HKEY_CURRENT_USER : HKEY_LOCAL_MACHINE;
    auto target =
        registryTarget(mode, path, name, removed, [&](const std::wstring& key) {
            if (!readable(root, key,
                          wow32 ? KEY_WOW64_32KEY : KEY_WOW64_64KEY)) {
                return false;
            }
            return !wow32 ||
                   readable(root, displayKey(key, user, true), KEY_WOW64_64KEY);
        });
    if (target.relative.empty()) {
        return target.reason;
    }
    const std::wstring hive = user ? currentUserRoot() : L"HKEY_LOCAL_MACHINE";
    if (hive.empty()) {
        return Tr(Str::CannotFindUser);
    }
#ifdef MONITOR_TEST
    return L"test: registry";
#else
    // Pass only the full display key, without command-line quoting or a value
    // name.
    std::wstring outcome = selectRegistryKey(
        hive + L"\\" + displayKey(target.relative, user, wow32));
    return outcome.empty() ? target.reason : outcome;
#endif
}

bool isStartupFolder(const std::wstring& folder) {
    if (!safeText(folder) || folder.size() >= MAX_PATH ||
        !Watch::localFolder(folder)) {
        return false;
    }
    for (int id : {CSIDL_STARTUP, CSIDL_COMMON_STARTUP}) {
        WCHAR known[MAX_PATH]{};
        if (SUCCEEDED(SHGetFolderPathW(nullptr, id | CSIDL_FLAG_DONT_VERIFY,
                                       nullptr, SHGFP_TYPE_CURRENT, known)) &&
            CompareStringOrdinal(folder.c_str(), -1, known, -1, TRUE) ==
                CSTR_EQUAL) {
            const DWORD attr = GetFileAttributesW(known);
            return attr != INVALID_FILE_ATTRIBUTES &&
                   (attr & FILE_ATTRIBUTE_DIRECTORY) &&
                   !(attr & FILE_ATTRIBUTE_REPARSE_POINT);
        }
    }
    return false;
}

std::wstring startupItem(const std::wstring& folder,
                         const std::wstring& name,
                         bool removed) {
    if (removed || !leaf(name) ||
        name.find_first_of(L":*?<>|") != std::wstring::npos ||
        folder.size() + name.size() + 1 >= MAX_PATH) {
        return {};
    }
    return folder + L"\\" + name;
}

struct Pidl {
    PIDLIST_ABSOLUTE item;

    ~Pidl() { CoTaskMemFree(item); }
};

std::wstring openStartup(const std::wstring& folder,
                         const std::wstring& name,
                         bool removed) {
    if (!isStartupFolder(folder)) {
        return Tr(Str::StartupMissing);
    }
    const std::wstring full = startupItem(folder, name, removed);
#ifdef MONITOR_TEST
    return L"test: explorer";
#else
    if (!full.empty()) {
        DWORD attr = GetFileAttributesW(full.c_str());
        if (attr != INVALID_FILE_ATTRIBUTES &&
            !(attr &
              (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))) {
            // With cidl=0 the shell opens the parent and selects this file.
            // Never pass a startup file, including a shortcut, to ShellExecute.
            Pidl selected{ILCreateFromPathW(full.c_str())};
            if (selected.item && SUCCEEDED(SHOpenFolderAndSelectItems(
                                     selected.item, 0, nullptr, 0))) {
                return {};
            }
        }
    }
    // Fallback only to the known, validated local folder. Use the folder PIDL,
    // not a command line derived from an entry in the history.
    Pidl parent{ILCreateFromPathW(folder.c_str())};
    if (!parent.item) {
        return Tr(Str::CannotOpenStartup);
    }
    SHELLEXECUTEINFOW request{sizeof(request)};
    request.fMask = SEE_MASK_IDLIST | SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI |
                    SEE_MASK_UNICODE;
    request.lpIDList = parent.item;
    request.lpVerb = L"explore";
    request.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&request)) {
        return Tr(Str::CannotOpenStartup);
    }
    return Tr(removed ? Str::RemovedStartup : Str::CannotSelectStartup);
#endif
}
}  // namespace jump

std::wstring openLocation(Kind mode,
                          const std::wstring& path,
                          bool user,
                          bool wow32,
                          const std::wstring& key,
                          bool removed) {
    if (mode == Kind::Tasks) {
        return Tr(Str::UseTaskScheduler);
    }
    jump::Apartment com;
    if (!com.usable()) {
        return Tr(Str::ShellUnavailable);
    }
    if (mode == Kind::Startup) {
        return jump::openStartup(path, key, removed);
    }
    return jump::openKey(mode, path, user, wow32, key, removed);
}
