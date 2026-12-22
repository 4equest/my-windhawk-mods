// Tooltips, the filter menu and filtering, with a simulated pointer and menu
// selection. A window of the test appears for a few seconds.
#define NOMINMAX
#include <windows.h>
#include "../check.h"
POINT testPos{};
HWND testHit = nullptr;
unsigned picked = 0, menuCalls = 0;

BOOL WINAPI pointerAt(POINT* p) {
    *p = testPos;
    return TRUE;
}

HWND WINAPI targetAt(POINT) {
    return testHit;
}

BOOL WINAPI trackMock(TRACKMOUSEEVENT*) {
    return TRUE;
}

BOOL WINAPI pick(HMENU m, UINT flags, int, int, HWND h, LPTPMPARAMS) {
    ++menuCalls;
    CHECK(h == testHit && (flags & TPM_RETURNCMD));
    CHECK(GetMenuState(m, picked, MF_BYCOMMAND) != UINT(-1));
    return picked;
}

#define GetCursorPos pointerAt
#define WindowFromPoint targetAt
#define TrackMouseEvent trackMock
#define TrackPopupMenuEx pick
#include "assembled.wh.cpp"
#undef GetCursorPos
#undef WindowFromPoint
#undef TrackMouseEvent
#undef TrackPopupMenuEx
using namespace monitor;
using S = std::wstring;

void pump(int duration) {
    auto t = GetTickCount64();
    while (GetTickCount64() - t < (unsigned)duration) {
        MSG msg{};
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        Sleep(4);
    }
}

static S temporary() {
    WCHAR base[MAX_PATH]{};
    const DWORD n = GetTempPathW(MAX_PATH, base);
    CHECK(n && n < MAX_PATH);
    return S(base) + L"startup-change-monitor-lock-" +
           std::to_wstring(GetCurrentProcessId());
}

static void checkPathLock() {
    S dir = temporary();
    CHECK(CreateDirectoryW(dir.c_str(), nullptr));
    auto probe = [&]() {
        return CreateFileW(
            dir.c_str(), DELETE,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
            OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    };
    {
        filterFile::Parents parents;
        CHECK(parents.open((dir + L"\\example.exe").c_str()));
        auto h = probe();
        CHECK(h == INVALID_HANDLE_VALUE &&
              GetLastError() == ERROR_SHARING_VIOLATION);
    }
    auto h = probe();
    CHECK(h != INVALID_HANDLE_VALUE);
    CloseHandle(h);
    CHECK(RemoveDirectoryW(dir.c_str()));
    puts("PASS parent lock blocks DELETE until released");
}

static void checkRegistryPaths() {
    using regTree::parse;
    CHECK(
        parse(
            LR"(HKEY_USERS\S-1-5-21-123-101\Software\Microsoft\Windows\CurrentVersion\Run)")
            .size() == 7);
    CHECK(parse(LR"(HKEY_LOCAL_MACHINE\SOFTWARE\Wow6432Node\Classes\テスト 1)")
              .size() == 5);
    CHECK(parse(LR"(HKEY_LOCAL_MACHINE\System\CurrentControlSet\Services\test)")
              .size() == 5);
    for (auto bad :
         {L"", L"test.reg", L"HKLM\\SOFTWARE", L"HKEY_LOCAL_MACHINE\\OTHER",
          L"HKEY_USERS\\nonsid\\SOFTWARE", L"HKEY_USERS\\S-1-5\\SYSTEM",
          L"HKEY_LOCAL_MACHINE\\SYSTEM\\a:b",
          L"HKEY_LOCAL_MACHINE\\SYSTEM\\x\u202ey",
          L"HKEY_LOCAL_MACHINE\\SOFTWARE\\..",
          L"HKEY_LOCAL_MACHINE\\SOFTWARE\\a\" /x",
          L"HKEY_LOCAL_MACHINE\\SOFTWARE\\\\a",
          L"HKEY_LOCAL_MACHINE\\SOFTWARE\\"}) {
        CHECK(parse(bad).empty());
    }
    CHECK(parse(S(L"HKEY_LOCAL_MACHINE\\SOFTWARE\\") + S(1, 0)).empty());
    CHECK(parse(S(L"HKEY_LOCAL_MACHINE\\SOFTWARE\\") + S(256, L'A')).empty());
    puts(
        "PASS registry tree labels, HKU, machine, Unicode, malformed and "
        "unsupported paths");
}

int wmain() {
    g_japanese = true;
    checkRegistryPaths();
    checkPathLock();
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    List l;
    Output o(l, {false, false});
    CHECK(o.init() && o.toolReady && o.tips &&
          GetWindow(o.tips, GW_OWNER) == o.notice);
    auto& s = l.stats;
    auto& rules = s.filter.rules;
    Destination task{Kind::Tasks, L"Tasks", {}, false, false, true};
    const S key = LR"(Microsoft\Windows\UpdateOrchestrator\Schedule Work)";
    auto emit = [&](const S& name, int action) {
        s.label(name, Tasks, action, Tr(Str::TaskScheduler), nullptr, &task);
    };
    const S rule = L"changed\tTask\t\\" + key;
    CHECK(matching::valid(rule) && !matching::valid(L"changed\tTask\tbad"));
    rules.persistent.insert(rule);
    emit(key, 1);
    CHECK(s.edited() == 0 && s.example.empty() && s.latest.size() == 1 &&
          s.history().empty());
    emit(L"Other\\Schedule Work", 1);
    emit(key, 0);
    emit(key, 2);
    emit(L"Microsoft\\Windows\\UpdateOrchestrator\\Schedule Work 2", 1);
    emit(L"microsoft\\windows\\updateorchestrator\\SCHEDULE WORK", 1);
    unsigned a = 1, c = 4, d = 1;
    s.filter.adjust(a, c, d);
    CHECK(a == 1 && c == 2 && d == 1 &&
          s.example.find(L"Windows Update") == S::npos);
    CHECK(s.visible(Tasks) == 4 && s.history().size() == 4 &&
          s.history(true).size() == 6);
    CHECK(s.history()[0].name == L"Schedule Work 2");
    auto h = o.notice;
    testHit = h;
    SetWindowPos(h, HWND_BOTTOM, 80, 75, o.px(552), o.px(518),
                 SWP_NOACTIVATE | SWP_SHOWWINDOW);
    pump(40);
    RECT box{};
    GetClientRect(h, &box);
    int y = o.top() + o.rowHeight() / 2;
    auto hover = [&](int x, int y, int hit, PCWSTR expected) {
        testPos = {x, y};
        ClientToScreen(h, &testPos);
        SendMessageW(h, WM_MOUSEMOVE, 0, MAKELPARAM(x, y));
        pump(345);
        CHECK(o.hot == hit && o.tipVisible && IsWindowVisible(o.tips));
        S rendered;
        for (auto& line : o.hintLines) {
            rendered += line;
        }
        CHECK(rendered.find(expected) != S::npos);
        auto style = GetWindowLongPtrW(o.tips, GWL_EXSTYLE);
        CHECK(!(style & WS_EX_LAYERED) && !(style & WS_EX_TRANSPARENT) &&
              (style & WS_EX_NOACTIVATE));
        RECT b{};
        GetWindowRect(o.tips, &b);
        CHECK(b.right > b.left && b.bottom > b.top && !PtInRect(&b, testPos));
        int width = b.right - b.left, height = b.bottom - b.top;
        auto orig = GetDC(o.tips);
        auto mem = CreateCompatibleDC(orig);
        auto bitmap = CreateCompatibleBitmap(orig, width, height);
        auto prior = SelectObject(mem, bitmap);
        CHECK(PrintWindow(o.tips, mem, 2));
        SelectObject(mem, prior);
        BITMAPINFO bi{};
        auto& hdr = bi.bmiHeader;
        hdr.biSize = sizeof(hdr);
        hdr.biPlanes = 1;
        hdr.biBitCount = 32;
        hdr.biWidth = width;
        hdr.biHeight = -height;
        hdr.biCompression = BI_RGB;
        std::vector<DWORD> pixels(width * height);
        CHECK(GetDIBits(orig, bitmap, 0, height, pixels.data(), &bi,
                        DIB_RGB_COLORS) == height);
        int dark = 0, light = 0;
        for (auto p : pixels) {
            dark += ((p & 0xffffff) == 0x18171a);
            light += ((p & 255) > 210 && ((p >> 8) & 255) > 210 &&
                      ((p >> 16) & 255) > 210);
        }
        printf("painted hit=%d %dx%d opaque-ground=%d light-ink=%d\n", hit,
               width, height, dark, light);
        CHECK(dark > width * height / 2 && light > 3);
        DeleteObject(bitmap);
        DeleteDC(mem);
        ReleaseDC(o.tips, orig);
    };
    hover(o.px(30), o.px(31), Output::Added, L"追加");
    SendMessageW(h, WM_MOUSEMOVE, 0, 0);
    CHECK(!IsWindowVisible(o.tips));
    hover(o.px(90), y, 0, L"Schedule Work 2");
    hover(box.right - o.px(70), y, Output::copyOffset, L"登録先をコピー");
    hover(box.right - o.px(32), o.px(31), Output::Notify, L"通知をテスト");
    hover(box.right - o.px(161), o.px(31), Output::FilterButton, L"フィルター");
    SendMessageW(o.tips, WM_CLOSE, 0, 0);
    CHECK(!o.tipVisible && IsWindow(o.tips));
    hover(o.px(30), o.px(31), Output::Added, L"追加");
    SendMessageW(h, WM_ACTIVATE, WA_INACTIVE, 0);
    CHECK(!IsWindowVisible(o.tips));
    picked = 1;
    o.filterMenu(0);
    CHECK(rules.persistent.size() == 2 && s.history().size() == 3 &&
          s.edited() == 1 && o.hint(0).starts_with(L"削除"));
    CHECK(!o.opening);
    picked = 2;
    o.filterMenu(Output::FilterButton);
    CHECK(o.includeMuted && o.hint(0).find(L"非表示") != S::npos);
    picked = 1;
    o.filterMenu(0);
    CHECK(rules.persistent.size() == 1 && s.edited() == 3);
    picked = 11;
    o.filterMenu(Output::FilterButton);
    CHECK(rules.persistent.empty() && s.edited() == 4 && s.visible(Tasks) == 6);
    Destination wmiEntry;
    wmiEntry.wmi = 0;
    s.label(L"登録 1", Extensions, 1, wmi::label(0), nullptr, &wmiEntry);
    auto ephemeral = rules.identity(s.latest.front());
    o.changeRule(ephemeral);
    CHECK(rules.temporary.size() == 1 && s.latest[0].quiet &&
          rules.persistent.empty());
    Destination reg{Kind::Values, LR"(SOFTWARE\Example)", {}, true, false,
                    true};
    for (int n = 0; n < 4; n++) {
        reg.user = n < 2;
        reg.wow32 = !!(n & 1);
        s.label(L"App", Login, 1, L"Mock", nullptr, &reg);
        if (!n) {
            o.changeRule(rules.identity(s.latest.front()));
        }
        CHECK(s.latest.front().quiet == (n == 0));
    }
    for (int n = 0; n < 120; n++) {
        emit(key, 1);
    }
    CHECK(s.history().size() == 100);
    o.changeRule(rule);
    CHECK(s.history().empty() && s.edited() == 27);
    o.changeRule(rule);
    CHECK(s.history().size() == 100 && s.edited() == 127);
    o.includeMuted = false;
    o.scroll(10);
    CHECK(o.first == 10);
    s.filter.inBatch = {};
    auto other = S(L"changed\tTask\t\\Muted");
    o.changeRule(other);
    o.scroll(10);
    emit(L"Muted", 1);
    o.publish(0, 1, 0);
    CHECK(o.first == 10);
    auto pt = MAKELPARAM(o.px(90), y);
    unsigned calls = menuCalls;
    SendMessageW(h, WM_RBUTTONDOWN, MK_RBUTTON, pt);
    CHECK(o.down == 10 && o.rightDown && GetCapture() == h);
    emit(L"New item", 1);
    o.publish(0, 1, 0);
    CHECK(o.down == Output::None);
    SendMessageW(h, WM_RBUTTONUP, 0, pt);
    CHECK(rules.persistent.size() == 2 && calls == menuCalls);
    ShowWindow(h, SW_HIDE);
    puts(
        "PASS native tooltip text, blank re-entry, adjacent targets, "
        "deactivation, exact rule, counts, mixed events, menu, reveal, undo, "
        "WMI, registry and history bound");
}
