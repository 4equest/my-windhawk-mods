// ==WindhawkMod==
// @id              excel-light-sheet
// @name            Excel Light Sheet for Dark Themes
// @name:ja-JP      暗いテーマでも Excel のシートを明るく
// @description     Keeps Excel's automatic cell background light and its automatic text dark when a custom Windows theme uses dark system colors
// @description:ja-JP Windows の配色を暗くしていても、Excel の自動の背景色を明るく、自動の文字色を暗く保ちます
// @version         1.0.0
// @author          4equest
// @github          https://github.com/4equest
// @include         EXCEL.EXE
// @compilerOptions -lgdi32 -luxtheme
// @license         MIT
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# Excel Light Sheet for Dark Themes

Excel takes the "automatic" cell background and text colors from the Windows
system colors. With a custom dark theme (`.msstyles`), every sheet therefore
turns dark, including sheets that were laid out for white paper.

This mod gives Excel a light background and dark text for these two colors only.
The colors of the rest of Windows are not changed.

* Works only while the Windows window color is dark and high contrast is off.
  Otherwise Excel gets the original colors.
* Fills and font colors set in a workbook are not touched, and workbooks are
  never read or modified.
* Other parts of Excel which use the same two system colors change as well.
* The regular Windows dark mode doesn't change these system colors, so the mod
  has nothing to do there. It's meant for custom themes.

---

# 暗いテーマでも Excel のシートを明るく

Excel は、セルの「自動」の背景色と文字色に Windows のシステムカラーを使います。
そのため、カスタムテーマ（`.msstyles`）で配色を暗くすると、白い紙を前提に作った
シートまで暗くなります。

この mod は、この2色だけを Excel に明るい背景と暗い文字として渡します。
Windows のほかの部分の色は変わりません。

* Windows のウィンドウの色が暗く、ハイコントラストがオフのときだけ働きます。
  それ以外では元の色をそのまま使います。
* ブックで指定した塗りつぶしや文字色には影響しません。ブックの内容を読み取ったり
  書き換えたりすることもありません。
* 同じ2色を使っている Excel のほかの部分の色も変わります。
* Windows 標準のダークモードではこの2色が変わらないため、効果はありません。
  カスタムテーマ向けの mod です。
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- paperColor: "#FFFFFF"
  $name: Background color
  $name:ja-JP: 背景色
  $description: "The automatic cell background, in #RRGGBB format"
  $description:ja-JP: "セルの自動の背景色（#RRGGBB 形式）"
- textColor: "#000000"
  $name: Text color
  $name:ja-JP: 文字色
  $description: "The automatic text color, in #RRGGBB format"
  $description:ja-JP: "自動の文字色（#RRGGBB 形式）"
*/
// ==/WindhawkModSettings==

#include <windhawk_utils.h>

#include <uxtheme.h>

#include <atomic>
#include <cwchar>

namespace {

struct Settings {
    COLORREF paper = RGB(255, 255, 255);
    COLORREF text = RGB(0, 0, 0);
} g_settings;

HBRUSH g_paperBrush;
HBRUSH g_textBrush;

using GetSysColor_t = decltype(&GetSysColor);
GetSysColor_t GetSysColor_Original;
using GetSysColorBrush_t = decltype(&GetSysColorBrush);
GetSysColorBrush_t GetSysColorBrush_Original;
using GetThemeSysColor_t = decltype(&GetThemeSysColor);
GetThemeSysColor_t GetThemeSysColor_Original;
using GetThemeSysColorBrush_t = decltype(&GetThemeSysColorBrush);
GetThemeSysColorBrush_t GetThemeSysColorBrush_Original;

COLORREF ParseColor(PCWSTR value, COLORREF fallback) {
    if (*value == L'#') {
        value++;
    }

    if (wcslen(value) != 6 || wcsspn(value, L"0123456789abcdefABCDEF") != 6) {
        return fallback;
    }

    DWORD rgb = wcstoul(value, nullptr, 16);
    return RGB(rgb >> 16, (rgb >> 8) & 0xFF, rgb & 0xFF);
}

int Brightness(COLORREF color) {
    return (GetRValue(color) * 299 + GetGValue(color) * 587 +
            GetBValue(color) * 114) /
           1000;
}

// Excel asks for these colors very often while drawing, so the high contrast
// state is refreshed at most twice a second.
bool IsHighContrast() {
    static std::atomic<ULONGLONG> nextCheck;
    static std::atomic<bool> highContrast;

    ULONGLONG now = GetTickCount64();
    if (now >= nextCheck) {
        nextCheck = now + 500;
        HIGHCONTRASTW info{.cbSize = sizeof(info)};
        highContrast = !SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(info),
                                              &info, 0) ||
                       (info.dwFlags & HCF_HIGHCONTRASTON);
    }

    return highContrast;
}

bool ShouldReplace(int index) {
    if (index != COLOR_WINDOW && index != COLOR_WINDOWTEXT) {
        return false;
    }

    int window = Brightness(GetSysColor_Original(COLOR_WINDOW));
    int text = Brightness(GetSysColor_Original(COLOR_WINDOWTEXT));
    return window < 128 && text > window && !IsHighContrast();
}

COLORREF ReplacementColor(int index) {
    return index == COLOR_WINDOW ? g_settings.paper : g_settings.text;
}

HBRUSH ReplacementBrush(int index) {
    return index == COLOR_WINDOW ? g_paperBrush : g_textBrush;
}

DWORD WINAPI GetSysColor_Hook(int index) {
    return ShouldReplace(index) ? ReplacementColor(index)
                                : GetSysColor_Original(index);
}

HBRUSH WINAPI GetSysColorBrush_Hook(int index) {
    return ShouldReplace(index) ? ReplacementBrush(index)
                                : GetSysColorBrush_Original(index);
}

COLORREF WINAPI GetThemeSysColor_Hook(HTHEME theme, int index) {
    return ShouldReplace(index) ? ReplacementColor(index)
                                : GetThemeSysColor_Original(theme, index);
}

HBRUSH WINAPI GetThemeSysColorBrush_Hook(HTHEME theme, int index) {
    return ShouldReplace(index) ? ReplacementBrush(index)
                                : GetThemeSysColorBrush_Original(theme, index);
}

void LoadSettings() {
    g_settings.paper = ParseColor(
        WindhawkUtils::StringSetting::make(L"paperColor"), RGB(255, 255, 255));
    g_settings.text = ParseColor(
        WindhawkUtils::StringSetting::make(L"textColor"), RGB(0, 0, 0));
}

BOOL CALLBACK RefreshWindowProc(HWND window, LPARAM) {
    DWORD processId = 0;
    WCHAR className[32];
    if (GetWindowThreadProcessId(window, &processId) &&
        processId == GetCurrentProcessId() &&
        GetClassNameW(window, className, ARRAYSIZE(className)) &&
        _wcsicmp(className, L"XLMAIN") == 0) {
        PostMessageW(window, WM_SYSCOLORCHANGE, 0, 0);
    }
    return TRUE;
}

// Makes open Excel windows query the colors again.
void RefreshExcelWindows() {
    EnumWindows(RefreshWindowProc, 0);
}

}  // namespace

BOOL Wh_ModInit() {
    LoadSettings();

    // System color brushes are never freed by their users, and Excel may keep
    // using them after the mod is unloaded. They are left for the process.
    g_paperBrush = CreateSolidBrush(g_settings.paper);
    g_textBrush = CreateSolidBrush(g_settings.text);
    if (!g_paperBrush || !g_textBrush) {
        return FALSE;
    }

    return WindhawkUtils::SetFunctionHook(GetSysColor, GetSysColor_Hook,
                                          &GetSysColor_Original) &&
           WindhawkUtils::SetFunctionHook(GetSysColorBrush,
                                          GetSysColorBrush_Hook,
                                          &GetSysColorBrush_Original) &&
           WindhawkUtils::SetFunctionHook(GetThemeSysColor,
                                          GetThemeSysColor_Hook,
                                          &GetThemeSysColor_Original) &&
           WindhawkUtils::SetFunctionHook(GetThemeSysColorBrush,
                                          GetThemeSysColorBrush_Hook,
                                          &GetThemeSysColorBrush_Original);
}

void Wh_ModAfterInit() {
    RefreshExcelWindows();
}

void Wh_ModUninit() {
    RefreshExcelWindows();
}

BOOL Wh_ModSettingsChanged(BOOL* bReload) {
    *bReload = TRUE;
    return TRUE;
}
