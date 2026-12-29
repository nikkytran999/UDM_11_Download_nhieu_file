#include "FileList.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <vector>

#include "PathGuard.h"
#include "Protocol.h"

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #include <windows.h>
#endif

namespace fs = std::filesystem;

namespace {

struct Entry {
    std::string name;
    uint64_t    size;
    std::string mtime;
};

std::string toUtf8(const fs::path& p) {
    auto s = p.u8string();                      // std::string (C++17) hoac std::u8string (C++20)
    return std::string(s.begin(), s.end());
}

std::string jsonEscape(const std::string& s) {
    std::string out;
    for (unsigned char c : s) {
        if (c == 34 || c == 92) { out += char(92); out += char(c); }   // 34: dau nhay kep, 92: gach cheo nguoc
        else if (c < 0x20)      out += ' ';
        else                    out += char(c);
    }
    return out;
}

// file_time_type -> "YYYY-MM-DDTHH:MM:SS" theo gio dia phuong (C++17, khong dung file_clock)
std::string formatTime(fs::file_time_type ft) {
    using namespace std::chrono;
    auto sctp = time_point_cast<system_clock::duration>(
        ft - fs::file_time_type::clock::now() + system_clock::now());
    std::time_t t = system_clock::to_time_t(sctp);
    std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%dT%H:%M:%S", &tmv);
    return buf;
}

bool isHidden(const fs::path& p, const std::string& name) {
    if (!name.empty() && name[0] == '.') return true;
#ifdef _WIN32
    DWORD attr = GetFileAttributesW(p.c_str());
    if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_HIDDEN)) return true;
#else
    (void)p;
#endif
    return false;
}

} // namespace

std::string buildListJson(const fs::path& sharedDir) {
    std::vector<Entry> entries;
    std::error_code ec;
    for (fs::directory_iterator it(sharedDir, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e;
        if (!it->is_regular_file(e) || e) continue;          // bo thu muc con, thiet bi, link hong
        std::string name = toUtf8(it->path().filename());
        if (isHidden(it->path(), name)) continue;
        if (!isSafeFileName(name)) continue;                 // liet ke thi phai tai duoc
        uint64_t size = it->file_size(e);
        if (e) continue;
        auto ft = it->last_write_time(e);
        if (e) continue;
        entries.push_back({name, size, formatTime(ft)});
    }
    std::sort(entries.begin(), entries.end(),
              [](const Entry& a, const Entry& b) { return a.name < b.name; });

    std::string json = "[";
    bool first = true;
    for (const auto& en : entries) {
        std::string item = "{\"name\":\"" + jsonEscape(en.name) + "\",\"size\":" +
                           std::to_string(en.size) + ",\"last_modified\":\"" + en.mtime + "\"}";
        if (json.size() + item.size() + 2 > proto::kMaxListPayload) break;   // khong vuot tran payload
        if (!first) json += ',';
        json += item;
        first = false;
    }
    json += ']';
    return json;
}
