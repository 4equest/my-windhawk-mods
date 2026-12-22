// ==WindhawkMod==
// @id              startup-change-monitor
// @name            Startup Change Monitor
// @name:ja-JP      自動実行の変更モニター
// @description     Notifies you when a program adds, changes or removes a startup entry, scheduled task, service or shell extension, and keeps a history
// @description:ja-JP 自動実行、タスク、サービス、シェル拡張などの登録が追加・変更・削除されたことを通知し、履歴を表示します
// @version         1.0.0
// @author          4equest
// @github          https://github.com/4equest
// @license         MIT
// @include         windhawk.exe
// @compilerOptions -ladvapi32 -lshell32 -luser32 -lgdi32 -ldwmapi -lole32 -loleaut32 -lwbemuuid -lgdiplus -lcomctl32@EXTRA_LIBS@
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# Startup Change Monitor

Shows a notification when something that starts automatically is added, changed
or removed on this PC. Click the tray icon to see up to 100 changes since the
monitor started.

The mod doesn't block, undo or run any of these entries, and it doesn't send
anything over the network.

## What is monitored

- `Run`, `RunOnce` and similar registry keys, and the Startup folders
- Whether a startup entry is enabled in Task Manager or Settings
- Scheduled tasks
- Services and drivers
- Extensions that Windows loads into other programs: context menus, icon
  overlays, Office add-ins, codecs, sign-in and network providers, and others
- WMI event subscriptions

Registry keys and folders are watched through the change events of Windows. Two
sources are read periodically:

- Scheduled tasks, every 5 minutes. By default, Windows only lets administrators
  watch the folder of the tasks, so the mod asks the Task Scheduler service
  instead. If your account can list that folder, its change events are used.
- WMI, every 5 minutes if its change events aren't available, and every 30
  minutes if they are.

## History window

- Click a row to open its location in Registry Editor, Task Scheduler, File
  Explorer or WMI Tester. The registered program itself is never run.
- Click the copy button of a row to copy its location.
- Right-click a row to hide that kind of change for that entry. Hidden changes
  aren't notified. Use the filter button to show them or to remove the filter.
- `F5` checks WMI and the tasks again, and `F6` shows a test notification.

On a standard user account, Registry Editor opens at the key, and Task Scheduler
at the task if Windows is displayed in English or Japanese. On an administrator
account, these two programs ask for permission before they open, so you go to the
entry yourself. In WMI Tester, you always do. The location is shown at the bottom
of the window and can be copied.

The filters are the only thing that the mod saves. They're kept in its storage
folder in Windhawk.

## Limitations

- Changes made while the monitor isn't running aren't detected.
- Tasks that your account isn't allowed to read aren't shown, such as some tasks
  of Windows and of other users. The Task Scheduler service leaves them out
  without a warning.
- A changed task means that its definition was updated. This doesn't show whether
  the task ran, or who changed it.
- Other locations that need administrator rights can't be read either. The
  warning button lists them.
- Only the registration is compared, not the program file. Replacing a file, or
  changing the DLL of a COM class that an extension refers to, isn't detected.
- Disabled services, and the copies of per-user services that Windows creates at
  each sign-in, are left out.
- A change that is reverted within about half a second might not be shown. For
  tasks and WMI, this applies to the whole time between two readings.

---

# 自動実行の変更モニター

自動的に起動するものが追加・変更・削除されたときに通知します。通知領域の
アイコンをクリックすると、モニターの開始後の変更を100件まで確認できます。

この Mod は、登録を止めたり、元に戻したり、実行したりしません。ネットワークへの
送信も行いません。

## 監視する場所

- `Run`、`RunOnce` などのレジストリ キーと、スタートアップ フォルダー
- タスク マネージャーや設定での、スタートアップ項目の有効・無効
- タスク スケジューラのタスク
- サービスとドライバー
- Windows がほかのプログラムに読み込む拡張: 右クリック メニュー、アイコンの
  オーバーレイ、Office アドイン、コーデック、サインインやネットワークの
  プロバイダーなど
- WMI のイベント登録

レジストリ キーとフォルダーは、Windows の変更通知で監視します。次の2つは定期的に
読み直します。

- タスク: 5分ごと。Windows の既定では、タスクのフォルダーを監視できるのは管理者
  だけのため、タスク スケジューラのサービスに問い合わせます。お使いのアカウントで
  フォルダーの一覧を読める場合は、変更通知を使います。
- WMI: 変更通知を使えない場合は5分ごと、使える場合は30分ごと。

## 履歴の画面

- 行をクリックすると、登録先をレジストリ エディター、タスク スケジューラ、
  エクスプローラー、WMI テストのいずれかで開きます。登録されたプログラムは
  実行しません。
- 行のコピー ボタンで登録先をコピーします。
- 行を右クリックすると、その項目のその種類の変更を非表示にできます。非表示の
  変更は通知されません。フィルター ボタンで再表示や解除ができます。
- `F5` で WMI とタスクを再確認し、`F6` で通知をテストします。

標準ユーザーのアカウントでは、レジストリ エディターは該当するキーを開きます。
タスク スケジューラは、Windows の表示が英語か日本語なら該当するタスクを選択
します。管理者アカウントでは、この2つを開く前に許可を求められるため、項目は手動で
探してください。WMI テストでは常に手動です。登録先は画面の下部に表示され、コピー
できます。

この Mod が保存するのはフィルターだけです。Windhawk 内の Mod 用フォルダーに
保存します。

## 制限

- モニターが動いていない間の変更は検出できません。
- Windows やほかのユーザーのタスクの一部など、お使いのアカウントに読み取り権限が
  ないタスクは表示されません。タスク スケジューラのサービスは、これらを警告なしに
  除外します。
- タスクの変更は、定義が更新されたことを表します。実行の有無や変更したプログラムは
  分かりません。
- ほかの場所も、管理者権限が必要なら読み取れません。警告ボタンで一覧を確認できます。
- 比較するのは登録の内容だけで、プログラムのファイルは調べません。ファイルの
  置き換えや、拡張が参照する COM クラスの DLL の変更は検出できません。
- 無効なサービスと、サインインのたびに Windows が作るユーザーごとのサービスの
  複製は対象外です。
- 約0.5秒以内に元に戻された変更は、表示されないことがあります。タスクと WMI では、
  前回の確認から次の確認までの間に元に戻された変更も同じです。
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- trayIcon: true
  $name: Keep the tray icon
  $name:ja-JP: 通知領域にアイコンを残す
  $description: If disabled, the icon is only added while a notification is shown
  $description:ja-JP: オフにすると、通知を表示する間だけアイコンを追加します
- showNames: true
  $name: Show entry names in notifications
  $name:ja-JP: 通知に項目名を表示する
  $description: If disabled, notifications only show the number of changes
  $description:ja-JP: オフにすると、通知には変更の件数だけを表示します
- font: ""
  $name: Text font
  $name:ja-JP: 文字のフォント
  $description: Font name for the history window. Leave empty to use the system font
  $description:ja-JP: 履歴の画面で使うフォント名。空欄にすると標準のフォントを使います
- numberFont: ""
  $name: Number font
  $name:ja-JP: 数字のフォント
  $description: Font name for counts and times. Leave empty to use the system font
  $description:ja-JP: 件数と時刻に使うフォント名。空欄にすると標準のフォントを使います
#ifdef EXT_RAINMETER
- rainmeter: true
  $name: Send the changes to the Rainmeter skin
  $name:ja-JP: 変更を Rainmeter のスキンに送る
#endif
*/
// ==/WindhawkModSettings==

#define NOMINMAX

#include <windows.h>
#include <windowsx.h>

#ifdef EXT_TASK_SELECT
#include <bcrypt.h>
#endif
#include <commctrl.h>
#include <dwmapi.h>
#include <gdiplus.h>
#include <sddl.h>
#include <shellapi.h>
#include <shldisp.h>
#include <shlobj.h>
#include <taskschd.h>
#include <uiautomationclient.h>
#include <wbemidl.h>
#include <wrl/client.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <functional>
#include <initializer_list>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace monitor {

#include "strings.h"

#include "types.h"

#include "native.h"

#include "filter_file.h"

#include "filters.h"

#include "stats.h"

#include "tasks.h"

#include "wmi.h"

#include "watch.h"

#include "catalog.h"

#include "list.h"

#ifdef EXT_RAINMETER
#include "extensions/rainmeter/rainmeter.h"

#endif
#ifdef EXT_TASK_SELECT
#include "extensions/task-select/launch.h"

#endif
#include "task_open.h"

#include "reg_tree.h"

#include "jump.h"

#include "icons.h"

#ifdef EXT_LIMITED
#include "extensions/limited/receiver.h"

#endif
#ifdef EXT_WBEMTEST
#include "extensions/wbemtest/viewer.h"

#endif
#include "navigation.h"

#include "window.h"

#include "loop.h"

#ifndef MONITOR_TEST
HANDLE g_stop;
HANDLE g_thread;
std::atomic<HWND> g_window;

DWORD WINAPI Run(void*) {
    try {
        SetThreadDpiAwarenessContext(
            DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

        WCHAR storage[MAX_PATH];
        if (Wh_GetModStoragePath(storage, ARRAYSIZE(storage))) {
            filterFile::path = std::wstring(storage) + L"\\Filters.tsv";
        }

        List list;
        list.system();
        list.stats.filter.rules.load();

        Output output(list, loadSettings());
        output.quitEvent = g_stop;
        if (!output.init()) {
            Wh_Log(L"Creating the window failed");
            return 0;
        }

        g_window = output.notice;
        PostMessageW(output.notice, kSettingsChanged, 0, 0);
        output.beginWmi();
        Loop loop(
            list, g_stop,
            [&](const Stats&, unsigned added, unsigned changed,
                unsigned removed) { output.publish(added, changed, removed); });
        output.poll = [&] { loop.poll(); };
        loop.run();
        g_window = nullptr;
    } catch (...) {
        g_window = nullptr;
        Wh_Log(L"The monitor stopped because of an unexpected error");
    }
    return 0;
}
#endif

}  // namespace monitor

#ifndef MONITOR_TEST
BOOL WhTool_ModInit() {
    using namespace monitor;

    Wh_Log(L">");

    g_stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!g_stop) {
        return FALSE;
    }

    g_thread = CreateThread(nullptr, 0, Run, nullptr, 0, nullptr);
    if (!g_thread) {
        CloseHandle(g_stop);
        g_stop = nullptr;
        return FALSE;
    }

    return TRUE;
}

void WhTool_ModSettingsChanged() {
    Wh_Log(L">");

    if (HWND window = monitor::g_window) {
        PostMessageW(window, monitor::kSettingsChanged, 0, 0);
    }
}

void WhTool_ModUninit() {
    using namespace monitor;

    Wh_Log(L">");

    SetEvent(g_stop);
    WaitForSingleObject(g_thread, INFINITE);
    CloseHandle(g_thread);
    CloseHandle(g_stop);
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
#endif
