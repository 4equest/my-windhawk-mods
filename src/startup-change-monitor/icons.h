#include "icon_tables.h"

void strokeSymbol(Gdiplus::Graphics& graphics,
                  Symbol id,
                  int left,
                  int top,
                  int size,
                  COLORREF color) {
    auto index = static_cast<unsigned>(id);
    if (size < 1 || index >= ARRAYSIZE(kSymbolSpans)) {
        return;
    }
    const auto span = kSymbolSpans[index];
    graphics.SetPageUnit(Gdiplus::UnitPixel);
    graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    graphics.TranslateTransform(float(left), float(top));
    graphics.ScaleTransform(size / 24.0f, size / 24.0f);
    Gdiplus::GraphicsPath path(kSymbolPoints + span.offset,
                               kSymbolTypes + span.offset, span.count);
    // Keep GDI+ from snapping sub-1.5 px antialiased strokes down to a
    // hairline.
    float width = size < 21 ? 36.5f / size : 1.8f;
    Gdiplus::Pen pen(Gdiplus::Color(255, GetRValue(color), GetGValue(color),
                                    GetBValue(color)),
                     width);
    pen.SetLineJoin(Gdiplus::LineJoinRound);
    pen.SetStartCap(Gdiplus::LineCapRound);
    pen.SetEndCap(Gdiplus::LineCapRound);
    graphics.DrawPath(&pen, &path);
}

void drawSymbol(HDC dc,
                Symbol id,
                int left,
                int top,
                int size,
                COLORREF color) {
    if (!dc) {
        return;
    }
    Gdiplus::Graphics graphics(dc);
    strokeSymbol(graphics, id, left, top, size, color);
}

HICON traySymbol(int size, COLORREF color) {
    if (size < 12 || size > 256) {
        return nullptr;
    }
    Gdiplus::Bitmap canvas(size, size, PixelFormat32bppARGB);
    if (canvas.GetLastStatus() != Gdiplus::Ok) {
        return nullptr;
    }
    {
        Gdiplus::Graphics graphics(&canvas);
        graphics.Clear(Gdiplus::Color(0, 0, 0, 0));
        strokeSymbol(graphics, Symbol::History, 0, 0, size, color);
        if (graphics.GetLastStatus() != Gdiplus::Ok) {
            return nullptr;
        }
    }
    HICON icon = nullptr;
    return canvas.GetHICON(&icon) == Gdiplus::Ok ? icon : nullptr;
}
