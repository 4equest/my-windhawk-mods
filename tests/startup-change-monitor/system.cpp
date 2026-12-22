// What List::system() and the WMI reader see on this PC. Only reads, and prints
// counts and hashes instead of names. run.py compares the output of the 32-bit
// and the 64-bit build, which must see the same registrations.
#include "assembled.wh.cpp"
#include "../check.h"

using namespace monitor;

static std::wstring finalPath(const std::wstring& path) {
    HANDLE file = CreateFileW(
        path.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    CHECK(file != INVALID_HANDLE_VALUE);
    WCHAR result[1024]{};
    const DWORD size = GetFinalPathNameByHandleW(file, result, 1024, 0);
    CloseHandle(file);
    CHECK(size && size < 1024);
    return result;
}

static std::wstring systemPath(PCWSTR name) {
    WCHAR windows[MAX_PATH]{};
    CHECK(GetSystemWindowsDirectoryW(windows, MAX_PATH));
    return std::wstring(L"\\\\?\\") + windows + L"\\System32" + name;
}

static WORD machine(HANDLE process) {
    USHORT emulated = 0, native = 0;
    CHECK(IsWow64Process2(process, &emulated, &native));
    return emulated ? emulated : native;
}

static void checkTools() {
    CHECK(!_wcsicmp(finalPath(native::systemFolder()).c_str(),
                    systemPath(L"").c_str()));
    taskOpen::Tool tool;
    CHECK(tool.init());
    // Another process doesn't understand "Sysnative".
    CHECK((tool.exe + tool.arg + tool.dir).find(L"Sysnative") ==
          std::wstring::npos);

    USHORT emulated = 0, expected = 0;
    CHECK(IsWow64Process2(GetCurrentProcess(), &emulated, &expected));

    // regedit.exe is redirected too, but not reachable through Sysnative.
    WCHAR windows[MAX_PATH]{};
    CHECK(GetSystemWindowsDirectoryW(windows, MAX_PATH));
    for (const std::wstring& path :
         {std::wstring(windows) + L"\\regedit.exe", tool.exe,
          tool.dir + L"\\wbem\\wbemtest.exe"}) {
        HANDLE file;
        {
            native::Unredirected scope;
            file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ,
                               nullptr, OPEN_EXISTING, 0, nullptr);
        }
        CHECK(file != INVALID_HANDLE_VALUE);
        IMAGE_DOS_HEADER dos{};
        struct {
            DWORD signature;
            IMAGE_FILE_HEADER header;
        } pe{};
        DWORD size = 0;
        CHECK(ReadFile(file, &dos, sizeof(dos), &size, nullptr));
        CHECK(SetFilePointer(file, dos.e_lfanew, nullptr, FILE_BEGIN) !=
              INVALID_SET_FILE_POINTER);
        CHECK(ReadFile(file, &pe, sizeof(pe), &size, nullptr) &&
              size == sizeof(pe));
        CloseHandle(file);
        CHECK(pe.header.Machine == expected);
    }

    const std::wstring cmd = tool.dir + L"\\cmd.exe";
    STARTUPINFOW startup{sizeof(startup)};
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION process{};
    CHECK(!native::start(cmd, L"\"" + cmd + L"\" /d /c exit 7", tool.dir,
                         startup, process));
    CHECK(machine(process.hProcess) == expected);
    DWORD code = 0;
    CHECK(WaitForSingleObject(process.hProcess, 10000) == WAIT_OBJECT_0 &&
          GetExitCodeProcess(process.hProcess, &code) && code == 7);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    CHECK(native::start(tool.dir + L"\\does-not-exist.exe", L"", tool.dir,
                        startup, process) == ERROR_FILE_NOT_FOUND);

    // The redirection is on again.
    if (native::redirected()) {
        CHECK(_wcsicmp(finalPath(tool.dir).c_str(), systemPath(L"").c_str()));
    }
}

static uint64_t hash(uint64_t value, const void* data, size_t size) {
    return wmi::mix(
        value, fingerprint(static_cast<const BYTE*>(data), DWORD(size), 1));
}

int main() {
    checkTools();

    List list;
    list.system();
    bool tasks = false;
    unsigned index = 0;
    CHECK(!list.stats.excluded && list.rows.size() == 139);
    for (const auto& watch : list.rows) {
        if (watch->reader) {
            // The thread pool waits for the signal.
            for (int i = 0; i < 600 && !watch->reader->ready; ++i) {
                Sleep(100);
            }
            CHECK(watch->reader->ready && watch->scan(nullptr));
        }
        CHECK(watch->live || watch->accessDenied);
        CHECK(watch->mode != Kind::Services || watch->state.size() > 50);
        uint64_t value = 0;
        for (const auto& [name, record] : watch->state) {
            value = hash(value, name.data(), name.size() * sizeof(WCHAR));
            value = hash(value, &record.rev, sizeof(record.rev));
            value = wmi::mix(value, record.group * 2 + record.relevant);
        }
        for (const auto& name : watch->hidden) {
            value = hash(value, name.data(), name.size() * sizeof(WCHAR));
        }
        printf("%u kind=%d entries=%u hidden=%u live=%d missing=%d %016llx\n",
               index++, int(watch->mode), unsigned(watch->state.size()),
               unsigned(watch->hidden.size()), watch->live, watch->missing,
               static_cast<unsigned long long>(value));
        if (watch->mode == Kind::Tasks) {
            tasks = true;
            CHECK(watch->live && watch->initialized && !watch->state.empty());
            CHECK(!_wcsicmp(finalPath(watch->path).c_str(),
                            systemPath(L"\\Tasks").c_str()));
        }
        if (watch->root) {
            CHECK(watch->view & (KEY_WOW64_32KEY | KEY_WOW64_64KEY));
        }
    }
    CHECK(tasks);

    wmi::Com com;
    CHECK(SUCCEEDED(com.hr));
    wmi::Snapshot snapshot{};
    wmi::read(snapshot, std::atomic_bool{false});
    for (const auto& part : snapshot) {
        uint64_t value = 0;
        for (auto [name, revision] : part.rows) {
            value = wmi::mix(wmi::mix(value, name), revision);
        }
        printf("wmi complete=%d entries=%u %016llx\n", part.complete,
               unsigned(part.rows.size()),
               static_cast<unsigned long long>(value));
    }
}
