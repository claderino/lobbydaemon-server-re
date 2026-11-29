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
    HANDLE readerThread_;
    volatile bool stop_;
    std::vector<SOCKET> sockets_;
    SOCKET npSocket_ = INVALID_SOCKET;
    SOCKET aiSocket_ = INVALID_SOCKET;
    static DWORD WINAPI ThreadProc(LPVOID param);
    static DWORD WINAPI ReaderProc(LPVOID param);
    void Run();
    void ReadPeers();
    void ReconnectNp();
};

} // namespace lobby
