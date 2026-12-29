// ============================================================================
//  SocketUtils.h  -  UDM_11: lop boc socket dung chung cho Server va Client
//
//  Che giau su khac biet Winsock2 (Windows) / POSIX socket (Linux) va cung cap
//  cac ham gui/nhan tron ven theo giao thuc trong Protocol.h.
//
//  Quy uoc loi:
//    - sendAll / sendMessage tra false khi loi (doi phuong dong, het timeout gui).
//    - recvAll / recvMessage tra IoResult:
//        Ok      : doc du du lieu.
//        Timeout : het thoi gian cho TRUOC KHI nhan duoc byte nao (dang roi, khong
//                  phai loi). Chi xuat hien o dau ban tin.
//        Closed  : doi phuong dong ket noi, loi mang, ban tin sai khuon dang,
//                  hoac timeout giua chung mot ban tin -> nen dong socket.
// ============================================================================
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "Protocol.h"

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #include <winsock2.h>
  #include <ws2tcpip.h>
  using socket_t = SOCKET;
  constexpr socket_t kInvalidSocket = INVALID_SOCKET;
#else
  #include <arpa/inet.h>
  #include <netinet/in.h>
  #include <poll.h>
  #include <sys/socket.h>
  #include <unistd.h>
  using socket_t = int;
  constexpr socket_t kInvalidSocket = -1;
#endif

enum class IoResult { Ok, Timeout, Closed };

// --- Khoi tao / don dep --------------------------------------------------------
bool netInit();        // Windows: WSAStartup. Linux: bo qua SIGPIPE. Goi 1 lan dau chuong trinh.
void netCleanup();     // Windows: WSACleanup.

// --- Quan ly socket ------------------------------------------------------------
void closeSock(socket_t s);
void shutdownSock(socket_t s);                    // ngat ca hai chieu, danh thuc accept/recv dang cho
void setTimeouts(socket_t s, int sec);            // SO_RCVTIMEO va SO_SNDTIMEO (giay)
void setNoDelay(socket_t s);                      // TCP_NODELAY: gui ngay ban tin nho, khong cho gop goi
void finishSending(socket_t s, int waitSec);      // bao "da gui het", cho doi phuong doc xong roi dong (tranh mat byte cuoi)
socket_t createListener(int port, std::string& err);   // bind 0.0.0.0:port + listen
socket_t connectTo(const std::string& ip, int port, int timeoutSec, std::string& err);  // dung cho Client
std::string addrToString(const sockaddr_in& addr);

// --- Gui / nhan nhi phan -------------------------------------------------------
bool     sendAll(socket_t s, const void* data, size_t len);
IoResult recvAll(socket_t s, void* buf, size_t len);
bool     hasPendingData(socket_t s);              // co du lieu dang cho doc khong (khong chan)

// --- Gui / nhan ban tin theo Protocol.h ---------------------------------------
bool     sendMessage(socket_t s, proto::MsgType type, const uint8_t* data, uint32_t len);
bool     sendMessage(socket_t s, proto::MsgType type, const std::vector<uint8_t>& payload);
IoResult recvMessage(socket_t s, proto::Message& msg);
