#include "FileServer.h"

#include <chrono>
#include <exception>
#include <thread>

#include "Logger.h"

namespace fs = std::filesystem;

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
//  TUAN 2-3: thay "[]" bang danh sach that quet tu sharedDir.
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
        static const std::string kEmptyList = "[]";     // TODO tuan 2-3
        sendMessage(c, proto::MsgType::RespList,
                    reinterpret_cast<const uint8_t*>(kEmptyList.data()),
                    static_cast<uint32_t>(kEmptyList.size()));
    }
    Logger::info(ip + " ngat ket noi (control)");
}

// ---------------------------------------------------------------------------
//  Data: moi ket noi tai mot file
//  TUAN 2-3: kiem tra duong dan an toan, gui RESP_FILE_INFO va DATA_CHUNK.
// ---------------------------------------------------------------------------
void FileServer::handleData(socket_t c, const std::string& ip) {
    proto::Message req;
    if (recvMessage(c, req) != IoResult::Ok || req.type != proto::MsgType::ReqDownload) {
        Logger::warn(ip + " ket noi data khong gui REQ_DOWNLOAD hop le");
        return;
    }
    std::string name(req.payload.begin(), req.payload.end());
    Logger::info(ip + " yeu cau tai: " + name + " (chua cai dat)");
    sendMessage(c, proto::MsgType::RespFileInfo, proto::makeFileInfoError("Not implemented yet"));
}
