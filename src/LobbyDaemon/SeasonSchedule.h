// LobbyDaemon reconstruction - season-contents schedule loaded from LobbyDB.
// Drives the gamed hello reply and its startup records from live data.
#pragma once
#include "../BloodLib/BloodLib.h"
#include <vector>

namespace lobby {

struct SeasonEntry {
    blood::u16 type;
    blood::u32 defaultScore;
    blood::u8 isCalculationRanking;
    blood::u8 isActivated;
};

class SeasonSchedule {
public:
    void Clear();
    void Add(blood::u16 type, blood::u32 score, blood::u8 ranking, blood::u8 activated);
    size_t Count() const { return entries_.size(); }
    const SeasonEntry& Get(size_t i) const { return entries_[i]; }

    // Original gamed hello reply format: "hCchiQ;qi"
    // [cmd][u16 count] repeated {u8 activated, u16 type, u32 score, u8 ranking} [u64 0][u32 0]
    void Send(blood::Session* session, blood::u16 replyCmd) const;

private:
    std::vector<SeasonEntry> entries_;
};

SeasonSchedule& TheSeasonSchedule();

} // namespace lobby
