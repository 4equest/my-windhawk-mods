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
