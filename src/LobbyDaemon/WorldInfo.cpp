// LobbyDaemon reconstruction - world-info-list composition.
#include "WorldInfo.h"
#include "WireAcks.h"
#include "../BloodLib/Session.h"
#include <stdarg.h>

namespace lobby {

WorldInfoList& TheWorldInfoList() {
    static WorldInfoList list;
    return list;
}

const ClusterInfo* WorldInfoList::FindCluster(blood::u16 id) const {
    for (size_t i = 0; i < clusters_.size(); ++i)
        if (clusters_[i].clusterId == id) return &clusters_[i];
    return NULL;
}

void WorldInfoList::Clear() { worlds_.clear(); clusters_.clear(); }

void WorldInfoList::Add(blood::u16 clusterId, blood::u16 worldId, blood::u8 usable,
                        blood::u8 enterable, blood::u8 recommendation, blood::u8 crowdedness,
                        const std::wstring& name) {
    WorldInfo w = {clusterId, worldId, usable, enterable, recommendation, crowdedness, name};
    worlds_.push_back(w);
}

void WorldInfoList::Send(blood::Session* session, blood::u16 replyCmd) const {
    // 'i' u32 version, 'C' u16 count, 'h' u16, 'h' u16, 'Q' u8.
    // 7 is the world-info-list version reported by the original's --version/DB state.
    char fmt[96];
    blood::u32 version = 7;
    blood::u16 count = (blood::u16)(worlds_.size() > 16 ? 16 : worlds_.size());
    int n = sprintf_s(fmt, sizeof(fmt), "hiC");
    for (blood::u16 i = 0; i < count; ++i) n += sprintf_s(fmt + n, sizeof(fmt) - n, "hhQ");

    // Varargs are padded beyond what the format consumes (harmless in C varargs).
    int args[64] = {0};
    int k = 0;
    args[k++] = replyCmd;
    args[k++] = (int)version;
    args[k++] = count;
    for (blood::u16 i = 0; i < count; ++i) {
        args[k++] = worlds_[i].clusterId;
        args[k++] = worlds_[i].worldId;
        args[k++] = worlds_[i].usable;
    }
    WireSendFmtN(session, fmt, args, k);
}

void WorldInfoList::SendLobbyGateHello(blood::Session* session, blood::u16 replyCmd,
                                       blood::u32 internalIp, blood::u16 mobilePort) const {
    int n = (int)worlds_.size();
    if (n > 2) n = 2;
    const wchar_t* names[2] = {NULL, NULL};
    int f[32] = {0};
    for (int i = 0; i < n; ++i) {
        const WorldInfo& w = worlds_[i];
        const ClusterInfo* c = FindCluster(w.clusterId);
        int b = i * 16;
        f[b + 0] = w.clusterId;
        f[b + 1] = w.worldId;
        names[i] = w.name.c_str();
        f[b + 2] = w.usable;
        f[b + 3] = w.enterable;
        f[b + 4] = (int)(c ? c->publicIp : 0);
        f[b + 5] = (int)internalIp;
        f[b + 6] = c ? c->publicPort : 0;
        f[b + 7] = mobilePort;
        f[b + 8] = 0;
        // Seven world flags from the DB row (the first is a reserved zero).
        f[b + 9] = w.usable;
        f[b + 10] = w.enterable;
        f[b + 11] = 1;                       // schedule activated
        f[b + 12] = 0;                       // pc-creation-limited
        f[b + 13] = 0;                       // pc-creation-limited-on-new-account
        f[b + 14] = w.recommendation;
        f[b + 15] = 0;                       // brandnew
    }
    WireSendFmtLobbyGate(session, n, names, f);
}

} // namespace lobby
