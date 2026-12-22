// Opens a property sheet with sample content and writes it to two .bmp files,
// without and with the mod. Needs a dark custom theme to show a difference.
//
//     capture-property-sheet.exe before.bmp after.bmp
#include "../mods/dark-property-sheets.wh.cpp"

#include <cstdio>
#include <vector>

namespace {

constexpr UINT_PTR kTimer = 1;
int g_step;
WCHAR** g_files;

INT_PTR CALLBACK PageProc(HWND page, UINT message, WPARAM, LPARAM) {
    if (message != WM_INITDIALOG) {
        return FALSE;
    }

    auto font = SendMessageW(page, WM_GETFONT, 0, 0);
    int unit = GetDpiForWindow(page);
    auto add = [&](PCWSTR className, PCWSTR text, DWORD style, int x, int y,
                   int width, int height) {
        HWND control = CreateWindowExW(
            wcscmp(className, WC_LISTVIEWW) == 0 ? WS_EX_CLIENTEDGE : 0,
            className, text, WS_CHILD | WS_VISIBLE | style, MulDiv(x, unit, 96),
            MulDiv(y, unit, 96), MulDiv(width, unit, 96),
            MulDiv(height, unit, 96), page, nullptr, nullptr, nullptr);
        SendMessageW(control, WM_SETFONT, font, TRUE);
        return control;
    };

    add(L"Static", L"Name:", 0, 14, 17, 60, 18);
    add(L"Edit", L"Sample device", WS_TABSTOP, 80, 14, 250, 22);
    add(L"Static", L"Status:", 0, 14, 47, 60, 18);
    add(L"Static", L"This device is working properly.", 0, 80, 47, 250, 18);
    HWND list =
        add(WC_LISTVIEWW, L"", LVS_REPORT | LVS_NOSORTHEADER, 14, 76, 316, 130);
    LVCOLUMNW column{.mask = LVCF_TEXT | LVCF_WIDTH};
    for (auto [text, width] :
         {std::pair{L"Property", 130}, std::pair{L"Value", 160}}) {
        column.pszText = const_cast<PWSTR>(text);
        column.cx = MulDiv(width, unit, 96);
        ListView_InsertColumn(list, 100, &column);
    }
    PCWSTR rows[][2] = {{L"Manufacturer", L"Example"},
                        {L"Version", L"1.0.0"},
                        {L"Location", L"Port 1"},
                        {L"Type", L"Sample"}};
    for (auto& row : rows) {
        LVITEMW item{.mask = LVIF_TEXT, .iItem = 100};
        item.pszText = const_cast<PWSTR>(row[0]);
        int index = ListView_InsertItem(list, &item);
        ListView_SetItemText(list, index, 1, const_cast<PWSTR>(row[1]));
    }
    add(L"Button", L"Show hidden properties", BS_AUTOCHECKBOX, 14, 216, 220,
        20);
    add(L"SysLink", L"<a>Learn more about this device</a>", 0, 14, 244, 300,
        18);
    return FALSE;
}

void Capture(HWND window, PCWSTR file) {
    RECT frame, outer;
    GetWindowRect(window, &outer);
    DwmGetWindowAttribute(window, DWMWA_EXTENDED_FRAME_BOUNDS, &frame,
                          sizeof(frame));
    int width = outer.right - outer.left, height = outer.bottom - outer.top;
    BITMAPINFO info{.bmiHeader = {.biSize = sizeof(BITMAPINFOHEADER),
                                  .biWidth = width,
                                  .biHeight = -height,
                                  .biPlanes = 1,
                                  .biBitCount = 32}};
    void* bits;
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP bitmap =
        CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    SelectObject(dc, bitmap);
    PrintWindow(window, dc, PW_RENDERFULLCONTENT);
    GdiFlush();

    // Leaves out the invisible resize border.
    int cropped = frame.right - frame.left, rows = frame.bottom - frame.top;
    info.bmiHeader.biWidth = cropped;
    info.bmiHeader.biHeight = -rows;
    BITMAPFILEHEADER header{.bfType = 0x4D42, .bfOffBits = 54};
    header.bfSize = 54 + cropped * rows * 4;
    if (FILE* output = _wfopen(file, L"wb")) {
        fwrite(&header, sizeof(header), 1, output);
        fwrite(&info.bmiHeader, sizeof(info.bmiHeader), 1, output);
        for (int y = 0; y < rows; y++) {
            fwrite(static_cast<DWORD*>(bits) +
                       (y + frame.top - outer.top) * width + frame.left -
                       outer.left,
                   4, cropped, output);
        }
        fclose(output);
    }
    DeleteDC(dc);
    DeleteObject(bitmap);
}

void CALLBACK Step(HWND sheet, UINT, UINT_PTR, DWORD) {
    if (g_step == 0) {
        Capture(sheet, g_files[1]);
        g_active = true;
        ScanSheet(sheet);
    } else {
        Capture(sheet, g_files[2]);
        KillTimer(sheet, kTimer);
        RestoreWindows();
        PropSheet_PressButton(sheet, PSBTN_CANCEL);
    }
    g_step++;
}

int CALLBACK SheetProc(HWND sheet, UINT message, LPARAM) {
    if (message == PSCB_INITIALIZED) {
        SetTimer(sheet, kTimer, 700, Step);
    }
    return 0;
}

}  // namespace

int main() {
    int count;
    g_files = CommandLineToArgvW(GetCommandLineW(), &count);
    if (count != 3) {
        return 1;
    }

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    INITCOMMONCONTROLSEX controls{sizeof(controls),
                                  ICC_LISTVIEW_CLASSES | ICC_LINK_CLASS};
    InitCommonControlsEx(&controls);
    LoadSettings();
    g_backgroundBrush = CreateSolidBrush(g_settings.background);
    g_editBrush = CreateSolidBrush(g_settings.editBackground);
    g_lineBrush = CreateSolidBrush(g_settings.editLine);
    g_focusLineBrush = CreateSolidBrush(g_settings.editFocusLine);

    // An empty dialog template with a font, 232x178 dialog units.
    struct {
        DLGTEMPLATE dialog{.style = DS_SETFONT | DS_3DLOOK | WS_CHILD,
                           .cx = 232,
                           .cy = 178};
        WORD menu = 0, windowClass = 0, title = 0, fontSize = 9;
        WCHAR font[9] = L"Segoe UI";
    } dialogTemplate;

    PCWSTR titles[] = {L"General", L"Details", L"Events"};
    std::vector<PROPSHEETPAGEW> pages;
    for (PCWSTR title : titles) {
        pages.push_back({.dwSize = sizeof(PROPSHEETPAGEW),
                         .dwFlags = PSP_DLGINDIRECT | PSP_USETITLE,
                         .pResource = &dialogTemplate.dialog,
                         .pszTitle = title,
                         .pfnDlgProc = PageProc});
    }
    PROPSHEETHEADERW header{
        .dwSize = sizeof(header),
        .dwFlags = PSH_PROPSHEETPAGE | PSH_USECALLBACK | PSH_NOCONTEXTHELP,
        .pszCaption = L"Sample Properties",
        .nPages = static_cast<UINT>(pages.size()),
        .ppsp = pages.data(),
        .pfnCallback = SheetProc};
    PropertySheetW(&header);
    FreeBrushes();
}
