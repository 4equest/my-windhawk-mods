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
