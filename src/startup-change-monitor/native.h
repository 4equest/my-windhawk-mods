// windhawk.exe is a 32-bit program, also on 64-bit Windows. There, Windows
// redirects System32 and regedit.exe to the 32-bit versions, so the real ones
// need explicit handling. In a native process, nothing changes.
namespace native {
bool redirected() {
    BOOL wow64 = FALSE;
    return IsWow64Process(GetCurrentProcess(), &wow64) && wow64;
}

// The real System32 folder, for opening files. Only this process understands
// the path, so it must not be displayed or passed to another process.
std::wstring systemFolder() {
    WCHAR path[MAX_PATH]{};
    const bool wow64 = redirected();
    const UINT size = wow64 ? GetSystemWindowsDirectoryW(path, MAX_PATH)
                            : GetSystemDirectoryW(path, MAX_PATH);
    if (!size || size >= MAX_PATH) {
        return {};
    }
    return wow64 ? std::wstring(path) + L"\\Sysnative" : path;
}

// Turns off the redirection for the current thread. Libraries loaded in the
// meantime would be of the wrong kind, so keep the scope to a single call.
struct Unredirected {
    PVOID previous = nullptr;
    bool active = redirected() && Wow64DisableWow64FsRedirection(&previous);

    Unredirected() = default;
    Unredirected(const Unredirected&) = delete;

    ~Unredirected() {
        if (active) {
            Wow64RevertWow64FsRedirection(previous);
        }
    }
};

// Starts a Windows tool by its ordinary path. Returns a Windows error code.
DWORD start(const std::wstring& exe,
            std::wstring command,
            const std::wstring& folder,
            STARTUPINFOW& startup,
            PROCESS_INFORMATION& process) {
    Unredirected scope;
    if (CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, FALSE, 0,
                       nullptr, folder.c_str(), &startup, &process)) {
        return ERROR_SUCCESS;
    }
    return GetLastError();
}

// Starts a Windows tool that needs elevation. Explorer does it, since it's a
// native process, and Windows then shows the UAC prompt as usual. The caller
// initializes COM.
bool openThroughExplorer(const std::wstring& exe,
                         const std::wstring& arguments,
                         const std::wstring& folder) {
    using Microsoft::WRL::ComPtr;

    struct Text {
        BSTR value;

        explicit Text(const std::wstring& text)
            : value(SysAllocStringLen(text.data(), UINT(text.size()))) {}

        Text(const Text&) = delete;

        ~Text() { SysFreeString(value); }

        VARIANT variant() const {
            VARIANT result{};
            result.vt = VT_BSTR;
            result.bstrVal = value;
            return result;
        }
    };

    // SID_STopLevelBrowser isn't in the import libraries of the compiler.
    constexpr GUID kTopLevelBrowser = {
        0x4C96BE40,
        0x915C,
        0x11CF,
        {0x99, 0xD3, 0x00, 0xAA, 0x00, 0x4A, 0xE8, 0x37}};
    VARIANT desktop{}, empty{};
    desktop.vt = VT_I4;
    desktop.lVal = CSIDL_DESKTOP;
    long window = 0;
    ComPtr<IShellWindows> windows;
    ComPtr<IDispatch> dispatch, background, application;
    ComPtr<IServiceProvider> services;
    ComPtr<IShellBrowser> browser;
    ComPtr<IShellView> view;
    ComPtr<IShellFolderViewDual> folderView;
    ComPtr<IShellDispatch2> shell;
    if (FAILED(CoCreateInstance(__uuidof(ShellWindows), nullptr,
                                CLSCTX_LOCAL_SERVER, IID_PPV_ARGS(&windows))) ||
        windows->FindWindowSW(&desktop, &empty, SWC_DESKTOP, &window,
                              SWFO_NEEDDISPATCH, &dispatch) != S_OK ||
        FAILED(dispatch.As(&services)) ||
        FAILED(
            services->QueryService(kTopLevelBrowser, IID_PPV_ARGS(&browser))) ||
        FAILED(browser->QueryActiveShellView(&view)) ||
        FAILED(
            view->GetItemObject(SVGIO_BACKGROUND, IID_PPV_ARGS(&background))) ||
        FAILED(background.As(&folderView)) ||
        FAILED(folderView->get_Application(&application)) ||
        FAILED(application.As(&shell))) {
        return false;
    }

    DWORD explorer = 0;
    if (GetWindowThreadProcessId(GetShellWindow(), &explorer)) {
        AllowSetForegroundWindow(explorer);
    }

    const Text file(exe), parameters(arguments), directory(folder),
        verb(L"open");
    VARIANT show{};
    show.vt = VT_I4;
    show.lVal = SW_SHOWNORMAL;
    return file.value && parameters.value && directory.value && verb.value &&
           SUCCEEDED(shell->ShellExecute(file.value, parameters.variant(),
                                         directory.variant(), verb.variant(),
                                         show));
}
}  // namespace native
