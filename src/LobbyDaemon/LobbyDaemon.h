// LobbyDaemon reconstruction - application daemon lifecycle.
#pragma once
#include "../BloodLib/Daemon.h"
#include "Config.h"
#include <string>

namespace lobby {

class Db;
class PeerConnector;

class LobbyDaemon : public blood::Daemon {
public:
    LobbyDaemon();
    virtual ~LobbyDaemon();

    // blood::Daemon interface (16-slot vtable order)
    const wchar_t* GetServiceName() override { return L"LobbyDaemon"; }
    const wchar_t* GetLogTag() override { return L"lobbyd"; }
    const wchar_t* GetName() override { return L"LobbyDaemon"; }
    const wchar_t* GetDescription() override { return L"Blade&Soul Lobby Daemon"; }
    int GetTimerInterval() override;
    int GetTimerMaxTime() override;
    void PrintVersion() override;
    bool initLog() override;
    bool setStatus(int status) override;
    bool initialize() override;
    bool initNetwork() override;
    bool onStart() override;
    void shutdown() override;
    bool reload(const wchar_t* what, int kind) override;

    const AppConfig* Config() const { return config_; }

private:
    AppConfig* config_;
    Db* db_;
    PeerConnector* peers_;
};

} // namespace lobby
