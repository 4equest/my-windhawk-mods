// Pass a directory to write the pointer images as .bmp files for viewing.
#include "../mods/ime-mode-cursor.wh.cpp"
#include "check.h"

constexpr Mode kModes[] = {Mode::Alpha, Mode::Hiragana, Mode::Katakana};
constexpr int kSizes[] = {32, 40, 48, 56, 64, 72, 80, 96, 112, 128, 256, 512};

void TestNotice() {
    auto window = reinterpret_cast<HWND>(1);
    Notice notice;
    notice.Observe(window, Mode::Alpha, 10, 950);
    CHECK(!notice.IsVisible(10));
    notice.Observe(window, Mode::Hiragana, 100, 950);
    CHECK(notice.IsVisible(100) && notice.IsVisible(1049));
    CHECK(!notice.IsVisible(1050));
    notice.Observe(nullptr, Mode::Unknown, 2200, 0);
    CHECK(!notice.IsVisible(2200));
    notice.Observe(window, Mode::Katakana, 3000, 950);
    CHECK(!notice.IsVisible(3000));
    // Another window with a different mode isn't a change of the mode.
    notice.Observe(reinterpret_cast<HWND>(2), Mode::Alpha, 3100, 950);
    CHECK(!notice.IsVisible(3100));
    notice.Observe(reinterpret_cast<HWND>(2), Mode::Hiragana, 3200, 950);
    CHECK(notice.IsVisible(3200));
    notice.Cancel();
    CHECK(!notice.IsVisible(3200));
}

void WriteImage(const Image& image, const std::wstring& path) {
    // Composed on a light and on a dark background.
    int size = image.size;
    std::vector<DWORD> canvas(size * 2 * size);
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size * 2; x++) {
            int index = y * size + x % size;
            DWORD under = x < size ? 0xF3F3F3 : 0x202020;
            DWORD pixel = image.pixels[index];
            DWORD result = 0;
            if (image.hasAlpha) {
                DWORD alpha = pixel >> 24;
                for (int shift : {0, 8, 16}) {
                    result |= (((pixel >> shift & 0xFF) * alpha +
                                (under >> shift & 0xFF) * (255 - alpha)) /
                               255)
                              << shift;
                }
            } else {
                result = (image.mask[index] ? under : 0) ^ (pixel & 0xFFFFFF);
            }
            canvas[y * size * 2 + x] = result;
        }
    }

    BITMAPINFOHEADER info{.biSize = sizeof(info),
                          .biWidth = size * 2,
                          .biHeight = -size,
                          .biPlanes = 1,
                          .biBitCount = 32};
    BITMAPFILEHEADER header{.bfType = 0x4D42,
                            .bfOffBits = sizeof(header) + sizeof(info)};
    header.bfSize = header.bfOffBits + static_cast<DWORD>(canvas.size() * 4);
    FILE* file = _wfopen(path.c_str(), L"wb");
    CHECK(file);
    fwrite(&header, sizeof(header), 1, file);
    fwrite(&info, sizeof(info), 1, file);
    fwrite(canvas.data(), 4, canvas.size(), file);
    fclose(file);
}

void CheckBadge(const Image& before, const Image& after, const Badge& badge) {
    CHECK(after.size == before.size * 2);
    CHECK(after.hotspotX == before.hotspotX);
    CHECK(after.hotspotY == before.hotspotY);
    CHECK(after.hasAlpha == before.hasAlpha);

    // The original pointer isn't covered.
    RECT bounds = before.Bounds();
    for (int y = bounds.top; y < bounds.bottom; y++) {
        for (int x = bounds.left; x < bounds.right; x++) {
            int from = y * before.size + x, to = y * after.size + x;
            CHECK(before.pixels[from] == after.pixels[to]);
            CHECK(before.IsDrawn(from) == after.IsDrawn(to));
        }
    }
    RECT all = after.Bounds();
    CHECK(all.right > bounds.right && all.right <= after.size);
    CHECK(all.bottom > bounds.bottom - 5 && all.bottom <= after.size);
    CHECK(all.right - bounds.right <= badge.width + 2);
}

void TestImages(const Settings& settings, const WCHAR* directory) {
    for (int size : kSizes) {
        std::vector<Badge> badges;
        for (Mode mode : kModes) {
            badges.push_back(CreateBadge(size, mode, settings));
        }
        CHECK(badges[0].pixels != badges[1].pixels);
        CHECK(badges[1].pixels != badges[2].pixels);

        // The last two have an alpha channel.
        std::vector<Pointer> pointers(std::begin(kPointers),
                                      std::end(kPointers));
        pointers.push_back(kPinPointer);
        pointers.push_back(kPersonPointer);
        for (const auto& pointer : pointers) {
            // The standard image, regardless of the scheme on this computer.
            Pointer standard = {pointer.systemId, pointer.defaultResource,
                                L"No such value"};
            HCURSOR source = LoadSchemePointer(standard, size);
            CHECK(source);
            auto before = ReadCursor(source);
            DestroyCursor(source);
            CHECK(before && before->size == size);
            CHECK(before->hasAlpha ||
                  (pointer.systemId != kPinPointer.systemId &&
                   pointer.systemId != kPersonPointer.systemId));

            for (Mode mode : kModes) {
                const auto& badge = badges[static_cast<int>(mode)];
                auto image = AddBadge(*before, badge);
                if (!image) {
                    printf("No room: size %d, pointer %lu\n", size,
                           pointer.systemId);
                }
                CHECK(image);
                CheckBadge(*before, *image, badge);

                HCURSOR cursor;
                {
                    UnscaledCursorScope scope;
                    cursor = CreateCursorFromImage(*image);
                }
                CHECK(cursor);
                auto copy = ReadCursor(cursor);
                DestroyCursor(cursor);
                CHECK(copy && copy->size == image->size);
                CHECK(copy->hotspotX == image->hotspotX);
                CHECK(copy->hotspotY == image->hotspotY);
                CHECK(copy->hasAlpha == image->hasAlpha);
                for (int i = 0; i < copy->size * copy->size; i++) {
                    CHECK(copy->IsDrawn(i) == image->IsDrawn(i));
                }

                if (directory) {
                    WriteImage(*image,
                               std::wstring(directory) + L"\\" +
                                   pointer.registryValue + L"-" +
                                   std::to_wstring(size) + L"-" +
                                   std::to_wstring(static_cast<int>(mode)) +
                                   L".bmp");
                }
            }
        }
    }
}

int main() {
    int argc;
    WCHAR** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    TestNotice();
    // 48 pixels on a 150% monitor, with a system DPI of 100% and 150%.
    CHECK(CompensatedSize(48, 48, 32) == 32);
    CHECK(CompensatedSize(48, 48, 48) == 48);
    CHECK(CompensatedSize(40, 32, 48) == 60);
    CHECK(CompensatedSize(48, 0, 48) == 0);

    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token;
    CHECK(Gdiplus::GdiplusStartup(&token, &input, nullptr) == Gdiplus::Ok);
    TestImages(LoadSettings(), argc > 1 ? argv[1] : nullptr);
    Gdiplus::GdiplusShutdown(token);
}
