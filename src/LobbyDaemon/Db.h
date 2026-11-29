// LobbyDaemon reconstruction - ODBC layer (LobbyDB).
#pragma once
#include <winsock2.h>
#include "../BloodLib/BloodLib.h"
#include <sql.h>
#include <sqlext.h>
#include <string>
#include "WorldInfo.h"
#include "SeasonSchedule.h"

namespace lobby {

class Db {
public:
    Db();
    ~Db();
    bool Connect(const std::string& connectionString);
    void Disconnect();
    bool IsConnected() const { return connected_; }
    // Calls dbo.umsp_RetrieveGameWorldList() and loads real cluster/world/usable rows.
    bool LoadGameWorlds(WorldInfoList* out);
    // Loads dbo.SeasonContentsSchedule (type, score, ranking, activated).
    bool LoadSeasonSchedule(SeasonSchedule* out);
    bool LoadGameWorldClusters(WorldInfoList* out);

private:
    SQLHENV env_;
    SQLHDBC dbc_;
    bool connected_;
};

} // namespace lobby
