// Draws the history window with fictional entries, for the images in the
// README. usage: demo.exe en|ja <output folder>
#include <windows.h>

UINT WINAPI imageDpi(HWND) {
    return 144;
}

#define GetDpiForWindow imageDpi
#include "assembled.wh.cpp"
#undef GetDpiForWindow
#include "../check.h"

using namespace monitor;

static void frame(Output& output, const std::wstring& path) {
    const int width = output.px(552), height = output.px(400);
    CHECK(SetWindowPos(output.notice, nullptr, 0, 0, width, height,
                       SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER));
    RECT client{};
    CHECK(GetClientRect(output.notice, &client));

    HDC screen = GetDC(nullptr);
    HDC dc = CreateCompatibleDC(screen);
    HBITMAP bitmap =
        CreateCompatibleBitmap(screen, client.right, client.bottom);
    HGDIOBJ old = SelectObject(dc, bitmap);
    output.render(dc, client);

    if (output.hot != Output::None) {
        output.tipText = output.hint(output.hot);
        const SIZE size = output.measureHint(client.right, client.bottom);
        CHECK(size.cx > 0);
        SetWindowPos(output.tips, nullptr, 0, 0, size.cx, size.cy,
                     SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER);
        HDC tip = CreateCompatibleDC(screen);
        HBITMAP tipBitmap = CreateCompatibleBitmap(screen, size.cx, size.cy);
        HGDIOBJ tipOld = SelectObject(tip, tipBitmap);
        output.renderHint(output.tips, tip);
        const int y = output.top() +
                      output.rowHeight() * (output.hot - int(output.first));
        BitBlt(
            dc,
            std::max(0, std::min<int>(output.px(120), client.right - size.cx)),
            y + output.px(44), size.cx, size.cy, tip, 0, 0, SRCCOPY);
        SelectObject(tip, tipOld);
        DeleteObject(tipBitmap);
        DeleteDC(tip);
    }

    SelectObject(dc, old);
    CLSID png{};
    CHECK(SUCCEEDED(
        CLSIDFromString(L"{557CF406-1A04-11D3-9A73-0000F81EF32E}", &png)));
    {
        Gdiplus::Bitmap image(bitmap, nullptr);
        CHECK(image.Save(path.c_str(), &png, nullptr) == Gdiplus::Ok);
    }
    DeleteObject(bitmap);
    DeleteDC(dc);
    ReleaseDC(nullptr, screen);
}

int wmain(int argc, wchar_t** argv) {
    CHECK(argc == 3);
    g_japanese = !wcscmp(argv[1], L"ja");
    const std::wstring folder = std::wstring(argv[2]) + L"\\";

    List list;
    auto& stats = list.stats;
    Prefs prefs;
    prefs.tray = false;
    prefs.font = prefs.numberFont = g_japanese ? L"Yu Gothic UI" : L"Segoe UI";
    Output output(list, prefs);
    CHECK(output.init() && output.gdip && output.tips);

    struct Entry {
        PCWSTR name;
        Group group;
        unsigned action;
        Kind kind;
        PCWSTR path;
        std::wstring source;
        PCWSTR time;
    };

    const std::wstring user = Tr(Str::ScopeUser), pc = Tr(Str::ScopePc);
    const Entry entries[] = {
        {L"Contoso Agent", Services, 0, Kind::Services,
         LR"(SYSTEM\CurrentControlSet\Services)", pc + Tr(Str::Service),
         L"01/15  09:12:04"},
        {L"Contoso\\Daily Backup", Tasks, 1, Kind::Tasks, L"Tasks", L"",
         L"01/15  09:30:41"},
        {L"Fabrikam Notes", Login, 2, Kind::Values,
         LR"(SOFTWARE\Microsoft\Windows\CurrentVersion\Run)", user + L"Run",
         L"01/15  10:05:18"},
        {L"Northwind Archive", Extensions, 0, Kind::Subkeys,
         LR"(SOFTWARE\Classes\Directory\shellex\ContextMenuHandlers)",
         std::wstring(Tr(Str::ContextMenu)) + L"Directory", L"01/15  10:22:50"},
        {L"Example Updater", Login, 0, Kind::Values,
         LR"(SOFTWARE\Microsoft\Windows\CurrentVersion\Run)", user + L"Run",
         L"01/15  11:47:09"},
    };

    int count = 0;
    auto next = [&](PCWSTR name = nullptr) {
        frame(output, folder +
                          (name ? name : L"frame-" + std::to_wstring(count++)) +
                          L".png");
    };
    next();
    for (const auto& entry : entries) {
        Destination where{entry.kind, entry.path,
                          {},         entry.kind == Kind::Values,
                          false,      true};
        stats.label(entry.name, entry.group, entry.action, entry.source,
                    entry.group == Services ? Tr(Str::StartAutomatic) : nullptr,
                    &where);
        stats.latest.front().time = entry.time;
        next();
    }
    output.hot = 3;
    next();
    next(L"window");
}
