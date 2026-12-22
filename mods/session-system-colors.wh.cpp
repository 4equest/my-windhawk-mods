// ==WindhawkMod==
// @id              session-system-colors
// @name            Session System Colors
// @name:ja-JP      一時的なシステムカラー
// @description     Overrides six classic Windows system colors for the current session, without writing them to the registry
// @description:ja-JP Windows の従来のシステムカラー6色を、レジストリに書き込まずに、サインイン中だけ変更します
// @version         1.0.0
// @author          4equest
// @github          https://github.com/4equest
// @include         windhawk.exe
// @compilerOptions -luxtheme -lshell32
// @license         MIT
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# Session System Colors

Older programs draw their windows, buttons and selections with the classic
Windows system colors. Custom themes often leave these colors light, or set
values which don't match the rest of the theme.

This mod sets six of them for the current session: window, button and selection
backgrounds, and the text on each. It sets them again when the theme changes.

* Nothing is written to the registry or to the theme file. The previous colors
  come back when the mod is disabled, and at the next sign-in.
* A color which another program changed in the meantime is left alone.
* If Windhawk is terminated instead of closed, the colors stay until you change
  the theme or sign out.
* Nothing is changed while high contrast is on.
* Set a theme name to limit the mod to one theme. The name is compared with the
  beginning of the `.msstyles` file name, so `mytheme` matches
  `mytheme.msstyles` and `mytheme-compact.msstyles`, but not
  `mythemes.msstyles`.

Modern apps and the Windows dark mode don't use these colors.

---

# 一時的なシステムカラー

従来型のプログラムは、ウィンドウ、ボタン、選択部分の描画に Windows のシステム
カラーを使います。カスタムテーマでは、この色が明るいままだったり、テーマのほかの
部分と合わなかったりすることがあります。

この mod は、ウィンドウ、ボタン、選択部分の背景と、それぞれの文字の計6色を、
サインイン中だけ変更します。テーマが変わったときも設定し直します。

* レジストリやテーマファイルには書き込みません。mod を無効にしたときと、次に
  サインインしたときに元の色へ戻ります。
* 途中でほかのプログラムが変更した色には手を加えません。
* Windhawk を強制終了した場合は、テーマを変更するかサインアウトするまで色が残ります。
* ハイコントラストがオンの間は何も変更しません。
* テーマ名を指定すると、そのテーマのときだけ働きます。`.msstyles` ファイル名の先頭と
  比較するので、`mytheme` は `mytheme.msstyles` と `mytheme-compact.msstyles` に
  一致し、`mythemes.msstyles` には一致しません。

新しい形式のアプリと Windows のダークモードは、これらの色を使いません。
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- window: "#202020"
  $name: Window background
  $name:ja-JP: ウィンドウの背景
  $description: "Colors use the #RRGGBB format. Leave empty to keep a color."
  $description:ja-JP: "色は #RRGGBB 形式で指定します。空欄にした色は変更しません。"
- windowText: "#E6E6E6"
  $name: Window text
  $name:ja-JP: ウィンドウの文字
- buttonFace: "#202020"
  $name: Button and dialog background
  $name:ja-JP: ボタンとダイアログの背景
- buttonText: "#E6E6E6"
  $name: Button text
  $name:ja-JP: ボタンの文字
- highlight: "#3A6EA5"
  $name: Selection background
  $name:ja-JP: 選択部分の背景
- highlightText: "#FFFFFF"
  $name: Selected text
  $name:ja-JP: 選択部分の文字
- themeName: ""
  $name: Theme name
  $name:ja-JP: テーマ名
  $description: >-
    Beginning of the .msstyles file name of the theme to use the colors with.
    Leave empty to use them with any theme.
  $description:ja-JP: >-
    色を適用するテーマの .msstyles ファイル名の先頭部分。空欄ならすべてのテーマに
    適用します。
*/
// ==/WindhawkModSettings==

#include <windhawk_utils.h>

#include <uxtheme.h>

#include <array>
#include <cwchar>
#include <optional>
#include <string>

namespace {

constexpr size_t kColorCount = 6;
constexpr std::array<int, kColorCount> kColorIndexes = {
    COLOR_WINDOW,  COLOR_WINDOWTEXT, COLOR_BTNFACE,
    COLOR_BTNTEXT, COLOR_HIGHLIGHT,  COLOR_HIGHLIGHTTEXT,
};
constexpr PCWSTR kColorSettings[kColorCount] = {
    L"window",     L"windowText", L"buttonFace",
    L"buttonText", L"highlight",  L"highlightText",
};

using Colors = std::array<COLORREF, kColorCount>;
using WantedColors = std::array<std::optional<COLORREF>, kColorCount>;

std::optional<COLORREF> ParseColor(PCWSTR value) {
    if (*value == L'#') {
        value++;
    }

    if (wcslen(value) != 6 || wcsspn(value, L"0123456789abcdefABCDEF") != 6) {
        return std::nullopt;
    }

    DWORD rgb = wcstoul(value, nullptr, 16);
    return RGB(rgb >> 16, (rgb >> 8) & 0xFF, rgb & 0xFF);
}

bool ThemeFileMatches(PCWSTR path, const std::wstring& name) {
    if (name.empty()) {
        return true;
    }

    PCWSTR separator = wcsrchr(path, L'\\');
    PCWSTR file = separator ? separator + 1 : path;
    if (_wcsnicmp(file, name.c_str(), name.size()) != 0) {
        return false;
    }

    // This includes the terminator, for a complete file name.
    return wcschr(L".- _", file[name.size()]) != nullptr;
}

// Remembers which colors were replaced, so that only those are restored.
class Palette {
   public:
    // `write` receives all six colors and returns whether they were set.
    template <typename Write>
    bool Apply(const Colors& current,
               const WantedColors& wanted,
               Write&& write) {
        Colors next = current;
        for (size_t i = 0; i < kColorCount; i++) {
            next[i] = wanted[i].value_or(current[i]);
        }
        if (next == current) {
            return true;
        }

        Colors before = current;
        for (size_t i = 0; i < kColorCount; i++) {
            // Don't mistake a color which is already ours for the original.
            if (m_applied && current[i] == m_set[i]) {
                before[i] = m_before[i];
            }
        }

        if (!write(next)) {
            return false;
        }

        m_before = before;
        m_set = next;
        m_applied = true;
        return true;
    }

    template <typename Write>
    bool Restore(const Colors& current, Write&& write) {
        if (!m_applied) {
            return true;
        }

        Colors next = current;
        for (size_t i = 0; i < kColorCount; i++) {
            if (current[i] == m_set[i]) {
                next[i] = m_before[i];
            }
        }

        if (next != current && !write(next)) {
            return false;
        }

        m_applied = false;
        return true;
    }

    // Windows has already replaced the colors, there's nothing to restore.
    void Forget() { m_applied = false; }

    bool IsApplied() const { return m_applied; }

   private:
    Colors m_before{};
    Colors m_set{};
    bool m_applied = false;
};

struct {
    WantedColors colors;
    std::wstring themeName;
} g_settings;

Palette g_palette;
HWND g_window;
HANDLE g_thread;

constexpr WCHAR kWindowClass[] = L"WindhawkSessionSystemColors";
constexpr UINT kSettingsChangedMessage = WM_APP;
constexpr UINT kStopMessage = WM_APP + 1;
constexpr UINT_PTR kUpdateTimer = 1;
constexpr UINT kUpdateDelay = 350;

void LoadSettings() {
    for (size_t i = 0; i < kColorCount; i++) {
        g_settings.colors[i] =
            ParseColor(WindhawkUtils::StringSetting::make(kColorSettings[i]));
    }
    g_settings.themeName =
        WindhawkUtils::StringSetting::make(L"themeName").get();
}

bool IsHighContrast() {
    HIGHCONTRASTW info{.cbSize = sizeof(info)};
    return !SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(info), &info,
                                  0) ||
           (info.dwFlags & HCF_HIGHCONTRASTON);
}

bool ShouldApply() {
    if (IsHighContrast()) {
        return false;
    }

    WCHAR path[MAX_PATH];
    return g_settings.themeName.empty() ||
           (SUCCEEDED(GetCurrentThemeName(path, ARRAYSIZE(path), nullptr, 0,
                                          nullptr, 0)) &&
            ThemeFileMatches(path, g_settings.themeName));
}

Colors ReadColors() {
    Colors colors;
    for (size_t i = 0; i < kColorCount; i++) {
        colors[i] = GetSysColor(kColorIndexes[i]);
    }
    return colors;
}

bool WriteColors(const Colors& colors) {
    if (!SetSysColors(kColorCount, kColorIndexes.data(), colors.data())) {
        Wh_Log(L"SetSysColors failed: %u", GetLastError());
        return false;
    }
    return true;
}

void Update() {
    if (ShouldApply()) {
        g_palette.Apply(ReadColors(), g_settings.colors, WriteColors);
    } else {
        g_palette.Forget();
    }
}

LRESULT CALLBACK WindowProc(HWND window,
                            UINT message,
                            WPARAM wParam,
                            LPARAM lParam) {
    switch (message) {
        case WM_THEMECHANGED:
            // Windows sets its own colors while a theme is being applied.
            SetTimer(window, kUpdateTimer, kUpdateDelay, nullptr);
            return 0;

        case WM_SETTINGCHANGE:
            if (wParam == SPI_SETHIGHCONTRAST) {
                SetTimer(window, kUpdateTimer, kUpdateDelay, nullptr);
            }
            return 0;

        case WM_TIMER:
            if (wParam == kUpdateTimer) {
                KillTimer(window, kUpdateTimer);
                Update();
            }
            return 0;

        case kSettingsChangedMessage:
            if (!IsHighContrast()) {
                g_palette.Restore(ReadColors(), WriteColors);
            }
            LoadSettings();
            Update();
            return 0;

        case WM_CLOSE:
            // Can come from other programs. Only the mod ends the thread.
            return 0;

        case kStopMessage:
            if (!IsHighContrast()) {
                g_palette.Restore(ReadColors(), WriteColors);
            }
            DestroyWindow(window);
            return 0;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcW(window, message, wParam, lParam);
}

DWORD WINAPI ThreadProc(void* parameter) {
    HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSW windowClass{
        .lpfnWndProc = WindowProc,
        .hInstance = instance,
        .lpszClassName = kWindowClass,
    };
    RegisterClassW(&windowClass);

    // Message-only windows don't receive theme change broadcasts.
    g_window = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
                               kWindowClass, nullptr, WS_POPUP, 0, 0, 0, 0,
                               nullptr, nullptr, instance, nullptr);
    SetEvent(static_cast<HANDLE>(parameter));
    if (!g_window) {
        Wh_Log(L"CreateWindowEx failed: %u", GetLastError());
        return 0;
    }

    Update();

    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        DispatchMessageW(&message);
    }

    UnregisterClassW(kWindowClass, instance);
    return 0;
}

}  // namespace

BOOL WhTool_ModInit() {
    LoadSettings();

    HANDLE ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!ready) {
        return FALSE;
    }

    g_thread = CreateThread(nullptr, 0, ThreadProc, ready, 0, nullptr);
    if (g_thread) {
        WaitForSingleObject(ready, INFINITE);
    }
    CloseHandle(ready);

    return g_window != nullptr;
}

void WhTool_ModSettingsChanged() {
    SendMessageW(g_window, kSettingsChangedMessage, 0, 0);
}

void WhTool_ModUninit() {
    SendMessageW(g_window, kStopMessage, 0, 0);
    WaitForSingleObject(g_thread, INFINITE);
    CloseHandle(g_thread);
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
