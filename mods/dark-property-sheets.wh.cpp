// ==WindhawkMod==
// @id              dark-property-sheets
// @name            Dark Property Sheets for Custom Themes
// @name:ja-JP      カスタムテーマのプロパティ画面を暗く
// @description     Fixes white tabs, lists and unreadable text in classic property dialogs when a dark custom theme is used
// @description:ja-JP 暗いカスタムテーマで、従来のプロパティ画面に残る白いタブや一覧、読めない文字を直します
// @version         1.0.0
// @author          4equest
// @github          https://github.com/4equest
// @include         explorer.exe
// @include         SystemPropertiesAdvanced.exe
// @include         SystemPropertiesComputerName.exe
// @include         SystemPropertiesDataExecutionPrevention.exe
// @include         SystemPropertiesHardware.exe
// @include         SystemPropertiesPerformance.exe
// @include         SystemPropertiesProtection.exe
// @include         SystemPropertiesRemote.exe
// @include         control.exe
// @include         dllhost.exe
// @include         rundll32.exe
// @architecture    x86-64
// @compilerOptions -lcomctl32 -ldwmapi -lgdi32 -luxtheme
// @license         MIT
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# Dark Property Sheets for Custom Themes

With a dark custom theme (`.msstyles`), classic dialogs with tabs often keep
white pages, lists and trees, or show dark text on a dark background. Examples
are the properties of files and drives, and the system properties.

This mod colors the pages, text, lists, trees, links and text boxes of these
dialogs. Text boxes which can be edited get a line at the bottom, in a
different color while they have the focus.

* By default it works whenever the Windows window and dialog colors are dark.
  Set a theme name to use it with one theme only.
* Nothing is changed while high contrast is on.
* Pages which draw their own content, as some drivers do, may keep their
  colors.
* Close open property dialogs before you disable the mod or change its settings.
  Otherwise the program which shows them, such as Explorer, may crash.
* The mod doesn't add a dark mode to the regular Windows themes. It only fixes
  dialogs whose system colors are dark already.

---

# カスタムテーマのプロパティ画面を暗く

暗いカスタムテーマ（`.msstyles`）を使っていても、タブのある従来のダイアログでは、
ページや一覧、ツリーが白いまま残ったり、暗い背景に暗い文字が表示されたりします。
ファイルやドライブのプロパティ、システムのプロパティなどが該当します。

この mod は、ページ、文字、一覧、ツリー、リンク、入力欄の色を整えます。編集できる
入力欄には下線を付け、入力中は下線の色を変えます。

* 既定では、Windows のウィンドウとダイアログの色が暗いときに働きます。テーマ名を
  指定すると、そのテーマのときだけ働きます。
* ハイコントラストがオンの間は何も変更しません。
* 一部のドライバーのように独自に描画するページでは、元の色が残ることがあります。
* mod を無効にしたり設定を変えたりする前に、開いているプロパティ画面を閉じて
  ください。開いたままだと、エクスプローラーなどの表示元が異常終了することが
  あります。
* 標準の Windows テーマにダークモードを追加する mod ではありません。システムカラーが
  すでに暗いダイアログの表示を直すものです。
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- background: "#101313"
  $name: Background
  $name:ja-JP: 背景
  $description: "Colors use the #RRGGBB format"
  $description:ja-JP: "色は #RRGGBB 形式で指定します"
- text: "#D7D7D7"
  $name: Text
  $name:ja-JP: 文字
- disabledText: "#919696"
  $name: Disabled text
  $name:ja-JP: 無効な項目の文字
- link: "#75B9B2"
  $name: Links
  $name:ja-JP: リンク
- editBackground: "#202F30"
  $name: Text box background
  $name:ja-JP: 入力欄の背景
- editLine: "#6CA19E"
  $name: Line below text boxes
  $name:ja-JP: 入力欄の下線
- editFocusLine: "#F076AB"
  $name: Line below the focused text box
  $name:ja-JP: 入力中の入力欄の下線
- themeName: ""
  $name: Theme name
  $name:ja-JP: テーマ名
  $description: >-
    Beginning of the .msstyles file name of the theme to use the mod with. Leave
    empty to use it whenever the system colors are dark.
  $description:ja-JP: >-
    対象とするテーマの .msstyles ファイル名の先頭部分。空欄なら、システムカラーが
    暗いときに働きます。
*/
// ==/WindhawkModSettings==

#include <windhawk_utils.h>

#include <commctrl.h>
#include <dwmapi.h>
#include <prsht.h>
#include <uxtheme.h>

#include <atomic>
#include <cwchar>
#include <map>
#include <string>

namespace {
constexpr int kTabControlId = 0x3020;
struct {
    COLORREF background;
    COLORREF text;
    COLORREF disabledText;
    COLORREF link;
    COLORREF editBackground;
    COLORREF editLine;
    COLORREF editFocusLine;
    std::wstring themeName;
} g_settings;

HBRUSH g_backgroundBrush, g_editBrush, g_lineBrush, g_focusLineBrush;
std::atomic<bool> g_active{false};
std::atomic<DWORD> g_threadId{};
constexpr UINT kRescanMessage = WM_APP + 18;
bool IsClass(HWND w, PCWSTR wanted) {
    WCHAR type[64]{};
    return w && GetClassNameW(w, type, ARRAYSIZE(type)) &&
           !lstrcmpiW(type, wanted);
}
bool IsTab(HWND w) {
    if (!w || GetDlgCtrlID(w) != kTabControlId || !IsClass(w, WC_TABCONTROLW))
        return false;
    HWND sheet = GetParent(w);
    return IsClass(sheet, L"#32770") && GetDlgItem(sheet, kTabControlId) == w;
}
bool IsLight(COLORREF color) {
    return color != CLR_NONE && color != CLR_DEFAULT &&
           GetRValue(color) * 299 + GetGValue(color) * 587 +
                   GetBValue(color) * 114 >
               140000;
}
bool ThemeFileMatches(PCWSTR path, const std::wstring& name) {
    if (name.empty())
        return true;
    PCWSTR separator = wcsrchr(path, L'\\');
    PCWSTR file = separator ? separator + 1 : path;
    if (_wcsnicmp(file, name.c_str(), name.size()) != 0)
        return false;
    WCHAR next = file[name.size()];
    return !next || wcschr(L".- _", next);
}
bool ShouldStyle() {
    HIGHCONTRASTW info{.cbSize = sizeof(info)};
    if (!SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(info), &info, 0) ||
        (info.dwFlags & HCF_HIGHCONTRASTON) || !IsThemeActive())
        return false;
    if (g_settings.themeName.empty())
        return !IsLight(GetSysColor(COLOR_WINDOW)) &&
               !IsLight(GetSysColor(COLOR_BTNFACE));
    WCHAR path[MAX_PATH];
    return SUCCEEDED(GetCurrentThemeName(path, ARRAYSIZE(path), nullptr, 0,
                                         nullptr, 0)) &&
           ThemeFileMatches(path, g_settings.themeName);
}
bool IsOwnWindow(HWND h) {
    DWORD pid = 0;
    return h && GetWindowThreadProcessId(h, &pid) &&
           pid == GetCurrentProcessId();
}
bool IsSheet(HWND h) {
    return IsClass(h, L"#32770") && IsTab(GetDlgItem(h, kTabControlId)) &&
           IsOwnWindow(h);
}
bool IsEditable(HWND h) {
    return IsClass(h, L"Edit") && IsWindowEnabled(h) &&
           !(GetWindowLongPtrW(h, GWL_STYLE) & ES_READONLY) &&
           !IsClass(GetParent(h), L"ComboBox");
}
// Draw the cue at the existing client edge without changing the text rectangle.
void DrawEditLine(HWND h, HDC dc) {
    RECT r{};
    if (!dc || !GetClientRect(h, &r) || r.bottom < 6 || r.right < 8)
        return;
    bool focused = GetFocus() == h;
    r.top = r.bottom - (focused ? MulDiv(2, GetDpiForWindow(h), 96) : 1);
    ++r.left;
    --r.right;
    FillRect(dc, &r, focused ? g_focusLineBrush : g_lineBrush);
}
bool IsLink(HWND w) {
    return IsClass(w, L"SysLink") || IsClass(w, L"Link Window");
}
LRESULT CALLBACK
SubclassProc(HWND w, UINT m, WPARAM wp, LPARAM lp, DWORD_PTR root) {
    if (root == 2) {
        LRESULT result = DefSubclassProc(w, m, wp, lp);
        if (!g_active || !IsWindow(w))
            return result;
        if (m == WM_SETFOCUS || m == WM_KILLFOCUS || m == WM_ENABLE ||
            m == EM_SETREADONLY)
            InvalidateRect(w, nullptr, TRUE);
        if ((m == WM_PAINT || m == WM_PRINTCLIENT) && IsEditable(w)) {
            HDC ctx = wp ? reinterpret_cast<HDC>(wp) : GetDC(w);
            DrawEditLine(w, ctx);
            if (!wp && ctx)
                ReleaseDC(w, ctx);
        }
        return result;
    }
    if (m == WM_SETTINGCHANGE || m == WM_THEMECHANGED ||
        m == WM_SYSCOLORCHANGE) {
        if (root && g_threadId)
            PostThreadMessageW(g_threadId, kRescanMessage, 0, 0);
    }
    if (!g_active)
        return DefSubclassProc(w, m, wp, lp);
    auto dc = reinterpret_cast<HDC>(wp);
    switch (m) {
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX:
        case WM_CTLCOLORDLG:
        case WM_CTLCOLORBTN: {
            HWND control = reinterpret_cast<HWND>(lp);
            const LRESULT original = DefSubclassProc(w, m, wp, lp);
            if (!dc)
                return original;
            // Keep icons, separators, custom swatches and owner-drawn content
            // intact.
            if (m == WM_CTLCOLORSTATIC && IsClass(control, L"Static")) {
                auto ty = GetWindowLongPtrW(control, GWL_STYLE) & SS_TYPEMASK;
                if (ty != SS_LEFT && ty != SS_RIGHT && ty != SS_CENTER &&
                    ty != SS_SIMPLE && ty != SS_LEFTNOWORDWRAP)
                    return original;
            }
            if (m == WM_CTLCOLORBTN && (GetWindowLongPtrW(control, GWL_STYLE) &
                                        BS_TYPEMASK) == BS_OWNERDRAW)
                return original;
            SetTextColor(dc, IsWindowEnabled(control)
                                 ? g_settings.text
                                 : g_settings.disabledText);
            if (m == WM_CTLCOLOREDIT && IsEditable(control)) {
                SetBkColor(dc, g_settings.editBackground);
                return reinterpret_cast<LRESULT>(g_editBrush);
            }
            SetBkColor(dc, g_settings.background);
            return reinterpret_cast<LRESULT>(g_backgroundBrush);
        }
        case WM_NOTIFY: {
            const auto hdr = reinterpret_cast<NMHDR*>(lp);
            if (!hdr || hdr->code != NM_CUSTOMDRAW || !IsLink(hdr->hwndFrom))
                break;
            auto d = reinterpret_cast<NMCUSTOMDRAW*>(lp);
            LRESULT result = DefSubclassProc(w, m, wp, lp);
            if (result & CDRF_SKIPDEFAULT)
                return result;
            if (d->dwDrawStage == CDDS_PREPAINT) {
                SetTextColor(d->hdc, g_settings.text);
                return result | CDRF_NOTIFYITEMDRAW;
            }
            if (d->dwDrawStage == CDDS_ITEMPREPAINT) {
                SetTextColor(d->hdc, (d->uItemState & CDIS_DISABLED)
                                         ? g_settings.disabledText
                                         : (static_cast<int>(d->dwItemSpec) < 0
                                                ? g_settings.text
                                                : g_settings.link));
                return result | CDRF_NEWFONT;
            }
            return result;
        }
    }
    return DefSubclassProc(w, m, wp, lp);
}
// Only the event thread mutates this table. No pointers are installed as
// window properties and no cross-process control messages are needed.
enum class Kind { Sheet, Page, List, Tree, Edit };
struct Saved {
    Kind kind;
    HWND owner;
    DWORD tid;
    BOOL dark = FALSE;
    bool darkChanged = false;
    COLORREF bg = CLR_NONE, text = CLR_DEFAULT, behind = CLR_DEFAULT;
    bool colorsChanged = false;
};
std::map<HWND, Saved> g_tracked;
bool Subclass(HWND w, DWORD_PTR root) {
    return WindhawkUtils::SetWindowSubclassFromAnyThread(w, SubclassProc, root);
}
void Unsubclass(HWND w) {
    WindhawkUtils::RemoveWindowSubclassFromAnyThread(w, SubclassProc);
}
void Repaint(HWND h) {
    RedrawWindow(h, nullptr, nullptr,
                 RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}
bool IsReadable(COLORREF bg, COLORREF text, COLORREF behind) {
    // Explorer list views can use a black default even on a dark inactive
    // selection. An explicit color leaves native selections intact.
    if (text == CLR_DEFAULT || text == CLR_NONE)
        return false;
    return bg != CLR_DEFAULT && bg != CLR_NONE && !IsLight(bg) &&
           IsLight(text) && !IsLight(behind);
}
void StyleTable(HWND h, Saved& s, bool restore) {
    const bool list = s.kind == Kind::List;
    const COLORREF bg = list ? ListView_GetBkColor(h) : TreeView_GetBkColor(h);
    const COLORREF tx =
        list ? ListView_GetTextColor(h) : TreeView_GetTextColor(h);
    const COLORREF bk = list ? ListView_GetTextBkColor(h) : CLR_NONE;
    if (restore && !s.colorsChanged)
        return;
    if (!restore) {
        if (s.colorsChanged && bg == g_settings.background &&
            tx == g_settings.text && (!list || bk == g_settings.background))
            return;
        if (!s.colorsChanged) {
            s.bg = bg;
            s.text = tx;
            s.behind = bk;
            // Leave deliberately colored views and existing dark themes alone.
            if (IsReadable(bg, tx, bk))
                return;
            s.colorsChanged = true;
        }
    }
    if (list) {
        if (!restore || bg == g_settings.background)
            ListView_SetBkColor(h, restore ? s.bg : g_settings.background);
        if (!restore || tx == g_settings.text)
            ListView_SetTextColor(h, restore ? s.text : g_settings.text);
        if (!restore || bk == g_settings.background)
            ListView_SetTextBkColor(h,
                                    restore ? s.behind : g_settings.background);
    } else {
        if (!restore || bg == g_settings.background)
            TreeView_SetBkColor(h, restore ? s.bg : g_settings.background);
        if (!restore || tx == g_settings.text)
            TreeView_SetTextColor(h, restore ? s.text : g_settings.text);
    }
    Repaint(h);
}
void StyleWindow(HWND h, HWND sheet, Kind kind) {
    if (!IsOwnWindow(h))
        return;
    auto [it, first] = g_tracked.try_emplace(
        h, Saved{kind, sheet, GetWindowThreadProcessId(h, nullptr)});
    auto& s = it->second;
    if (s.kind != kind || s.owner != sheet)
        return;
    if (kind == Kind::List || kind == Kind::Tree) {
        StyleTable(h, s, false);
        return;
    }
    if (first &&
        !Subclass(h, kind == Kind::Edit ? 2 : (kind == Kind::Sheet ? 1 : 0))) {
        g_tracked.erase(it);
        return;
    }
    bool refresh = first;
    if (kind == Kind::Sheet) {
        BOOL current = FALSE;
        constexpr auto attr = DWMWA_USE_IMMERSIVE_DARK_MODE;
        if (SUCCEEDED(
                DwmGetWindowAttribute(h, attr, &current, sizeof(current))) &&
            !current) {
            BOOL value = TRUE;
            if (SUCCEEDED(
                    DwmSetWindowAttribute(h, attr, &value, sizeof(value)))) {
                s.darkChanged = true;
                s.dark = current;
                refresh = true;
            }
        }
    }
    if (refresh)
        Repaint(h);
}
BOOL CALLBACK StyleChildProc(HWND w, LPARAM lp) {
    auto sheet = reinterpret_cast<HWND>(lp);
    if (IsClass(w, L"#32770"))
        StyleWindow(w, sheet, Kind::Page);
    else if (IsClass(w, L"Edit"))
        StyleWindow(w, sheet, Kind::Edit);
    else if (IsClass(w, WC_LISTVIEWW))
        StyleWindow(w, sheet, Kind::List);
    else if (IsClass(w, WC_TREEVIEWW))
        StyleWindow(w, sheet, Kind::Tree);
    return TRUE;
}
void WatchSheet(HWND root) {
    if (g_tracked.contains(root))
        return;
    if (Subclass(root, 1))
        g_tracked.emplace(root, Saved{Kind::Sheet, root,
                                      GetWindowThreadProcessId(root, nullptr)});
}
void ScanSheet(HWND root) {
    if (!IsSheet(root))
        return;
    if (!g_active) {
        WatchSheet(root);
        return;
    }
    StyleWindow(root, root, Kind::Sheet);
    EnumChildWindows(root, StyleChildProc, reinterpret_cast<LPARAM>(root));
}
BOOL CALLBACK ExistingWindowProc(HWND w, LPARAM) {
    if (IsOwnWindow(w))
        ScanSheet(w);
    return TRUE;
}
void RestoreWindows(bool observe = false) {
    g_active = false;
    for (auto& [h, s] : g_tracked) {
        if (!IsOwnWindow(h) || GetWindowThreadProcessId(h, nullptr) != s.tid)
            continue;
        if (s.kind == Kind::List || s.kind == Kind::Tree) {
            if (IsChild(s.owner, h) &&
                IsClass(h, s.kind == Kind::List ? WC_LISTVIEWW : WC_TREEVIEWW))
                StyleTable(h, s, true);
        } else {
            if (!observe || s.kind != Kind::Sheet)
                Unsubclass(h);
            if (s.darkChanged && IsSheet(h))
                DwmSetWindowAttribute(h, DWMWA_USE_IMMERSIVE_DARK_MODE, &s.dark,
                                      sizeof(s.dark));
            s.darkChanged = false;
            Repaint(h);
        }
    }
    if (observe) {
        std::erase_if(g_tracked, [](const auto& p) {
            return p.second.kind != Kind::Sheet || !IsOwnWindow(p.first) ||
                   GetWindowThreadProcessId(p.first, nullptr) != p.second.tid;
        });
    } else
        g_tracked.clear();
}
void CALLBACK WinEventProc(HWINEVENTHOOK,
                           DWORD ev,
                           HWND h,
                           LONG object,
                           LONG child,
                           DWORD,
                           DWORD) {
    if (!h || object != OBJID_WINDOW || child != CHILDID_SELF)
        return;
    if (ev == EVENT_OBJECT_DESTROY) {
        g_tracked.erase(h);
        return;
    }
    if (!IsOwnWindow(h))
        return;
    if (!IsClass(h, L"#32770") && !IsClass(h, L"Edit") &&
        !IsClass(h, WC_LISTVIEWW) && !IsClass(h, WC_TREEVIEWW) &&
        !IsClass(h, WC_TABCONTROLW))
        return;
    auto root = GetAncestor(h, GA_ROOT);
    if (!IsSheet(root))
        return;
    // There may have been no open sheet to receive a theme change.
    if (!ShouldStyle()) {
        if (g_active)
            RestoreWindows(true);
        WatchSheet(root);
        return;
    }
    g_active = true;
    if (IsClass(h, L"Edit") && g_tracked.contains(root)) {
        StyleWindow(h, root, Kind::Edit);
        return;
    }
    ScanSheet(root);
}
void Refresh() {
    const bool wanted = ShouldStyle();
    if (!wanted && g_active)
        RestoreWindows(true);
    g_active = wanted;
    EnumWindows(ExistingWindowProc, 0);
    if (wanted)
        for (const auto& [h, state] : g_tracked)
            if (state.kind == Kind::Sheet)
                Repaint(h);
}
void FreeBrushes() {
    for (auto b :
         {g_backgroundBrush, g_editBrush, g_lineBrush, g_focusLineBrush})
        if (b)
            DeleteObject(b);
}
HANDLE g_thread, g_stopEvent;
DWORD WINAPI ThreadProc(void*) {
    MSG msg{};
    PeekMessageW(&msg, nullptr, 0, 0, PM_NOREMOVE);
    g_threadId = GetCurrentThreadId();
    auto events = SetWinEventHook(EVENT_OBJECT_DESTROY, EVENT_OBJECT_SHOW,
                                  nullptr, WinEventProc, GetCurrentProcessId(),
                                  0, WINEVENT_OUTOFCONTEXT);
    if (events) {
        Refresh();
        while (MsgWaitForMultipleObjects(1, &g_stopEvent, FALSE, INFINITE,
                                         QS_ALLINPUT) == WAIT_OBJECT_0 + 1) {
            bool needsRefresh = false;
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
                if (msg.hwnd == nullptr && msg.message == kRescanMessage)
                    needsRefresh = true;
                else
                    DispatchMessageW(&msg);
            }
            if (needsRefresh)
                Refresh();
        }
        UnhookWinEvent(events);
    }
    g_threadId = 0;
    RestoreWindows();
    return 0;
}

COLORREF ColorSetting(PCWSTR name, COLORREF fallback) {
    auto setting = WindhawkUtils::StringSetting::make(name);
    PCWSTR value = setting;
    if (*value == L'#')
        value++;
    if (wcslen(value) != 6 || wcsspn(value, L"0123456789abcdefABCDEF") != 6)
        return fallback;
    DWORD rgb = wcstoul(value, nullptr, 16);
    return RGB(rgb >> 16, (rgb >> 8) & 0xFF, rgb & 0xFF);
}
void LoadSettings() {
    g_settings.background = ColorSetting(L"background", RGB(16, 19, 19));
    g_settings.text = ColorSetting(L"text", RGB(215, 215, 215));
    g_settings.disabledText = ColorSetting(L"disabledText", RGB(145, 150, 150));
    g_settings.link = ColorSetting(L"link", RGB(117, 185, 178));
    g_settings.editBackground =
        ColorSetting(L"editBackground", RGB(32, 47, 48));
    g_settings.editLine = ColorSetting(L"editLine", RGB(108, 161, 158));
    g_settings.editFocusLine =
        ColorSetting(L"editFocusLine", RGB(240, 118, 171));
    g_settings.themeName =
        WindhawkUtils::StringSetting::make(L"themeName").get();
}
}  // namespace

BOOL Wh_ModInit() {
    LoadSettings();
    g_backgroundBrush = CreateSolidBrush(g_settings.background);
    g_editBrush = CreateSolidBrush(g_settings.editBackground);
    g_lineBrush = CreateSolidBrush(g_settings.editLine);
    g_focusLineBrush = CreateSolidBrush(g_settings.editFocusLine);
    g_stopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (g_backgroundBrush && g_editBrush && g_lineBrush && g_focusLineBrush &&
        g_stopEvent) {
        g_thread = CreateThread(nullptr, 0, ThreadProc, nullptr, 0, nullptr);
    }
    if (g_thread)
        return TRUE;
    FreeBrushes();
    if (g_stopEvent)
        CloseHandle(g_stopEvent);
    return FALSE;
}
void Wh_ModBeforeUninit() {
    SetEvent(g_stopEvent);
    WaitForSingleObject(g_thread, INFINITE);
}
void Wh_ModUninit() {
    CloseHandle(g_thread);
    CloseHandle(g_stopEvent);
    FreeBrushes();
}

BOOL Wh_ModSettingsChanged(BOOL* bReload) {
    *bReload = TRUE;
    return TRUE;
}
