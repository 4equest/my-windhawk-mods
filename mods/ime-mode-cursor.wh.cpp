// ==WindhawkMod==
// @id              ime-mode-cursor
// @name            IME Mode on the Mouse Pointer
// @name:ja-JP      マウスポインターに IME の入力モードを表示
// @description     Shows the Japanese input mode as a small badge next to the text pointer
// @description:ja-JP 日本語入力のモード（あ・カ・A）を、文字選択ポインターの横に小さく表示します
// @version         1.0.0
// @author          4equest
// @github          https://github.com/4equest
// @include         windhawk.exe
// @compilerOptions -ladvapi32 -lgdi32 -lgdiplus -limm32 -lshcore -lshell32
// @license         MIT
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# IME Mode on the Mouse Pointer

Adds a badge to the text pointer (I-beam) which shows the current Japanese input
mode: `A` for direct or alphanumeric input, `あ` for hiragana and `カ` for
katakana. For a moment after the mode changes, the badge also appears on the
arrow, link and "unavailable" pointers.

* The badge is drawn on your current pointer images, so it works with the
  standard pointers and with custom schemes.
* The pointer is a real Windows pointer. No overlay window follows the mouse,
  and nothing is loaded into other programs.
* Only the input mode is read. The mod never sees what you type.
* With an English keyboard layout the badge is always `A`. With layouts of other
  languages there's no badge.

## Limitations

* The mode is checked about 13 times per second. Windows has no notification
  for it that covers all programs.
* Programs which draw their own pointer don't show the badge. With the Japanese
  keyboard, neither do programs running as administrator, as Windows doesn't let
  the mod read their input mode.
* Animated pointers are shown as a still image while they have a badge.
* The saved pointer scheme isn't changed. If Windhawk is terminated instead of
  closed, the badge stays until you change a pointer setting or sign out.

---

# マウスポインターに IME の入力モードを表示

文字選択ポインター（I ビーム）の横に、日本語入力の現在のモードを表示します。
直接入力と英数字は `A`、ひらがなは `あ`、カタカナは `カ` です。モードを切り替えた
直後は、矢印、リンク、「利用不可」のポインターにも短時間表示します。

* 使用中のポインターの画像に描き足すので、標準のポインターでもカスタムの
  ポインターでも使えます。
* 表示されるのは本物の Windows のポインターです。マウスを追いかけるウィンドウは
  使わず、ほかのプログラムに何も読み込みません。
* 読み取るのは入力モードだけです。入力した内容は読み取りません。
* 英語のキーボードレイアウトでは常に `A` を表示します。日本語と英語以外の
  レイアウトでは表示しません。

## 制限

* モードは1秒に約13回確認します。すべてのプログラムに対応する通知が Windows に
  ないためです。
* ポインターを独自に描画するプログラムでは表示されません。日本語キーボードでは、
  管理者として実行中のプログラムでも、Windows の制限で入力モードを読み取れない
  ため表示されません。
* アニメーションするポインターは、表示中は静止画になります。
* 保存されているポインターの設定は変更しません。Windhawk を強制終了した場合は、
  ポインターの設定を変更するかサインアウトするまで表示が残ります。
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- alphaColor: "#D7D7D7"
  $name: Color of A
  $name:ja-JP: 「A」の色
  $description: "Colors use the #RRGGBB format"
  $description:ja-JP: "色は #RRGGBB 形式で指定します"
- hiraganaColor: "#F076AB"
  $name: Color of あ
  $name:ja-JP: 「あ」の色
- katakanaColor: "#3DDDD8"
  $name: Color of カ
  $name:ja-JP: 「カ」の色
- backgroundColor: "#101313"
  $name: Badge background color
  $name:ja-JP: 背景の色
- noticeDuration: 950
  $name: Duration on other pointers
  $name:ja-JP: ほかのポインターに表示する時間
  $description: >-
    How long the badge is shown on the other pointers after the mode changes, in
    milliseconds. Use 0 to show it on the text pointer only.
  $description:ja-JP: >-
    モードの切り替え後に、文字選択以外のポインターへ表示する時間（ミリ秒）。0 なら
    文字選択ポインターだけに表示します。
- fixPinAndPerson: false
  $name: Fix the location and person pointers
  $name:ja-JP: 「場所の選択」と「人の選択」のポインターを補正する
  $description: >-
    On some systems Windows shows its default images for these two pointers even
    if the scheme has custom ones. Turn this on to set them again.
  $description:ja-JP: >-
    カスタムの画像を設定しても、Windows がこの2つだけ標準の画像で表示することが
    あります。オンにすると設定した画像を反映し直します。
*/
// ==/WindhawkModSettings==

#include <windhawk_utils.h>

#include <objidl.h>

#include <gdiplus.h>
#include <imm.h>
#include <shellscalingapi.h>

#include <algorithm>
#include <cmath>
#include <cwchar>
#include <optional>
#include <string>
#include <vector>

namespace {

enum class Mode { Alpha, Hiragana, Katakana, Unknown };
constexpr int kModeCount = 3;

struct Pointer {
    DWORD systemId;        // Slot for SetSystemCursor.
    WORD defaultResource;  // Image in user32.dll for an empty scheme entry.
    PCWSTR registryValue;  // Value under HKCU\Control Panel\Cursors.
};

// The text pointer must come first. The others only get a short notice.
constexpr Pointer kPointers[] = {
    {32513, 101, L"IBeam"},
    {32512, 100, L"Arrow"},
    {32649, 114, L"Hand"},
    {32648, 110, L"No"},
};
constexpr int kPointerCount = ARRAYSIZE(kPointers);
constexpr int kTextPointer = 0;

constexpr Pointer kPinPointer = {32671, 117, L"Pin"};
constexpr Pointer kPersonPointer = {32672, 118, L"Person"};

constexpr WCHAR kCursorsKey[] = L"Control Panel\\Cursors";
constexpr DWORD kPollInterval = 75;
constexpr DWORD kSchemeChangeDelay = 180;
constexpr DWORD kRetryDelay = 2000;
constexpr DWORD kUnknownModeGrace = 300;

struct Settings {
    COLORREF modeColors[kModeCount];
    COLORREF background;
    DWORD noticeDuration;
    bool fixPinAndPerson;
};

HANDLE g_stopEvent;
HANDLE g_reloadEvent;
HANDLE g_thread;

COLORREF ColorSetting(PCWSTR name, COLORREF fallback) {
    auto setting = WindhawkUtils::StringSetting::make(name);
    PCWSTR value = setting;
    if (*value == L'#') {
        value++;
    }

    if (wcslen(value) != 6 || wcsspn(value, L"0123456789abcdefABCDEF") != 6) {
        return fallback;
    }

    DWORD rgb = wcstoul(value, nullptr, 16);
    return RGB(rgb >> 16, (rgb >> 8) & 0xFF, rgb & 0xFF);
}

Settings LoadSettings() {
    return {
        .modeColors = {ColorSetting(L"alphaColor", RGB(215, 215, 215)),
                       ColorSetting(L"hiraganaColor", RGB(240, 118, 171)),
                       ColorSetting(L"katakanaColor", RGB(61, 221, 216))},
        .background = ColorSetting(L"backgroundColor", RGB(16, 19, 19)),
        .noticeDuration = static_cast<DWORD>(
            std::clamp(Wh_GetIntSetting(L"noticeDuration"), 0, 10000)),
        .fixPinAndPerson = Wh_GetIntSetting(L"fixPinAndPerson") != 0,
    };
}

////////////////////////////////////////////////////////////////////////////////
// Input mode

Mode ReadInputMode(HWND focus) {
    DWORD threadId = focus ? GetWindowThreadProcessId(focus, nullptr) : 0;
    if (!threadId) {
        return Mode::Unknown;
    }

    LANGID language =
        LOWORD(reinterpret_cast<UINT_PTR>(GetKeyboardLayout(threadId)));
    if (PRIMARYLANGID(language) == LANG_ENGLISH) {
        return Mode::Alpha;
    }
    if (PRIMARYLANGID(language) != LANG_JAPANESE) {
        return Mode::Unknown;
    }

    HWND ime = ImmGetDefaultIMEWnd(focus);
    if (!ime) {
        return Mode::Unknown;
    }

    constexpr WPARAM kGetConversionMode = 0x0001;  // IMC_GETCONVERSIONMODE
    constexpr WPARAM kGetOpenStatus = 0x0005;      // IMC_GETOPENSTATUS
    DWORD_PTR result = 0;
    auto query = [&](WPARAM command) {
        return SendMessageTimeoutW(
                   ime, WM_IME_CONTROL, command, 0,
                   SMTO_ABORTIFHUNG | SMTO_ERRORONEXIT | SMTO_BLOCK, 20,
                   &result) != 0;
    };

    if (!query(kGetOpenStatus)) {
        return Mode::Unknown;
    }
    if (!result) {
        return Mode::Alpha;
    }
    if (!query(kGetConversionMode)) {
        return Mode::Unknown;
    }
    if (!(result & IME_CMODE_NATIVE)) {
        return Mode::Alpha;
    }
    return result & IME_CMODE_KATAKANA ? Mode::Katakana : Mode::Hiragana;
}

// Decides when the badge is shown on pointers other than the text pointer.
class Notice {
   public:
    void Observe(HWND focus, Mode mode, ULONGLONG now, DWORD duration) {
        if (focus != m_focus || m_mode == Mode::Unknown ||
            mode == Mode::Unknown) {
            m_until = 0;
        } else if (mode != m_mode) {
            m_until = now + duration;
        }
        m_focus = focus;
        m_mode = mode;
    }

    bool IsVisible(ULONGLONG now) const {
        return m_mode != Mode::Unknown && now < m_until;
    }

    void Cancel() { m_until = 0; }

    ULONGLONG Until() const { return m_until; }

   private:
    HWND m_focus = nullptr;
    Mode m_mode = Mode::Unknown;
    ULONGLONG m_until = 0;
};

////////////////////////////////////////////////////////////////////////////////
// Pointer images

struct Image {
    int size = 0;
    int hotspotX = 0;
    int hotspotY = 0;
    // An image without an alpha channel uses the mask: a set mask pixel inverts
    // the screen with its color, as the standard text pointer does.
    bool hasAlpha = false;
    std::vector<DWORD> pixels;  // Top-down, 0xAARRGGBB, not premultiplied.
    std::vector<BYTE> mask;     // One byte per pixel, 1 keeps the screen.

    explicit Image(int size = 0)
        : size(size), pixels(size * size), mask(size * size, 1) {}

    bool IsDrawn(int index) const {
        return hasAlpha ? (pixels[index] >> 24) != 0
                        : !mask[index] || (pixels[index] & 0xFFFFFF);
    }

    RECT Bounds() const {
        RECT bounds{size, size, 0, 0};
        for (int i = 0; i < size * size; i++) {
            if (IsDrawn(i)) {
                LONG x = i % size, y = i / size;
                bounds.left = std::min(bounds.left, x);
                bounds.top = std::min(bounds.top, y);
                bounds.right = std::max(bounds.right, x + 1);
                bounds.bottom = std::max(bounds.bottom, y + 1);
            }
        }
        return bounds;
    }
};

struct Badge {
    int width = 0;
    int height = 0;
    std::vector<DWORD> pixels;
};

std::vector<DWORD> ReadBitmap(HDC dc, HBITMAP bitmap, int width, int height) {
    BITMAPINFO info{.bmiHeader = {.biSize = sizeof(BITMAPINFOHEADER),
                                  .biWidth = width,
                                  .biHeight = -height,
                                  .biPlanes = 1,
                                  .biBitCount = 32}};
    std::vector<DWORD> pixels(width * height);
    if (GetDIBits(dc, bitmap, 0, height, pixels.data(), &info,
                  DIB_RGB_COLORS) != height) {
        pixels.clear();
    }
    return pixels;
}

std::optional<Image> ReadCursor(HCURSOR cursor) {
    ICONINFO info;
    if (!GetIconInfo(cursor, &info)) {
        return std::nullopt;
    }

    std::optional<Image> result;
    BITMAP mask;
    if (GetObjectW(info.hbmMask, sizeof(mask), &mask)) {
        int size = mask.bmWidth;
        HDC dc = CreateCompatibleDC(nullptr);
        // Without a color bitmap, the lower half of the mask has the colors.
        auto maskPixels = ReadBitmap(dc, info.hbmMask, size, mask.bmHeight);
        std::vector<DWORD> colors;
        if (info.hbmColor) {
            colors = ReadBitmap(dc, info.hbmColor, size, size);
        } else if (maskPixels.size() == static_cast<size_t>(size) * size * 2) {
            colors.assign(maskPixels.begin() + size * size, maskPixels.end());
            for (auto& color : colors) {
                color &= 0xFFFFFF;
            }
        }
        DeleteDC(dc);

        if (colors.size() == static_cast<size_t>(size) * size &&
            maskPixels.size() >= colors.size()) {
            Image image(size);
            image.hotspotX = info.xHotspot;
            image.hotspotY = info.yHotspot;
            image.hasAlpha = std::any_of(colors.begin(), colors.end(),
                                         [](DWORD c) { return c >> 24; });
            for (int i = 0; i < size * size; i++) {
                image.mask[i] = (maskPixels[i] & 0xFFFFFF) != 0;
            }
            image.pixels = std::move(colors);
            result = std::move(image);
        }
    }

    DeleteObject(info.hbmMask);
    if (info.hbmColor) {
        DeleteObject(info.hbmColor);
    }
    return result;
}

HCURSOR CreateCursorFromImage(const Image& image) {
    int size = image.size;
    BITMAPINFO info{.bmiHeader = {.biSize = sizeof(BITMAPINFOHEADER),
                                  .biWidth = size,
                                  .biHeight = -size,
                                  .biPlanes = 1,
                                  .biBitCount = 32}};
    void* bits = nullptr;
    HBITMAP color =
        CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!color) {
        return nullptr;
    }
    std::copy(image.pixels.begin(), image.pixels.end(),
              static_cast<DWORD*>(bits));

    // Monochrome bitmap rows are aligned to 16 bits.
    int stride = (size + 15) / 16 * 2;
    std::vector<BYTE> maskBits(stride * size);
    for (int i = 0; i < size * size; i++) {
        bool keepScreen =
            image.hasAlpha ? !image.IsDrawn(i) : image.mask[i] != 0;
        if (keepScreen) {
            maskBits[i / size * stride + i % size / 8] |=
                0x80 >> (i % size % 8);
        }
    }
    HBITMAP mask = CreateBitmap(size, size, 1, 1, maskBits.data());

    ICONINFO iconInfo{
        .fIcon = FALSE,
        .xHotspot = static_cast<DWORD>(image.hotspotX),
        .yHotspot = static_cast<DWORD>(image.hotspotY),
        .hbmMask = mask,
        .hbmColor = color,
    };
    HCURSOR cursor = mask ? CreateIconIndirect(&iconInfo) : nullptr;
    if (mask) {
        DeleteObject(mask);
    }
    DeleteObject(color);
    return cursor;
}

// Returns how much of each badge pixel the letter covers, from 0 to 1.
std::vector<double> RenderLetter(Mode mode, int width, int height) {
    // Rendered larger and averaged, to keep the thin strokes of the kana.
    constexpr int kScale = 6;
    constexpr PCWSTR kLetters[kModeCount] = {L"A", L"あ", L"カ"};

    std::vector<double> coverage(width * height);

    Gdiplus::FontFamily preferred(L"Yu Gothic UI");
    const Gdiplus::FontFamily* family =
        preferred.IsAvailable() ? &preferred
                                : Gdiplus::FontFamily::GenericSansSerif();
    Gdiplus::GraphicsPath path;
    path.AddString(kLetters[static_cast<int>(mode)], -1, family,
                   Gdiplus::FontStyleBold, 100.0f, Gdiplus::PointF(),
                   Gdiplus::StringFormat::GenericTypographic());
    Gdiplus::RectF box;
    if (path.GetBounds(&box) != Gdiplus::Ok || box.Width <= 0 ||
        box.Height <= 0) {
        return coverage;
    }

    float scale = (mode == Mode::Alpha ? 0.61f : 0.68f) * height * kScale /
                  std::max(box.Width, box.Height);
    Gdiplus::Matrix transform(
        scale, 0, 0, scale,
        (width * kScale - box.Width * scale) / 2 - box.X * scale,
        (height * kScale - box.Height * scale) / 2 - box.Y * scale);
    path.Transform(&transform);

    Gdiplus::Bitmap bitmap(width * kScale, height * kScale,
                           PixelFormat32bppRGB);
    {
        Gdiplus::Graphics graphics(&bitmap);
        graphics.Clear(Gdiplus::Color::Black);
        graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        Gdiplus::SolidBrush brush(Gdiplus::Color::White);
        graphics.FillPath(&brush, &path);
    }

    Gdiplus::BitmapData data;
    Gdiplus::Rect area(0, 0, width * kScale, height * kScale);
    if (bitmap.LockBits(&area, Gdiplus::ImageLockModeRead, PixelFormat32bppRGB,
                        &data) != Gdiplus::Ok) {
        return coverage;
    }
    for (int y = 0; y < area.Height; y++) {
        auto row = reinterpret_cast<const DWORD*>(
            static_cast<const BYTE*>(data.Scan0) + y * data.Stride);
        for (int x = 0; x < area.Width; x++) {
            coverage[y / kScale * width + x / kScale] +=
                (row[x] & 0xFF) / (255.0 * kScale * kScale);
        }
    }
    bitmap.UnlockBits(&data);
    return coverage;
}

Badge CreateBadge(int cursorSize, Mode mode, const Settings& settings) {
    double scale = std::max(48, cursorSize) / 48.0;
    Badge badge{
        .width = static_cast<int>(std::lround(22 * scale)),
        .height = static_cast<int>(std::lround(21 * scale)),
    };
    badge.pixels.resize(badge.width * badge.height);

    auto letter = RenderLetter(mode, badge.width, badge.height);
    COLORREF accent = settings.modeColors[static_cast<int>(mode)];
    double radius = 5.5 * scale;

    for (int y = 0; y < badge.height; y++) {
        for (int x = 0; x < badge.width; x++) {
            double dx =
                std::max(0.0, radius - std::min(x, badge.width - 1 - x) - 0.5);
            double dy =
                std::max(0.0, radius - std::min(y, badge.height - 1 - y) - 0.5);
            // Distance from the rounded outline, positive inside.
            double inside = radius - std::sqrt(dx * dx + dy * dy);
            int alpha = static_cast<int>(
                std::lround(255 * std::clamp(inside + 0.5, 0.0, 1.0)));
            if (!alpha) {
                continue;
            }

            int index = y * badge.width + x;
            double outline = 0.55 * std::clamp(scale + 0.5 - inside, 0.0, 1.0);
            double strength =
                std::clamp(std::max(letter[index], outline), 0.0, 1.0);
            auto blend = [strength](int from, int to) {
                return static_cast<DWORD>(
                    std::lround(from + (to - from) * strength));
            };
            badge.pixels[index] =
                static_cast<DWORD>(alpha) << 24 |
                blend(GetRValue(settings.background), GetRValue(accent)) << 16 |
                blend(GetGValue(settings.background), GetGValue(accent)) << 8 |
                blend(GetBValue(settings.background), GetBValue(accent));
        }
    }
    return badge;
}

// Puts the badge at the bottom right of the visible part of the pointer. The
// canvas is twice as large to make room for it, and the hotspot stays in place.
std::optional<Image> AddBadge(const Image& source, const Badge& badge) {
    constexpr int kGap = 2;
    constexpr int kOverlap = 4;

    RECT bounds = source.Bounds();
    int left = bounds.right + kGap;
    int top = std::max(0L, bounds.bottom - kOverlap);
    Image result(source.size * 2);
    if (bounds.right <= bounds.left || left + badge.width > result.size ||
        top + badge.height > result.size) {
        return std::nullopt;
    }

    result.hotspotX = source.hotspotX;
    result.hotspotY = source.hotspotY;
    result.hasAlpha = source.hasAlpha;
    for (int y = 0; y < source.size; y++) {
        std::copy_n(source.pixels.begin() + y * source.size, source.size,
                    result.pixels.begin() + y * result.size);
        std::copy_n(source.mask.begin() + y * source.size, source.size,
                    result.mask.begin() + y * result.size);
    }

    for (int y = 0; y < badge.height; y++) {
        for (int x = 0; x < badge.width; x++) {
            DWORD pixel = badge.pixels[y * badge.width + x];
            int index = (top + y) * result.size + left + x;
            if (result.hasAlpha) {
                if (pixel >> 24) {
                    result.pixels[index] = pixel;
                }
            } else if (pixel >> 24 >= 128) {
                // Transparency isn't available for this kind of image.
                result.pixels[index] = pixel & 0xFFFFFF;
                result.mask[index] = 0;
            }
        }
    }
    return result;
}

////////////////////////////////////////////////////////////////////////////////
// System pointers

// Windows 11 scales loaded cursors for each monitor by default. Images of an
// exact size are needed here.
class UnscaledCursorScope {
   public:
    UnscaledCursorScope() {
        if (Function()) {
            m_previous = Function()(kCursorCreationScalingNone);
        }
    }
    ~UnscaledCursorScope() {
        if (Function()) {
            Function()(m_previous);
        }
    }
    UnscaledCursorScope(const UnscaledCursorScope&) = delete;
    UnscaledCursorScope& operator=(const UnscaledCursorScope&) = delete;

   private:
    using SetThreadCursorCreationScaling_t = UINT(WINAPI*)(UINT);
    static constexpr UINT kCursorCreationScalingNone = 1;

    static SetThreadCursorCreationScaling_t Function() {
        static auto function =
            reinterpret_cast<SetThreadCursorCreationScaling_t>(
                GetProcAddress(GetModuleHandleW(L"user32.dll"),
                               "SetThreadCursorCreationScaling"));
        return function;
    }

    UINT m_previous = 0;
};

std::wstring SchemeFile(PCWSTR registryValue) {
    WCHAR path[MAX_PATH];
    DWORD size = sizeof(path);
    // Expands environment variables.
    return RegGetValueW(HKEY_CURRENT_USER, kCursorsKey, registryValue,
                        RRF_RT_REG_SZ, nullptr, path, &size) == ERROR_SUCCESS
               ? path
               : L"";
}

HCURSOR LoadSchemePointer(const Pointer& pointer, int size) {
    UnscaledCursorScope scope;
    std::wstring file = SchemeFile(pointer.registryValue);
    HANDLE image = nullptr;
    if (!file.empty()) {
        image = LoadImageW(nullptr, file.c_str(), IMAGE_CURSOR, size, size,
                           LR_LOADFROMFILE);
    }
    if (!image) {
        image = LoadImageW(GetModuleHandleW(L"user32.dll"),
                           MAKEINTRESOURCEW(pointer.defaultResource),
                           IMAGE_CURSOR, size, size, 0);
    }
    return static_cast<HCURSOR>(image);
}

HCURSOR CreateBadgedPointer(const Pointer& pointer,
                            Mode mode,
                            int size,
                            const Settings& settings) {
    HCURSOR source = LoadSchemePointer(pointer, size);
    if (!source) {
        return nullptr;
    }

    auto image = ReadCursor(source);
    DestroyCursor(source);
    if (image) {
        image = AddBadge(*image, CreateBadge(image->size, mode, settings));
    }
    if (!image) {
        return nullptr;
    }

    UnscaledCursorScope scope;
    return CreateCursorFromImage(*image);
}

// SetSystemCursor treats an image as if it had the standard pointer size for
// the system DPI, and scales it from there. Returns the size which results in
// `pointerSize` pixels on a monitor.
int CompensatedSize(int pointerSize, int monitorMetric, int systemMetric) {
    return monitorMetric > 0 ? MulDiv(pointerSize, systemMetric, monitorMetric)
                             : 0;
}

int PointerSizeForCurrentMonitor() {
    POINT point;
    UINT dpiX, dpiY;
    if (!GetPhysicalCursorPos(&point) ||
        FAILED(
            GetDpiForMonitor(MonitorFromPoint(point, MONITOR_DEFAULTTONEAREST),
                             MDT_EFFECTIVE_DPI, &dpiX, &dpiY))) {
        return 0;
    }

    // The pointer size from the accessibility settings.
    DWORD baseSize = 32;
    DWORD size = sizeof(baseSize);
    RegGetValueW(HKEY_CURRENT_USER, kCursorsKey, L"CursorBaseSize",
                 RRF_RT_REG_DWORD, nullptr, &baseSize, &size);
    baseSize = std::clamp<DWORD>(baseSize, 32, 256);

    int result =
        CompensatedSize(MulDiv(baseSize, dpiX, USER_DEFAULT_SCREEN_DPI),
                        GetSystemMetricsForDpi(SM_CXCURSOR, dpiX),
                        GetSystemMetricsForDpi(SM_CXCURSOR, GetDpiForSystem()));
    return std::clamp(result, 32, 512);
}

bool ReloadSchemePointers() {
    return SystemParametersInfoW(SPI_SETCURSORS, 0, nullptr, 0);
}

class SystemPointers {
   public:
    explicit SystemPointers(const Settings& settings) : m_settings(settings) {
        FixPinAndPerson();
    }

    bool Update(Mode mode, int size, bool notice) {
        if (m_settings.fixPinAndPerson && size != m_pinAndPersonSize) {
            FixPinAndPerson();
        }
        if (mode == m_mode && size == m_size && notice == m_notice) {
            return true;
        }

        bool imageChanged = mode != m_mode || size != m_size;
        bool noticeEnded = m_notice && !notice;
        if (noticeEnded) {
            // Brings back the original images of the other pointers, and also
            // resets the text pointer.
            if (!Restore()) {
                return false;
            }
            imageChanged = true;
        }

        for (int i = 0; i < kPointerCount; i++) {
            bool needed = i == kTextPointer
                              ? imageChanged
                              : notice && (imageChanged || !m_notice);
            if (!needed) {
                continue;
            }

            HCURSOR cursor =
                CreateBadgedPointer(kPointers[i], mode, size, m_settings);
            if (!cursor) {
                if (i == kTextPointer) {
                    Restore();
                    return false;
                }
                continue;
            }

            m_changed = true;
            // Takes ownership of the cursor.
            if (!SetSystemCursor(cursor, kPointers[i].systemId)) {
                Wh_Log(L"SetSystemCursor failed: %u", GetLastError());
                Restore();
                return false;
            }
        }

        m_mode = mode;
        m_size = size;
        m_notice = notice;
        return true;
    }

    bool Restore() {
        if (m_changed) {
            if (!ReloadSchemePointers()) {
                return false;
            }
            m_changed = false;
            FixPinAndPerson();
        }
        m_mode = Mode::Unknown;
        m_size = 0;
        m_notice = false;
        return true;
    }

    // After Windows has loaded another scheme.
    bool SchemeChanged() {
        m_changed = true;
        return Restore();
    }

    // Leaves the pointers exactly as Windows loads them.
    void Finish() {
        if (m_changed || m_pinAndPersonFixed) {
            ReloadSchemePointers();
        }
    }

   private:
    void FixPinAndPerson() {
        if (!m_settings.fixPinAndPerson) {
            return;
        }

        int size = PointerSizeForCurrentMonitor();
        m_pinAndPersonSize = size;
        for (const auto& pointer : {kPinPointer, kPersonPointer}) {
            if (!size || SchemeFile(pointer.registryValue).empty()) {
                continue;
            }

            HCURSOR cursor = LoadSchemePointer(pointer, size);
            if (cursor && SetSystemCursor(cursor, pointer.systemId)) {
                m_pinAndPersonFixed = true;
            }
        }
    }

    const Settings& m_settings;
    Mode m_mode = Mode::Unknown;
    int m_size = 0;
    bool m_notice = false;
    bool m_changed = false;
    bool m_pinAndPersonFixed = false;
    int m_pinAndPersonSize = 0;
};

////////////////////////////////////////////////////////////////////////////////
// Worker thread

class SchemeWatcher {
   public:
    SchemeWatcher() : m_event(CreateEventW(nullptr, FALSE, FALSE, nullptr)) {
        RegOpenKeyExW(HKEY_CURRENT_USER, kCursorsKey, 0, KEY_NOTIFY, &m_key);
    }
    ~SchemeWatcher() {
        if (m_key) {
            RegCloseKey(m_key);
        }
        if (m_event) {
            CloseHandle(m_event);
        }
    }
    SchemeWatcher(const SchemeWatcher&) = delete;
    SchemeWatcher& operator=(const SchemeWatcher&) = delete;

    bool Watch() {
        return m_key && m_event &&
               RegNotifyChangeKeyValue(m_key, FALSE, REG_NOTIFY_CHANGE_LAST_SET,
                                       m_event, TRUE) == ERROR_SUCCESS;
    }

    HANDLE Event() const { return m_event; }

   private:
    HKEY m_key = nullptr;
    HANDLE m_event;
};

bool IsTextPointerShown() {
    CURSORINFO info{.cbSize = sizeof(info)};
    return GetCursorInfo(&info) &&
           info.hCursor == LoadCursorW(nullptr, IDC_IBEAM);
}

// Returns true if the settings have to be loaded again.
bool RunWithSettings(const Settings& settings) {
    SystemPointers pointers(settings);
    SchemeWatcher watcher;
    Notice notice;
    ULONGLONG schemeChangeDue = 0;
    ULONGLONG watchRetryAt = 0;
    bool watching = watcher.Watch();
    ULONGLONG lastKnownMode = 0;
    ULONGLONG retryAt = 0;

    HANDLE events[] = {g_stopEvent, g_reloadEvent, watcher.Event()};
    DWORD eventCount = watcher.Event() ? 3 : 2;

    while (true) {
        DWORD wait =
            WaitForMultipleObjects(eventCount, events, FALSE, kPollInterval);
        ULONGLONG now = GetTickCount64();
        if (wait == WAIT_OBJECT_0 + 2) {
            // A scheme is written one value at a time. Wait for the rest.
            watching = watcher.Watch();
            schemeChangeDue = now + kSchemeChangeDelay;
            continue;
        }
        if (wait != WAIT_TIMEOUT) {
            pointers.Finish();
            return wait == WAIT_OBJECT_0 + 1;
        }

        if (schemeChangeDue) {
            if (now < schemeChangeDue) {
                continue;
            }
            schemeChangeDue = pointers.SchemeChanged() ? 0 : now + kRetryDelay;
        }
        if (!watching && now >= watchRetryAt) {
            watching = watcher.Watch();
            watchRetryAt = now + kRetryDelay;
        }
        if (now < retryAt) {
            continue;
        }

        GUITHREADINFO threadInfo{.cbSize = sizeof(threadInfo)};
        HWND focus =
            GetGUIThreadInfo(0, &threadInfo) ? threadInfo.hwndFocus : nullptr;
        if (!focus) {
            focus = GetForegroundWindow();
        }

        Mode mode = ReadInputMode(focus);
        if (mode == Mode::Unknown) {
            // The mode is often unavailable for a moment while switching
            // windows. Avoid flickering.
            if (now - lastKnownMode >= kUnknownModeGrace) {
                notice.Observe(nullptr, mode, now, 0);
                pointers.Restore();
            }
            continue;
        }
        lastKnownMode = now;

        ULONGLONG previousUntil = notice.Until();
        notice.Observe(focus, mode, now, settings.noticeDuration);
        if (notice.Until() != previousUntil && IsTextPointerShown()) {
            // The change is already visible on the text pointer.
            notice.Cancel();
        }

        int size = PointerSizeForCurrentMonitor();
        if (size && !pointers.Update(mode, size, notice.IsVisible(now))) {
            retryAt = now + kRetryDelay;
        }
    }
}

DWORD WINAPI ThreadProc(void*) {
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token;
    if (Gdiplus::GdiplusStartup(&token, &input, nullptr) != Gdiplus::Ok) {
        Wh_Log(L"GdiplusStartup failed");
        return 0;
    }

    while (RunWithSettings(LoadSettings())) {
    }

    Gdiplus::GdiplusShutdown(token);
    return 0;
}

}  // namespace

BOOL WhTool_ModInit() {
    g_stopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_reloadEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!g_stopEvent || !g_reloadEvent) {
        return FALSE;
    }

    g_thread = CreateThread(nullptr, 0, ThreadProc, nullptr, 0, nullptr);
    return g_thread != nullptr;
}

void WhTool_ModSettingsChanged() {
    SetEvent(g_reloadEvent);
}

void WhTool_ModUninit() {
    SetEvent(g_stopEvent);
    WaitForSingleObject(g_thread, INFINITE);
    CloseHandle(g_thread);
    CloseHandle(g_reloadEvent);
    CloseHandle(g_stopEvent);
}

////////////////////////////////////////////////////////////////////////////////
// Windhawk tool mod implementation for mods which don't need to inject to other
// processes or hook other functions. Context:
// https://github.com/ramensoftware/windhawk/wiki/Mods-as-tools:-Running-mods-in-a-dedicated-process
//
// The mod will load and run in a dedicated windhawk.exe process.
//
// Paste the code below as part of the mod code, and use these callbacks:
// * WhTool_ModInit
// * WhTool_ModSettingsChanged
// * WhTool_ModUninit
//
// Currently, other callbacks are not supported.

bool g_isToolModProcessLauncher;
HANDLE g_toolModProcessMutex;

void WINAPI EntryPoint_Hook() {
    Wh_Log(L">");
    ExitThread(0);
}

BOOL Wh_ModInit() {
    DWORD sessionId;
    if (ProcessIdToSessionId(GetCurrentProcessId(), &sessionId) &&
        sessionId == 0) {
        return FALSE;
    }

    bool isExcluded = false;
    bool isToolModProcess = false;
    bool isCurrentToolModProcess = false;
    int argc;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLine(), &argc);
    if (!argv) {
        Wh_Log(L"CommandLineToArgvW failed");
        return FALSE;
    }

    for (int i = 1; i < argc; i++) {
        if (wcscmp(argv[i], L"-service") == 0 ||
            wcscmp(argv[i], L"-service-start") == 0 ||
            wcscmp(argv[i], L"-service-stop") == 0) {
            isExcluded = true;
            break;
        }
    }

    for (int i = 1; i < argc - 1; i++) {
        if (wcscmp(argv[i], L"-tool-mod") == 0) {
            isToolModProcess = true;
            if (wcscmp(argv[i + 1], WH_MOD_ID) == 0) {
                isCurrentToolModProcess = true;
            }
            break;
        }
    }

    LocalFree(argv);

    if (isExcluded) {
        return FALSE;
    }

    if (isCurrentToolModProcess) {
        g_toolModProcessMutex =
            CreateMutex(nullptr, TRUE, L"windhawk-tool-mod_" WH_MOD_ID);
        if (!g_toolModProcessMutex) {
            Wh_Log(L"CreateMutex failed");
            ExitProcess(1);
        }

        if (GetLastError() == ERROR_ALREADY_EXISTS) {
            Wh_Log(L"Tool mod already running (%s)", WH_MOD_ID);
            ExitProcess(1);
        }

        if (!WhTool_ModInit()) {
            ExitProcess(1);
        }

        IMAGE_DOS_HEADER* dosHeader =
            (IMAGE_DOS_HEADER*)GetModuleHandle(nullptr);
        IMAGE_NT_HEADERS* ntHeaders =
            (IMAGE_NT_HEADERS*)((BYTE*)dosHeader + dosHeader->e_lfanew);

        DWORD entryPointRVA = ntHeaders->OptionalHeader.AddressOfEntryPoint;
        void* entryPoint = (BYTE*)dosHeader + entryPointRVA;

        Wh_SetFunctionHook(entryPoint, (void*)EntryPoint_Hook, nullptr);
        return TRUE;
    }

    if (isToolModProcess) {
        return FALSE;
    }

    g_isToolModProcessLauncher = true;
    return TRUE;
}

void Wh_ModAfterInit() {
    if (!g_isToolModProcessLauncher) {
        return;
    }

    WCHAR currentProcessPath[MAX_PATH];
    switch (GetModuleFileName(nullptr, currentProcessPath,
                              ARRAYSIZE(currentProcessPath))) {
        case 0:
        case ARRAYSIZE(currentProcessPath):
            Wh_Log(L"GetModuleFileName failed");
            return;
    }

    WCHAR
    commandLine[MAX_PATH + 2 +
                (sizeof(L" -tool-mod \"" WH_MOD_ID "\"") / sizeof(WCHAR)) - 1];
    swprintf_s(commandLine, L"\"%s\" -tool-mod \"%s\"", currentProcessPath,
               WH_MOD_ID);

    HMODULE kernelModule = GetModuleHandle(L"kernelbase.dll");
    if (!kernelModule) {
        kernelModule = GetModuleHandle(L"kernel32.dll");
        if (!kernelModule) {
            Wh_Log(L"No kernelbase.dll/kernel32.dll");
            return;
        }
    }

    using CreateProcessInternalW_t = BOOL(WINAPI*)(
        HANDLE hUserToken, LPCWSTR lpApplicationName, LPWSTR lpCommandLine,
        LPSECURITY_ATTRIBUTES lpProcessAttributes,
        LPSECURITY_ATTRIBUTES lpThreadAttributes, WINBOOL bInheritHandles,
        DWORD dwCreationFlags, LPVOID lpEnvironment, LPCWSTR lpCurrentDirectory,
        LPSTARTUPINFOW lpStartupInfo,
        LPPROCESS_INFORMATION lpProcessInformation,
        PHANDLE hRestrictedUserToken);
    CreateProcessInternalW_t pCreateProcessInternalW =
        (CreateProcessInternalW_t)GetProcAddress(kernelModule,
                                                 "CreateProcessInternalW");
    if (!pCreateProcessInternalW) {
        Wh_Log(L"No CreateProcessInternalW");
        return;
    }

    STARTUPINFO si{
        .cb = sizeof(STARTUPINFO),
        .dwFlags = STARTF_FORCEOFFFEEDBACK,
    };
    PROCESS_INFORMATION pi;
    if (!pCreateProcessInternalW(nullptr, currentProcessPath, commandLine,
                                 nullptr, nullptr, FALSE, NORMAL_PRIORITY_CLASS,
                                 nullptr, nullptr, &si, &pi, nullptr)) {
        Wh_Log(L"CreateProcess failed");
        return;
    }

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
}

void Wh_ModSettingsChanged() {
    if (g_isToolModProcessLauncher) {
        return;
    }

    WhTool_ModSettingsChanged();
}

void Wh_ModUninit() {
    if (g_isToolModProcessLauncher) {
        return;
    }

    WhTool_ModUninit();
    ExitProcess(0);
}
