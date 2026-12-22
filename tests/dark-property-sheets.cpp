// Needs the version 6 common controls, see common-controls.manifest.
#include "../mods/dark-property-sheets.wh.cpp"
#include "check.h"

constexpr COLORREF kWhite = RGB(255, 255, 255);

HWND CreateChild(PCWSTR className,
                 PCWSTR text,
                 DWORD style,
                 HWND parent,
                 RECT r) {
    HWND window = CreateWindowExW(
        0, className, text, WS_CHILD | WS_VISIBLE | style, r.left, r.top,
        r.right - r.left, r.bottom - r.top, parent, nullptr, nullptr, nullptr);
    CHECK(window);
    return window;
}

int main() {
    INITCOMMONCONTROLSEX controls{
        sizeof(controls), ICC_TAB_CLASSES | ICC_LINK_CLASS |
                              ICC_LISTVIEW_CLASSES | ICC_TREEVIEW_CLASSES};
    CHECK(InitCommonControlsEx(&controls));
    LoadSettings();
    CHECK(g_settings.background == RGB(16, 19, 19));
    CHECK(
        ThemeFileMatches(L"C:\\Themes\\mytheme-compact.msstyles", L"mytheme"));
    CHECK(ThemeFileMatches(L"mytheme.msstyles", L"mytheme.msstyles"));
    CHECK(!ThemeFileMatches(L"mythemes.msstyles", L"mytheme"));

    COLORREF dark = g_settings.background, light = g_settings.text;
    CHECK(!IsLight(dark) && IsLight(light));
    CHECK(IsReadable(dark, light, CLR_DEFAULT));
    CHECK(!IsReadable(dark, CLR_DEFAULT, CLR_NONE));
    CHECK(!IsReadable(dark, light, kWhite));

    g_backgroundBrush = CreateSolidBrush(dark);
    g_editBrush = CreateSolidBrush(g_settings.editBackground);
    g_lineBrush = CreateSolidBrush(g_settings.editLine);
    g_focusLineBrush = CreateSolidBrush(g_settings.editFocusLine);

    HWND sheet = CreateWindowExW(0, L"#32770", L"", WS_POPUP, 0, 0, 700, 400,
                                 nullptr, nullptr, nullptr, nullptr);
    HWND tab = CreateChild(WC_TABCONTROLW, L"", 0, sheet, {10, 10, 610, 310});
    HWND otherTab = CreateChild(WC_TABCONTROLW, L"", 0, sheet, {0, 0, 9, 9});
    SetWindowLongPtrW(tab, GWLP_ID, kTabControlId);
    HWND page = CreateChild(L"#32770", L"", 0, sheet, {10, 53, 610, 272});
    HWND list =
        CreateChild(WC_LISTVIEWW, L"", LVS_REPORT, page, {1, 1, 251, 101});
    HWND tree = CreateChild(WC_TREEVIEWW, L"", 0, page, {1, 1, 251, 101});
    HWND link = CreateChild(L"SysLink", L"Text and a <a>link</a>", 0, page,
                            {1, 110, 551, 185});
    HWND edit = CreateChild(L"Edit", L"", 0, page, {0, 40, 200, 75});
    CHECK(IsTab(tab) && !IsTab(otherTab) && !IsTab(sheet) && !IsTab(nullptr));
    CHECK(IsSheet(sheet) && !IsSheet(page));
    ListView_SetBkColor(list, kWhite);
    TreeView_SetBkColor(tree, kWhite);

    HDC dc = CreateCompatibleDC(nullptr);
    auto brushFor = [&](UINT message, HWND control) {
        return reinterpret_cast<HBRUSH>(
            SendMessageW(page, message, reinterpret_cast<WPARAM>(dc),
                         reinterpret_cast<LPARAM>(control)));
    };

    g_active = true;
    ScanSheet(sheet);
    ScanSheet(sheet);
    CHECK(g_tracked.size() == 5);
    CHECK(brushFor(WM_CTLCOLOREDIT, edit) == g_editBrush);
    CHECK(GetBkColor(dc) == g_settings.editBackground);
    SendMessageW(edit, EM_SETREADONLY, TRUE, 0);
    CHECK(!IsEditable(edit));
    CHECK(brushFor(WM_CTLCOLORSTATIC, edit) == g_backgroundBrush);
    SendMessageW(edit, EM_SETREADONLY, FALSE, 0);
    CHECK(IsEditable(edit));
    EnableWindow(edit, FALSE);
    CHECK(!IsEditable(edit));
    brushFor(WM_CTLCOLORSTATIC, edit);
    CHECK(GetTextColor(dc) == g_settings.disabledText);
    EnableWindow(edit, TRUE);

    NMCUSTOMDRAW draw{.hdr = {link, 0, static_cast<UINT>(NM_CUSTOMDRAW)},
                      .dwDrawStage = CDDS_ITEMPREPAINT,
                      .hdc = dc,
                      .dwItemSpec = 0};
    SendMessageW(page, WM_NOTIFY, 0, reinterpret_cast<LPARAM>(&draw));
    CHECK(GetTextColor(dc) == g_settings.link);

    HDC screen = GetDC(nullptr);
    HBITMAP bitmap = CreateCompatibleBitmap(screen, 200, 35);
    ReleaseDC(nullptr, screen);
    HGDIOBJ previous = SelectObject(dc, bitmap);
    SendMessageW(edit, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(dc),
                 PRF_CLIENT);
    CHECK(GetPixel(dc, 100, 34) == g_settings.editLine);
    SelectObject(dc, previous);
    DeleteObject(bitmap);
    CHECK(brushFor(WM_CTLCOLORSTATIC, link) == g_backgroundBrush);
    CHECK(GetTextColor(dc) == light);
    CHECK(ListView_GetBkColor(list) == dark);
    CHECK(ListView_GetTextColor(list) == light);
    CHECK(TreeView_GetBkColor(tree) == dark);
    CHECK(TreeView_GetTextColor(tree) == light);

    RestoreWindows();
    CHECK(g_tracked.empty());
    CHECK(ListView_GetBkColor(list) == kWhite);
    CHECK(TreeView_GetBkColor(tree) == kWhite);
    CHECK(brushFor(WM_CTLCOLOREDIT, edit) != g_editBrush);

    // While inactive only the sheet is watched, for a theme change.
    ListView_SetBkColor(list, dark);
    ListView_SetTextColor(list, CLR_DEFAULT);
    ScanSheet(sheet);
    CHECK(g_tracked.size() == 1 && g_tracked.contains(sheet));
    g_active = true;
    ScanSheet(sheet);
    CHECK(ListView_GetTextColor(list) == light);
    RestoreWindows(true);
    CHECK(g_tracked.size() == 1 && !g_active);
    CHECK(ListView_GetTextColor(list) == CLR_DEFAULT);
    RestoreWindows();

    DeleteDC(dc);
    DestroyWindow(sheet);
    FreeBrushes();
}
