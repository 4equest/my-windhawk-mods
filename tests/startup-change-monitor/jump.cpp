// Which key or folder is opened for a history entry. The Windows functions are
// replaced, so nothing is opened.
#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#include <sddl.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <cstdio>
#include <initializer_list>
#include "../check.h"

namespace monitor {
using S = std::wstring;
#include "strings.h"

enum class Kind { Values, Approval, Subkeys, Services, Startup, Tasks };
const S root = LR"(C:\Example\Startup)";

struct Watch {
    static bool localFolder(const S& p) { return p == root; }
};

static S arg, selected, pidl, outcome;
static int registry = 0, explore = 0, selects = 0, queries = 0;
static bool denied = false, badLink = false, missing = false, noSid = false;
static SID fixtureSid = {SID_REVISION, 1, SECURITY_NT_AUTHORITY, {12345}};

static BOOL fakeToken(HANDLE process, DWORD access, PHANDLE token) {
    CHECK(process == GetCurrentProcess() && access == TOKEN_QUERY);
    if (noSid) {
        return FALSE;
    }
    *token = &fixtureSid;
    return TRUE;
}

static BOOL fakeInfo(HANDLE token,
                     TOKEN_INFORMATION_CLASS kind,
                     LPVOID data,
                     DWORD length,
                     PDWORD used) {
    CHECK(token == &fixtureSid && kind == TokenUser &&
          length >= sizeof(TOKEN_USER));
    static_cast<TOKEN_USER*>(data)->User.Sid = &fixtureSid;
    *used = sizeof(TOKEN_USER);
    return TRUE;
}

static BOOL fakeCloseToken(HANDLE token) {
    CHECK(token == &fixtureSid);
    return TRUE;
}

[[maybe_unused]] static S selectRegistryKey(const S& key) {
    CHECK(key.find(L'"') == S::npos && key.find(L'\0') == S::npos);
    CHECK(key.starts_with(L"HKEY_LOCAL_MACHINE\\") ||
          key.starts_with(L"HKEY_USERS\\S-1-5-12345\\"));
    ++registry;
    arg = key;
    return outcome;
}

static HRESULT fakeKnown(HWND, int, HANDLE, DWORD, LPWSTR p) {
    wcscpy_s(p, MAX_PATH, root.c_str());
    return S_OK;
}

static DWORD fakeAttrs(PCWSTR p) {
    if (S(p) == root) {
        return FILE_ATTRIBUTE_DIRECTORY;
    }
    CHECK(S(p).starts_with(root + L"\\"));
    return missing   ? INVALID_FILE_ATTRIBUTES
           : badLink ? FILE_ATTRIBUTE_REPARSE_POINT
                     : FILE_ATTRIBUTE_NORMAL;
}

[[maybe_unused]] static PIDLIST_ABSOLUTE fakePidl(PCWSTR p) {
    pidl = p;
    auto id = static_cast<PIDLIST_ABSOLUTE>(CoTaskMemAlloc(sizeof(ITEMIDLIST)));
    CHECK(id);
    *id = {};
    return id;
}

[[maybe_unused]] static HRESULT fakeSelect(PCIDLIST_ABSOLUTE item,
                                           UINT count,
                                           PCUITEMID_CHILD_ARRAY values,
                                           DWORD flags) {
    CHECK(item && count == 0 && !values && !flags &&
          pidl.starts_with(root + L"\\"));
    ++selects;
    selected = pidl;
    return S_OK;
}

static LONG fakeOpen(HKEY hive,
                     PCWSTR path,
                     DWORD options,
                     REGSAM access,
                     PHKEY key) {
    CHECK(hive == HKEY_CURRENT_USER || hive == HKEY_LOCAL_MACHINE);
    CHECK(options == 0 && ((access == (KEY_WOW64_32KEY | KEY_QUERY_VALUE)) ||
                           (access == (KEY_WOW64_64KEY | KEY_QUERY_VALUE))));
    ++queries;
    if (denied || S(path).ends_with(L"\\Gone")) {
        return ERROR_FILE_NOT_FOUND;
    }
    *key = (HKEY)1;
    return ERROR_SUCCESS;
}

static LONG fakeClose(HKEY key) {
    CHECK(key == (HKEY)1);
    return ERROR_SUCCESS;
}

[[maybe_unused]] static BOOL fakeShell(SHELLEXECUTEINFOW* s) {
    CHECK(!s->lpFile && s->lpIDList && pidl == root && !s->lpParameters &&
          S(s->lpVerb) == L"explore");
    ++explore;
    return TRUE;
}

#define OpenProcessToken fakeToken
#define GetTokenInformation fakeInfo
#define CloseHandle fakeCloseToken
#define SHGetFolderPathW fakeKnown
#define GetFileAttributesW fakeAttrs
#define ILCreateFromPathW fakePidl
#define SHOpenFolderAndSelectItems fakeSelect
#define ShellExecuteExW fakeShell
#define RegOpenKeyExW fakeOpen
#define RegCloseKey fakeClose
#include "jump.h"
}  // namespace monitor

int main() {
    monitor::g_japanese = true;
    using namespace monitor;
    using namespace monitor::jump;
    const S run = LR"(SOFTWARE\Microsoft\Windows\CurrentVersion\Run)";
    const S svc = LR"(SYSTEM\CurrentControlSet\Services)";
    const S codec = LR"(SOFTWARE\Classes\CLSID\{Demo}\Instance)";
    const S wow = LR"(SOFTWARE\Classes\Wow6432Node\CLSID\{Demo}\Instance)";
    CHECK(displayKey(codec, false, true) == wow &&
          displayKey(codec, true, true) == wow);
    CHECK(displayKey(run, true, true) == run &&
          displayKey(run, false, false) == run);
    CHECK(displayKey(svc, false, true) == svc);
    CHECK(displayKey(L"SOFTWARE\\Classes\\Protocols", false, true) ==
          L"SOFTWARE\\Classes\\Protocols");
    CHECK(displayKey(run, false, true) ==
          LR"(SOFTWARE\Wow6432Node\Microsoft\Windows\CurrentVersion\Run)");
    const S machine = L"HKEY_LOCAL_MACHINE\\",
            user = L"HKEY_USERS\\S-1-5-12345\\";
    CHECK(openLocation(Kind::Values, run, false, true, L"UNTRUSTED\" -x", false)
              .empty() &&
          queries == 2);
    CHECK(
        arg ==
        LR"(HKEY_LOCAL_MACHINE\SOFTWARE\Wow6432Node\Microsoft\Windows\CurrentVersion\Run)");
    CHECK(openLocation(Kind::Subkeys, codec, true, true, L"{Mock ID}", false)
              .empty());
    CHECK(arg == user + wow + L"\\{Mock ID}");
    CHECK(openLocation(Kind::Approval, run, true, false, L"c:\\unsafe", false)
              .empty() &&
          arg == user + run);
    CHECK(openLocation(Kind::Services, svc, false, false, L"Sample service",
                       false)
              .empty());
    CHECK(arg == machine + svc + L"\\Sample service");
    for (auto k : {L"Gone", L"a:b", L"a\u202eb", L"x\u2068y", L"a\" -x", L"..",
                   L"\\foo", L"child\\other", L"line\nnew", L"path/", L""}) {
        int prior = registry;
        CHECK(
            !openLocation(Kind::Services, svc, false, false, k, false).empty());
        CHECK(registry == prior + 1 && arg == machine + svc);
    }
    CHECK(openLocation(Kind::Subkeys, codec, false, false, L"Restored", true) ==
              L"削除済みのため、登録先のキーを開きました" &&
          arg == machine + codec);
    CHECK(!openLocation(Kind::Subkeys, svc, false, false, S(L"x\0y", 3), false)
               .empty() &&
          arg == machine + svc);
    outcome = L"レジストリの表示をキャンセルしました";
    CHECK(openLocation(Kind::Services, svc, false, false, L"Sample", false) ==
              outcome &&
          arg == machine + svc + L"\\Sample");
    outcome = L"選択できません";
    CHECK(openLocation(Kind::Subkeys, codec, false, false, L"Restored", true) ==
              outcome &&
          arg == machine + codec);
    outcome.clear();
    int before = registry;
    denied = true;
    CHECK(!openLocation(Kind::Values, run, false, false, L"blocked", false)
               .empty() &&
          registry == before);
    denied = false;
    noSid = true;
    CHECK(!openLocation(Kind::Subkeys, codec, true, true, L"sample", false)
               .empty() &&
          registry == before);
    noSid = false;
    CHECK(
        !openLocation(Kind::Tasks, run, false, false, L"task", false).empty() &&
        registry == before);
    CHECK(!openLocation(Kind::Values, L"", true, false, L"", false).empty() &&
          registry == before);
    CHECK(openLocation(Kind::Startup, root, true, false, L"Sample link.lnk",
                       false)
              .empty());
    CHECK(selects == 1 && selected == root + L"\\Sample link.lnk" && !explore);
    CHECK(openLocation(Kind::Startup, root, true, false, L"Sample.exe", false)
              .empty() &&
          selects == 2);
    CHECK(!openLocation(Kind::Startup, root, true, false, L"Sample.exe", true)
               .empty() &&
          explore == 1 && selects == 2);
    for (auto k : {L"", L"../foo", L"..\\run.exe", L"sub\\file", L"dir/file",
                   L"x:stream", L"X.exe ", L"name\r", L".."}) {
        int old = explore;
        CHECK(
            !openLocation(Kind::Startup, root, true, false, k, false).empty() &&
            old + 1 == explore && selects == 2);
    }
    badLink = true;
    CHECK(!openLocation(Kind::Startup, root, true, false, L"sample", false)
               .empty() &&
          selects == 2);
    badLink = false;
    missing = true;
    CHECK(!openLocation(Kind::Startup, root, true, false, L"sample", false)
               .empty() &&
          selects == 2);
    int old = explore;
    CHECK(!openLocation(Kind::Startup, L"X:\\Other", true, false, L"sample",
                        false)
               .empty() &&
          old == explore && selects == 2);
    CHECK(registry == before);
    std::puts(
        "PASS isolated Jump: raw HKLM/HKU, 32/64 and Classes, key-only, "
        "subkey, deletion, unsafe names, missing SID, selector result "
        "precedence, startup selection and folder fallback. No real launches.");
}
