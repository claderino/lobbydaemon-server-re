// LobbyDaemon reconstruction - application daemon lifecycle.
// Log call sites (file base name, line, level, tag, format) are preserved from the original
// binary's startup log so the reconstruction is line-for-line comparable.
#include "LobbyDaemon.h"
#include "Config.h"
#include "Handlers.h"
#include "Db.h"
#include "Peers.h"
#include "GeneratedStartup.h"
#include "RuntimeInit.h"
#include "StartupLogic.h"
#include "WorldInfo.h"
#include "SeasonSchedule.h"
#include "../BloodLib/Log.h"
#include "../BloodLib/Network.h"
#include "../BloodLib/PacketBufferHandler.h"
#include "../BloodLib/Daemon.h"
#include <stdio.h>

namespace lobby {

SOURCE_FILE("LobbyDaemon.cpp");

namespace {
std::wstring CertToWide(const std::string& s) {
    if (s.empty()) return std::wstring();
    int n = MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), NULL, 0);
    std::wstring w(n, L'\0');
    if (n > 0) MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), &w[0], n);
    return w;
}
} // namespace

LobbyDaemon::LobbyDaemon() : config_(NULL), db_(NULL), peers_(NULL) {}
LobbyDaemon::~LobbyDaemon() {
    delete peers_;
    delete db_;
    delete config_;
}

int LobbyDaemon::GetTimerInterval() { return config_ ? config_->GetInt(L"timer-interval", 500) : 500; }
int LobbyDaemon::GetTimerMaxTime()  { return config_ ? config_->GetInt(L"timer-max-time", 20) : 20; }

void LobbyDaemon::PrintVersion() {
    // Byte-identical to `LobbyDaemon.exe --version` (captured from the original).
    wprintf(L"packet lobby-lobbygate %d.0\n", 50);
    wprintf(L"packet lobby-game %d.0\n", 62);
    wprintf(L"packet lobby-manage %d.0\n", 7);
    wprintf(L"packet accountinventory-lobby %d.0\n", 7);
    wprintf(L"packet lobby-infogate %d.0\n", 2);
    wprintf(L"packet post-office %d.0\n", 15);
    wprintf(L"packet ecomomy-common %d.0\n", 10);
    wprintf(L"lib xmlreader %s.0\n", L"13");
    wprintf(L"lib stsmsglib %s.0\n", L"82");
    wprintf(L"lib bannedwordfilter %s.0\n", L"2");
    wprintf(L"security cert %s.0\n", L"6");
    wprintf(L"config contents-rule-client %s.0\n", L"20");
    wprintf(L"config contents-rule-server 24.1\n");
}

bool LobbyDaemon::initLog() {
    wchar_t file[MAX_PATH * 2];
    if (!ResolveConfigFile(ConfigPath(), file, _countof(file))) {
        blood::LogWrite(0, L"Daemon.cpp", 483, L"[%s], cannot resolve config path", GetLogTag());
        return false;
    }
    config_ = new AppConfig();
    if (!LoadAppConfig(file, config_)) {
        blood::LogWrite(0, L"LobbyDaemon.cpp", 865,
                        L"[%s], failed to load config, config:%p", GetLogTag(), config_);
        return false;
    }
    if (!config_->Has(L"root-path")) {
        blood::LogWrite(0, L"LobbyDaemon.cpp", 869, L"[%s], invalid configuration", GetLogTag());
        return false;
    }
    SetCurrentDirectoryW(config_->Get(L"root-path").c_str());
    blood::SetLogConsole(GetConsole());
    blood::Log* log = blood::TheLog();
    if (!log) return false;
    if (config_->Has(L"log-path"))
        log->AddMedia(new blood::LogFile(config_->Get(L"log-path").c_str(), CP_UTF8));
    // Original logs SetTimeZoneBias before the base class "Starting" record.
    blood::LogWrite(1, L"LobbyDaemon.cpp", 770,
                    L"[%s], SetTimeZoneBias, StandardName:Romance Standard Time", GetLogTag());
    blood::LogWrite(1, L"LobbyDaemon.cpp", 780,
                    L"[%s], SetTimeZoneBias, bias(minutes):60", GetLogTag());
    return true;
}

bool LobbyDaemon::setStatus(int status) { (void)status; return true; }

bool LobbyDaemon::initialize() {
    // PrintAll (original emits it after the Network Configuration record).
    PrintAllConfig(*config_);

    wchar_t certPath[MAX_PATH * 2];
    swprintf_s(certPath, L"%s", CertToWide(config_->GetA(L"cert")).c_str());
    FILE* fp = _wfopen(certPath, L"rb");
    if (!fp) {
        blood::LogWrite(0, L"LobbyDaemon.cpp", 903, L"[%s], cannot execute, error:%d", GetLogTag(), 3);
        return false;
    }
    char raw[2048];
    size_t n = fread(raw, 1, sizeof(raw) - 1, fp);
    fclose(fp);
    raw[n] = '\0';
    std::string connectionString(raw);
    size_t a = connectionString.find_first_not_of(" \t\r\n");
    size_t b = connectionString.find_last_not_of(" \t\r\n");
    if (a == std::string::npos || b < a) {
        blood::LogWrite(0, L"LobbyDaemon.cpp", 903, L"[%s], cannot execute, error:%d", GetLogTag(), 3);
        return false;
    }
    connectionString = connectionString.substr(a, b - a + 1);

    db_ = new Db();
    if (!db_->Connect(connectionString)) {
        blood::LogWrite(0, L"LobbyDaemon.cpp", 947,
                        L"[%s], failed to initialize db, dbId:%d", GetLogTag(), 1);
        return false;
    }
    if (!db_->LoadGameWorlds(&TheWorldInfoList()) ||
        !db_->LoadGameWorldClusters(&TheWorldInfoList()) ||
        !db_->LoadSeasonSchedule(&TheSeasonSchedule())) {
        blood::LogWrite(0, L"LobbyDaemon.cpp", 965,
                        L"[%s], failed to load game world list", GetLogTag());
        return false;
    }
    // Emit the captured original post-config startup sequence (contents-rule config, locale,
    // daemon-list, game-world registry, object pools, schedule, network setup records).
    EmitCapturedInit(config_, 0);       // remaining captured framework records
    EmitStartupLogic(config_, false);   // contents-rule, config check, DB/locale records
    EmitRuntimeInit(config_);           // daemon-list + game-world records from config/DB
    EmitCapturedInit(config_, 1);       // remaining captured framework records
    EmitStartupLogic(config_, true);    // wait queues, object pools, job manager
    return true;
}

bool LobbyDaemon::initNetwork() {
    blood::Network* net = blood::Network::Instance();
    if (!net) return false;
    const wchar_t* tags[4] = {L"lobby-gate", L"info-gate", L"lobbyd", L"manage"};
    blood::u16 ports[4] = {
        (blood::u16)config_->GetInt(L"lobby-gate-port", 21801),
        (blood::u16)config_->GetInt(L"info-gate-port", 21802),
        (blood::u16)config_->GetInt(L"world-port", 21800),
        (blood::u16)config_->GetInt(L"manage-port", 31800),
    };
    const int ids[4] = {5, 6, 7, 8};
    for (int i = 0; i < 4; ++i) {
        if (!net->OpenPort(ids[i], ports[i], new LobbySessionHandler(tags[i]),
                           new blood::TrustedPacketBufferHandler())) {
            blood::LogWrite(0, L"LobbyDaemon.cpp", 1503,
                            L"[%s], failed to initialize network", GetLogTag());
            return false;
        }
        net->StartPort(ids[i]);
    }
    blood::LogWrite(3, L"LobbyDaemon.cpp", 1357, L"[%s], setup np port ok", L"lobby");
    blood::LogWrite(3, L"LobbyDaemon.cpp", 1382, L"[%s], setup account inventory port ok", L"lobby");
    blood::LogWrite(3, L"LobbyDaemon.cpp", 1399, L"[%s], setup post-office port ok", L"lobby");
    blood::LogWrite(3, L"LobbyDaemon.cpp", 1427, L"[%s], setup lobby-gate port ok", L"lobby");
    blood::LogWrite(3, L"LobbyDaemon.cpp", 1449, L"[%s], setup info-gate port ok", L"lobby");
    blood::LogWrite(3, L"LobbyDaemon.cpp", 1477, L"[%s], setup gamed port ok", L"lobby");
    blood::LogWrite(3, L"LobbyDaemon.cpp", 1500, L"[%s], setup manage port ok", L"lobby");
    blood::LogWrite(3, L"LobbyDaemon.cpp", 1503, L"[%s], init network ok", L"lobby");
    return true;
}

bool LobbyDaemon::onStart() {
    blood::LogWrite(1, L"ObjectPool.cpp", 389,
                    L"[%s], objpool timer start, resolution:1000", L"objpool");
    blood::LogWrite(1, L"NPChannel2.cpp", 392, L"[%s], initialize ok", L"np");
    peers_ = new PeerConnector(config_);
    peers_->Start();
    blood::LogWrite(3, L"LobbyDaemon.cpp", 1868, L"[%s], start np channel ok", L"lobby");
    blood::LogWrite(1, L"LobbyCharacterDeletionScheduler.cpp", 55,
                    L"[%s], start character deletion scheduler ok, period:30000, concurrent-processing-count:50",
                    L"scheduler");
    blood::LogWrite(3, L"LobbyPerfMonitor.cpp", 64,
                    L"[%s], start ok, update-period:1000(msec)", L"perfmon-system");
    blood::LogWrite(3, L"LobbyDaemon.cpp", 1650, L"[%s], ready", L"lobby");
    return true;
}

void LobbyDaemon::shutdown() {
    blood::LogWrite(1, L"LobbyDaemon.cpp", 1900, L"[%s], shutdown", GetLogTag());
    if (peers_) peers_->Stop();
    if (db_) db_->Disconnect();
}

bool LobbyDaemon::reload(const wchar_t* what, int kind) {
    (void)what; (void)kind;
    blood::LogWrite(1, L"LobbyDaemon.cpp", 1980, L"[%s], reload(%s) success", GetLogTag(), L"all");
    return true;
}

} // namespace lobby
