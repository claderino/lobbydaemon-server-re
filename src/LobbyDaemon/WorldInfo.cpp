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

void WorldInfoList::Clear() { worlds_.clear(); }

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

} // namespace lobby
