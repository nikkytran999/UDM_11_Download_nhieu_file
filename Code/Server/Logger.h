// ============================================================================
//  Logger.h  -  ghi log co timestamp, an toan khi nhieu thread cung ghi
//
//  Dinh dang moi dong:  [2026-12-13 10:15:42.123] [INFO] noi dung
//  Muc: INFO, WARN, ERROR. Ghi ra man hinh (ERROR ra stderr) va, neu da goi
//  Logger::init thanh cong, ghi them vao file (noi tiep, khong xoa log cu).
//  Moi dong duoc flush ngay de khong mat log khi chuong trinh sap.
//
//  Cac su kien Server bat buoc ghi: ket noi, ngat ket noi, bat dau tai, tai xong,
//  huy, loi, canh bao Path Traversal.
// ============================================================================
#pragma once

#include <string>

class Logger {
public:
    // Mo file log (tao thu muc cha neu can). Tra false neu khong mo duoc;
    // khi do Logger van ghi ra man hinh binh thuong.
    static bool init(const std::string& logFilePath);

    static void info(const std::string& msg);
    static void warn(const std::string& msg);
    static void error(const std::string& msg);

private:
    static void write(const char* level, const std::string& msg, bool toStderr);
};
