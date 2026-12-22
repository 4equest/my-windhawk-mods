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

#ifndef TASK_VIEW_ONLY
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
#endif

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

#ifndef TASK_VIEW_ONLY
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
#ifdef EXT_TASK_SELECT
        return taskSelector::launch(key, tool.dir);
#else
        return tool.openNormally();
#endif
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
#endif
