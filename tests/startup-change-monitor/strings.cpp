// The string table in both languages, and the filter file in a temporary
// folder.
#include "assembled.wh.cpp"
#include "../check.h"

using namespace monitor;

static bool isJapanese(wchar_t c) {
    return (c >= 0x3000 && c <= 0x30ff) || (c >= 0x4e00 && c <= 0x9fff) ||
           (c >= 0xff00 && c <= 0xffef);
}

static unsigned placeholders(const std::wstring& text) {
    unsigned count = 0;
    for (size_t pos = 0; (pos = text.find(L"{}", pos)) != std::wstring::npos;
         pos += 2) {
        ++count;
    }
    return count;
}

static int width(const std::wstring& text, PCWSTR family, int size) {
    HDC dc = GetDC(nullptr);
    HFONT font =
        CreateFontW(-size, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, family);
    HGDIOBJ old = SelectObject(dc, font);
    SIZE extent{};
    CHECK(GetTextExtentPoint32W(dc, text.c_str(), int(text.size()), &extent));
    SelectObject(dc, old);
    DeleteObject(font);
    ReleaseDC(nullptr, dc);
    return extent.cx;
}

static void checkTable() {
    for (const auto& item : kStrings) {
        const std::wstring en = item.en, ja = item.ja;
        CHECK(std::none_of(en.begin(), en.end(), isJapanese));
        const bool same = item.id == Str::DirectShow || item.id == Str::ScopePc;
        CHECK((en == ja) == same);
        // "Counts" and similar strings have no other text to compare.
        const bool latin = same || item.id == Str::ScopePc32;
        CHECK(latin || std::any_of(ja.begin(), ja.end(), isJapanese));
        CHECK(placeholders(en) == placeholders(ja));
        // Menus and rules are separated by tabs and lines.
        CHECK(en.find(L'\t') == std::wstring::npos &&
              ja.find(L'\t') == std::wstring::npos);
    }

    // One line of the status bar, at the default window width.
    for (Str id :
         {Str::CannotSave, Str::CannotFilter, Str::CannotFindKey,
          Str::RemovedKey, Str::UnsafeKeyName, Str::MissingKey, Str::ParentKey,
          Str::CannotFindUser, Str::StartupMissing, Str::CannotOpenStartup,
          Str::RemovedStartup, Str::CannotSelectStartup, Str::RemovedTask,
          Str::SelectTask, Str::SelectKey, Str::SelectWmi}) {
        for (bool japanese : {false, true}) {
            g_japanese = japanese;
            const int size =
                width(Tr(id), japanese ? L"Yu Gothic UI" : L"Segoe UI", 13);
            if (size > 404) {
                printf("%ls: %d px\n", japanese ? L"ja" : L"en", size);
                printf("string %d is too long\n", int(id));
                CHECK(false);
            }
        }
    }

    g_japanese = false;
    CHECK(Format(Str::Entry, {L"{}"}) == L"Entry {}");
    CHECK(counts(1, 2, 3) == L"Added 1    Changed 2    Removed 3");
    g_japanese = true;
    CHECK(counts(1, 2, 3) == L"追加 1    変更 2    削除 3");
    puts("PASS string table");
}

// Every hint and row of the window, without any Japanese text in English.
static void checkWindow() {
    for (bool japanese : {false, true}) {
        g_japanese = japanese;
        List list;
        auto& stats = list.stats;
        Destination key{Kind::Values, LR"(SOFTWARE\Example)", {}, true, false,
                        true};
        Destination service{
            Kind::Services, LR"(SYSTEM\Example)", {}, false, false, true};
        Destination startup{Kind::Startup, LR"(C:\Example)", {}, true, false,
                            true};
        Destination task{Kind::Tasks, L"Tasks", {}, false, false, true};
        Destination wmi;
        wmi.wmi = 1;
        stats.label(L"", Login, 0, L"", nullptr, &key);
        stats.label(L"Example", Services, 1, L"", nullptr, &service);
        stats.label(L"Example", Drivers, 2, L"", nullptr, &service);
        stats.label(L"Example.lnk", Login, 0, L"", nullptr, &startup);
        stats.label(LR"(Microsoft\Windows\Example)", Tasks, 1, L"", nullptr,
                    &task);
        stats.label(Format(Str::Entry, {L"1"}), Extensions, 0, wmi::label(1),
                    nullptr, &wmi);
        stats.partial = stats.excluded = stats.wmiLimited = 1;
        auto watch =
            std::make_unique<Watch>(L"Tasks", Kind::Tasks, nullptr, 0, Tasks);
        watch->partial = true;
        watch->hidden.push_back(L"Example\\");
        list.rows.push_back(std::move(watch));

        Prefs prefs;
        prefs.tray = false;
        Output output(list, prefs);
        CHECK(output.init());
        std::wstring all = output.warning();
        for (int hit = Output::FilterButton; hit < int(stats.latest.size());
             ++hit) {
            all += output.hint(hit);
        }
        CHECK(all.find(L"{}") == std::wstring::npos);
        CHECK(std::any_of(all.begin(), all.end(), isJapanese) == japanese);
    }
    puts("PASS window text");
}

static void checkFilterFile() {
    WCHAR base[MAX_PATH]{};
    const DWORD length = GetTempPathW(MAX_PATH, base);
    CHECK(length && length < MAX_PATH);
    const std::wstring root = std::wstring(base) + L"startup-change-monitor-" +
                              std::to_wstring(GetCurrentProcessId());
    const std::wstring folder = root + L"\\mod-storage";
    filterFile::path = folder + L"\\Filters.tsv";

    RuleSet rules{L"unchanged"};
    CHECK(filterFile::load(rules) && rules.empty());
    CHECK(GetFileAttributesW(root.c_str()) == INVALID_FILE_ATTRIBUTES);

    const RuleSet one{L"changed\tTask\t\\Example\\更新"};
    RuleSet two = one;
    two.insert(L"added\tHKCU64\tSOFTWARE\\Example\tApp");
    CHECK(std::all_of(two.begin(), two.end(), matching::valid));
    CHECK(filterFile::save({}, one));
    CHECK(filterFile::load(rules) && rules == one);
    CHECK(!filterFile::save({}, two));  // changed by someone else
    CHECK(filterFile::save(one, two));
    CHECK(filterFile::load(rules) && rules == two);

    // The temporary file of another writer is left alone, but one that a crash
    // left behind doesn't prevent saving.
    const std::wstring temporary = filterFile::path + L".tmp";
    HANDLE file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr,
                              CREATE_NEW, 0, nullptr);
    CHECK(file != INVALID_HANDLE_VALUE);
    CHECK(!filterFile::save(two, one));
    CloseHandle(file);
    CHECK(filterFile::save(two, one) && filterFile::save(one, two));
    CHECK(GetFileAttributesW(temporary.c_str()) == INVALID_FILE_ATTRIBUTES);

    CHECK(
        SetFileAttributesW(filterFile::path.c_str(), FILE_ATTRIBUTE_READONLY));
    CHECK(!filterFile::save(two, one));
    CHECK(SetFileAttributesW(filterFile::path.c_str(), FILE_ATTRIBUTE_NORMAL));

    file = CreateFileW(filterFile::path.c_str(), GENERIC_WRITE, 0, nullptr,
                       TRUNCATE_EXISTING, 0, nullptr);
    CHECK(file != INVALID_HANDLE_VALUE);
    DWORD written = 0;
    CHECK(WriteFile(file, "\xff\xfe", 2, &written, nullptr) && written == 2);
    CloseHandle(file);
    CHECK(!filterFile::load(rules) && rules == two);

    CHECK(DeleteFileW(filterFile::path.c_str()));
    CHECK(RemoveDirectoryW(folder.c_str()) && RemoveDirectoryW(root.c_str()));
    puts("PASS filter file");
}

int main() {
    checkTable();
    checkWindow();
    checkFilterFile();
}
