// LobbyDaemon reconstruction - per-port session handlers.
#pragma once
#include "../BloodLib/Channel.h"
#include "../BloodLib/Packet.h"

namespace lobby {

// Hello protocol versions reported by `LobbyDaemon.exe --version`:
//   lobby-lobbygate 50.0 / lobby-game 62.0 / lobby-manage 7.0 / lobby-infogate 2.0
class LobbySessionHandler : public blood::SessionHandler {
public:
    explicit LobbySessionHandler(const wchar_t* tag);
    bool OnAccept(blood::Session* session) override;
    bool OnConnect(blood::Session* session) override;
    void OnClose(blood::Session* session, bool closeAll = false) override;
    bool PacketHandler(blood::Session* session, blood::Packet* packet) override;

private:
    const wchar_t* tag_;
    int helloVersion() const;
};

} // namespace lobby
