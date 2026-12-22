// ==WindhawkMod==
// @id              vscode-grab-cursors
// @name            VS Code Grab Cursors
// @name:ja-JP      VS Code のつかむカーソルを変更
// @description     Replaces the open and closed hand cursors that VS Code draws by itself with your own cursor files
// @description:ja-JP VS Code が独自に表示する、開いた手と握った手のカーソルを、指定したカーソルファイルに置き換えます
// @version         1.0.0
// @author          4equest
// @github          https://github.com/4equest
// @include         Code.exe
// @architecture    x86-64
// @compilerOptions -lshcore
// @license         MIT
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# VS Code Grab Cursors

The hands shown while dragging in VS Code (CSS `grab` and `grabbing`) are
bundled with the application. They aren't part of the Windows pointer scheme,
so they stay the same when you change your mouse pointers.

Set the path of a `.cur` file for each hand in the mod settings. A hand without
a file, or with a file that can't be loaded, keeps the original cursor.

* The cursor is loaded in the right size for the monitor it's shown on. Files
  which contain several sizes look best.
* Only VS Code is affected. The pointer scheme and system cursors aren't
  changed.
* A cursor which is on the screen when the mod is disabled may stay until the
  mouse moves.

---

# VS Code のつかむカーソルを変更

VS Code でドラッグするときに表示される手（CSS の `grab` と `grabbing`）は、
アプリに内蔵されています。Windows のポインター設定には含まれないため、マウス
ポインターを変更してもこの2つだけは変わりません。

mod の設定で、それぞれの手に使う `.cur` ファイルのパスを指定してください。
指定がない場合や読み込めない場合は、元のカーソルのままです。

* 表示先のモニターに合う大きさで読み込みます。複数のサイズを含むファイルが最も
  きれいに表示されます。
* 影響するのは VS Code だけです。ポインターの設定やシステムのカーソルは変更しません。
* mod を無効にしたときに表示中だったカーソルは、マウスを動かすまで残ることが
  あります。
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- grabCursor: ""
  $name: Open hand cursor file
  $name:ja-JP: 開いた手のカーソルファイル
  $description: >-
    Path of a .cur file. Environment variables such as %USERPROFILE% can be
    used. Leave empty to keep the original.
  $description:ja-JP: >-
    .cur ファイルのパス。%USERPROFILE% などの環境変数も使えます。空欄なら元の
    カーソルを使います。
- grabbingCursor: ""
  $name: Closed hand cursor file
  $name:ja-JP: 握った手のカーソルファイル
  $description: Path of a .cur file. Leave empty to keep the original.
  $description:ja-JP: .cur ファイルのパス。空欄なら元のカーソルを使います。
- cursorSize: 32
  $name: Cursor size
  $name:ja-JP: カーソルの大きさ
  $description: >-
    Size in pixels at 100% display scaling, from 16 to 96. It's scaled for
    each monitor.
  $description:ja-JP: >-
    表示倍率100%でのピクセル数（16～96）。モニターごとの倍率に合わせて拡大します。
*/
// ==/WindhawkModSettings==

#include <windhawk_utils.h>

#include <shellscalingapi.h>

#include <algorithm>
#include <map>
#include <mutex>
#include <string>

namespace {

struct Hand {
    // Resource ID of the cursor in the VS Code executable, from Chromium.
    WORD resourceId;
    PCWSTR settingName;
    std::wstring file;
    HCURSOR original = nullptr;
    // Loaded replacements by size. A null value marks a failed load.
    std::map<int, HCURSOR> replacements;
};

Hand g_hands[] = {
    {49534, L"grabCursor"},
    {49535, L"grabbingCursor"},
};
int g_cursorSize;
std::mutex g_mutex;

using SetCursor_t = decltype(&SetCursor);
SetCursor_t SetCursor_Original;

int CursorSizeForCurrentMonitor() {
    POINT point;
    UINT dpiX, dpiY;
    if (!GetPhysicalCursorPos(&point) ||
        FAILED(
            GetDpiForMonitor(MonitorFromPoint(point, MONITOR_DEFAULTTONEAREST),
                             MDT_EFFECTIVE_DPI, &dpiX, &dpiY))) {
        return g_cursorSize;
    }

    return MulDiv(g_cursorSize, dpiX, USER_DEFAULT_SCREEN_DPI);
}

HCURSOR LoadUnscaledCursor(PCWSTR file, int size) {
    // Windows 11 scales loaded cursors for each monitor by default. The exact
    // size is requested here, so scaling has to be turned off for this call.
    using SetThreadCursorCreationScaling_t = UINT(WINAPI*)(UINT);
    static auto setScaling =
        reinterpret_cast<SetThreadCursorCreationScaling_t>(GetProcAddress(
            GetModuleHandleW(L"user32.dll"), "SetThreadCursorCreationScaling"));
    constexpr UINT kCursorCreationScalingNone = 1;

    UINT previous = setScaling ? setScaling(kCursorCreationScalingNone) : 0;
    auto cursor = static_cast<HCURSOR>(
        LoadImageW(nullptr, file, IMAGE_CURSOR, size, size, LR_LOADFROMFILE));
    if (setScaling) {
        setScaling(previous);
    }

    if (!cursor) {
        Wh_Log(L"Failed to load %s: %u", file, GetLastError());
    }

    return cursor;
}

HCURSOR ReplacementFor(HCURSOR cursor) {
    for (auto& hand : g_hands) {
        if (cursor != hand.original || hand.file.empty()) {
            continue;
        }

        int size = CursorSizeForCurrentMonitor();
        auto [it, inserted] = hand.replacements.try_emplace(size, nullptr);
        if (inserted) {
            it->second = LoadUnscaledCursor(hand.file.c_str(), size);
        }

        return it->second ? it->second : cursor;
    }

    return cursor;
}

HCURSOR OriginalFor(HCURSOR cursor) {
    for (const auto& hand : g_hands) {
        for (const auto& [size, replacement] : hand.replacements) {
            if (replacement == cursor) {
                return hand.original;
            }
        }
    }

    return cursor;
}

HCURSOR WINAPI SetCursor_Hook(HCURSOR cursor) {
    if (!cursor) {
        HCURSOR previous = SetCursor_Original(cursor);
        std::lock_guard lock(g_mutex);
        return previous ? OriginalFor(previous) : nullptr;
    }

    DWORD lastError = GetLastError();
    std::lock_guard lock(g_mutex);
    // The caller may pass back a cursor it got from GetCursor.
    HCURSOR replacement = ReplacementFor(OriginalFor(cursor));
    SetLastError(lastError);

    // Hide the replacement from the caller.
    HCURSOR previous = SetCursor_Original(replacement);
    return previous ? OriginalFor(previous) : nullptr;
}

std::wstring ExpandPath(std::wstring path) {
    // "Copy as path" in Explorer adds quotes.
    if (path.size() >= 2 && path.front() == L'"' && path.back() == L'"') {
        path = path.substr(1, path.size() - 2);
    }

    WCHAR expanded[MAX_PATH];
    DWORD length =
        ExpandEnvironmentStringsW(path.c_str(), expanded, ARRAYSIZE(expanded));
    return length && length <= ARRAYSIZE(expanded) ? expanded : path;
}

}  // namespace

BOOL Wh_ModInit() {
    g_cursorSize = std::clamp(Wh_GetIntSetting(L"cursorSize"), 16, 96);

    HMODULE executable = GetModuleHandleW(nullptr);
    for (auto& hand : g_hands) {
        hand.file = ExpandPath(
            WindhawkUtils::StringSetting::make(hand.settingName).get());
        // Chromium loads its cursors with the same function and gets the same
        // shared handle.
        hand.original =
            LoadCursorW(executable, MAKEINTRESOURCEW(hand.resourceId));
        if (!hand.original) {
            Wh_Log(L"Cursor resource %d not found", hand.resourceId);
            return FALSE;
        }
    }

    return WindhawkUtils::SetFunctionHook(SetCursor, SetCursor_Hook,
                                          &SetCursor_Original);
}

void Wh_ModUninit() {
    // A replacement that's still on the screen is left for the process.
    CURSORINFO info{.cbSize = sizeof(info)};
    if (!GetCursorInfo(&info)) {
        return;
    }

    for (auto& hand : g_hands) {
        for (auto& [size, replacement] : hand.replacements) {
            if (replacement && replacement != info.hCursor) {
                DestroyCursor(replacement);
            }
        }
        hand.replacements.clear();
    }
}

BOOL Wh_ModSettingsChanged(BOOL* bReload) {
    *bReload = TRUE;
    return TRUE;
}
