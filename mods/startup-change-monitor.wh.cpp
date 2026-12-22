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
// @compilerOptions -ladvapi32 -lshell32 -luser32 -lgdi32 -ldwmapi -lole32 -loleaut32 -lwbemuuid -lgdiplus -lcomctl32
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
*/
// ==/WindhawkModSettings==

#define NOMINMAX

#include <windows.h>
#include <windowsx.h>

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

// All user-visible text. The language follows the Windows display language:
// Japanese for Japanese, English for everything else.
enum class Str {
    Added,
    Changed,
    Removed,
    Logon,
    TaskScheduler,
    TaskMicrosoft,
    TaskWindows,
    TaskWindowsUpdate,
    Services,
    Drivers,
    Extensions,
    DefaultValue,
    LibraryRoot,
    TaskChangeHint,
    StartBoot,
    StartSystem,
    StartAutomatic,
    StartManual,
    StartDisabled,
    NowAutomatic,
    NoLongerAutomatic,
    ScopeUser,
    ScopePc,
    ScopeUser32,
    ScopePc32,
    ScopeCommon,
    StartupFolder,
    Registration,
    PolicyRun,
    Approval,
    Codecs,
    IconOverlay,
    ShellExtension,
    ActiveSetup,
    SharedTasks,
    Service,
    Driver,
    PrintMonitor,
    PolicyExtension,
    NetworkOrder,
    PrintProvider,
    SearchHook,
    BootProgram,
    FontDriver,
    ContextMenu,
    PropertySheet,
    NameResolution,
    NetworkProtocol,
    SignIn,
    SignInFilter,
    PreSignIn,
    Authentication,
    Security,
    SafeMode,
    RemoteDesktop,
    OpenHtml,
    ImageExecution,
    DirectShow,
    ImageDecoder,
    ImageEncoder,
    UrlProtocol,
    UrlFilter,
    CopyHook,
    DragDrop,
    IeToolbar,
    IeExtension,
    WmiFilter,
    WmiConsumer,
    WmiBinding,
    Entry,
    WindowTitle,
    Counts,
    NoticeTitle,
    NoticeHidden,
    NoticeMore,
    TestTitle,
    TestBody,
    Unmonitored,
    RecheckPending,
    AccessDenied,
    Unreadable,
    WmiUnreadable,
    NotStarted,
    FilterLoadError,
    FilterCount,
    FilterHelp,
    WmiRecheck,
    TasksPeriodic,
    Stopped,
    Checking,
    CheckPending,
    ReceivingEvents,
    FiveMinutes,
    TestNotice,
    CopyLocation,
    Dismiss,
    OpenWmiList,
    FileExplorer,
    RegistryEditor,
    HiddenItem,
    CannotSave,
    CannotFilter,
    HideItem,
    ShowItem,
    SessionOnly,
    ShowHidden,
    RemoveFilter,
    ReloadFilters,
    CannotLoadFilters,
    CannotCopy,
    Copied,
    CannotStart,
    NoChanges,
    NoVisibleChanges,
    CannotFindKey,
    RemovedKey,
    UnsafeKeyName,
    MissingKey,
    ParentKey,
    CannotFindUser,
    StartupMissing,
    CannotOpenStartup,
    RemovedStartup,
    CannotSelectStartup,
    UseTaskScheduler,
    ShellUnavailable,
    CannotFindLocation,
    TaskInitFailed,
    TaskToolMissing,
    OpenFailed,
    TaskOpenFailed,
    RemovedTask,
    SelectTask,
    InvalidTaskPath,
    InvalidKeyPath,
    WindowsFolderMissing,
    RegistryOpenFailed,
    SelectKey,
    WmiOpenFailed,
    SelectWmi,
    Count
};

// Separates the parts of one line.
constexpr WCHAR kGap[] = L"  ";

struct Translation {
    Str id;
    PCWSTR en;
    PCWSTR ja;
};

// "{}" is replaced by Format().
constexpr Translation kStrings[] = {
    {Str::Added, L"Added", L"追加"},
    {Str::Changed, L"Changed", L"変更"},
    {Str::Removed, L"Removed", L"削除"},
    {Str::Logon, L"Logon", L"ログオン"},
    {Str::TaskScheduler, L"Task Scheduler", L"タスク スケジューラ"},
    {Str::TaskMicrosoft, L"Task Scheduler · Microsoft",
     L"タスク スケジューラ · Microsoft"},
    {Str::TaskWindows, L"Task Scheduler · Windows",
     L"タスク スケジューラ · Windows"},
    {Str::TaskWindowsUpdate, L"Task Scheduler · Windows Update",
     L"タスク スケジューラ · Windows Update"},
    {Str::Services, L"Services", L"サービス"},
    {Str::Drivers, L"Drivers", L"ドライバー"},
    {Str::Extensions, L"Extensions", L"拡張"},
    {Str::DefaultValue, L"(default)", L"（既定）"},
    {Str::LibraryRoot, L"Library root", L"ライブラリ直下"},
    {Str::TaskChangeHint,
     L"The task definition was updated. This doesn't mean that the task ran.",
     L"タスクの定義が更新されました。実行されたとは限りません。"},
    {Str::StartBoot, L"Boot", L"ブート"},
    {Str::StartSystem, L"System", L"システム"},
    {Str::StartAutomatic, L"Automatic", L"自動"},
    {Str::StartManual, L"Manual", L"手動"},
    {Str::StartDisabled, L"Disabled", L"無効"},
    {Str::NowAutomatic, L"Starts automatically now", L"自動開始へ"},
    {Str::NoLongerAutomatic, L"No longer starts automatically",
     L"自動開始を解除"},
    {Str::ScopeUser, L"User ", L"個人 "},
    {Str::ScopePc, L"PC ", L"PC "},
    {Str::ScopeUser32, L"User (32-bit) ", L"個人32 "},
    {Str::ScopePc32, L"PC (32-bit) ", L"PC32 "},
    {Str::ScopeCommon, L"All users ", L"共通 "},
    {Str::StartupFolder, L"Startup folder", L"スタートアップ"},
    {Str::Registration, L"Registration", L"登録設定"},
    {Str::PolicyRun, L"policy Run", L"ポリシー Run"},
    {Str::Approval, L"startup approval ", L"承認 "},
    {Str::Codecs, L"codec", L"コーデック"},
    {Str::IconOverlay, L"icon overlay", L"アイコン拡張"},
    {Str::ShellExtension, L"shell extension", L"シェル拡張"},
    {Str::ActiveSetup, L"Active Setup", L"初回設定"},
    {Str::SharedTasks, L"shared task", L"共有タスク"},
    {Str::Service, L"service", L"サービス"},
    {Str::Driver, L"driver", L"ドライバー"},
    {Str::PrintMonitor, L"print monitor", L"印刷モニター"},
    {Str::PolicyExtension, L"Group Policy extension", L"ポリシー拡張"},
    {Str::NetworkOrder, L"network provider order", L"ネットワーク順序"},
    {Str::PrintProvider, L"print provider", L"印刷プロバイダー"},
    {Str::SearchHook, L"search hook", L"検索拡張"},
    {Str::BootProgram, L"boot program", L"起動処理"},
    {Str::FontDriver, L"font driver", L"フォントドライバー"},
    {Str::ContextMenu, L"Context menu ", L"メニュー "},
    {Str::PropertySheet, L"Property sheet ", L"プロパティ "},
    {Str::NameResolution, L"name resolution ", L"名前解決 "},
    {Str::NetworkProtocol, L"network protocol ", L"通信プロトコル "},
    {Str::SignIn, L"sign-in", L"サインイン"},
    {Str::SignInFilter, L"sign-in filter", L"サインインの絞り込み"},
    {Str::PreSignIn, L"pre-sign-in connection", L"サインイン前の接続"},
    {Str::Authentication, L"authentication", L"認証"},
    {Str::Security, L"security provider", L"セキュリティ"},
    {Str::SafeMode, L"safe mode", L"セーフモード"},
    {Str::RemoteDesktop, L"remote connection", L"リモート接続"},
    {Str::OpenHtml, L"HTML open command", L"HTML を開く"},
    {Str::ImageExecution, L"launch debugger/verifier",
     L"起動時の検証・デバッグ"},
    {Str::DirectShow, L"DirectShow", L"DirectShow"},
    {Str::ImageDecoder, L"image decoder", L"画像デコーダー"},
    {Str::ImageEncoder, L"image encoder", L"画像エンコーダー"},
    {Str::UrlProtocol, L"URL protocol", L"プロトコル"},
    {Str::UrlFilter, L"URL filter", L"通信フィルター"},
    {Str::CopyHook, L"copy hook", L"コピー拡張"},
    {Str::DragDrop, L"drag and drop ", L"ドラッグ "},
    {Str::IeToolbar, L"IE toolbar", L"IE ツールバー"},
    {Str::IeExtension, L"IE extension", L"IE 拡張"},
    {Str::WmiFilter, L"WMI filter", L"WMI フィルター"},
    {Str::WmiConsumer, L"WMI consumer", L"WMI 受信先"},
    {Str::WmiBinding, L"WMI binding", L"WMI 関連付け"},
    {Str::Entry, L"Entry {}", L"登録 {}"},
    {Str::WindowTitle, L"Startup changes", L"自動実行の変更"},
    {Str::Counts, L"Added {}    Changed {}    Removed {}",
     L"追加 {}    変更 {}    削除 {}"},
    {Str::NoticeTitle, L"Startup  {}", L"自動実行  {}"},
    {Str::NoticeHidden, L"Open this notification to see the change history.",
     L"通知を開くと、変更履歴を確認できます。"},
    {Str::NoticeMore, L"    and {} more", L"    ほか {} 件"},
    {Str::TestTitle, L"Startup changes: test", L"自動実行の変更  テスト"},
    {Str::TestBody,
     L"Notifications are working.\nNo registration or change count was "
     L"affected.",
     L"通知の動作を確認しました。\n実際の登録と変更件数には影響しません。"},
    {Str::Unmonitored, L"Locations not monitored", L"監視できない場所"},
    {Str::RecheckPending, L"waiting to retry", L"再確認待ち"},
    {Str::AccessDenied, L"access denied", L"アクセス権限なし"},
    {Str::Unreadable, L"unreadable entry", L"取得できない項目"},
    {Str::WmiUnreadable, L"WMI classes that can't be read: {}",
     L"WMI  取得できないクラス {}"},
    {Str::NotStarted, L"Locations where monitoring couldn't start: {}",
     L"監視を開始できなかった場所 {}"},
    {Str::FilterLoadError,
     L"The filters can't be loaded\nOpen the menu to reload them",
     L"フィルターを読み込めません\n設定を再読込"},
    {Str::FilterCount, L"Filters: {}", L"フィルター  {} 件"},
    {Str::FilterHelp, L"Right-click a history row to add one",
     L"履歴の行を右クリックして指定"},
    {Str::WmiRecheck, L"Check WMI and tasks again  F5",
     L"WMI とタスクを再確認  F5"},
    {Str::TasksPeriodic, L"Tasks: checked every 5 minutes",
     L"タスク: 5分ごとに再確認"},
    {Str::Stopped, L"Stopped", L"停止中"},
    {Str::Checking, L"Checking", L"確認中"},
    {Str::CheckPending, L"Waiting before the next check", L"再確認待ち"},
    {Str::ReceivingEvents, L"WMI: receiving change events",
     L"WMI: 変更通知を受信中"},
    {Str::FiveMinutes, L"WMI: checked every 5 minutes",
     L"WMI: 5分ごとに再確認"},
    {Str::TestNotice, L"Test the notification  F6", L"通知をテスト  F6"},
    {Str::CopyLocation, L"Copy location", L"登録先をコピー"},
    {Str::Dismiss, L"Close", L"閉じる"},
    {Str::OpenWmiList, L"Open in WMI Tester", L"WMI テストで一覧を開く"},
    {Str::FileExplorer, L"File Explorer", L"エクスプローラー"},
    {Str::RegistryEditor, L"Registry Editor", L"レジストリ エディター"},
    {Str::HiddenItem, L"Hidden", L"非表示"},
    {Str::CannotSave,
     L"Can't save. Check whether the file was changed or is read-only",
     L"保存できません。設定の変更や書き込み権限を確認してください"},
    {Str::CannotFilter, L"This entry can't be filtered",
     L"この項目にはフィルターを設定できません"},
    {Str::HideItem, L"Hide \"{}\" for this entry", L"この項目の「{}」を非表示"},
    {Str::ShowItem, L"Show \"{}\" for this entry", L"この項目の「{}」を再表示"},
    {Str::SessionOnly, L" (this session only)", L"（今回のみ）"},
    {Str::ShowHidden, L"Show hidden history", L"非表示の履歴も表示"},
    {Str::RemoveFilter, L"Remove  {}", L"解除  {}"},
    {Str::ReloadFilters, L"Reload filters", L"設定を再読込"},
    {Str::CannotLoadFilters, L"The filters can't be loaded",
     L"フィルターを読み込めません"},
    {Str::CannotCopy, L"Can't copy", L"コピーできません"},
    {Str::Copied, L"Copied", L"コピーしました"},
    {Str::CannotStart, L"Can't open", L"起動できません"},
    {Str::NoChanges, L"No changes", L"変更なし"},
    {Str::NoVisibleChanges, L"Nothing to show", L"表示対象なし"},
    {Str::CannotFindKey, L"The registry key can't be determined",
     L"登録先のキーを特定できません"},
    {Str::RemovedKey, L"The entry was removed, so its key was opened",
     L"削除済みのため、登録先のキーを開きました"},
    {Str::UnsafeKeyName,
     L"The name can't be passed safely, so the parent key was opened",
     L"項目名を安全に指定できないため、親キーを開きました"},
    {Str::MissingKey, L"The registry key doesn't exist or can't be read",
     L"登録先のキーが存在しないか、参照できません"},
    {Str::ParentKey,
     L"The key is missing or unreadable, so a parent key was opened",
     L"登録先が見つからないか参照できないため、親キーを開きました"},
    {Str::CannotFindUser, L"The current user's registry can't be determined",
     L"現在のユーザーの登録先を特定できません"},
    {Str::StartupMissing, L"The Startup folder is missing or can't be read",
     L"スタートアップ フォルダーが見つからないか、参照できません"},
    {Str::CannotOpenStartup, L"The Startup folder can't be opened",
     L"スタートアップ フォルダーを開けません"},
    {Str::RemovedStartup,
     L"The entry was removed, so the Startup folder was opened",
     L"削除済みのため、スタートアップ フォルダーを開きました"},
    {Str::CannotSelectStartup,
     L"The entry can't be selected, so the Startup folder was opened",
     L"項目を選択できないため、スタートアップ フォルダーを開きました"},
    {Str::UseTaskScheduler, L"Check this entry in Task Scheduler",
     L"タスク スケジューラで確認してください"},
    {Str::ShellUnavailable, L"The Windows shell can't be initialized",
     L"Windows の表示機能を初期化できません"},
    {Str::CannotFindLocation, L"The location can't be determined",
     L"登録先を特定できません"},
    {Str::TaskInitFailed, L"Task Scheduler can't be initialized",
     L"タスク スケジューラを初期化できません"},
    {Str::TaskToolMissing, L"Task Scheduler wasn't found",
     L"タスク スケジューラが見つかりません"},
    {Str::OpenFailed, L"Can't open this entry", L"表示失敗"},
    {Str::TaskOpenFailed, L"Task Scheduler can't be opened",
     L"タスク スケジューラを開けません"},
    {Str::RemovedTask, L"The task was removed. Check its original folder",
     L"削除済みのため、元の登録先を確認してください"},
    {Str::SelectTask, L"Select the task shown below in Task Scheduler",
     L"タスク スケジューラで下記のタスクを選択してください"},
    {Str::InvalidTaskPath, L"The task path can't be verified",
     L"タスクのパスを確認できません"},
    {Str::InvalidKeyPath, L"The key path can't be verified",
     L"キーの場所を確認できません"},
    {Str::WindowsFolderMissing, L"The Windows folder wasn't found",
     L"Windows フォルダーが見つかりません"},
    {Str::RegistryOpenFailed, L"Registry Editor can't be opened",
     L"レジストリ エディターを開けません"},
    {Str::SelectKey,
     L"Copy the location below to the address bar of Registry Editor",
     L"下記の登録先をレジストリ エディターのアドレス バーに貼り付けてください"},
    {Str::WmiOpenFailed, L"WMI Tester can't be opened",
     L"WMI テストを開けません"},
    {Str::SelectWmi,
     L"In root\\subscription, use Enum Instances with this class",
     L"root\\subscription で、下記のクラスのインスタンスを列挙してください"},
};

constexpr bool StringsAreComplete() {
    size_t index = 0;
    for (const auto& item : kStrings) {
        if (item.id != static_cast<Str>(index++) || !item.en || !*item.en ||
            !item.ja || !*item.ja) {
            return false;
        }
    }
    return index == static_cast<size_t>(Str::Count);
}
static_assert(StringsAreComplete());

bool g_japanese = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_JAPANESE;

PCWSTR Tr(Str id) {
    const auto& item = kStrings[static_cast<size_t>(id)];
    return g_japanese ? item.ja : item.en;
}

std::wstring Format(Str id, std::initializer_list<std::wstring> values) {
    std::wstring result = Tr(id);
    size_t pos = 0;
    for (const auto& value : values) {
        pos = result.find(L"{}", pos);
        if (pos == std::wstring::npos) {
            break;
        }
        result.replace(pos, 2, value);
        pos += value.size();
    }
    return result;
}

struct NoCaseLess {
    bool operator()(const std::wstring& a, const std::wstring& b) const {
        // With the lengths, since the name of a registry value can contain NUL.
        return CompareStringOrdinal(a.data(), int(a.size()), b.data(),
                                    int(b.size()), TRUE) == CSTR_LESS_THAN;
    }
};
enum class Kind { Values, Approval, Subkeys, Services, Startup, Tasks };

enum Group { Login, Tasks, Services, Drivers, Extensions, Groups };

PCWSTR GroupName(Group group) {
    constexpr Str names[] = {Str::Logon, Str::TaskScheduler, Str::Services,
                             Str::Drivers, Str::Extensions};
    return Tr(names[group]);
}

constexpr int kWindowsUpdate = 3;

PCWSTR TaskAreaName(int area) {
    constexpr Str names[] = {Str::TaskScheduler, Str::TaskMicrosoft,
                             Str::TaskWindows, Str::TaskWindowsUpdate};
    return Tr(names[area]);
}

struct Record {
    Group group;
    uint64_t rev;
    bool relevant = true;
    DWORD start = 0xffffffff;
};

using Map = std::map<std::wstring, Record, NoCaseLess>;

std::wstring shortName(std::wstring name, size_t n = 72) {
    for (auto& ch : name) {
        if (ch < 32 || (ch >= 127 && ch < 160) ||
            (ch >= 0x2028 && ch <= 0x202e) || (ch >= 0x2066 && ch <= 0x2069) ||
            ch == 0x200e || ch == 0x200f) {
            ch = L' ';
        }
    }
    if (name.size() > n) {
        if (n && IS_HIGH_SURROGATE(name[n - 1])) {
            --n;
        }
        name.resize(n);
        name += L"…";
    }
    if (name.empty()) {
        return Tr(Str::DefaultValue);
    }
    return name;
}

PCWSTR ActionName(unsigned action) {
    constexpr Str names[] = {Str::Added, Str::Changed, Str::Removed};
    return Tr(names[action]);
}

unsigned secondsOfDay(const SYSTEMTIME& t) {
    return 3600u * t.wHour + 60u * t.wMinute + t.wSecond;
}

struct Destination {
    Kind mode = Kind::Values;
    std::wstring path, key;
    bool user = false, wow32 = false, valid = false;
    int wmi = -1;
};

struct Row {
    std::wstring time, action, source, name;
    unsigned actionId;
    Group group;
    unsigned seconds;
    bool exactName;
    Destination dest;
    bool quiet = false;
    std::wstring taskFolder;
    int taskArea = 0;
};

// Labels describe registration folders only. They cannot establish who
// created a task, whether its target is trusted, or whether it ever ran.
int taskArea(const std::wstring& key) {
    auto under = [&](PCWSTR folder) {
        auto n = static_cast<int>(wcslen(folder));
        return key.size() > size_t(n) &&
               CompareStringOrdinal(key.data(), n, folder, n, TRUE) ==
                   CSTR_EQUAL;
    };
    if (under(L"Microsoft\\Windows\\UpdateOrchestrator\\")) {
        return kWindowsUpdate;
    }
    if (under(L"Microsoft\\Windows\\")) {
        return 2;
    }
    if (under(L"Microsoft\\")) {
        return 1;
    }
    return 0;
}

using Hidden = std::vector<std::wstring>;
using RuleSet = std::set<std::wstring, NoCaseLess>;

// A marker for detecting differences within the session. The data itself, such
// as command lines, is never stored or logged.
uint64_t fingerprint(const BYTE* p, DWORD n, DWORD type) {
    uint64_t h = type;
    for (DWORD i = 0; i < n; i++) {
        h = (h * 1099511628211ull) ^ p[i];
    }
    return h;
}

// windhawk.exe is a 32-bit program, also on 64-bit Windows. There, Windows
// redirects System32 and regedit.exe to the 32-bit versions, so the real ones
// need explicit handling. In a native process, nothing changes.
namespace native {
bool redirected() {
    BOOL wow64 = FALSE;
    return IsWow64Process(GetCurrentProcess(), &wow64) && wow64;
}

// The real System32 folder, for opening files. Only this process understands
// the path, so it must not be displayed or passed to another process.
std::wstring systemFolder() {
    WCHAR path[MAX_PATH]{};
    const bool wow64 = redirected();
    const UINT size = wow64 ? GetSystemWindowsDirectoryW(path, MAX_PATH)
                            : GetSystemDirectoryW(path, MAX_PATH);
    if (!size || size >= MAX_PATH) {
        return {};
    }
    return wow64 ? std::wstring(path) + L"\\Sysnative" : path;
}

// Turns off the redirection for the current thread. Libraries loaded in the
// meantime would be of the wrong kind, so keep the scope to a single call.
struct Unredirected {
    PVOID previous = nullptr;
    bool active = redirected() && Wow64DisableWow64FsRedirection(&previous);

    Unredirected() = default;
    Unredirected(const Unredirected&) = delete;

    ~Unredirected() {
        if (active) {
            Wow64RevertWow64FsRedirection(previous);
        }
    }
};

// Starts a Windows tool by its ordinary path. Returns a Windows error code.
DWORD start(const std::wstring& exe,
            std::wstring command,
            const std::wstring& folder,
            STARTUPINFOW& startup,
            PROCESS_INFORMATION& process) {
    Unredirected scope;
    if (CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, FALSE, 0,
                       nullptr, folder.c_str(), &startup, &process)) {
        return ERROR_SUCCESS;
    }
    return GetLastError();
}

// Starts a Windows tool that needs elevation. Explorer does it, since it's a
// native process, and Windows then shows the UAC prompt as usual. The caller
// initializes COM.
bool openThroughExplorer(const std::wstring& exe,
                         const std::wstring& arguments,
                         const std::wstring& folder) {
    using Microsoft::WRL::ComPtr;

    struct Text {
        BSTR value;

        explicit Text(const std::wstring& text)
            : value(SysAllocStringLen(text.data(), UINT(text.size()))) {}

        Text(const Text&) = delete;

        ~Text() { SysFreeString(value); }

        VARIANT variant() const {
            VARIANT result{};
            result.vt = VT_BSTR;
            result.bstrVal = value;
            return result;
        }
    };

    // SID_STopLevelBrowser isn't in the import libraries of the compiler.
    constexpr GUID kTopLevelBrowser = {
        0x4C96BE40,
        0x915C,
        0x11CF,
        {0x99, 0xD3, 0x00, 0xAA, 0x00, 0x4A, 0xE8, 0x37}};
    VARIANT desktop{}, empty{};
    desktop.vt = VT_I4;
    desktop.lVal = CSIDL_DESKTOP;
    long window = 0;
    ComPtr<IShellWindows> windows;
    ComPtr<IDispatch> dispatch, background, application;
    ComPtr<IServiceProvider> services;
    ComPtr<IShellBrowser> browser;
    ComPtr<IShellView> view;
    ComPtr<IShellFolderViewDual> folderView;
    ComPtr<IShellDispatch2> shell;
    if (FAILED(CoCreateInstance(__uuidof(ShellWindows), nullptr,
                                CLSCTX_LOCAL_SERVER, IID_PPV_ARGS(&windows))) ||
        windows->FindWindowSW(&desktop, &empty, SWC_DESKTOP, &window,
                              SWFO_NEEDDISPATCH, &dispatch) != S_OK ||
        FAILED(dispatch.As(&services)) ||
        FAILED(
            services->QueryService(kTopLevelBrowser, IID_PPV_ARGS(&browser))) ||
        FAILED(browser->QueryActiveShellView(&view)) ||
        FAILED(
            view->GetItemObject(SVGIO_BACKGROUND, IID_PPV_ARGS(&background))) ||
        FAILED(background.As(&folderView)) ||
        FAILED(folderView->get_Application(&application)) ||
        FAILED(application.As(&shell))) {
        return false;
    }

    DWORD explorer = 0;
    if (GetWindowThreadProcessId(GetShellWindow(), &explorer)) {
        AllowSetForegroundWindow(explorer);
    }

    const Text file(exe), parameters(arguments), directory(folder),
        verb(L"open");
    VARIANT show{};
    show.vt = VT_I4;
    show.lVal = SW_SHOWNORMAL;
    return file.value && parameters.value && directory.value && verb.value &&
           SUCCEEDED(shell->ShellExecute(file.value, parameters.variant(),
                                         directory.variant(), verb.variant(),
                                         show));
}
}  // namespace native

// The saved filters: UTF-8, one rule per line. The file is written only when
// the user edits a filter.
namespace filterFile {
std::wstring path;  // set before the first use
constexpr size_t maxBytes = 256 * 1024, maxRules = 4096, maxLine = 32768;

struct File {
    HANDLE h = INVALID_HANDLE_VALUE;
    bool discard = false;
    File() = default;
    File(const File&) = delete;
    File& operator=(const File&) = delete;

    ~File() {
        if (h == INVALID_HANDLE_VALUE) {
            return;
        }
        if (discard) {
            FILE_DISPOSITION_INFO remove{TRUE};
            SetFileInformationByHandle(h, FileDispositionInfo, &remove,
                                       sizeof(remove));
        }
        CloseHandle(h);
    }
};

// Pin each directory against renames and refuse junctions/symlinks. Never
// follow a redirect.
struct Parents {
    std::deque<File> dirs;

    bool open(const std::wstring& full = path) {
        for (auto i = full.find(L'\\', 3); i != std::wstring::npos;
             i = full.find(L'\\', i + 1)) {
            if (dirs.size() == 32) {
                return false;
            }
            auto& d = dirs.emplace_back();
            d.h = CreateFileW(
                full.substr(0, i).c_str(),
                FILE_LIST_DIRECTORY | FILE_READ_ATTRIBUTES,
                FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
                nullptr);
            BY_HANDLE_FILE_INFORMATION info{};
            if (d.h == INVALID_HANDLE_VALUE ||
                !GetFileInformationByHandle(d.h, &info) ||
                !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
                (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
                return false;
            }
        }
        return true;
    }
};

static bool validLine(const std::wstring& line) {
    if (line.empty() || line.size() > maxLine) {
        return false;
    }
    for (auto c : line) {
        if ((c < 32 && c != L'\t') || (c >= 127 && c < 160) || c == 0xfeff ||
            (c >= 0x2028 && c <= 0x202e) || (c >= 0x2066 && c <= 0x2069) ||
            c == 0x200e || c == 0x200f) {
            return false;
        }
    }
    return true;
}

static bool decode(const std::string& bytes, RuleSet& rows) {
    if (bytes.size() > maxBytes) {
        return false;
    }
    if (bytes.empty()) {
        return true;
    }
    const auto n =
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(),
                            int(bytes.size()), nullptr, 0);
    if (!n) {
        return false;
    }
    std::wstring text(n, L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(),
                            int(bytes.size()), text.data(), n) != n) {
        return false;
    }
    for (size_t i = text.front() == 0xfeff ? 1 : 0; i < text.size();) {
        auto end = text.find(L'\n', i);
        auto line = text.substr(i, end - i);
        if (end != std::wstring::npos && !line.empty() &&
            line.back() == L'\r') {
            line.pop_back();
        }
        if (!validLine(line) || rows.size() >= maxRules ||
            !rows.insert(std::move(line)).second) {
            return false;
        }
        if (end == std::wstring::npos) {
            break;
        }
        i = end + 1;
    }
    return true;
}

static bool encode(const RuleSet& rows, std::string& bytes) {
    if (rows.size() > maxRules) {
        return false;
    }
    for (const auto& line : rows) {
        if (!validLine(line)) {
            return false;
        }
        int n =
            WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, line.data(),
                                int(line.size()), nullptr, 0, nullptr, nullptr);
        auto pos = bytes.size();
        if (!n || pos + n + 1 > maxBytes) {
            return false;
        }
        bytes.resize(pos + n + 1);
        if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, line.data(),
                                int(line.size()), bytes.data() + pos, n,
                                nullptr, nullptr) != n) {
            return false;
        }
        bytes.back() = '\n';
    }
    return true;
}

static bool read(File& file, RuleSet& rows, bool writing) {
    file.h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                         OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file.h == INVALID_HANDLE_VALUE) {
        return GetLastError() == ERROR_FILE_NOT_FOUND;
    }
    BY_HANDLE_FILE_INFORMATION info{};
    if (!GetFileInformationByHandle(file.h, &info) ||
        info.nNumberOfLinks != 1 ||
        (info.dwFileAttributes &
         (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)) ||
        (writing && (info.dwFileAttributes &
                     (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_SYSTEM |
                      FILE_ATTRIBUTE_HIDDEN))) ||
        info.nFileSizeHigh || info.nFileSizeLow > maxBytes) {
        return false;
    }
    std::string bytes(info.nFileSizeLow, '\0');
    DWORD got = 0;
    return (bytes.empty() ||
            (ReadFile(file.h, bytes.data(), info.nFileSizeLow, &got, nullptr) &&
             got == info.nFileSizeLow)) &&
           decode(bytes, rows);
}

std::wstring folder() {
    return path.substr(0, path.rfind(L'\\'));
}

bool load(RuleSet& out) {
    try {
        if (path.empty()) {
            return false;
        }
        if (GetFileAttributesW(folder().c_str()) == INVALID_FILE_ATTRIBUTES &&
            (GetLastError() == ERROR_FILE_NOT_FOUND ||
             GetLastError() == ERROR_PATH_NOT_FOUND)) {
            out.clear();
            return true;  // nothing was saved yet
        }
        Parents parents;
        File file;
        RuleSet rows;
        if (!parents.open() || !read(file, rows, false)) {
            return false;
        }
        out.swap(rows);
        return true;
    } catch (...) {
        return false;
    }
}

bool save(const RuleSet& expected, const RuleSet& next) {
    try {
        std::string bytes;
        Parents parents;
        if (path.empty() || !encode(next, bytes)) {
            return false;
        }
        const int created =
            SHCreateDirectoryExW(nullptr, folder().c_str(), nullptr);
        if ((created != ERROR_SUCCESS && created != ERROR_ALREADY_EXISTS &&
             created != ERROR_FILE_EXISTS) ||
            !parents.open()) {
            return false;
        }
        // One writer owns this sibling and its handle through the rename. If a
        // previous run left one, delete the entry itself, never a link target.
        // This fails while another writer has it open.
        {
            File leftover;
            leftover.h = CreateFileW((path + L".tmp").c_str(), DELETE, 0,
                                     nullptr, OPEN_EXISTING,
                                     FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
            leftover.discard = true;
        }
        File temp;
        temp.h = CreateFileW((path + L".tmp").c_str(), GENERIC_WRITE | DELETE,
                             0, nullptr, CREATE_NEW,
                             FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        if (temp.h == INVALID_HANDLE_VALUE) {
            return false;
        }
        temp.discard = true;
        DWORD written = 0;
        if ((!bytes.empty() &&
             (!WriteFile(temp.h, bytes.data(), DWORD(bytes.size()), &written,
                         nullptr) ||
              written != bytes.size())) ||
            !FlushFileBuffers(temp.h)) {
            return false;
        }
        const size_t nameBytes = path.size() * sizeof(wchar_t);
        std::vector<BYTE> buffer(sizeof(FILE_RENAME_INFO) + nameBytes);
        auto rename = reinterpret_cast<FILE_RENAME_INFO*>(buffer.data());
        rename->FileNameLength = DWORD(nameBytes);
        CopyMemory(rename->FileName, path.c_str(), nameBytes + sizeof(wchar_t));
        RuleSet current;
        {
            // Deny writes and deletes through the comparison. Close the reader
            // immediately before a normal same-directory rename (no POSIX
            // override).
            File file;
            if (!read(file, current, true) || current != expected) {
                return false;
            }
            rename->ReplaceIfExists = file.h != INVALID_HANDLE_VALUE;
        }
        if (!SetFileInformationByHandle(temp.h, FileRenameInfo, rename,
                                        DWORD(buffer.size()))) {
            return false;
        }
        temp.discard = false;
        return true;
    } catch (...) {
        return false;
    }
}
}  // namespace filterFile

// One exact operation plus one stable identity. No wildcard or substring
// matching. Approval state, registry view and source directory stay distinct.
namespace matching {
// Stored in the file, so independent of the display language.
constexpr PCWSTR kActionKeys[] = {L"added", L"changed", L"removed"};

std::wstring key(const Row& row) {
    const auto& d = row.dest;
    if (!d.valid || row.actionId > 2) {
        return {};
    }
    std::wstring prefix = std::wstring(kActionKeys[row.actionId]) + L"\t";
    switch (d.mode) {
        case Kind::Tasks:
            return prefix + L"Task\t\\" + d.key;
        case Kind::Startup:
            return prefix + L"Startup\t" + d.path + L"\\" + d.key;
        default:
            prefix += d.user ? L"HKCU" : L"HKLM";
            prefix += d.wow32 ? L"32\t" : L"64\t";
            return prefix + d.path + L"\t" + d.key;
    }
}

bool usable(const Row& row) {
    if (!row.dest.valid) {
        return false;
    }
    for (auto field : {&row.dest.path, &row.dest.key}) {
        if (field->find_first_of(L"\t\n\r") != std::wstring::npos) {
            return false;
        }
    }
    return true;
}

bool valid(const std::wstring& line) {
    size_t a = line.find(L'\t');
    if (a == std::wstring::npos) {
        return false;
    }
    std::wstring op = line.substr(0, a);
    if (op != kActionKeys[0] && op != kActionKeys[1] && op != kActionKeys[2]) {
        return false;
    }
    size_t b = line.find(L'\t', a + 1);
    if (b == std::wstring::npos || b + 1 >= line.size()) {
        return false;
    }
    auto kind = line.substr(a + 1, b - a - 1);
    size_t c = line.find(L'\t', b + 1);
    if (kind == L"Task") {
        return c == std::wstring::npos && line[b + 1] == L'\\' &&
               line.size() > b + 2;
    }
    if (kind == L"Startup") {
        return c == std::wstring::npos && line.size() > b + 4 &&
               line[b + 2] == L':' && line[b + 3] == L'\\';
    }
    if (kind != L"HKCU32" && kind != L"HKCU64" && kind != L"HKLM32" &&
        kind != L"HKLM64") {
        return false;
    }
    return c != std::wstring::npos && c > b + 1 &&
           line.find(L'\t', c + 1) == std::wstring::npos;
}

struct Rules {
    RuleSet persistent, temporary;
    bool failed = false;

    bool load() {
        RuleSet disk;
        failed = !filterFile::load(disk) ||
                 !std::all_of(disk.begin(), disk.end(), valid);
        if (!failed) {
            persistent.swap(disk);
        }
        return !failed;
    }

    // WMI row identities are anonymous and only stable during this session.
    std::wstring identity(const Row& row) const {
        if (row.dest.wmi >= 0) {
            return std::wstring(kActionKeys[row.actionId]) + L"\tWMI\t" +
                   row.source + L"\t" + row.name;
        }
        if (!usable(row)) {
            return {};
        }
        auto id = key(row);
        return filterFile::validLine(id) && valid(id) ? id : std::wstring{};
    }

    bool session(const std::wstring& id) const {
        auto start = id.find(L'\t');
        return start != std::wstring::npos &&
               id.compare(start, 5, L"\tWMI\t") == 0;
    }

    bool matches(const Row& row) const {
        auto id = identity(row);
        return !id.empty() &&
               (row.dest.valid ? persistent : temporary).contains(id);
    }

    bool toggle(const std::wstring& id) {
        if (id.empty()) {
            return false;
        }
        const bool temp = session(id);
        if (!temp && (!valid(id) || failed)) {
            return false;
        }
        auto& rules = temp ? temporary : persistent;
        RuleSet next = rules;
        if (!next.erase(id)) {
            next.insert(id);
        }
        if (!temp && !filterFile::save(rules, next)) {
            return false;
        }
        rules.swap(next);
        return true;
    }
};

constexpr size_t kHistoryLimit = 100;

struct History {
    const Row* items[2 * kHistoryLimit]{};  // shown and hidden
    size_t length = 0;

    size_t size() const { return length; }

    bool empty() const { return length == 0; }

    const Row& operator[](size_t i) const { return *items[i]; }
};

struct Filter {
    Rules rules;
    std::array<unsigned, 3> hidden{}, inBatch{};
    std::array<unsigned, Groups> kinds{};

    void track(Row& r, bool quiet) {
        if (quiet == r.quiet) {
            return;
        }
        if (quiet) {
            ++hidden[r.actionId];
            ++kinds[r.group];
        } else {
            --hidden[r.actionId];
            --kinds[r.group];
        }
        r.quiet = quiet;
    }

    void observe(Row& row) {
        if (rules.matches(row)) {
            track(row, true);
            ++inBatch[row.actionId];
        }
    }

    void apply(std::deque<Row>& rows) {
        for (auto& row : rows) {
            track(row, rules.matches(row));
        }
    }

    void adjust(unsigned& n, unsigned& c, unsigned& d) {
        n -= std::min(n, inBatch[0]);
        c -= std::min(c, inBatch[1]);
        d -= std::min(d, inBatch[2]);
        inBatch = {};
    }
};
}  // namespace matching

struct Stats {
    matching::Filter filter;

    matching::History history(bool includeMuted = false) const {
        matching::History view;
        for (auto& r : latest) {
            if ((includeMuted || !r.quiet) &&
                view.length < ARRAYSIZE(view.items)) {
                view.items[view.length++] = &r;
            }
        }
        return view;
    }

    unsigned visible(Group g) const { return kinds[g] - filter.kinds[g]; }

    unsigned added() const { return adds - filter.hidden[0]; }

    unsigned edited() const { return changed - filter.hidden[1]; }

    unsigned deleted() const { return removed - filter.hidden[2]; }

    unsigned wmiLimited = 0;
    unsigned adds = 0, changed = 0, removed = 0, errors = 0, excluded = 0,
             partial = 0, signals = 0, batches = 0;
    std::array<unsigned, Groups> kinds{};
    std::wstring example;
    std::deque<Row> latest;
    std::wstring scope;
    std::set<std::wstring, NoCaseLess> registrations;

    void label(const std::wstring& key,
               Group g,
               unsigned action,
               const std::wstring& source,
               PCWSTR detail = nullptr,
               const Destination* where = nullptr) {
        if (action == 0) {
            ++adds;
        } else if (action == 1) {
            ++changed;
        } else {
            ++removed;
        }
        ++kinds[g];
        SYSTEMTIME t{};
        GetLocalTime(&t);
        WCHAR stamp[32]{};
        swprintf_s(stamp, L"%02u/%02u  %02u:%02u:%02u", unsigned(t.wMonth),
                   unsigned(t.wDay), unsigned(t.wHour), unsigned(t.wMinute),
                   unsigned(t.wSecond));
        std::wstring place =
            source.empty() ? std::wstring(GroupName(g)) : source;
        // Services and drivers share one registry key.
        if (g == Drivers && !(where && where->mode != Kind::Services)) {
            place = std::wstring(Tr(Str::ScopePc)) + Tr(Str::Driver);
        }
        Row r{stamp, ActionName(action), place, {}, action,
              g,     secondsOfDay(t),    false, {}, false,
              {}};
        if (where) {
            r.dest = *where;
            r.dest.key = key;
        }
        if (g == Tasks) {
            auto slash = key.rfind(L'\\');
            auto leaf =
                slash == std::wstring::npos ? key : key.substr(slash + 1);
            r.name = shortName(leaf);
            r.exactName = leaf == r.name && !key.starts_with(L"\\") &&
                          key.find_first_of(L":/") == std::wstring::npos &&
                          key.find(L"..") == std::wstring::npos &&
                          key.find(L"\\\\") == std::wstring::npos;
            r.taskFolder = slash == std::wstring::npos
                               ? std::wstring(Tr(Str::LibraryRoot))
                               : shortName(key.substr(0, slash), 120);
            r.taskArea = taskArea(key);
            r.source = TaskAreaName(r.taskArea);
        } else {
            r.name = shortName(key);
            r.exactName = key == r.name;
        }
        if (detail) {
            r.source += std::wstring(L" · ") + detail;
        }
        filter.observe(r);
        if (!r.quiet && example.empty()) {
            example = r.action + kGap + r.source + L"\n" + r.name;
        }
        latest.push_front(std::move(r));
        trim();
    }

    // Hidden changes have their own limit, so they don't displace others.
    void trim() {
        size_t count[2]{};
        std::erase_if(latest, [&](const Row& row) {
            return ++count[row.quiet] > matching::kHistoryLimit;
        });
    }

    void diff(const Map& before,
              const Map& after,
              bool approval = false,
              const std::wstring& source = {},
              const Destination* where = nullptr) {
        auto record = [&](const std::wstring& key, const Record& v,
                          unsigned action, PCWSTR detail = nullptr) {
            if (!scope.empty()) {
                std::wstring tag = scope + L"|" + key;
                if (approval && registrations.contains(tag)) {
                    return;
                }
                if (!approval) {
                    registrations.insert(std::move(tag));
                }
            }
            constexpr Str starts[] = {Str::StartBoot, Str::StartSystem,
                                      Str::StartAutomatic, Str::StartManual,
                                      Str::StartDisabled};
            if (v.start <= 4) {
                detail = Tr(starts[v.start]);
            }
            label(key, v.group, approval ? 1 : action, source, detail, where);
        };
        for (const auto& [k, v] : after) {
            auto old = before.find(k);
            if (old == before.end()) {
                if (v.relevant) {
                    record(k, v, 0);
                }
            } else if ((v.relevant || old->second.relevant) &&
                       (old->second.rev != v.rev ||
                        old->second.group != v.group ||
                        old->second.relevant != v.relevant)) {
                PCWSTR detail = nullptr;
                if (v.relevant != old->second.relevant) {
                    detail = Tr(v.relevant ? Str::NowAutomatic
                                           : Str::NoLongerAutomatic);
                }
                record(k, v, 1, detail);
            }
        }
        for (const auto& [k, v] : before) {
            if (v.relevant && !after.contains(k)) {
                record(k, v, 2);
            }
        }
    }
};

// By default, only administrators can list System32\Tasks. The Task Scheduler
// service still reports the tasks that the user may read, but has no change
// events, so the tasks are read periodically on a separate thread.
namespace taskReader {
using Microsoft::WRL::ComPtr;
constexpr ULONGLONG kPeriod = 5 * 60 * 1000;
constexpr size_t kMaxTasks = 16384;

struct Result {
    HRESULT status = E_FAIL;
    Map tasks;
    Hidden denied;
};

struct Text {
    BSTR value = nullptr;

    ~Text() { SysFreeString(value); }

    std::wstring string() const {
        return std::wstring(value ? value : L"", SysStringLen(value));
    }
};

VARIANT Index(LONG index) {
    VARIANT value{};
    value.vt = VT_I4;
    value.lVal = index;
    return value;
}

void ReadTasks(ITaskFolder* folder, const std::wstring& prefix, Result& out) {
    ComPtr<IRegisteredTaskCollection> tasks;
    LONG count = 0;
    if (FAILED(folder->GetTasks(TASK_ENUM_HIDDEN, &tasks)) ||
        FAILED(tasks->get_Count(&count))) {
        out.denied.push_back(prefix);
        return;
    }
    for (LONG i = 1; i <= count; ++i) {
        ComPtr<IRegisteredTask> task;
        Text name, xml;
        if (FAILED(tasks->get_Item(Index(i), &task)) ||
            FAILED(task->get_Name(&name.value))) {
            continue;  // removed in the meantime
        }
        const std::wstring key = prefix + name.string();
        if (FAILED(task->get_Xml(&xml.value))) {
            out.denied.push_back(key);
            continue;
        }
        const UINT size = SysStringByteLen(xml.value);
        out.tasks.emplace(
            key,
            Record{Tasks, fingerprint(reinterpret_cast<const BYTE*>(xml.value),
                                      size, size)});
    }
}

// Returns false if the reading must be abandoned.
bool ReadFolder(ITaskFolder* folder,
                const std::wstring& prefix,
                Result& out,
                const std::atomic_bool& stopping,
                int depth = 0) {
    if (depth > 24 || out.tasks.size() > kMaxTasks || stopping) {
        return false;
    }
    ReadTasks(folder, prefix, out);

    ComPtr<ITaskFolderCollection> folders;
    LONG count = 0;
    if (FAILED(folder->GetFolders(0, &folders)) ||
        FAILED(folders->get_Count(&count))) {
        out.denied.push_back(prefix);
        return true;
    }
    for (LONG i = 1; i <= count; ++i) {
        ComPtr<ITaskFolder> child;
        Text name;
        if (FAILED(folders->get_Item(Index(i), &child)) ||
            FAILED(child->get_Name(&name.value))) {
            continue;
        }
        if (!ReadFolder(child.Get(), prefix + name.string() + L"\\", out,
                        stopping, depth + 1)) {
            return false;
        }
    }
    return true;
}

Result Read(const std::atomic_bool& stopping) {
    Result result;
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(com)) {
        result.status = com;
        return result;
    }
    {
        ComPtr<ITaskService> service;
        ComPtr<ITaskFolder> root;
        const VARIANT empty{};
        const Text path{SysAllocString(L"\\")};
        HRESULT hr =
            CoCreateInstance(__uuidof(TaskScheduler), nullptr,
                             CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&service));
        if (SUCCEEDED(hr)) {
            hr = service->Connect(empty, empty, empty, empty);
        }
        if (SUCCEEDED(hr)) {
            hr = service->GetFolder(path.value, &root);
        }
        if (SUCCEEDED(hr) && !ReadFolder(root.Get(), L"", result, stopping)) {
            hr = E_ABORT;
        }
        // Without the root, the result can't serve as a baseline.
        if (SUCCEEDED(hr) &&
            std::ranges::find(result.denied, L"") != result.denied.end()) {
            hr = E_FAIL;
        }
        result.status = hr;
    }
    CoUninitialize();
    return result;
}

// The owner calls Start and Take. The thread writes the result before it sets
// "ready", and keeps this object and the module alive if it's abandoned.
struct Reader {
    HANDLE finished = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HMODULE module = nullptr;
    Result (*read)(const std::atomic_bool&) = Read;
    std::atomic_bool ready{false}, stopping{false};
    bool running = false;
    ULONGLONG started = 0;
    Result result;

    Reader() = default;
    Reader(const Reader&) = delete;

    ~Reader() {
        if (finished) {
            CloseHandle(finished);
        }
    }

    static DWORD WINAPI Entry(void* parameter) {
        HMODULE module = nullptr;
        {
            std::unique_ptr<std::shared_ptr<Reader>> reference(
                static_cast<std::shared_ptr<Reader>*>(parameter));
            Reader& self = **reference;
            module = self.module;
            try {
                self.result = self.read(self.stopping);
            } catch (...) {
                self.result = {};
            }
            self.ready = true;
            SetEvent(self.finished);
        }
        if (module) {
            FreeLibraryAndExitThread(module, 0);
        }
        return 0;
    }

    static bool Start(const std::shared_ptr<Reader>& self) {
        if (self->running) {
            return true;
        }
        if (!self->finished) {
            return false;
        }
        auto reference = std::make_unique<std::shared_ptr<Reader>>(self);
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                                reinterpret_cast<PCWSTR>(&Entry),
                                &self->module)) {
            return false;
        }
        self->ready = false;
        HANDLE thread =
            CreateThread(nullptr, 0, Entry, reference.get(), 0, nullptr);
        if (!thread) {
            if (self->module) {
                FreeLibrary(self->module);
            }
            return false;
        }
        reference.release();
        CloseHandle(thread);
        self->running = true;
        self->started = GetTickCount64();
        return true;
    }

    Result Take() {
        running = false;
        ready = false;
        return std::move(result);
    }
};
}  // namespace taskReader

// Read-only snapshots of the WMI event subscriptions, and a temporary event
// stream that tells when to take the next one. Nothing in WMI is modified.
namespace wmi {
constexpr UINT completed = WM_APP + 73;
constexpr DWORD period = 5 * 60 * 1000;
constexpr ULONGLONG minimumDelay = 10000;
constexpr PCWSTR types[] = {L"__EventFilter", L"__EventConsumer",
                            L"__FilterToConsumerBinding"};
constexpr size_t count = 3;

PCWSTR label(size_t index) {
    constexpr Str names[] = {Str::WmiFilter, Str::WmiConsumer, Str::WmiBinding};
    return Tr(names[index]);
}

using Rows =
    std::map<uint64_t, uint64_t>;  // opaque local identity -> property revision

struct Part {
    Rows rows;
    bool complete = false;
};

using Snapshot = std::array<Part, count>;

template <class T>
struct Ref {
    T* p = nullptr;

    ~Ref() {
        if (p) {
            p->Release();
        }
    }
};

struct Text {
    BSTR p = nullptr;

    ~Text() { SysFreeString(p); }
};

struct Value {
    VARIANT v{};

    ~Value() { VariantClear(&v); }
};

struct Com {
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    bool enabled =
        SUCCEEDED(hr) && SUCCEEDED(CoEnableCallCancellation(nullptr));

    ~Com() {
        if (enabled) {
            CoDisableCallCancellation(nullptr);
        }
        if (SUCCEEDED(hr)) {
            CoUninitialize();
        }
    }
};

inline uint64_t mix(uint64_t a, uint64_t b) {
    return (a * 1099511628211ull) ^ b;
}

static bool textRevision(BSTR s, uint64_t& h) {
    const UINT bytes = SysStringByteLen(s);
    if (bytes > 4 * 1024 * 1024) {
        return false;
    }
    h = mix(h, fingerprint(reinterpret_cast<const BYTE*>(s), bytes, bytes));
    return true;
}

static bool property(VARIANT& v, uint64_t& h) {
    h = v.vt;
    switch (v.vt) {
        case VT_EMPTY:
        case VT_NULL:
            return true;
        case VT_BSTR:
            return textRevision(v.bstrVal, h);
        case VT_BOOL:
            h = mix(h, static_cast<unsigned short>(v.boolVal));
            return true;
        case VT_I1:
        case VT_UI1:
            h = mix(h, v.bVal);
            return true;
        case VT_I2:
        case VT_UI2:
            h = mix(h, v.uiVal);
            return true;
        case VT_I4:
        case VT_UI4:
        case VT_INT:
        case VT_UINT:
        case VT_R4:
            h = mix(h, v.ulVal);
            return true;
        case VT_I8:
        case VT_UI8:
        case VT_R8:
        case VT_DATE:
            h = mix(h, v.ullVal);
            return true;
        default:
            break;
    }
    // CreatorSID and the standard string-template arrays. For any unhandled
    // type, keep the previous state instead of comparing partial data.
    if ((v.vt != (VT_ARRAY | VT_UI1) && v.vt != (VT_ARRAY | VT_BSTR)) ||
        !v.parray || SafeArrayGetDim(v.parray) != 1) {
        return false;
    }
    LONG lo = 0, hi = -1;
    if (FAILED(SafeArrayGetLBound(v.parray, 1, &lo)) ||
        FAILED(SafeArrayGetUBound(v.parray, 1, &hi))) {
        return false;
    }
    auto n = static_cast<long long>(hi) - lo + 1;
    if (n < 0 || n > 65536) {
        return false;
    }
    void* data = nullptr;
    if (FAILED(SafeArrayAccessData(v.parray, &data))) {
        return false;
    }
    bool ok = true;
    if (v.vt == (VT_ARRAY | VT_UI1)) {
        h = mix(
            h, fingerprint(static_cast<const BYTE*>(data), DWORD(n), DWORD(n)));
    } else {
        for (long long i = 0; i < n && ok; ++i) {
            ok = textRevision(static_cast<BSTR*>(data)[i], h);
        }
    }
    return SUCCEEDED(SafeArrayUnaccessData(v.parray)) && ok;
}

static bool readRow(IWbemClassObject* obj, Rows& rows) {
    Value path;
    if (FAILED(obj->Get(L"__RELPATH", 0, &path.v, nullptr, nullptr)) ||
        path.v.vt != VT_BSTR || !SysStringLen(path.v.bstrVal)) {
        return false;
    }
    uint64_t key = 0;
    if (!textRevision(path.v.bstrVal, key) ||
        FAILED(obj->BeginEnumeration(WBEM_FLAG_NONSYSTEM_ONLY))) {
        return false;
    }
    // Property order can vary. Only signatures survive a VARIANT's lifetime.
    std::map<uint64_t, uint64_t> properties;
    for (;;) {
        Text name;
        Value val;
        auto hr = obj->Next(0, &name.p, &val.v, nullptr, nullptr);
        if (hr == WBEM_S_NO_MORE_DATA) {
            break;
        }
        uint64_t tag = 0, rev = 0;
        if (hr != S_OK || !name.p || properties.size() >= 128 ||
            !textRevision(name.p, tag) || !property(val.v, rev) ||
            !properties.emplace(tag, rev).second) {
            return false;
        }
    }
    if (FAILED(obj->EndEnumeration()) || properties.empty()) {
        return false;
    }
    uint64_t revision = 0;
    for (auto [tag, value] : properties) {
        revision = mix(mix(revision, tag), value);
    }
    return rows.emplace(key, revision).second;
}

static bool scanPart(IWbemServices* svc,
                     size_t index,
                     Rows& rows,
                     const std::atomic_bool& stopping) {
    Text type{SysAllocString(types[index])};
    Ref<IEnumWbemClassObject> list;
    constexpr LONG options = LONG(WBEM_FLAG_DEEP) |
                             WBEM_FLAG_RETURN_IMMEDIATELY |
                             WBEM_FLAG_FORWARD_ONLY;
    if (!type.p ||
        FAILED(svc->CreateInstanceEnum(type.p, options, nullptr, &list.p)) ||
        !list.p) {
        return false;
    }
    const auto until = GetTickCount64() + 5000;
    while (!stopping.load() && GetTickCount64() < until) {
        Ref<IWbemClassObject> item;
        ULONG n = 0;
        const HRESULT hr = list.p->Next(200, 1, &item.p, &n);
        if (hr != S_OK && hr != WBEM_S_FALSE && hr != WBEM_S_TIMEDOUT) {
            return false;
        }
        if (n > 1 || (!!n != !!item.p) || (hr == S_OK && !n)) {
            return false;
        }
        if (n && (rows.size() >= 2048 || !readRow(item.p, rows))) {
            return false;
        }
        if (hr == WBEM_S_FALSE) {
            return true;  // only a complete enumeration may delete entries
        }
    }
    return false;
}

inline bool connect(Ref<IWbemServices>& service,
                    const std::atomic_bool& stopping) {
    Ref<IWbemLocator> locator;
    if (FAILED(CoCreateInstance(CLSID_WbemLocator, nullptr,
                                CLSCTX_INPROC_SERVER, IID_IWbemLocator,
                                reinterpret_cast<void**>(&locator.p))) ||
        !locator.p || stopping.load()) {
        return false;
    }
    Text ns{SysAllocString(L"ROOT\\subscription")};
    if (!ns.p ||
        FAILED(locator.p->ConnectServer(ns.p, nullptr, nullptr, nullptr,
                                        WBEM_FLAG_CONNECT_USE_MAX_WAIT, nullptr,
                                        nullptr, &service.p)) ||
        !service.p || stopping.load()) {
        return false;
    }
    return SUCCEEDED(
        CoSetProxyBlanket(service.p, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE,
                          nullptr, RPC_C_AUTHN_LEVEL_PKT_PRIVACY,
                          RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE));
}

// This local event stream exists only for the lifetime of the enumerator.
// The service raises repository events. No timer query, consumer or event
// binding is installed. Snapshot enumeration remains the source of truth.
struct Stream {
    Ref<IWbemServices> service;
    Ref<IEnumWbemClassObject> cursor;

    bool subscribe(const std::atomic_bool& stopping) {
        if (!connect(service, stopping)) {
            return false;
        }
        Text lang{SysAllocString(L"WQL")};
        Text query{
            SysAllocString(L"SELECT * FROM __InstanceOperationEvent WHERE "
                           L"TargetInstance ISA '__EventFilter' OR "
                           L"TargetInstance ISA '__EventConsumer' OR "
                           L"TargetInstance ISA '__FilterToConsumerBinding'")};
        return lang.p && query.p && !stopping.load() &&
               SUCCEEDED(service.p->ExecNotificationQuery(
                   lang.p, query.p,
                   WBEM_FLAG_RETURN_IMMEDIATELY | WBEM_FLAG_FORWARD_ONLY,
                   nullptr, &cursor.p)) &&
               cursor.p;
    }

    enum Result { Idle, Signal, Lost };

    static Result state(HRESULT hr, ULONG n, bool item) {
        if (hr == WBEM_S_TIMEDOUT && !n && !item) {
            return Idle;
        }
        if (hr == S_OK && n == 1 && item) {
            return Signal;
        }
        return Lost;
    }

    Result next(LONG timeout) {
        Ref<IWbemClassObject> item;
        ULONG got = 0;
        HRESULT hr = cursor.p->Next(timeout, 1, &item.p, &got);
        return state(hr, got, item.p != nullptr);
    }
};

static void read(Snapshot& snapshot, const std::atomic_bool& stopping) {
    Ref<IWbemServices> service;
    if (!connect(service, stopping)) {
        return;
    }
    for (size_t i = 0; i < count && !stopping.load(); ++i) {
        auto& part = snapshot[i];
        part.complete = scanPart(service.p, i, part.rows, stopping);
        if (!part.complete) {
            part.rows.clear();
        }
    }
}

struct History {
    Map previous;
    std::map<uint64_t, std::wstring> tags;
    unsigned serial = 0;
    bool initialized = false;

    void accept(Part& part, Stats& stats, size_t i) {
        if (!part.complete) {
            ++stats.errors;
            return;
        }
        Map next;
        std::map<uint64_t, std::wstring> keep;
        for (auto [id, revision] : part.rows) {
            auto old = tags.find(id);
            std::wstring tag =
                old == tags.end()
                    ? Format(Str::Entry, {std::to_wstring(++serial)})
                    : old->second;
            keep.emplace(id, tag);
            next.emplace(std::move(tag), Record{Extensions, revision});
        }
        Destination where;
        where.wmi = int(i);
        if (initialized) {
            stats.diff(previous, next, false, label(i), &where);
        }
        previous.swap(next);
        tags.swap(keep);
        initialized = true;
    }
};

struct Job {
    SRWLOCK lock = SRWLOCK_INIT;
    HWND target = nullptr;
    HANDLE wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HMODULE module = nullptr;
    std::atomic_bool stopping{false};
    bool busy = true, available = false;
    ULONGLONG last = GetTickCount64();
    Snapshot pending{};
    std::atomic_bool subscribed{false};
    std::atomic_uint events{0};
    HANDLE consumed = CreateEventW(nullptr, FALSE, FALSE, nullptr);

    ~Job() {
        if (wake) {
            CloseHandle(wake);
        }
        if (consumed) {
            CloseHandle(consumed);
        }
    }

    void run() {
        Com com;
        while (!stopping.load()) {
            Stream stream;
            bool live = SUCCEEDED(com.hr) && stream.subscribe(stopping);
            subscribed.store(live);
            for (;;) {
                Snapshot result{};
                try {
                    if (SUCCEEDED(com.hr) && !stopping.load()) {
                        read(result, stopping);
                    }
                } catch (...) {
                    result = Snapshot{};
                }
                const bool complete =
                    std::all_of(result.begin(), result.end(),
                                [](const auto& p) { return p.complete; });
                AcquireSRWLockExclusive(&lock);
                bool posted = false;
                if (target && !stopping.load()) {
                    pending.swap(result);
                    available = true;
                    busy = false;
                    posted = !!PostMessageW(target, completed, 0, 0);
                }
                ReleaseSRWLockExclusive(&lock);
                // Never overwrite a queued baseline or race a slow UI. stop()
                // releases both waits.
                if (!posted ||
                    WaitForSingleObject(consumed, INFINITE) != WAIT_OBJECT_0 ||
                    stopping.load()) {
                    return;
                }
                const bool retry = !live;
                if (!live) {
                    auto reason = WaitForSingleObject(wake, period);
                    if (reason != WAIT_TIMEOUT && reason != WAIT_OBJECT_0) {
                        return;
                    }
                } else {
                    const auto until =
                        GetTickCount64() + (complete ? 30 * 60 * 1000 : period);
                    while (!stopping.load() && GetTickCount64() < until &&
                           WaitForSingleObject(wake, 0) == WAIT_TIMEOUT) {
                        // Bound the COM wait for unload and F5. Timeouts never
                        // cause a scan.
                        auto r = stream.next(450);
                        if (r == Stream::Idle) {
                            continue;
                        }
                        if (r == Stream::Signal) {
                            ++events;
                            for (unsigned i = 0; i < 31 && !stopping.load();
                                 ++i) {
                                r = stream.next(i ? 0 : 80);
                                if (r != Stream::Signal) {
                                    break;
                                }
                                ++events;
                            }
                        }
                        if (r == Stream::Lost) {
                            live = false;
                            subscribed.store(false);
                        }
                        break;
                    }
                    if (!live) {
                        // Reconcile once on loss, then wait for the fallback
                        // period before attempting another subscription, even
                        // if the provider closes instantly.
                        if (stream.cursor.p) {
                            stream.cursor.p->Release();
                            stream.cursor.p = nullptr;
                        }
                    }
                }
                if (stopping.load()) {
                    return;
                }
                AcquireSRWLockExclusive(&lock);
                ResetEvent(wake);
                busy = true;
                last = GetTickCount64();
                ReleaseSRWLockExclusive(&lock);
                if (retry) {
                    break;
                }
            }
        }
    }

    static DWORD WINAPI entry(void* param) {
        HMODULE held = nullptr;
        {
            std::unique_ptr<std::shared_ptr<Job>> ref(
                static_cast<std::shared_ptr<Job>*>(param));
            held = (*ref)->module;
            try {
                (*ref)->run();
            } catch (...) {
            }
        }
        if (held) {
            FreeLibraryAndExitThread(held, 0);
        }
        return 0;
    }
};
}  // namespace wmi

// Construct on the window's thread. Only that thread touches History
// and Stats. No shared lock is held across a WMI call or a Stats::diff.
struct Wmi {
    std::array<wmi::History, wmi::count> history;
    unsigned missing = 0;
    HANDLE thread = nullptr;
    std::shared_ptr<wmi::Job> job;
    Wmi() = default;
    Wmi(const Wmi&) = delete;

    ~Wmi() { stop(); }

    unsigned limited() const { return missing; }

    bool start(HWND target) {
        if (thread) {
            return false;
        }
        missing = wmi::count;
        if (!target) {
            return false;
        }
        std::shared_ptr<wmi::Job> next;
        std::unique_ptr<std::shared_ptr<wmi::Job>> data;
        try {
            next = std::make_shared<wmi::Job>();
            data = std::make_unique<std::shared_ptr<wmi::Job>>(next);
        } catch (...) {
            return false;
        }
        if (!next->wake || !next->consumed) {
            return false;
        }
        next->target = target;
        // A stalled provider can outlive the window. Keep only this reader's
        // DLL code and private context alive until COM returns, never the UI or
        // Stats.
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                                reinterpret_cast<PCWSTR>(&wmi::Job::entry),
                                &next->module)) {
            return false;
        }
        auto raw = data.release();
        thread = CreateThread(nullptr, 0, &wmi::Job::entry, raw, 0, nullptr);
        if (!thread) {
            delete raw;
            if (next->module) {
                FreeLibrary(next->module);
            }
            return false;
        }
        job = std::move(next);
        history = {};
        missing = 0;
        return true;
    }

    bool request() {
        if (!job) {
            return false;
        }
        AcquireSRWLockExclusive(&job->lock);
        bool ok = !job->busy && !job->available &&
                  GetTickCount64() - job->last >= wmi::minimumDelay;
        if (ok) {
            job->busy = true;
            ok = !!SetEvent(job->wake);
            if (!ok) {
                job->busy = false;
            }
        }
        ReleaseSRWLockExclusive(&job->lock);
        return ok;
    }

    void merge(wmi::Snapshot& result, Stats& stats) {
        missing = 0;
        for (size_t i = 0; i < wmi::count; ++i) {
            if (!result[i].complete) {
                ++missing;
            }
            history[i].accept(result[i], stats, i);
        }
    }

    bool consume(Stats& stats) {
        if (!job) {
            return false;
        }
        wmi::Snapshot result{};
        AcquireSRWLockExclusive(&job->lock);
        const bool available = job->available;
        if (available) {
            result.swap(job->pending);
            job->available = false;
        }
        ReleaseSRWLockExclusive(&job->lock);
        if (!available) {
            return false;
        }
        SetEvent(job->consumed);
        merge(result, stats);
        return true;
    }

    void stop() {
        if (!thread) {
            return;
        }
        job->stopping.store(true);
        AcquireSRWLockExclusive(&job->lock);
        job->target = nullptr;
        ReleaseSRWLockExclusive(&job->lock);
        SetEvent(job->wake);
        SetEvent(job->consumed);
        if (WaitForSingleObject(thread, 250) == WAIT_TIMEOUT) {
            if (auto id = GetThreadId(thread)) {
                CoCancelCall(id, 0);
            }
            WaitForSingleObject(thread, 250);
        }
        CloseHandle(thread);
        thread = nullptr;
        job.reset();
    }
};

bool covered(const std::wstring& name, const std::wstring& p) {
    if (p.empty() || name.size() < p.size()) {
        return false;
    }
    if (p.back() != L'\\' && name.size() != p.size()) {
        return false;
    }
    return CompareStringOrdinal(name.c_str(), (int)p.size(), p.c_str(),
                                (int)p.size(), TRUE) == CSTR_EQUAL;
}

// If access is restored, silently establish the first baseline for any
// previously unseen children. Known items keep their previous revision.
void seedRestored(Map& old, const Map& current, const Hidden& hidden) {
    for (const auto& prefix : hidden) {
        for (auto& item : current) {
            if (covered(item.first, prefix)) {
                old.insert(item);
            }
        }
    }
}

bool folder(const std::wstring& path,
            const std::wstring& prefix,
            Kind mode,
            Map& dst,
            bool& limited,
            Hidden& denied,
            const Map& prior,
            int depth = 0) {
    if (depth > 24 || dst.size() > 16384) {
        return false;
    }
    WIN32_FIND_DATAW f{};
    auto h = FindFirstFileExW((path + L"\\*").c_str(), FindExInfoBasic, &f,
                              FindExSearchNameMatch, nullptr, 0);
    if (h == INVALID_HANDLE_VALUE) {
        auto e = GetLastError();
        if (e == ERROR_FILE_NOT_FOUND) {
            return true;
        }
        if (depth && e == ERROR_ACCESS_DENIED) {
            limited = true;
            denied.push_back(prefix);
            for (const auto& [name, entry] : prior) {
                if (covered(name, prefix)) {
                    dst.emplace(name, entry);
                }
            }
            return true;
        }
        return false;
    }
    bool ok = true;
    do {
        std::wstring name = f.cFileName;
        if (name == L"." || name == L".." ||
            !_wcsicmp(name.c_str(), L"desktop.ini")) {
            continue;
        }
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (mode == Kind::Tasks &&
                !(f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
                ok = folder(path + L"\\" + name, prefix + name + L"\\", mode,
                            dst, limited, denied, prior, depth + 1);
            }
            if (!ok) {
                break;
            }
            continue;
        }
        auto& t = f.ftLastWriteTime;
        dst.emplace(prefix + name, Record{mode == Kind::Tasks ? Tasks : Login,
                                          (uint64_t(t.dwHighDateTime) << 32) |
                                              t.dwLowDateTime});
        if (dst.size() > 16384) {
            ok = false;
            break;
        }
    } while (FindNextFileW(h, &f));
    ok = ok && GetLastError() == ERROR_NO_MORE_FILES;
    FindClose(h);
    return ok;
}

// MsgWaitForMultipleObjectsEx reserves one slot for the message queue and
// one for stop. Additional keys signal one shared event via Windows waits.
// Only the owner thread reads keys or mutates maps and notification state.
constexpr size_t directCount = MAXIMUM_WAIT_OBJECTS - 3;
constexpr size_t watchLimit = 144;

struct Wake {
    HANDLE handle = nullptr;

    ~Wake() {
        if (handle) {
            CloseHandle(handle);
        }
    }
};

struct Watch {
    HANDLE shared = nullptr;
    PTP_WAIT pooled = nullptr;
    std::atomic_bool fired{false};

    static void CALLBACK ready(PTP_CALLBACK_INSTANCE,
                               void* self,
                               PTP_WAIT,
                               TP_WAIT_RESULT) {
        auto& w = *static_cast<Watch*>(self);
        w.fired.store(true);
        SetEvent(w.shared);
    }

    bool bind() {
        if (!shared || !live) {
            return live;
        }
        if (!pooled) {
            pooled = CreateThreadpoolWait(ready, this, nullptr);
        }
        if (!pooled) {
            close();
            return false;
        }
        SetThreadpoolWait(pooled, signal, nullptr);
        return true;
    }

    void disarm() {
        if (pooled) {
            SetThreadpoolWait(pooled, nullptr, nullptr);
            WaitForThreadpoolWaitCallbacks(pooled, TRUE);
        }
        fired.store(false);
    }

    std::wstring path;
    Kind mode;
    HKEY root = nullptr;
    REGSAM view = 0;
    Group group = Login;
    std::wstring sourceLabel;
    std::vector<std::wstring>
        only;  // For mixed-purpose keys query just the named startup settings.
    bool commonStartup = false;
    HKEY key = nullptr;
    HANDLE signal = nullptr;
    bool partial = false, dirty = false, missing = false, live = false;
    Map state;
    Hidden hidden;
    bool initialized = false;
    unsigned failures = 0;
    ULONGLONG retry = 0;
    bool accessDenied = false;
    // Used instead of a folder notification if the folder can't be listed.
    std::shared_ptr<taskReader::Reader> reader;

    bool values() const {
        return mode == Kind::Values || mode == Kind::Approval;
    }

    Watch(std::wstring p,
          Kind k,
          HKEY r,
          REGSAM v,
          Group g,
          std::wstring label = {},
          std::vector<std::wstring> namesOnly = {})
        : path(std::move(p)),
          mode(k),
          root(r),
          view(v),
          group(g),
          sourceLabel(std::move(label)),
          only(std::move(namesOnly)) {
        if (sourceLabel.empty()) {
            sourceLabel = Tr(mode == Kind::Startup ? Str::StartupFolder
                             : mode == Kind::Tasks ? Str::TaskScheduler
                                                   : Str::Registration);
        }
    }

    Watch(const Watch&) = delete;

    ~Watch() {
        close();
        if (pooled) {
            CloseThreadpoolWait(pooled);
        }
    }

    void close() {
        disarm();
        if (key) {
            RegCloseKey(key);
            key = nullptr;
        }
        if (reader) {
            reader->stopping = true;
            reader.reset();  // owns the signal
        } else if (signal && signal != INVALID_HANDLE_VALUE) {
            if (root) {
                CloseHandle(signal);
            } else {
                FindCloseChangeNotification(signal);
            }
        }
        live = false;
        signal = nullptr;
    }

    static bool absent(LONG r) {
        return r == ERROR_FILE_NOT_FOUND || r == ERROR_PATH_NOT_FOUND;
    }

    // Do not access UNC paths, network drive mappings, or links to other
    // volumes. Inspect each ancestor before resolving its children, including
    // on rescans.
    static bool localFolder(const std::wstring& p) {
        if (p.size() <= 3 || p[1] != L':' || p[2] != L'\\' ||
            p.find(L'/') != std::wstring::npos ||
            !((p[0] >= L'A' && p[0] <= L'Z') ||
              (p[0] >= L'a' && p[0] <= L'z'))) {
            return false;
        }
        if (GetDriveTypeW(p.substr(0, 3).c_str()) != DRIVE_FIXED) {
            return false;
        }
        for (size_t at = 3; at < p.size();) {
            auto end = p.find(L'\\', at);
            auto attr = GetFileAttributesW(p.substr(0, end).c_str());
            if (attr == INVALID_FILE_ATTRIBUTES) {
                return absent(
                    GetLastError());  // let open() retry a missing folder
            }
            if (!(attr & FILE_ATTRIBUTE_DIRECTORY) ||
                (attr & FILE_ATTRIBUTE_REPARSE_POINT)) {
                return false;
            }
            if (end == std::wstring::npos) {
                break;
            }
            at = end + 1;
        }
        return true;
    }

    bool arm() {
        if (reader) {
            return true;
        }
        if (!root) {
            return !!FindNextChangeNotification(signal);
        }
        // Missing keys need only their nearest existing parent's *direct*
        // children.
        bool tree = !missing && !values();
        DWORD flags =
            missing ? REG_NOTIFY_CHANGE_NAME : REG_NOTIFY_CHANGE_LAST_SET;
        if (tree) {
            flags |= REG_NOTIFY_CHANGE_NAME;
        }
        return RegNotifyChangeKeyValue(key, tree, flags, signal, TRUE) ==
               ERROR_SUCCESS;
    }

    // The folder and the service describe a task differently, so a change of
    // the source needs a new baseline.
    bool polled = false;

    void setPolled(bool value) {
        if (polled != value) {
            polled = value;
            initialized = false;
            state.clear();
            hidden.clear();
        }
    }

    bool open() {
        close();
        accessDenied = false;
        if (!root) {
            if (!localFolder(path)) {
                return false;
            }
            signal = FindFirstChangeNotificationW(
                path.c_str(), mode == Kind::Tasks,
                FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME |
                    FILE_NOTIFY_CHANGE_LAST_WRITE);
            live = signal != nullptr && signal != INVALID_HANDLE_VALUE;
            accessDenied = !live && GetLastError() == ERROR_ACCESS_DENIED;
            if (mode == Kind::Tasks && (live || accessDenied)) {
                setPolled(!live);
            }
            if (polled) {
                reader = std::make_shared<taskReader::Reader>();
                signal = reader->finished;
                live = taskReader::Reader::Start(reader);
            }
            return live;
        }
        for (unsigned attempt = 0; attempt < 4; ++attempt) {
            std::wstring parent = path;
            missing = false;
            while (true) {
                REGSAM read = missing ? 0
                                      : (values() ? KEY_QUERY_VALUE
                                                  : KEY_ENUMERATE_SUB_KEYS);
                auto r = RegOpenKeyExW(root, parent.c_str(), 0,
                                       KEY_NOTIFY | read | view, &key);
                if (r == ERROR_SUCCESS) {
                    break;
                }
                if (!absent(r)) {
                    accessDenied = r == ERROR_ACCESS_DENIED;
                    return false;
                }
                auto pos = parent.rfind(L'\\');
                if (pos == std::wstring::npos || pos < 12) {
                    return false;  // never subscribe to an entire hive or
                                   // Software
                }
                parent.resize(pos);
                missing = true;
            }
            signal = CreateEventW(nullptr, FALSE, FALSE, nullptr);
            if (!signal || !arm()) {
                close();
                return false;
            }
            if (missing) {
                // The first missing component may have appeared between lookup
                // and arming. Advance even when the final child is still
                // absent.
                auto child =
                    path.substr(0, path.find(L'\\', parent.size() + 1));
                HKEY probe = nullptr;
                auto r = RegOpenKeyExW(root, child.c_str(), 0,
                                       KEY_NOTIFY | view, &probe);
                if (r == ERROR_SUCCESS) {
                    RegCloseKey(probe);
                }
                if (!absent(r)) {
                    close();
                    if (r != ERROR_SUCCESS) {
                        return false;
                    }
                    continue;
                }
            }
            live = true;
            return true;
        }
        return false;  // contested key, use the normal bounded retry
    }

    struct Scratch {
        std::vector<WCHAR> name = std::vector<WCHAR>(16385);
        std::vector<BYTE> bytes = std::vector<BYTE>(1024);

        LONG named(HKEY k,
                   PCWSTR value,
                   uint64_t& rev,
                   DWORD limit = 1024 * 1024) {
            DWORD n = std::min<DWORD>((DWORD)bytes.size(), limit), type = 0;
            LONG r =
                RegQueryValueExW(k, value, nullptr, &type, bytes.data(), &n);
            if (r == ERROR_MORE_DATA && n <= limit && n > bytes.size()) {
                bytes.resize(n);
                r = RegQueryValueExW(k, value, nullptr, &type, bytes.data(),
                                     &n);
            }
            if (r == ERROR_SUCCESS) {
                rev =
                    fingerprint(bytes.data(), n,
                                type);  // raw type & data, no string expansion
            }
            return r;
        }

        LONG enumerate(HKEY k, Map& out, Group g) {
            for (DWORD i = 0; i <= 16384; ++i) {
                DWORD len = (DWORD)name.size(), type = 0,
                      n = (DWORD)bytes.size();
                LONG r = RegEnumValueW(k, i, name.data(), &len, nullptr, &type,
                                       bytes.data(), &n);
                if (r == ERROR_NO_MORE_ITEMS) {
                    return ERROR_SUCCESS;
                }
                if (r == ERROR_MORE_DATA && n <= 1024 * 1024 &&
                    n > bytes.size()) {
                    bytes.resize(n);
                    len = (DWORD)name.size();
                    r = RegEnumValueW(k, i, name.data(), &len, nullptr, &type,
                                      bytes.data(), &n);
                }
                if (r != ERROR_SUCCESS) {
                    return r;
                }
                out.emplace(std::wstring(name.data(), len),
                            Record{g, fingerprint(bytes.data(), n, type)});
            }
            return ERROR_MORE_DATA;
        }

        LONG child(HKEY k,
                   Record& entry,
                   const std::vector<std::wstring>& only = {}) {
            // A child's direct values (including the unnamed default) define
            // one entry. Sort by name so rewrites and changes of enumeration
            // order stay silent.
            Map vals;
            if (only.empty()) {
                auto r = enumerate(k, vals, entry.group);
                if (r != ERROR_SUCCESS) {
                    return r;
                }
            } else {
                for (const auto& field : only) {
                    uint64_t part = 0;
                    auto r = named(k, field.c_str(), part);
                    if (r == ERROR_SUCCESS) {
                        vals.emplace(field, Record{entry.group, part});
                    } else if (!Watch::absent(r)) {
                        return r;
                    }
                }
                entry.relevant = !vals.empty();
            }
            uint64_t rev = 0;
            for (const auto& [field, v] : vals) {
                auto id = fingerprint((const BYTE*)field.data(),
                                      (DWORD)(field.size() * sizeof(WCHAR)), 1);
                rev = (rev * 1099511628211ull) ^ id;
                rev = (rev * 1099511628211ull) ^ v.rev;
            }
            entry.rev = rev;
            return ERROR_SUCCESS;
        }

        LONG service(HKEY k, REGSAM view, Record& entry) {
            auto number = [&](PCWSTR field, DWORD& value) {
                DWORD size = sizeof(value);
                return RegGetValueW(k, nullptr, field, RRF_RT_REG_DWORD,
                                    nullptr, &value, &size);
            };
            DWORD start = 0, kind = 0;
            auto r = number(L"Start", start);
            if (r != ERROR_SUCCESS) {
                return r;
            }
            r = number(L"Type", kind);
            if (r != ERROR_SUCCESS) {
                return r;
            }
            entry.group = (kind & SERVICE_DRIVER) ? Drivers : Services;
            entry.start = start;
            entry.relevant = start <= SERVICE_DEMAND_START;
            entry.rev = (uint64_t(kind) << 32) | start;
            // Windows creates these at every sign-in, with a random name.
            constexpr DWORD kUserServiceInstance = 0x80;
            if (kind & kUserServiceInstance) {
                entry.relevant = false;
            }
            if (!entry.relevant) {
                return ERROR_SUCCESS;
            }
            if (start == SERVICE_AUTO_START && entry.group == Services) {
                DWORD delayed = 0;
                r = number(L"DelayedAutoStart", delayed);
                if (r != ERROR_SUCCESS && !absent(r)) {
                    return r;
                }
                if (r == ERROR_SUCCESS && delayed) {
                    entry.rev |= 1ull << 16;
                }
            }
            uint64_t image = 0;
            r = named(k, L"ImagePath", image, 65536);
            if (r == ERROR_SUCCESS) {
                entry.rev ^= image;
            } else if (!absent(r)) {
                return r;
            }

            // The library of a service that runs in svchost.exe.
            HKEY parameters = nullptr;
            if (RegOpenKeyExW(k, L"Parameters", 0, KEY_QUERY_VALUE | view,
                              &parameters) == ERROR_SUCCESS) {
                uint64_t library = 0;
                r = named(parameters, L"ServiceDll", library, 65536);
                RegCloseKey(parameters);
                if (r == ERROR_SUCCESS) {
                    entry.rev = entry.rev * 1099511628211ull ^ library;
                }
            }
            return ERROR_SUCCESS;
        }
    };

    bool readKey(HKEY k, Map& out, Hidden& denied) {
        Scratch buf;
        if (values()) {
            if (only.empty()) {
                return buf.enumerate(k, out, group) == ERROR_SUCCESS;
            }
            for (const auto& name : only) {
                uint64_t rev = 0;
                auto r = buf.named(k, name.c_str(), rev);
                if (r == ERROR_SUCCESS) {
                    out.emplace(name, Record{group, rev});
                } else if (!absent(r)) {
                    return false;
                }
            }
            return true;
        }
        for (DWORD i = 0; i <= 16384; ++i) {
            WCHAR name[256]{};
            DWORD len = 256;
            auto r = RegEnumKeyExW(k, i, name, &len, nullptr, nullptr, nullptr,
                                   nullptr);
            if (r == ERROR_NO_MORE_ITEMS) {
                return true;
            }
            if (r != ERROR_SUCCESS) {
                return false;
            }

            struct ChildKey {
                HKEY h = nullptr;

                ~ChildKey() {
                    if (h) {
                        RegCloseKey(h);
                    }
                }
            } child;

            Record entry{group, 0};
            const std::wstring full(name, len);
            // Win32 can't open a name with NUL, and would open another key.
            r = full.find(L'\0') != std::wstring::npos
                    ? ERROR_ACCESS_DENIED
                    : RegOpenKeyExW(k, name, 0, KEY_QUERY_VALUE | view,
                                    &child.h);
            if (r == ERROR_SUCCESS) {
                r = mode == Kind::Services ? buf.service(child.h, view, entry)
                                           : buf.child(child.h, entry, only);
            }
            if (r == ERROR_SUCCESS && mode == Kind::Subkeys &&
                !entry.relevant) {
                continue;
            }
            if (r == ERROR_SUCCESS) {
                out.emplace(full, entry);
                continue;
            }
            // A service container can have other children without a Start or
            // Type. Preserve previously seen entries while a registration is
            // incomplete.
            auto old = state.find(full);
            if (old != state.end()) {
                out.insert(*old);
            }
            if (absent(r)) {
                continue;
            }
            if (r != ERROR_ACCESS_DENIED && r != ERROR_MORE_DATA &&
                r != ERROR_UNSUPPORTED_TYPE) {
                return false;
            }
            partial = true;
            denied.push_back(full);
        }
        return false;
    }

    // Starts a periodic reading, or takes the result of a finished one.
    // Returns whether there is a result.
    bool readTasks(Map& result, Hidden& denied, bool& failed) {
        const auto now = GetTickCount64();
        failed = false;
        if (!reader->ready) {
            // A reading that takes this long means that the service hangs.
            partial |=
                reader->running && now - reader->started >= taskReader::kPeriod;
            failed = !taskReader::Reader::Start(reader);
            retry = now + taskReader::kPeriod;
            return false;
        }
        auto taken = reader->Take();
        if (FAILED(taken.status)) {
            accessDenied = taken.status == E_ACCESSDENIED;
            failed = true;
            return false;
        }
        accessDenied = false;
        retry = now + taskReader::kPeriod;
        result = std::move(taken.tasks);
        denied = std::move(taken.denied);
        partial = !denied.empty();
        for (const auto& name : denied) {
            for (const auto& item : state) {
                if (covered(item.first, name)) {
                    result.insert(item);
                }
            }
        }
        return true;
    }

    // Reads the tasks now, if they aren't watched through the folder.
    void refresh() {
        if (reader && !reader->running &&
            GetTickCount64() - reader->started >= 10000) {
            taskReader::Reader::Start(reader);
        }
    }

    bool scan(Stats* stats) {
        Map result;
        Hidden denied;
        if (reader) {
            bool failed = false;
            if (!readTasks(result, denied, failed)) {
                return !failed;
            }
        } else if (partial = false; !root) {
            if (!localFolder(path) ||
                !folder(path, L"", mode, result, partial, denied, state)) {
                return false;
            }
        } else {
            // After a batch, bind to the current key (or nearest parent)
            // *before* taking the snapshot, including deletion/re-creation at
            // the same path. Never issue two RegNotify requests on the same
            // handle.
            if ((!live || stats) && !open()) {
                return false;
            }
            if (!missing && !readKey(key, result, denied)) {
                return false;
            }
        }
        if (stats && initialized) {
            seedRestored(state, result, hidden);
            Destination where{mode,
                              path,
                              {},
                              root == HKEY_CURRENT_USER,
                              view == KEY_WOW64_32KEY,
                              true};
            stats->diff(state, result, mode == Kind::Approval, sourceLabel,
                        &where);
        }
        initialized = true;
        hidden.swap(denied);
        state.swap(result);
        return true;
    }
};

// Extension points of Windows, in addition to the locations in List::system().
// A missing key is watched through its nearest existing parent.
namespace catalog {
struct Target {
    HKEY root;
    REGSAM view;
    Kind mode;
    std::wstring path;
    std::wstring label;
    std::vector<std::wstring> only{};
    Group group = Extensions;
};

template <typename Visit>
void visitAll(Visit visit) {
    const std::wstring classes = LR"(SOFTWARE\Classes\)";
    const std::wstring ie = LR"(SOFTWARE\Microsoft\Internet Explorer\)";
    const std::wstring explorer =
        LR"(SOFTWARE\Microsoft\Windows\CurrentVersion\Explorer\)";
    const std::wstring control = LR"(SYSTEM\CurrentControlSet\Control\)";
    const std::wstring auth =
        LR"(SOFTWARE\Microsoft\Windows\CurrentVersion\Authentication\)";
    const std::wstring sockets =
        LR"(SYSTEM\CurrentControlSet\Services\WinSock2\Parameters\)";
    auto machine = [&](std::wstring path, Kind mode, std::wstring label,
                       std::vector<std::wstring> only = {},
                       Group group = Extensions) {
        visit(Target{HKEY_LOCAL_MACHINE, KEY_WOW64_64KEY, mode, std::move(path),
                     Tr(Str::ScopePc) + label, std::move(only), group});
    };
    for (bool native : {false, true}) {
        const std::wstring suffix = native ? L"64" : L"";
        const std::wstring bits = native ? L"64" : L"32";
        machine(sockets + L"NameSpace_Catalog5\\Catalog_Entries" + suffix,
                Kind::Subkeys, Tr(Str::NameResolution) + bits);
        machine(sockets + L"Protocol_Catalog9\\Catalog_Entries" + suffix,
                Kind::Subkeys, Tr(Str::NetworkProtocol) + bits);
    }
    machine(auth + L"Credential Providers", Kind::Subkeys, Tr(Str::SignIn));
    machine(auth + L"Credential Provider Filters", Kind::Subkeys,
            Tr(Str::SignInFilter));
    machine(auth + L"PLAP Providers", Kind::Subkeys, Tr(Str::PreSignIn));
    // Never enumerate all the values of a mixed-purpose security key.
    machine(control + L"Lsa", Kind::Values, Tr(Str::Authentication),
            {L"Authentication Packages", L"Notification Packages"});
    machine(control + L"SecurityProviders", Kind::Values, Tr(Str::Security),
            {L"SecurityProviders"});
    machine(control + L"SafeBoot", Kind::Values, Tr(Str::SafeMode),
            {L"AlternateShell"}, Login);
    machine(control + L"Terminal Server\\Wds\\rdpwd", Kind::Values,
            Tr(Str::RemoteDesktop), {L"StartupPrograms"}, Login);
    machine(classes + L"Htmlfile\\Shell\\Open\\Command", Kind::Values,
            Tr(Str::OpenHtml), {L""});
    // A single shared view on Windows 11. Do not emit additions for images
    // with only unrelated policy values, e.g. process mitigations.
    machine(
        LR"(SOFTWARE\Microsoft\Windows NT\CurrentVersion\Image File Execution Options)",
        Kind::Subkeys, Tr(Str::ImageExecution),
        {L"Debugger", L"VerifierDlls", L"GlobalFlag"});

    // Classes\CLSID is split by architecture. Other Classes keys are shared.
    struct Codec {
        PCWSTR category;
        Str title;
    };

    constexpr Codec codecs[] = {
        {L"{083863F1-70DE-11D0-BD40-00A0C911CE86}",
         Str::DirectShow},  // CLSID_LegacyAmFilterCategory
        {L"{7ED96837-96F0-4812-B211-F13C24117ED3}",
         Str::ImageDecoder},  // CATID_WICBitmapDecoders
        {L"{AC757296-3522-4E11-9862-C17BE5A1767E}",
         Str::ImageEncoder}  // CATID_WICBitmapEncoders
    };
    for (auto root : {HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER}) {
        const bool pc = root == HKEY_LOCAL_MACHINE;
        const std::wstring scope = Tr(pc ? Str::ScopePc : Str::ScopeUser);
        auto add = [&](std::wstring path, Kind kind, std::wstring label,
                       REGSAM view = KEY_WOW64_64KEY) {
            visit(Target{root, view, kind, std::move(path), std::move(label)});
        };
        add(classes + L"Protocols\\Handler", Kind::Subkeys,
            scope + Tr(Str::UrlProtocol));
        add(classes + L"Protocols\\Filter", Kind::Subkeys,
            scope + Tr(Str::UrlFilter));
        add(classes + L"Directory\\shellex\\CopyHookHandlers", Kind::Subkeys,
            scope + Tr(Str::CopyHook));
        for (auto area : {L"Directory", L"Folder"}) {
            add(classes + area + L"\\shellex\\DragDropHandlers", Kind::Subkeys,
                scope + Tr(Str::DragDrop) + area);
        }
        if (!pc) {
            for (auto area : {L"*", L"AllFileSystemObjects", L"Directory",
                              L"Directory\\Background", L"Folder", L"Drive"}) {
                const std::wstring prefix = classes + area + L"\\shellex\\";
                add(prefix + L"ContextMenuHandlers", Kind::Subkeys,
                    scope + Tr(Str::ContextMenu) + area);
                add(prefix + L"PropertySheetHandlers", Kind::Subkeys,
                    scope + Tr(Str::PropertySheet) + area);
            }
            add(explorer + L"ShellIconOverlayIdentifiers", Kind::Subkeys,
                scope + Tr(Str::IconOverlay));
            add(explorer + L"ShellServiceObjects", Kind::Subkeys,
                scope + Tr(Str::ShellExtension));
        }
        for (REGSAM view : {KEY_WOW64_64KEY, KEY_WOW64_32KEY}) {
            const std::wstring prefix =
                view == KEY_WOW64_32KEY
                    ? std::wstring(Tr(pc ? Str::ScopePc32 : Str::ScopeUser32))
                    : scope;
            for (const auto& codec : codecs) {
                add(classes + L"CLSID\\" + codec.category + L"\\Instance",
                    Kind::Subkeys, prefix + Tr(codec.title), view);
            }
            // HKCU\Software (outside Classes\CLSID) is normally shared.
            if (!pc && view == KEY_WOW64_32KEY) {
                continue;
            }
            add(ie + L"Toolbar", Kind::Values, prefix + Tr(Str::IeToolbar),
                view);
            add(ie + L"Extensions", Kind::Subkeys,
                prefix + Tr(Str::IeExtension), view);
            // Word, Excel, Outlook and PowerPoint are in List::system().
            for (auto app : {L"Access", L"Publisher"}) {
                add(std::wstring(L"SOFTWARE\\Microsoft\\Office\\") + app +
                        L"\\Addins",
                    Kind::Subkeys, prefix + app, view);
            }
            add(L"SOFTWARE\\Microsoft\\Visio\\Addins", Kind::Subkeys,
                prefix + L"Visio", view);
        }
    }
}

template <typename Registry>
void install(Registry& list) {
    visitAll([&](const Target& t) {
        for (const auto& w : list.rows) {
            if (w->root == t.root &&
                (w->view == KEY_WOW64_32KEY) == (t.view == KEY_WOW64_32KEY) &&
                !_wcsicmp(w->path.c_str(), t.path.c_str())) {
                return;
            }
        }
        list.add(t.path, t.mode, t.root, t.view, t.group, t.label, t.only);
    });
}
}  // namespace catalog

template <typename Registry>
void addExtensions(Registry& list) {
    catalog::install(list);
}

struct List {
    Wake extra;
    std::vector<std::unique_ptr<Watch>> rows;
    Stats stats;

    void add(std::wstring p,
             Kind k,
             HKEY root = nullptr,
             REGSAM view = 0,
             Group g = Login,
             std::wstring label = {},
             std::vector<std::wstring> only = {},
             bool common = false) {
        // Without this, a 32-bit process reads the 32-bit view.
        if ((root == HKEY_LOCAL_MACHINE || root == HKEY_CURRENT_USER) &&
            !(view & KEY_WOW64_32KEY)) {
            view |= KEY_WOW64_64KEY;
        }
        // Only the tail uses the pooled wait.
        if (p.empty() || rows.size() >= watchLimit ||
            (!root && !Watch::localFolder(p))) {
            ++stats.excluded;
            ++stats.errors;
            return;
        }
        auto w = std::make_unique<Watch>(std::move(p), k, root, view, g,
                                         std::move(label), std::move(only));
        if (rows.size() >= directCount) {
            if (!extra.handle) {
                extra.handle = CreateEventW(nullptr, FALSE, FALSE, nullptr);
            }
            if (!extra.handle) {
                ++stats.excluded;
                ++stats.errors;
                return;
            }
            w->shared = extra.handle;
        }
        w->commonStartup = common;
        if (!w->open() || !w->scan(nullptr) || !w->bind()) {
            if (w->shared) {
                w->close();
            }
            ++stats.errors;
            w->partial = true;
            w->retry = GetTickCount64() + 1000;
        }
        rows.push_back(std::move(w));
    }

    void system() {
        const std::wstring cv =
            LR"(SOFTWARE\Microsoft\Windows\CurrentVersion\)";
        const std::wstring nt =
            LR"(SOFTWARE\Microsoft\Windows NT\CurrentVersion\)";
        for (auto root : {HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE}) {
            const std::wstring scope =
                Tr(root == HKEY_CURRENT_USER ? Str::ScopeUser : Str::ScopePc);
            add(cv + L"Policies\\Explorer\\Run", Kind::Values, root,
                KEY_WOW64_64KEY, Login, scope + Tr(Str::PolicyRun));
            for (auto v : {L"Run", L"Run32", L"StartupFolder"}) {
                add(cv + L"Explorer\\StartupApproved\\" + v, Kind::Approval,
                    root, KEY_WOW64_64KEY, Login,
                    scope + Tr(Str::Approval) +
                        (!_wcsicmp(v, L"StartupFolder") ? Tr(Str::StartupFolder)
                                                        : v));
            }
            std::vector<std::wstring> winlogon{L"Shell", L"Userinit",
                                               L"AppSetup", L"Taskman"};
            if (root == HKEY_LOCAL_MACHINE) {
                winlogon.emplace_back(L"VMApplet");
            }
            add(nt + L"Winlogon", Kind::Values, root, KEY_WOW64_64KEY, Login,
                scope + L"Winlogon", std::move(winlogon));
            if (root == HKEY_CURRENT_USER) {
                add(nt + L"Windows", Kind::Values, root, KEY_WOW64_64KEY, Login,
                    scope + L"Windows", {L"Load", L"Run"});
            }
            for (auto view : {KEY_WOW64_64KEY, KEY_WOW64_32KEY}) {
                // User software normally shares both views. Do not double-count
                // it.
                if (root == HKEY_CURRENT_USER && view == KEY_WOW64_32KEY) {
                    continue;
                }
                const std::wstring prefix =
                    view == KEY_WOW64_32KEY ? std::wstring(Tr(Str::ScopePc32))
                                            : scope;
                if (root == HKEY_LOCAL_MACHINE) {
                    add(nt + L"Drivers32", Kind::Values, root, view, Extensions,
                        prefix + Tr(Str::Codecs));
                    add(cv + L"Explorer\\ShellIconOverlayIdentifiers",
                        Kind::Subkeys, root, view, Extensions,
                        prefix + Tr(Str::IconOverlay));
                    add(cv + L"Explorer\\ShellServiceObjects", Kind::Subkeys,
                        root, view, Extensions,
                        prefix + Tr(Str::ShellExtension));
                    add(L"SOFTWARE\\Microsoft\\Active Setup\\Installed "
                        L"Components",
                        Kind::Subkeys, root, view, Login,
                        prefix + Tr(Str::ActiveSetup));
                }
                for (auto p : {L"Run", L"RunOnce"}) {
                    add(cv + p, Kind::Values, root, view, Login, prefix + p);
                }
                add(cv + L"RunOnceEx", Kind::Subkeys, root, view, Login,
                    prefix + L"RunOnceEx");
                for (auto app :
                     {L"Word", L"Excel", L"PowerPoint", L"Outlook"}) {
                    add(std::wstring(L"SOFTWARE\\Microsoft\\Office\\") + app +
                            L"\\Addins",
                        Kind::Subkeys, root, view, Extensions, prefix + app);
                }
                add(cv + L"Explorer\\Browser Helper Objects", Kind::Subkeys,
                    root, view, Extensions, prefix + L"BHO");
                add(cv + L"Explorer\\ShellExecuteHooks", Kind::Values, root,
                    view, Extensions, prefix + L"ShellExecute");
                add(cv + L"Explorer\\SharedTaskScheduler", Kind::Values, root,
                    view, Extensions, prefix + Tr(Str::SharedTasks));
                if (root == HKEY_LOCAL_MACHINE) {
                    std::vector<std::wstring> windows{
                        L"AppInit_DLLs", L"LoadAppInit_DLLs",
                        L"RequireSignedAppInit_DLLs"};
                    if (view == KEY_WOW64_64KEY) {
                        windows.emplace_back(L"IconServiceLib");
                    }
                    add(nt + L"Windows", Kind::Values, root, view, Extensions,
                        prefix + L"AppInit", std::move(windows));
                }
            }
        }
        const std::wstring pc = Tr(Str::ScopePc);
        add(L"SYSTEM\\CurrentControlSet\\Services", Kind::Services,
            HKEY_LOCAL_MACHINE, 0, Services, pc + Tr(Str::Service));
        add(L"SYSTEM\\CurrentControlSet\\Control\\Print\\Monitors",
            Kind::Subkeys, HKEY_LOCAL_MACHINE, 0, Extensions,
            pc + Tr(Str::PrintMonitor));
        add(nt + L"Winlogon\\GpExtensions", Kind::Subkeys, HKEY_LOCAL_MACHINE,
            0, Extensions, pc + Tr(Str::PolicyExtension));
        add(L"SYSTEM\\CurrentControlSet\\Control\\NetworkProvider\\Order",
            Kind::Values, HKEY_LOCAL_MACHINE, 0, Extensions,
            pc + Tr(Str::NetworkOrder));
        add(L"SYSTEM\\CurrentControlSet\\Control\\Print\\Providers",
            Kind::Subkeys, HKEY_LOCAL_MACHINE, 0, Extensions,
            pc + Tr(Str::PrintProvider));
        add(L"SOFTWARE\\Microsoft\\Internet Explorer\\UrlSearchHooks",
            Kind::Values, HKEY_CURRENT_USER, 0, Extensions,
            std::wstring(Tr(Str::ScopeUser)) + Tr(Str::SearchHook));
        const std::wstring sm =
            LR"(SYSTEM\CurrentControlSet\Control\Session Manager)";
        add(sm + L"\\KnownDLLs", Kind::Values, HKEY_LOCAL_MACHINE, 0,
            Extensions, pc + L"KnownDLLs");
        add(sm, Kind::Values, HKEY_LOCAL_MACHINE, 0, Login,
            pc + Tr(Str::BootProgram), {L"BootExecute", L"SetupExecute"});
        add(nt + L"Font Drivers", Kind::Values, HKEY_LOCAL_MACHINE, 0, Drivers,
            pc + Tr(Str::FontDriver));
        for (auto category : {L"*", L"AllFileSystemObjects", L"Directory",
                              L"Directory\\Background", L"Folder", L"Drive"}) {
            for (auto leaf :
                 {L"ContextMenuHandlers", L"PropertySheetHandlers"}) {
                std::wstring path = std::wstring(L"SOFTWARE\\Classes\\") +
                                    category + L"\\shellex\\" + leaf;
                auto label =
                    std::wstring(Tr(!_wcsicmp(leaf, L"ContextMenuHandlers")
                                        ? Str::ContextMenu
                                        : Str::PropertySheet)) +
                    category;
                add(path, Kind::Subkeys, HKEY_LOCAL_MACHINE, 0, Extensions,
                    label);
            }
        }
        for (auto csidl : {CSIDL_STARTUP, CSIDL_COMMON_STARTUP}) {
            WCHAR loc[MAX_PATH]{};
            bool common = csidl == CSIDL_COMMON_STARTUP;
            if (SUCCEEDED(SHGetFolderPathW(nullptr,
                                           csidl | CSIDL_FLAG_DONT_VERIFY,
                                           nullptr, SHGFP_TYPE_CURRENT, loc))) {
                add(loc, Kind::Startup, nullptr, 0, Login,
                    std::wstring(
                        Tr(common ? Str::ScopeCommon : Str::ScopeUser)) +
                        Tr(Str::StartupFolder),
                    {}, common);
            } else {
                ++stats.excluded;
                ++stats.errors;
            }
        }
        const std::wstring sys = native::systemFolder();
        if (!sys.empty()) {
            add(sys + L"\\Tasks", Kind::Tasks, nullptr, 0, Tasks,
                Tr(Str::TaskScheduler));
        } else {
            ++stats.excluded;
            ++stats.errors;
        }
        addExtensions(*this);
    }
};

// Selects a task in a Task Scheduler window that this process started, through
// UI Automation. The path is only compared with the displayed names.
namespace taskOpen {
using Microsoft::WRL::ComPtr;
using Element = ComPtr<IUIAutomationElement>;
using Selection = ComPtr<IUIAutomationSelectionItemPattern>;
using Parts = std::vector<std::wstring>;

static Parts parse(const std::wstring& key) {
    if (key.empty() || key.size() > 1024) {
        return {};
    }
    Parts out;
    for (size_t i = 0;;) {
        size_t next = key.find(L'\\', i);
        std::wstring s = key.substr(i, next - i);
        if (s.empty() || s.size() > 255 || s == L"." || s == L".." ||
            out.size() >= 32 ||
            s.find_first_of(L"\"/:*?<>|") != std::wstring::npos) {
            return {};
        }
        for (wchar_t c : s) {
            if (c < 32 || (c >= 127 && c < 160) ||
                (c >= 0x2028 && c <= 0x202e) || (c >= 0x2066 && c <= 0x2069) ||
                c == 0x200e || c == 0x200f) {
                return {};
            }
        }
        out.push_back(std::move(s));
        if (next == std::wstring::npos) {
            return out;
        }
        i = next + 1;
    }
}

struct Tool {
    std::wstring dir, exe, arg;

    bool init() {
        WCHAR path[MAX_PATH]{};
        const UINT n = GetSystemDirectoryW(path, MAX_PATH);
        if (!n || n >= MAX_PATH) {
            return false;
        }
        dir = path;
        exe = dir + L"\\mmc.exe";
        arg = L"\"" + dir + L"\\taskschd.msc\"";
        const std::wstring files = native::systemFolder();
        return GetFileAttributesW((files + L"\\mmc.exe").c_str()) !=
                   INVALID_FILE_ATTRIBUTES &&
               GetFileAttributesW((files + L"\\taskschd.msc").c_str()) !=
                   INVALID_FILE_ATTRIBUTES;
    }

    DWORD start(PROCESS_INFORMATION& pi) const {
        STARTUPINFOW si{sizeof(si)};
        const DWORD error =
            native::start(exe, L"\"" + exe + L"\" " + arg, dir, si, pi);
        if (!error) {
            CloseHandle(pi.hThread);
            pi.hThread = nullptr;
        }
        return error;
    }

    // Never automate an elevated session, a reused console or anything started
    // by a shell association.
    std::wstring openNormally(bool removed = false) const {
        if (!native::openThroughExplorer(exe, arg, dir)) {
            return Tr(Str::TaskOpenFailed);
        }
        return Tr(removed ? Str::RemovedTask : Str::SelectTask);
    }
};

static bool standard(HANDLE proc) {
    HANDLE token = nullptr;
    if (!OpenProcessToken(proc, TOKEN_QUERY, &token)) {
        return false;
    }
    TOKEN_ELEVATION e{};
    DWORD bytes = 0;
    bool ok =
        GetTokenInformation(token, TokenElevation, &e, sizeof(e), &bytes) &&
        !e.TokenIsElevated;
    CloseHandle(token);
    return ok;
}

static bool named(const Element& e, PCWSTR expected, PCWSTR alt = nullptr) {
    BSTR name = nullptr;
    bool ok =
        SUCCEEDED(e->get_CurrentName(&name)) && name &&
        ((SysStringLen(name) == wcslen(expected) && !wcscmp(name, expected)) ||
         (alt && SysStringLen(name) == wcslen(alt) && !wcscmp(name, alt)));
    SysFreeString(name);
    return ok;
}

struct Lookup {
    DWORD pid;
    HWND main = nullptr, tree = nullptr;
    HWND lists[8]{};
    size_t count = 0;
    bool collect = false;
    bool ambiguous = false;

    static BOOL CALLBACK scan(HWND w, LPARAM data) {
        auto& q = *reinterpret_cast<Lookup*>(data);
        DWORD owner = 0;
        GetWindowThreadProcessId(w, &owner);
        if (owner != q.pid || !IsWindowVisible(w) || !IsWindowEnabled(w)) {
            return TRUE;
        }
        WCHAR c[128]{};
        if (!GetClassNameW(w, c, 128)) {
            return TRUE;
        }
        HWND* dst = nullptr;
        if (!wcscmp(c, L"MMCMainFrame") && !GetWindow(w, GW_OWNER)) {
            dst = &q.main;
        } else if (q.main && GetAncestor(w, GA_ROOT) == q.main) {
            if (!wcscmp(c, L"SysTreeView32")) {
                dst = &q.tree;
            }
            if (q.collect &&
                (!wcscmp(c, L"SysListView32") ||
                 wcsstr(c, L"WindowsForms10.SysListView32.") == c)) {
                if (q.count >= ARRAYSIZE(q.lists)) {
                    q.ambiguous = true;
                } else {
                    q.lists[q.count++] = w;
                }
            }
        }
        if (dst) {
            if (*dst) {
                q.ambiguous = true;
            } else {
                *dst = w;
            }
        }
        return TRUE;
    }
};

struct View {
    HANDLE process;
    DWORD pid;
    ULONGLONG end;
    HWND frame = nullptr, tree = nullptr;
    ComPtr<IUIAutomation2> ui;

    View(HANDLE h, DWORD id, DWORD limit = 4800)
        : process(h), pid(id), end(GetTickCount64() + limit) {}

    bool live() const {
        return pid && GetTickCount64() < end && GetProcessId(process) == pid &&
               WaitForSingleObject(process, 0) == WAIT_TIMEOUT;
    }

    bool again(DWORD ms = 90) const {
        return live() && WaitForSingleObject(process, ms) == WAIT_TIMEOUT &&
               live();
    }

    bool own(HWND w) const {
        DWORD id = 0;
        return live() && w && GetWindowThreadProcessId(w, &id) && id == pid &&
               GetAncestor(w, GA_ROOT) == frame && IsWindowVisible(w) &&
               IsWindowEnabled(w);
    }

    bool ready() const { return own(frame) && own(tree); }

    bool local(const Element& e) const {
        int id = 0;
        return e && ready() && SUCCEEDED(e->get_CurrentProcessId(&id)) &&
               DWORD(id) == pid;
    }

    Element control(HWND w) const {
        Element e;
        if (!own(w) || FAILED(ui->ElementFromHandle(w, &e)) || !local(e)) {
            return {};
        }
        return e;
    }

    // Only direct children. In particular, do not look for the same task name
    // in a different folder, the action pane or another console.
    Element child(const Element& parent,
                  LONG type,
                  PCWSTR label = nullptr,
                  int* matches = nullptr,
                  bool ignoreCase = false) const {
        if (matches) {
            *matches = -1;
        }
        if (!local(parent)) {
            return {};
        }
        VARIANT t{};
        t.vt = VT_I4;
        t.lVal = type;
        ComPtr<IUIAutomationCondition> cond;
        if (FAILED(ui->CreatePropertyCondition(UIA_ControlTypePropertyId, t,
                                               &cond))) {
            return {};
        }
        if (label) {
            VARIANT v{};
            v.vt = VT_BSTR;
            v.bstrVal = SysAllocString(label);
            if (!v.bstrVal) {
                return {};
            }
            ComPtr<IUIAutomationCondition> n, all;
            HRESULT hr = ui->CreatePropertyConditionEx(
                UIA_NamePropertyId, v,
                ignoreCase ? PropertyConditionFlags_IgnoreCase
                           : PropertyConditionFlags_None,
                &n);
            VariantClear(&v);
            if (FAILED(hr) ||
                FAILED(ui->CreateAndCondition(cond.Get(), n.Get(), &all))) {
                return {};
            }
            cond = std::move(all);
        }
        ComPtr<IUIAutomationElementArray> a;
        int count = 0;
        Element e;
        if (!ready() ||
            FAILED(parent->FindAll(TreeScope_Children, cond.Get(), &a)) || !a ||
            FAILED(a->get_Length(&count))) {
            return {};
        }
        if (matches) {
            *matches = count;
        }
        if (count != 1 || FAILED(a->GetElement(0, &e)) || !local(e) ||
            (label && !ignoreCase && !named(e, label))) {
            return {};
        }
        if (label && ignoreCase) {
            BSTR actual = nullptr;
            bool exact = SUCCEEDED(e->get_CurrentName(&actual)) && actual &&
                         SysStringLen(actual) == wcslen(label) &&
                         CompareStringOrdinal(actual, SysStringLen(actual),
                                              label, -1, TRUE) == CSTR_EQUAL;
            SysFreeString(actual);
            if (!exact) {
                return {};
            }
        }
        return e;
    }

    bool expand(const Element& item) const {
        ComPtr<IUIAutomationExpandCollapsePattern> p;
        ExpandCollapseState state{};
        if (!local(item) ||
            FAILED(item->GetCurrentPatternAs(UIA_ExpandCollapsePatternId,
                                             IID_PPV_ARGS(&p))) ||
            !p || FAILED(p->get_CurrentExpandCollapseState(&state))) {
            return false;
        }
        return state == ExpandCollapseState_Expanded ||
               (state == ExpandCollapseState_Collapsed && local(item) &&
                SUCCEEDED(p->Expand()));
    }

    bool selected(const Selection& sel) const {
        BOOL yes = FALSE;
        return sel && ready() && SUCCEEDED(sel->get_CurrentIsSelected(&yes)) &&
               yes;
    }

    Selection selectItem(const Element& item, HWND control) const {
        Selection sel;
        if (!local(item) ||
            FAILED(item->GetCurrentPatternAs(UIA_SelectionItemPatternId,
                                             IID_PPV_ARGS(&sel))) ||
            !sel || !own(control) || !ready() || FAILED(sel->Select()) ||
            !selected(sel)) {
            return {};
        }
        ComPtr<IUIAutomationScrollItemPattern> scroll;
        if (local(item) &&
            SUCCEEDED(item->GetCurrentPatternAs(UIA_ScrollItemPatternId,
                                                IID_PPV_ARGS(&scroll))) &&
            scroll && own(control) && ready()) {
            scroll->ScrollIntoView();
        }
        return sel;
    }

    Element library() {
        do {
            Lookup q{pid};
            if (!live()) {
                return {};
            }
            EnumWindows(Lookup::scan, reinterpret_cast<LPARAM>(&q));
            if (!q.main || q.ambiguous) {
                continue;
            }
            EnumChildWindows(q.main, Lookup::scan,
                             reinterpret_cast<LPARAM>(&q));
            if (!q.tree || q.ambiguous) {
                continue;
            }
            frame = q.main;
            tree = q.tree;
            auto root = child(control(tree), UIA_TreeItemControlTypeId);
            // Task Scheduler has no language-neutral identifier for these
            // nodes. In other languages the user selects the task.
            if (!root || (!named(root, L"タスク スケジューラ (ローカル)",
                                 L"Task Scheduler  (Local)") &&
                          !named(root, L"Task Scheduler (Local)"))) {
                continue;
            }
            if (!expand(root)) {
                continue;
            }
            auto lib = child(root, UIA_TreeItemControlTypeId);
            if (lib && named(lib, L"タスク スケジューラ ライブラリ",
                             L"Task Scheduler Library")) {
                return lib;
            }
        } while (again());
        return {};
    }

    // A task detail pane may also have a list. Only accept the unambiguous
    // task table with its Name and Status column headers.
    Element taskList(const Lookup& q, HWND& handle, bool& ambiguous) const {
        Element table;
        for (size_t i = 0; i < q.count && ready(); ++i) {
            auto list = control(q.lists[i]);
            auto header = child(list, UIA_HeaderControlTypeId);
            if (!header) {
                continue;
            }
            auto column = [&](PCWSTR key) {
                return child(header, UIA_HeaderItemControlTypeId, key);
            };
            if (!(column(L"名前") && column(L"状態")) &&
                !(column(L"Name") && column(L"Status"))) {
                continue;
            }
            if (table) {
                ambiguous = true;
                return {};
            }
            handle = q.lists[i];
            table = std::move(list);
        }
        return table;
    }

    struct Match {
        HWND table = nullptr;
        Element row;
        int count = -1;
        bool ambiguous = false;
    };

    Match inspect(PCWSTR label) const {
        Match m;
        if (!ready()) {
            return m;
        }
        Lookup q{pid, frame};
        q.collect = true;
        EnumChildWindows(frame, Lookup::scan, reinterpret_cast<LPARAM>(&q));
        if (q.ambiguous || q.tree != tree) {
            m.ambiguous = true;
            return m;
        }
        auto list = taskList(q, m.table, m.ambiguous);
        if (list) {
            m.row = child(list, UIA_ListItemControlTypeId, label, &m.count);
        }
        return m;
    }

    bool same(const Match& a, const Match& b) const {
        BOOL equal = FALSE;
        return a.row && b.row && a.table == b.table && own(a.table) &&
               SUCCEEDED(
                   ui->CompareElements(a.row.Get(), b.row.Get(), &equal)) &&
               equal;
    }

    bool navigate(const Parts& path) {
        if (path.empty() || !live() ||
            FAILED(CoCreateInstance(__uuidof(CUIAutomation8), nullptr,
                                    CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&ui))) ||
            !ui || FAILED(ui->put_ConnectionTimeout(350)) ||
            FAILED(ui->put_TransactionTimeout(450))) {
            return false;
        }
        // MMC sometimes replaces the tree during initialization and temporarily
        // reports a parent as a leaf. Resolve the whole chain again on the same
        // PID before any selection. Never retry after sending Select().
        Element folder;
        do {
            folder = library();
            if (!folder) {
                return false;
            }
            for (size_t i = 0; i + 1 < path.size(); ++i) {
                if (!expand(folder)) {
                    folder.Reset();
                    break;
                }
                auto next =
                    child(folder, UIA_TreeItemControlTypeId, path[i].c_str());
                if (!next) {
                    folder.Reset();
                    break;
                }
                folder = std::move(next);
            }
        } while (!folder && again(110));
        if (!folder || !live()) {
            return false;
        }
        // A changed tree selection can precede replacement of the old task
        // table. Never select a name already present there until that table is
        // gone, or a complete query of its replacement has shown the name
        // disappearing.
        Selection here;
        BOOL wasSelected = FALSE;
        if (!local(folder) ||
            FAILED(folder->GetCurrentPatternAs(UIA_SelectionItemPatternId,
                                               IID_PPV_ARGS(&here))) ||
            !here || FAILED(here->get_CurrentIsSelected(&wasSelected))) {
            return false;
        }
        const auto label = path.back().c_str();
        HWND stale = nullptr;
        if (!wasSelected) {
            auto previous = inspect(label);
            if (previous.ambiguous) {
                return false;
            }
            if (previous.table && previous.count != 0) {
                stale = previous.table;
            }
            here = selectItem(folder, tree);
        }
        if (!here || !again(180)) {
            return false;
        }
        do {
            if (!selected(here)) {
                return false;
            }
            auto candidate = inspect(label);
            if (candidate.ambiguous) {
                return false;
            }
            if (stale && candidate.table == stale) {
                if (candidate.count == 0) {
                    stale = nullptr;
                }
                continue;
            }
            if (!candidate.row) {
                continue;
            }
            // An already selected tree node may have been activated just before
            // navigation began. The old table can still be visible. Require two
            // more matching observations of the row over 600 ms in this case.
            // Do not select a replacement row when identity is lost mid-check.
            auto current = std::move(candidate);
            for (int pass = 0; pass < (wasSelected ? 2 : 1); ++pass) {
                if (!again(wasSelected ? 300 : 120) || !selected(here)) {
                    return false;
                }
                auto fresh = inspect(label);
                if (!same(current, fresh) || !selected(here)) {
                    return false;
                }
                current = std::move(fresh);
            }
            auto task = selectItem(current.row, current.table);
            if (!task || !again(120) || !selected(here)) {
                return false;
            }
            auto finalRow = inspect(label);
            return same(current, finalRow) && selected(task) && selected(here);
        } while (again());
        return false;
    }
};
}  // namespace taskOpen

std::wstring openTask(const std::wstring& key) {
    auto path = taskOpen::parse(key);
    if (path.empty()) {
        return Tr(Str::InvalidTaskPath);
    }
    taskOpen::Tool tool;
    if (!tool.init()) {
        return Tr(Str::TaskToolMissing);
    }
    PROCESS_INFORMATION pi{};
    DWORD error = tool.start(pi);
    if (error == ERROR_ELEVATION_REQUIRED) {
        return tool.openNormally();
    }
    if (error) {
        return Tr(Str::TaskOpenFailed);
    }
    taskOpen::View view(pi.hProcess, pi.dwProcessId, 12000);
    bool ok = taskOpen::standard(pi.hProcess) && view.navigate(path);
    CloseHandle(pi.hProcess);
    if (!ok) {
        return Tr(Str::SelectTask);
    }
    return {};
}

// Selects a key in a Registry Editor window that this process started. The key
// is a sequence of tree labels, never an argument of regedit.
namespace regTree {
using taskOpen::Parts;

static bool equal(const std::wstring& a, PCWSTR b) {
    return CompareStringOrdinal(a.data(), static_cast<int>(a.size()), b, -1,
                                TRUE) == CSTR_EQUAL;
}

static Parts parse(const std::wstring& key) {
    if (key.empty() || key.size() > 3072) {
        return {};
    }
    Parts path;
    for (size_t i = 0;;) {
        size_t j = key.find(L'\\', i);
        std::wstring part = key.substr(i, j - i);
        if (part.empty() || part.size() > 255 || path.size() >= 64 ||
            part == L"." || part == L".." ||
            part.find_first_of(L"\"/:") != std::wstring::npos ||
            part.back() == L' ' || part.back() == L'.') {
            return {};
        }
        for (wchar_t c : part) {
            if (c < 32 || (c >= 127 && c < 160) ||
                (c >= 0x2028 && c <= 0x202e) || (c >= 0x2066 && c <= 0x2069) ||
                c == 0x200e || c == 0x200f) {
                return {};
            }
        }
        path.push_back(std::move(part));
        if (j == std::wstring::npos) {
            break;
        }
        i = j + 1;
    }
    if (path.size() < 2) {
        return {};
    }
    if (path.front() == L"HKEY_LOCAL_MACHINE") {
        if (!equal(path[1], L"SOFTWARE") && !equal(path[1], L"SYSTEM")) {
            return {};
        }
    } else if (path.front() == L"HKEY_USERS") {
        if (path.size() < 3 || !equal(path[2], L"SOFTWARE") ||
            path[1].find(L"S-1-") != 0 ||
            path[1].find_first_not_of(L"0123456789-", 4) !=
                std::wstring::npos ||
            path[1].back() == L'-' ||
            path[1].find(L"--") != std::wstring::npos) {
            return {};
        }
    } else {
        return {};
    }
    return path;
}

struct Windows {
    DWORD pid;
    HWND root = nullptr, tree = nullptr;
    bool ambiguous = false;

    static BOOL CALLBACK scan(HWND w, LPARAM param) {
        auto& q = *reinterpret_cast<Windows*>(param);
        DWORD owner = 0;
        if (!GetWindowThreadProcessId(w, &owner) || owner != q.pid ||
            !IsWindowVisible(w) || !IsWindowEnabled(w)) {
            return TRUE;
        }
        WCHAR cls[96]{};
        if (!GetClassNameW(w, cls, ARRAYSIZE(cls))) {
            return TRUE;
        }
        HWND* out = nullptr;
        if (!wcscmp(cls, L"RegEdit_RegEdit") && !GetWindow(w, GW_OWNER)) {
            out = &q.root;
        } else if (q.root && GetAncestor(w, GA_ROOT) == q.root &&
                   !wcscmp(cls, L"SysTreeView32")) {
            out = &q.tree;
        }
        if (out) {
            if (*out) {
                q.ambiguous = true;
            } else {
                *out = w;
            }
        }
        return TRUE;
    }
};

static bool navigate(HANDLE process, DWORD pid, const Parts& path) {
    taskOpen::View v(process, pid, 11000);
    if (path.empty() || !v.live() ||
        FAILED(CoCreateInstance(__uuidof(CUIAutomation8), nullptr,
                                CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&v.ui))) ||
        !v.ui || FAILED(v.ui->put_ConnectionTimeout(350)) ||
        FAILED(v.ui->put_TransactionTimeout(500))) {
        return false;
    }
    do {
        Windows w{pid};
        EnumWindows(Windows::scan, reinterpret_cast<LPARAM>(&w));
        if (!w.root || w.ambiguous) {
            continue;
        }
        EnumChildWindows(w.root, Windows::scan, reinterpret_cast<LPARAM>(&w));
        if (!w.tree || w.ambiguous) {
            continue;
        }
        v.frame = w.root;
        v.tree = w.tree;
        auto item = v.child(v.control(w.tree), UIA_TreeItemControlTypeId);
        if (!item) {
            continue;
        }
        for (const auto& part : path) {
            if (!v.expand(item)) {
                item.Reset();
                break;
            }
            item = v.child(item, UIA_TreeItemControlTypeId, part.c_str(),
                           nullptr, true);
            if (!item) {
                break;
            }
        }
        if (!item) {
            continue;
        }
        auto selected = v.selectItem(item, w.tree);
        return selected && v.again(90) && v.selected(selected);
    } while (v.again(160));
    return false;
}
}  // namespace regTree
std::wstring selectRegistryKey(const std::wstring& key) {
    auto parts = regTree::parse(key);
    if (parts.empty()) {
        return Tr(Str::InvalidKeyPath);
    }
    WCHAR base[MAX_PATH]{};
    UINT size = GetSystemWindowsDirectoryW(base, ARRAYSIZE(base));
    if (!size || size >= ARRAYSIZE(base)) {
        return Tr(Str::WindowsFolderMissing);
    }
    std::wstring tool = std::wstring(base) + L"\\regedit.exe";
    std::wstring line = L"\"" + tool + L"\" /m";
    STARTUPINFOW startup{sizeof(startup)};
    PROCESS_INFORMATION pi{};
    if (const DWORD error = native::start(tool, line, base, startup, pi)) {
        if (error == ERROR_ELEVATION_REQUIRED) {
            // UI Automation can't reach an elevated window from here.
            return Tr(native::openThroughExplorer(tool, L"/m", base)
                          ? Str::SelectKey
                          : Str::RegistryOpenFailed);
        }
        return Tr(Str::RegistryOpenFailed);
    }
    CloseHandle(pi.hThread);

    struct Close {
        HANDLE h;

        ~Close() { CloseHandle(h); }
    } close{pi.hProcess};

    if (taskOpen::standard(pi.hProcess) &&
        regTree::navigate(pi.hProcess, pi.dwProcessId, parts)) {
        return {};
    }
    return Tr(Str::SelectKey);
}

// Opens the location of a history entry. The registered program is never run.
namespace jump {
struct Apartment {
    HRESULT hr =
        CoInitializeEx(nullptr,
                       COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

    ~Apartment() {
        if (SUCCEEDED(hr)) {
            CoUninitialize();
        }
    }

    bool usable() const { return SUCCEEDED(hr) || hr == RPC_E_CHANGED_MODE; }
};

bool safeText(const std::wstring& s) {
    if (s.empty() || s.find(L'"') != std::wstring::npos) {
        return false;
    }
    for (auto c : s) {
        if (c < 32 || (c >= 127 && c <= 159) || (c >= 0x2028 && c <= 0x202e) ||
            (c >= 0x2066 && c <= 0x2069) || c == 0x200e || c == 0x200f) {
            return false;
        }
    }
    return true;
}

bool leaf(const std::wstring& name) {
    return safeText(name) && name.size() <= 255 && name != L"." &&
           name != L".." && name.find_first_of(L"\\/:") == std::wstring::npos &&
           name.back() != L' ' && name.back() != L'.';
}

bool prefix(const std::wstring& path, PCWSTR root) {
    int n = int(wcslen(root));
    return path.size() >= size_t(n) &&
           (path.size() == size_t(n) || path[n] == L'\\') &&
           CompareStringOrdinal(path.c_str(), n, root, n, TRUE) == CSTR_EQUAL;
}

// These are display paths for 64-bit Regedit, not paths for reading the
// registry. Probe logical names with the same KEY_WOW64_* flag as the watch.
std::wstring displayKey(const std::wstring& path, bool user, bool wow32) {
    if (!wow32 || !prefix(path, L"SOFTWARE")) {
        return path;
    }
    if (prefix(path, L"SOFTWARE\\Classes\\CLSID")) {
        return std::wstring(L"SOFTWARE\\Classes\\Wow6432Node") +
               path.substr(16);
    }
    if (user || prefix(path, L"SOFTWARE\\Classes") ||
        prefix(path, L"SOFTWARE\\Policies") ||
        prefix(path,
               LR"(SOFTWARE\Microsoft\Windows\CurrentVersion\Policies)")) {
        return path;
    }
    return std::wstring(L"SOFTWARE\\Wow6432Node") + path.substr(8);
}

struct Target {
    std::wstring relative, reason;
};

template <class Present>
Target registryTarget(Kind mode,
                      const std::wstring& path,
                      const std::wstring& name,
                      bool removed,
                      Present present) {
    if ((mode != Kind::Values && mode != Kind::Approval &&
         mode != Kind::Subkeys && mode != Kind::Services) ||
        !safeText(path) || path.size() > 2048 || path.back() == L'\\' ||
        path.find_first_of(L"/:") != std::wstring::npos ||
        path.find(L"\\\\") != std::wstring::npos ||
        (!prefix(path, L"SOFTWARE") && !prefix(path, L"SYSTEM"))) {
        return {{}, Tr(Str::CannotFindKey)};
    }
    // A value's name is never a path component, even when it contains slashes.
    std::wstring key = path, reason;
    if (removed) {
        reason = Tr(Str::RemovedKey);
    } else if (mode == Kind::Subkeys || mode == Kind::Services) {
        if (leaf(name)) {
            key += L"\\" + name;
        } else {
            reason = Tr(Str::UnsafeKeyName);
        }
    }
    while (!present(key)) {
        auto split = key.rfind(L'\\');
        if (split == std::wstring::npos || split <= 8) {
            return {{}, Tr(Str::MissingKey)};
        }
        key.resize(split);
        reason = Tr(Str::ParentKey);
    }
    return {key, reason};
}

std::wstring currentUserRoot() {
    // UAC may elevate with a different account. Preserve the original HKCU.
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
        return {};
    }
    alignas(TOKEN_USER)
        BYTE bytes[sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE]{};
    DWORD size = 0;
    BOOL ok =
        GetTokenInformation(token, TokenUser, bytes, sizeof(bytes), &size);
    CloseHandle(token);
    LPWSTR sid = nullptr;
    if (!ok || !ConvertSidToStringSidW(
                   reinterpret_cast<TOKEN_USER*>(bytes)->User.Sid, &sid)) {
        return {};
    }

    struct FreeSidText {
        LPWSTR p;

        ~FreeSidText() { LocalFree(p); }
    } release{sid};

    return std::wstring(L"HKEY_USERS\\") + sid;
}

bool readable(HKEY root, const std::wstring& path, REGSAM view) {
    HKEY h = nullptr;
    if (RegOpenKeyExW(root, path.c_str(), 0, KEY_QUERY_VALUE | view, &h) !=
        ERROR_SUCCESS) {
        return false;
    }
    RegCloseKey(h);
    return true;
}

std::wstring openKey(Kind mode,
                     const std::wstring& path,
                     bool user,
                     bool wow32,
                     const std::wstring& name,
                     bool removed) {
    const HKEY root = user ? HKEY_CURRENT_USER : HKEY_LOCAL_MACHINE;
    auto target =
        registryTarget(mode, path, name, removed, [&](const std::wstring& key) {
            if (!readable(root, key,
                          wow32 ? KEY_WOW64_32KEY : KEY_WOW64_64KEY)) {
                return false;
            }
            return !wow32 ||
                   readable(root, displayKey(key, user, true), KEY_WOW64_64KEY);
        });
    if (target.relative.empty()) {
        return target.reason;
    }
    const std::wstring hive = user ? currentUserRoot() : L"HKEY_LOCAL_MACHINE";
    if (hive.empty()) {
        return Tr(Str::CannotFindUser);
    }
    // Pass only the full display key, without command-line quoting or a value
    // name.
    std::wstring outcome = selectRegistryKey(
        hive + L"\\" + displayKey(target.relative, user, wow32));
    return outcome.empty() ? target.reason : outcome;
}

bool isStartupFolder(const std::wstring& folder) {
    if (!safeText(folder) || folder.size() >= MAX_PATH ||
        !Watch::localFolder(folder)) {
        return false;
    }
    for (int id : {CSIDL_STARTUP, CSIDL_COMMON_STARTUP}) {
        WCHAR known[MAX_PATH]{};
        if (SUCCEEDED(SHGetFolderPathW(nullptr, id | CSIDL_FLAG_DONT_VERIFY,
                                       nullptr, SHGFP_TYPE_CURRENT, known)) &&
            CompareStringOrdinal(folder.c_str(), -1, known, -1, TRUE) ==
                CSTR_EQUAL) {
            const DWORD attr = GetFileAttributesW(known);
            return attr != INVALID_FILE_ATTRIBUTES &&
                   (attr & FILE_ATTRIBUTE_DIRECTORY) &&
                   !(attr & FILE_ATTRIBUTE_REPARSE_POINT);
        }
    }
    return false;
}

std::wstring startupItem(const std::wstring& folder,
                         const std::wstring& name,
                         bool removed) {
    if (removed || !leaf(name) ||
        name.find_first_of(L":*?<>|") != std::wstring::npos ||
        folder.size() + name.size() + 1 >= MAX_PATH) {
        return {};
    }
    return folder + L"\\" + name;
}

struct Pidl {
    PIDLIST_ABSOLUTE item;

    ~Pidl() { CoTaskMemFree(item); }
};

std::wstring openStartup(const std::wstring& folder,
                         const std::wstring& name,
                         bool removed) {
    if (!isStartupFolder(folder)) {
        return Tr(Str::StartupMissing);
    }
    const std::wstring full = startupItem(folder, name, removed);
    if (!full.empty()) {
        DWORD attr = GetFileAttributesW(full.c_str());
        if (attr != INVALID_FILE_ATTRIBUTES &&
            !(attr &
              (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))) {
            // With cidl=0 the shell opens the parent and selects this file.
            // Never pass a startup file, including a shortcut, to ShellExecute.
            Pidl selected{ILCreateFromPathW(full.c_str())};
            if (selected.item && SUCCEEDED(SHOpenFolderAndSelectItems(
                                     selected.item, 0, nullptr, 0))) {
                return {};
            }
        }
    }
    // Fallback only to the known, validated local folder. Use the folder PIDL,
    // not a command line derived from an entry in the history.
    Pidl parent{ILCreateFromPathW(folder.c_str())};
    if (!parent.item) {
        return Tr(Str::CannotOpenStartup);
    }
    SHELLEXECUTEINFOW request{sizeof(request)};
    request.fMask = SEE_MASK_IDLIST | SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI |
                    SEE_MASK_UNICODE;
    request.lpIDList = parent.item;
    request.lpVerb = L"explore";
    request.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&request)) {
        return Tr(Str::CannotOpenStartup);
    }
    return Tr(removed ? Str::RemovedStartup : Str::CannotSelectStartup);
}
}  // namespace jump

std::wstring openLocation(Kind mode,
                          const std::wstring& path,
                          bool user,
                          bool wow32,
                          const std::wstring& key,
                          bool removed) {
    if (mode == Kind::Tasks) {
        return Tr(Str::UseTaskScheduler);
    }
    jump::Apartment com;
    if (!com.usable()) {
        return Tr(Str::ShellUnavailable);
    }
    if (mode == Kind::Startup) {
        return jump::openStartup(path, key, removed);
    }
    return jump::openKey(mode, path, user, wow32, key, removed);
}

// clang-format off
// Generated from the SVG files in icons/.
enum class Symbol {
    Task, Update, Registry, Folder, Login, Service,
    Driver, Extension, Wmi, Warning, Refresh, Bell,
    Open, Copy, Add, Change, Remove, History,
    Close, Filter,
};

struct SymbolSpan {
    int offset;
    int count;
};

constexpr SymbolSpan kSymbolSpans[] = {
    {0, 36},  // Task
    {36, 20},  // Update
    {56, 15},  // Registry
    {71, 24},  // Folder
    {95, 15},  // Login
    {110, 45},  // Service
    {155, 37},  // Driver
    {192, 37},  // Extension
    {229, 44},  // Wmi
    {273, 16},  // Warning
    {289, 16},  // Refresh
    {305, 28},  // Bell
    {333, 19},  // Open
    {352, 25},  // Copy
    {377, 17},  // Add
    {394, 13},  // Change
    {407, 15},  // Remove
    {422, 19},  // History
    {441, 4},  // Close
    {445, 19},  // Filter
};

constexpr BYTE kSymbolTypes[] = {
    0, 1, 3, 3, 3, 1, 3, 3, 3, 1, 3, 3, 3, 1, 0, 1,
    0, 1, 0, 1, 0, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    131, 0, 1, 1, 0, 3, 3, 3, 3, 3, 3, 0, 1, 1, 0, 3,
    3, 3, 3, 3, 3, 0, 1, 1, 0, 1, 1, 129, 0, 1, 1, 1,
    1, 1, 1, 0, 1, 1, 129, 0, 1, 3, 3, 3, 1, 3, 3, 3,
    1, 1, 3, 3, 3, 1, 3, 3, 3, 1, 3, 3, 131, 0, 1, 0,
    1, 3, 3, 3, 1, 3, 3, 3, 1, 0, 1, 0, 1, 1, 0, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 129, 0, 3,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 131, 0, 1, 3, 3, 3,
    1, 3, 3, 3, 1, 3, 3, 3, 1, 3, 3, 131, 0, 1, 1, 129,
    0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1,
    0, 1, 3, 3, 3, 1, 1, 1, 1, 3, 3, 3, 1, 1, 3, 3,
    3, 1, 1, 3, 3, 3, 1, 1, 3, 3, 3, 1, 1, 3, 3, 3,
    1, 1, 3, 3, 131, 0, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    3, 131, 0, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 131, 0,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 131, 0, 1, 1, 0,
    1, 0, 3, 3, 3, 1, 3, 3, 3, 1, 3, 3, 131, 0, 1, 0,
    1, 0, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 1,
    1, 0, 1, 3, 3, 3, 3, 3, 3, 1, 3, 3, 3, 3, 3, 3,
    1, 3, 3, 3, 3, 3, 131, 0, 1, 0, 3, 3, 3, 0, 1, 3,
    3, 3, 1, 3, 3, 3, 1, 3, 3, 3, 1, 0, 1, 1, 0, 1,
    0, 1, 3, 3, 3, 1, 3, 3, 3, 1, 3, 3, 131, 0, 3, 3,
    3, 1, 3, 3, 3, 1, 3, 3, 3, 0, 3, 3, 3, 3, 3, 3,
    3, 3, 3, 3, 3, 131, 0, 1, 0, 1, 0, 1, 1, 3, 3, 3,
    1, 3, 3, 3, 129, 0, 1, 0, 3, 3, 3, 3, 3, 3, 3, 3,
    3, 3, 3, 131, 0, 1, 0, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    3, 3, 3, 0, 1, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1, 3,
    3, 3, 1, 3, 3, 3, 1, 1, 1, 3, 3, 3, 1, 3, 3, 131,
};

const Gdiplus::PointF kSymbolPoints[] = {
    {8.0f, 20.0f}, {5.0f, 20.0f}, {3.7f, 20.0f}, {3.0f, 19.3f},
    {3.0f, 18.0f}, {3.0f, 6.0f}, {3.0f, 4.7f}, {3.7f, 4.0f},
    {5.0f, 4.0f}, {16.0f, 4.0f}, {17.3f, 4.0f}, {18.0f, 4.7f},
    {18.0f, 6.0f}, {18.0f, 7.5f}, {7.0f, 2.5f}, {7.0f, 5.5f},
    {14.0f, 2.5f}, {14.0f, 5.5f}, {3.0f, 9.0f}, {10.0f, 9.0f},
    {16.0f, 10.4f}, {19.09f, 10.4f}, {21.6f, 12.91f}, {21.6f, 16.0f},
    {21.6f, 19.09f}, {19.09f, 21.6f}, {16.0f, 21.6f}, {12.91f, 21.6f},
    {10.4f, 19.09f}, {10.4f, 16.0f}, {10.4f, 12.91f}, {12.91f, 10.4f},
    {16.0f, 10.4f}, {16.0f, 13.3f}, {16.0f, 16.2f}, {18.0f, 17.3f},
    {3.0f, 10.0f}, {3.9f, 5.8f}, {7.5f, 3.1f}, {11.9f, 3.1f},
    {15.5f, 3.1f}, {18.5f, 4.9f}, {20.3f, 8.1f}, {20.5f, 3.5f},
    {20.5f, 8.5f}, {15.5f, 8.5f}, {21.0f, 14.0f}, {20.1f, 18.2f},
    {16.5f, 20.9f}, {12.1f, 20.9f}, {8.5f, 20.9f}, {5.5f, 19.1f},
    {3.7f, 15.9f}, {3.5f, 20.5f}, {3.5f, 15.5f}, {8.5f, 15.5f},
    {3.0f, 9.0f}, {9.5f, 9.0f}, {9.5f, 15.0f}, {3.0f, 15.0f},
    {3.0f, 15.0f}, {3.0f, 21.0f}, {9.5f, 21.0f}, {9.5f, 15.0f},
    {16.0f, 15.0f}, {16.0f, 21.0f}, {9.5f, 21.0f}, {13.0f, 3.0f},
    {20.5f, 3.0f}, {20.5f, 10.5f}, {13.0f, 10.5f}, {2.5f, 8.0f},
    {2.5f, 6.0f}, {2.5f, 4.9f}, {3.4f, 4.0f}, {4.5f, 4.0f},
    {8.7f, 4.0f}, {9.5f, 4.0f}, {9.9f, 4.2f}, {10.5f, 4.9f},
    {12.4f, 7.0f}, {19.5f, 7.0f}, {20.6f, 7.0f}, {21.5f, 7.9f},
    {21.5f, 9.0f}, {21.5f, 18.0f}, {21.5f, 19.1f}, {20.6f, 20.0f},
    {19.5f, 20.0f}, {4.5f, 20.0f}, {3.4f, 20.0f}, {2.5f, 19.1f},
    {2.5f, 18.0f}, {3.0f, 10.0f}, {12.0f, 10.0f}, {12.0f, 3.0f},
    {18.5f, 3.0f}, {19.9f, 3.0f}, {21.0f, 4.1f}, {21.0f, 5.5f},
    {21.0f, 18.5f}, {21.0f, 19.9f}, {19.9f, 21.0f}, {18.5f, 21.0f},
    {12.0f, 21.0f}, {3.0f, 12.0f}, {15.0f, 12.0f}, {10.0f, 7.0f},
    {15.0f, 12.0f}, {10.0f, 17.0f}, {10.07f, 4.8f}, {10.49f, 2.47f},
    {13.51f, 2.47f}, {13.93f, 4.8f}, {15.73f, 5.55f}, {17.67f, 4.19f},
    {19.81f, 6.33f}, {18.45f, 8.28f}, {19.2f, 10.07f}, {21.53f, 10.49f},
    {21.53f, 13.51f}, {19.2f, 13.93f}, {18.45f, 15.73f}, {19.81f, 17.67f},
    {17.67f, 19.81f}, {15.73f, 18.45f}, {13.93f, 19.2f}, {13.51f, 21.53f},
    {10.49f, 21.53f}, {10.07f, 19.2f}, {8.28f, 18.45f}, {6.33f, 19.81f},
    {4.19f, 17.67f}, {5.55f, 15.73f}, {4.8f, 13.93f}, {2.47f, 13.51f},
    {2.47f, 10.49f}, {4.8f, 10.07f}, {5.55f, 8.27f}, {4.19f, 6.33f},
    {6.33f, 4.19f}, {8.27f, 5.55f}, {12.0f, 8.7f}, {13.82f, 8.7f},
    {15.3f, 10.18f}, {15.3f, 12.0f}, {15.3f, 13.82f}, {13.82f, 15.3f},
    {12.0f, 15.3f}, {10.18f, 15.3f}, {8.7f, 13.82f}, {8.7f, 12.0f},
    {8.7f, 10.18f}, {10.18f, 8.7f}, {12.0f, 8.7f}, {7.0f, 5.0f},
    {17.0f, 5.0f}, {18.1f, 5.0f}, {19.0f, 5.9f}, {19.0f, 7.0f},
    {19.0f, 17.0f}, {19.0f, 18.1f}, {18.1f, 19.0f}, {17.0f, 19.0f},
    {7.0f, 19.0f}, {5.9f, 19.0f}, {5.0f, 18.1f}, {5.0f, 17.0f},
    {5.0f, 7.0f}, {5.0f, 5.9f}, {5.9f, 5.0f}, {7.0f, 5.0f},
    {9.5f, 9.5f}, {14.5f, 9.5f}, {14.5f, 14.5f}, {9.5f, 14.5f},
    {9.0f, 2.0f}, {9.0f, 5.0f}, {15.0f, 2.0f}, {15.0f, 5.0f},
    {9.0f, 19.0f}, {9.0f, 22.0f}, {15.0f, 19.0f}, {15.0f, 22.0f},
    {2.0f, 9.0f}, {5.0f, 9.0f}, {2.0f, 15.0f}, {5.0f, 15.0f},
    {19.0f, 9.0f}, {22.0f, 9.0f}, {19.0f, 15.0f}, {22.0f, 15.0f},
    {8.2f, 6.0f}, {8.2f, 5.0f}, {8.2f, 1.5f}, {13.8f, 1.5f},
    {13.8f, 5.0f}, {13.8f, 6.0f}, {17.8f, 6.0f}, {17.8f, 10.0f},
    {18.8f, 10.0f}, {22.6f, 10.0f}, {22.6f, 15.5f}, {18.8f, 15.5f},
    {17.8f, 15.5f}, {17.8f, 20.0f}, {17.8f, 20.6f}, {17.4f, 21.0f},
    {16.8f, 21.0f}, {12.8f, 21.0f}, {12.8f, 19.8f}, {12.8f, 16.3f},
    {7.5f, 16.3f}, {7.5f, 19.8f}, {7.5f, 21.0f}, {4.0f, 21.0f},
    {3.4f, 21.0f}, {3.0f, 20.6f}, {3.0f, 20.0f}, {3.0f, 15.5f},
    {4.1f, 15.5f}, {7.6f, 15.5f}, {7.6f, 10.0f}, {4.1f, 10.0f},
    {3.0f, 10.0f}, {3.0f, 7.0f}, {3.0f, 6.4f}, {3.4f, 6.0f},
    {4.0f, 6.0f}, {12.0f, 2.2f}, {13.55f, 2.2f}, {14.8f, 3.45f},
    {14.8f, 5.0f}, {14.8f, 6.55f}, {13.55f, 7.8f}, {12.0f, 7.8f},
    {10.45f, 7.8f}, {9.2f, 6.55f}, {9.2f, 5.0f}, {9.2f, 3.45f},
    {10.45f, 2.2f}, {12.0f, 2.2f}, {5.0f, 15.2f}, {6.55f, 15.2f},
    {7.8f, 16.45f}, {7.8f, 18.0f}, {7.8f, 19.55f}, {6.55f, 20.8f},
    {5.0f, 20.8f}, {3.45f, 20.8f}, {2.2f, 19.55f}, {2.2f, 18.0f},
    {2.2f, 16.45f}, {3.45f, 15.2f}, {5.0f, 15.2f}, {19.0f, 15.2f},
    {20.55f, 15.2f}, {21.8f, 16.45f}, {21.8f, 18.0f}, {21.8f, 19.55f},
    {20.55f, 20.8f}, {19.0f, 20.8f}, {17.45f, 20.8f}, {16.2f, 19.55f},
    {16.2f, 18.0f}, {16.2f, 16.45f}, {17.45f, 15.2f}, {19.0f, 15.2f},
    {12.0f, 7.8f}, {12.0f, 12.5f}, {7.2f, 16.3f}, {12.0f, 12.5f},
    {16.8f, 16.3f}, {10.4f, 4.0f}, {11.1f, 2.7f}, {12.9f, 2.7f},
    {13.6f, 4.0f}, {21.5f, 18.0f}, {22.2f, 19.4f}, {21.4f, 21.0f},
    {19.8f, 21.0f}, {4.2f, 21.0f}, {2.6f, 21.0f}, {1.8f, 19.4f},
    {2.5f, 18.0f}, {12.0f, 9.0f}, {12.0f, 13.2f}, {12.0f, 17.0f},
    {12.0f, 17.1f}, {20.5f, 9.0f}, {19.2f, 5.4f}, {16.1f, 3.0f},
    {12.0f, 3.0f}, {6.9f, 3.0f}, {3.0f, 7.0f}, {3.0f, 12.0f},
    {3.0f, 17.0f}, {7.0f, 21.0f}, {12.0f, 21.0f}, {16.2f, 21.0f},
    {19.7f, 18.2f}, {20.7f, 14.5f}, {20.5f, 3.5f}, {20.5f, 9.0f},
    {15.0f, 9.0f}, {5.5f, 11.6f}, {5.5f, 10.0f}, {5.5f, 6.2f},
    {8.2f, 3.5f}, {12.0f, 3.5f}, {15.8f, 3.5f}, {18.5f, 6.2f},
    {18.5f, 10.0f}, {18.5f, 11.6f}, {18.5f, 13.8f}, {19.3f, 15.2f},
    {20.5f, 16.4f}, {21.1f, 17.0f}, {20.7f, 18.0f}, {19.8f, 18.0f},
    {4.2f, 18.0f}, {3.3f, 18.0f}, {2.9f, 17.0f}, {3.5f, 16.4f},
    {4.7f, 15.2f}, {5.5f, 13.8f}, {5.5f, 11.6f}, {12.0f, 2.0f},
    {12.0f, 3.5f}, {9.5f, 20.5f}, {10.5f, 22.1f}, {13.5f, 22.1f},
    {14.5f, 20.5f}, {10.0f, 4.0f}, {5.5f, 4.0f}, {4.1f, 4.0f},
    {3.0f, 5.1f}, {3.0f, 6.5f}, {3.0f, 18.5f}, {3.0f, 19.9f},
    {4.1f, 21.0f}, {5.5f, 21.0f}, {17.5f, 21.0f}, {18.9f, 21.0f},
    {20.0f, 19.9f}, {20.0f, 18.5f}, {20.0f, 14.0f}, {13.5f, 3.0f},
    {21.0f, 3.0f}, {21.0f, 10.5f}, {21.0f, 3.0f}, {10.0f, 14.0f},
    {8.0f, 8.0f}, {18.5f, 8.0f}, {19.9f, 8.0f}, {21.0f, 9.1f},
    {21.0f, 10.5f}, {21.0f, 18.5f}, {21.0f, 19.9f}, {19.9f, 21.0f},
    {18.5f, 21.0f}, {10.5f, 21.0f}, {9.1f, 21.0f}, {8.0f, 19.9f},
    {8.0f, 18.5f}, {4.0f, 16.0f}, {3.4f, 15.6f}, {3.0f, 15.0f},
    {3.0f, 14.0f}, {3.0f, 5.5f}, {3.0f, 4.1f}, {4.1f, 3.0f},
    {5.5f, 3.0f}, {14.0f, 3.0f}, {15.0f, 3.0f}, {15.6f, 3.4f},
    {16.0f, 4.0f}, {12.0f, 2.7f}, {17.14f, 2.7f}, {21.3f, 6.86f},
    {21.3f, 12.0f}, {21.3f, 17.14f}, {17.14f, 21.3f}, {12.0f, 21.3f},
    {6.86f, 21.3f}, {2.7f, 17.14f}, {2.7f, 12.0f}, {2.7f, 6.86f},
    {6.86f, 2.7f}, {12.0f, 2.7f}, {7.8f, 12.0f}, {16.2f, 12.0f},
    {12.0f, 7.8f}, {12.0f, 16.2f}, {3.3f, 20.7f}, {4.8f, 15.1f},
    {16.2f, 3.7f}, {17.3f, 2.6f}, {18.5f, 2.6f}, {19.6f, 3.7f},
    {20.3f, 4.4f}, {21.4f, 5.5f}, {21.4f, 6.7f}, {20.3f, 7.8f},
    {8.9f, 19.2f}, {13.9f, 6.0f}, {18.0f, 10.1f}, {12.0f, 2.7f},
    {17.14f, 2.7f}, {21.3f, 6.86f}, {21.3f, 12.0f}, {21.3f, 17.14f},
    {17.14f, 21.3f}, {12.0f, 21.3f}, {6.86f, 21.3f}, {2.7f, 17.14f},
    {2.7f, 12.0f}, {2.7f, 6.86f}, {6.86f, 2.7f}, {12.0f, 2.7f},
    {7.8f, 12.0f}, {16.2f, 12.0f}, {3.5f, 9.0f}, {4.8f, 5.4f},
    {8.0f, 3.0f}, {12.0f, 3.0f}, {17.0f, 3.0f}, {21.0f, 7.0f},
    {21.0f, 12.0f}, {21.0f, 17.0f}, {17.0f, 21.0f}, {12.0f, 21.0f},
    {7.9f, 21.0f}, {4.4f, 18.3f}, {3.3f, 14.5f}, {3.5f, 3.5f},
    {3.5f, 9.0f}, {9.0f, 9.0f}, {12.0f, 7.5f}, {12.0f, 12.0f},
    {15.5f, 14.2f}, {5.0f, 5.0f}, {19.0f, 19.0f}, {19.0f, 5.0f},
    {5.0f, 19.0f}, {3.8f, 3.5f}, {20.2f, 3.5f}, {21.3f, 3.5f},
    {21.8f, 4.8f}, {21.1f, 5.6f}, {15.1f, 12.5f}, {14.7f, 13.0f},
    {14.5f, 13.5f}, {14.5f, 14.2f}, {14.5f, 18.2f}, {9.5f, 20.7f},
    {9.5f, 14.2f}, {9.5f, 13.5f}, {9.3f, 13.0f}, {8.9f, 12.5f},
    {2.9f, 5.6f}, {2.2f, 4.8f}, {2.7f, 3.5f}, {3.8f, 3.5f},
};
// clang-format on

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

std::wstring openWmi(int) {
    WCHAR dir[MAX_PATH]{};
    const UINT n = GetSystemDirectoryW(dir, MAX_PATH);
    if (!n || n >= MAX_PATH) {
        return Tr(Str::WmiOpenFailed);
    }
    const std::wstring exe = std::wstring(dir) + L"\\wbem\\wbemtest.exe";
    STARTUPINFOW si{sizeof(si)};
    PROCESS_INFORMATION pi{};
    if (native::start(exe, L"\"" + exe + L"\"", dir, si, pi)) {
        return Tr(Str::WmiOpenFailed);
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return Tr(Str::SelectWmi);
}
std::wstring location(const Row& r) {
    auto& d = r.dest;
    if (auto i = r.dest.wmi; i >= 0) {
        return std::wstring(L"root\\subscription  ·  ") + wmi::types[i];
    }
    if (!d.valid) {
        return {};
    }
    if (d.mode == Kind::Tasks) {
        return L"\\" + d.key;
    }
    if (d.mode == Kind::Startup) {
        return d.path + L"\\" + d.key;
    }
    std::wstring key = d.path;
    if ((d.mode == Kind::Services || d.mode == Kind::Subkeys) &&
        jump::leaf(d.key)) {
        key += L"\\" + d.key;
    }
    return (d.user ? L"HKEY_CURRENT_USER\\" : L"HKEY_LOCAL_MACHINE\\") +
           jump::displayKey(key, d.user, d.wow32);
}

std::wstring viewItem(const Row& r) {
    if (int i = r.dest.wmi; i >= 0) {
        return openWmi(i);
    }
    const auto& d = r.dest;
    if (!d.valid) {
        return Tr(Str::CannotFindLocation);
    }
    if (d.mode == Kind::Tasks) {
        HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        if (FAILED(hr)) {
            return Tr(Str::TaskInitFailed);
        }

        struct Cleanup {
            ~Cleanup() { CoUninitialize(); }
        } cleanup;

        if (r.actionId == 2) {
            taskOpen::Tool tool;
            if (!tool.init()) {
                return Tr(Str::TaskToolMissing);
            }
            return tool.openNormally(true);
        }
        return openTask(d.key);
    }
    return openLocation(d.mode, d.path, d.user, d.wow32, d.key,
                        r.actionId == 2);
}

// A shell request or UAC dialog must not block the change listener.
// Retain the module, never the Output object, across an asynchronous call.
struct OpenJob {
    Row item;
    HMODULE module = nullptr;
    std::atomic_bool done{false};
    std::wstring result;

    static DWORD WINAPI run(void* raw) {
        HMODULE hold = nullptr;
        {
            std::unique_ptr<std::shared_ptr<OpenJob>> ref(
                static_cast<std::shared_ptr<OpenJob>*>(raw));
            auto& j = **ref;
            hold = j.module;
            try {
                j.result = viewItem(j.item);
            } catch (...) {
                j.result = Tr(Str::OpenFailed);
            }
            j.done.store(true);
        }
        if (hold) {
            FreeLibraryAndExitThread(hold, 0);
        }
        return 0;
    }

    static std::shared_ptr<OpenJob> start(const Row& r) {
        auto j = std::make_shared<OpenJob>();
        j->item = r;
        auto data = std::make_unique<std::shared_ptr<OpenJob>>(j);
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                                reinterpret_cast<PCWSTR>(&run), &j->module)) {
            return {};
        }
        auto raw = data.release();
        HANDLE t = CreateThread(nullptr, 0, &run, raw, 0, nullptr);
        if (!t) {
            delete raw;
            if (j->module) {
                FreeLibrary(j->module);
            }
            return {};
        }
        CloseHandle(t);
        return j;
    }
};

bool copyLocation(HWND owner, const std::wstring& value) {
    if (value.empty() || !OpenClipboard(owner)) {
        return false;
    }
    const size_t bytes = (value.size() + 1) * sizeof(wchar_t);
    auto h = GlobalAlloc(GMEM_MOVEABLE, bytes);
    auto p = h ? GlobalLock(h) : nullptr;
    bool ok = false;
    if (p) {
        memcpy(p, value.c_str(), bytes);
        GlobalUnlock(h);
        ok = EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, h);
    }
    if (!ok && h) {
        GlobalFree(h);
    }
    CloseClipboard();
    return ok;
}

struct Prefs {
    bool tray = true, show = true;
    std::wstring font = L"Segoe UI", numberFont = L"Segoe UI";
};

constexpr wchar_t kWindowClass[] = L"StartupChangeMonitor";
constexpr UINT kTrayMessage = WM_APP + 70;
constexpr UINT kSettingsChanged = WM_APP + 76;
constexpr COLORREF base = RGB(16, 19, 19), ink = RGB(243, 238, 238),
                   muted = RGB(196, 186, 189), pink = RGB(240, 118, 171),
                   red = RGB(255, 152, 133);

std::wstring counts(unsigned n, unsigned c, unsigned d) {
    return Format(Str::Counts,
                  {std::to_wstring(n), std::to_wstring(c), std::to_wstring(d)});
}
Prefs loadSettings() {
    auto font = [](PCWSTR name) {
        PCWSTR value = Wh_GetStringSetting(name);
        std::wstring result = value;
        Wh_FreeStringSetting(value);
        if (!result.empty()) {
            return result;
        }
        return std::wstring(g_japanese ? L"Yu Gothic UI" : L"Segoe UI");
    };
    Prefs prefs;
    prefs.tray = Wh_GetIntSetting(L"trayIcon");
    prefs.show = Wh_GetIntSetting(L"showNames");
    prefs.font = font(L"font");
    prefs.numberFont = font(L"numberFont");
    return prefs;
}
void countPartial(List& list) {
    auto& stats = list.stats;
    stats.partial = stats.wmiLimited;
    for (auto& w : list.rows) {
        stats.partial += w->partial;
    }
}

struct Output {
    enum Timer : UINT_PTR {
        RemoveIconTimer = 1,
        SkinRequestTimer,
        SkinRetryTimer,
        IconRetryTimer,
        StopTimer,
        ThrottleTimer,
        LaunchTimer
    };
    Wmi reader;
    std::wstring lastRead;
    bool pending = false;
    bool throttled = false;

    void beginWmi() {
        pending = reader.start(notice);
        stats.wmiLimited = reader.limited();
    }

    void refreshWmi() {
        for (auto& w : list.rows) {
            w->refresh();
        }
        throttled = false;
        if (reader.request()) {
            pending = true;
        } else if (!pending && reader.job) {
            throttled = SetTimer(notice, ThrottleTimer, 1800, nullptr) != 0;
        }
        if (hot == Rescan) {
            hover(Rescan, true);
        }
        InvalidateRect(notice, nullptr, FALSE);
    }

    void finishWmi() {
        auto n = stats.adds, c = stats.changed, d = stats.removed,
             old = stats.partial;
        stats.scope.clear();
        stats.example.clear();
        if (!reader.consume(stats)) {
            return;
        }
        pending = false;
        throttled = false;
        SYSTEMTIME time{};
        GetLocalTime(&time);
        WCHAR stamp[16]{};
        swprintf_s(stamp, L"%02u:%02u:%02u", unsigned(time.wHour),
                   unsigned(time.wMinute), unsigned(time.wSecond));
        lastRead = stamp;
        stats.wmiLimited = reader.limited();
        countPartial(list);

        if (hot == Rescan || hot == Warn) {
            hover(hot, true);
        }
        if (n != stats.adds || c != stats.changed || d != stats.removed ||
            old != stats.partial) {
            publish(stats.adds - n, stats.changed - c, stats.removed - d);
        } else {
            InvalidateRect(notice, nullptr, FALSE);
        }
    }

    Prefs pref;
    List& list;
    Stats& stats;
    HWND notice = nullptr;
    HINSTANCE instance = nullptr;
    HANDLE quitEvent = nullptr;
    std::function<void()> poll;  // continues the monitoring in a modal loop
    int wheel = 0;
    unsigned attempts = 0;
    bool installed = false, registered = false, modern = false;
    bool includeMuted = false, menuOpen = false;
    unsigned first = 0;
    UINT created = RegisterWindowMessageW(L"TaskbarCreated");
    ULONGLONG lastTest = 0;
    Output(List& l, Prefs p) : pref(p), list(l), stats(l.stats) {}

    Output(const Output&) = delete;

    int px(int v) const { return MulDiv(v, GetDpiForWindow(notice), 96); }

    unsigned page() {
        RECT r{};
        GetClientRect(notice, &r);
        return unsigned(
            std::max<LONG>(1, (r.bottom - top() - foot()) / rowHeight()));
    }

    void scroll(int pos, bool keep = false) {
        auto n = int(stats.history(includeMuted).size());
        int end = std::max<int>(0, n - int(page()));
        if (!keep || pos > end || (hot >= 0 && hot % copyOffset >= n) ||
            (down >= 0 && down % copyOffset >= n)) {
            resetHit();
        }
        first = unsigned(std::clamp(pos, 0, end));
        SCROLLINFO si{sizeof(si), SIF_RANGE | SIF_PAGE | SIF_POS,
                      0,          std::max<int>(0, n - 1),
                      page(),     (int)first};
        SetScrollInfo(notice, SB_VERT, &si, TRUE);
        InvalidateRect(notice, nullptr, FALSE);
    }

    // Layout, hover and activation share DPI-rounded bounds.
    ULONG_PTR gdip = 0;
    HWND tips = nullptr;
    std::wstring tipText;
    std::shared_ptr<OpenJob> opening;
    std::wstring status, route;
    bool showingLaunch = false;

    enum Hit : int {
        None = -1,
        Warn = -2,
        Rescan = -3,
        Notify = -4,
        InfoCopy = -5,
        Dismiss = -6,
        Added = -7,
        Changed = -8,
        Removed = -9,
        Info = -10,
        FilterButton = -11
    };

    int hot = None, down = None;
    bool rightDown = false;
    static constexpr int copyOffset = 1000;

    int top() const { return px(62); }

    int rowHeight() const { return px(50); }

    int foot() const {
        return status.empty() ? px(10) : px(route.empty() ? 47 : 68);
    }

    bool limited() const { return stats.partial || stats.excluded; }

    bool clickable(int hit) const {
        return hit >= 0 || hit == FilterButton ||
               (hit <= Warn && hit >= Dismiss);
    }

    int hitAt(int x, int y) {
        RECT b{};
        GetClientRect(notice, &b);
        if (x < 0 || x >= b.right || y < 0 || y >= b.bottom) {
            return None;
        }
        if (y >= px(9) && y < px(52)) {
            if (x >= b.right - px(53) && x < b.right - px(11)) {
                return Notify;
            }
            if (x >= b.right - px(96) && x < b.right - px(54)) {
                return Rescan;
            }
            if (x >= b.right - px(182) && x < b.right - px(140)) {
                return FilterButton;
            }
            if (limited() && x >= b.right - px(139) && x < b.right - px(97)) {
                return Warn;
            }
            if (x >= px(12) && x < px(261)) {
                return Added - std::min(2, (x - px(12)) / px(83));
            }
        }
        if (y >= b.bottom - foot() && !status.empty()) {
            if (x >= b.right - px(51)) {
                return Dismiss;
            }
            if (!route.empty() && x >= b.right - px(90)) {
                return InfoCopy;
            }
            return Info;
        }
        if (y < top() || y >= b.bottom - foot() || x < px(10) ||
            x >= b.right - px(10)) {
            return None;
        }
        unsigned n = (y - top()) / rowHeight();
        if (n >= page() || first + n >= stats.history(includeMuted).size()) {
            return None;
        }
        return int(first + n) +
               (x >= b.right - px(90) && x < b.right - px(51) ? copyOffset : 0);
    }

    std::wstring warning() {
        std::wstring msg;
        auto add = [&](const std::wstring& line) {
            if (!msg.empty()) {
                msg += L"\n";
            }
            msg += line;
        };
        for (auto& w : list.rows) {
            if (!w->partial) {
                continue;
            }
            if (w->hidden.empty()) {
                add(w->sourceLabel + kGap +
                    Tr(w->accessDenied ? Str::AccessDenied
                                       : Str::RecheckPending));
            }
            for (auto& sub : w->hidden) {
                if (msg.size() > 600) {
                    add(L"…");
                    break;
                }
                const bool task = w->mode == Kind::Tasks;
                add(w->sourceLabel + kGap +
                    Tr(task ? Str::AccessDenied : Str::Unreadable) +
                    (task ? L"\n\\" : L"\n") + shortName(sub, 240));
            }
            if (msg.size() > 600) {
                break;
            }
        }
        if (stats.wmiLimited) {
            add(Format(Str::WmiUnreadable,
                       {std::to_wstring(stats.wmiLimited)}));
        }
        if (stats.excluded) {
            add(Format(Str::NotStarted, {std::to_wstring(stats.excluded)}));
        }
        return msg;
    }

    std::wstring wmiHint() {
        std::wstring state;
        if (!reader.job) {
            state = Tr(Str::Stopped);
        } else if (pending) {
            state = Tr(Str::Checking);
        } else {
            state = throttled ? std::wstring(Tr(Str::CheckPending)) : lastRead;
            state += std::wstring(L"\n") + Tr(reader.job->subscribed.load()
                                                  ? Str::ReceivingEvents
                                                  : Str::FiveMinutes);
        }
        for (const auto& w : list.rows) {
            if (w->reader) {
                state += std::wstring(L"\n") + Tr(Str::TasksPeriodic);
            }
        }
        return std::wstring(Tr(Str::WmiRecheck)) + L"\n" + state;
    }

    std::wstring hint(int hit) {
        const auto& rules = stats.filter.rules;
        switch (hit) {
            case FilterButton:
                if (rules.failed) {
                    return Tr(Str::FilterLoadError);
                }
                return Format(Str::FilterCount,
                              {std::to_wstring(rules.persistent.size() +
                                               rules.temporary.size())}) +
                       L"\n" + Tr(Str::FilterHelp);
            case Warn:
                return std::wstring(Tr(Str::Unmonitored)) + L"\n" + warning();
            case Rescan:
                return wmiHint();
            case Notify:
                return Tr(Str::TestNotice);
            case Added:
                return Tr(Str::Added);
            case Changed:
                return Tr(Str::Changed);
            case Removed:
                return Tr(Str::Removed);
            case InfoCopy:
                return Tr(Str::CopyLocation);
            case Dismiss:
                return Tr(Str::Dismiss);
            case Info:
                return status +
                       (route.empty() ? L"" : L"\n" + shortName(route, 500));
        }
        auto log = stats.history(includeMuted);
        if (hit < 0 || size_t(hit % copyOffset) >= log.size()) {
            return {};
        }
        auto& r = log[hit % copyOffset];
        auto target = shortName(location(r), 480);
        if (hit >= copyOffset) {
            return std::wstring(Tr(Str::CopyLocation)) + L"\n" + target;
        }
        const std::wstring gap = kGap;
        std::wstring message = r.action + gap + r.source + gap + r.time + L"\n";
        if (r.group == Tasks) {
            message += target;
            if (r.actionId == 1) {
                message += std::wstring(L"\n") + Tr(Str::TaskChangeHint);
            }
        } else if (r.dest.wmi >= 0) {
            message += std::wstring(Tr(Str::OpenWmiList)) + L"\n" + target;
        } else if (r.dest.mode == Kind::Startup) {
            message += std::wstring(Tr(Str::FileExplorer)) + L"\n" + target;
        } else {
            message += std::wstring(Tr(Str::RegistryEditor)) + L"\n" + target;
            if (r.dest.mode == Kind::Values || r.dest.mode == Kind::Approval) {
                message += L"\n" + shortName(r.dest.key, 160);
            }
        }
        if (r.quiet) {
            message += std::wstring(L"\n") + Tr(Str::HiddenItem);
        }
        return message;
    }

    // A plain window instead of a tooltip control, for the same colors as the
    // history in every theme.
    bool toolReady = false, tipVisible = false, tipRegistered = false;
    static constexpr UINT_PTR hintTimer = 8;
    static constexpr PCWSTR tipClass = L"StartupChangeMonitor.Hint";
    HFONT hintFont = nullptr;
    std::vector<std::wstring> hintLines;
    int lineHeight = 0, padX = 0, padY = 0;
    static constexpr COLORREF tipGround = RGB(24, 23, 26),
                              tipInk = RGB(246, 241, 243);

    void renderHint(HWND h, HDC out) {
        RECT b{};
        GetClientRect(h, &b);
        if (b.right <= 0 || b.bottom <= 0 || !out) {
            return;
        }
        auto mem = CreateCompatibleDC(out);
        auto bitmap = CreateCompatibleBitmap(out, b.right, b.bottom);
        HDC dc = mem && bitmap ? mem : out;
        auto original = dc == mem ? SelectObject(dc, bitmap) : nullptr;
        auto saved = SaveDC(dc);
        SetDCBrushColor(dc, tipGround);
        FillRect(dc, &b, (HBRUSH)GetStockObject(DC_BRUSH));
        SetBkMode(dc, OPAQUE);
        SetBkColor(dc, tipGround);
        SetTextColor(dc, tipInk);
        auto old =
            SelectObject(dc, hintFont ? HGDIOBJ(hintFont)
                                      : GetStockObject(DEFAULT_GUI_FONT));
        int y = padY;
        for (auto& line : hintLines) {
            RECT at{padX, y, b.right - padX, y + lineHeight};
            DrawTextW(
                dc, line.c_str(), int(line.size()), &at,
                DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
            y += lineHeight;
        }
        SelectObject(dc, old);
        if (saved) {
            RestoreDC(dc, saved);
        }
        if (dc == mem) {
            BitBlt(out, 0, 0, b.right, b.bottom, mem, 0, 0, SRCCOPY);
            SelectObject(mem, original);
        }
        if (bitmap) {
            DeleteObject(bitmap);
        }
        if (mem) {
            DeleteDC(mem);
        }
    }

    static LRESULT CALLBACK tipProc(HWND h, UINT msg, WPARAM w, LPARAM l) {
        if (msg == WM_NCCREATE) {
            SetWindowLongPtrW(h, GWLP_USERDATA,
                              (LONG_PTR)((CREATESTRUCTW*)l)->lpCreateParams);
        }
        auto p = reinterpret_cast<Output*>(GetWindowLongPtrW(h, GWLP_USERDATA));
        if (p) {
            switch (msg) {
                case WM_MOUSEACTIVATE:
                    return MA_NOACTIVATE;
                case WM_NCHITTEST:
                    return HTTRANSPARENT;
                case WM_ERASEBKGND:
                    return 1;
                case WM_PRINTCLIENT:
                    p->renderHint(h, (HDC)w);
                    return 0;
                case WM_PAINT: {
                    PAINTSTRUCT ps{};
                    auto dc = BeginPaint(h, &ps);
                    p->renderHint(h, dc);
                    EndPaint(h, &ps);
                    return 0;
                }
                case WM_CLOSE:
                    p->hideTip();
                    return 0;
                case WM_NCDESTROY:
                    if (p->tips == h) {
                        p->tips = nullptr;
                        p->toolReady = p->tipVisible = false;
                    }
                    SetWindowLongPtrW(h, GWLP_USERDATA, 0);
                    break;
            }
        }
        return DefWindowProcW(h, msg, w, l);
    }

    void initStyle() {
        Gdiplus::GdiplusStartupInput input;
        if (Gdiplus::GdiplusStartup(&gdip, &input, nullptr) != Gdiplus::Ok) {
            gdip = 0;
        }
        WNDCLASSW wc{};
        wc.lpfnWndProc = tipProc;
        wc.hInstance = instance;
        wc.lpszClassName = tipClass;
        wc.style = CS_HREDRAW | CS_VREDRAW;
        tipRegistered = RegisterClassW(&wc) != 0;
        if (tipRegistered) {
            tips = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
                                   tipClass, nullptr, WS_POPUP, 0, 0, 0, 0,
                                   notice, nullptr, instance, this);
        }
        toolReady = tips != nullptr;
    }

    void hideTip() {
        KillTimer(notice, hintTimer);
        if (toolReady && tipVisible) {
            ShowWindow(tips, SW_HIDE);
            tipVisible = false;
        }
    }

    void closeTip() {
        hideTip();
        toolReady = false;
        if (tips) {
            DestroyWindow(tips);
            tips = nullptr;
        }
        if (hintFont) {
            DeleteObject(hintFont);
            hintFont = nullptr;
        }
        if (tipRegistered) {
            UnregisterClassW(tipClass, instance);
            tipRegistered = false;
        }
    }

    SIZE measureHint(int width, int height) {
        padX = px(13);
        padY = px(9);
        int maxWidth = std::max(1, std::min(px(520), width - 2 * padX));
        if (hintFont) {
            DeleteObject(hintFont);
        }
        hintFont = CreateFontW(-px(14), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                               DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0,
                               pref.font.c_str());
        HDC dc = GetDC(notice);
        if (!dc) {
            return {};
        }
        auto prev =
            SelectObject(dc, hintFont ? HGDIOBJ(hintFont)
                                      : GetStockObject(DEFAULT_GUI_FONT));

        struct Guard {
            HWND h;
            HDC dc;
            HGDIOBJ prev;

            ~Guard() {
                SelectObject(dc, prev);
                ReleaseDC(h, dc);
            }
        } guard{notice, dc, prev};

        TEXTMETRICW tm{};
        GetTextMetricsW(dc, &tm);
        lineHeight = std::max<int>(tm.tmHeight + px(3), px(21));
        auto limit = std::max(1, (height - 2 * padY) / lineHeight);
        hintLines.clear();
        int widest = 0;
        for (size_t pos = 0; pos < tipText.size();) {
            if (int(hintLines.size()) >= limit) {
                hintLines.back() += L"…";
                widest = maxWidth;
                break;
            }
            size_t end = tipText.find(L'\n', pos);
            if (end == std::wstring::npos) {
                end = tipText.size();
            }
            if (pos == end) {
                ++pos;
                continue;
            }
            SIZE size{};
            int fit = 0;
            if (!GetTextExtentExPointW(dc, tipText.data() + pos, int(end - pos),
                                       maxWidth, &fit, nullptr, &size)) {
                return {};
            }
            if (fit && IS_HIGH_SURROGATE(tipText[pos + fit - 1])) {
                --fit;
            }
            if (fit <= 0) {
                fit = IS_HIGH_SURROGATE(tipText[pos]) && pos + 1 < end ? 2 : 1;
            }
            if (!GetTextExtentPoint32W(dc, tipText.data() + pos, fit, &size)) {
                return {};
            }
            hintLines.emplace_back(tipText.substr(pos, fit));
            pos += fit;
            widest = std::max<int>(widest, size.cx);
        }
        return {std::min(maxWidth, widest + px(3)) + 2 * padX,
                int(hintLines.size()) * lineHeight + 2 * padY};
    }

    void showTip() {
        if (!toolReady || hot == None || tipText.empty() ||
            !IsWindowVisible(notice) || down != None || menuOpen) {
            return;
        }
        POINT at{};
        if (!GetCursorPos(&at) || WindowFromPoint(at) != notice) {
            return;
        }
        POINT client = at;
        if (!ScreenToClient(notice, &client) ||
            hitAt(client.x, client.y) != hot) {
            return;
        }
        MONITORINFO mon{sizeof(mon)};
        if (!GetMonitorInfoW(MonitorFromPoint(at, MONITOR_DEFAULTTONEAREST),
                             &mon)) {
            return;
        }
        auto& r = mon.rcWork;
        int above = at.y - px(12) - r.top, below = r.bottom - at.y - px(22);
        auto size = measureHint(r.right - r.left, std::max(above, below));
        if (size.cx <= 0 || size.cy <= 0) {
            return;
        }
        int x = std::clamp<int>(at.x + px(12), r.left,
                                std::max<LONG>(r.left, r.right - size.cx));
        int y = below >= size.cy
                    ? at.y + px(22)
                    : std::max<int>(r.top, at.y - px(12) - size.cy);
        if (SetWindowPos(tips, HWND_TOP, x, y, size.cx, size.cy,
                         SWP_NOACTIVATE | SWP_SHOWWINDOW | SWP_NOOWNERZORDER)) {
            tipVisible = true;
            RedrawWindow(tips, nullptr, nullptr,
                         RDW_INVALIDATE | RDW_UPDATENOW);
        }
    }

    void hover(int hit, bool force = false) {
        if (!force && hot == hit) {
            return;
        }
        bool keep = tipVisible && hot == hit;
        hideTip();
        hot = hit;
        tipText = hint(hit);
        if (toolReady && !tipText.empty() && down == None &&
            IsWindowVisible(notice)) {
            if (keep) {
                showTip();
            } else {
                SetTimer(notice, hintTimer, 220, nullptr);
            }
        }
        InvalidateRect(notice, nullptr, FALSE);
    }

    void resetHit() {
        bool ours = down != None;
        down = None;
        if (ours && GetCapture() == notice) {
            ReleaseCapture();
        }
        hover(None);
    }

    void info(std::wstring line = {}, std::wstring path = {}) {
        showingLaunch = false;
        status = std::move(line);
        route = std::move(path);
        scroll(first);
    }

    void complete() {
        if (opening && !opening->done.load()) {
            return;
        }
        KillTimer(notice, LaunchTimer);
        if (!opening) {
            return;
        }
        auto j = std::move(opening);
        if (!showingLaunch) {
            return;
        }
        if (j->result.empty()) {
            info();
        } else {
            info(j->result, location(j->item));
        }
    }

    void refreshRules() {
        stats.filter.apply(stats.latest);
        stats.trim();
        first = 0;
        info();
        if (pref.tray || installed) {
            icon();
        }
    }

    void changeRule(const std::wstring& id) {
        if (!stats.filter.rules.toggle(id)) {
            info(Tr(Str::CannotSave), filterFile::path);
            return;
        }
        refreshRules();
    }

    // The identities are copied before opening a native menu. No lookup by
    // displayed name, list index or mutable pointer on return.
    void filterMenu(int hit) {
        if (menuOpen) {
            return;
        }
        auto log = stats.history(includeMuted);
        auto& rules = stats.filter.rules;
        std::wstring picked, label;
        if (hit >= 0) {
            auto pos = size_t(hit % copyOffset);
            if (pos >= log.size()) {
                return;
            }
            auto& r = log[pos];
            picked = rules.identity(r);
            if (picked.empty()) {
                info(Tr(Str::CannotFilter));
                return;
            }
            label = Format(r.quiet ? Str::ShowItem : Str::HideItem, {r.action});
            if (rules.session(picked)) {
                label += Tr(Str::SessionOnly);
            }
        }
        std::vector<std::wstring> entries;

        struct Menu {
            HMENU h = CreatePopupMenu();

            ~Menu() {
                if (h) {
                    DestroyMenu(h);
                }
            }
        } menu;

        if (!menu.h) {
            return;
        }
        auto h = menu.h;
        if (hit >= 0) {
            AppendMenuW(h, MF_STRING, 1, label.c_str());
        } else {
            AppendMenuW(h, MF_STRING | (includeMuted ? MF_CHECKED : 0), 2,
                        Tr(Str::ShowHidden));
            auto add = [&](const RuleSet& items) {
                for (const auto& key : items) {
                    if (entries.empty()) {
                        AppendMenuW(h, MF_SEPARATOR, 0, nullptr);
                    }
                    entries.push_back(key);
                    std::wstring name = key;
                    for (unsigned action = 0; action < 3; ++action) {
                        const std::wstring prefix =
                            std::wstring(matching::kActionKeys[action]) + L"\t";
                        if (name.starts_with(prefix)) {
                            name.replace(
                                0, prefix.size(),
                                std::wstring(ActionName(action)) + L"\t");
                        }
                    }
                    for (size_t i = 0;
                         (i = name.find(L'\t', i)) != std::wstring::npos;) {
                        name.replace(i, 1, kGap);
                    }
                    name = shortName(name, 200);
                    for (size_t i = 0;
                         (i = name.find(L'&', i)) != std::wstring::npos;
                         i += 2) {
                        name.insert(i, L"&");
                    }
                    AppendMenuW(h, MF_STRING, 10 + entries.size(),
                                Format(Str::RemoveFilter, {name}).c_str());
                }
            };
            add(rules.persistent);
            add(rules.temporary);
            AppendMenuW(h, MF_SEPARATOR, 0, nullptr);
            AppendMenuW(h, MF_STRING, 3, Tr(Str::ReloadFilters));
        }
        POINT pt{};
        GetCursorPos(&pt);
        if (hit < 0) {
            RECT b{};
            GetClientRect(notice, &b);
            pt = {b.right - px(161), px(54)};
            ClientToScreen(notice, &pt);
        }
        resetHit();
        menuOpen = true;
        if (quitEvent) {
            SetTimer(notice, StopTimer, 250, nullptr);
        }
        auto id =
            TrackPopupMenuEx(h,
                             TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_WORKAREA |
                                 (hit < 0 ? TPM_RIGHTALIGN : TPM_LEFTALIGN),
                             pt.x, pt.y, notice, nullptr);
        if (quitEvent) {
            KillTimer(notice, StopTimer);
        }
        menuOpen = false;
        if (!id || !IsWindowVisible(notice) ||
            (quitEvent && WaitForSingleObject(quitEvent, 0) == WAIT_OBJECT_0)) {
            return;
        }
        if (id == 1 && !picked.empty()) {
            changeRule(picked);
        } else if (id == 2) {
            includeMuted = !includeMuted;
            scroll(0);
        } else if (id == 3) {
            if (rules.load()) {
                refreshRules();
            } else {
                info(Tr(Str::CannotLoadFilters), filterFile::path);
            }
        } else if (id > 10 && size_t(id - 11) < entries.size()) {
            changeRule(entries[id - 11]);
        }
    }

    void activate(int hit) {
        hideTip();
        if (hit == FilterButton) {
            filterMenu(hit);
            return;
        }
        if (hit == Warn) {
            info(Tr(Str::Unmonitored), warning());
            return;
        }
        if (hit == Dismiss) {
            info();
            return;
        }
        if (hit == Rescan) {
            refreshWmi();
            return;
        }
        if (hit == Notify) {
            test();
            return;
        }
        if (hit == InfoCopy) {
            if (!copyLocation(notice, route)) {
                info(Tr(Str::CannotCopy), route);
            } else {
                info(Tr(Str::Copied), route);
            }
            return;
        }
        auto log = stats.history(includeMuted);
        if (hit < 0 || size_t(hit % copyOffset) >= log.size()) {
            return;
        }
        const auto& r = log[hit % copyOffset];
        if (hit >= copyOffset) {
            auto path = location(r);
            if (!copyLocation(notice, path)) {
                info(Tr(Str::CannotCopy), path);
            } else {
                info(Tr(Str::Copied), path);
            }
            return;
        }
        if (opening) {
            return;
        }
        if (!SetTimer(notice, LaunchTimer, 125, nullptr)) {
            info(Tr(Str::CannotStart));
            return;
        }
        opening = OpenJob::start(r);
        if (!opening) {
            KillTimer(notice, LaunchTimer);
            info(Tr(Str::CannotStart));
            return;
        }
        info(r.source, location(r));
        showingLaunch = true;
    }

    Symbol sourceIcon(const Row& r) const {
        if (r.group == Tasks) {
            return r.taskArea == kWindowsUpdate ? Symbol::Update : Symbol::Task;
        }
        if (r.group == Drivers) {
            return Symbol::Driver;
        }
        if (r.group == Services) {
            return Symbol::Service;
        }
        if (r.dest.wmi >= 0) {
            return Symbol::Wmi;
        }
        if (r.group == Extensions) {
            return Symbol::Extension;
        }
        if (r.dest.mode == Kind::Startup) {
            return Symbol::Folder;
        }
        if (r.dest.mode == Kind::Approval) {
            return Symbol::Login;
        }
        return Symbol::Registry;
    }

    void render(HDC dc, RECT b) {
        auto fill = [&](int x, int y, int width, int height, COLORREF c) {
            RECT r{x, y, x + width, y + height};
            SetDCBrushColor(dc, c);
            FillRect(dc, &r, (HBRUSH)GetStockObject(DC_BRUSH));
        };
        fill(0, 0, b.right, b.bottom, base);
        auto font = [&](int size, int weight, PCWSTR name) {
            return CreateFontW(-px(size), 0, 0, 0, weight, FALSE, FALSE, FALSE,
                               DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0,
                               name);
        };
        HFONT regular = font(15, 400, pref.font.c_str()),
              numbers = font(24, 400, pref.numberFont.c_str()),
              time = font(15, 400, pref.numberFont.c_str()),
              fineFont = font(13, 400, pref.font.c_str());
        auto old = SelectObject(dc, regular);
        SetBkMode(dc, TRANSPARENT);
        auto label = [&](const std::wstring& s, HFONT f, int x, int cy,
                         int right, int h, COLORREF c, UINT align = DT_LEFT) {
            RECT rc{x, cy - h / 2, right, cy - h / 2 + h};
            SelectObject(dc, f);
            SetTextColor(dc, c);
            if (rc.right > rc.left) {
                DrawTextW(dc, s.c_str(), -1, &rc,
                          align | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX |
                              DT_END_ELLIPSIS);
            }
        };
        auto sym = [&](Symbol id, int x, int cy, int size, COLORREF c) {
            if (gdip) {
                drawSymbol(dc, id, x - px(size) / 2, cy - px(size) / 2,
                           px(size), c);
            }
        };
        constexpr COLORREF colors[] = {pink, ink, RGB(255, 127, 127)};
        constexpr Symbol symbols[] = {Symbol::Add, Symbol::Change,
                                      Symbol::Remove};
        auto log = stats.history(includeMuted);
        unsigned totals[] = {includeMuted ? stats.adds : stats.added(),
                             includeMuted ? stats.changed : stats.edited(),
                             includeMuted ? stats.removed : stats.deleted()};
        int cy = px(31), right = b.right;
        for (int k = 0; k < 3; k++) {
            auto x = px(31) + px(83) * k;
            sym(symbols[k], x, cy, 20, colors[k]);
            auto value = std::to_wstring(totals[k]);
            label(value, value.size() > 4 ? time : numbers, x + px(18), cy,
                  x + px(64), px(34), hot == Added - k ? pink : colors[k]);
        }
        auto& rules = stats.filter.rules;
        bool active = !rules.persistent.empty() || !rules.temporary.empty();
        sym(Symbol::Filter, right - px(161), cy, 20,
            rules.failed              ? red
            : hot == FilterButton     ? ink
            : active && !includeMuted ? pink
                                      : muted);
        if (limited()) {
            sym(Symbol::Warning, right - px(118), cy, 20,
                hot == Warn ? ink : red);
        }
        sym(Symbol::Refresh, right - px(75), cy, 20,
            hot == Rescan || pending ? pink : muted);
        sym(Symbol::Bell, right - px(32), cy, 20, hot == Notify ? pink : muted);
        int rule = std::max(1, px(1));
        fill(px(21), top() - rule, right - px(42), rule, RGB(75, 59, 67));
        fill(px(21), top() - rule, px(50), rule, pink);
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < px(10); j++) {
                fill(right - px(42) + i * px(8) - j / 2, top() - px(6) + j,
                     px(2), 1, i == 2 ? red : pink);
            }
        }
        if (log.empty()) {
            sym(Symbol::History, right / 2,
                (top() + b.bottom - foot()) / 2 - px(16), 32, muted);
            label(Tr(stats.latest.empty() ? Str::NoChanges
                                          : Str::NoVisibleChanges),
                  regular, 0, (top() + b.bottom - foot()) / 2 + px(18), right,
                  px(28), muted, DT_CENTER);
        }
        SYSTEMTIME st{};
        GetLocalTime(&st);
        WCHAR today[16]{};
        swprintf_s(today, L"%02u/%02u", unsigned(st.wMonth), unsigned(st.wDay));
        for (unsigned i = first; i < log.size() && i < first + page(); ++i) {
            auto& r = log[i];
            auto y = top() + int(i - first) * rowHeight();
            cy = y + rowHeight() / 2;
            bool selected = hot >= 0 && unsigned(hot % copyOffset) == i;
            if (selected) {
                fill(px(10), y, right - px(20), rowHeight(), RGB(42, 34, 40));
            }
            if (i != first && !selected) {
                fill(px(82), y, right - px(106), rule, RGB(42, 40, 43));
            }
            sym(symbols[r.actionId], px(30), cy, 16, colors[r.actionId]);
            sym(sourceIcon(r), px(61), cy, 22,
                selected  ? pink
                : r.quiet ? muted
                          : ink);
            label(r.name, regular, px(85), cy, right - px(196), px(32),
                  r.quiet ? muted : ink);
            if (r.quiet && !selected) {
                sym(Symbol::Filter, right - px(70), cy, 15, pink);
            }
            std::wstring when = r.time.starts_with(today)
                                    ? r.time.substr(7)
                                    : r.time.substr(0, 12);
            label(when, time, right - px(194), cy, right - px(97), px(31),
                  selected ? ink : muted, DT_RIGHT);
            if (selected) {
                sym(Symbol::Copy, right - px(70), cy, 18,
                    hot >= copyOffset ? pink : muted);
            }
            sym(Symbol::Open, right - px(32), cy, 17,
                selected && hot < copyOffset ? pink : RGB(154, 143, 149));
        }
        if (!status.empty()) {
            int y = b.bottom - foot();
            cy = y + foot() / 2;
            fill(0, y, right, foot(), RGB(37, 31, 36));
            label(status, fineFont, px(21), route.empty() ? cy : y + px(20),
                  right - px(94), px(24), pink);
            if (!route.empty()) {
                auto line = shortName(route, 500);
                label(line, fineFont, px(21), y + px(45), right - px(94),
                      px(23), ink);
                sym(Symbol::Copy, right - px(70), cy, 18,
                    hot == InfoCopy ? pink : ink);
            }
            sym(Symbol::Close, right - px(32), cy, 18,
                hot == Dismiss ? pink : muted);
        }
        SelectObject(dc, old);
        for (auto f : {regular, numbers, time, fineFont}) {
            DeleteObject(f);
        }
    }

    void paint() {
        PAINTSTRUCT ps{};
        auto out = BeginPaint(notice, &ps);
        RECT b{};
        GetClientRect(notice, &b);
        auto dc = CreateCompatibleDC(out);
        auto bitmap = CreateCompatibleBitmap(out, b.right, b.bottom);
        if (dc && bitmap) {
            auto old = SelectObject(dc, bitmap);
            render(dc, b);
            BitBlt(out, 0, 0, b.right, b.bottom, dc, 0, 0, SRCCOPY);
            SelectObject(dc, old);
        } else {
            render(out, b);
        }
        if (bitmap) {
            DeleteObject(bitmap);
        }
        if (dc) {
            DeleteDC(dc);
        }
        EndPaint(notice, &ps);
    }

    void show() {
        if (!IsWindowVisible(notice)) {
            POINT pt{};
            GetCursorPos(&pt);
            MONITORINFO mon{sizeof(mon)};
            if (GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST),
                                &mon)) {
                auto& r = mon.rcWork;
                SetWindowPos(notice, nullptr, r.left + 8, r.top + 8, 0, 0,
                             SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOZORDER);
                auto w = std::min<int>(px(552), r.right - r.left),
                     h = std::min<int>(px(518), r.bottom - r.top);
                SetWindowPos(notice, nullptr,
                             r.left + (r.right - r.left - w) / 2,
                             r.top + (r.bottom - r.top - h) / 2, w, h,
                             SWP_NOACTIVATE | SWP_NOZORDER);
            }
        }
        scroll(0);
        ShowWindow(notice, SW_RESTORE);
        SetForegroundWindow(notice);
    }
    void removeIcon() {
        if (!notice) {
            return;
        }
        // Even if adding it seemed to fail, since Explorer can add it late.
        NOTIFYICONDATAW d{sizeof(d)};
        d.hWnd = notice;
        d.uID = 1;
        Shell_NotifyIconW(NIM_DELETE, &d);
        installed = false;
        modern = false;
    }

    bool icon() {
        NOTIFYICONDATAW d{sizeof(d)};
        d.hWnd = notice;
        d.uID = 1;
        d.uFlags = NIF_TIP | NIF_SHOWTIP;
        std::wstring tip =
            std::wstring(Tr(Str::WindowTitle)) + L"\n" +
            counts(stats.added(), stats.edited(), stats.deleted());
        wcsncpy_s(d.szTip, tip.c_str(), _TRUNCATE);
        if (installed && Shell_NotifyIconW(NIM_MODIFY, &d)) {
            return true;
        }
        d.uFlags |= NIF_ICON | NIF_MESSAGE;
        d.uCallbackMessage = kTrayMessage;
        HICON art = gdip ? traySymbol(GetSystemMetricsForDpi(SM_CXSMICON,
                                                             GetDpiForSystem()),
                                      pink)
                         : nullptr;
        d.hIcon = art ? art : LoadIconW(nullptr, IDI_INFORMATION);
        // Adding fails if the icon is there after all, for example because
        // Explorer was slow to respond.
        installed =
            Shell_NotifyIconW(NIM_ADD, &d) || Shell_NotifyIconW(NIM_MODIFY, &d);
        if (installed) {
            attempts = 0;
            KillTimer(notice, IconRetryTimer);
            d.uVersion = NOTIFYICON_VERSION_4;
            modern = !!Shell_NotifyIconW(NIM_SETVERSION, &d);
        }
        if (art) {
            DestroyIcon(art);
        }
        if (!installed && (pref.tray || waiting())) {
            SetTimer(notice, IconRetryTimer, 1000u << std::min(5u, attempts++),
                     nullptr);
        }

        return installed;
    }

    // Returns false if there is no icon to show the notification.
    bool balloon(const std::wstring& title, const std::wstring& body) {
        if (!icon()) {
            return false;
        }
        NOTIFYICONDATAW d{sizeof(d)};
        d.hWnd = notice;
        d.uID = 1;
        d.uFlags = NIF_INFO;
        d.dwInfoFlags = NIIF_INFO | NIIF_NOSOUND | NIIF_RESPECT_QUIET_TIME;
        wcsncpy_s(d.szInfoTitle, title.c_str(), _TRUNCATE);
        wcsncpy_s(d.szInfo, body.c_str(), _TRUNCATE);
        if (!Shell_NotifyIconW(NIM_MODIFY, &d)) {
            return false;
        }
        if (!pref.tray) {
            SetTimer(notice, RemoveIconTimer, 60000, nullptr);
        }
        return true;
    }

    // Changes that weren't notified yet, for example because Explorer isn't
    // running.
    std::array<unsigned, 3> unsent{};
    std::wstring unsentExample;

    bool waiting() const { return unsent[0] || unsent[1] || unsent[2]; }

    void sendNotice() {
        if (!waiting()) {
            return;
        }
        const unsigned count = unsent[0] + unsent[1] + unsent[2];
        auto msg =
            pref.show ? unsentExample : std::wstring(Tr(Str::NoticeHidden));
        if (pref.show && count > 1) {
            msg += Format(Str::NoticeMore, {std::to_wstring(count - 1)});
        }
        if (balloon(Format(Str::NoticeTitle,
                           {counts(unsent[0], unsent[1], unsent[2])}),
                    msg)) {
            unsent = {};
            unsentExample.clear();
        } else if (installed) {
            // The icon might be gone. icon() adds it again if needed.
            installed = false;
            SetTimer(notice, IconRetryTimer, 1000, nullptr);
        }
    }

    void applySettings() {
        pref = loadSettings();
        resetHit();
        if (pref.tray) {
            icon();
        } else {
            removeIcon();
        }
        InvalidateRect(notice, nullptr, FALSE);
    }

    void test() {
        if (lastTest && GetTickCount64() - lastTest < 10000) {
            return;
        }
        lastTest = GetTickCount64();
        balloon(Tr(Str::TestTitle), Tr(Str::TestBody));
    }

    void publish(unsigned n, unsigned c, unsigned d) {
        bool hadEvents = n || c || d;
        stats.filter.adjust(n, c, d);

        if (n + c + d) {
            if (unsentExample.empty()) {
                unsentExample = stats.example;
            }
            unsent[0] += n;
            unsent[1] += c;
            unsent[2] += d;
            sendNotice();
        } else if (pref.tray && !hadEvents) {
            icon();
        }
        if (hadEvents && !includeMuted && !n && !c && !d) {
            scroll(int(first), true);
        } else {
            scroll(0);
        }
    }

    LRESULT message(HWND h, UINT m, WPARAM a, LPARAM b) {
        if (created && m == created) {
            installed = false;
            attempts = 0;
            if (pref.tray) {
                icon();
            }
            sendNotice();
            return 0;
        }
        switch (m) {
            case kTrayMessage: {
                auto event = LOWORD(b);
                if (event == NIN_BALLOONUSERCLICK || event == NIN_SELECT ||
                    event == NIN_KEYSELECT || event == WM_CONTEXTMENU ||
                    (!modern &&
                     (event == WM_LBUTTONUP || event == WM_RBUTTONUP))) {
                    show();
                }
                return 0;
            }
            case wmi::completed:
                finishWmi();
                return 0;
            case kSettingsChanged:
                applySettings();
                return 0;
            case WM_ENTERMENULOOP:
            case WM_ENTERSIZEMOVE:
                hover(None);
                if (quitEvent) {
                    SetTimer(h, StopTimer, 250, nullptr);
                }
                return 0;
            case WM_EXITMENULOOP:
            case WM_EXITSIZEMOVE:
                KillTimer(h, StopTimer);
                return 0;
            case WM_TIMER:
                if (a == LaunchTimer) {
                    complete();
                    return 0;
                }
                if (a == StopTimer) {
                    if (quitEvent &&
                        WaitForSingleObject(quitEvent, 0) == WAIT_OBJECT_0) {
                        KillTimer(h, StopTimer);
                        EndMenu();
                        PostMessageW(h, WM_CANCELMODE, 0, 0);
                    } else if (poll) {
                        poll();
                    }
                    return 0;
                }
                KillTimer(h, a);
                if (a == hintTimer) {
                    showTip();
                    return 0;
                }
                if (a == ThrottleTimer) {
                    throttled = false;
                    if (hot == Rescan) {
                        hover(Rescan, true);
                    }
                    InvalidateRect(h, nullptr, FALSE);
                }
                if (a == RemoveIconTimer && !pref.tray) {
                    removeIcon();
                }
                if (a == IconRetryTimer && !installed) {
                    if (pref.tray) {
                        icon();
                    }
                    if (installed || !pref.tray) {
                        sendNotice();
                    }
                }
                return 0;
            case WM_GETMINMAXINFO: {
                auto p = reinterpret_cast<MINMAXINFO*>(b);
                p->ptMinTrackSize = {px(460), px(270)};
                return 0;
            }
            case WM_DPICHANGED: {
                auto p = reinterpret_cast<RECT*>(b);
                SetWindowPos(h, nullptr, p->left, p->top, p->right - p->left,
                             p->bottom - p->top, SWP_NOZORDER | SWP_NOACTIVATE);
                return 0;
            }
            case WM_ACTIVATE:
                if (LOWORD(a) == WA_INACTIVE) {
                    resetHit();
                }
                break;
            case WM_SIZE:
                if (a == SIZE_MINIMIZED) {
                    resetHit();
                } else if (notice) {
                    scroll(first);
                }
                return 0;
            case WM_VSCROLL: {
                int pos = (int)first;
                switch (LOWORD(a)) {
                    case SB_TOP:
                        pos = 0;
                        break;
                    case SB_BOTTOM:
                        pos = copyOffset;
                        break;
                    case SB_LINEUP:
                        --pos;
                        break;
                    case SB_LINEDOWN:
                        ++pos;
                        break;
                    case SB_PAGEUP:
                        pos -= int(page());
                        break;
                    case SB_PAGEDOWN:
                        pos += int(page());
                        break;
                    case SB_THUMBPOSITION:
                    case SB_THUMBTRACK:
                        pos = HIWORD(a);
                        break;
                    default:
                        return 0;
                }
                scroll(pos);
                return 0;
            }
            case WM_MOUSEWHEEL: {
                // Precision touchpads send fractions of a step.
                const int delta = 3 * GET_WHEEL_DELTA_WPARAM(a);
                if ((delta < 0) != (wheel < 0)) {
                    wheel = 0;
                }
                wheel += delta;
                const int rows = wheel / WHEEL_DELTA;
                wheel %= WHEEL_DELTA;
                if (rows) {
                    scroll(int(first) - rows);
                }
                return 0;
            }
            case WM_NCLBUTTONDOWN:
                if (a == HTVSCROLL && quitEvent) {
                    // Returns when the button is released.
                    SetTimer(h, StopTimer, 250, nullptr);
                    const LRESULT result = DefWindowProcW(h, m, a, b);
                    KillTimer(h, StopTimer);
                    return result;
                }
                break;
            case WM_KEYDOWN:
                switch (a) {
                    case VK_ESCAPE:
                        ShowWindow(h, SW_HIDE);
                        return 0;
                    case VK_HOME:
                        scroll(0);
                        return 0;
                    case VK_END:
                        scroll(copyOffset);
                        return 0;
                    case VK_UP:
                        scroll(int(first) - 1);
                        return 0;
                    case VK_DOWN:
                        scroll(int(first) + 1);
                        return 0;
                    case VK_PRIOR:
                        scroll(int(first) - int(page()));
                        return 0;
                    case VK_NEXT:
                        scroll(int(first) + int(page()));
                        return 0;
                    case VK_F5:
                        refreshWmi();
                        return 0;
                    case VK_F6:
                        test();
                        return 0;
                }
                break;
            case WM_CONTEXTMENU:
                if ((HWND)a == notice && b == -1) {
                    filterMenu(None);
                    return 0;
                }
                break;
            case WM_SETCURSOR:
                if (LOWORD(b) == HTCLIENT) {
                    POINT pt{};
                    GetCursorPos(&pt);
                    ScreenToClient(h, &pt);
                    SetCursor(LoadCursorW(nullptr, clickable(hitAt(pt.x, pt.y))
                                                       ? IDC_HAND
                                                       : IDC_ARROW));
                    return TRUE;
                }
                break;
            case WM_MOUSEMOVE: {
                int value = hitAt(GET_X_LPARAM(b), GET_Y_LPARAM(b));
                if (hot != value) {
                    TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, h, 0};
                    TrackMouseEvent(&track);
                    hover(value);
                }
                return 0;
            }
            case WM_MOVE:
            case WM_MOUSELEAVE:
                hover(None);
                return 0;
            case WM_RBUTTONDOWN:
            case WM_LBUTTONDOWN: {
                hideTip();
                if (down != None) {
                    resetHit();
                    return 0;
                }
                int value = hitAt(GET_X_LPARAM(b), GET_Y_LPARAM(b));
                bool right = m == WM_RBUTTONDOWN;
                if (right ? (value >= 0 || value == FilterButton)
                          : clickable(value)) {
                    rightDown = right;
                    down = value;
                    SetCapture(h);
                }
                return 0;
            }
            case WM_CAPTURECHANGED:
                down = None;
                return 0;
            case WM_CANCELMODE:
                resetHit();
                break;
            case WM_RBUTTONUP:
            case WM_LBUTTONUP: {
                int target = down;
                if (target == None || GetCapture() != h) {
                    return 0;
                }
                bool right = rightDown;
                down = None;
                ReleaseCapture();
                if (right != (m == WM_RBUTTONUP) ||
                    target != hitAt(GET_X_LPARAM(b), GET_Y_LPARAM(b))) {
                    return 0;
                }
                if (right) {
                    filterMenu(target);
                } else if (clickable(target)) {
                    activate(target);
                }
                return 0;
            }
            case WM_SHOWWINDOW:
                if (!a) {
                    resetHit();
                }
                break;
            case WM_CLOSE:
                ShowWindow(h, SW_HIDE);
                return 0;
            case WM_ERASEBKGND:
                return 1;
            case WM_PAINT:
                paint();
                return 0;
        }
        return DefWindowProcW(h, m, a, b);
    }

    static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM a, LPARAM b) {
        if (m == WM_NCCREATE) {
            auto out = (Output*)((CREATESTRUCTW*)b)->lpCreateParams;
            out->notice = h;
            SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)out);
        }
        auto p = (Output*)GetWindowLongPtrW(h, GWLP_USERDATA);
        if (p && m == WM_NCDESTROY) {
            SetWindowLongPtrW(h, GWLP_USERDATA, 0);
        }
        if (p && m != WM_NCDESTROY) {
            try {
                return p->message(h, m, a, b);
            } catch (...) {
                return 0;
            }
        }
        return DefWindowProcW(h, m, a, b);
    }

    bool init() {
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT |
                               GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                           (PCWSTR)&proc, &instance);
        WNDCLASSW wc{};
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = proc;
        wc.hInstance = instance;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = kWindowClass;
        registered = RegisterClassW(&wc) != 0;
        if (!registered) {
            return false;
        }
        notice = CreateWindowExW(
            WS_EX_TOOLWINDOW, kWindowClass, Tr(Str::WindowTitle),
            WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME |
                WS_VSCROLL,
            0, 0, 540, 540, nullptr, nullptr, instance, this);
        if (!notice) {
            return false;
        }
        // Explorer can still send these if Windhawk runs as administrator.
        ChangeWindowMessageFilterEx(notice, created, MSGFLT_ALLOW, nullptr);
        ChangeWindowMessageFilterEx(notice, kTrayMessage, MSGFLT_ALLOW,
                                    nullptr);
        initStyle();
        BOOL yes = TRUE;
        DwmSetWindowAttribute(notice, DWMWA_USE_IMMERSIVE_DARK_MODE, &yes,
                              sizeof(yes));
        return true;
    }

    ~Output() {
        reader.stop();
        closeTip();
        if (notice) {
            removeIcon();
            DestroyWindow(notice);
        }
        if (gdip) {
            Gdiplus::GdiplusShutdown(gdip);
        }
        if (registered) {
            UnregisterClassW(kWindowClass, instance);
        }
    }
};

std::wstring domain(const Watch& w) {
    if (w.mode == Kind::Startup) {
        return w.commonStartup ? L"MStartupFolder" : L"UStartupFolder";
    }
    if (!w.root) {
        return {};
    }
    std::wstring scope = w.root == HKEY_LOCAL_MACHINE ? L"M" : L"U";
    if (w.mode == Kind::Approval) {
        return scope + w.path.substr(w.path.rfind(L'\\') + 1);
    }
    if (w.mode == Kind::Values &&
        w.path == LR"(SOFTWARE\Microsoft\Windows\CurrentVersion\Run)") {
        return scope + (w.view == KEY_WOW64_32KEY ? L"Run32" : L"Run");
    }
    return {};
}

// Waits for changes and publishes them in batches. Menus, moving the window and
// dragging the scroll bar run their own message loops, during which the window
// calls poll() from a timer.
template <typename Publish>
struct Loop {
    List& list;
    HANDLE stop;
    Publish publish;
    ULONGLONG due = 0, batch = 0;
    bool active = false;

    Loop(List& list, HANDLE stop, Publish publish)
        : list(list), stop(stop), publish(std::move(publish)) {
        for (auto& w : list.rows) {
            if (w->retry && (!due || w->retry < due)) {
                due = w->retry;
            }
        }
    }

    void update(Watch& w) {
        w.dirty = false;
        w.retry = 0;
        // Quiesce the callback before replacing a watch. Since the entire
        // affected key is read again after arming, pending wakes are covered.
        w.disarm();
        if ((w.live || w.open()) && w.scan(&list.stats) && w.bind()) {
            // While the tasks are being read, the result isn't known yet.
            if (!w.reader || !w.reader->running) {
                w.failures = 0;
            }
            return;
        }
        if (w.shared) {
            w.close();
        }
        ++list.stats.errors;
        w.partial = true;
        w.failures = std::min<unsigned>(10, w.failures + 1);
        w.retry = GetTickCount64() +
                  std::min<ULONGLONG>(300000, 1000ull << (w.failures - 1));
    }

    // Reads the locations that changed or whose retry time has come.
    void process(ULONGLONG now) {
        auto& stats = list.stats;
        ++stats.batches;
        const auto added = stats.adds, changed = stats.changed,
                   removed = stats.removed, partial = stats.partial;
        stats.example.clear();
        const bool flush = batch && batch <= now;
        if (flush) {
            batch = 0;
        }
        due = batch;
        stats.registrations.clear();
        // Delay paired approval notifications until the registration has been
        // seen.
        for (bool approval : {false, true}) {
            for (auto& w : list.rows) {
                if (approval != (w->mode == Kind::Approval)) {
                    continue;
                }
                stats.scope = domain(*w);
                if ((w->dirty && flush) ||
                    (!w->dirty && w->retry && w->retry <= now)) {
                    update(*w);
                }
                if (!w->dirty && w->retry && (!due || w->retry < due)) {
                    due = w->retry;
                }
            }
        }
        stats.scope.clear();
        stats.registrations.clear();
        countPartial(list);
        if (added != stats.adds || changed != stats.changed ||
            removed != stats.removed || partial != stats.partial) {
            publish(stats, stats.adds - added, stats.changed - changed,
                    stats.removed - removed);
        }
    }

    void wake(Watch& w) {
        auto& stats = list.stats;
        ++stats.signals;
        if (!w.arm() && !w.open()) {
            w.close();
            ++stats.errors;
        }
        if (w.live && !w.bind()) {
            ++stats.errors;
        }
        w.dirty = true;
        if (!batch) {
            batch = GetTickCount64() + 400;
        }
        if (!due || due > batch) {
            due = batch;
        }
    }

    enum class Wait { Stopped, Nothing, Changed };

    Wait wait(DWORD timeout, bool messages) {
        HANDLE handles[MAXIMUM_WAIT_OBJECTS] = {stop};
        Watch* rows[MAXIMUM_WAIT_OBJECTS]{};
        DWORD n = 1;
        for (auto& w : list.rows) {
            if (w->live && !w->shared) {
                rows[n] = w.get();
                handles[n++] = w->signal;
            }
        }
        const DWORD shared = n;
        if (list.extra.handle) {
            handles[n++] = list.extra.handle;
        }
        const DWORD result =
            messages
                ? MsgWaitForMultipleObjectsEx(n, handles, timeout, QS_ALLINPUT,
                                              MWMO_INPUTAVAILABLE)
                : WaitForMultipleObjects(n, handles, FALSE, timeout);
        if (result == WAIT_TIMEOUT || (messages && result == n)) {
            return Wait::Nothing;
        }
        if (result == WAIT_OBJECT_0) {
            return Wait::Stopped;
        }
        if (result >= n) {
            ++list.stats.errors;
            return Wait::Stopped;
        }
        if (result != shared) {
            wake(*rows[result]);
            return Wait::Changed;
        }
        for (auto& w : list.rows) {
            if (w->shared && w->fired.exchange(false)) {
                wake(*w);
            }
        }
        return Wait::Changed;
    }

    // Does what is due without waiting. Called from inside a message.
    void poll() {
        if (active) {
            return;
        }
        active = true;
        const auto now = GetTickCount64();
        if (due && now >= due) {
            process(now);
        }
        for (int i = 0; i < 64 && wait(0, false) == Wait::Changed; ++i) {
        }
        active = false;
    }

    void run(DWORD duration = INFINITE) {
        countPartial(list);
        publish(list.stats, 0, 0, 0);
        const auto start = GetTickCount64();
        for (;;) {
            auto now = GetTickCount64();
            if ((duration != INFINITE && now - start >= duration) ||
                WaitForSingleObject(stop, 0) != WAIT_TIMEOUT) {
                return;
            }
            MSG msg{};
            for (unsigned i = 0;
                 i < 48 && PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE); i++) {
                if (msg.message == WM_QUIT) {
                    return;
                }
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
            // Handling a message can take long, and can call poll().
            now = GetTickCount64();
            if (due && now >= due) {
                active = true;
                process(now);
                active = false;
                continue;
            }
            DWORD timeout = INFINITE;
            if (duration != INFINITE) {
                timeout = duration -
                          DWORD(std::min<ULONGLONG>(duration, now - start));
            }
            if (due) {
                timeout = DWORD(std::min<ULONGLONG>(timeout, due - now));
            }
            if (wait(timeout, true) == Wait::Stopped) {
                return;
            }
        }
    }
};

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

}  // namespace monitor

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
