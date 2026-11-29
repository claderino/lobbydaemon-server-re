// LobbyDaemon reconstruction - ODBC layer (LobbyDB).
#pragma once
#include "../BloodLib/BloodLib.h"
#include <sql.h>
#include <sqlext.h>
#include <string>

namespace lobby {

class Db {
public:
    Db();
    ~Db();
    bool Connect(const std::string& connectionString);
    void Disconnect();
    bool IsConnected() const { return connected_; }
    // Calls dbo.umsp_RetrieveGameWorldList() (no parameters); success => schema/DB usable.
    bool LoadGameWorlds();

private:
    SQLHENV env_;
    SQLHDBC dbc_;
    bool connected_;
};

} // namespace lobby
