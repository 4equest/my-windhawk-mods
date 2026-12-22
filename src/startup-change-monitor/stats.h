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
#ifdef EXT_LIMITED
    unsigned protectedMask = 0;
#endif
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
