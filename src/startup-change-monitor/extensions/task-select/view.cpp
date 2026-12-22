#define NOMINMAX
#define UNICODE
#define _UNICODE

#include <windows.h>

#include <commctrl.h>
#include <shlobj.h>
#include <uiautomationclient.h>
#include <wrl/client.h>

#include <initializer_list>
#include <string>
#include <vector>

#define TASK_VIEW_ONLY

namespace monitor {
#include "../../strings.h"

#include "../../task_open.h"

#include "../../reg_tree.h"
}  // namespace monitor

extern "C" bool allowed_path(bool registry,
                             const wchar_t* text,
                             size_t length) noexcept {
    try {
        if (!text || !length || length > 3072)
            return false;
        std::wstring s(text, length);
        return registry ? !monitor::regTree::parse(s).empty()
                        : !monitor::taskOpen::parse(s).empty();
    } catch (...) {
        return false;
    }
}

extern "C" bool select_path(bool registry,
                            HANDLE process,
                            DWORD pid,
                            const wchar_t* text,
                            size_t length) noexcept {
    if (!allowed_path(registry, text, length) || !process || !pid ||
        GetProcessId(process) != pid ||
        FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)))
        return false;
    struct Guard {
        ~Guard() { CoUninitialize(); }
    } guard;
    try {
        std::wstring s(text, length);
        if (registry)
            return monitor::regTree::navigate(process, pid,
                                              monitor::regTree::parse(s));
        monitor::taskOpen::View view(process, pid, 12000);
        return view.navigate(monitor::taskOpen::parse(s));
    } catch (...) {
        return false;
    }
}
