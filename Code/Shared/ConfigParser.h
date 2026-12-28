// ============================================================================
//  ConfigParser.h  -  doc file cau hinh dang KEY=VALUE (.ini don gian)
//
//  Quy tac file:
//    - Moi dong "KEY=VALUE"; khoang trang hai dau KEY va VALUE bi bo.
//    - Dong bat dau bang # hoac ; la ghi chu (khong ho tro ghi chu cuoi dong).
//    - Dong sai khuon dang bi bo qua; khoa trung lap thi lay gia tri sau cung.
//      Ca hai truong hop deu sinh canh bao.
//    - Chap nhan file UTF-8 co BOM (Notepad tren Windows hay them).
//
//  Dung chung cho Server va Client nen khong tu ghi log: canh bao duoc tra ve
//  qua tham so de noi goi tu quyet dinh cach hien thi.
// ============================================================================
#pragma once

#include <map>
#include <string>
#include <vector>

using IniMap = std::map<std::string, std::string>;

// Doc file. Tra false neu khong mo duoc file (map van hop le, co the rong).
// Neu warnings khac nullptr, them vao do mot canh bao cho moi dong co van de.
bool parseIniFile(const std::string& path, IniMap& out,
                  std::vector<std::string>* warnings = nullptr);

// Lay gia tri; thieu khoa hoac sai kieu thi tra gia tri mac dinh.
// So nguyen phai chiem tron gia tri: "80abc" bi coi la sai kieu.
std::string getString(const IniMap& m, const std::string& key, const std::string& def);
int         getInt(const IniMap& m, const std::string& key, int def);

// Nhu getInt, nhung gia tri ngoai [minValue, maxValue] cung tra ve mac dinh.
int         getIntInRange(const IniMap& m, const std::string& key, int def,
                          int minValue, int maxValue);
