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

bool Db::LoadGameWorldClusters(WorldInfoList* out) {
    if (!connected_) return false;
    SQLHSTMT stmt = SQL_NULL_HANDLE;
    if (SQLAllocHandle(SQL_HANDLE_STMT, dbc_, &stmt) != SQL_SUCCESS) return false;
    SQLRETURN r = SQLExecDirectA(stmt,
        (SQLCHAR*)"SELECT WorldClusterID, GamePublicIPv4Address, GamePublicPort, "
                  "GameInternalIPv4Address, GameInternalPort, MaxPlayerCount, MaxWaitingCount "
                  "FROM dbo.GameWorldCluster ORDER BY WorldClusterID", SQL_NTS);
    bool ok = (r == SQL_SUCCESS || r == SQL_SUCCESS_WITH_INFO);
    if (ok) {
        SQLLEN i1=0,i2=0,i3=0,i4=0,i5=0,i6=0,i7=0;
        SQLSMALLINT cid = 0, pport = 0, iport = 0, maxp = 0, maxw = 0;
        SQLCHAR pip[64] = {0}, iip[64] = {0};
        SQLBindCol(stmt, 1, SQL_C_SSHORT, &cid, sizeof(cid), &i1);
        SQLBindCol(stmt, 2, SQL_C_CHAR, pip, sizeof(pip), &i2);
        SQLBindCol(stmt, 3, SQL_C_SSHORT, &pport, sizeof(pport), &i3);
        SQLBindCol(stmt, 4, SQL_C_CHAR, iip, sizeof(iip), &i4);
        SQLBindCol(stmt, 5, SQL_C_SSHORT, &iport, sizeof(iport), &i5);
        SQLBindCol(stmt, 6, SQL_C_SSHORT, &maxp, sizeof(maxp), &i6);
        SQLBindCol(stmt, 7, SQL_C_SSHORT, &maxw, sizeof(maxw), &i7);
        while (true) {
            r = SQLFetch(stmt);
            if (r == SQL_NO_DATA) break;
            if (r != SQL_SUCCESS && r != SQL_SUCCESS_WITH_INFO) { ok = false; break; }
            ClusterInfo c = {0};
            c.clusterId = (blood::u16)cid;
            c.publicIp = (blood::u32)inet_addr((const char*)pip);
            c.internalIp = (blood::u32)inet_addr((const char*)iip);
            c.publicPort = (blood::u16)pport;
            c.internalPort = (blood::u16)iport;
            c.maxPlayers = (blood::u16)maxp;
            c.maxWaiting = (blood::u16)maxw;
            out->Clusters().push_back(c);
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
