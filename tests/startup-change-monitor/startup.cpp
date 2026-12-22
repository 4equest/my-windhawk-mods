// Startup folders: two temporary folders stand in for the real ones.
#include "assembled.wh.cpp"
#include "../check.h"
using namespace monitor;
using S = std::wstring;

static void reserveDirectSlots(List& l) {
    for (size_t i = 0; i < directCount; ++i) {
        l.rows.push_back(
            std::make_unique<Watch>(L"dummy", Kind::Values, nullptr, 0, Login));
    }
}

static void addFolder(List& l, const S& p, bool common) {
    l.add(p, Kind::Startup, nullptr, 0, Login,
          common ? L"共通 スタートアップ" : L"個人 スタートアップ", {}, common);
}

static const S fixtureBase = [] {
    WCHAR path[MAX_PATH]{};
    const DWORD n = GetTempPathW(MAX_PATH, path);
    CHECK(n && n < MAX_PATH);
    return S(path) + L"startup-change-monitor-";
}();

static void change(const S& path, bool create) {
    CHECK(path.starts_with(fixtureBase));
    auto f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
                         create ? CREATE_NEW : OPEN_EXISTING,
                         FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(f != INVALID_HANDLE_VALUE);
    DWORD bytes = 0;
    const char* data = create ? "setup" : "updated";
    CHECK(WriteFile(f, data, DWORD(std::strlen(data)), &bytes, nullptr) &&
          bytes == std::strlen(data));
    CHECK(CloseHandle(f));
}

static void erase(const S& path) {
    CHECK(path.starts_with(fixtureBase));
    CHECK(DeleteFileW(path.c_str()));
}

static void isolated(bool both) {
    const S run = fixtureBase + (both ? L"together-" : L"separate-") +
                  std::to_wstring(GetCurrentProcessId());
    const S name = L"Fixture Example.lnk";
    const S dirs[] = {run + L"\\U", run + L"\\M"};
    CHECK(CreateDirectoryW(run.c_str(), nullptr));
    HANDLE stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    CHECK(stop);
    {
        List l;
        reserveDirectSlots(l);
        for (int i = 0; i < 2; ++i) {
            CHECK(CreateDirectoryW(dirs[i].c_str(), nullptr));
            change(dirs[i] + L"\\baseline.mock", true);
            addFolder(l, dirs[i], i);
            auto& w = *l.rows.back();
            CHECK(w.pooled && w.shared && w.initialized && w.live &&
                  !w.partial && !w.retry);
            CHECK(w.state.size() == 1 && !l.stats.adds && !l.stats.changed &&
                  !l.stats.removed);
            CHECK(domain(w) == (i ? L"MStartupFolder" : L"UStartupFolder"));
            change(dirs[i] + L"\\desktop.ini", true);
        }
        loop(l, stop, [](const Stats&, unsigned, unsigned, unsigned) {}, 800);
        CHECK(l.stats.latest.empty() && !l.stats.errors && !l.stats.partial);
        for (int k = 0; k < (both ? 1 : 2); ++k) {
            for (unsigned act = 0; act < 3; ++act) {
                unsigned delta = both ? 2 : 1;
                for (int i = k; i < k + delta; ++i) {
                    auto p = dirs[i] + L"\\" + name;
                    if (act == 2) {
                        erase(p);
                    } else {
                        change(p, act == 0);
                    }
                }
                unsigned seen = 0;
                loop(
                    l, stop,
                    [&](const Stats& s, unsigned a, unsigned c, unsigned r) {
                        if (!a && !c && !r) {
                            return;
                        }
                        const unsigned v[] = {a, c, r};
                        CHECK(v[act] == delta && a + c + r == delta &&
                              s.latest.size() >= delta);
                        for (unsigned i = 0; i < delta; ++i) {
                            const auto& row = s.latest[i];
                            CHECK(row.group == Login && row.actionId == act &&
                                  row.name == name);
                            CHECK(row.dest.valid &&
                                  row.dest.mode == Kind::Startup &&
                                  row.dest.key == name);
                            CHECK(
                                row.dest.path ==
                                dirs[row.source == L"共通 スタートアップ" ? 1
                                                                          : 0]);
                            CHECK(location(row) ==
                                  row.dest.path + L"\\" + name);
                            if (row.source == L"個人 スタートアップ") {
                                seen |= 1;
                            } else if (row.source == L"共通 スタートアップ") {
                                seen |= 2;
                            } else {
                                CHECK(false);
                            }
                        }
                    },
                    825);
                CHECK(seen == (both ? 3 : 1u << k));
            }
        }
        CHECK(l.stats.adds == 2 && l.stats.changed == 2 &&
              l.stats.removed == 2 && l.stats.kinds[Login] == 6 &&
              l.stats.latest.size() == 6 && !l.stats.errors &&
              !l.stats.partial && !l.stats.excluded);
        std::printf(
            "isolated %s: personal +1 ~1 -1, common +1 ~1 -1, 6 history rows, "
            "limited=0, errors=0\n",
            both ? "simultaneous same name" : "independent same name");
    }
    CHECK(CloseHandle(stop));
    for (auto& d : dirs) {
        erase(d + L"\\desktop.ini");
        erase(d + L"\\baseline.mock");
        CHECK(RemoveDirectoryW(d.c_str()));
    }
    CHECK(RemoveDirectoryW(run.c_str()));
}

int wmain() {
    g_japanese = true;
    isolated(false);
    isolated(true);
    std::puts("PASS");
}
