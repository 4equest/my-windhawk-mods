// The saved filters: UTF-8, one rule per line. The file is written only when
// the user edits a filter.
namespace filterFile {
std::wstring path;  // set before the first use
constexpr size_t maxBytes = 256 * 1024, maxRules = 4096, maxLine = 32768;

struct File {
    HANDLE h = INVALID_HANDLE_VALUE;
    bool discard = false;
    File() = default;
    File(const File&) = delete;
    File& operator=(const File&) = delete;

    ~File() {
        if (h == INVALID_HANDLE_VALUE) {
            return;
        }
        if (discard) {
            FILE_DISPOSITION_INFO remove{TRUE};
            SetFileInformationByHandle(h, FileDispositionInfo, &remove,
                                       sizeof(remove));
        }
        CloseHandle(h);
    }
};

// Pin each directory against renames and refuse junctions/symlinks. Never
// follow a redirect.
struct Parents {
    std::deque<File> dirs;

    bool open(const std::wstring& full = path) {
        for (auto i = full.find(L'\\', 3); i != std::wstring::npos;
             i = full.find(L'\\', i + 1)) {
            if (dirs.size() == 32) {
                return false;
            }
            auto& d = dirs.emplace_back();
            d.h = CreateFileW(
                full.substr(0, i).c_str(),
                FILE_LIST_DIRECTORY | FILE_READ_ATTRIBUTES,
                FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
                nullptr);
            BY_HANDLE_FILE_INFORMATION info{};
            if (d.h == INVALID_HANDLE_VALUE ||
                !GetFileInformationByHandle(d.h, &info) ||
                !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
                (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
                return false;
            }
        }
        return true;
    }
};

static bool validLine(const std::wstring& line) {
    if (line.empty() || line.size() > maxLine) {
        return false;
    }
    for (auto c : line) {
        if ((c < 32 && c != L'\t') || (c >= 127 && c < 160) || c == 0xfeff ||
            (c >= 0x2028 && c <= 0x202e) || (c >= 0x2066 && c <= 0x2069) ||
            c == 0x200e || c == 0x200f) {
            return false;
        }
    }
    return true;
}

static bool decode(const std::string& bytes, RuleSet& rows) {
    if (bytes.size() > maxBytes) {
        return false;
    }
    if (bytes.empty()) {
        return true;
    }
    const auto n =
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(),
                            int(bytes.size()), nullptr, 0);
    if (!n) {
        return false;
    }
    std::wstring text(n, L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(),
                            int(bytes.size()), text.data(), n) != n) {
        return false;
    }
    for (size_t i = text.front() == 0xfeff ? 1 : 0; i < text.size();) {
        auto end = text.find(L'\n', i);
        auto line = text.substr(i, end - i);
        if (end != std::wstring::npos && !line.empty() &&
            line.back() == L'\r') {
            line.pop_back();
        }
        if (!validLine(line) || rows.size() >= maxRules ||
            !rows.insert(std::move(line)).second) {
            return false;
        }
        if (end == std::wstring::npos) {
            break;
        }
        i = end + 1;
    }
    return true;
}

static bool encode(const RuleSet& rows, std::string& bytes) {
    if (rows.size() > maxRules) {
        return false;
    }
    for (const auto& line : rows) {
        if (!validLine(line)) {
            return false;
        }
        int n =
            WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, line.data(),
                                int(line.size()), nullptr, 0, nullptr, nullptr);
        auto pos = bytes.size();
        if (!n || pos + n + 1 > maxBytes) {
            return false;
        }
        bytes.resize(pos + n + 1);
        if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, line.data(),
                                int(line.size()), bytes.data() + pos, n,
                                nullptr, nullptr) != n) {
            return false;
        }
        bytes.back() = '\n';
    }
    return true;
}

static bool read(File& file, RuleSet& rows, bool writing) {
    file.h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                         OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file.h == INVALID_HANDLE_VALUE) {
        return GetLastError() == ERROR_FILE_NOT_FOUND;
    }
    BY_HANDLE_FILE_INFORMATION info{};
    if (!GetFileInformationByHandle(file.h, &info) ||
        info.nNumberOfLinks != 1 ||
        (info.dwFileAttributes &
         (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)) ||
        (writing && (info.dwFileAttributes &
                     (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_SYSTEM |
                      FILE_ATTRIBUTE_HIDDEN))) ||
        info.nFileSizeHigh || info.nFileSizeLow > maxBytes) {
        return false;
    }
    std::string bytes(info.nFileSizeLow, '\0');
    DWORD got = 0;
    return (bytes.empty() ||
            (ReadFile(file.h, bytes.data(), info.nFileSizeLow, &got, nullptr) &&
             got == info.nFileSizeLow)) &&
           decode(bytes, rows);
}

std::wstring folder() {
    return path.substr(0, path.rfind(L'\\'));
}

bool load(RuleSet& out) {
    try {
        if (path.empty()) {
            return false;
        }
        if (GetFileAttributesW(folder().c_str()) == INVALID_FILE_ATTRIBUTES &&
            (GetLastError() == ERROR_FILE_NOT_FOUND ||
             GetLastError() == ERROR_PATH_NOT_FOUND)) {
            out.clear();
            return true;  // nothing was saved yet
        }
        Parents parents;
        File file;
        RuleSet rows;
        if (!parents.open() || !read(file, rows, false)) {
            return false;
        }
        out.swap(rows);
        return true;
    } catch (...) {
        return false;
    }
}

bool save(const RuleSet& expected, const RuleSet& next) {
    try {
        std::string bytes;
        Parents parents;
        if (path.empty() || !encode(next, bytes)) {
            return false;
        }
        const int created =
            SHCreateDirectoryExW(nullptr, folder().c_str(), nullptr);
        if ((created != ERROR_SUCCESS && created != ERROR_ALREADY_EXISTS &&
             created != ERROR_FILE_EXISTS) ||
            !parents.open()) {
            return false;
        }
        // One writer owns this sibling and its handle through the rename. If a
        // previous run left one, delete the entry itself, never a link target.
        // This fails while another writer has it open.
        {
            File leftover;
            leftover.h = CreateFileW((path + L".tmp").c_str(), DELETE, 0,
                                     nullptr, OPEN_EXISTING,
                                     FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
            leftover.discard = true;
        }
        File temp;
        temp.h = CreateFileW((path + L".tmp").c_str(), GENERIC_WRITE | DELETE,
                             0, nullptr, CREATE_NEW,
                             FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        if (temp.h == INVALID_HANDLE_VALUE) {
            return false;
        }
        temp.discard = true;
        DWORD written = 0;
        if ((!bytes.empty() &&
             (!WriteFile(temp.h, bytes.data(), DWORD(bytes.size()), &written,
                         nullptr) ||
              written != bytes.size())) ||
            !FlushFileBuffers(temp.h)) {
            return false;
        }
        const size_t nameBytes = path.size() * sizeof(wchar_t);
        std::vector<BYTE> buffer(sizeof(FILE_RENAME_INFO) + nameBytes);
        auto rename = reinterpret_cast<FILE_RENAME_INFO*>(buffer.data());
        rename->FileNameLength = DWORD(nameBytes);
        CopyMemory(rename->FileName, path.c_str(), nameBytes + sizeof(wchar_t));
        RuleSet current;
        {
            // Deny writes and deletes through the comparison. Close the reader
            // immediately before a normal same-directory rename (no POSIX
            // override).
            File file;
            if (!read(file, current, true) || current != expected) {
                return false;
            }
            rename->ReplaceIfExists = file.h != INVALID_HANDLE_VALUE;
        }
        if (!SetFileInformationByHandle(temp.h, FileRenameInfo, rename,
                                        DWORD(buffer.size()))) {
            return false;
        }
        temp.discard = false;
        return true;
    } catch (...) {
        return false;
    }
}
}  // namespace filterFile
