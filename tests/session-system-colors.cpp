#include "../mods/session-system-colors.wh.cpp"
#include "check.h"

int main() {
    CHECK(ThemeFileMatches(L"C:\\Themes\\mytheme.msstyles", L"mytheme"));
    CHECK(ThemeFileMatches(L"MYTHEME-compact.msstyles", L"mytheme"));
    CHECK(ThemeFileMatches(L"anything.msstyles", L""));
    CHECK(ThemeFileMatches(L"mytheme.msstyles", L"mytheme.msstyles"));
    CHECK(!ThemeFileMatches(L"mythemes.msstyles", L"mytheme"));
    CHECK(!ThemeFileMatches(L"C:\\mytheme\\aero.msstyles", L"mytheme"));
    CHECK(!ThemeFileMatches(L"my", L"mytheme"));
    CHECK(!ParseColor(L"") && !ParseColor(L"#12345"));
    CHECK(ParseColor(L"#3A6EA5") == RGB(0x3A, 0x6E, 0xA5));

    const Colors initial = {0xFFFFFF, 0, 0xF0F0F0, 0, 0xD77800, 0xFFFFFF};
    const WantedColors wanted = {1, 2, 3, 4, 5, std::nullopt};
    const Colors applied = {1, 2, 3, 4, 5, initial[5]};

    int calls = 0;
    Colors screen = initial;
    auto write = [&](const Colors& colors) {
        calls++;
        screen = colors;
        return true;
    };
    auto fail = [](const Colors&) { return false; };

    Palette palette;
    CHECK(palette.Restore(screen, fail));
    CHECK(!palette.Apply(screen, wanted, fail) && !palette.IsApplied());
    CHECK(palette.Apply(screen, wanted, write));
    CHECK(screen == applied && calls == 1);
    CHECK(palette.Apply(screen, wanted, write) && calls == 1);
    CHECK(!palette.Restore(screen, fail) && palette.IsApplied());
    CHECK(palette.Restore(screen, write) && screen == initial);

    // Colors changed by another program are kept.
    CHECK(palette.Apply(screen, wanted, write));
    screen[4] = 123;
    CHECK(palette.Apply(screen, wanted, write) && screen == applied);
    screen[2] = 456;
    Colors expected = initial;
    expected[4] = 123;
    expected[2] = 456;
    CHECK(palette.Restore(screen, write) && screen == expected);

    // Nothing to do if the colors are the wanted ones already.
    CHECK(palette.Apply(applied, wanted, fail) && !palette.IsApplied());

    screen = initial;
    CHECK(palette.Apply(screen, wanted, write));
    palette.Forget();
    CHECK(palette.Restore(screen, fail));
}
