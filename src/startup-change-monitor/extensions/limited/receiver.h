// Receives changes of two locations that a standard process can't read, from a
// helper that the user runs elevated. The mod never starts it. A frame carries
// only a kind of change and a relative task name, and is validated.
namespace limited {
constexpr UINT exited = WM_APP + 74;
constexpr UINT requestStop = WM_APP + 75;
constexpr DWORD tag = 0x53434D31;
constexpr PCWSTR image = L"@LIMITED_EXE@";
constexpr PCWSTR registry =
    LR"(SOFTWARE\Microsoft\Windows NT\CurrentVersion\Image File Execution Options)";
constexpr PCWSTR leaf = L"DefenderAgentScan.exe";
constexpr PCWSTR folder =
    LR"(Microsoft\Windows\RemoteApp and Desktop Connections Update\)";

struct Frame {
    DWORD pid, mask, kind, action;
    WCHAR task[520];
};

static_assert(sizeof(Frame) == 1056);

bool valid(const Frame& f) {
    if (!f.pid || f.mask > 3 || f.kind > 2 || f.action > 2 ||
        (!f.kind && f.action) || (f.kind && !(f.mask & f.kind))) {
        return false;
    }
    size_t len = 0;
    while (len < ARRAYSIZE(f.task) && f.task[len]) {
        ++len;
    }
    if (len == ARRAYSIZE(f.task) || (len > 0) != (f.kind == 2)) {
        return false;
    }
    for (size_t i = len; i < ARRAYSIZE(f.task); ++i) {
        if (f.task[i]) {
            return false;
        }
    }
    if (!len) {
        return true;
    }
    size_t start = 0;
    for (size_t i = 0; i <= len; ++i) {
        auto ch = f.task[i];
        if (i == len || ch == L'\\') {
            if (i == start || i - start > 255 || f.task[i - 1] == L'.' ||
                f.task[i - 1] == L' ') {
                return false;
            }
            start = i + 1;
            continue;
        }
        if (ch < 32 || wcschr(L"<>:\"/|?*", ch) ||
            (ch >= 0x202a && ch <= 0x202e) || (ch >= 0x2066 && ch <= 0x2069) ||
            IS_LOW_SURROGATE(ch)) {
            return false;
        }
        if (IS_HIGH_SURROGATE(ch) && !IS_LOW_SURROGATE(f.task[++i])) {
            return false;
        }
    }
    return true;
}

unsigned scope(const Watch& w, const std::wstring& denied) {
    if (!w.live || w.retry || !w.initialized) {
        return 0;
    }
    if (w.mode == Kind::Tasks && !w.root && !_wcsicmp(denied.c_str(), folder)) {
        return 2;
    }
    if (w.mode == Kind::Subkeys && w.root == HKEY_LOCAL_MACHINE &&
        w.view == KEY_WOW64_64KEY && !_wcsicmp(w.path.c_str(), registry) &&
        !_wcsicmp(denied.c_str(), leaf)) {
        return 1;
    }
    return 0;
}

bool uncovered(const Watch& w, unsigned mask) {
    if (!w.partial) {
        return false;
    }
    if (w.hidden.empty()) {
        return true;
    }
    for (auto& name : w.hidden) {
        if (!(scope(w, name) & mask)) {
            return true;
        }
    }
    return false;
}

bool record(List& list, const Frame& f) {
    if (!valid(f) || !f.kind) {
        return false;
    }
    for (auto& p : list.rows) {
        auto& w = *p;
        if (f.kind == 2 && w.reader) {
            // The service may already report this task.
            const std::wstring key = std::wstring(folder) + f.task;
            if (w.state.contains(key)) {
                return false;
            }
            Destination dest{w.mode, w.path, {}, false, false, true};
            list.stats.label(key, w.group, f.action, w.sourceLabel, nullptr,
                             &dest);
            return true;
        }
        if (!w.partial) {
            continue;
        }
        for (auto& sub : w.hidden) {
            if (scope(w, sub) == f.kind) {
                Destination dest{w.mode, w.path, {}, false, false, true};
                std::wstring key = f.kind == 2 ? std::wstring(folder) + f.task
                                               : std::wstring(leaf);
                list.stats.label(key, w.group, f.action, w.sourceLabel, nullptr,
                                 &dest);
                return true;
            }
        }
    }
    return false;  // already readable, or the whole source is waiting for a
                   // retry
}

struct Receiver {
    HANDLE ended = nullptr, process = nullptr, pipe = INVALID_HANDLE_VALUE;
    PTP_WAIT wait = nullptr;
    DWORD pid = 0;

    static void CALLBACK done(PTP_CALLBACK_INSTANCE,
                              void* window,
                              PTP_WAIT,
                              TP_WAIT_RESULT) {
        PostMessageW(reinterpret_cast<HWND>(window), exited, 0, 0);
    }

    bool begin(HWND window) {
        auto name = std::wstring(L"Local\\StartupChangeMonitorStop-") +
                    std::to_wstring(GetCurrentProcessId()) + L"-" +
                    std::to_wstring(DWORD(reinterpret_cast<UINT_PTR>(window)));
        ended = CreateEventW(nullptr, TRUE, FALSE, name.c_str());
        if (!ended) {
            return false;
        }
        if (GetLastError() == ERROR_ALREADY_EXISTS) {
            CloseHandle(ended);
            ended = nullptr;
            return false;
        }
        wait = CreateThreadpoolWait(done, window, nullptr);
        return wait != nullptr;
    }

    bool connect(DWORD sender) {
        if (!wait || !ended || !sender || process) {
            return false;
        }
        HANDLE candidate = OpenProcess(
            SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, sender);
        if (!candidate) {
            return false;
        }
        WCHAR path[MAX_PATH]{};
        DWORD n = ARRAYSIZE(path);
        if (!QueryFullProcessImageNameW(candidate, 0, path, &n) ||
            _wcsicmp(path, image) ||
            WaitForSingleObject(candidate, 0) != WAIT_TIMEOUT) {
            CloseHandle(candidate);
            return false;
        }
        // WM_COPYDATA is only a wakeup. Attribute the data to the actual
        // local server, not the PID in an untrusted window message.
        const std::wstring name =
            LR"(\\.\pipe\StartupChangeMonitor-)" + std::to_wstring(sender);
        HANDLE transport =
            CreateFileW(name.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING,
                        SECURITY_SQOS_PRESENT | SECURITY_ANONYMOUS, nullptr);
        ULONG peer = 0;
        if (transport == INVALID_HANDLE_VALUE ||
            !GetNamedPipeServerProcessId(transport, &peer) || peer != sender ||
            WaitForSingleObject(candidate, 0) != WAIT_TIMEOUT) {
            if (transport != INVALID_HANDLE_VALUE) {
                CloseHandle(transport);
            }
            CloseHandle(candidate);
            return false;
        }
        pipe = transport;
        process = candidate;
        pid = sender;
        SetThreadpoolWait(wait, process, nullptr);
        return true;
    }

    bool receive(DWORD sender, Frame& f) {
        if (!process || sender != pid ||
            WaitForSingleObject(process, 0) != WAIT_TIMEOUT) {
            return false;
        }
        // Only the window's thread reads. The writer waits for our
        // acknowledgement before sending another complete frame.
        DWORD bytes = 0;
        if (!PeekNamedPipe(pipe, nullptr, 0, nullptr, &bytes, nullptr) ||
            bytes != sizeof(f)) {
            return false;
        }
        return ReadFile(pipe, &f, sizeof(f), &bytes, nullptr) &&
               bytes == sizeof(f) && f.pid == pid && valid(f);
    }

    void detach() {
        if (pipe != INVALID_HANDLE_VALUE) {
            CloseHandle(pipe);
            pipe = INVALID_HANDLE_VALUE;
        }
        if (wait) {
            SetThreadpoolWait(wait, nullptr, nullptr);
            WaitForThreadpoolWaitCallbacks(wait, TRUE);
        }
        if (process) {
            CloseHandle(process);
            process = nullptr;
        }
        pid = 0;
    }

    void stop() {
        if (ended) {
            SetEvent(ended);
        }
        detach();
        if (wait) {
            CloseThreadpoolWait(wait);
            wait = nullptr;
        }
        if (ended) {
            CloseHandle(ended);
            ended = nullptr;
        }
    }

    ~Receiver() { stop(); }
};
}  // namespace limited
