// Scheduled tasks when the user can't list their folder, which is the default
// in Windows. A temporary folder with the same permissions stands in for
// System32\Tasks. The Task Scheduler service is only read.
#include "assembled.wh.cpp"
#include "../check.h"
#include <sddl.h>

using namespace monitor;
using S = std::wstring;

static taskReader::Result g_result;
static S g_folder;

static void setPermissions(PCWSTR text) {
    PSECURITY_DESCRIPTOR security = nullptr;
    if (ConvertStringSecurityDescriptorToSecurityDescriptorW(
            text, SDDL_REVISION_1, &security, nullptr)) {
        SetFileSecurityW(g_folder.c_str(), DACL_SECURITY_INFORMATION, security);
        LocalFree(security);
    }
}

// Also runs when a check fails, since run.py can't delete a folder that it
// can't list.
static void removeFolder() {
    setPermissions(L"D:(A;;FA;;;AU)");
    RemoveDirectoryW(g_folder.c_str());
}

static taskReader::Result fake(const std::atomic_bool&) {
    return g_result;
}

static void run(List& list, HANDLE stop, DWORD duration) {
    loop(
        list, stop, [](const Stats&, unsigned, unsigned, unsigned) {},
        duration);
}

// Reads again as if enough time has passed.
static void reread(List& list, HANDLE stop) {
    auto& reader = *list.rows.back()->reader;
    CHECK(!reader.running);
    reader.started = GetTickCount64() - taskReader::kPeriod;
    list.rows.back()->refresh();
    CHECK(reader.running);
    run(list, stop, 900);
}

// The mod watches so many keys that the thread pool waits for the tasks, and
// that a failure replaces the reader.
static void fillDirectSlots(List& list) {
    for (size_t i = 0; i < directCount; ++i) {
        list.rows.push_back(
            std::make_unique<Watch>(L"dummy", Kind::Values, nullptr, 0, Login));
    }
}

static void pooled(HANDLE stop) {
    List list;
    fillDirectSlots(list);
    list.add(g_folder, Kind::Tasks, nullptr, 0, Tasks);
    auto& w = *list.rows.back();
    auto& stats = list.stats;
    CHECK(w.pooled && w.reader && !stats.errors);
    for (int i = 0; i < 20 && !w.initialized; ++i) {
        run(list, stop, 1500);
    }
    CHECK(w.initialized && !w.state.empty());
    w.reader->read = fake;
    g_result = {};
    reread(list, stop);
    CHECK(w.failures == 1 && w.partial && !w.reader);
    run(list, stop, 3000);  // reads the service again
    CHECK(!w.failures && !w.partial && w.reader);
    w.reader->read = fake;
    g_result = {S_OK, w.state, {}};
    g_result.tasks[L"Test\\One"] = {Tasks, 1};
    reread(list, stop);
    CHECK(stats.latest.size() == 1 && stats.latest[0].name == L"One");
    puts("PASS pooled wait and replaced reader");
}

int wmain() {
    WCHAR temp[MAX_PATH]{};
    const DWORD n = GetTempPathW(MAX_PATH, temp);
    CHECK(n && n < MAX_PATH);
    const S folder = S(temp) + L"startup-change-monitor-tasks-" +
                     std::to_wstring(GetCurrentProcessId());
    g_folder = folder;
    CHECK(!std::atexit(removeFolder));
    HANDLE stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    CHECK(stop);

    // A folder that can be listed is watched.
    CHECK(CreateDirectoryW(folder.c_str(), nullptr));
    {
        List list;
        list.add(folder, Kind::Tasks, nullptr, 0, Tasks);
        const auto& w = *list.rows.front();
        CHECK(w.live && !w.reader && w.initialized && !w.partial);
    }

    // The default permissions of System32\Tasks for a standard user.
    setPermissions(L"D:P(A;CI;0x120116;;;AU)");
    WIN32_FIND_DATAW data{};
    CHECK(FindFirstFileW((folder + L"\\*").c_str(), &data) ==
              INVALID_HANDLE_VALUE &&
          GetLastError() == ERROR_ACCESS_DENIED);
    {
        List list;
        list.add(folder, Kind::Tasks, nullptr, 0, Tasks);
        auto& w = *list.rows.front();
        auto& stats = list.stats;
        CHECK(w.live && w.reader && !w.initialized && !stats.errors);
        for (int i = 0; i < 20 && !w.initialized; ++i) {
            run(list, stop, 1500);
        }
        CHECK(w.initialized && !w.state.empty() && !w.partial);
        CHECK(!stats.adds && !stats.changed && !stats.removed);
        printf("PASS %u tasks read through the service\n",
               unsigned(w.state.size()));

        w.reader->read = fake;
        g_result.status = S_OK;
        g_result.tasks = w.state;
        g_result.tasks[L"Test\\One"] = {Tasks, 1};
        g_result.tasks[L"Test\\Two"] = {Tasks, 1};
        reread(list, stop);
        CHECK(stats.adds == 2 && !stats.changed && !stats.removed);
        CHECK(location(stats.latest.front()).starts_with(L"\\Test\\"));

        g_result.tasks[L"Test\\One"].rev = 2;
        g_result.tasks.erase(L"Test\\Two");
        reread(list, stop);
        CHECK(stats.adds == 2 && stats.changed == 1 && stats.removed == 1);

        // A task that can't be read for a while isn't removed.
        g_result.tasks.erase(L"Test\\One");
        g_result.denied = {L"Test\\"};
        reread(list, stop);
        CHECK(stats.removed == 1 && w.partial && stats.partial == 1);
        g_result.tasks[L"Test\\One"] = {Tasks, 2};
        g_result.denied.clear();
        reread(list, stop);
        CHECK(stats.adds == 2 && stats.changed == 1 && stats.removed == 1 &&
              !w.partial && !stats.partial);

        // The time between attempts grows while the service fails.
        g_result.status = E_ACCESSDENIED;
        reread(list, stop);
        CHECK(w.failures == 1 && w.partial && w.accessDenied);
        run(list, stop, 1500);
        CHECK(w.failures == 2 && w.retry > GetTickCount64() + 500);
        CHECK(stats.removed == 1 && !w.state.empty());
        g_result.status = S_OK;
        run(list, stop, 3000);
        CHECK(!w.failures && !w.partial && !w.accessDenied);
        CHECK(w.retry > GetTickCount64() + taskReader::kPeriod - 10000);
        CHECK(stats.adds == 2 && stats.changed == 1 && stats.removed == 1);
        puts("PASS added, changed, removed, unreadable and failed readings");
    }
    pooled(stop);
    CloseHandle(stop);
}
