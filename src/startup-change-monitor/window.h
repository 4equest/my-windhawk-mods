struct Prefs {
    bool tray = true, show = true;
    std::wstring font = L"Segoe UI", numberFont = L"Segoe UI";
#ifdef EXT_RAINMETER
    bool skin = false;
#endif
};

constexpr wchar_t kWindowClass[] = L"StartupChangeMonitor";
constexpr UINT kTrayMessage = WM_APP + 70;
#ifdef EXT_RAINMETER
// Sent by the skin: send the data again, and open the history.
constexpr UINT kRequestStats = WM_APP + 71;
constexpr UINT kRequestHistory = WM_APP + 72;
#endif
constexpr UINT kSettingsChanged = WM_APP + 76;
constexpr COLORREF base = RGB(16, 19, 19), ink = RGB(243, 238, 238),
                   muted = RGB(196, 186, 189), pink = RGB(240, 118, 171),
                   red = RGB(255, 152, 133);

std::wstring counts(unsigned n, unsigned c, unsigned d) {
    return Format(Str::Counts,
                  {std::to_wstring(n), std::to_wstring(c), std::to_wstring(d)});
}
#ifndef MONITOR_TEST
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
#ifdef EXT_RAINMETER
    prefs.skin = Wh_GetIntSetting(L"rainmeter");
#endif
    return prefs;
}
#endif
void countPartial(List& list) {
    auto& stats = list.stats;
    stats.partial = stats.wmiLimited;
    for (auto& w : list.rows) {
#ifdef EXT_LIMITED
        stats.partial += limited::uncovered(*w, stats.protectedMask);
#else
        stats.partial += w->partial;
#endif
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
#ifdef EXT_LIMITED
    limited::Receiver helper;

    void protection(unsigned mask, const limited::Frame* data = nullptr) {
        const unsigned before = stats.partial;
        stats.protectedMask = mask;

        countPartial(list);
        bool changed = data && data->kind;
        if (changed) {
            stats.scope.clear();
            stats.example.clear();
            changed = limited::record(list, *data);
        }
        if (hot == Warn) {
            hover(hot, true);
        }
        if (changed) {
            publish(data->action == 0, data->action == 1, data->action == 2);
        } else if (before != stats.partial) {
            publish(0, 0, 0);
        }
    }

    LRESULT receiveProtected(const COPYDATASTRUCT* data) {
        if (!data || data->cbData != sizeof(DWORD) || !data->lpData) {
            return 0;
        }
        DWORD sender = 0;
        memcpy(&sender, data->lpData, sizeof(sender));
        if (data->dwData == limited::tag - 1) {
            return helper.connect(sender);
        }
        limited::Frame f{};
        if (data->dwData != limited::tag || !helper.receive(sender, f)) {
            return 0;
        }
        protection(f.mask, &f);
        return 1;
    }
#endif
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
#ifdef EXT_RAINMETER
    bool refreshing = false;
    unsigned deliveryRetries = 0;
#endif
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
#ifdef EXT_LIMITED
            if (!limited::uncovered(*w, stats.protectedMask)) {
                continue;
            }
#else
            if (!w->partial) {
                continue;
            }
#endif
            if (w->hidden.empty()) {
                add(w->sourceLabel + kGap +
                    Tr(w->accessDenied ? Str::AccessDenied
                                       : Str::RecheckPending));
            }
            for (auto& sub : w->hidden) {
#ifdef EXT_LIMITED
                if (limited::scope(*w, sub) & stats.protectedMask) {
                    continue;
                }
#endif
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
#ifdef EXT_RAINMETER
        deliveryRetries = 0;
        deliver();
#endif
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
#ifdef EXT_RAINMETER
    void deliver() {
        if (!pref.skin) {
            return;
        }
        bool delivered = sendCounts(meter(), stats, pref.show);
        if (!delivered && deliveryRetries < 3) {
            ++deliveryRetries;
            SetTimer(notice, SkinRetryTimer, 1200 * deliveryRetries, nullptr);
        }
    }
#endif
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
#ifdef MONITOR_TEST
#ifndef Shell_NotifyIconW
        return true;  // Only a test that replaces the function gets further.
#endif
#endif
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
#ifndef MONITOR_TEST
        pref = loadSettings();
#endif
        resetHit();
        if (pref.tray) {
            icon();
        } else {
            removeIcon();
        }
        InvalidateRect(notice, nullptr, FALSE);
#ifdef EXT_RAINMETER
        deliveryRetries = 0;
        deliver();
#endif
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
#ifdef EXT_RAINMETER
        deliveryRetries = 0;
        deliver();
#endif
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
#ifdef EXT_LIMITED
            case WM_COPYDATA:
                return receiveProtected(
                    reinterpret_cast<const COPYDATASTRUCT*>(b));
            case limited::requestStop:
                if (helper.process && helper.ended) {
                    SetEvent(helper.ended);
                }
                return 0;
            case limited::exited:
                if (helper.process &&
                    WaitForSingleObject(helper.process, 0) == WAIT_OBJECT_0) {
                    helper.detach();
                    ResetEvent(helper.ended);
                    protection(0);
                }
                return 0;
#endif
            case wmi::completed:
                finishWmi();
                return 0;
            case kSettingsChanged:
                applySettings();
                return 0;
#ifdef EXT_RAINMETER
            case kRequestHistory:
                show();
                return 0;
            case kRequestStats:
                if (pref.skin && !refreshing) {
                    refreshing =
                        SetTimer(h, SkinRequestTimer, 100, nullptr) != 0;
                }
                return 0;
#endif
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
#ifdef EXT_RAINMETER
                if (a == SkinRequestTimer) {
                    refreshing = false;
                    deliveryRetries = 0;
                    deliver();
                }
                if (a == SkinRetryTimer) {
                    deliver();
                }
#endif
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
#ifdef EXT_LIMITED
#ifndef MONITOR_TEST
        helper.begin(notice);
#endif
#endif
        initStyle();
        BOOL yes = TRUE;
        DwmSetWindowAttribute(notice, DWMWA_USE_IMMERSIVE_DARK_MODE, &yes,
                              sizeof(yes));
        return true;
    }

    ~Output() {
#ifdef EXT_LIMITED
        helper.stop();
#endif
        reader.stop();
#ifdef EXT_RAINMETER
#ifndef MONITOR_TEST
        if (pref.skin && notice) {
            try {
                sendCounts(meter(), stats, false, false);
            } catch (...) {
            }
        }
#endif
#endif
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
