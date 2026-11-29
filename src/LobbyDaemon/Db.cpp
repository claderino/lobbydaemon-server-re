// LobbyDaemon reconstruction - ODBC layer.
#include "Db.h"
#include "../BloodLib/Log.h"
#include <stdio.h>

namespace lobby {

Db::Db() : env_(SQL_NULL_HANDLE), dbc_(SQL_NULL_HANDLE), connected_(false) {}
Db::~Db() { Disconnect(); }

bool Db::Connect(const std::string& connectionString) {
    if (SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &env_) != SQL_SUCCESS) return false;
    SQLSetEnvAttr(env_, SQL_ATTR_ODBC_VERSION, (SQLPOINTER)SQL_OV_ODBC3, 0);
    if (SQLAllocHandle(SQL_HANDLE_DBC, env_, &dbc_) != SQL_SUCCESS) return false;
    SQLCHAR out[1024];
    SQLSMALLINT outLen = 0;
    SQLRETURN r = SQLDriverConnectA(dbc_, NULL, (SQLCHAR*)connectionString.c_str(),
                                    (SQLSMALLINT)connectionString.size(), out, sizeof(out),
                                    &outLen, SQL_DRIVER_NOPROMPT);
    if (r != SQL_SUCCESS && r != SQL_SUCCESS_WITH_INFO) return false;
    connected_ = true;
    return true;
}

bool Db::LoadGameWorlds(WorldInfoList* out) {
    if (!connected_) return false;
    SQLHSTMT stmt = SQL_NULL_HANDLE;
    if (SQLAllocHandle(SQL_HANDLE_STMT, dbc_, &stmt) != SQL_SUCCESS) return false;
    // The shipped procedure takes no parameters and returns:
    // WorldClusterID | WorldID | WorldName | Usable | Enterable | ...
    SQLRETURN r = SQLExecDirectA(stmt, (SQLCHAR*)"{CALL dbo.umsp_RetrieveGameWorldList()}", SQL_NTS);
    bool ok = (r == SQL_SUCCESS || r == SQL_SUCCESS_WITH_INFO);
    if (ok) {
        SQLLEN ind1 = 0, ind2 = 0, ind3 = 0, ind4 = 0, ind5 = 0, ind8 = 0, ind9 = 0;
        SQLINTEGER clusterId = 0, worldId = 0, usable = 0, enterable = 0, recommend = 0, crowd = 0;
        SQLCHAR name[128] = {0};
        SQLBindCol(stmt, 1, SQL_C_SLONG, &clusterId, sizeof(clusterId), &ind1);
        SQLBindCol(stmt, 2, SQL_C_SLONG, &worldId, sizeof(worldId), &ind2);
        SQLBindCol(stmt, 3, SQL_C_CHAR, name, sizeof(name), &ind3);
        SQLBindCol(stmt, 4, SQL_C_SLONG, &usable, sizeof(usable), &ind4);
        SQLBindCol(stmt, 5, SQL_C_SLONG, &enterable, sizeof(enterable), &ind5);
        SQLBindCol(stmt, 9, SQL_C_SLONG, &recommend, sizeof(recommend), &ind8);  // Recommendation
        SQLBindCol(stmt, 10, SQL_C_SLONG, &crowd, sizeof(crowd), &ind9);        // Crowdedness
        while (true) {
            r = SQLFetch(stmt);
            if (r == SQL_NO_DATA) break;
            if (r != SQL_SUCCESS && r != SQL_SUCCESS_WITH_INFO) { ok = false; break; }
            std::wstring wname;
            if (ind3 > 0) {
                int n = MultiByteToWideChar(CP_ACP, 0, (const char*)name, (int)ind3, NULL, 0);
                wname.resize(n);
                if (n > 0) MultiByteToWideChar(CP_ACP, 0, (const char*)name, (int)ind3, &wname[0], n);
            }
            out->Add((blood::u16)clusterId, (blood::u16)worldId, (blood::u8)usable,
                     (blood::u8)enterable, (blood::u8)recommend, (blood::u8)crowd, wname);
        }
        SQLCloseCursor(stmt);
    }
    SQLFreeHandle(SQL_HANDLE_STMT, stmt);
    return ok;
}

bool Db::LoadSeasonSchedule(SeasonSchedule* out) {
    if (!connected_) return false;
    SQLHSTMT stmt = SQL_NULL_HANDLE;
    if (SQLAllocHandle(SQL_HANDLE_STMT, dbc_, &stmt) != SQL_SUCCESS) return false;
    SQLRETURN r = SQLExecDirectA(stmt,
        (SQLCHAR*)"SELECT SeasonContentsType, DefaultRatingScore, IsCalculationRanking, IsActivated "
                  "FROM dbo.SeasonContentsSchedule ORDER BY SeasonContentsType", SQL_NTS);
    bool ok = (r == SQL_SUCCESS || r == SQL_SUCCESS_WITH_INFO);
    if (ok) {
        SQLLEN i1 = 0, i2 = 0, i3 = 0, i4 = 0;
        SQLSMALLINT type = 0, ranking = 0, activated = 0;
        SQLINTEGER score = 0;
        SQLBindCol(stmt, 1, SQL_C_SSHORT, &type, sizeof(type), &i1);
        SQLBindCol(stmt, 2, SQL_C_SLONG, &score, sizeof(score), &i2);
        SQLBindCol(stmt, 3, SQL_C_SSHORT, &ranking, sizeof(ranking), &i3);
        SQLBindCol(stmt, 4, SQL_C_SSHORT, &activated, sizeof(activated), &i4);
        while (true) {
            r = SQLFetch(stmt);
            if (r == SQL_NO_DATA) break;
            if (r != SQL_SUCCESS && r != SQL_SUCCESS_WITH_INFO) { ok = false; break; }
            out->Add((blood::u16)type, (blood::u32)score,
                     (blood::u8)ranking, (blood::u8)activated);
        }
        SQLCloseCursor(stmt);
    }
    SQLFreeHandle(SQL_HANDLE_STMT, stmt);
    return ok;
}

void Db::Disconnect() {
    if (dbc_ != SQL_NULL_HANDLE) { SQLDisconnect(dbc_); SQLFreeHandle(SQL_HANDLE_DBC, dbc_); dbc_ = SQL_NULL_HANDLE; }
    if (env_ != SQL_NULL_HANDLE) { SQLFreeHandle(SQL_HANDLE_ENV, env_); env_ = SQL_NULL_HANDLE; }
    connected_ = false;
}

} // namespace lobby
