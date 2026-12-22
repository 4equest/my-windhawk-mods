#include "assembled.wh.cpp"
#include "../check.h"
using namespace monitor;
using S = std::wstring;

int main() {
    g_japanese = true;
    using namespace limited;
    List list;
    auto& stats = list.stats;
    list.rows.push_back(std::make_unique<Watch>(
        registry, Kind::Subkeys, HKEY_LOCAL_MACHINE, KEY_WOW64_64KEY,
        Extensions, L"起動時の検証・デバッグ"));
    list.rows.push_back(std::make_unique<Watch>(L"C:\\Windows\\System32\\Tasks",
                                                Kind::Tasks, nullptr, 0, Tasks,
                                                Tr(Str::TaskScheduler)));
    auto& reg = *list.rows[0];
    auto& task = *list.rows[1];
    reg.live = reg.initialized = reg.partial = task.live = task.initialized =
        task.partial = true;
    reg.hidden = {leaf};
    task.hidden = {limited::folder};
    Frame f{42, 3, 0, 0};
    CHECK(valid(f) && !record(list, f));
    countPartial(list);
    CHECK(stats.partial == 2);
    stats.protectedMask = 1;
    countPartial(list);
    CHECK(stats.partial == 1);
    stats.protectedMask = 3;
    countPartial(list);
    CHECK(stats.partial == 0);
    reg.hidden.push_back(L"other.exe");
    countPartial(list);
    CHECK(stats.partial == 1);
    reg.hidden.pop_back();
    task.retry = 1;
    countPartial(list);
    CHECK(stats.partial == 1);
    task.retry = 0;
    reg.view = KEY_WOW64_32KEY;
    countPartial(list);
    CHECK(stats.partial == 1);
    reg.view = KEY_WOW64_64KEY;
    stats.wmiLimited = 3;
    countPartial(list);
    CHECK(stats.partial == 3);
    f.kind = 1;
    for (unsigned n = 0; n < 3; ++n) {
        f.action = n;
        CHECK(record(list, f));
        CHECK(stats.latest.front().dest.path == registry &&
              stats.latest.front().name == leaf);
    }
    task.hidden.push_back(L"Other\\");
    f.kind = 2;
    CHECK(!valid(f));
    for (auto bad :
         {L"..\\outside", L"\\bad", L"dir\\", L"a\\\\b", L"q:", L".", L"\\",
          L"bad ", L"a/b", L"b\\..", L"foo\\..\\bar", L"a\nb"}) {
        wcscpy_s(f.task, bad);
        CHECK(!valid(f) && !record(list, f));
        std::fill_n(f.task, 520, 0);
    }
    wcscpy_s(f.task, L"sub\\確認");
    f.task[40] = 1;
    CHECK(!valid(f));
    f.task[40] = 0;
    for (unsigned n = 0; n < 3; ++n) {
        f.action = n;
        CHECK(record(list, f));
        CHECK(stats.latest.front().name == L"確認" &&
              stats.latest.front().dest.key == S(limited::folder) + f.task);
    }
    CHECK(stats.adds == 2 && stats.changed == 2 && stats.removed == 2);
    task.partial = false;
    CHECK(!record(list, f));
    f.kind = 0;
    CHECK(!valid(f));
    f = {GetCurrentProcessId(), 1, 1, 0};
    CHECK(valid(f));
    f = {GetCurrentProcessId(), 1, 2, 0};
    CHECK(!valid(f));
    f = {GetCurrentProcessId(), 4, 0, 0};
    CHECK(!valid(f));
    f = {GetCurrentProcessId(), 1, 0, 0};
    Receiver r;
    auto target =
        CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr,
                        GetModuleHandleW(nullptr), nullptr);
    CHECK(target && r.begin(target) && !r.connect(f.pid) &&
          !r.receive(f.pid, f));
    Receiver other;
    CHECK(!other.begin(target));
    CHECK(WaitForSingleObject(r.ended, 0) == WAIT_TIMEOUT);
    r.stop();
    DestroyWindow(target);
    std::puts(
        "PASS limited: two exact scopes, divergent views and retry, partial "
        "reporting, invalid input, 6 changes, takeover and unrelated "
        "executable rejected");
}
