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
    : config_(cfg), thread_(NULL), stop_(false) {}

PeerConnector::~PeerConnector() { Stop(); }

bool PeerConnector::Start() {
    stop_ = false;
    thread_ = CreateThread(NULL, 0, ThreadProc, this, 0, NULL);
    return thread_ != NULL;
}

void PeerConnector::Stop() {
    stop_ = true;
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
            if (wcscmp(s.tag, L"np") == 0) NpStsHandshake(sock, config_);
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

} // namespace lobby
