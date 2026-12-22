// Read-only snapshots of the WMI event subscriptions, and a temporary event
// stream that tells when to take the next one. Nothing in WMI is modified.
namespace wmi {
constexpr UINT completed = WM_APP + 73;
constexpr DWORD period = 5 * 60 * 1000;
constexpr ULONGLONG minimumDelay = 10000;
constexpr PCWSTR types[] = {L"__EventFilter", L"__EventConsumer",
                            L"__FilterToConsumerBinding"};
constexpr size_t count = 3;

PCWSTR label(size_t index) {
    constexpr Str names[] = {Str::WmiFilter, Str::WmiConsumer, Str::WmiBinding};
    return Tr(names[index]);
}

using Rows =
    std::map<uint64_t, uint64_t>;  // opaque local identity -> property revision

struct Part {
    Rows rows;
    bool complete = false;
};

using Snapshot = std::array<Part, count>;

template <class T>
struct Ref {
    T* p = nullptr;

    ~Ref() {
        if (p) {
            p->Release();
        }
    }
};

struct Text {
    BSTR p = nullptr;

    ~Text() { SysFreeString(p); }
};

struct Value {
    VARIANT v{};

    ~Value() { VariantClear(&v); }
};

struct Com {
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    bool enabled =
        SUCCEEDED(hr) && SUCCEEDED(CoEnableCallCancellation(nullptr));

    ~Com() {
        if (enabled) {
            CoDisableCallCancellation(nullptr);
        }
        if (SUCCEEDED(hr)) {
            CoUninitialize();
        }
    }
};

inline uint64_t mix(uint64_t a, uint64_t b) {
    return (a * 1099511628211ull) ^ b;
}

static bool textRevision(BSTR s, uint64_t& h) {
    const UINT bytes = SysStringByteLen(s);
    if (bytes > 4 * 1024 * 1024) {
        return false;
    }
    h = mix(h, fingerprint(reinterpret_cast<const BYTE*>(s), bytes, bytes));
    return true;
}

static bool property(VARIANT& v, uint64_t& h) {
    h = v.vt;
    switch (v.vt) {
        case VT_EMPTY:
        case VT_NULL:
            return true;
        case VT_BSTR:
            return textRevision(v.bstrVal, h);
        case VT_BOOL:
            h = mix(h, static_cast<unsigned short>(v.boolVal));
            return true;
        case VT_I1:
        case VT_UI1:
            h = mix(h, v.bVal);
            return true;
        case VT_I2:
        case VT_UI2:
            h = mix(h, v.uiVal);
            return true;
        case VT_I4:
        case VT_UI4:
        case VT_INT:
        case VT_UINT:
        case VT_R4:
            h = mix(h, v.ulVal);
            return true;
        case VT_I8:
        case VT_UI8:
        case VT_R8:
        case VT_DATE:
            h = mix(h, v.ullVal);
            return true;
        default:
            break;
    }
    // CreatorSID and the standard string-template arrays. For any unhandled
    // type, keep the previous state instead of comparing partial data.
    if ((v.vt != (VT_ARRAY | VT_UI1) && v.vt != (VT_ARRAY | VT_BSTR)) ||
        !v.parray || SafeArrayGetDim(v.parray) != 1) {
        return false;
    }
    LONG lo = 0, hi = -1;
    if (FAILED(SafeArrayGetLBound(v.parray, 1, &lo)) ||
        FAILED(SafeArrayGetUBound(v.parray, 1, &hi))) {
        return false;
    }
    auto n = static_cast<long long>(hi) - lo + 1;
    if (n < 0 || n > 65536) {
        return false;
    }
    void* data = nullptr;
    if (FAILED(SafeArrayAccessData(v.parray, &data))) {
        return false;
    }
    bool ok = true;
    if (v.vt == (VT_ARRAY | VT_UI1)) {
        h = mix(
            h, fingerprint(static_cast<const BYTE*>(data), DWORD(n), DWORD(n)));
    } else {
        for (long long i = 0; i < n && ok; ++i) {
            ok = textRevision(static_cast<BSTR*>(data)[i], h);
        }
    }
    return SUCCEEDED(SafeArrayUnaccessData(v.parray)) && ok;
}

static bool readRow(IWbemClassObject* obj, Rows& rows) {
    Value path;
    if (FAILED(obj->Get(L"__RELPATH", 0, &path.v, nullptr, nullptr)) ||
        path.v.vt != VT_BSTR || !SysStringLen(path.v.bstrVal)) {
        return false;
    }
    uint64_t key = 0;
    if (!textRevision(path.v.bstrVal, key) ||
        FAILED(obj->BeginEnumeration(WBEM_FLAG_NONSYSTEM_ONLY))) {
        return false;
    }
    // Property order can vary. Only signatures survive a VARIANT's lifetime.
    std::map<uint64_t, uint64_t> properties;
    for (;;) {
        Text name;
        Value val;
        auto hr = obj->Next(0, &name.p, &val.v, nullptr, nullptr);
        if (hr == WBEM_S_NO_MORE_DATA) {
            break;
        }
        uint64_t tag = 0, rev = 0;
        if (hr != S_OK || !name.p || properties.size() >= 128 ||
            !textRevision(name.p, tag) || !property(val.v, rev) ||
            !properties.emplace(tag, rev).second) {
            return false;
        }
    }
    if (FAILED(obj->EndEnumeration()) || properties.empty()) {
        return false;
    }
    uint64_t revision = 0;
    for (auto [tag, value] : properties) {
        revision = mix(mix(revision, tag), value);
    }
    return rows.emplace(key, revision).second;
}

static bool scanPart(IWbemServices* svc,
                     size_t index,
                     Rows& rows,
                     const std::atomic_bool& stopping) {
    Text type{SysAllocString(types[index])};
    Ref<IEnumWbemClassObject> list;
    constexpr LONG options = LONG(WBEM_FLAG_DEEP) |
                             WBEM_FLAG_RETURN_IMMEDIATELY |
                             WBEM_FLAG_FORWARD_ONLY;
    if (!type.p ||
        FAILED(svc->CreateInstanceEnum(type.p, options, nullptr, &list.p)) ||
        !list.p) {
        return false;
    }
    const auto until = GetTickCount64() + 5000;
    while (!stopping.load() && GetTickCount64() < until) {
        Ref<IWbemClassObject> item;
        ULONG n = 0;
        const HRESULT hr = list.p->Next(200, 1, &item.p, &n);
        if (hr != S_OK && hr != WBEM_S_FALSE && hr != WBEM_S_TIMEDOUT) {
            return false;
        }
        if (n > 1 || (!!n != !!item.p) || (hr == S_OK && !n)) {
            return false;
        }
        if (n && (rows.size() >= 2048 || !readRow(item.p, rows))) {
            return false;
        }
        if (hr == WBEM_S_FALSE) {
            return true;  // only a complete enumeration may delete entries
        }
    }
    return false;
}

inline bool connect(Ref<IWbemServices>& service,
                    const std::atomic_bool& stopping) {
    Ref<IWbemLocator> locator;
    if (FAILED(CoCreateInstance(CLSID_WbemLocator, nullptr,
                                CLSCTX_INPROC_SERVER, IID_IWbemLocator,
                                reinterpret_cast<void**>(&locator.p))) ||
        !locator.p || stopping.load()) {
        return false;
    }
    Text ns{SysAllocString(L"ROOT\\subscription")};
    if (!ns.p ||
        FAILED(locator.p->ConnectServer(ns.p, nullptr, nullptr, nullptr,
                                        WBEM_FLAG_CONNECT_USE_MAX_WAIT, nullptr,
                                        nullptr, &service.p)) ||
        !service.p || stopping.load()) {
        return false;
    }
    return SUCCEEDED(
        CoSetProxyBlanket(service.p, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE,
                          nullptr, RPC_C_AUTHN_LEVEL_PKT_PRIVACY,
                          RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE));
}

// This local event stream exists only for the lifetime of the enumerator.
// The service raises repository events. No timer query, consumer or event
// binding is installed. Snapshot enumeration remains the source of truth.
struct Stream {
    Ref<IWbemServices> service;
    Ref<IEnumWbemClassObject> cursor;

    bool subscribe(const std::atomic_bool& stopping) {
        if (!connect(service, stopping)) {
            return false;
        }
        Text lang{SysAllocString(L"WQL")};
        Text query{
            SysAllocString(L"SELECT * FROM __InstanceOperationEvent WHERE "
                           L"TargetInstance ISA '__EventFilter' OR "
                           L"TargetInstance ISA '__EventConsumer' OR "
                           L"TargetInstance ISA '__FilterToConsumerBinding'")};
        return lang.p && query.p && !stopping.load() &&
               SUCCEEDED(service.p->ExecNotificationQuery(
                   lang.p, query.p,
                   WBEM_FLAG_RETURN_IMMEDIATELY | WBEM_FLAG_FORWARD_ONLY,
                   nullptr, &cursor.p)) &&
               cursor.p;
    }

    enum Result { Idle, Signal, Lost };

    static Result state(HRESULT hr, ULONG n, bool item) {
        if (hr == WBEM_S_TIMEDOUT && !n && !item) {
            return Idle;
        }
        if (hr == S_OK && n == 1 && item) {
            return Signal;
        }
        return Lost;
    }

    Result next(LONG timeout) {
        Ref<IWbemClassObject> item;
        ULONG got = 0;
        HRESULT hr = cursor.p->Next(timeout, 1, &item.p, &got);
        return state(hr, got, item.p != nullptr);
    }
};

static void read(Snapshot& snapshot, const std::atomic_bool& stopping) {
    Ref<IWbemServices> service;
    if (!connect(service, stopping)) {
        return;
    }
    for (size_t i = 0; i < count && !stopping.load(); ++i) {
        auto& part = snapshot[i];
        part.complete = scanPart(service.p, i, part.rows, stopping);
        if (!part.complete) {
            part.rows.clear();
        }
    }
}

struct History {
    Map previous;
    std::map<uint64_t, std::wstring> tags;
    unsigned serial = 0;
    bool initialized = false;

    void accept(Part& part, Stats& stats, size_t i) {
        if (!part.complete) {
            ++stats.errors;
            return;
        }
        Map next;
        std::map<uint64_t, std::wstring> keep;
        for (auto [id, revision] : part.rows) {
            auto old = tags.find(id);
            std::wstring tag =
                old == tags.end()
                    ? Format(Str::Entry, {std::to_wstring(++serial)})
                    : old->second;
            keep.emplace(id, tag);
            next.emplace(std::move(tag), Record{Extensions, revision});
        }
        Destination where;
        where.wmi = int(i);
        if (initialized) {
            stats.diff(previous, next, false, label(i), &where);
        }
        previous.swap(next);
        tags.swap(keep);
        initialized = true;
    }
};

struct Job {
    SRWLOCK lock = SRWLOCK_INIT;
    HWND target = nullptr;
    HANDLE wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HMODULE module = nullptr;
    std::atomic_bool stopping{false};
    bool busy = true, available = false;
    ULONGLONG last = GetTickCount64();
    Snapshot pending{};
    std::atomic_bool subscribed{false};
    std::atomic_uint events{0};
    HANDLE consumed = CreateEventW(nullptr, FALSE, FALSE, nullptr);

    ~Job() {
        if (wake) {
            CloseHandle(wake);
        }
        if (consumed) {
            CloseHandle(consumed);
        }
    }

    void run() {
        Com com;
        while (!stopping.load()) {
            Stream stream;
            bool live = SUCCEEDED(com.hr) && stream.subscribe(stopping);
            subscribed.store(live);
            for (;;) {
                Snapshot result{};
                try {
                    if (SUCCEEDED(com.hr) && !stopping.load()) {
                        read(result, stopping);
                    }
                } catch (...) {
                    result = Snapshot{};
                }
                const bool complete =
                    std::all_of(result.begin(), result.end(),
                                [](const auto& p) { return p.complete; });
                AcquireSRWLockExclusive(&lock);
                bool posted = false;
                if (target && !stopping.load()) {
                    pending.swap(result);
                    available = true;
                    busy = false;
                    posted = !!PostMessageW(target, completed, 0, 0);
                }
                ReleaseSRWLockExclusive(&lock);
                // Never overwrite a queued baseline or race a slow UI. stop()
                // releases both waits.
                if (!posted ||
                    WaitForSingleObject(consumed, INFINITE) != WAIT_OBJECT_0 ||
                    stopping.load()) {
                    return;
                }
                const bool retry = !live;
                if (!live) {
                    auto reason = WaitForSingleObject(wake, period);
                    if (reason != WAIT_TIMEOUT && reason != WAIT_OBJECT_0) {
                        return;
                    }
                } else {
                    const auto until =
                        GetTickCount64() + (complete ? 30 * 60 * 1000 : period);
                    while (!stopping.load() && GetTickCount64() < until &&
                           WaitForSingleObject(wake, 0) == WAIT_TIMEOUT) {
                        // Bound the COM wait for unload and F5. Timeouts never
                        // cause a scan.
                        auto r = stream.next(450);
                        if (r == Stream::Idle) {
                            continue;
                        }
                        if (r == Stream::Signal) {
                            ++events;
                            for (unsigned i = 0; i < 31 && !stopping.load();
                                 ++i) {
                                r = stream.next(i ? 0 : 80);
                                if (r != Stream::Signal) {
                                    break;
                                }
                                ++events;
                            }
                        }
                        if (r == Stream::Lost) {
                            live = false;
                            subscribed.store(false);
                        }
                        break;
                    }
                    if (!live) {
                        // Reconcile once on loss, then wait for the fallback
                        // period before attempting another subscription, even
                        // if the provider closes instantly.
                        if (stream.cursor.p) {
                            stream.cursor.p->Release();
                            stream.cursor.p = nullptr;
                        }
                    }
                }
                if (stopping.load()) {
                    return;
                }
                AcquireSRWLockExclusive(&lock);
                ResetEvent(wake);
                busy = true;
                last = GetTickCount64();
                ReleaseSRWLockExclusive(&lock);
                if (retry) {
                    break;
                }
            }
        }
    }

    static DWORD WINAPI entry(void* param) {
        HMODULE held = nullptr;
        {
            std::unique_ptr<std::shared_ptr<Job>> ref(
                static_cast<std::shared_ptr<Job>*>(param));
            held = (*ref)->module;
            try {
                (*ref)->run();
            } catch (...) {
            }
        }
        if (held) {
            FreeLibraryAndExitThread(held, 0);
        }
        return 0;
    }
};
}  // namespace wmi

// Construct on the window's thread. Only that thread touches History
// and Stats. No shared lock is held across a WMI call or a Stats::diff.
struct Wmi {
    std::array<wmi::History, wmi::count> history;
    unsigned missing = 0;
    HANDLE thread = nullptr;
    std::shared_ptr<wmi::Job> job;
    Wmi() = default;
    Wmi(const Wmi&) = delete;

    ~Wmi() { stop(); }

    unsigned limited() const { return missing; }

    bool start(HWND target) {
        if (thread) {
            return false;
        }
        missing = wmi::count;
        if (!target) {
            return false;
        }
        std::shared_ptr<wmi::Job> next;
        std::unique_ptr<std::shared_ptr<wmi::Job>> data;
        try {
            next = std::make_shared<wmi::Job>();
            data = std::make_unique<std::shared_ptr<wmi::Job>>(next);
        } catch (...) {
            return false;
        }
        if (!next->wake || !next->consumed) {
            return false;
        }
        next->target = target;
#ifndef MONITOR_TEST
        // A stalled provider can outlive the window. Keep only this reader's
        // DLL code and private context alive until COM returns, never the UI or
        // Stats.
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                                reinterpret_cast<PCWSTR>(&wmi::Job::entry),
                                &next->module)) {
            return false;
        }
#endif
        auto raw = data.release();
        thread = CreateThread(nullptr, 0, &wmi::Job::entry, raw, 0, nullptr);
        if (!thread) {
            delete raw;
            if (next->module) {
                FreeLibrary(next->module);
            }
            return false;
        }
        job = std::move(next);
        history = {};
        missing = 0;
        return true;
    }

    bool request() {
        if (!job) {
            return false;
        }
        AcquireSRWLockExclusive(&job->lock);
        bool ok = !job->busy && !job->available &&
                  GetTickCount64() - job->last >= wmi::minimumDelay;
        if (ok) {
            job->busy = true;
            ok = !!SetEvent(job->wake);
            if (!ok) {
                job->busy = false;
            }
        }
        ReleaseSRWLockExclusive(&job->lock);
        return ok;
    }

    void merge(wmi::Snapshot& result, Stats& stats) {
        missing = 0;
        for (size_t i = 0; i < wmi::count; ++i) {
            if (!result[i].complete) {
                ++missing;
            }
            history[i].accept(result[i], stats, i);
        }
    }

    bool consume(Stats& stats) {
        if (!job) {
            return false;
        }
        wmi::Snapshot result{};
        AcquireSRWLockExclusive(&job->lock);
        const bool available = job->available;
        if (available) {
            result.swap(job->pending);
            job->available = false;
        }
        ReleaseSRWLockExclusive(&job->lock);
        if (!available) {
            return false;
        }
        SetEvent(job->consumed);
        merge(result, stats);
        return true;
    }

    void stop() {
        if (!thread) {
            return;
        }
        job->stopping.store(true);
        AcquireSRWLockExclusive(&job->lock);
        job->target = nullptr;
        ReleaseSRWLockExclusive(&job->lock);
        SetEvent(job->wake);
        SetEvent(job->consumed);
        if (WaitForSingleObject(thread, 250) == WAIT_TIMEOUT) {
            if (auto id = GetThreadId(thread)) {
                CoCancelCall(id, 0);
            }
            WaitForSingleObject(thread, 250);
        }
        CloseHandle(thread);
        thread = nullptr;
        job.reset();
    }
};
