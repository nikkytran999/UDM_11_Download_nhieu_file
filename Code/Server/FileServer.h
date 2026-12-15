// ============================================================================
//  FileServer.h  -  Server UDM_11
//
//  Mo hinh luong: moi ket noi mot thread (thread-per-connection).
//    - Control listener (mac dinh 8080): Client giu ket noi lau dai, gui REQ_LIST.
//    - Data listener    (mac dinh 8081): moi file tai tren mot ket noi rieng.
// ============================================================================
#pragma once

#include <atomic>
#include <filesystem>
#include <string>

#include "Protocol.h"
#include "SocketUtils.h"

struct ServerConfig {
    int                   controlPort = proto::kDefaultControlPort;
    int                   dataPort    = proto::kDefaultDataPort;
    std::filesystem::path sharedDir   = "./shared";
    int                   timeoutSec  = proto::kDefaultTimeoutSec;
};

class FileServer {
public:
    explicit FileServer(ServerConfig cfg);

    // Mo hai port va phuc vu cho den khi stop() duoc goi. Chan luong goi.
    // Tra false neu khong mo duoc port.
    bool run();

    // An toan khi goi tu signal handler (chi dung atomic va dong socket).
    void stop();

private:
    using Handler = void (FileServer::*)(socket_t, const std::string&);

    void acceptLoop(socket_t listener, Handler handler, const char* tag);
    void handleControl(socket_t client, const std::string& ip);
    void handleData(socket_t client, const std::string& ip);

    ServerConfig       cfg_;
    std::atomic<bool>  running_{true};
    std::atomic<int>   active_{0};            // so ket noi dang phuc vu
    std::atomic<socket_t> ctl_{kInvalidSocket};
    std::atomic<socket_t> dat_{kInvalidSocket};

    static constexpr int kMaxConnections = 64;
};
