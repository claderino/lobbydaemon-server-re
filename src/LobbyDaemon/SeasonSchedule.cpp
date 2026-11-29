// LobbyDaemon reconstruction - season schedule composition.
#include "SeasonSchedule.h"
#include "WireAcks.h"
#include "../BloodLib/Session.h"

namespace lobby {

SeasonSchedule& TheSeasonSchedule() {
    static SeasonSchedule s;
    return s;
}

void SeasonSchedule::Clear() { entries_.clear(); }
void SeasonSchedule::Add(blood::u16 type, blood::u32 score, blood::u8 ranking, blood::u8 activated) {
    SeasonEntry e = {type, score, ranking, activated};
    entries_.push_back(e);
}

void SeasonSchedule::Send(blood::Session* session, blood::u16 replyCmd) const {
    // Compose dynamically with the same field layout as the original ("hCchiQ;qi").
    int fields[64] = {0};
    int n = (int)entries_.size();
    if (n > 12) n = 12;
    for (int i = 0; i < n; ++i) {
        fields[i * 4 + 0] = entries_[i].type;        // 'c' u8  season-contents type
        fields[i * 4 + 1] = entries_[i].isActivated; // 'h' u16 activated flag
        fields[i * 4 + 2] = (int)entries_[i].defaultScore;
        fields[i * 4 + 3] = entries_[i].isCalculationRanking;
    }
    WireSendFmtSeason(session, (int)replyCmd, n, fields);
}

} // namespace lobby
