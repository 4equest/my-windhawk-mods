// Comparison of WMI snapshots. WMI itself is not used.
#include "assembled.wh.cpp"
#include "../check.h"
using namespace monitor;
using S = std::wstring;

static void testSnapshots() {
    using Stream = wmi::Stream;
    CHECK(Stream::state(WBEM_S_TIMEDOUT, 0, false) == Stream::Idle);
    CHECK(Stream::state(S_OK, 1, true) == Stream::Signal);
    CHECK(Stream::state(S_OK, 0, false) == Stream::Lost &&
          Stream::state(WBEM_S_FALSE, 0, false) == Stream::Lost);
    CHECK(Stream::state(E_ACCESSDENIED, 0, false) == Stream::Lost);
    Wmi reader;
    Stats stats;
    CHECK(!reader.start(nullptr) && reader.limited() == 3 && !reader.request());
    wmi::Snapshot mock{};
    for (auto& part : mock) {
        part.complete = true;
        part.rows = {{101, 1}, {102, 2}};
    }
    mock[0].complete = false;
    reader.merge(mock, stats);
    CHECK(reader.limited() == 1 && stats.latest.empty());
    mock[0].complete = true;
    reader.merge(mock, stats);
    CHECK(!reader.limited() && stats.latest.empty());
    mock[1].complete = false;
    mock[1].rows = {{103, 5}};
    mock[2].rows[101] = 99;
    reader.merge(mock, stats);
    CHECK(reader.limited() == 1 && stats.changed == 1 && stats.removed == 0 &&
          stats.adds == 0);
    mock[1].complete = true;
    mock[1].rows = {{101, 1}, {102, 2}};
    reader.merge(mock, stats);
    CHECK(!reader.limited() && stats.latest.size() == 1);
    mock[0].rows.erase(101);
    mock[1].rows[103] = 7;
    reader.merge(mock, stats);
    CHECK(stats.latest.size() == 3 && stats.adds == 1 && stats.changed == 1 &&
          stats.removed == 1);
    CHECK(stats.kinds[Extensions] == 3 &&
          stats.latest[0].source == wmi::label(1));
    for (auto& row : stats.latest) {
        CHECK(row.name.starts_with(L"登録 "));
    }
    for (auto& p : mock) {
        p.complete = false;
        p.rows.clear();
    }
    reader.merge(mock, stats);
    CHECK(stats.latest.size() == 3 && reader.limited() == 3);
    // Transient local variants, never written to the WMI repository.
    wmi::Value v;
    v.v.vt = VT_BSTR;
    v.v.bstrVal = SysAllocString(L"A");
    uint64_t h = 0, h2 = 0;
    CHECK(wmi::property(v.v, h));
    v.v.bstrVal[0] = L'B';
    CHECK(wmi::property(v.v, h2) && h2 != h);
    wmi::Value a;
    a.v.vt = VT_ARRAY | VT_UI1;
    a.v.parray = SafeArrayCreateVector(VT_UI1, 0, 3);
    CHECK(a.v.parray && wmi::property(a.v, h));
    LONG slot = 1;
    BYTE b = 17;
    CHECK(SUCCEEDED(SafeArrayPutElement(a.v.parray, &slot, &b)));
    CHECK(wmi::property(a.v, h2) && h2 != h);
    std::puts(
        "PASS isolated WMI diff, partial and failed reads, baseline recovery, "
        "anonymous labels, property revisions");
}

int main() {
    g_japanese = true;
    testSnapshots();
}
