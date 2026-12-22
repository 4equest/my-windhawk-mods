// Notifications while there is no taskbar, the limits of the history,
// scrolling, and monitoring during a modal loop. The function that adds the
// tray icon is replaced.
#define NOMINMAX
#include <windows.h>

#include <shellapi.h>

#include <string>
#include <vector>

static bool g_taskbar = false;   // whether Explorer responds
static bool g_exists = false;    // whether it has the icon
static bool g_lateAdd = false;   // adds the icon, but reports a failure
static int g_failedNotices = 0;  // the next ones fail, but the icon stays
static std::vector<std::wstring> g_shown;

static BOOL WINAPI fakeNotify(DWORD message, NOTIFYICONDATAW* data) {
    if (message == NIM_ADD && g_lateAdd) {
        g_lateAdd = false;
        g_exists = true;
        return FALSE;
    }
    if (!g_taskbar || g_exists == (message == NIM_ADD)) {
        return FALSE;
    }
    if (message == NIM_ADD || message == NIM_DELETE) {
        g_exists = message == NIM_ADD;
    } else if (message == NIM_MODIFY && (data->uFlags & NIF_INFO)) {
        if (g_failedNotices) {
            --g_failedNotices;
            return FALSE;
        }
        g_shown.push_back(std::wstring(data->szInfoTitle) + L"|" +
                          data->szInfo);
    }
    return TRUE;
}

#undef Shell_NotifyIconW
#define Shell_NotifyIconW fakeNotify
#include "assembled.wh.cpp"
#include "../check.h"

using namespace monitor;
using S = std::wstring;

static void run(List& list, HANDLE stop, DWORD duration) {
    loop(
        list, stop, [](const Stats&, unsigned, unsigned, unsigned) {},
        duration);
}

static void notifications(HANDLE stop, bool tray) {
    List list;
    Output output(list, {tray, true});
    CHECK(output.init());
    g_taskbar = g_exists = false;
    g_shown.clear();
    auto change = [&](PCWSTR name) {
        list.stats.example.clear();
        list.stats.label(name, Login, 0, L"Run");
        output.publish(1, 0, 0);
    };

    change(L"First");
    change(L"Second");
    CHECK(g_shown.empty() && output.waiting());
    g_taskbar = true;
    SendMessageW(output.notice, output.created, 0, 0);
    CHECK(g_shown.size() == 1 && !output.waiting());
    CHECK(g_shown[0].find(L"First") != S::npos &&
          g_shown[0].find(L"2") != S::npos);
    SendMessageW(output.notice, output.created, 0, 0);
    CHECK(g_shown.size() == 1);

    // Without the message, the icon is tried again.
    g_taskbar = g_exists = false;
    output.installed = false;
    change(L"Third");
    g_taskbar = true;
    run(list, stop, 2500);
    CHECK(g_shown.size() == 2 && g_shown[1].find(L"Third") != S::npos);
    CHECK(!output.waiting());

    // The icon stays although a call failed.
    g_failedNotices = 1;
    change(L"Fourth");
    CHECK(g_shown.size() == 2 && output.waiting());
    run(list, stop, 2500);
    CHECK(g_shown.size() == 3 && g_shown[2].find(L"Fourth") != S::npos);

    output.removeIcon();
    CHECK(!g_exists && !output.installed);
    g_lateAdd = true;
    change(L"Fifth");
    run(list, stop, 2500);
    CHECK(g_shown.size() == 4 && output.installed);
    output.installed = false;
    output.removeIcon();
    CHECK(!g_exists);
}

static void history() {
    List list;
    auto& stats = list.stats;
    Destination task{Kind::Tasks, L"Tasks", {}, false, false, true};
    stats.label(L"Visible", Tasks, 1, L"Task", nullptr, &task);
    stats.filter.rules.persistent.insert(L"changed\tTask\t\\Noisy");
    for (int i = 0; i < 300; ++i) {
        stats.label(L"Noisy", Tasks, 1, L"Task", nullptr, &task);
    }
    CHECK(stats.history().size() == 1 && stats.history()[0].name == L"Visible");
    CHECK(stats.latest.size() == 101 && stats.history(true).size() == 101);
}

static void scrolling() {
    List list;
    Output output(list, {false, false});
    CHECK(output.init());
    for (int i = 0; i < 60; ++i) {
        list.stats.label(L"Item", Login, 0, L"Run");
    }
    auto wheel = [&](int delta) {
        SendMessageW(output.notice, WM_MOUSEWHEEL, MAKEWPARAM(0, WORD(delta)),
                     0);
        return output.first;
    };
    CHECK(wheel(-WHEEL_DELTA) == 3);
    CHECK(wheel(-20) == 3 && wheel(-20) == 4);
    CHECK(wheel(-20) == 4 && wheel(20) == 4 && wheel(20) == 3);
}

// While the scroll bar is dragged, only the timer of the window runs.
static void modal(const S& folder, HANDLE stop) {
    CHECK(CreateDirectoryW(folder.c_str(), nullptr));
    const S file = folder + L"\\example.lnk";
    {
        List list;
        list.add(folder, Kind::Startup);
        Output output(list, {false, false});
        CHECK(output.init());
        output.quitEvent = stop;
        unsigned added = 0;
        Loop loop(
            list, stop,
            [&](const Stats&, unsigned n, unsigned, unsigned) { added += n; });
        output.poll = [&] { loop.poll(); };
        HANDLE created = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr,
                                     CREATE_NEW, 0, nullptr);
        CHECK(created != INVALID_HANDLE_VALUE);
        CloseHandle(created);
        for (int i = 0; i < 40 && !added; ++i) {
            SendMessageW(output.notice, WM_TIMER, Output::StopTimer, 0);
            Sleep(50);
        }
        CHECK(added == 1);
    }
    CHECK(DeleteFileW(file.c_str()));
}

int wmain() {
    HANDLE stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    CHECK(stop);
    notifications(stop, true);
    notifications(stop, false);
    puts("PASS notifications are kept until there is an icon");
    history();
    scrolling();
    WCHAR temp[MAX_PATH]{};
    const DWORD n = GetTempPathW(MAX_PATH, temp);
    CHECK(n && n < MAX_PATH);
    const S folder = S(temp) + L"startup-change-monitor-notice-" +
                     std::to_wstring(GetCurrentProcessId());
    modal(folder, stop);
    CHECK(RemoveDirectoryW(folder.c_str()));
    CloseHandle(stop);
    puts("PASS history limits, scrolling, modal loop");
}
