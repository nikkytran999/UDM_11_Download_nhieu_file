// ============================================================================
//  ConfigParser.h  -  doc file cau hinh dang KEY=VALUE (.ini don gian)
//
//  BAN TAM do Thanh vien 1 viet de Server chay duoc ngay tuan 1.
//  Thanh vien 4 se hoan thien (them kiem tra loi, ghi chu, ...) nhung GIU NGUYEN
//  cac ham duoi day de khong anh huong code cua nguoi khac.
//
//  Quy tac file: moi dong "KEY=VALUE"; dong bat dau bang # hoac ; la ghi chu;
//  khoang trang hai dau KEY va VALUE bi bo.
// ============================================================================
#pragma once

#include <map>
#include <string>

using IniMap = std::map<std::string, std::string>;

// Doc file. Tra false neu khong mo duoc file (map van hop le, co the rong).
bool parseIniFile(const std::string& path, IniMap& out);

// Lay gia tri; thieu khoa hoac sai kieu thi tra gia tri mac dinh.
std::string getString(const IniMap& m, const std::string& key, const std::string& def);
int         getInt(const IniMap& m, const std::string& key, int def);
