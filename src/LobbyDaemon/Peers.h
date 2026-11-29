// LobbyDaemon reconstruction - outgoing peer connections (NP, account-inventory, post-office).
#pragma once
#include "../BloodLib/Thread.h"
#include "Config.h"
#include <winsock2.h>
#include <vector>

namespace lobby {

class PeerConnector {
public:
    explicit PeerConnector(const AppConfig* cfg);
    ~PeerConnector();
    bool Start();
    void Stop();

private:
    const AppConfig* config_;
    HANDLE thread_;
    volatile bool stop_;
    std::vector<SOCKET> sockets_;
    static DWORD WINAPI ThreadProc(LPVOID param);
    void Run();
};

} // namespace lobby
