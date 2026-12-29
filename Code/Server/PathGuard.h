// ============================================================================
//  PathGuard.h  -  kiem tra ten file tu Client truoc khi mo (chong Path Traversal)
//
//  Ten file nhan tu mang la du lieu KHONG TIN CAY. Chi chap nhan TEN FILE TRON
//  (khong co duong dan), nam truc tiep trong SHARED_DIR.
//
//  Ma ly do (reason) khi bi tu choi:
//    "invalid_name" : rong, qua dai, co ky tu dieu khien hoac ky tu cam
//    "traversal"    : co dau phan cach thu muc, "..", duong dan tuyet doi, hoac
//                     sau khi chuan hoa file nam ngoai SHARED_DIR (ke ca symlink)
//    "not_found"    : khong ton tai hoac khong phai file thuong
//
//  Server ghi log WARN cho "traversal" (TC-05) va tra RESP_FILE_INFO Status 0x01.
// ============================================================================
#pragma once

#include <filesystem>
#include <string>

// Chi kiem tra ten (khong dung den o dia).
bool isSafeFileName(const std::string& name, std::string* reason = nullptr);

// Kiem tra ten, chuan hoa duong dan, xac nhan file nam dung trong sharedDir.
// Thanh cong: out la duong dan tuyet doi cua file.
bool resolveSafePath(const std::filesystem::path& sharedDir, const std::string& name,
                     std::filesystem::path& out, std::string* reason = nullptr);
