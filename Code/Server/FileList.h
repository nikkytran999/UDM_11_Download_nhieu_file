// ============================================================================
//  FileList.h  -  tao JSON danh sach file cho RESP_LIST
//
//  Dinh dang (xem Dac ta du lieu):
//    [{"name":"report.pdf","size":1048576,"last_modified":"2026-12-10T14:30:00"}, ...]
//
//  Quy tac: chi liet ke FILE THUONG o cap dau cua sharedDir; bo qua thu muc con,
//  file an (ten bat dau bang dau cham, hoac co thuoc tinh Hidden tren Windows) va
//  file co ten khong an toan (khong the tai ve). Sap xep theo ten. Khong vuot
//  proto::kMaxListPayload.
// ============================================================================
#pragma once

#include <filesystem>
#include <string>

std::string buildListJson(const std::filesystem::path& sharedDir);
