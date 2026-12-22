#include "../mods/startallback-taskbar-gaps.wh.cpp"
#include "check.h"

void TestRegion(Shape shape) {
    Region region(CreateShapeRegion(shape));
    CHECK(region.h);
    for (int y = 0; y < shape.height; y++) {
        for (int x = 0; x < shape.width; x++) {
            bool inside = x < shape.left ||
                          (x >= shape.begin && x < shape.end) ||
                          x >= shape.right;
            CHECK(inside == !!PtInRegion(region.h, x, y));
        }
    }
    CHECK(!PtInRegion(region.h, -1, 0));
    CHECK(!PtInRegion(region.h, shape.width, shape.height - 1));
}

void TestGeometry() {
    CHECK(IsButtonRole(ROLE_SYSTEM_PUSHBUTTON));
    CHECK(IsButtonRole(ROLE_SYSTEM_BUTTONMENU));
    CHECK(IsButtonRole(ROLE_SYSTEM_SPLITBUTTON));
    CHECK(!IsButtonRole(ROLE_SYSTEM_SCROLLBAR));
    CHECK(!IsButtonRole(ROLE_SYSTEM_WINDOW));

    // Start button, a toolbar, the task buttons and the notification area.
    Layout primary{.bar = {0, 1380, 2560, 1440},
                   .start = 60,
                   .tray = 2029,
                   .hasStart = true,
                   .hasTray = true,
                   .controls = {{0, 60}, {62, 364}, {2029, 2560}}};
    Shape shape{};
    CHECK(PlanShape(primary, {955, 1604}, shape));
    CHECK((shape == Shape{2560, 60, 364, 955, 1604, 2029}));
    TestRegion(shape);
    CHECK(!PlanShape(primary, {60, 1604}, shape));
    CHECK(!PlanShape(primary, {955, 2088}, shape));
    CHECK(!PlanShape(primary, {0, 0}, shape));
    primary.controls[1].hi = 395;
    CHECK(PlanShape(primary, {955, 1604}, shape) && shape.left == 395);
    primary.controls.resize(1);
    CHECK(PlanShape(primary, {955, 1604}, shape) && shape.left == 60);
    // A control which overlaps the task buttons.
    primary.controls.push_back({830, 1100});
    CHECK(!PlanShape(primary, {955, 1604}, shape));

    // A monitor with negative coordinates.
    Layout secondary{.bar = {-1920, -50, 0, 0},
                     .start = -1870,
                     .tray = -441,
                     .hasStart = true,
                     .hasTray = true};
    CHECK(PlanShape(secondary, {-1230, -691}, shape));
    CHECK((shape == Shape{1920, 50, 50, 690, 1229, 1479}));
    TestRegion(shape);
    secondary.hasTray = false;
    CHECK(!PlanShape(secondary, {-1230, -691}, shape));
}

HWND g_taskbar;
int g_readFailures;
int g_makeFailures;
int g_writeFailures;

int WINAPI FailingRead(HWND window, HRGN region) {
    return g_readFailures > 0 ? (g_readFailures--, ERROR)
                              : GetWindowRgn(window, region);
}

HRGN FailingMake(Shape shape) {
    return g_makeFailures > 0 ? (g_makeFailures--, nullptr)
                              : CreateShapeRegion(shape);
}

int WINAPI FailingWrite(HWND window, HRGN region, BOOL redraw) {
    return g_writeFailures > 0 ? (g_writeFailures--, 0)
                               : SetWindowRgn(window, region, redraw);
}

void CheckRegion(const Shape* expected) {
    Region actual(CreateRectRgn(0, 0, 0, 0));
    int kind = GetWindowRgn(g_taskbar, actual.h);
    if (!expected) {
        CHECK(kind == ERROR);
        return;
    }
    Region wanted(CreateShapeRegion(*expected));
    CHECK(kind != ERROR && EqualRgn(actual.h, wanted.h));
}

void TestEvents() {
    HWND child = CreateWindowExW(0, L"STATIC", nullptr, WS_CHILD, 0, 0, 200, 60,
                                 g_taskbar, nullptr, nullptr, nullptr);
    CHECK(child && !IsOwnTaskbar(child));
    Handles known{g_taskbar};
    CHECK(IsRelevantEvent(known, EVENT_OBJECT_CREATE, child, OBJID_WINDOW));
    CHECK(
        IsRelevantEvent(known, EVENT_OBJECT_PARENTCHANGE, child, OBJID_WINDOW));
    CHECK(!IsRelevantEvent(known, EVENT_OBJECT_LOCATIONCHANGE, child,
                           OBJID_WINDOW));
    known.insert(child);
    CHECK(IsRelevantEvent(known, EVENT_OBJECT_LOCATIONCHANGE, child,
                          OBJID_WINDOW));
    CHECK(IsRelevantEvent(known, EVENT_OBJECT_REORDER, child, OBJID_CLIENT));
    CHECK(!IsRelevantEvent(known, EVENT_OBJECT_LOCATIONCHANGE, child,
                           OBJID_CARET));
    CHECK(DestroyWindow(child));
    CHECK(IsRelevantEvent(known, EVENT_OBJECT_DESTROY, child, OBJID_WINDOW));
}

void TestOwnership() {
    Shape initial{2560, 60, 364, 955, 1604, 2029};
    Shape updated{2560, 60, 410, 920, 1640, 2029};

    CheckRegion(nullptr);
    CHECK(SyncRegion(g_taskbar, &initial));
    CheckRegion(&initial);

    // The shell can discard the region when leaving full screen.
    SetWindowRgn(g_taskbar, nullptr, FALSE);
    CHECK(SyncRegion(g_taskbar, &updated));
    CheckRegion(&updated);
    SetWindowRgn(g_taskbar, nullptr, FALSE);
    CHECK(RestoreRegion(g_taskbar) && g_shapes.empty());
    CheckRegion(nullptr);

    RegionApi failing{FailingRead, FailingWrite, FailingMake};
    for (int* failures : {&g_readFailures, &g_makeFailures, &g_writeFailures}) {
        CHECK(SyncRegion(g_taskbar, &initial));
        *failures = 2;
        CHECK(RestoreRegion(g_taskbar, failing) && *failures == 0);
        CHECK(g_shapes.empty());
        CheckRegion(nullptr);
    }
    CHECK(SyncRegion(g_taskbar, &initial));
    g_writeFailures = 4;
    CHECK(!RestoreRegion(g_taskbar, failing) && g_writeFailures == 1);
    CHECK(g_shapes.contains(g_taskbar));
    CheckRegion(&initial);
    g_writeFailures = 0;

    // A region set by another program is kept.
    SetWindowRgn(g_taskbar, CreateShapeRegion(updated), FALSE);
    CHECK(RestoreRegion(g_taskbar) && g_shapes.empty());
    CheckRegion(&updated);
    g_readFailures = 1;
    CHECK(SyncRegion(g_taskbar, &initial, failing) && g_shapes.empty());
    CheckRegion(&updated);
    CHECK(SyncRegion(g_taskbar, &initial) && g_shapes.empty());
    CheckRegion(&updated);
}

int main() {
    TestGeometry();

    WNDCLASSW windowClass{.lpfnWndProc = DefWindowProcW,
                          .hInstance = GetModuleHandleW(nullptr),
                          .lpszClassName = L"Shell_SecondaryTrayWnd"};
    RegisterClassW(&windowClass);
    // Message-only, so that other programs don't find it.
    g_taskbar =
        CreateWindowExW(0, windowClass.lpszClassName, nullptr, 0, 0, 0, 2560,
                        60, HWND_MESSAGE, nullptr, nullptr, nullptr);
    CHECK(g_taskbar && IsOwnTaskbar(g_taskbar) && !IsOwnWindow(nullptr));
    TestEvents();
    TestOwnership();
    DestroyWindow(g_taskbar);
}
