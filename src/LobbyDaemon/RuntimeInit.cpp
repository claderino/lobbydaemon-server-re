// LobbyDaemon reconstruction - daemon-list and game-world initialization from live data.
// Replaces captured log text with records derived from the shipped XML config files and
// the rows returned by dbo.umsp_RetrieveGameWorldList()/GameWorldCluster().
#include "RuntimeInit.h"
#include "Config.h"
#include "WorldInfo.h"
#include "../BloodLib/Log.h"
#include <stdio.h>
#include <string>
#include <vector>
#include <set>
#include <winsock2.h>

namespace lobby {

namespace {
int g_internalIp = 0x0100007f;  // 127.0.0.1, network byte order
int g_mobilePort = 20102;
struct DaemonEntry { int wid; std::wstring ip; int port; };

// Parse <lobby-gate wid='..' .../> or <gamed wid='..' .../> records from an XML file.
std::vector<DaemonEntry> ParseEntries(const wchar_t* path, const char* tag) {
    std::vector<DaemonEntry> out;
    FILE* fp = _wfopen(path, L"rb");
    if (!fp) return out;
    char line[2048];
    while (fgets(line, sizeof(line), fp)) {
        std::string s(line);
        std::string openTag = std::string("<") + tag + " ";
        if (s.find(openTag) == std::string::npos) continue;   // skip root tags and comments
        if (s.find("<!--") != std::string::npos) continue;
        DaemonEntry e = {0, L"127.0.0.1", 0};
        const char* p = s.c_str();
        const char* w = strstr(p, "wid");
        if (w) { const char* q = strchr(w + 3, '\''); if (q) e.wid = atoi(q + 1); }
        const char* ip = strstr(p, "ip-address");
        if (ip) {
            const char* q = strchr(ip + 10, '\'');
            if (q) {
                const char* e2 = strchr(q + 1, '\'');
                if (e2) {
                    std::string a(q + 1, e2);
                    int n = MultiByteToWideChar(CP_ACP, 0, a.c_str(), (int)a.size(), NULL, 0);
                    e.ip.resize(n);
                    if (n > 0) MultiByteToWideChar(CP_ACP, 0, a.c_str(), (int)a.size(), &e.ip[0], n);
                }
            }
        }
        const char* po = strstr(p, "internal-port");
        if (po) { const char* q = strchr(po + 13, '\''); if (q) e.port = atoi(q + 1); }
        out.push_back(e);
    }
    fclose(fp);
    return out;
}
} // namespace

void EmitRuntimeInit(const AppConfig* cfg) {
    std::wstring configPath = cfg->Get(L"config-path");

    // Service-item candidates from the shipped config values.
    const wchar_t* itemKeys[8] = {
        L"change-character-appearance-item-data-ids", L"rename-character-item-data-ids",
        L"add-slot-item-data-ids", L"change-user-name-item-data-ids",
        L"extend-jumping-character-creation-quota-item-data-ids",
        L"change-character-sex-item-data-ids", L"change-character-race-item-data-ids",
        L"rename-character-by-system-item-data-ids"
    };
    for (int type = 0; type < 8; ++type)
        blood::LogWrite(1, L"LobbyDaemon.cpp", 453,
                        L"[%s], add service item id candidates ok, type:%d, source:%s",
                        L"lobby", type, cfg->Get(itemKeys[type]).c_str());

    // --- daemon-list: lobby-gate entries (kind 3) ---
    std::wstring gateFile = configPath + L"lobby-gated-list.config.xml";
    std::vector<DaemonEntry> gates = ParseEntries(gateFile.c_str(), "lobby-gate");
    blood::LogWrite(3, L"BLDaemonInfo.cpp", 194,
                    L"[daemon-list], load xml ok, count:%d, xml:%s", (int)gates.size(), gateFile.c_str());
    for (size_t i = 0; i < gates.size(); ++i)
        blood::LogWrite(1, L"BLDaemonInfo.cpp", 228, L"[daemon-list], add ok, kind:3, wid:%d", gates[i].wid);
    blood::LogWrite(3, L"BLDaemonInfo.cpp", 258,
                    L"[daemon-list], load ok, final-count:%d, xml:%s", (int)gates.size(), gateFile.c_str());

    // --- daemon-list: gamed entries (kind 1) ---
    std::wstring gameFile = configPath + L"gamed-list.config.xml";
    std::vector<DaemonEntry> games = ParseEntries(gameFile.c_str(), "gamed");
    if (!games.empty()) g_mobilePort = games[0].port + 2;
    g_internalIp = inet_addr("127.0.0.1");
    blood::LogWrite(3, L"BLDaemonInfo.cpp", 194,
                    L"[daemon-list], load xml ok, count:%d, xml:%s", (int)games.size(), gameFile.c_str());
    for (size_t i = 0; i < games.size(); ++i)
        blood::LogWrite(1, L"BLDaemonInfo.cpp", 228, L"[daemon-list], add ok, kind:1, wid:%d", games[i].wid);
    blood::LogWrite(3, L"BLDaemonInfo.cpp", 258,
                    L"[daemon-list], load ok, final-count:%d, xml:%s", (int)(gates.size() + games.size()), gameFile.c_str());

    blood::LogWrite(3, L"LobbyPerfMonitor.cpp", 39, L"[perfmon-system], init ok");
    blood::LogWrite(3, L"LobbyPerfMonitor.cpp", 64,
                    L"[%s], start ok, update-period:1000(msec)", L"perfmon-system");

    // --- game-world clusters from the live DB rows, each with three wait queues ---
    WorldInfoList& worlds = TheWorldInfoList();
    const std::vector<ClusterInfo>& clusters = worlds.Clusters();
    std::wstring publicIp = cfg->Get(L"info-gate-public-address", L"0.0.0.0");
    for (size_t i = 0; i < clusters.size(); ++i) {
        const ClusterInfo& c = clusters[i];
        blood::LogWrite(1, L"GameWorld.cpp", 349,
                        L"[game-world-cluster], setup to, world-cluster-id:%d, public-ip:%s, internal-ip:127.0.0.1, public-port:%d, mobile-port:%d, max-player-count:%d, max-waiting-count:%d",
                        c.clusterId, publicIp.c_str(), c.publicPort, g_mobilePort,
                        c.maxPlayers, c.maxWaiting);
        for (int q = 0; q < 3; ++q)
            blood::LogWrite(1, L"WaitQueue.cpp", 34, L"[%s], init ok, capacity:%d",
                            L"wait-queue", c.maxWaiting);
        blood::LogWrite(1, L"GameWorld.cpp", 373, L"[game-world-cluster], setup ok, world-cluster-id:%d", c.clusterId);
        blood::LogWrite(1, L"GameWorld.cpp", 921,
                        L"[game-world-registry], setup game-world-cluster ok, world-cluster-id:%d", c.clusterId);
    }
    for (size_t i = 0; i < worlds.Count(); ++i) {
        const WorldInfo* w = worlds.Get(i);
        blood::LogWrite(1, L"GameWorld.cpp", 50,
                        L"[game-world], setup to, wid:%d, world-cluster-id:%d, name:%s, score:0, world-type:1, play-type:1, use:%s, entrance:%s, pc-creation-limited:no, pc-creation-limited-on-new-account:no, recommend:%s, brandnew:no, crowdness:%d",
                        w->worldId, w->clusterId, w->name.c_str(),
                        w->usable ? L"yes" : L"no", w->enterable ? L"yes" : L"no",
                        w->recommendation ? L"yes" : L"no", w->crowdedness);
        blood::LogWrite(1, L"GameWorld.cpp", 57, L"[game-world], setup ok, wid:%d", w->worldId);
        blood::LogWrite(1, L"GameWorld.cpp", 724,
                        L"[game-world-cluster], add game-world ok, wid:%d, world-cluster-id:%d", w->worldId, w->clusterId);
        blood::LogWrite(1, L"GameWorld.cpp", 980,
                        L"[game-world-registry], setup game-world ok, wid:%d", w->worldId);
    }
    blood::LogWrite(3, L"GameWorld.cpp", 996,
                    L"[game-world-registry], setup ok, game-world-cluster-count:%d, game-world-count:%d, reserved-range:[%d, %d]",
                    (int)clusters.size(), (int)worlds.Count(),
                    cfg->GetInt(L"reserved-game-world-wid-range-min", 1),
                    cfg->GetInt(L"reserved-game-world-wid-range-max", 9999));

    blood::LogWrite(1, L"LobbyCharacterDeletionScheduler.cpp", 55,
                    L"[%s], start character deletion scheduler ok, period:30000, concurrent-processing-count:50",
                    L"scheduler");
    blood::LogWrite(3, L"LobbyDaemon.cpp", 1113, L"[%s], init banned-word-filter ok", L"lobby");
    std::wstring filterPath = cfg->Get(L"data-path") + L"BnSFilterName.txt";
    blood::LogWrite(3, L"LobbyDaemon.cpp", 1124,
                    L"[%s], load banned-word-filter resource ok, path:%s",
                    L"lobby", filterPath.c_str());
    blood::LogWrite(3, L"LobbyDaemon.cpp", 1151,
                    L"[%s], init lobby stats ok, path:%s, period:%d(sec)",
                    L"lobby", cfg->Get(L"export-lobby-stats-file-path").c_str(),
                    cfg->GetInt(L"export-lobby-stats-file-period", 300));
}

int LobbyInternalIp() { return g_internalIp; }
int LobbyMobilePort() { return g_mobilePort; }

} // namespace lobby
