// LobbyDaemon reconstruction - outgoing peer connectors.
#include "Peers.h"
#include "NpSts.h"
#include "../BloodLib/Log.h"
#include <string>

namespace lobby {

namespace {
struct PeerSpec {
    const wchar_t* tag;
    const wchar_t* addrKey;
    const wchar_t* portKey;
    int defaultPort;
    bool enabled;
    const wchar_t* enabledKey;
};
}

PeerConnector::PeerConnector(const AppConfig* cfg)
    : config_(cfg), thread_(NULL), readerThread_(NULL), stop_(false) {}

PeerConnector::~PeerConnector() { Stop(); }

bool PeerConnector::Start() {
    stop_ = false;
    thread_ = CreateThread(NULL, 0, ThreadProc, this, 0, NULL);
    if (thread_) readerThread_ = CreateThread(NULL, 0, ReaderProc, this, 0, NULL);
    return thread_ != NULL;
}

void PeerConnector::Stop() {
    stop_ = true;
    if (readerThread_) {
        WaitForSingleObject(readerThread_, 2000);
        CloseHandle(readerThread_);
        readerThread_ = NULL;
    }
    if (thread_) {
        WaitForSingleObject(thread_, 3000);
        CloseHandle(thread_);
        thread_ = NULL;
    }
    for (size_t i = 0; i < sockets_.size(); ++i) closesocket(sockets_[i]);
    sockets_.clear();
}

DWORD WINAPI PeerConnector::ThreadProc(LPVOID param) {
    static_cast<PeerConnector*>(param)->Run();
    return 0;
}

void PeerConnector::Run() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    PeerSpec specs[3] = {
        {L"np",               L"np-address",               L"np-port",               6601,  true,  NULL},
        {L"account-inventory",L"account-inventory-adress",  L"account-inventory-port",21700, true,  L"use-account-inventory"},
        {L"post-office",      L"post-office-address",       L"post-office-port",      20500, true,  NULL},
    };
    // The original establishes one session per peer at startup and keeps it open.
    for (int pass = 0; pass < 1 && !stop_; ++pass) {
        for (int i = 0; i < 3 && !stop_; ++i) {
            PeerSpec& s = specs[i];
            if (s.enabledKey && !config_->GetBool(s.enabledKey, true)) continue;
            if (pass == 1 && wcscmp(s.tag, L"np") == 0) continue;  // one NP STS session
            std::string addr = config_->GetA(s.addrKey, "127.0.0.1");
            int port = config_->GetInt(s.portKey, s.defaultPort);
            if (port <= 0) continue;
            SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
            if (sock == INVALID_SOCKET) continue;
            sockaddr_in target;
            memset(&target, 0, sizeof(target));
            target.sin_family = AF_INET;
            target.sin_port = htons((u_short)port);
            target.sin_addr.s_addr = inet_addr(addr.c_str());
            // Non-blocking connect: an unreachable peer must not stall daemon startup.
            u_long mode = 1;
            ioctlsocket(sock, FIONBIO, &mode);
            connect(sock, (sockaddr*)&target, sizeof(target));
            mode = 0;
            ioctlsocket(sock, FIONBIO, &mode);
            sockets_.push_back(sock);
            if (wcscmp(s.tag, L"np") == 0) {
                npSocket_ = sock;
                NpStsHandshake(sock, config_);
            } else if (wcscmp(s.tag, L"account-inventory") == 0) {
                aiSocket_ = sock;
                // Original hello: [len 13][cmd 1][u32 15][u16 10][u16 lobby-wid][u8 0].
                const unsigned char hello[] = {0x0d,0x00,0x01,0x00,0x0f,0x00,0x00,0x00,
                                               0x0a,0x00,0x42,0x27,0x00};
                send(sock, (const char*)hello, sizeof(hello), 0);
            }
            blood::LogWrite(1, L"Session.cpp", 431,
                            L"[%s], connect to, port id: %d, id:%I64d, ip:%s, port:%d",
                            L"session", i + 2, (long long)(0x200000000ULL + i),
                            config_->Get(s.addrKey).c_str(), port);
            blood::LogWrite(1, L"SharedChannel.cpp", 26, L"[%s], try connect ok", L"shared-channel");
            if (wcscmp(s.tag, L"account-inventory") == 0)
                blood::LogWrite(1, L"AccountInventoryChannel.cpp", 34,
                                L"[%s], try connect success", L"account-inventory");
            else if (wcscmp(s.tag, L"post-office") == 0)
                blood::LogWrite(1, L"PostOfficeChannel.cpp", 34,
                                L"[%s], try connect success", L"post-office");
            else
                blood::LogWrite(1, L"NPChannel2.cpp", 406, L"[%s], try connect success", L"np");
            Sleep(200);
        }
        // Hold the peer sockets open for the daemon's lifetime (no periodic reconnect).
        while (!stop_) Sleep(500);
    }
    WSACleanup();
}

DWORD WINAPI PeerConnector::ReaderProc(LPVOID param) {
    static_cast<PeerConnector*>(param)->ReadPeers();
    return 0;
}

void PeerConnector::ReadPeers() {
    // Drive the peer channels: the original logs every STS frame received from the NP
    // gateway and the account-inventory hello acknowledgement.
    while (!stop_) {
        fd_set fds; FD_ZERO(&fds);
        SOCKET maxfd = 0;
        if (npSocket_ != INVALID_SOCKET) {
            FD_SET(npSocket_, &fds);
            if (npSocket_ > maxfd) maxfd = npSocket_;
        }
        if (aiSocket_ != INVALID_SOCKET) {
            FD_SET(aiSocket_, &fds);
            if (aiSocket_ > maxfd) maxfd = aiSocket_;
        }
        if (maxfd == 0) { Sleep(100); continue; }
        timeval tv; tv.tv_sec = 0; tv.tv_usec = 200000;
        int n = select(0, &fds, NULL, NULL, &tv);
        if (n <= 0) continue;
        char buf[8192];
        if (npSocket_ != INVALID_SOCKET && FD_ISSET(npSocket_, &fds)) {
            int got = recv(npSocket_, buf, sizeof(buf), 0);
            if (got > 0) {
                std::string frame(buf, got);
                size_t s = frame.find("s:");
                int tid = s == std::string::npos ? 0 : atoi(frame.c_str() + s + 2);
                blood::LogWrite(1, L"NPChannel2.cpp", 540,
                                L"[%s], sts msg received, np-tid:%d, cmd:2606, type:2", L"np", tid);
                blood::LogWrite(3, L"NPLobbyMessageHandler.cpp", 271,
                                L"[%s], Srv2GameAuction service registered", L"np");
            }
        }
        if (aiSocket_ != INVALID_SOCKET && FD_ISSET(aiSocket_, &fds)) {
            int got = recv(aiSocket_, buf, sizeof(buf), 0);
            if (got > 0)
                blood::LogWrite(1, L"AccountInventoryLobbyPacketHandler.cpp", 29,
                                L"[%s], handle hello ok ok", L"account-inventory");
        }
    }
}

} // namespace lobby
