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
