#include "PathGuard.h"

namespace fs = std::filesystem;

// Ten file nhan tu mang la UTF-8; tren Windows phai doi tuong minh sang path.
static fs::path pathFromUtf8(const std::string& s) {
#if defined(__cpp_lib_char8_t)
    return fs::path(std::u8string(s.begin(), s.end()));
#else
    return fs::u8path(s);
#endif
}

static bool fail(std::string* reason, const char* code) {
    if (reason) *reason = code;
    return false;
}

bool isSafeFileName(const std::string& name, std::string* reason) {
    if (name.empty() || name.size() > 255) return fail(reason, "invalid_name");

    // Dau phan cach thu muc, "..", duong dan tuyet doi (/etc/x, C:foo) -> traversal
    if (name.find('/') != std::string::npos || name.find('\\') != std::string::npos ||
        name.find("..") != std::string::npos)
        return fail(reason, "traversal");
    if (name == ".") return fail(reason, "traversal");

    for (unsigned char c : name) {
        if (c < 0x20 || c == 0x7F) return fail(reason, "invalid_name");   // ky tu dieu khien, ke ca NUL
        // Cam tren Windows; ':' con mo duong vao luong du lieu phu (file.txt:stream) va o dia (C:)
        if (c == '<' || c == '>' || c == ':' || c == '"' || c == '|' || c == '?' || c == '*')
            return fail(reason, "invalid_name");
    }
    return true;
}

bool resolveSafePath(const fs::path& sharedDir, const std::string& name,
                     fs::path& out, std::string* reason) {
    if (!isSafeFileName(name, reason)) return false;

    std::error_code ec;
    fs::path base = fs::weakly_canonical(sharedDir, ec);
    if (ec) return fail(reason, "not_found");

    fs::path full = fs::weakly_canonical(base / pathFromUtf8(name), ec);
    if (ec) return fail(reason, "not_found");

    // Phong thu lop hai: sau khi chuan hoa (giai quyet symlink) file phai nam ngay trong base.
    if (full.parent_path() != base) return fail(reason, "traversal");

    if (!fs::is_regular_file(full, ec) || ec) return fail(reason, "not_found");
    out = full;
    return true;
}
