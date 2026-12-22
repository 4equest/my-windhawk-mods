// Task Scheduler and Registry Editor ask for elevation on administrator
// accounts, where this process can't operate them. The helper is started
// through the UAC prompt, only after a click and only if its hash matches.
namespace taskSelector {
constexpr WCHAR binary[] = L"@TASK_SELECT_EXE@";
constexpr WCHAR selectorHash[] = L"@TASK_SELECT_SHA256@";

struct Image {
    filterFile::Parents dirs;
    HANDLE h = INVALID_HANDLE_VALUE;
    Image() = default;
    Image(const Image&) = delete;

    ~Image() {
        if (h != INVALID_HANDLE_VALUE) {
            CloseHandle(h);
        }
    }

    bool verify() {
        if (!dirs.open(binary) ||
            !Watch::localFolder(std::wstring(binary).substr(
                0, std::wstring(binary).rfind(L'\\')))) {
            return false;
        }
        h = CreateFileW(binary, GENERIC_READ, FILE_SHARE_READ, nullptr,
                        OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        if (h == INVALID_HANDLE_VALUE) {
            return false;
        }
        BY_HANDLE_FILE_INFORMATION file{};
        if (!GetFileInformationByHandle(h, &file) || file.nNumberOfLinks != 1 ||
            file.nFileSizeHigh || !file.nFileSizeLow ||
            file.nFileSizeLow > 16 * 1024 * 1024 ||
            (file.dwFileAttributes &
             (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY))) {
            return false;
        }
        WCHAR path[MAX_PATH + 8]{};
        DWORD n = GetFinalPathNameByHandleW(
            h, path, ARRAYSIZE(path), FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
        if (!n || n >= ARRAYSIZE(path) ||
            _wcsicmp(path, (std::wstring(L"\\\\?\\") + binary).c_str())) {
            return false;
        }
        std::vector<BYTE> image(file.nFileSizeLow);
        DWORD length = 0;
        if (!ReadFile(h, image.data(), file.nFileSizeLow, &length, nullptr) ||
            length != file.nFileSizeLow) {
            return false;
        }
        BYTE digest[32]{};
        BCRYPT_ALG_HANDLE provider{};
        if (BCryptOpenAlgorithmProvider(&provider, BCRYPT_SHA256_ALGORITHM,
                                        nullptr, 0) < 0) {
            return false;
        }
        auto hr = BCryptHash(provider, nullptr, 0, image.data(), length, digest,
                             sizeof(digest));
        BCryptCloseAlgorithmProvider(provider, 0);
        if (hr < 0 || wcslen(selectorHash) != 64) {
            return false;
        }
        constexpr auto hex = L"0123456789ABCDEF";
        for (unsigned i = 0; i < 32; i++) {
            if (hex[digest[i] >> 4] != selectorHash[i * 2] ||
                hex[digest[i] & 15] != selectorHash[i * 2 + 1]) {
                return false;
            }
        }
        return true;
    }
};

std::wstring launch(const std::wstring& key,
                    const std::wstring& dir,
                    bool registry = false) {
    // The caller already validated all path components. Keep the selector EXE
    // open without write/delete sharing through ShellExecuteEx and completion.
    if (key.empty() || key.find(L'"') != std::wstring::npos ||
        key.back() == L'\\') {
        return Tr(Str::InvalidLocation);
    }
    Image file;
    if (!file.verify()) {
        return Tr(Str::SelectorInvalid);
    }
    std::wstring args = L"\"" + key + L"\"";
    args.insert(0, registry ? L"--registry " : L"--task ");
    SHELLEXECUTEINFOW request{sizeof(request)};
    request.fMask =
        SEE_MASK_NOASYNC | SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI;
    request.lpVerb = L"runas";
    request.lpFile = binary;
    request.lpDirectory = dir.c_str();
    request.lpParameters = args.c_str();
    request.nShow = SW_HIDE;
    if (!ShellExecuteExW(&request)) {
        return Tr(GetLastError() == ERROR_CANCELLED ? Str::SelectorCancelled
                                                    : Str::SelectorFailed);
    }
    if (!request.hProcess) {
        return Tr(Str::SelectorNoResult);
    }
    DWORD code = STILL_ACTIVE;
    WCHAR started[MAX_PATH + 8]{};
    DWORD length = ARRAYSIZE(started);
    bool expected =
        QueryFullProcessImageNameW(request.hProcess, 0, started, &length) &&
        !_wcsicmp(started, binary);
    bool ready =
        expected &&
        WaitForSingleObject(request.hProcess, 16000) == WAIT_OBJECT_0 &&
        GetExitCodeProcess(request.hProcess, &code);
    CloseHandle(request.hProcess);
    if (!ready) {
        return Tr(Str::SelectorNoResult);
    }
    if (!code) {
        return {};
    }
    if (code == 1) {
        return Tr(registry ? Str::SelectKey : Str::SelectTask);
    }
    return Tr(registry ? Str::RegistryOpenFailed : Str::TaskOpenFailed);
}
}  // namespace taskSelector
