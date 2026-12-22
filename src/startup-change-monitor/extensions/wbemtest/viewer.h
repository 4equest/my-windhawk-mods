// Operates a WMI Tester window that this process started, up to the list of
// instances of one class. Dialogs are recognized by their control IDs, so it
// doesn't depend on the display language.
namespace wmiOpen {
static_assert(wmi::count == 3);
constexpr PCWSTR local = L"ROOT\\subscription";

inline bool validIndex(int index) {
    return index >= 0 && size_t(index) < wmi::count;
}

struct Viewer {
    PROCESS_INFORMATION pi{};
    HWND main = nullptr, result = nullptr;
    ULONGLONG deadline = 0;
    Viewer() = default;
    Viewer(const Viewer&) = delete;
    Viewer& operator=(const Viewer&) = delete;

    ~Viewer() {
        if (pi.hThread) {
            CloseHandle(pi.hThread);
        }
        if (pi.hProcess) {
            CloseHandle(pi.hProcess);
        }
    }

    bool start() {
        if (pi.hProcess) {
            return false;
        }
        WCHAR dir[MAX_PATH]{};
        auto n = GetSystemDirectoryW(dir, MAX_PATH);
        if (!n || n >= MAX_PATH) {
            return false;
        }
        std::wstring exe = std::wstring(dir) + L"\\wbem\\wbemtest.exe";
        STARTUPINFOW si{};
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_SHOWNOACTIVATE;
        if (native::start(exe, L"\"" + exe + L"\"", dir, si, pi)) {
            return false;
        }
        deadline = GetTickCount64() + 4800;
        return true;
    }

    bool alive() const {
        return pi.hProcess && pi.hThread &&
               GetProcessId(pi.hProcess) == pi.dwProcessId &&
               GetThreadId(pi.hThread) == pi.dwThreadId &&
               WaitForSingleObject(pi.hProcess, 0) == WAIT_TIMEOUT &&
               WaitForSingleObject(pi.hThread, 0) == WAIT_TIMEOUT;
    }

    bool owns(HWND h, PCWSTR cls) const {
        DWORD p = 0;
        WCHAR c[48]{};
        return h && alive() &&
               GetWindowThreadProcessId(h, &p) == pi.dwThreadId &&
               p == pi.dwProcessId && GetClassNameW(h, c, 48) > 0 &&
               !wcscmp(c, cls) && IsWindowVisible(h);
    }

    bool dialog(HWND h, HWND owner) const {
        return owns(h, L"#32770") && IsWindowEnabled(h) &&
               GetAncestor(h, GA_ROOT) == h &&
               GetWindow(h, GW_OWNER) == owner &&
               (!owner || (owns(owner, L"#32770") && !IsWindowEnabled(owner)));
    }

    HWND child(HWND dlg, int id, PCWSTR cls, bool enabled = true) const {
        auto h = GetDlgItem(dlg, id);
        return owns(h, cls) && GetParent(h) == dlg && GetDlgCtrlID(h) == id &&
                       !!IsWindowEnabled(h) == enabled
                   ? h
                   : nullptr;
    }

    bool send(HWND h, UINT msg, WPARAM w, LPARAM l, DWORD_PTR& value) const {
        return h && GetTickCount64() < deadline && alive() &&
               SendMessageTimeoutW(h, msg, w, l,
                                   SMTO_ABORTIFHUNG | SMTO_ERRORONEXIT, 180,
                                   &value);
    }

    bool text(HWND h, PCWSTR expected) const {
        WCHAR b[96]{};
        DWORD_PTR n = 0;
        return send(h, WM_GETTEXT, 96, (LPARAM)b, n) && n == wcslen(expected) &&
               !wcscmp(b, expected);
    }

    bool button(HWND dlg, int id, bool enabled = true) const {
        return child(dlg, id, L"Button", enabled) != nullptr;
    }

    bool home(HWND h, bool connected) const {
        if (!dialog(h, nullptr) || !button(h, 1002) ||
            !button(h, 1010, connected)) {
            return false;
        }
        return !connected || text(child(h, 1001, L"Static"), local);
    }

    bool prompt(HWND h, bool connection) const {
        if (!main || !dialog(h, main) || !button(h, IDCANCEL)) {
            return false;
        }
        if (connection) {
            return button(h, IDOK) && child(h, 1001, L"Edit");
        }
        // The create-instance dialog ALSO has Edit 1035 and OK. Require the
        // enumeration-only radio pair and reject the creation controls
        // outright.
        return !GetDlgItem(h, 1228) && !GetDlgItem(h, 1229) &&
               button(h, IDOK) && child(h, 1035, L"Edit") && button(h, 1063) &&
               button(h, 1064);
    }

    bool listing(HWND h) const {
        // WBEMTest creates a modeless, unowned result window on the same UI
        // thread.
        return h != main && dialog(h, nullptr) && child(h, 1053, L"ListBox") &&
               button(h, IDOK);
    }
    enum class Stage { Home, Connect, Connected, Class, Result };

    struct Search {
        Viewer* self;
        Stage stage;
        HWND found = nullptr;
    };

    static BOOL CALLBACK scan(HWND h, LPARAM param) {
        auto& s = *reinterpret_cast<Search*>(param);
        auto& v = *s.self;
        bool ok = false;
        switch (s.stage) {
            case Stage::Home:
                ok = v.home(h, false);
                break;
            case Stage::Connect:
                ok = v.prompt(h, true);
                break;
            case Stage::Connected:
                ok = h == v.main && v.home(h, true);
                break;
            case Stage::Class:
                ok = v.prompt(h, false);
                break;
            case Stage::Result:
                ok = v.listing(h);
                break;
        }
        if (ok) {
            s.found = h;
            return FALSE;
        }
        return TRUE;
    }

    HWND wait(Stage stage) {
        Search s{this, stage};
        while (alive() && GetTickCount64() < deadline) {
            EnumThreadWindows(pi.dwThreadId, scan, (LPARAM)&s);
            if (s.found) {
                return s.found;
            }
            if (WaitForSingleObject(pi.hProcess, 25) != WAIT_TIMEOUT) {
                break;
            }
        }
        return nullptr;
    }

    bool click(HWND h, HWND owner, int id) const {
        if (GetTickCount64() >= deadline || !dialog(h, owner)) {
            return false;
        }
        HWND b = child(h, id, L"Button");
        return b && PostMessageW(b, BM_CLICK, 0, 0);
    }

    bool fill(HWND h, bool connection, int index) {
        if (!validIndex(index) || !prompt(h, connection)) {
            return false;
        }
        int id = connection ? 1001 : 1035;
        HWND edit = child(h, id, L"Edit");
        PCWSTR value = connection ? local : wmi::types[index];
        DWORD_PTR reply = 0;
        if (!send(edit, EM_GETMODIFY, 0, 0, reply) || reply ||
            !send(edit, WM_SETTEXT, 0, (LPARAM)value, reply) || !reply) {
            return false;
        }
        if (!connection && index == 1) {
            // __EventConsumer is a base class. Include its concrete subclasses.
            if (!prompt(h, false) || !click(h, main, 1064)) {
                return false;
            }
            while (true) {
                if (!send(child(h, 1064, L"Button"), BM_GETCHECK, 0, 0,
                          reply)) {
                    return false;
                }
                if (reply == BST_CHECKED) {
                    break;
                }
                if (WaitForSingleObject(pi.hProcess, 20) != WAIT_TIMEOUT) {
                    return false;
                }
            }
        }
        return prompt(h, connection) && child(h, id, L"Edit") == edit &&
               text(edit, value) && click(h, main, IDOK);
    }

    bool show(int index) {
        if (!validIndex(index) || !alive()) {
            return false;
        }
        main = wait(Stage::Home);
        if (!main || !home(main, false) || !click(main, nullptr, 1002)) {
            return false;
        }
        if (!fill(wait(Stage::Connect), true, index) ||
            !wait(Stage::Connected) || !home(main, true) ||
            !click(main, nullptr, 1010)) {
            return false;
        }
        if (!fill(wait(Stage::Class), false, index)) {
            return false;
        }
        result = wait(Stage::Result);
        return result && listing(result);
    }
};
}  // namespace wmiOpen

std::wstring openWmi(int index) {
    if (!wmiOpen::validIndex(index)) {
        return Tr(Str::CannotFindLocation);
    }
    wmiOpen::Viewer viewer;
    if (!viewer.start()) {
        return Tr(Str::WmiOpenFailed);
    }
    if (!viewer.show(index)) {
        return Tr(Str::SelectWmi);
    }
    return {};
}
