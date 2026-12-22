// Registry and folder watches on a private hive and temporary files, the data
// sent to a skin, and the history window. No real registration is read.
#include "assembled.wh.cpp"
#include "../check.h"
#include <thread>
using namespace monitor;
using S = std::wstring;

Destination wmiEntry(int index) {
    Destination d;
    d.wmi = index;
    return d;
}

double cpu() {
    FILETIME created{}, ended{}, kernel{}, usr{};
    CHECK(
        GetProcessTimes(GetCurrentProcess(), &created, &ended, &kernel, &usr));
    auto n = [](FILETIME t) {
        return (uint64_t(t.dwHighDateTime) << 32) | t.dwLowDateTime;
    };
    return (n(kernel) + n(usr)) / 10000.0;
}

void summary(const Stats& st) {
    printf(
        "added=%u edited=%u removed=%u errors=%u partial=%u signals=%u "
        "batches=%u\n",
        st.adds, st.changed, st.removed, st.errors, st.partial, st.signals,
        st.batches);
}

// A local parser for just the fixed, quoted protocol. No Rainmeter instance,
// notifications, system registrations or command execution are involved.
using SkinFields = std::map<S, S>;

void parseSkin(const S& msg, SkinFields& fields, bool active = true) {
    const S prefix = L"[!SetVariable ", end = L" \"Startup\\Audit\"]";
    size_t pos = 0;
    auto expect = [&](const S& literal) {
        CHECK(msg.compare(pos, literal.size(), literal) == 0);
        pos += literal.size();
    };
    for (auto key : {L"Added", L"Edited", L"Removed", L"Login", L"Tasks",
                     L"Services", L"Extensions", L"Limited"}) {
        expect(prefix + key + L" ");
        if (!active) {
            expect(L"—");
            fields[key] = L"—";
            expect(end);
            continue;
        }
        auto next = msg.find_first_not_of(L"0123456789", pos);
        CHECK(next != S::npos && next > pos);
        fields[key] = msg.substr(pos, next - pos);
        pos = next;
        expect(end);
    }
    expect(prefix + L"Rows ");
    CHECK(pos < msg.size() && msg[pos] >= L'0' && msg[pos] <= L'5');
    fields[L"Rows"] = msg.substr(pos++, 1);
    expect(end);
    for (unsigned i = 1; i <= 5; ++i) {
        for (auto key : {L"LogTime", L"LogAct", L"LogName", L"LogSrc"}) {
            const S field = key + std::to_wstring(i);
            expect(prefix + field + L" \"");
            auto next = msg.find(L'"', pos);
            CHECK(next != S::npos);
            auto value = msg.substr(pos, next - pos);
            CHECK(value.find_first_of(L"[]\"#%$!&'\\/\r\n\t") == S::npos);
            CHECK(key == S(L"LogTime") || value.find(L':') == S::npos);
            fields[field] = value;
            pos = next + 1;
            expect(end);
        }
    }
    expect(L"[!UpdateMeter *" + end + L"[!Redraw" + end);
    CHECK(pos == msg.size() && fields.size() == 29);
}

void exerciseSkin() {
    CHECK(validMeterOwner(42, 42, meterImage));
    CHECK(validMeterOwner(42, 42, LR"(c:\EXAMPLE\RAINMETER.EXE)"));
    CHECK(!validMeterOwner(42, 43, meterImage) &&
          !validMeterOwner(0, 0, meterImage));
    CHECK(!validMeterOwner(42, 42, nullptr) &&
          !validMeterOwner(42, 42, LR"(C:\Rainmeter.exe)"));
    CHECK(!validMeterOwner(42, 42, LR"(C:\Example\Rainmeter.exe.old)"));
    CHECK(!ownerOf(nullptr));
    SkinFields data;
    bool showNames = true;
    Stats s;
    auto verifyEmptyFrom = [&](unsigned first) {
        for (unsigned i = first; i <= 5; ++i) {
            for (auto key : {L"LogTime", L"LogAct", L"LogName", L"LogSrc"}) {
                CHECK(data.at(key + std::to_wstring(i)).empty());
            }
        }
    };
    auto render = [&] {
        parseSkin(counters(s, showNames), data);
        CHECK(data.at(L"Rows") ==
              std::to_wstring(std::min<size_t>(5, s.latest.size())));
        verifyEmptyFrom(static_cast<unsigned>(s.latest.size() + 1));
    };
    render();
    CHECK(s.latest.empty() && !s.adds && !s.changed && !s.removed);
    s.label(L"テスト-Run_2.lnk", Login, 0, L"個人 スタートアップ");
    s.latest[0].seconds = 86399;
    render();
    CHECK(data.at(L"LogName1") == L"テスト-Run_2" &&
          data.at(L"LogAct1") == L"追加" &&
          data.at(L"LogSrc1") == L"ログオン" &&
          data.at(L"LogTime1") == L"23:59:59");
    s.label(L"PrivateFolder\\Office 更新タスク", Tasks, 1,
            Tr(Str::TaskScheduler));
    render();
    CHECK(data.at(L"LogName1") == L"Office 更新タスク" &&
          data.at(L"LogSrc1") == Tr(Str::TaskScheduler) &&
          data.at(L"LogAct1") == L"変更" && data.at(L"LogAct2") == L"追加");
    s.label(L"MockService", Services, 2, L"PC サービス", L"手動");
    auto& r = s.latest.front();
    // Presentation strings must not be used as input to a skin command.
    r.action = r.source = r.time = L"UNTRUSTED][!Test";
    s.example = r.source;
    render();
    CHECK(data.at(L"LogName1") == L"MockService" &&
          data.at(L"LogSrc1") == L"サービス" &&
          data.at(L"LogAct1") == L"削除" && data.at(L"LogAct3") == L"追加");
    CHECK(data.at(L"Added") == L"1" && data.at(L"Edited") == L"1" &&
          data.at(L"Removed") == L"1");
    showNames = false;
    render();
    CHECK(data.at(L"LogName1") == L"登録サービス" &&
          data.at(L"LogName2") == L"登録タスク" &&
          data.at(L"LogName3") == L"ログオン項目");
    showNames = true;
    const auto binding = wmiEntry(1);
    s.label(L"登録 42", Extensions, 1, wmi::label(1), nullptr, &binding);
    render();
    CHECK(data.at(L"LogSrc1") == L"WMI" && data.at(L"LogName1") == L"登録 42" &&
          data.at(L"LogAct3") == L"変更" && data.at(L"Added") == L"1");
    showNames = false;
    render();
    CHECK(data.at(L"LogName1") == L"登録拡張");
    showNames = true;
    s.label(L"Driver5", Drivers, 0, L"PC ドライバー");
    render();
    CHECK(data.at(L"LogName1") == L"Driver5" &&
          data.at(L"LogName5") == L"テスト-Run_2" &&
          data.at(L"LogAct5") == L"追加" &&
          data.at(L"LogTime5") == L"23:59:59");
    s.label(L"App6", Login, 2, L"個人 Run");
    render();
    CHECK(s.latest.size() == 6 && data.at(L"LogName1") == L"App6" &&
          data.at(L"LogName2") == L"Driver5" &&
          data.at(L"LogName3") == L"登録 42" &&
          data.at(L"LogName4") == L"MockService" &&
          data.at(L"LogName5") == L"Office 更新タスク");
    showNames = false;
    render();
    CHECK(data.at(L"LogName4") == L"登録サービス" &&
          data.at(L"LogName5") == L"登録タスク");
    showNames = true;
    for (auto name : {L"UNTRUSTED][!Test",
                      L"tag#value",
                      L"x\"y",
                      L"%Env%",
                      L"$(text)",
                      L"(1+1)",
                      L"x\ry",
                      L"x\ny",
                      L"x\ty",
                      L"x\u202Ey",
                      L"c:\\hidden\\file",
                      L"//hidden/file",
                      L"user@host",
                      L"tool -argument",
                      L"tool.exe",
                      L"<name>",
                      L"foo&bar",
                      L"[Nested]",
                      L" trailing",
                      L"leading ",
                      L"A  B",
                      L"A -B",
                      L"A- B",
                      L"A _B",
                      L"A　B",
                      L"登録 2#foo",
                      L"アイテム;別",
                      L"folder\\hidden",
                      L"..",
                      L""}) {
        s.label(name, Services, 1, L"PC サービス");
        render();
        CHECK(data.at(L"LogName1") == L"登録サービス");
    }
    for (auto name : {L"C:\\hidden\\leaf", L"\\\\network\\item",
                      L"..\\relative\\test", L"relative\\[Test]"}) {
        s.label(name, Tasks, 1, Tr(Str::TaskScheduler));
        render();
        CHECK(data.at(L"LogName1") == L"登録タスク");
    }
    s.label(S(49, L'A'), Drivers, 0, L"PC サービス");
    render();
    CHECK(data.at(L"LogSrc1") == L"ドライバー" &&
          data.at(L"LogName1") == L"登録ドライバー");
    // Stop with populated rows. Counts become unavailable and layout height is
    // zero.
    parseSkin(counters(s, true, false), data, false);
    CHECK(data.at(L"Rows") == L"0" && data.at(L"Added") == L"—" &&
          data.at(L"Limited") == L"—");
    verifyEmptyFrom(1);
    {
        const S folder = LR"(Microsoft\Windows\UpdateOrchestrator)";
        const S key = folder + L"\\Schedule Work";
        Stats tasks;
        Map before{{key, {Tasks, 10}}}, after{{key, {Tasks, 20}}};
        tasks.diff(before, before, false, Tr(Str::TaskScheduler));
        CHECK(tasks.latest.empty());
        tasks.diff(before, after, false, Tr(Str::TaskScheduler));
        CHECK(tasks.changed == 1 && tasks.latest.size() == 1 &&
              tasks.latest[0].name == L"Schedule Work" &&
              tasks.latest[0].taskFolder == folder &&
              tasks.latest[0].source ==
                  L"タスク スケジューラ · Windows Update");
        CHECK(S(Tr(Str::TaskChangeHint)).find(L"定義が更新") != S::npos);
        auto packet = counters(tasks, true);
        parseSkin(packet, data);
        CHECK(data.at(L"LogName1") == L"Schedule Work" &&
              data.at(L"LogSrc1") == TaskAreaName(3) &&
              packet.find(L"UpdateOrchestrator") == S::npos);
        parseSkin(counters(tasks, false), data);
        CHECK(data.at(L"LogName1") == L"登録タスク" &&
              data.at(L"LogSrc1") == TaskAreaName(3));
        tasks.label(L"microsoft\\windows\\updateorchestrator\\child\\Example",
                    Tasks, 0, Tr(Str::TaskScheduler));
        CHECK(tasks.latest.front().source == TaskAreaName(3));
        tasks.label(
            L"Microsoft\\Windows\\UpdateOrchestratorMock\\Schedule Work", Tasks,
            2, Tr(Str::TaskScheduler));
        CHECK(tasks.latest.front().source == TaskAreaName(2));
        tasks.label(L"Microsoft\\Office\\Example", Tasks, 1,
                    Tr(Str::TaskScheduler));
        CHECK(tasks.latest.front().source == TaskAreaName(1));
        tasks.label(L"Schedule Work", Tasks, 1, Tr(Str::TaskScheduler));
        CHECK(tasks.latest.front().source == Tr(Str::TaskScheduler) &&
              tasks.latest.front().taskFolder == L"ライブラリ直下");
        tasks.label(S(130, L'A') + L"\\private][!Test\\Schedule Work", Tasks, 0,
                    Tr(Str::TaskScheduler));
        CHECK(tasks.latest.front().name == L"Schedule Work" &&
              tasks.latest.front().taskFolder.ends_with(L"…"));
        tasks.latest.front().source = L"private][!Test";
        packet = counters(tasks, true);
        parseSkin(packet, data);
        CHECK(packet.find(L"private") == S::npos &&
              packet.find(L"UpdateOrchestrator") == S::npos &&
              data.at(L"LogSrc1") == Tr(Str::TaskScheduler) &&
              data.at(L"LogName1") == L"Schedule Work");
        puts(
            "PASS task folder classification, exact prefix, registration leaf, "
            "update timestamp, fixed skin labels");
    }
    render();
    CHECK(data.at(L"Rows") == L"5");
    // A fresh monitoring session sends zeroes, never a synthetic start row.
    parseSkin(counters(Stats{}, showNames), data);
    CHECK(data.at(L"Rows") == L"0" && data.at(L"Added") == L"0" &&
          data.at(L"Edited") == L"0" && data.at(L"Removed") == L"0");
    verifyEmptyFrom(1);
    puts(
        "PASS isolated skin: owner/path, 8 counters, Rows=0..5, 5 change rows, "
        "ordering, redaction, allowlist, stop and clear all 20 fields");
}

LRESULT CALLBACK Receive(HWND w, UINT msg, WPARAM a, LPARAM l) {
    if (msg == WM_COPYDATA) {
        auto d = (COPYDATASTRUCT*)l;
        CHECK(d->dwData == 1 && d->cbData > 0);
        S b = (PCWSTR)d->lpData;
        CHECK((b.size() + 1) * sizeof(WCHAR) == d->cbData);
        SkinFields data;
        parseSkin(b, data);
        CHECK(data.at(L"Rows") == L"5" && data.at(L"LogAct1") == L"削除" &&
              data.at(L"LogAct3") == L"削除");
        CHECK(data.at(L"LogAct4") == L"変更" && data.at(L"LogAct5") == L"追加");
        CHECK(b.find(L"Added 3 ") != S::npos &&
              b.find(L"Startup\\Audit") != S::npos &&
              b.find(L"UNTRUSTED") == S::npos);
        SetWindowLongPtrW(w, GWLP_USERDATA, 1);
        return TRUE;
    }
    return DefWindowProcW(w, msg, a, l);
}

// Call with the exercise's private, process-only RegLoadAppKey handle.
// The library of a shared service counts, and the copies of per-user services
// don't.
void exerciseServices(HKEY app) {
    auto add = [&](PCWSTR name, DWORD type) {
        HKEY key = nullptr;
        const S path = S(L"ServiceFixture\\") + name;
        CHECK(RegCreateKeyExW(app, path.c_str(), 0, nullptr, 0, KEY_ALL_ACCESS,
                              nullptr, &key, nullptr) == ERROR_SUCCESS);
        const DWORD start = SERVICE_AUTO_START;
        CHECK(!RegSetValueExW(key, L"Start", 0, REG_DWORD, (const BYTE*)&start,
                              sizeof(start)));
        CHECK(!RegSetValueExW(key, L"Type", 0, REG_DWORD, (const BYTE*)&type,
                              sizeof(type)));
        RegCloseKey(key);
        return path;
    };
    const S shared = add(L"Shared", SERVICE_WIN32_SHARE_PROCESS);
    List l;
    l.add(L"ServiceFixture", Kind::Services, app, 0, Services);
    auto& w = *l.rows.front();
    CHECK(w.state.size() == 1);
    for (PCWSTR library : {L"C:\\a.dll", L"C:\\b.dll"}) {
        CHECK(!RegSetKeyValueW(app, (shared + L"\\Parameters").c_str(),
                               L"ServiceDll", REG_EXPAND_SZ, library,
                               DWORD(wcslen(library) + 1) * sizeof(WCHAR)));
        CHECK(w.scan(&l.stats));
    }
    CHECK(l.stats.changed == 2 && l.stats.adds == 0);
    CHECK(w.scan(&l.stats) && l.stats.changed == 2);

    add(L"Shared_1a2b3", SERVICE_WIN32_SHARE_PROCESS | 0xC0);
    CHECK(w.scan(&l.stats) && l.stats.adds == 0 && l.stats.latest.size() == 2);
    add(L"Template", SERVICE_WIN32_SHARE_PROCESS | 0x40);
    CHECK(w.scan(&l.stats) && l.stats.adds == 1);
    std::puts("PASS ServiceDll and per-user services");
}

// Win32 can't create names that contain NUL, but malware does so to hide.
void exerciseNul(HKEY app) {
    struct Unicode {
        USHORT length, maximum;
        PCWSTR buffer;
    };
    using SetValue =
        LONG(NTAPI*)(HANDLE, const Unicode*, ULONG, ULONG, const void*, ULONG);
    const auto set = reinterpret_cast<SetValue>(reinterpret_cast<void*>(
        GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtSetValueKey")));
    CHECK(set);
    HKEY key = nullptr;
    CHECK(!RegCreateKeyExW(app, L"NulFixture", 0, nullptr, 0, KEY_ALL_ACCESS,
                           nullptr, &key, nullptr));
    List l;
    l.add(L"NulFixture", Kind::Values, app);
    auto& w = *l.rows.front();
    auto put = [&](const S& name) {
        const Unicode text{USHORT(name.size() * sizeof(WCHAR)),
                           USHORT(name.size() * sizeof(WCHAR)), name.data()};
        const DWORD data = 1;
        CHECK(set(key, &text, 0, REG_DWORD, &data, sizeof(data)) >= 0);
        CHECK(w.scan(&l.stats));
    };
    put(L"Name");
    put(S(L"Name\0one", 8));
    put(S(L"Name\0two", 8));
    CHECK(l.stats.adds == 3 && w.state.size() == 3);
    CHECK(l.stats.latest.front().name.find(L'\0') == S::npos &&
          l.stats.latest.front().name.find(L"two") != S::npos);
    RegCloseKey(key);
    std::puts("PASS value names with NUL");
}

void exerciseWatch(HKEY app) {
    CHECK(app && app != HKEY_CURRENT_USER && app != HKEY_LOCAL_MACHINE);
    auto create = [&](PCWSTR path) {
        HKEY k = nullptr;
        CHECK(RegCreateKeyExW(app, path, 0, nullptr, 0, KEY_ALL_ACCESS, nullptr,
                              &k, nullptr) == ERROR_SUCCESS);
        return k;
    };
    auto set = [](HKEY k, PCWSTR name, DWORD value) {
        CHECK(RegSetValueExW(k, name, 0, REG_DWORD, (const BYTE*)&value,
                             sizeof(value)) == ERROR_SUCCESS);
    };
    auto update = [](List& l) {
        CHECK(l.rows.size() == 1);
        auto& w = *l.rows.front();
        CHECK(w.live && WaitForSingleObject(w.signal, 1500) == WAIT_OBJECT_0);
        CHECK(w.arm() || w.open());
        CHECK(w.scan(&l.stats) && !w.partial);
    };
    {
        auto k = create(L"WatchFixtureMock\\Group\\Example");
        set(k, L"LoadBehavior", 3);
        set(k, L"", 1);
        List l;
        l.add(L"WatchFixtureMock\\Group", Kind::Subkeys, app, 0, Extensions,
              L"Mock Office");
        CHECK(!l.stats.errors && l.rows.front()->state.size() == 1 &&
              l.rows.front()->sourceLabel == L"Mock Office");
        set(k, L"LoadBehavior", 2);
        update(l);
        CHECK(l.stats.changed == 1 && l.stats.kinds[Extensions] == 1);
        set(k, L"LoadBehavior",
            2);  // Some systems suppress notifications for identical data.
        CHECK(l.rows.front()->scan(&l.stats) && l.stats.changed == 1);
        set(k, L"", 2);
        update(l);
        CHECK(l.stats.changed == 2);
        CHECK(RegDeleteValueW(k, L"LoadBehavior") == ERROR_SUCCESS);
        update(l);
        CHECK(l.stats.changed == 3 && !l.stats.adds && !l.stats.removed);
        RegCloseKey(k);
    }
    {
        auto k = create(L"WatchFixtureMock\\Services\\Example");
        set(k, L"Start", SERVICE_AUTO_START);
        set(k, L"Type", SERVICE_WIN32_OWN_PROCESS);
        auto image = [&](DWORD type) {
            static constexpr WCHAR mock[] = L"mock-data-only";
            CHECK(RegSetValueExW(k, L"ImagePath", 0, type, (const BYTE*)mock,
                                 sizeof(mock)) == ERROR_SUCCESS);
        };
        image(REG_SZ);
        List l;
        l.add(L"WatchFixtureMock\\Services", Kind::Services, app, 0, Services,
              L"Mock Service");
        CHECK(!l.stats.errors && l.rows.front()->state.size() == 1);
        set(k, L"DelayedAutoStart", 0);
        update(l);
        CHECK(!l.stats.changed);
        set(k, L"DelayedAutoStart", 1);
        update(l);
        CHECK(l.stats.changed == 1);
        image(REG_EXPAND_SZ);
        update(l);
        CHECK(l.stats.changed == 2);
        CHECK(RegDeleteValueW(k, L"DelayedAutoStart") == ERROR_SUCCESS);
        update(l);
        CHECK(l.stats.changed == 3 && !l.stats.adds && !l.stats.removed);
        RegCloseKey(k);
    }
    {
        auto k = create(L"WatchFixtureMock\\Mixed");
        set(k, L"Other", 1);
        set(k, L"Observe", 1);
        List l;
        l.add(L"WatchFixtureMock\\Mixed", Kind::Values, app, 0, Login,
              L"Mock Mixed", {L"Observe"});
        CHECK(l.rows.front()->state.size() == 1 &&
              l.rows.front()->state.contains(L"Observe"));
        set(k, L"Other", 2);
        update(l);
        CHECK(!l.stats.changed);
        set(k, L"Observe", 2);
        update(l);
        CHECK(l.stats.changed == 1);
        RegCloseKey(k);
    }
    {
        const auto path = L"WatchFixtureMock\\Intermediate\\LateChild";
        List l;
        l.add(path, Kind::Values, app, 0, Login, L"Mock Late");
        auto& w = *l.rows.front();
        CHECK(w.missing && !l.stats.errors);
        auto parent = create(L"WatchFixtureMock\\Intermediate");
        update(l);
        CHECK(w.missing && !l.stats.adds);
        auto k = create(path);
        set(k, L"First", 1);
        update(l);
        CHECK(!w.missing && l.stats.adds == 1);
        set(k, L"First", 2);
        update(l);
        CHECK(l.stats.changed == 1);
        RegCloseKey(k);
        CHECK(RegDeleteKeyW(parent, L"LateChild") == ERROR_SUCCESS);
        update(l);
        CHECK(w.missing && l.stats.removed == 1);
        k = create(path);
        set(k, L"Second", 1);
        update(l);
        CHECK(!w.missing && l.stats.adds == 2);
        set(k, L"Second", 2);
        update(l);
        CHECK(l.stats.changed == 2);
        RegCloseKey(k);
        RegCloseKey(parent);
    }
    {
        List l;
        l.add(LR"(\\mock.invalid\excluded)",
              Kind::Startup);  // rejected by syntax, no network call
        CHECK(l.rows.empty() && l.stats.excluded == 1);
        for (unsigned i = 0; i < watchLimit + 1; ++i) {
            l.add(L"WatchFixtureMock\\Mixed", Kind::Values, app);
        }
        CHECK(l.rows.size() == watchLimit && l.stats.excluded == 2 &&
              l.stats.errors == 2);
        auto k = create(L"WatchFixtureMock\\Mixed");
        auto cancel = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        CHECK(cancel);
        set(k, L"change", 99);
        loop(
            l, cancel, [](const Stats&, unsigned, unsigned, unsigned) {}, 1300);
        CHECK(l.stats.adds == watchLimit);
        set(k, L"change", 100);
        loop(
            l, cancel, [](const Stats&, unsigned, unsigned, unsigned) {}, 1300);
        CHECK(l.stats.changed == watchLimit);
        CHECK(RegDeleteValueW(k, L"change") == ERROR_SUCCESS);
        loop(
            l, cancel, [](const Stats&, unsigned, unsigned, unsigned) {}, 1300);
        CHECK(l.stats.removed == watchLimit);
        set(k, L"shutdown", 1);  // queued wakes must be drained on teardown
        RegCloseKey(k);
        CloseHandle(cancel);
    }
    exerciseServices(app);
    exerciseNul(app);
    std::puts(
        "PASS direct child values, filtered values, service delay/type, "
        "recreate, watch limits");
}

void exerciseHistory(HANDLE stop) {
    List l;
    auto& s = l.stats;
    Map changed{{L"Example", {Login, 43, true}}};
    s.scope = L"URun";
    s.diff({}, changed, false, L"個人 Run");
    s.diff({}, changed, true, L"承認");
    CHECK(s.adds == 1 && s.changed == 0);
    s.scope = L"MRun";
    s.diff({}, changed, true, L"PC 承認");
    CHECK(s.changed == 1);
    s.registrations.clear();
    s.diff(changed, {}, true, L"PC 承認");
    CHECK(s.changed == 2);
    s.label(L"device", Drivers, 1, L"PC サービス");
    CHECK(s.latest[0].source == L"PC ドライバー");
    for (unsigned i = 0; i < 104; i++) {
        s.label(L"Example \n\t \u202e" + std::to_wstring(i), Tasks, 0,
                Tr(Str::TaskScheduler));
    }
    CHECK(s.latest.size() == 100 && s.latest[0].name.ends_with(L"103"));
    CHECK(s.latest[0].name.find_first_of(L"\t\n\u202e") == S::npos);
    CHECK(shortName(S(71, L'X') + L"\U0001F604").size() == 72);
    ResetEvent(stop);
    {
        Output o(l, {false, false});
        o.quitEvent = stop;
        CHECK(o.init());
        o.publish(0, 0, 0);
        auto tid = GetWindowThreadProcessId(o.notice, nullptr);
        CHECK(tid == GetCurrentThreadId());
        CHECK(PostMessageW(o.notice, WM_KEYDOWN, VK_END, 0));
        loop(l, stop, [](const Stats&, unsigned, unsigned, unsigned) {}, 60);
        CHECK(o.first > 0);
        CHECK(PostMessageW(o.notice, WM_KEYDOWN, VK_HOME, 0));
        loop(l, stop, [](const Stats&, unsigned, unsigned, unsigned) {}, 60);
        CHECK(!o.first);
        CHECK(o.notice && !IsWindowVisible(o.notice));
        o.reader.job = std::make_shared<wmi::Job>();
        auto& job = *o.reader.job;
        auto deliver = [&](bool complete, uint64_t id, uint64_t rev) {
            job.pending = {};
            for (auto& part : job.pending) {
                part.complete = true;
            }
            job.pending[0].complete = complete;
            if (id) {
                job.pending[0].rows.emplace(id, rev);
            }
            job.available = true;
            SendMessageW(o.notice, wmi::completed, 0, 0);
        };
        auto n = s.adds, c = s.changed, d = s.removed;
        auto w =
            std::make_unique<Watch>(L"Mock", Kind::Values, nullptr, 0, Login);
        w->partial = true;
        l.rows.push_back(std::move(w));
        deliver(true, 1, 2);
        CHECK(s.adds == n && s.partial == 1);
        deliver(false, 0, 0);
        CHECK(s.partial == 2 && s.removed == d && s.wmiLimited == 1);
        SendMessageW(o.notice, wmi::completed, 0, 0);
        deliver(true, 1, 3);
        CHECK(s.partial == 1 && s.changed == c + 1);
        deliver(true, 0, 0);
        deliver(true, 2, 4);
        CHECK(s.adds == n + 1 && s.removed == d + 1 && s.changed == c + 1);
        CHECK(s.latest[0].source == wmi::label(0) &&
              counters(s, o.pref.show).find(L"Extensions ") != S::npos);
        printf(
            "PASS WMI baseline, partial, duplicate, recovery, change, removal "
            "and addition\n");
    }
    CHECK(!FindWindowW(kWindowClass, nullptr) ||
          GetWindowThreadProcessId(FindWindowW(kWindowClass, nullptr),
                                   nullptr) != GetCurrentThreadId());
    printf(
        "PASS isolated history, duplicate approval merge, group labels, "
        "scrolling and message wait\n");
}

void exercise(HANDLE stop) {
    wchar_t temp[MAX_PATH]{};
    DWORD n = GetTempPathW(MAX_PATH, temp);
    CHECK(n > 0 && n < MAX_PATH);
    S dir = S(temp) + L"startup-change-monitor-" +
            std::to_wstring(GetCurrentProcessId()) + L"-" +
            std::to_wstring(GetTickCount64());
    CHECK(CreateDirectoryW(dir.c_str(), nullptr));
    S hive = dir + L"\\test.hiv", files = dir + L"\\files";
    CHECK(CreateDirectoryW(files.c_str(), nullptr));
    HKEY app = nullptr, k = nullptr;
    auto rc = RegLoadAppKeyW(hive.c_str(), &app, KEY_ALL_ACCESS,
                             REG_PROCESS_APPKEY, 0);
    if (rc) {
        printf("private hive failed %ld\n", rc);
    }
    CHECK(rc == ERROR_SUCCESS && app);
    CHECK(RegCreateKeyExW(app, L"IsolatedFixture", 0, nullptr, 0,
                          KEY_ALL_ACCESS, nullptr, &k,
                          nullptr) == ERROR_SUCCESS);
    HANDLE step = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    CHECK(step);
    {
        List l;
        l.add(L"IsolatedFixture", Kind::Values, app);
        l.add(L"IsolatedFixture\\InitiallyMissing", Kind::Values, app);
        l.add(files, Kind::Startup);
        CHECK(l.rows.size() == 3 && l.rows[1]->missing);
        l.rows[2]->retry =
            GetTickCount64() +
            600;  // retry due while the first batch is still settling
        auto begin = GetTickCount64();
        double c = cpu();
        std::thread changes([&] {
            auto next = [&] {
                CHECK(WaitForSingleObject(step, 3500) == WAIT_OBJECT_0);
            };
            auto put = [&](HKEY key, DWORD d) {
                CHECK(RegSetValueExW(key, L"UNTRUSTED][!Test", 0, REG_DWORD,
                                     (BYTE*)&d, 4) == ERROR_SUCCESS);
            };
            auto remove = [&](HKEY key) {
                CHECK(RegDeleteValueW(key, L"UNTRUSTED][!Test") ==
                      ERROR_SUCCESS);
            };
            next();
            Sleep(510);
            S file = files + L"\\empty.mock";
            auto f = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr,
                                 CREATE_NEW, 0, nullptr);
            CHECK(f != INVALID_HANDLE_VALUE);
            CloseHandle(f);
            put(k, 1);
            HKEY child = nullptr;
            CHECK(RegCreateKeyExW(k, L"InitiallyMissing", 0, nullptr, 0,
                                  KEY_ALL_ACCESS, nullptr, &child,
                                  nullptr) == ERROR_SUCCESS);
            put(child, 2);
            next();
            for (DWORD i = 3; i <= 200; i++) {
                put(k, i);
            }
            next();
            remove(k);
            remove(child);
            CHECK(DeleteFileW(file.c_str()));
            next();
            RegCloseKey(child);
            SetEvent(stop);
        });
        int stage = 0;
        loop(
            l, stop,
            [&](const Stats& s, unsigned n, unsigned ch, unsigned del) {
                if (stage == 0) {
                    CHECK(!n && !s.adds);
                }
                if (stage == 1) {
                    CHECK(n == 3 && s.adds == 3 && !s.changed && !s.removed);
                    CHECK(GetTickCount64() - begin >= 890);
                    printf(
                        "first diff after %llu ms (including 510ms pre-idle)\n",
                        GetTickCount64() - begin);
                }
                if (stage == 2) {
                    CHECK(!n && ch == 1 && !del && s.adds == 3 &&
                          s.changed == 1);
                }
                if (stage == 3) {
                    CHECK(s.removed == 3 && del == 3 && !n);
                }
                ++stage;
                SetEvent(step);
            },
            9000);
        changes.join();
        summary(l.stats);
        CHECK(stage == 4 && !l.stats.errors);
        CHECK(l.stats.latest.size() == 7 &&
              l.stats.latest[3].action.find(L"変更") != S::npos &&
              l.stats.latest.front().action.find(L"削除") != S::npos);
        printf("exercise CPU including fixture %.3f ms\n", cpu() - c);
        WNDCLASSW wc{};
        wc.lpfnWndProc = Receive;
        wc.lpszClassName = L"StartupChangeMonitorTestReceiver";
        wc.hInstance = GetModuleHandle(nullptr);
        CHECK(RegisterClassW(&wc));
        auto hwnd =
            CreateWindowExW(0, wc.lpszClassName, L"", 0, 0, 0, 0, 0,
                            HWND_MESSAGE, nullptr, wc.hInstance, nullptr);
        l.stats.example = L"UNTRUSTED";
        CHECK(hwnd && sendCounts(hwnd, l.stats, true) &&
              GetWindowLongPtrW(hwnd, GWLP_USERDATA) == 1);
        DestroyWindow(hwnd);
    }
    {
        HKEY service = nullptr;
        CHECK(RegCreateKeyExW(k, L"TestService", 0, nullptr, 0, KEY_ALL_ACCESS,
                              nullptr, &service, nullptr) == ERROR_SUCCESS);
        auto set = [&](PCWSTR name, DWORD v) {
            CHECK(RegSetValueExW(service, name, 0, REG_DWORD, (BYTE*)&v,
                                 sizeof(v)) == ERROR_SUCCESS);
        };
        set(L"Start", 3);
        set(L"Type", 16);
        List l;
        l.add(L"IsolatedFixture", Kind::Services, app);
        CHECK(l.rows.size() == 1 && l.rows.front()->state.size() == 1);
        auto& w = *l.rows.front();
        for (auto v : {2u, 1u, 3u}) {
            set(L"Start", v);
            CHECK(WaitForSingleObject(w.signal, 1500) == WAIT_OBJECT_0 &&
                  w.arm() && w.scan(&l.stats));
        }
        CHECK(l.stats.changed == 3 && l.stats.adds == 0 &&
              l.stats.removed == 0);
        CHECK(l.stats.latest.front().source.ends_with(L"手動"));
        set(L"Start", 4);
        CHECK(WaitForSingleObject(w.signal, 1500) == WAIT_OBJECT_0 && w.arm() &&
              w.scan(&l.stats));
        CHECK(l.stats.changed == 4 &&
              l.stats.latest.front().source.ends_with(L"無効"));
        set(L"Start", 2);
        CHECK(WaitForSingleObject(w.signal, 1500) == WAIT_OBJECT_0 && w.arm() &&
              w.scan(&l.stats));
        CHECK(l.stats.changed == 5 &&
              l.stats.latest.front().source.ends_with(L"自動"));
        Stats status;
        Map inactive{{L"a", {Login, 1}}}, active{{L"a", {Login, 2}}};
        status.diff(inactive, active, true);
        status.diff(active, {}, true);
        CHECK(status.changed == 2 && !status.removed);
        Map before{{L"Known", {Services, 5}}};
        Map after{{L"Known", {Services, 6}},
                  {L"hidden\\Task", {Tasks, 1}},
                  {L"New", {Login, 2}},
                  {L"Unknown", {Services, 2}}};
        seedRestored(before, after, {L"HIDDEN\\", L"Unknown", L"Known"});
        Stats result;
        result.diff(before, after);
        CHECK(result.adds == 1 && result.changed == 1 && result.removed == 0);
        CHECK(!covered(L"UnknownEx", L"Unknown") &&
              !covered(L"hidden2\\t", L"hidden\\"));
        RegCloseKey(service);
    }
    {
        List l;
        S late = files + L"\\late";
        l.add(late, Kind::Startup);
        CHECK(l.rows.size() == 1 && !l.rows[0]->initialized &&
              l.rows[0]->retry);
        CHECK(CreateDirectoryW(late.c_str(), nullptr));
        auto path = late + L"\\existing.mock";
        auto f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
                             CREATE_NEW, 0, nullptr);
        CHECK(f != INVALID_HANDLE_VALUE);
        CloseHandle(f);
        ResetEvent(stop);
        loop(l, stop, [](const Stats&, unsigned, unsigned, unsigned) {}, 1400);
        CHECK(l.rows[0]->initialized && l.rows[0]->state.size() == 1 &&
              !l.stats.adds && !l.stats.partial);
        CHECK(counters(l.stats, false).find(L"Limited 0 ") != S::npos);
        l.rows.clear();
        CHECK(DeleteFileW(path.c_str()) && RemoveDirectoryW(late.c_str()));
    }
    {
        List l;
        for (unsigned i = 0; i < directCount; ++i) {
            l.add(L"IsolatedFixture", Kind::Values, app);
        }
        l.add(files, Kind::Startup);
        CHECK(l.rows.back()->pooled && l.extra.handle);
        ResetEvent(stop);
        S item = files + L"\\isolated.tmp";
        auto f = CreateFileW(item.c_str(), GENERIC_WRITE, 0, nullptr,
                             CREATE_NEW, 0, nullptr);
        CHECK(f != INVALID_HANDLE_VALUE);
        CloseHandle(f);
        loop(l, stop, [](const Stats&, unsigned, unsigned, unsigned) {}, 850);
        CHECK(l.stats.adds == 1);
        for (int i = 0; i < 25; i++) {
            f = CreateFileW(item.c_str(), GENERIC_WRITE, 0, nullptr,
                            OPEN_EXISTING, 0, nullptr);
            CHECK(f != INVALID_HANDLE_VALUE);
            DWORD bytes = 0;
            CHECK(WriteFile(f, &i, sizeof i, &bytes, nullptr) &&
                  bytes == sizeof i);
            CloseHandle(f);
        }
        loop(l, stop, [](const Stats&, unsigned, unsigned, unsigned) {}, 850);
        CHECK(l.stats.changed == 1);
        CHECK(DeleteFileW(item.c_str()));
        loop(l, stop, [](const Stats&, unsigned, unsigned, unsigned) {}, 850);
        CHECK(l.stats.removed == 1 && !l.stats.errors);
        puts(
            "PASS auxiliary folder wait, batched writes, removal and shutdown");
    }
    exerciseWatch(app);
    CloseHandle(step);
    RegCloseKey(k);
    RegCloseKey(app);
    for (auto suffix : {L"", L".LOG1", L".LOG2"}) {
        S item = hive + suffix;
        if (GetFileAttributesW(item.c_str()) != INVALID_FILE_ATTRIBUTES) {
            CHECK(DeleteFileW(item.c_str()));
        }
    }
    CHECK(RemoveDirectoryW(files.c_str()) && RemoveDirectoryW(dir.c_str()));
    printf(
        "PASS private AppKey, missing key creation, files, burst, inert "
        "counter receiver\n");
}

// Mock registrations only. Never contacts the shell or modifies any
// registration.
void exerciseView() {
    auto before = SetThreadDpiAwarenessContext(
        DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    List l;
    auto& stats = l.stats;
    auto record = [&](Group group, Kind mode, PCWSTR path, PCWSTR name,
                      unsigned action, PCWSTR source) {
        Destination where{mode, path, {}, true, false, true};
        stats.label(name, group, action, source, nullptr, &where);
    };
    record(Tasks, Kind::Tasks, L"Tasks",
           L"Microsoft\\Windows\\Defrag\\ScheduledDefrag", 1,
           Tr(Str::TaskScheduler));
    const auto filter = wmiEntry(0);
    stats.label(L"登録 3", Extensions, 0, wmi::label(0), nullptr, &filter);
    record(Login, Kind::Values,
           LR"(SOFTWARE\Microsoft\Windows\CurrentVersion\Run)", L"OneDrive", 2,
           L"個人 Run");
    record(Services, Kind::Services, LR"(SYSTEM\CurrentControlSet\Services)",
           L"Windows Audio", 1, L"サービス");
    record(Login, Kind::Startup, LR"(C:\Mock\Startup)", L"ウィンドウ設定.lnk",
           0, L"個人 スタートアップ");
    record(Tasks, Kind::Tasks, L"Tasks",
           L"Microsoft\\Windows\\UpdateOrchestrator\\Schedule Work", 1,
           Tr(Str::TaskScheduler));
    for (int i = 0; i < 6; i++) {
        stats.latest[i].time =
            (i == 5 ? S(L"01/01  ") : stats.latest[i].time.substr(0, 7)) +
            L"04:0" + std::to_wstring(8 - i) + L":37";
    }
    stats.partial = 1;
    auto watch =
        std::make_unique<Watch>(L"Tasks", Kind::Tasks, nullptr, 0, Tasks);
    watch->partial = true;
    watch->hidden.push_back(
        L"Microsoft\\Windows\\RemoteApp and Desktop Connections Update\\");
    l.rows.push_back(std::move(watch));
    {
        Output o(l, {false, false});
        CHECK(o.init() && o.gdip && o.tips);
        for (int dpi : {96, 120, 144, 192, 288}) {
            int size = GetSystemMetricsForDpi(SM_CXSMICON, dpi);
            HICON icon = traySymbol(size, pink);
            ICONINFO ii{};
            BITMAP meta{};
            CHECK(icon && GetIconInfo(icon, &ii));
            CHECK(GetObjectW(ii.hbmColor, sizeof(meta), &meta) &&
                  meta.bmWidth == size && meta.bmHeight == size);
            BITMAPINFO bi{};
            auto& hdr = bi.bmiHeader;
            hdr.biSize = sizeof(hdr);
            hdr.biPlanes = 1;
            hdr.biBitCount = 32;
            hdr.biWidth = size;
            hdr.biHeight = -size;
            hdr.biCompression = BI_RGB;
            std::vector<DWORD> pixels(size * size);
            HDC dc = GetDC(nullptr);
            CHECK(GetDIBits(dc, ii.hbmColor, 0, size, pixels.data(), &bi,
                            DIB_RGB_COLORS) == size);
            ReleaseDC(nullptr, dc);
            int clear = 0, lit = 0;
            for (DWORD pixel : pixels) {
                if (!(pixel >> 24)) {
                    ++clear;
                }
                if ((pixel >> 24) > 160 &&
                    ((pixel >> 16) & 255) > (pixel & 255) &&
                    (pixel & 255) > ((pixel >> 8) & 255)) {
                    ++lit;
                }
            }
            CHECK(clear > size && lit > size);
            DeleteObject(ii.hbmColor);
            DeleteObject(ii.hbmMask);
            DestroyIcon(icon);
        }
        auto h = o.notice;
        SetWindowPos(h, nullptr, 0, 0, o.px(552), o.px(518),
                     SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER);
        RECT b{};
        GetClientRect(h, &b);
        int x = o.px(85), y = o.top() + o.rowHeight() / 2;
        CHECK(o.hitAt(x, y) == 0 &&
              o.hitAt(b.right - o.px(70), y) == Output::copyOffset);
        CHECK(o.hint(0).find(L"タスク スケジューラ · Windows Update") !=
              S::npos);
        CHECK(o.hint(Output::Warn).find(L"RemoteApp") != S::npos);
        CHECK(o.sourceIcon(stats.latest[0]) == Symbol::Update &&
              o.sourceIcon(stats.latest[1]) == Symbol::Folder);
        CHECK(o.sourceIcon(stats.latest[4]) == Symbol::Wmi &&
              o.sourceIcon(stats.latest[5]) == Symbol::Task);
        CHECK(location(stats.latest[0]) ==
              LR"(\Microsoft\Windows\UpdateOrchestrator\Schedule Work)");
        CHECK(location(stats.latest[1]) ==
              LR"(C:\Mock\Startup\ウィンドウ設定.lnk)");
        CHECK(
            location(stats.latest[3]) ==
            LR"(HKEY_CURRENT_USER\SOFTWARE\Microsoft\Windows\CurrentVersion\Run)");
        CHECK(location(stats.latest[4]) ==
              LR"(root\subscription  ·  __EventFilter)");
        SendMessageW(h, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y));
        o.scroll(0);
        SendMessageW(h, WM_LBUTTONUP, 0, MAKELPARAM(x, y));
        CHECK(!o.opening);
        o.activate(Output::copyOffset);
        CHECK(!o.opening);
        o.activate(0);
        CHECK(o.opening);
        for (int i = 0; i < 100 && o.opening; ++i) {
            Sleep(5);
            o.complete();
        }
        CHECK(!o.opening && o.route == location(stats.latest[0]));
        o.activate(Output::Dismiss);
        CHECK(o.route.empty());
        for (int next : {int(Output::Dismiss), int(Output::Warn)}) {
            o.activate(0);
            CHECK(o.opening);
            o.activate(next);
            auto prev = o.route;
            for (int i = 0; i < 100 && o.opening; ++i) {
                Sleep(5);
                o.complete();
            }
            CHECK(!o.opening && o.route == prev);
        }
        o.activate(Output::Dismiss);
        SetCapture(h);
        if (GetCapture() == h) {
            o.scroll(0);
            CHECK(GetCapture() == h);
            ReleaseCapture();
        }
        o.hover(1);
        CHECK(o.tipText.find(L"個人 スタートアップ") != S::npos);
    }
    if (before) {
        SetThreadDpiAwarenessContext(before);
    }
    puts(
        "PASS: destination mapping, hover, copy, cancellation, async dispatch "
        "and native rendering");
}

int wmain() {
    g_japanese = true;
    auto stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    CHECK(stop);
    exerciseSkin();
    exercise(stop);
    exerciseHistory(stop);
    exerciseView();
    CloseHandle(stop);
    return 0;
}
