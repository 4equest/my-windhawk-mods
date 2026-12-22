#include "../mods/excel-light-sheet.wh.cpp"
#include "check.h"

constexpr COLORREF kDark = RGB(16, 19, 19);
constexpr COLORREF kLight = RGB(215, 215, 215);
constexpr COLORREF kWhite = RGB(255, 255, 255);

COLORREF g_window = kDark;
COLORREF g_windowText = kLight;

DWORD WINAPI FakeSysColor(int index) {
    return index == COLOR_WINDOW       ? g_window
           : index == COLOR_WINDOWTEXT ? g_windowText
                                       : RGB(1, 2, index);
}

COLORREF WINAPI FakeThemeSysColor(HTHEME, int index) {
    return FakeSysColor(index);
}

int main() {
    CHECK(ParseColor(L"#102030", 0) == RGB(16, 32, 48));
    CHECK(ParseColor(L"a0B0c0", 0) == RGB(160, 176, 192));
    for (PCWSTR invalid : {L"", L"#", L"#fff", L"#1234567", L"#12345g"}) {
        CHECK(ParseColor(invalid, 7) == 7);
    }

    GetSysColor_Original = FakeSysColor;
    GetSysColorBrush_Original = GetSysColorBrush;
    GetThemeSysColor_Original = FakeThemeSysColor;
    GetThemeSysColorBrush_Original = GetThemeSysColorBrush;
    g_paperBrush = CreateSolidBrush(g_settings.paper);
    g_textBrush = CreateSolidBrush(g_settings.text);

    for (int i = 0; i <= COLOR_MENUBAR; i++) {
        if (i != COLOR_WINDOW && i != COLOR_WINDOWTEXT) {
            CHECK(GetSysColor_Hook(i) == FakeSysColor(i));
            CHECK(GetThemeSysColor_Hook(nullptr, i) == FakeSysColor(i));
            CHECK(GetSysColorBrush_Hook(i) == GetSysColorBrush(i));
        }
    }

    if (IsHighContrast()) {
        puts("High contrast is on, replacement not tested");
    } else {
        CHECK(GetSysColor_Hook(COLOR_WINDOW) == kWhite);
        CHECK(GetSysColor_Hook(COLOR_WINDOWTEXT) == 0);
        CHECK(GetThemeSysColor_Hook(nullptr, COLOR_WINDOW) == kWhite);
        CHECK(GetSysColorBrush_Hook(COLOR_WINDOW) == g_paperBrush);
        CHECK(GetThemeSysColorBrush_Hook(nullptr, COLOR_WINDOWTEXT) ==
              g_textBrush);
    }

    g_window = kWhite;
    g_windowText = 0;
    CHECK(GetSysColor_Hook(COLOR_WINDOW) == kWhite);
    CHECK(GetSysColorBrush_Hook(COLOR_WINDOW) ==
          GetSysColorBrush(COLOR_WINDOW));

    // Dark text on a dark window isn't a dark theme.
    g_window = kDark;
    CHECK(GetSysColor_Hook(COLOR_WINDOW) == kDark);
}
