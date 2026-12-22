// Task paths, and with --desktop, task selection in an off-screen window that
// imitates Task Scheduler. UI Automation activates that window, so the
// selection can time out while the desktop is in use.
#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#include <commctrl.h>
#include <uiautomationclient.h>
#include <wrl/client.h>
#include <cstdio>
#include <initializer_list>
#include "../check.h"
#include <string>
#include <vector>
#include <thread>
#include <atomic>

namespace monitor {
using S = std::wstring;
#include "strings.h"

static bool shellAccepted = true;
#define openThroughExplorer realOpenThroughExplorer
#include "native.h"
#undef openThroughExplorer

namespace native {
static bool openThroughExplorer(const S&, const S&, const S&) {
    return shellAccepted;
}
}  // namespace native

#include "task_open.h"
}  // namespace monitor

using namespace monitor::taskOpen;
using monitor::S;
constexpr PCWSTR example = L"Microsoft\\Windows\\Defrag\\ScheduledDefrag";

static void basics() {
    CHECK(parse(example) ==
          Parts({L"Microsoft", L"Windows", L"Defrag", L"ScheduledDefrag"}));
    CHECK(parse(L"Task in root") == Parts({L"Task in root"}));
    CHECK(parse(L"1\\更新 (ローカル) - 2") ==
          Parts({L"1", L"更新 (ローカル) - 2"}));
    for (auto bad : {L"", L"\\foo", L"C:\\Windows", L"foo\\", L"A\\\\B",
                     L"..\\A", L".", L"X/Y", L"X\"", L"\t", L"a\u202eb"}) {
        CHECK(parse(bad).empty());
    }
    CHECK(parse(S(L"a\0b", 3)).empty());
    CHECK(parse(S(256, L'a')).empty());
    Tool t;
    CHECK(t.init());
    CHECK(t.exe == t.dir + L"\\mmc.exe" &&
          t.arg == L"\"" + t.dir + L"\\taskschd.msc\"");
    CHECK(t.openNormally(true) ==
          L"削除済みのため、元の登録先を確認してください");
    CHECK(t.openNormally().find(L"選択") != S::npos);
    monitor::shellAccepted = false;
    CHECK(t.openNormally(true).find(L"開けません") != S::npos);
    monitor::shellAccepted = true;
    CHECK(!View(GetCurrentProcess(), GetCurrentProcessId() + 1).live());
    CHECK(!View(GetCurrentProcess(), GetCurrentProcessId(), 0).live());
    CHECK(!View(GetCurrentProcess(), GetCurrentProcessId()).navigate({}));
}

struct Fixture {
    HANDLE ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    HWND main = nullptr, tree = nullptr, list = nullptr, details = nullptr;
    HTREEITEM target = nullptr, lib = nullptr;
    bool pending = false;
    std::atomic<unsigned> staleSelections = 0, delayedUpdates = 0;
    std::thread owner;

    void populate() {
        pending = false;
        ListView_DeleteAllItems(list);
        auto node = TreeView_GetSelection(tree);
        auto put = [&](PCWSTR name) {
            LVITEMW v{};
            v.mask = LVIF_TEXT;
            v.iItem = ListView_GetItemCount(list);
            v.pszText = const_cast<PWSTR>(name);
            CHECK(ListView_InsertItem(list, &v) == v.iItem);
        };
        if (node == target) {
            for (auto name : {L"ScheduledDefrag extra", L"ScheduledDefrag",
                              L"Duplicate", L"Duplicate", L"Transient"}) {
                put(name);
            }
        } else if (node == lib) {
            for (auto name : {L"Root example", L"Root extra", L"Root item"}) {
                put(name);
            }
        }
    }

    static LRESULT CALLBACK dispatch(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
        if (msg == WM_NCCREATE) {
            SetWindowLongPtrW(
                h, GWLP_USERDATA,
                reinterpret_cast<LONG_PTR>(
                    reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams));
        }
        auto* q =
            reinterpret_cast<Fixture*>(GetWindowLongPtrW(h, GWLP_USERDATA));
        if (q && msg == WM_NOTIFY) {
            auto* n = reinterpret_cast<NMHDR*>(lp);
            if (n->hwndFrom == q->tree &&
                (n->code == TVN_SELCHANGEDW || n->code == TVN_SELCHANGEDA) &&
                q->target) {
                if (ListView_GetItemCount(q->list)) {
                    q->pending = true;
                    ListView_SetItemState(q->list, -1, 0, LVIS_SELECTED);
                    CHECK(SetTimer(h, 1, 460, nullptr));
                } else {
                    q->populate();
                }
            }
            if (n->hwndFrom == q->list && n->code == LVN_ITEMCHANGED) {
                auto* child = reinterpret_cast<NMLISTVIEW*>(lp);
                if ((child->uNewState & LVIS_SELECTED) &&
                    !(child->uOldState & LVIS_SELECTED)) {
                    if (q->pending) {
                        ++q->staleSelections;
                    }
                    if (child->iItem == 4) {
                        CHECK(SetTimer(h, 2, 35, nullptr));
                    }
                }
            }
        }
        if (q && msg == WM_TIMER) {
            KillTimer(h, wp);
            if (wp == 1) {
                ++q->delayedUpdates;
                q->populate();
            }
            if (wp == 2) {
                ListView_DeleteItem(q->list, 4);
            }
            return 0;
        }
        if (msg == WM_DESTROY) {
            PostQuitMessage(0);
        }
        return DefWindowProcW(h, msg, wp, lp);
    }

    HTREEITEM add(HTREEITEM parent, PCWSTR text) {
        TVINSERTSTRUCTW it{};
        it.hParent = parent;
        it.hInsertAfter = TVI_LAST;
        it.item.mask = TVIF_TEXT;
        it.item.pszText = const_cast<PWSTR>(text);
        HTREEITEM p = TreeView_InsertItem(tree, &it);
        CHECK(p);
        return p;
    }

    void create() {
        CHECK(SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)));
        INITCOMMONCONTROLSEX init{sizeof(init),
                                  ICC_TREEVIEW_CLASSES | ICC_LISTVIEW_CLASSES};
        CHECK(InitCommonControlsEx(&init));
        auto app = GetModuleHandleW(nullptr);
        WNDCLASSW cls{};
        cls.hInstance = app;
        cls.lpfnWndProc = dispatch;
        cls.lpszClassName = L"MMCMainFrame";
        CHECK(RegisterClassW(&cls));
        main = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
                               cls.lpszClassName,
                               L"Startup Change Monitor test", WS_POPUP,
                               GetSystemMetrics(SM_XVIRTUALSCREEN) - 1000, 0,
                               900, 400, nullptr, nullptr, app, this);
        CHECK(main);
        tree = CreateWindowExW(
            0, WC_TREEVIEWW, L"",
            WS_CHILD | WS_VISIBLE | TVS_HASBUTTONS | TVS_SHOWSELALWAYS, 0, 0,
            440, 400, main, nullptr, app, nullptr);
        list = CreateWindowExW(
            0, WC_LISTVIEWW, L"",
            WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SHOWSELALWAYS, 450, 0, 450,
            240, main, nullptr, app, nullptr);
        details = CreateWindowExW(
            0, WC_LISTVIEWW, L"",
            WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SHOWSELALWAYS, 450, 250,
            450, 150, main, nullptr, app, nullptr);
        CHECK(tree && list && details);
        auto root = add(TVI_ROOT, L"タスク スケジューラ (ローカル)");
        lib = add(root, L"タスク スケジューラ ライブラリ");
        add(lib, L"Microsoft2");
        auto ms = add(lib, L"Microsoft");
        add(ms, L"Defrag");
        target = add(add(ms, L"Windows"), L"Defrag");
        int col = 0;
        for (auto name : {L"名前", L"状態"}) {
            LVCOLUMNW c{};
            c.mask = LVCF_TEXT | LVCF_WIDTH;
            c.cx = 200;
            c.pszText = const_cast<PWSTR>(name);
            CHECK(ListView_InsertColumn(list, col, &c) == col);
            ++col;
        }
        LVCOLUMNW c{};
        c.mask = LVCF_TEXT | LVCF_WIDTH;
        c.cx = 200;
        c.pszText = const_cast<PWSTR>(L"名前");
        CHECK(ListView_InsertColumn(details, 0, &c) == 0);
        LVITEMW v{};
        v.mask = LVIF_TEXT;
        v.pszText = const_cast<PWSTR>(L"ScheduledDefrag");
        CHECK(ListView_InsertItem(details, &v) == 0);
        ShowWindow(main, SW_SHOWNOACTIVATE);
        SetEvent(ready);
        MSG m{};
        while (GetMessageW(&m, nullptr, 0, 0) > 0) {
            // Selecting an item moves the focus here, so what the user types
            // would change the selection.
            if (m.message >= WM_KEYFIRST && m.message <= WM_KEYLAST) {
                continue;
            }
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        CoUninitialize();
    }

    // For a client in another process, of the other bitness.
    void serve() {
        owner = std::thread([&] { create(); });
        CHECK(WaitForSingleObject(ready, 3000) == WAIT_OBJECT_0);
        printf("%lu\n", GetCurrentProcessId());
        fflush(stdout);
        std::getchar();
        // UI Automation can keep the window thread busy, so don't wait for it.
        TerminateProcess(GetCurrentProcess(), 0);
    }

    void run() {
        owner = std::thread([&] { create(); });
        CHECK(WaitForSingleObject(ready, 3000) == WAIT_OBJECT_0);
        auto test = [&](PCWSTR key, bool expected, DWORD limit) {
            View view(GetCurrentProcess(), GetCurrentProcessId(), limit);
            auto start = GetTickCount64();
            bool ok = view.navigate(parse(key));
            std::printf(
                "UIA fixture expected=%d selected=%d duration=%llu ms\n",
                int(expected), int(ok), GetTickCount64() - start);
            CHECK(expected == ok && GetTickCount64() - start < limit + 1200);
        };
        test(example, true, 3500);
        CHECK(TreeView_GetSelection(tree) == target &&
              ListView_GetNextItem(list, -1, LVNI_SELECTED) == 1);
        test(L"Microsoft\\Missing\\ScheduledDefrag", false, 650);
        test(L"Microsoft\\Windows\\Defrag\\Scheduled", false, 650);
        test(L"Microsoft\\Windows\\Defrag\\Duplicate", false, 650);
        CHECK(ListView_GetNextItem(list, -1, LVNI_SELECTED) == 1);
        test(L"ScheduledDefrag", false, 1300);
        CHECK(delayedUpdates == 1 && !staleSelections &&
              TreeView_GetSelection(tree) == lib);
        test(L"Root item", true, 2200);
        CHECK(ListView_GetNextItem(list, -1, LVNI_SELECTED) == 2);
        test(L"Microsoft\\Windows\\Defrag\\Root item", false, 1300);
        CHECK(delayedUpdates == 2 && !staleSelections &&
              TreeView_GetSelection(tree) == target);
        test(L"Microsoft\\Windows\\Defrag\\Transient", false, 1700);
        CHECK(ListView_GetItemCount(list) == 4);
        test(L"Root item", true, 2500);
        CHECK(delayedUpdates == 3 && !staleSelections &&
              ListView_GetNextItem(list, -1, LVNI_SELECTED) == 2);
        // The folder was selected externally just before UIA starts. Its tree
        // item is already active, but the old table remains visible for 460 ms.
        test(example, true, 2500);
        CHECK(delayedUpdates == 4 && !staleSelections &&
              TreeView_GetSelection(tree) == target);
        CHECK(TreeView_SelectItem(tree, lib));
        CHECK(TreeView_GetSelection(tree) == lib &&
              ListView_GetItemCount(list) == 5);
        test(L"ScheduledDefrag", false, 1300);
        CHECK(delayedUpdates == 5 && !staleSelections &&
              ListView_GetNextItem(list, -1, LVNI_SELECTED) == -1);
        test(L"Root item", true, 2200);
        CHECK(!staleSelections &&
              ListView_GetNextItem(list, -1, LVNI_SELECTED) == 2);
        CHECK(ListView_GetNextItem(details, -1, LVNI_SELECTED) == -1);
        PostMessageW(main, WM_CLOSE, 0, 0);
        owner.join();
        CloseHandle(ready);
    }
};

static void connect(DWORD pid) {
    HANDLE process = OpenProcess(
        SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    CHECK(process);
    for (auto [key, expected] :
         {std::pair{example, true},
          std::pair{L"Microsoft\\Missing\\ScheduledDefrag", false},
          std::pair{L"Root item", true}}) {
        View view(process, pid, expected ? 5000 : 650);
        const bool ok = view.navigate(parse(key));
        printf("other process: expected=%d selected=%d\n", expected, ok);
        CHECK(ok == expected);
    }
    CloseHandle(process);
}

int main(int argc, char** argv) {
    monitor::g_japanese = true;
    CHECK(SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)));
    basics();
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "--desktop") {
        Fixture{}.run();
    } else if (mode == "--serve") {
        Fixture{}.serve();
        return 0;
    } else if (mode == "--connect") {
        CHECK(argc == 3);
        connect(DWORD(std::strtoul(argv[2], nullptr, 10)));
    }
    CoUninitialize();
    std::puts("PASS task opening");
}
