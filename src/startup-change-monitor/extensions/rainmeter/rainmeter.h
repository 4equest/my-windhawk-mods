// Sends the counters and the five latest changes to one Rainmeter skin, as
// !SetVariable bangs. Everything but the entry name is a fixed string, and the
// name is sent only if it's plain text.
std::wstring skinClock(unsigned seconds) {
    WCHAR time[10]{};
    swprintf_s(time, L"%02u:%02u:%02u", seconds / 3600 % 24, seconds / 60 % 60,
               seconds % 60);
    return time;
}

PCWSTR skinSource(const Row& row) {
    if (row.group == Tasks) {
        return TaskAreaName(row.taskArea);
    }
    return row.dest.wmi >= 0 ? L"WMI" : GroupName(row.group);
}

std::wstring skinName(const Row& row, bool showNames) {
    constexpr Str generic[] = {Str::LogonItem, Str::TaskItem, Str::ServiceItem,
                               Str::DriverItem, Str::ExtensionItem};
    const auto fallback = Tr(generic[row.group]);
    if (!showNames || !row.exactName) {
        return fallback;
    }
    auto id = row.name;
    // WMI entries only have a serial number.
    if (row.dest.wmi >= 0) {
        return id;
    }
    if (row.group == Login && id.size() > 4 &&
        !_wcsicmp(id.c_str() + id.size() - 4, L".lnk")) {
        id.resize(id.size() - 4);
    }
    // One identifier with optional word spaces. Reject the entire value rather
    // than splicing together fragments of commands, paths, formulas, or
    // variable references.
    if (id.empty() || id.size() > 48 || id.front() == L'-' ||
        id.back() == L'-') {
        return fallback;
    }
    auto word = [](WCHAR ch) {
        return (ch >= L'0' && ch <= L'9') || (ch >= L'A' && ch <= L'Z') ||
               (ch >= L'a' && ch <= L'z') || (ch >= 0x3041 && ch <= 0x3096) ||
               (ch >= 0x30a1 && ch <= 0x30fa) || ch == 0x30fc ||
               (ch >= 0x4e00 && ch <= 0x9fff);
    };
    for (size_t i = 0; i < id.size(); ++i) {
        auto ch = id[i];
        if (word(ch) || ch == L'_' || ch == L'-') {
            continue;
        }
        if (ch == L' ' && i && i + 1 < id.size() && word(id[i - 1]) &&
            word(id[i + 1])) {
            continue;
        }
        return fallback;
    }
    return id;
}

std::wstring counters(const Stats& stats, bool showNames, bool active = true) {
    const auto log = stats.history();
    const std::wstring target = L" \"@RAINMETER_CONFIG@\"]";
    std::wstring cmd;
    cmd.reserve(1800);
    auto set = [&](PCWSTR key, const std::wstring& value) {
        cmd += std::wstring(L"[!SetVariable ") + key + L" " + value + target;
    };
    auto count = [&](PCWSTR key, unsigned n) {
        set(key, active ? std::to_wstring(n) : L"—");
    };
    count(L"Added", stats.added());
    count(L"Edited", stats.edited());
    count(L"Removed", stats.deleted());
    count(L"Login", stats.visible(Login));
    count(L"Tasks", stats.visible(Tasks));
    count(L"Services", stats.visible(Services) + stats.visible(Drivers));
    count(L"Extensions", stats.visible(Extensions));
    count(L"Limited", stats.partial + stats.excluded);
    constexpr size_t slots = 5;
    const auto rows = active ? std::min(slots, log.size()) : 0;
    set(L"Rows", std::to_wstring(rows));
    for (size_t i = 0; i < slots; ++i) {
        const auto slot = std::to_wstring(i + 1);
        auto field = [&](PCWSTR key, const std::wstring& value) {
            // Quoted empty arguments clear old rows on a fresh monitoring
            // session.
            cmd += std::wstring(L"[!SetVariable Log") + key + slot + L" \"" +
                   value + L"\"" + target;
        };
        std::wstring time, action, name, source;
        if (i < rows) {
            const auto& row = log[i];
            time = skinClock(row.seconds);
            action = ActionName(row.actionId);
            name = skinName(row, showNames);
            source = skinSource(row);
        }
        field(L"Time", time);
        field(L"Act", action);
        field(L"Name", name);
        field(L"Src", source);
    }
    return cmd + L"[!UpdateMeter *" + target + L"[!Redraw" + target;
}

constexpr PCWSTR meterImage = L"@RAINMETER_EXE@";
constexpr PCWSTR meterIni = L"@RAINMETER_INI@";

bool validMeterOwner(DWORD skin, DWORD control, PCWSTR image) {
    return skin && skin == control && image &&
           CompareStringOrdinal(image, -1, meterImage, -1, TRUE) == CSTR_EQUAL;
}

DWORD ownerOf(HWND h) {
    DWORD pid = 0;
    return h && GetWindowThreadProcessId(h, &pid) ? pid : 0;
}

HWND meter() {
    auto skin = FindWindowW(L"RainmeterMeterWindow", meterIni);
    auto pid = ownerOf(skin);
    if (!pid) {
        return nullptr;
    }
    auto process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process) {
        return nullptr;
    }
    WCHAR image[MAX_PATH]{};
    DWORD size = MAX_PATH;
    bool ok = QueryFullProcessImageNameW(process, 0, image, &size) != FALSE;
    CloseHandle(process);
    if (!ok) {
        return nullptr;
    }
    HWND control = nullptr;
    while ((control = FindWindowExW(nullptr, control, L"DummyRainWClass",
                                    L"Rainmeter control window"))) {
        if (validMeterOwner(pid, ownerOf(control), image) &&
            ownerOf(skin) == pid) {
            return control;
        }
    }
    return nullptr;
}

bool sendCounts(HWND h,
                const Stats& stats,
                bool showNames,
                bool active = true) {
    if (!h) {
        return false;
    }
#ifdef MONITOR_TEST
    // Tests may only send to their own process.
    if (ownerOf(h) != GetCurrentProcessId()) {
        return false;
    }
#endif
    auto msg = counters(stats, showNames, active);
    COPYDATASTRUCT data{1, (DWORD)((msg.size() + 1) * sizeof(WCHAR)),
                        msg.data()};
    DWORD_PTR answer{};
    return SendMessageTimeoutW(h, WM_COPYDATA, 0,
                               reinterpret_cast<LPARAM>(&data),
                               SMTO_ABORTIFHUNG | SMTO_ERRORONEXIT | SMTO_BLOCK,
                               250, &answer) != 0;
}
