// ==WindhawkMod==
// @id              startallback-taskbar-gaps
// @name            StartAllBack Click-Through Taskbar Gaps
// @name:ja-JP      StartAllBack のタスクバーの隙間をクリック可能に
// @description     Removes the empty areas around the centered buttons of a segmented StartAllBack taskbar, so that clicks reach the windows below
// @description:ja-JP StartAllBack の分割タスクバーで、中央のボタンの左右にある空白を取り除き、背後のウィンドウをクリックできるようにします
// @version         1.0.0
// @author          4equest
// @github          https://github.com/4equest
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -ladvapi32 -lgdi32 -lole32 -loleacc -loleaut32 -luuid
// @license         MIT
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# StartAllBack Click-Through Taskbar Gaps

StartAllBack can split its classic taskbar into segments with centered buttons.
The space between the segments looks empty, but it still belongs to the taskbar
and swallows clicks. This mod cuts these areas out of the taskbar window.
Clicks there go to whatever is behind it.

## Requirements

* [StartAllBack](https://www.startallback.com/). The mod was written for version
  3.9.29. Without StartAllBack it does nothing.
* The classic taskbar with centered icons, divided into segments.
* A horizontal taskbar in a left-to-right layout, with the Start button at the
  left, the task buttons in the center and the notification area at the right.

If the layout isn't recognized, for example when the task buttons need
scrolling, the taskbar is left as it is.

## Notes

* The areas are cut out of the drawing as well, not only of the clicks.
* Toolbars and desk bands on the taskbar are kept.
* The size of the taskbar and the desktop work area don't change.
* If StartAllBack or another program sets its own window region, that one is
  kept.

---

# StartAllBack のタスクバーの隙間をクリック可能に

StartAllBack では、従来のタスクバーを分割して、ボタンを中央に配置できます。分割した
部分の間は何もないように見えますが、実際にはタスクバーの一部なので、クリックしても
背後に届きません。この mod は、その部分をタスクバーのウィンドウから切り抜きます。
クリックは背後にあるウィンドウに届きます。

## 必要なもの

* [StartAllBack](https://www.startallback.com/)。バージョン 3.9.29 に合わせて作成
  しています。StartAllBack がない環境では何もしません。
* アイコンを中央に配置し、分割表示にした従来のタスクバー。
* 左からスタートボタン、タスクボタン、通知領域の順に並ぶ、横向きのタスクバー。

タスクボタンにスクロールが必要な場合など、配置を判別できないときは、タスクバーに
手を加えません。

## 補足

* クリックだけでなく、描画も切り抜かれます。
* タスクバー上のツールバーやデスクバンドは残ります。
* タスクバーの大きさとデスクトップの作業領域は変わりません。
* StartAllBack やほかのプログラムがウィンドウの形を設定した場合は、そちらを優先します。
*/
// ==/WindhawkModReadme==

#include <windhawk_utils.h>

#include <oleacc.h>

#include <algorithm>
#include <array>
#include <cwchar>
#include <map>
#include <set>
#include <vector>

namespace {
struct Span {
    LONG lo, hi;
};
struct Layout {
    RECT bar{};
    HWND buttons{};
    bool (*observe)(HWND) = nullptr;
    LONG start = 0, tray = 0;
    bool ambiguous = false, hasStart = false, hasTray = false;
    std::vector<Span> controls;
};
bool HasClass(HWND h, PCWSTR wanted) {
    WCHAR name[128]{};
    return GetClassNameW(h, name, ARRAYSIZE(name)) && !lstrcmpiW(name, wanted);
}
bool IsTaskbar(HWND h) {
    return HasClass(h, L"Shell_TrayWnd") ||
           HasClass(h, L"Shell_SecondaryTrayWnd");
}
bool IsSegmentedLayout() {
    for (auto [key, expected] :
         {std::pair{L"LegacyTaskbar", 1u}, std::pair{L"TaskbarCenterIcons", 1u},
          std::pair{L"TaskbarOneSegment", 0u}}) {
        DWORD v = 0, size = sizeof(v);
        if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\StartIsBack", key,
                         RRF_RT_REG_DWORD, nullptr, &v,
                         &size) != ERROR_SUCCESS ||
            v != expected)
            return false;
    }
    return true;
}
BOOL CALLBACK CollectControlProc(HWND h, LPARAM p) {
    auto& l = *reinterpret_cast<Layout*>(p);
    if (l.observe && !l.observe(h))
        l.ambiguous = true;
    if (!IsWindowVisible(h))
        return TRUE;
    if (HasClass(h, L"MSTaskListWClass")) {
        if (l.buttons)
            l.ambiguous = true;
        l.buttons = h;
        return TRUE;
    }
    if (HasClass(h, L"ReBarWindow32") || HasClass(h, L"MSTaskSwWClass") ||
        HasClass(h, L"WorkerW"))
        return TRUE;
    RECT r{}, clipped{};
    if (!GetWindowRect(h, &r)) {
        l.ambiguous = true;
        return TRUE;
    }
    if (!IntersectRect(&clipped, &r, &l.bar))
        return TRUE;
    if (HasClass(h, L"Start")) {
        l.start = clipped.right;
        l.hasStart = true;
    }
    if (HasClass(h, L"TrayNotifyWnd")) {
        l.tray = clipped.left;
        l.hasTray = true;
    }
    // Retain real desk bands. They can belong to other processes.
    l.controls.push_back({clipped.left, clipped.right});
    return TRUE;
}
bool IsButtonRole(LONG role) {
    // A grouped task exposes a button menu in place of a plain pushbutton.
    // Keep the entire interactive button row, regardless of the app or group.
    return role == ROLE_SYSTEM_PUSHBUTTON || role == ROLE_SYSTEM_BUTTONMENU ||
           role == ROLE_SYSTEM_BUTTONDROPDOWN ||
           role == ROLE_SYSTEM_SPLITBUTTON ||
           role == ROLE_SYSTEM_BUTTONDROPDOWNGRID;
}
bool GetButtonRow(IAccessible* a, const RECT& bar, Span& out) {
    LONG n = 0, read = 0;
    constexpr LONG limit = 192;
    if (a->get_accChildCount(&n) != S_OK || n <= 0 || n > limit)
        return false;
    std::array<VARIANT, limit> ids{};
    bool ok =
        AccessibleChildren(a, 0, n, ids.data(), &read) == S_OK && read == n;
    out = {bar.right, bar.left};
    for (LONG i = 0; i < n; ++i) {
        VARIANT role{};
        LONG x = 0, y = 0, w = 0, h = 0;
        // Accept only a non-scrolling MSAA button layout.
        if (ok && ids[i].vt == VT_I4 && ids[i].lVal > 0 &&
            a->get_accRole(ids[i], &role) == S_OK && role.vt == VT_I4 &&
            IsButtonRole(role.lVal) &&
            a->accLocation(&x, &y, &w, &h, ids[i]) == S_OK && w > 0 &&
            w <= bar.right - bar.left && h > 0 &&
            h <= bar.bottom - bar.top + 2 && x >= bar.left &&
            x <= bar.right - w && y >= bar.top - 1 && y <= bar.bottom - h + 1) {
            out.lo = std::min<LONG>(out.lo, x);
            out.hi = std::max<LONG>(out.hi, x + w);
        } else
            ok = false;
        VariantClear(&role);
        VariantClear(&ids[i]);
    }
    return ok && out.lo < out.hi;
}
struct Shape {
    // Coordinates are relative to the physical top left of the taskbar.
    LONG width, height, left, begin, end, right;
    bool operator==(const Shape&) const = default;
};
bool PlanShape(const Layout& l, Span row, Shape& out) {
    if (!l.hasStart || !l.hasTray || l.ambiguous || l.start <= l.bar.left ||
        l.tray >= l.bar.right || l.start >= row.lo || row.lo >= row.hi ||
        row.hi >= l.tray)
        return false;
    const LONG w = l.bar.right - l.bar.left, h = l.bar.bottom - l.bar.top;
    if (h <= 0 || w < 5 * h ||
        abs((row.lo - l.bar.left) + (row.hi - l.bar.right)) > h)
        return false;
    LONG left = l.start, right = l.tray;
    for (auto s : l.controls) {
        if (s.hi <= row.lo)
            left = std::max<LONG>(left, s.hi);
        else if (s.lo >= row.hi)
            right = std::min<LONG>(right, s.lo);
        else if (s.lo < row.lo || s.hi > row.hi)
            return false;
    }
    out = {w,
           h,
           left - l.bar.left,
           row.lo - l.bar.left,
           row.hi - l.bar.left,
           right - l.bar.left};
    return left < row.lo || right > row.hi;
}
bool MeasureTaskbar(HWND bar, Shape& out, bool (*observe)(HWND) = nullptr) {
    Layout l{};
    l.observe = observe;
    if (!IsTaskbar(bar) || !IsWindowVisible(bar) ||
        (GetWindowLongW(bar, GWL_EXSTYLE) & WS_EX_LAYOUTRTL) ||
        !GetWindowRect(bar, &l.bar))
        return false;
    EnumChildWindows(bar, CollectControlProc, reinterpret_cast<LPARAM>(&l));
    if (!l.buttons || l.ambiguous || !l.hasStart || !l.hasTray)
        return false;
    IAccessible* a = nullptr;
    if (AccessibleObjectFromWindow(l.buttons, OBJID_CLIENT, IID_PPV_ARGS(&a)) !=
            S_OK ||
        !a)
        return false;
    Span row{};
    const bool valid = GetButtonRow(a, l.bar, row);
    a->Release();
    return valid && PlanShape(l, row, out);
}
struct Region {
    HRGN h;
    explicit Region(HRGN value) : h(value) {}
    Region(const Region&) = delete;
    ~Region() {
        if (h)
            DeleteObject(h);
    }
};
HRGN CreateShapeRegion(Shape s) {
    Region r(CreateRectRgn(0, 0, s.left, s.height));
    Region mid(CreateRectRgn(s.begin, 0, s.end, s.height));
    Region end(CreateRectRgn(s.right, 0, s.width, s.height));
    if (!r.h || !mid.h || !end.h ||
        CombineRgn(r.h, r.h, mid.h, RGN_OR) == ERROR ||
        CombineRgn(r.h, r.h, end.h, RGN_OR) == ERROR)
        return nullptr;
    auto own = r.h;
    r.h = nullptr;
    return own;
}
// Regions are only set on taskbars of this process.
bool IsOwnWindow(HWND h) {
    DWORD owner = 0;
    return h && GetWindowThreadProcessId(h, &owner) &&
           owner == GetCurrentProcessId();
}
bool IsOwnTaskbar(HWND h) {
    if (!IsOwnWindow(h))
        return false;
    return IsTaskbar(h);
}
std::map<HWND, Shape> g_shapes;
struct RegionApi {
    decltype(&GetWindowRgn) read = GetWindowRgn;
    decltype(&SetWindowRgn) write = SetWindowRgn;
    decltype(&CreateShapeRegion) make = CreateShapeRegion;
};
bool SyncRegion(HWND bar, const Shape* wanted, const RegionApi& api = {}) {
    if (!IsOwnTaskbar(bar)) {
        g_shapes.erase(bar);
        return true;
    }
    auto it = g_shapes.find(bar);
    if (!wanted && it == g_shapes.end())
        return true;
    Region current(CreateRectRgn(0, 0, 0, 0));
    if (!current.h)
        return false;
    int state = api.read(bar, current.h);
    if (state != ERROR) {
        if (it == g_shapes.end())
            return true;
        Region previous(api.make(it->second));
        if (!previous.h)
            return false;
        // A third party has replaced the region. Relinquish ownership.
        if (!EqualRgn(current.h, previous.h)) {
            g_shapes.erase(it);
            return true;
        }
        if (!wanted) {
            if (!api.write(bar, nullptr, TRUE))
                return false;
            g_shapes.erase(it);
            return true;
        }
        if (it->second == *wanted)
            return true;
    } else {
        // A full-screen transition can clear the shell's region without
        // changing the HWND. Require two reads and an independent box query.
        // Never clear/replace an existing shape on an inconclusive read.
        RECT box{};
        if (GetWindowRgnBox(bar, &box) != ERROR ||
            api.read(bar, current.h) != ERROR)
            return it == g_shapes.end();
        if (!IsOwnTaskbar(bar)) {
            g_shapes.erase(bar);
            return true;
        }
        g_shapes.erase(bar);
        if (!wanted)
            return true;
    }
    Region next(api.make(*wanted));
    if (!next.h || !IsOwnTaskbar(bar) || !api.write(bar, next.h, TRUE))
        return false;
    next.h = nullptr;  // Ownership transferred to USER32.
    g_shapes[bar] = *wanted;
    return true;
}
bool RestoreRegion(HWND bar, const RegionApi& api = {}) {
    // Retry only on a failed release. Each attempt verifies the live region
    // again so a replacement by StartAllBack is left untouched.
    for (int i = 0; i < 3; ++i) {
        if (i)
            Sleep(10);
        if (SyncRegion(bar, nullptr, api))
            return true;
    }
    Wh_Log(L"Could not verify or restore taskbar region for %p", bar);
    return false;
}

using Handles = std::set<HWND>;
bool IsRelevantEvent(const Handles& known, DWORD event, HWND h, LONG object) {
    if (!h || (object != OBJID_WINDOW && object != OBJID_CLIENT))
        return false;
    // A destroyed child may no longer have an ancestor or a valid HWND.
    if (known.contains(h))
        return true;
    if (object != OBJID_WINDOW ||
        (event != EVENT_OBJECT_CREATE && event != EVENT_OBJECT_SHOW &&
         event != EVENT_OBJECT_PARENTCHANGE))
        return false;
    // Discover a new taskbar or a desk band added by another process.
    return known.contains(GetAncestor(h, GA_PARENT)) || IsOwnTaskbar(h);
}
HANDLE g_stopEvent = nullptr, g_thread = nullptr;
UINT_PTR g_updateTimer = 0;
UINT_PTR g_foregroundTimer = 0;
Handles g_knownWindows;
std::map<DWORD, HWINEVENTHOOK> g_locationHooks;
std::set<DWORD> g_seenProcesses;
void CALLBACK WinEventProc(HWINEVENTHOOK,
                           DWORD event,
                           HWND h,
                           LONG object,
                           LONG,
                           DWORD,
                           DWORD) {
    if (event == EVENT_SYSTEM_FOREGROUND) {
        // StartAllBack may finish resetting the bars after the last location
        // event. Recheck once after the foreground transition has settled.
        if (g_foregroundTimer)
            KillTimer(nullptr, g_foregroundTimer);
        g_foregroundTimer = SetTimer(nullptr, 0, 450, nullptr);
        return;
    }
    if (!g_updateTimer && IsRelevantEvent(g_knownWindows, event, h, object))
        g_updateTimer = SetTimer(nullptr, 0, 75, nullptr);
}
bool WatchWindow(HWND h) {
    g_knownWindows.insert(h);
    DWORD pid = 0;
    if (!GetWindowThreadProcessId(h, &pid) || !pid)
        return false;
    g_seenProcesses.insert(pid);
    if (g_locationHooks.contains(pid))
        return true;
    // Subscribe to frequent position changes only for the processes actually
    // hosting controls, including a hidden foreign desk band.
    auto hook = SetWinEventHook(EVENT_OBJECT_LOCATIONCHANGE,
                                EVENT_OBJECT_LOCATIONCHANGE, nullptr,
                                WinEventProc, pid, 0, WINEVENT_OUTOFCONTEXT);
    if (!hook)
        return false;
    g_locationHooks[pid] = hook;
    return true;
}
void UpdateTaskbar(HWND bar, bool on) {
    if (!IsOwnTaskbar(bar)) {
        g_shapes.erase(bar);
        return;
    }
    Shape s{};
    const bool valid = on && MeasureTaskbar(bar, s, WatchWindow);
    // MSAA calls can pump messages. SyncRegion rechecks ownership and the
    // region.
    if (!valid || !SyncRegion(bar, &s))
        RestoreRegion(bar);
}
BOOL CALLBACK CollectTaskbarProc(HWND h, LPARAM ptr) {
    if (IsOwnTaskbar(h))
        reinterpret_cast<std::vector<HWND>*>(ptr)->push_back(h);
    return TRUE;
}
void UpdateAllTaskbars() {
    if (!IsOwnWindow(GetShellWindow())) {
        SetEvent(g_stopEvent);
        return;
    }
    std::vector<HWND> bars;
    EnumWindows(CollectTaskbarProc, reinterpret_cast<LPARAM>(&bars));
    const bool on =
        GetModuleHandleW(L"StartAllBackX64.dll") && IsSegmentedLayout();
    g_knownWindows.clear();
    g_seenProcesses.clear();
    for (auto h : bars)
        UpdateTaskbar(h, WatchWindow(h) && on);
    std::erase_if(g_locationHooks, [](const auto& item) {
        if (g_seenProcesses.contains(item.first))
            return false;
        UnhookWinEvent(item.second);
        return true;
    });
    std::erase_if(g_shapes,
                  [](auto& item) { return !IsOwnTaskbar(item.first); });
}
DWORD WINAPI ThreadProc(void*) {
    // Explorer may load this module before creating its desktop. Do not install
    // WinEvent hooks in separate folder processes or delay unloading on
    // startup.
    for (int i = 0; i < 120 && !GetShellWindow(); ++i)
        if (WaitForSingleObject(g_stopEvent, 250) != WAIT_TIMEOUT)
            return 0;
    if (!IsOwnWindow(GetShellWindow()) ||
        WaitForSingleObject(g_stopEvent, 0) != WAIT_TIMEOUT)
        return 0;
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)))
        return 0;
    auto old = SetThreadDpiAwarenessContext(
        DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    // Newly created or reparented desk bands need not belong to Explorer.
    auto layout =
        SetWinEventHook(EVENT_OBJECT_CREATE, EVENT_OBJECT_REORDER, nullptr,
                        WinEventProc, 0, 0, WINEVENT_OUTOFCONTEXT);
    auto parent =
        SetWinEventHook(EVENT_OBJECT_PARENTCHANGE, EVENT_OBJECT_PARENTCHANGE,
                        nullptr, WinEventProc, 0, 0, WINEVENT_OUTOFCONTEXT);
    auto foreground =
        SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND,
                        nullptr, WinEventProc, 0, 0, WINEVENT_OUTOFCONTEXT);
    if (layout && parent && foreground) {
        UpdateAllTaskbars();
        while (MsgWaitForMultipleObjectsEx(1, &g_stopEvent, INFINITE,
                                           QS_ALLINPUT, MWMO_INPUTAVAILABLE) ==
               WAIT_OBJECT_0 + 1) {
            MSG msg{};
            while (WaitForSingleObject(g_stopEvent, 0) == WAIT_TIMEOUT &&
                   PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
                if (!msg.hwnd && msg.message == WM_TIMER && msg.wParam &&
                    (msg.wParam == g_updateTimer ||
                     msg.wParam == g_foregroundTimer)) {
                    KillTimer(nullptr, msg.wParam);
                    if (msg.wParam == g_updateTimer)
                        g_updateTimer = 0;
                    else
                        g_foregroundTimer = 0;
                    UpdateAllTaskbars();
                } else
                    DispatchMessageW(&msg);
            }
        }
    } else
        Wh_Log(L"Taskbar event registration failed; no regions set");
    if (layout)
        UnhookWinEvent(layout);
    if (parent)
        UnhookWinEvent(parent);
    if (foreground)
        UnhookWinEvent(foreground);
    for (auto [pid, hook] : g_locationHooks)
        UnhookWinEvent(hook);
    g_locationHooks.clear();
    if (g_updateTimer)
        KillTimer(nullptr, g_updateTimer);
    if (g_foregroundTimer)
        KillTimer(nullptr, g_foregroundTimer);
    const auto original = g_shapes;
    for (auto [h, s] : original)
        RestoreRegion(h);
    if (old)
        SetThreadDpiAwarenessContext(old);
    CoUninitialize();
    return 0;
}
}  // namespace
BOOL Wh_ModInit() {
    g_stopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!g_stopEvent)
        return FALSE;
    g_thread = CreateThread(nullptr, 0, ThreadProc, nullptr, 0, nullptr);
    if (!g_thread) {
        CloseHandle(g_stopEvent);
        return FALSE;
    }
    return TRUE;
}
void Wh_ModBeforeUninit() {
    SetEvent(g_stopEvent);
}
void Wh_ModUninit() {
    SetEvent(g_stopEvent);
    WaitForSingleObject(g_thread, INFINITE);
    CloseHandle(g_thread);
    CloseHandle(g_stopEvent);
}
