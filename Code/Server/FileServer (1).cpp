#include "FileServer.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <exception>
#include <fstream>
#include <thread>
#include <vector>

#include "FileList.h"
#include "Logger.h"
#include "PathGuard.h"

namespace fs = std::filesystem;

namespace {

// Ten file la du lieu tu mang: lam sach truoc khi ghi log (chong gia mao dong log).
std::string printable(const std::string& s) {
    std::string out = s.substr(0, 200);
    for (char& ch : out)
        if (static_cast<unsigned char>(ch) < 0x20 || ch == 0x7F) ch = '?';
    if (s.size() > 200) out += "...";
    return out;
}

std::string formatSize(uint64_t bytes) {
    char buf[32];
    if (bytes >= (1ull << 30))      std::snprintf(buf, sizeof buf, "%.2f GB", bytes / double(1ull << 30));
    else if (bytes >= (1ull << 20)) std::snprintf(buf, sizeof buf, "%.2f MB", bytes / double(1ull << 20));
    else if (bytes >= (1ull << 10)) std::snprintf(buf, sizeof buf, "%.2f KB", bytes / double(1ull << 10));
    else                            std::snprintf(buf, sizeof buf, "%llu B", static_cast<unsigned long long>(bytes));
    return buf;
}

} // namespace

FileServer::FileServer(ServerConfig cfg) : cfg_(std::move(cfg)) {}

bool FileServer::run() {
    std::error_code ec;
    fs::create_directories(cfg_.sharedDir, ec);   // tao thu muc chia se neu chua co

    std::string err;
    socket_t ctl = createListener(cfg_.controlPort, err);
    if (ctl == kInvalidSocket) { Logger::error(err); return false; }
    socket_t dat = createListener(cfg_.dataPort, err);
    if (dat == kInvalidSocket) { Logger::error(err); closeSock(ctl); return false; }
    ctl_ = ctl;
    dat_ = dat;

    Logger::info("Server san sang. Control port " + std::to_string(cfg_.controlPort) +
                 ", Data port " + std::to_string(cfg_.dataPort) +
                 ", thu muc chia se: " + cfg_.sharedDir.string());

    std::thread t1(&FileServer::acceptLoop, this, ctl, &FileServer::handleControl, "control");
    std::thread t2(&FileServer::acceptLoop, this, dat, &FileServer::handleData, "data");
    t1.join();
    t2.join();

    // Cho cac thread ket noi con lai thoat (toi da ~ timeout + 2 giay).
    for (int i = 0; i < (cfg_.timeoutSec + 2) * 10 && active_ > 0; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

    Logger::info("Server da dung");
    return true;
}

void FileServer::stop() {
    running_ = false;
    socket_t c = ctl_.exchange(kInvalidSocket);
    socket_t d = dat_.exchange(kInvalidSocket);
    shutdownSock(c);   // danh thuc accept() dang cho
    shutdownSock(d);
    closeSock(c);
    closeSock(d);
}

void FileServer::acceptLoop(socket_t listener, Handler handler, const char* tag) {
    while (running_) {
        sockaddr_in addr{};
        socklen_t   alen = sizeof addr;
        socket_t c = accept(listener, reinterpret_cast<sockaddr*>(&addr), &alen);
        if (c == kInvalidSocket) {
            if (!running_) break;
            continue;                                   // loi tam thoi, thu lai
        }
        if (active_ >= kMaxConnections) {
            Logger::warn(std::string("Tu choi ket noi (") + tag + "): vuot gioi han " +
                         std::to_string(kMaxConnections));
            closeSock(c);
            continue;
        }
        ++active_;
        std::string ip = addrToString(addr);
        std::thread([this, c, handler, ip] {
            try {
                setNoDelay(c);
                setTimeouts(c, cfg_.timeoutSec);
                (this->*handler)(c, ip);
            } catch (const std::exception& e) {
                Logger::error(ip + " loi: " + e.what());
            } catch (...) {
                Logger::error(ip + " loi khong xac dinh");
            }
            closeSock(c);
            --active_;
        }).detach();
    }
}

// ---------------------------------------------------------------------------
//  Control: giu ket noi lau dai, tra danh sach file
// ---------------------------------------------------------------------------
void FileServer::handleControl(socket_t c, const std::string& ip) {
    Logger::info(ip + " ket noi (control)");
    proto::Message m;
    while (running_) {
        IoResult r = recvMessage(c, m);
        if (r == IoResult::Timeout) continue;           // im lang la binh thuong tren kenh Control
        if (r == IoResult::Closed) break;

        if (m.type != proto::MsgType::ReqList) {
            Logger::warn(ip + " gui " + proto::typeName(m.type) + " tren kenh control, dong ket noi");
            break;
        }
        std::string json = buildListJson(cfg_.sharedDir);   // quet lai moi lan: luon moi nhat
        if (!sendMessage(c, proto::MsgType::RespList,
                         reinterpret_cast<const uint8_t*>(json.data()),
                         static_cast<uint32_t>(json.size()))) {
            Logger::warn(ip + " loi gui danh sach file");
            break;
        }
    }
    Logger::info(ip + " ngat ket noi (control)");
}

// ---------------------------------------------------------------------------
//  Data: moi ket noi tai mot file
//    REQ_DOWNLOAD -> RESP_FILE_INFO -> DATA_CHUNK x N (hoac CANCEL_TRANSFER tu Client)
// ---------------------------------------------------------------------------
void FileServer::handleData(socket_t c, const std::string& ip) {
    // 1. Nhan yeu cau
    proto::Message req;
    if (recvMessage(c, req) != IoResult::Ok || req.type != proto::MsgType::ReqDownload) {
        Logger::warn(ip + " ket noi data khong gui REQ_DOWNLOAD hop le");
        return;
    }
    const std::string name = std::string(req.payload.begin(), req.payload.end());
    const std::string shown = printable(name);

    // 2. Kiem tra ten file (chong Path Traversal)
    fs::path path;
    std::string reason;
    if (!resolveSafePath(cfg_.sharedDir, name, path, &reason)) {
        if (reason == "traversal")
            Logger::warn(ip + " CANH BAO Path Traversal bi chan: " + shown);
        else
            Logger::warn(ip + " yeu cau file khong hop le (" + reason + "): " + shown);
        sendMessage(c, proto::MsgType::RespFileInfo,
                    proto::makeFileInfoError(reason == "not_found" ? "File not found"
                                                                   : "Invalid file name"));
        finishSending(c, 2);
        return;
    }

    // 3. Mo file va gui thong tin
    std::ifstream in(path, std::ios::binary);
    std::error_code ec;
    uint64_t size = fs::file_size(path, ec);
    if (!in || ec) {
        Logger::error(ip + " khong mo duoc file: " + shown);
        sendMessage(c, proto::MsgType::RespFileInfo, proto::makeFileInfoError("Cannot open file"));
        finishSending(c, 2);
        return;
    }
    if (!sendMessage(c, proto::MsgType::RespFileInfo, proto::makeFileInfoOk(size))) {
        Logger::warn(ip + " ngat khi gui RESP_FILE_INFO: " + shown);
        return;
    }
    Logger::info(ip + " bat dau tai: " + shown + " (" + formatSize(size) + ")");

    // 4. Gui tung khoi toi da 64 KB
    const auto t0 = std::chrono::steady_clock::now();
    std::vector<uint8_t> buf(proto::kMaxChunk);
    uint64_t sent = 0;
    while (sent < size) {
        // Client gui gi do (CANCEL_TRANSFER) hoac da dong ket noi?
        if (hasPendingData(c)) {
            proto::Message m;
            IoResult rr = recvMessage(c, m);
            if (rr == IoResult::Ok && m.type == proto::MsgType::CancelTransfer)
                Logger::info(ip + " huy tai: " + shown + " (da gui " + formatSize(sent) + ")");
            else
                Logger::warn(ip + " ngat khi tai: " + shown + " (da gui " + formatSize(sent) + ")");
            return;
        }

        size_t want = static_cast<size_t>(std::min<uint64_t>(proto::kMaxChunk, size - sent));
        in.read(reinterpret_cast<char*>(buf.data()), static_cast<std::streamsize>(want));
        std::streamsize n = in.gcount();
        if (n <= 0) {                                   // file bi cat ngan trong luc gui
            Logger::error(ip + " file ngan hon du kien, dung gui: " + shown);
            return;                                     // dong socket: Client thay thieu byte -> Failed
        }
        if (!sendMessage(c, proto::MsgType::DataChunk, buf.data(), static_cast<uint32_t>(n))) {
            Logger::warn(ip + " loi gui khi tai: " + shown + " (da gui " + formatSize(sent) + ")");
            return;
        }
        sent += static_cast<uint64_t>(n);
    }

    // 5. Xong: cho Client doc het roi moi dong
    finishSending(c, 2);
    double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    char speed[32];
    std::snprintf(speed, sizeof speed, "%.1f MB/s", sec > 0 ? (size / 1048576.0) / sec : 0.0);
    Logger::info(ip + " tai xong: " + shown + " (" + formatSize(size) + ", " + speed + ")");
}
