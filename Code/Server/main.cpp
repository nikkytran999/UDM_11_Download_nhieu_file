// ============================================================================
//  main.cpp  -  diem vao cua Server UDM_11
//  Cach chay:  Server [duong-dan-file-cau-hinh]     (mac dinh: server_config.ini)
// ============================================================================
#include <csignal>
#include <iostream>
#include <vector>

#include "ConfigParser.h"
#include "FileServer.h"
#include "Logger.h"
#include "SocketUtils.h"

static FileServer* g_server = nullptr;

static void onSignal(int) {
    if (g_server) g_server->stop();
}

static ServerConfig loadConfig(const std::string& path) {
    ServerConfig cfg;
    IniMap ini;
    std::vector<std::string> warnings;
    bool found = parseIniFile(path, ini, &warnings);

    cfg.controlPort = getIntInRange(ini, "CONTROL_PORT", proto::kDefaultControlPort, 1, 65535);
    cfg.dataPort    = getIntInRange(ini, "DATA_PORT", proto::kDefaultDataPort, 1, 65535);
    cfg.sharedDir   = getString(ini, "SHARED_DIR", "./shared");
    cfg.timeoutSec  = getIntInRange(ini, "SOCKET_TIMEOUT_SEC", proto::kDefaultTimeoutSec, 1, 3600);

    // Logger chua duoc mo luc nay nen ghi canh bao sau khi init (xem main).
    if (!found) warnings.insert(warnings.begin(), "Khong doc duoc " + path + ", dung gia tri mac dinh");
    for (const auto& w : warnings) Logger::warn("Cau hinh: " + w);
    return cfg;
}

int main(int argc, char** argv) {
    if (!netInit()) {
        std::cerr << "Khong khoi tao duoc mang\n";
        return 1;
    }
    Logger::init("server.log");

    ServerConfig cfg = loadConfig(argc > 1 ? argv[1] : "server_config.ini");
    if (cfg.controlPort == cfg.dataPort) {
        Logger::error("CONTROL_PORT va DATA_PORT khong duoc trung nhau");
        netCleanup();
        return 1;
    }

    FileServer server(cfg);
    g_server = &server;
    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);

    bool ok = server.run();
    g_server = nullptr;
    netCleanup();
    return ok ? 0 : 1;
}
