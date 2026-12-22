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
