// Each icon at common sizes: inside its bounds, antialiased and distinct.
#include "assembled.wh.cpp"
#include "../check.h"

using namespace monitor;

int main() {
    constexpr int side = 84;
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token = 0;
    CHECK(Gdiplus::GdiplusStartup(&token, &input, nullptr) == Gdiplus::Ok);

    BITMAPINFO info{};
    info.bmiHeader = {sizeof(info.bmiHeader), side, -side, 1, 32, BI_RGB};
    void* data = nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP bitmap =
        CreateDIBSection(dc, &info, DIB_RGB_COLORS, &data, nullptr, 0);
    CHECK(dc && bitmap && data);
    HGDIOBJ old = SelectObject(dc, bitmap);
    auto* pixels = static_cast<DWORD*>(data);

    for (int size : {12, 14, 16, 18, 20, 22, 24, 28, 32, 36, 40, 48, 56, 64}) {
        std::set<std::vector<DWORD>> shapes;
        for (unsigned i = 0; i < ARRAYSIZE(kSymbolSpans); ++i) {
            std::fill_n(pixels, side * side, 0);
            drawSymbol(dc, static_cast<Symbol>(i), 5, 5, size,
                       RGB(245, 99, 118));
            CHECK(GdiFlush());
            int lit = 0, mixed = 0;
            for (int y = 0; y < side; ++y) {
                for (int x = 0; x < side; ++x) {
                    const DWORD color = pixels[y * side + x] & 0xffffff;
                    if (!color) {
                        continue;
                    }
                    CHECK(x >= 5 && x < 5 + size && y >= 5 && y < 5 + size);
                    ++lit;
                    mixed += color != 0xf56376;
                }
            }
            CHECK(lit >= size && mixed > 4);
            CHECK(shapes.emplace(pixels, pixels + side * side).second);
        }
    }

    SelectObject(dc, old);
    DeleteObject(bitmap);
    DeleteDC(dc);
    Gdiplus::GdiplusShutdown(token);
    printf("PASS %u icons\n", unsigned(ARRAYSIZE(kSymbolSpans)));
}
