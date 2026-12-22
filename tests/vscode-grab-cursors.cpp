#include "../mods/vscode-grab-cursors.wh.cpp"
#include "check.h"

HCURSOR g_current;

HCURSOR WINAPI FakeSetCursor(HCURSOR cursor) {
    HCURSOR previous = g_current;
    g_current = cursor;
    return previous;
}

int main() {
    SetCursor_Original = FakeSetCursor;
    g_cursorSize = 32;
    int size = CursorSizeForCurrentMonitor();
    CHECK(size >= 32);

    auto handle = [](UINT_PTR value) {
        return reinterpret_cast<HCURSOR>(value);
    };
    g_hands[0].original = handle(1);
    g_hands[0].file = L"open.cur";
    g_hands[0].replacements[size] = handle(11);
    g_hands[1].original = handle(2);

    CHECK(!SetCursor_Hook(handle(1)) && g_current == handle(11));
    // The caller sees its own cursor, and can pass a replacement back.
    CHECK(SetCursor_Hook(handle(11)) == handle(1) && g_current == handle(11));
    CHECK(SetCursor_Hook(handle(2)) == handle(1) && g_current == handle(2));
    CHECK(SetCursor_Hook(handle(3)) == handle(2) && g_current == handle(3));
    CHECK(SetCursor_Hook(nullptr) == handle(3) && !g_current);

    // A file which can't be loaded keeps the original cursor.
    g_hands[1].file = L"Z:\\missing\\closed.cur";
    SetCursor_Hook(handle(2));
    CHECK(g_current == handle(2));

    // The standard Windows file has several sizes.
    std::wstring file =
        ExpandPath(L"\"%SystemRoot%\\Cursors\\aero_arrow.cur\"");
    CHECK(file.front() != L'"' && file.back() != L'"');
    for (int wanted : {32, 48, 77}) {
        HCURSOR cursor = LoadUnscaledCursor(file.c_str(), wanted);
        ICONINFO info;
        BITMAP mask;
        CHECK(cursor && GetIconInfo(cursor, &info));
        CHECK(GetObjectW(info.hbmMask, sizeof(mask), &mask));
        CHECK(mask.bmWidth == wanted);
        DeleteObject(info.hbmMask);
        DeleteObject(info.hbmColor);
        DestroyCursor(cursor);
    }
    CHECK(ExpandPath(L"%SystemRoot%\\a.cur").find(L'%') == std::wstring::npos);
}
