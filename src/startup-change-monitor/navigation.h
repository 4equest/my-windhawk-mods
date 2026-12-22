#ifndef EXT_WBEMTEST
std::wstring openWmi(int) {
    WCHAR dir[MAX_PATH]{};
    const UINT n = GetSystemDirectoryW(dir, MAX_PATH);
    if (!n || n >= MAX_PATH) {
        return Tr(Str::WmiOpenFailed);
    }
    const std::wstring exe = std::wstring(dir) + L"\\wbem\\wbemtest.exe";
    STARTUPINFOW si{sizeof(si)};
    PROCESS_INFORMATION pi{};
    if (native::start(exe, L"\"" + exe + L"\"", dir, si, pi)) {
        return Tr(Str::WmiOpenFailed);
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return Tr(Str::SelectWmi);
}
#endif
std::wstring location(const Row& r) {
    auto& d = r.dest;
    if (auto i = r.dest.wmi; i >= 0) {
        return std::wstring(L"root\\subscription  ·  ") + wmi::types[i];
    }
    if (!d.valid) {
        return {};
    }
    if (d.mode == Kind::Tasks) {
        return L"\\" + d.key;
    }
    if (d.mode == Kind::Startup) {
        return d.path + L"\\" + d.key;
    }
    std::wstring key = d.path;
    if ((d.mode == Kind::Services || d.mode == Kind::Subkeys) &&
        jump::leaf(d.key)) {
        key += L"\\" + d.key;
    }
    return (d.user ? L"HKEY_CURRENT_USER\\" : L"HKEY_LOCAL_MACHINE\\") +
           jump::displayKey(key, d.user, d.wow32);
}

std::wstring viewItem(const Row& r) {
#ifdef MONITOR_TEST
    return L"test: history";
#else
    if (int i = r.dest.wmi; i >= 0) {
        return openWmi(i);
    }
    const auto& d = r.dest;
    if (!d.valid) {
        return Tr(Str::CannotFindLocation);
    }
    if (d.mode == Kind::Tasks) {
        HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        if (FAILED(hr)) {
            return Tr(Str::TaskInitFailed);
        }

        struct Cleanup {
            ~Cleanup() { CoUninitialize(); }
        } cleanup;

        if (r.actionId == 2) {
            taskOpen::Tool tool;
            if (!tool.init()) {
                return Tr(Str::TaskToolMissing);
            }
            return tool.openNormally(true);
        }
        return openTask(d.key);
    }
    return openLocation(d.mode, d.path, d.user, d.wow32, d.key,
                        r.actionId == 2);
#endif
}

// A shell request or UAC dialog must not block the change listener.
// Retain the module, never the Output object, across an asynchronous call.
struct OpenJob {
    Row item;
    HMODULE module = nullptr;
    std::atomic_bool done{false};
    std::wstring result;

    static DWORD WINAPI run(void* raw) {
        HMODULE hold = nullptr;
        {
            std::unique_ptr<std::shared_ptr<OpenJob>> ref(
                static_cast<std::shared_ptr<OpenJob>*>(raw));
            auto& j = **ref;
            hold = j.module;
            try {
                j.result = viewItem(j.item);
            } catch (...) {
                j.result = Tr(Str::OpenFailed);
            }
            j.done.store(true);
        }
        if (hold) {
            FreeLibraryAndExitThread(hold, 0);
        }
        return 0;
    }

    static std::shared_ptr<OpenJob> start(const Row& r) {
        auto j = std::make_shared<OpenJob>();
        j->item = r;
        auto data = std::make_unique<std::shared_ptr<OpenJob>>(j);
#ifndef MONITOR_TEST
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                                reinterpret_cast<PCWSTR>(&run), &j->module)) {
            return {};
        }
#endif
        auto raw = data.release();
        HANDLE t = CreateThread(nullptr, 0, &run, raw, 0, nullptr);
        if (!t) {
            delete raw;
            if (j->module) {
                FreeLibrary(j->module);
            }
            return {};
        }
        CloseHandle(t);
        return j;
    }
};

bool copyLocation(HWND owner, const std::wstring& value) {
#ifdef MONITOR_TEST
    return !value.empty();
#else
    if (value.empty() || !OpenClipboard(owner)) {
        return false;
    }
    const size_t bytes = (value.size() + 1) * sizeof(wchar_t);
    auto h = GlobalAlloc(GMEM_MOVEABLE, bytes);
    auto p = h ? GlobalLock(h) : nullptr;
    bool ok = false;
    if (p) {
        memcpy(p, value.c_str(), bytes);
        GlobalUnlock(h);
        ok = EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, h);
    }
    if (!ok && h) {
        GlobalFree(h);
    }
    CloseClipboard();
    return ok;
#endif
}
