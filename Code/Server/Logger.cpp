#include "Logger.h"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>

namespace {
std::mutex    g_mutex;
std::ofstream g_file;

std::string timestamp() {
    using namespace std::chrono;
    auto now = system_clock::now();
    std::time_t t = system_clock::to_time_t(now);
    int ms = static_cast<int>(duration_cast<milliseconds>(now.time_since_epoch()).count() % 1000);
    std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    char buf[40];
    size_t n = std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &tmv);
    std::snprintf(buf + n, sizeof buf - n, ".%03d", ms);
    return buf;
}
} // namespace

bool Logger::init(const std::string& logFilePath) {
    std::lock_guard<std::mutex> lock(g_mutex);
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::path p(logFilePath);
    if (p.has_parent_path()) fs::create_directories(p.parent_path(), ec);
    if (g_file.is_open()) g_file.close();
    g_file.open(logFilePath, std::ios::app);
    if (!g_file.is_open()) {
        std::cerr << "[LOGGER] Khong mo duoc file log: " << logFilePath << std::endl;
        return false;
    }
    return true;
}

void Logger::write(const char* level, const std::string& msg, bool toStderr) {
    std::string line = "[" + timestamp() + "] [" + level + "] " + msg;
    std::lock_guard<std::mutex> lock(g_mutex);
    (toStderr ? std::cerr : std::cout) << line << std::endl;   // endl = xuong dong + flush
    if (g_file.is_open()) g_file << line << std::endl;
}

void Logger::info(const std::string& msg)  { write("INFO",  msg, false); }
void Logger::warn(const std::string& msg)  { write("WARN",  msg, false); }
void Logger::error(const std::string& msg) { write("ERROR", msg, true);  }
