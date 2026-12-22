// The list of watched registry keys, and changes of synthetic keys in a private
// hive. Nothing is registered in the real registry.
#include "assembled.wh.cpp"
#include "../check.h"
using namespace monitor;
using S = std::wstring;

struct Path {
    HKEY root;
    REGSAM view;
    S path;
    Kind mode;
    std::vector<S> only;
};

struct Catalog {
    std::vector<std::unique_ptr<Path>> rows;

    void add(S path,
             Kind mode,
             HKEY root,
             REGSAM view,
             Group,
             S label,
             std::vector<S> only = {}) {
        CHECK(!label.empty());
        rows.push_back(std::make_unique<Path>(
            Path{root, view, std::move(path), mode, std::move(only)}));
    }

    void builtins() {
// The locations of List::system(), extracted by run.py.
#include "baseline.inc"
    }

    void verifyUnique() {
        std::set<S, NoCaseLess> keys;
        for (auto& e : rows) {
            CHECK(e->root == HKEY_LOCAL_MACHINE ||
                  e->root == HKEY_CURRENT_USER);
            S key = e->root == HKEY_LOCAL_MACHINE ? L"HKLM\\" : L"HKCU\\";
            if (e->view == KEY_WOW64_32KEY) {
                CHECK(e->path.starts_with(L"SOFTWARE\\"));
                key += L"SOFTWARE\\Wow6432Node\\" + e->path.substr(9);
            } else {
                key += e->path;
            }
            CHECK(keys.insert(key).second);
        }
    }
};

static void catalogTests() {
    Catalog c;
    c.builtins();
    CHECK(c.rows.size() == 72);
    unsigned icon = 0, vm = 0;
    for (auto& p : c.rows) {
        for (auto& name : p->only) {
            if (name != L"IconServiceLib" && name != L"VMApplet") {
                continue;
            }
            CHECK(p->root == HKEY_LOCAL_MACHINE && p->view == KEY_WOW64_64KEY &&
                  p->mode == Kind::Values);
            if (name == L"IconServiceLib") {
                ++icon;
                CHECK(p->path.ends_with(L"\\Windows"));
            } else {
                ++vm;
                CHECK(p->path.ends_with(L"\\Winlogon"));
            }
        }
    }
    CHECK(icon == 1 && vm == 1);
    // Whether the keys exist doesn't matter.
    catalog::install(c);
    CHECK(c.rows.size() == 72 + 64);
    size_t top = c.rows.size();
    catalog::install(c);
    CHECK(c.rows.size() == top && top + 3 <= watchLimit);
    c.verifyUnique();
    std::puts(
        "PASS catalog: 72 baseline registry keys, 64 additions, "
        "3 folders; unique and idempotent.");
}

static void writeFixture(HKEY app, int stage) {
    unsigned i = 0;
    catalog::visitAll([&](const catalog::Target& target) {
        S path = L"Fixture\\" + std::to_wstring(++i);
        HKEY key = nullptr;
        CHECK(RegOpenKeyExW(app, path.c_str(), 0, KEY_ALL_ACCESS, &key) ==
              ERROR_SUCCESS);
        if (stage == 3 && target.only.empty()) {
            RegCloseKey(key);
            return;
        }
        if (target.mode == Kind::Subkeys) {
            if (stage == 2 && target.only.empty()) {
                CHECK(RegDeleteKeyW(key, L"MockChild") == ERROR_SUCCESS);
                RegCloseKey(key);
                return;
            }
            HKEY child = nullptr;
            CHECK(RegCreateKeyExW(key, L"MockChild", 0, nullptr, 0,
                                  KEY_ALL_ACCESS, nullptr, &child,
                                  nullptr) == ERROR_SUCCESS);
            RegCloseKey(key);
            key = child;
        } else {
            CHECK(target.mode == Kind::Values);
        }
        // Private hive, synthetic values only. Test the actual selected names
        // including the unnamed default. Keep the IFEO child on field removal.
        PCWSTR field = target.only.empty() || stage == 3
                           ? L"Mock"
                           : target.only.front().c_str();
        if (stage == 2) {
            CHECK(RegDeleteValueW(key, field) == ERROR_SUCCESS);
        } else {
            DWORD number = DWORD(stage + 1);
            CHECK(RegSetValueExW(key, field, 0, REG_DWORD, (BYTE*)&number,
                                 sizeof(number)) == ERROR_SUCCESS);
        }
        RegCloseKey(key);
    });
}

// Check each selected field independently, especially the second and third
// fields of a filtered subkey. No live registry path is used as a fixture.
static void selectedFields(HKEY app) {
    Catalog c;
    c.builtins();
    catalog::install(c);
    unsigned index = 0, checked = 0;
    for (const auto& t : c.rows) {
        if (t->only.empty()) {
            continue;
        }
        S path = L"Selected\\" + std::to_wstring(++index);
        HKEY parent = nullptr, fieldKey = nullptr;
        CHECK(RegCreateKeyExW(app, path.c_str(), 0, nullptr, 0, KEY_ALL_ACCESS,
                              nullptr, &parent, nullptr) == ERROR_SUCCESS);
        if (t->mode == Kind::Subkeys) {
            CHECK(RegCreateKeyExW(parent, L"Sample", 0, nullptr, 0,
                                  KEY_ALL_ACCESS, nullptr, &fieldKey,
                                  nullptr) == ERROR_SUCCESS);
        } else {
            CHECK(t->mode == Kind::Values);
            fieldKey = parent;
        }
        Watch test(path, t->mode, app, 0, Extensions, L"Test", t->only);
        auto sample = [&]() {
            Map entries;
            Hidden denied;
            CHECK(test.readKey(parent, entries, denied) && denied.empty() &&
                  !test.partial);
            return entries;
        };
        auto write = [&](const S& name, DWORD n) {
            CHECK(RegSetValueExW(fieldKey, name.c_str(), 0, REG_DWORD,
                                 (BYTE*)&n, sizeof(n)) == ERROR_SUCCESS);
        };
        write(L"Unrelated", 7);
        CHECK(sample().empty());
        for (auto& name : t->only) {
            const auto& id = t->mode == Kind::Subkeys ? S(L"Sample") : name;
            write(name, 1);
            const auto a = sample();
            CHECK(a.size() == 1 && a.contains(id) && a.at(id).relevant);
            write(L"Unrelated", 8);
            CHECK(sample().at(id).rev == a.at(id).rev);
            write(name, 2);
            CHECK(sample().at(id).rev != a.at(id).rev);
            CHECK(RegDeleteValueW(fieldKey, name.c_str()) == ERROR_SUCCESS &&
                  sample().empty());
            ++checked;
        }
        if (fieldKey != parent) {
            RegCloseKey(fieldKey);
        }
        RegCloseKey(parent);
    }
    CHECK(index == 12 && checked == 29);
    std::printf(
        "PASS selected fields: %u fields across %u mock keys, removal and "
        "ignored sibling data.\n",
        checked, index);
}

static void privateFixture() {
    wchar_t path[MAX_PATH]{};
    const DWORD length = GetTempPathW(MAX_PATH, path);
    CHECK(length && length < MAX_PATH);
    S hive = S(path) + L"startup-change-monitor-" +
             std::to_wstring(GetCurrentProcessId()) + L"-" +
             std::to_wstring(GetTickCount64()) + L".hiv";
    CHECK(GetFileAttributesW(hive.c_str()) == INVALID_FILE_ATTRIBUTES &&
          GetLastError() == ERROR_FILE_NOT_FOUND);
    HKEY app = nullptr;
    CHECK(RegLoadAppKeyW(hive.c_str(), &app, KEY_ALL_ACCESS, REG_PROCESS_APPKEY,
                         0) == ERROR_SUCCESS &&
          app);
    selectedFields(app);
    auto cancel = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    CHECK(cancel);
    {
        List list;
        auto create = [&](const S& name) {
            HKEY k = nullptr;
            CHECK(RegCreateKeyExW(app, name.c_str(), 0, nullptr, 0,
                                  KEY_ALL_ACCESS, nullptr, &k,
                                  nullptr) == ERROR_SUCCESS);
            RegCloseKey(k);
        };
        create(L"Fixture\\Baseline");
        for (unsigned i = 0; i < 75; i++) {
            list.add(L"Fixture\\Baseline", Kind::Values, app);
        }
        unsigned index = 0;
        catalog::visitAll([&](const catalog::Target& t) {
            S p = L"Fixture\\" + std::to_wstring(++index);
            create(p);
            list.add(p, t.mode, app, 0, t.group, t.label, t.only);
            CHECK(list.rows.back()->shared && list.rows.back()->live);
        });
        CHECK(index == 64 && list.rows.size() == 139 && !list.stats.errors);
        writeFixture(app, 3);
        loop(
            list, cancel, [](const Stats&, unsigned, unsigned, unsigned) {},
            1250);
        CHECK(list.stats.latest.empty() && !list.stats.errors);
        for (int i = 0; i < 4; ++i) {
            writeFixture(app, i == 3 ? 2 : std::min(i, 1));
            loop(
                list, cancel, [](const Stats&, unsigned, unsigned, unsigned) {},
                1250);
            CHECK(list.stats.adds == 64 &&
                  list.stats.changed == (i == 0 ? 0u : 64u));
            CHECK(list.stats.removed == (i == 3 ? 64u : 0u));
            CHECK(!list.stats.partial && !list.stats.errors);
        }
        CHECK(list.stats.kinds[Extensions] == 186 &&
              list.stats.kinds[Login] == 6 && list.stats.latest.size() == 100);
        writeFixture(app,
                     0);  // test shutdown while additional waits are queued
    }
    CloseHandle(cancel);
    RegCloseKey(app);
    for (auto suffix : {L"", L".LOG1", L".LOG2"}) {
        auto f = hive + suffix;
        if (GetFileAttributesW(f.c_str()) != INVALID_FILE_ATTRIBUTES) {
            CHECK(DeleteFileW(f.c_str()));
        }
    }
    std::puts(
        "PASS private AppKey: 139 watches, 64 added, 64 changed, 64 same-byte "
        "rewrites silent, 64 removed, ignored unrelated fields and pending "
        "shutdown.");
}

int wmain() {
    g_japanese = true;
    catalogTests();
    privateFixture();
}
