#include "ConfigParser.h"

#include <cctype>
#include <fstream>

static std::string trim(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

bool parseIniFile(const std::string& path, IniMap& out, std::vector<std::string>* warnings) {
    std::ifstream in(path);
    if (!in) return false;

    int lineNo = 0;
    auto warn = [&](const std::string& what) {
        if (warnings) warnings->push_back("dong " + std::to_string(lineNo) + ": " + what);
    };

    std::string line;
    while (std::getline(in, line)) {
        ++lineNo;
        if (lineNo == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);   // BOM UTF-8
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;

        size_t eq = line.find('=');
        if (eq == std::string::npos) { warn("thieu dau '=', bo qua"); continue; }
        std::string key = trim(line.substr(0, eq));
        if (key.empty()) { warn("thieu ten khoa, bo qua"); continue; }
        if (out.count(key)) warn("khoa " + key + " bi trung, dung gia tri sau");
        out[key] = trim(line.substr(eq + 1));
    }
    return true;
}

std::string getString(const IniMap& m, const std::string& key, const std::string& def) {
    auto it = m.find(key);
    return (it == m.end() || it->second.empty()) ? def : it->second;
}

int getInt(const IniMap& m, const std::string& key, int def) {
    auto it = m.find(key);
    if (it == m.end()) return def;
    try {
        size_t used = 0;
        int v = std::stoi(it->second, &used);
        return used == it->second.size() ? v : def;
    } catch (...) {
        return def;
    }
}

int getIntInRange(const IniMap& m, const std::string& key, int def, int minValue, int maxValue) {
    int v = getInt(m, key, def);
    return (v < minValue || v > maxValue) ? def : v;
}
