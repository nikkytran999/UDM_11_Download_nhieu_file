// ============================================================================
//  Protocol.h  -  UDM_11: Download nhieu file (Multi-File Drag & Drop Downloader)
//
//  File dung chung cho Server va Client. Day la "hop dong" giua hai ben:
//  moi hang so, kieu du lieu va cach dong goi ban tin deu dinh nghia o day.
//  Chi sua file nay khi ca nhom da dong y (xem Dac ta du lieu).
//
//  Khuon dang mot ban tin (header 5 byte + payload):
//
//    [1 byte: MsgType] [4 byte: PayloadLength (uint32, big-endian)] [N byte: Payload]
//
//  Moi so nguyen nhieu byte dung Network Byte Order (big-endian).
//  Chuoi dung UTF-8, khong co ky tu ket thuc '\0'.
//
//  Neu dung MSVC va file nay hien sai dau tieng Viet, bien dich voi /utf-8.
// ============================================================================
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace proto {

// ---------------------------------------------------------------------------
//  Hang so chung
// ---------------------------------------------------------------------------

constexpr size_t   kHeaderSize = 5;            // 1 byte type + 4 byte length
constexpr uint32_t kMaxChunk   = 64 * 1024;    // kich thuoc toi da cua mot DATA_CHUNK

// Gia tri mac dinh, chi dung khi file cau hinh (.ini) thieu khoa tuong ung.
// Gia tri that luon doc tu server_config.ini / client_config.ini.
constexpr int kDefaultControlPort      = 8080;
constexpr int kDefaultDataPort         = 8081;
constexpr int kDefaultTimeoutSec       = 10;
constexpr int kDefaultMaxConcurrent    = 3;

// Gioi han do dai payload cho tung loai ban tin (xem maxPayload()).
constexpr uint32_t kMaxListPayload     = 4u * 1024 * 1024;  // JSON danh sach file
constexpr uint32_t kMaxFileNamePayload = 1024;              // ten file trong REQ_DOWNLOAD
constexpr uint32_t kMaxFileInfoPayload = 4096;              // RESP_FILE_INFO (ke ca thong bao loi)

// Do dai payload RESP_FILE_INFO khi thanh cong: 1 byte Status + 8 byte Size.
constexpr uint32_t kFileInfoOkSize     = 9;

// ---------------------------------------------------------------------------
//  Loai ban tin va ma trang thai
// ---------------------------------------------------------------------------

enum class MsgType : uint8_t {
    ReqList        = 0x01,  // Client -> Server (Control)  payload rong
    RespList       = 0x02,  // Server -> Client (Control)  JSON UTF-8 [{name,size,last_modified}]
    ReqDownload    = 0x03,  // Client -> Server (Data)     ten file UTF-8
    RespFileInfo   = 0x04,  // Server -> Client (Data)     1B Status + 8B Size | 1B Status + thong bao loi
    DataChunk      = 0x05,  // Server -> Client (Data)     nhi phan, toi da kMaxChunk byte
    CancelTransfer = 0x06   // Client -> Server (Data)     payload rong
};

enum class Status : uint8_t {
    Ok    = 0x00,
    Error = 0x01
};

// Chuyen enum sang byte de ghi len mang.
constexpr uint8_t toByte(MsgType t) { return static_cast<uint8_t>(t); }
constexpr uint8_t toByte(Status s)  { return static_cast<uint8_t>(s); }

// Kiem tra mot byte nhan tu mang co phai MsgType hop le khong.
constexpr bool isValidType(uint8_t b) { return b >= 0x01 && b <= 0x06; }

// Ten ban tin, dung cho log va debug.
inline const char* typeName(MsgType t) {
    switch (t) {
        case MsgType::ReqList:        return "REQ_LIST";
        case MsgType::RespList:       return "RESP_LIST";
        case MsgType::ReqDownload:    return "REQ_DOWNLOAD";
        case MsgType::RespFileInfo:   return "RESP_FILE_INFO";
        case MsgType::DataChunk:      return "DATA_CHUNK";
        case MsgType::CancelTransfer: return "CANCEL_TRANSFER";
    }
    return "UNKNOWN";
}

// Do dai payload toi da cho phep cua tung loai ban tin.
// Nguoi nhan phai tu choi (va dong ket noi) neu PayloadLength vuot gioi han nay.
inline uint32_t maxPayload(MsgType t) {
    switch (t) {
        case MsgType::ReqList:        return 0;
        case MsgType::RespList:       return kMaxListPayload;
        case MsgType::ReqDownload:    return kMaxFileNamePayload;
        case MsgType::RespFileInfo:   return kMaxFileInfoPayload;
        case MsgType::DataChunk:      return kMaxChunk;
        case MsgType::CancelTransfer: return 0;
    }
    return 0;
}

// ---------------------------------------------------------------------------
//  Cau truc ban tin
// ---------------------------------------------------------------------------

struct Header {
    MsgType  type;
    uint32_t length;   // so byte cua payload
};

struct Message {
    MsgType              type = MsgType::ReqList;
    std::vector<uint8_t> payload;
};

// ---------------------------------------------------------------------------
//  Doc / ghi so nguyen theo Network Byte Order (big-endian)
//  Tu ghep tung byte, khong ep kieu con tro, de tranh loi can le va endian.
// ---------------------------------------------------------------------------

inline void putU32(uint8_t* p, uint32_t v) {
    p[0] = static_cast<uint8_t>(v >> 24);
    p[1] = static_cast<uint8_t>(v >> 16);
    p[2] = static_cast<uint8_t>(v >> 8);
    p[3] = static_cast<uint8_t>(v);
}

inline uint32_t getU32(const uint8_t* p) {
    return (static_cast<uint32_t>(p[0]) << 24) |
           (static_cast<uint32_t>(p[1]) << 16) |
           (static_cast<uint32_t>(p[2]) << 8)  |
            static_cast<uint32_t>(p[3]);
}

inline void putU64(uint8_t* p, uint64_t v) {
    for (int i = 7; i >= 0; --i) {
        p[i] = static_cast<uint8_t>(v & 0xFF);
        v >>= 8;
    }
}

inline uint64_t getU64(const uint8_t* p) {
    uint64_t v = 0;
    for (int i = 0; i < 8; ++i) v = (v << 8) | p[i];
    return v;
}

// ---------------------------------------------------------------------------
//  Header: ghi va doc 5 byte dau cua ban tin
// ---------------------------------------------------------------------------

// Ghi header vao out (mang it nhat kHeaderSize byte).
inline void encodeHeader(uint8_t* out, MsgType type, uint32_t length) {
    out[0] = toByte(type);
    putU32(out + 1, length);
}

// Doc header tu in (kHeaderSize byte). Tra false neu type la hoac length vuot
// gioi han cho phep cua loai do -> nguoi nhan nen dong ket noi.
inline bool decodeHeader(const uint8_t* in, Header& out) {
    if (!isValidType(in[0])) return false;
    MsgType  t   = static_cast<MsgType>(in[0]);
    uint32_t len = getU32(in + 1);
    if (len > maxPayload(t)) return false;
    out.type   = t;
    out.length = len;
    return true;
}

// ---------------------------------------------------------------------------
//  RESP_FILE_INFO
//    Thanh cong: [0x00][8 byte Size]            (9 byte)
//    Loi       : [0x01][thong bao loi UTF-8]    (1 + do dai thong bao)
// ---------------------------------------------------------------------------

struct FileInfo {
    Status      status = Status::Error;
    uint64_t    size   = 0;      // hop le khi status == Ok
    std::string error;           // hop le khi status == Error
};

inline std::vector<uint8_t> makeFileInfoOk(uint64_t size) {
    std::vector<uint8_t> p(kFileInfoOkSize);
    p[0] = toByte(Status::Ok);
    putU64(p.data() + 1, size);
    return p;
}

inline std::vector<uint8_t> makeFileInfoError(const std::string& message) {
    // Cat bot neu thong bao qua dai de khong vuot kMaxFileInfoPayload.
    size_t n = message.size();
    if (n > kMaxFileInfoPayload - 1) n = kMaxFileInfoPayload - 1;
    std::vector<uint8_t> p;
    p.reserve(1 + n);
    p.push_back(toByte(Status::Error));
    p.insert(p.end(), message.begin(), message.begin() + static_cast<std::ptrdiff_t>(n));
    return p;
}

// Phan tich payload RESP_FILE_INFO. Tra false neu payload sai khuon dang.
inline bool parseFileInfo(const std::vector<uint8_t>& payload, FileInfo& out) {
    if (payload.empty()) return false;
    if (payload[0] == toByte(Status::Ok)) {
        if (payload.size() != kFileInfoOkSize) return false;
        out.status = Status::Ok;
        out.size   = getU64(payload.data() + 1);
        out.error.clear();
        return true;
    }
    if (payload[0] == toByte(Status::Error)) {
        out.status = Status::Error;
        out.size   = 0;
        out.error.assign(payload.begin() + 1, payload.end());
        return true;
    }
    return false;
}

} // namespace proto
