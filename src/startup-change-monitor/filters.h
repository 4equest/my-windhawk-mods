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
#ifndef MONITOR_TEST
        if (!temp && !filterFile::save(rules, next)) {
            return false;
        }
#endif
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
