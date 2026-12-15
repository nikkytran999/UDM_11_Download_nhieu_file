#include "SocketUtils.h"

#include <cerrno>
#include <csignal>
#include <cstring>

// ---------------------------------------------------------------------------
//  Khac biet theo nen tang
// ---------------------------------------------------------------------------
#ifdef _WIN32
  static bool lastErrorIsTimeout()   { return WSAGetLastError() == WSAETIMEDOUT; }
  static bool lastErrorIsInterrupt() { return false; }
  static const int kSendFlags = 0;
#else
  static bool lastErrorIsTimeout()   { return errno == EAGAIN || errno == EWOULDBLOCK; }
  static bool lastErrorIsInterrupt() { return errno == EINTR; }
  #ifdef MSG_NOSIGNAL
    static const int kSendFlags = MSG_NOSIGNAL;
  #else
    static const int kSendFlags = 0;
  #endif
#endif

static std::string lastErrorText() {
#ifdef _WIN32
    return "WSA error " + std::to_string(WSAGetLastError());
#else
    return std::string(strerror(errno));
#endif
}

// ---------------------------------------------------------------------------
//  Khoi tao / don dep
// ---------------------------------------------------------------------------
bool netInit() {
#ifdef _WIN32
    WSADATA wsa;
    return WSAStartup(MAKEWORD(2, 2), &wsa) == 0;
#else
    std::signal(SIGPIPE, SIG_IGN);   // ghi vao socket da dong khong lam sap chuong trinh
    return true;
#endif
}

void netCleanup() {
#ifdef _WIN32
    WSACleanup();
#endif
}

// ---------------------------------------------------------------------------
//  Quan ly socket
// ---------------------------------------------------------------------------
void closeSock(socket_t s) {
    if (s == kInvalidSocket) return;
#ifdef _WIN32
    closesocket(s);
#else
    close(s);
#endif
}

void shutdownSock(socket_t s) {
    if (s == kInvalidSocket) return;
#ifdef _WIN32
    shutdown(s, SD_BOTH);
#else
    shutdown(s, SHUT_RDWR);
#endif
}

void setTimeouts(socket_t s, int sec) {
#ifdef _WIN32
    DWORD ms = static_cast<DWORD>(sec) * 1000;   // Windows: mili giay
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&ms), sizeof ms);
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&ms), sizeof ms);
#else
    timeval tv{};                                 // Linux: timeval
    tv.tv_sec = sec;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
#endif
}

socket_t createListener(int port, std::string& err) {
    socket_t s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == kInvalidSocket) { err = "socket() that bai: " + lastErrorText(); return kInvalidSocket; }

#ifndef _WIN32
    int yes = 1;   // cho phep chay lai Server ngay ma khong cho TIME_WAIT (khong dung tren Windows)
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
#endif

    sockaddr_in a{};
    a.sin_family      = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    a.sin_port        = htons(static_cast<uint16_t>(port));
    if (bind(s, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) {
        err = "bind() port " + std::to_string(port) + " that bai: " + lastErrorText();
        closeSock(s);
        return kInvalidSocket;
    }
    if (listen(s, 32) != 0) {
        err = "listen() that bai: " + lastErrorText();
        closeSock(s);
        return kInvalidSocket;
    }
    return s;
}

socket_t connectTo(const std::string& ip, int port, int timeoutSec, std::string& err) {
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port   = htons(static_cast<uint16_t>(port));
    if (inet_pton(AF_INET, ip.c_str(), &a.sin_addr) != 1) {
        err = "Dia chi IP khong hop le: " + ip;
        return kInvalidSocket;
    }
    socket_t s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == kInvalidSocket) { err = "socket() that bai: " + lastErrorText(); return kInvalidSocket; }
    setTimeouts(s, timeoutSec);   // timeout cung ap dung cho connect() tren Linux (SO_SNDTIMEO)
    if (connect(s, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) {
        err = "Khong ket noi duoc " + ip + ":" + std::to_string(port) + " (" + lastErrorText() + ")";
        closeSock(s);
        return kInvalidSocket;
    }
    return s;
}

std::string addrToString(const sockaddr_in& addr) {
    char buf[INET_ADDRSTRLEN] = {0};
    inet_ntop(AF_INET, &addr.sin_addr, buf, sizeof buf);
    return std::string(buf) + ":" + std::to_string(ntohs(addr.sin_port));
}

// ---------------------------------------------------------------------------
//  Gui / nhan nhi phan
// ---------------------------------------------------------------------------
bool sendAll(socket_t s, const void* data, size_t len) {
    const char* p = static_cast<const char*>(data);
    size_t sent = 0;
    while (sent < len) {
        size_t want = len - sent;
        if (want > (1u << 30)) want = (1u << 30);
        int n = static_cast<int>(send(s, p + sent, static_cast<int>(want), kSendFlags));
        if (n > 0) { sent += static_cast<size_t>(n); continue; }
        if (n < 0 && lastErrorIsInterrupt()) continue;
        return false;
    }
    return true;
}

IoResult recvAll(socket_t s, void* buf, size_t len) {
    char* p = static_cast<char*>(buf);
    size_t got = 0;
    while (got < len) {
        int n = static_cast<int>(recv(s, p + got, static_cast<int>(len - got), 0));
        if (n > 0) { got += static_cast<size_t>(n); continue; }
        if (n < 0 && lastErrorIsInterrupt()) continue;
        if (n < 0 && got == 0 && lastErrorIsTimeout()) return IoResult::Timeout;
        return IoResult::Closed;   // doi phuong dong, loi, hoac timeout giua chung
    }
    return IoResult::Ok;
}

bool hasPendingData(socket_t s) {
#ifdef _WIN32
    WSAPOLLFD p{};
    p.fd = s; p.events = POLLRDNORM;
    return WSAPoll(&p, 1, 0) > 0;
#else
    pollfd p{};
    p.fd = s; p.events = POLLIN;
    return poll(&p, 1, 0) > 0;     // ke ca khi doi phuong da dong (recv se tra 0)
#endif
}

// ---------------------------------------------------------------------------
//  Gui / nhan ban tin
// ---------------------------------------------------------------------------
bool sendMessage(socket_t s, proto::MsgType type, const uint8_t* data, uint32_t len) {
    uint8_t h[proto::kHeaderSize];
    proto::encodeHeader(h, type, len);
    return sendAll(s, h, sizeof h) && (len == 0 || sendAll(s, data, len));
}

bool sendMessage(socket_t s, proto::MsgType type, const std::vector<uint8_t>& payload) {
    return sendMessage(s, type, payload.data(), static_cast<uint32_t>(payload.size()));
}

IoResult recvMessage(socket_t s, proto::Message& msg) {
    uint8_t h[proto::kHeaderSize];
    IoResult r = recvAll(s, h, sizeof h);
    if (r != IoResult::Ok) return r;               // Timeout chi hop le o dau ban tin

    proto::Header hd;
    if (!proto::decodeHeader(h, hd)) return IoResult::Closed;   // type la / payload qua lon

    msg.type = hd.type;
    msg.payload.resize(hd.length);
    if (hd.length == 0) return IoResult::Ok;
    return recvAll(s, msg.payload.data(), hd.length) == IoResult::Ok ? IoResult::Ok : IoResult::Closed;
}
