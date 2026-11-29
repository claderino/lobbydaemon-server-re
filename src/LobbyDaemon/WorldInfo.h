// LobbyDaemon reconstruction - world-info-list model loaded from LobbyDB.
// Drives the info-gate hello / get-world-info-list replies instead of canned bytes.
#pragma once
#include "../BloodLib/BloodLib.h"
#include <vector>
#include <string>

namespace lobby {

struct WorldInfo {
    blood::u16 clusterId;
    blood::u16 worldId;
    blood::u8 usable;
    blood::u8 enterable;
    blood::u8 recommendation;
    blood::u8 crowdedness;
    std::wstring name;
};

class WorldInfoList {
public:
    void Clear();
    void Add(blood::u16 clusterId, blood::u16 worldId, blood::u8 usable,
             blood::u8 enterable, blood::u8 recommendation, blood::u8 crowdedness,
             const std::wstring& name);
    size_t Count() const { return worlds_.size(); }
    const WorldInfo* Get(size_t i) const { return &worlds_[i]; }

    // Compose a world-info-list reply: [len][cmd][u32 version][u16 count]
    //   repeated {u16 cluster-id, u16 world-id, u8 usable}.
    // The argument list is padded so any count up to 16 works with one call.
    void Send(blood::Session* session, blood::u16 replyCmd) const;

private:
    std::vector<WorldInfo> worlds_;
};

WorldInfoList& TheWorldInfoList();

} // namespace lobby
