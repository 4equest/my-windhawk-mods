// By default, only administrators can list System32\Tasks. The Task Scheduler
// service still reports the tasks that the user may read, but has no change
// events, so the tasks are read periodically on a separate thread.
namespace taskReader {
using Microsoft::WRL::ComPtr;
constexpr ULONGLONG kPeriod = 5 * 60 * 1000;
constexpr size_t kMaxTasks = 16384;

struct Result {
    HRESULT status = E_FAIL;
    Map tasks;
    Hidden denied;
};

struct Text {
    BSTR value = nullptr;

    ~Text() { SysFreeString(value); }

    std::wstring string() const {
        return std::wstring(value ? value : L"", SysStringLen(value));
    }
};

VARIANT Index(LONG index) {
    VARIANT value{};
    value.vt = VT_I4;
    value.lVal = index;
    return value;
}

void ReadTasks(ITaskFolder* folder, const std::wstring& prefix, Result& out) {
    ComPtr<IRegisteredTaskCollection> tasks;
    LONG count = 0;
    if (FAILED(folder->GetTasks(TASK_ENUM_HIDDEN, &tasks)) ||
        FAILED(tasks->get_Count(&count))) {
        out.denied.push_back(prefix);
        return;
    }
    for (LONG i = 1; i <= count; ++i) {
        ComPtr<IRegisteredTask> task;
        Text name, xml;
        if (FAILED(tasks->get_Item(Index(i), &task)) ||
            FAILED(task->get_Name(&name.value))) {
            continue;  // removed in the meantime
        }
        const std::wstring key = prefix + name.string();
        if (FAILED(task->get_Xml(&xml.value))) {
            out.denied.push_back(key);
            continue;
        }
        const UINT size = SysStringByteLen(xml.value);
        out.tasks.emplace(
            key,
            Record{Tasks, fingerprint(reinterpret_cast<const BYTE*>(xml.value),
                                      size, size)});
    }
}

// Returns false if the reading must be abandoned.
bool ReadFolder(ITaskFolder* folder,
                const std::wstring& prefix,
                Result& out,
                const std::atomic_bool& stopping,
                int depth = 0) {
    if (depth > 24 || out.tasks.size() > kMaxTasks || stopping) {
        return false;
    }
    ReadTasks(folder, prefix, out);

    ComPtr<ITaskFolderCollection> folders;
    LONG count = 0;
    if (FAILED(folder->GetFolders(0, &folders)) ||
        FAILED(folders->get_Count(&count))) {
        out.denied.push_back(prefix);
        return true;
    }
    for (LONG i = 1; i <= count; ++i) {
        ComPtr<ITaskFolder> child;
        Text name;
        if (FAILED(folders->get_Item(Index(i), &child)) ||
            FAILED(child->get_Name(&name.value))) {
            continue;
        }
        if (!ReadFolder(child.Get(), prefix + name.string() + L"\\", out,
                        stopping, depth + 1)) {
            return false;
        }
    }
    return true;
}

Result Read(const std::atomic_bool& stopping) {
    Result result;
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(com)) {
        result.status = com;
        return result;
    }
    {
        ComPtr<ITaskService> service;
        ComPtr<ITaskFolder> root;
        const VARIANT empty{};
        const Text path{SysAllocString(L"\\")};
        HRESULT hr =
            CoCreateInstance(__uuidof(TaskScheduler), nullptr,
                             CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&service));
        if (SUCCEEDED(hr)) {
            hr = service->Connect(empty, empty, empty, empty);
        }
        if (SUCCEEDED(hr)) {
            hr = service->GetFolder(path.value, &root);
        }
        if (SUCCEEDED(hr) && !ReadFolder(root.Get(), L"", result, stopping)) {
            hr = E_ABORT;
        }
        // Without the root, the result can't serve as a baseline.
        if (SUCCEEDED(hr) &&
            std::ranges::find(result.denied, L"") != result.denied.end()) {
            hr = E_FAIL;
        }
        result.status = hr;
    }
    CoUninitialize();
    return result;
}

// The owner calls Start and Take. The thread writes the result before it sets
// "ready", and keeps this object and the module alive if it's abandoned.
struct Reader {
    HANDLE finished = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HMODULE module = nullptr;
    Result (*read)(const std::atomic_bool&) = Read;
    std::atomic_bool ready{false}, stopping{false};
    bool running = false;
    ULONGLONG started = 0;
    Result result;

    Reader() = default;
    Reader(const Reader&) = delete;

    ~Reader() {
        if (finished) {
            CloseHandle(finished);
        }
    }

    static DWORD WINAPI Entry(void* parameter) {
        HMODULE module = nullptr;
        {
            std::unique_ptr<std::shared_ptr<Reader>> reference(
                static_cast<std::shared_ptr<Reader>*>(parameter));
            Reader& self = **reference;
            module = self.module;
            try {
                self.result = self.read(self.stopping);
            } catch (...) {
                self.result = {};
            }
            self.ready = true;
            SetEvent(self.finished);
        }
        if (module) {
            FreeLibraryAndExitThread(module, 0);
        }
        return 0;
    }

    static bool Start(const std::shared_ptr<Reader>& self) {
        if (self->running) {
            return true;
        }
        if (!self->finished) {
            return false;
        }
        auto reference = std::make_unique<std::shared_ptr<Reader>>(self);
#ifndef MONITOR_TEST
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                                reinterpret_cast<PCWSTR>(&Entry),
                                &self->module)) {
            return false;
        }
#endif
        self->ready = false;
        HANDLE thread =
            CreateThread(nullptr, 0, Entry, reference.get(), 0, nullptr);
        if (!thread) {
            if (self->module) {
                FreeLibrary(self->module);
            }
            return false;
        }
        reference.release();
        CloseHandle(thread);
        self->running = true;
        self->started = GetTickCount64();
        return true;
    }

    Result Take() {
        running = false;
        ready = false;
        return std::move(result);
    }
};
}  // namespace taskReader
