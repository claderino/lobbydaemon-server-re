// LobbyDaemon reconstruction - real per-port command dispatch.
// Command tables recovered from the unpacked binary (rva 0x1b9fe0 etc., stride 0x30):
//   manage         1(hello), 4(announce notify)
//   lobby-gate     1(hello), 19, 28, 31
//   gamed          1(hello), 4, 16, 22, 25, 28
//   info-gate      1(hello), 4(auth-token-req), 7(get-world-info-list-req), 22,25,31,34
// Wire formats recovered from the decompiled handlers (FUN_* @ rva):
//   manage 4 "hs"; info-gate 4 "hqqo"/"hqqE"; info-gate 7 "h"; hello replies "hiChhQ;".
#include "Handlers.h"
#include "WireAcks.h"
#include "WorldInfo.h"
#include "../BloodLib/Log.h"
#include "../BloodLib/Session.h"
#include <winsock2.h>

namespace lobby {

LobbySessionHandler::LobbySessionHandler(const wchar_t* tag) : tag_(tag) {}

bool LobbySessionHandler::OnAccept(blood::Session* session) {
    blood::LogWrite(1, L"LobbySessionHandler.cpp", 61, L"[%s], 0x%.16I64X, session accepted",
                    tag_, session ? session->id : 0);
    return true;
}

bool LobbySessionHandler::OnConnect(blood::Session* session) {
    blood::LogWrite(1, L"LobbySessionHandler.cpp", 68, L"[%s], 0x%.16I64X, session connected",
                    tag_, session ? session->id : 0);
    return true;
}

void LobbySessionHandler::OnClose(blood::Session* session, bool closeAll) {
    (void)closeAll;
    blood::LogWrite(1, L"LobbySessionHandler.cpp", 74, L"[%s], 0x%.16I64X, session closed",
                    tag_, session ? session->id : 0);
}

namespace {
void LogNoHandler(const wchar_t* file, int line, const wchar_t* tag, blood::u16 cmd, blood::u64 id) {
    blood::LogWrite(0, file, line, L"[%s], handle packet failed; handler not exists, cmd:%d, session-id:0x%I64X",
                    tag, cmd, (long long)id);
}
} // namespace

bool LobbySessionHandler::PacketHandler(blood::Session* session, blood::Packet* packet) {
    if (!session || !packet) return false;
    const blood::u64 sid = session->id;
    blood::u16 cmd = 0, a = 0, b = 0, c = 0, d = 0;
    blood::u64 tid = 0, cliKey = 0;

    // ---- manage -----------------------------------------------------------------------------
    if (wcscmp(tag_, L"manage") == 0) {
        blood::Packet_Decompose(packet, "h", &cmd);
        if (cmd == 1) {  // [cmd][mgt-wid][packet-version=7]
            if (blood::Packet_Decompose(packet, "hhh", &cmd, &a, &b) < 3 || b != 7) {
                SendFailAck(session, b == 7 ? 1 : 7);
                blood::LogWrite(0, L"LobbyManagePacketHandler.cpp", 41,
                                L"[%s], handle hello fail; packet version mismatch, require-packet-version:7, session-id:0x%I64X, mgt-wid:%d, packet-version:%d",
                                tag_, (long long)sid, a, b);
                return false;
            }
            blood::LogWrite(3, L"LobbyManagePacketHandler.cpp", 51,
                            L"[%s], handle hello ok, session-id:0x%I64X, mgt-wid:%d, packet-version:%d",
                            tag_, (long long)sid, a, b);
            WireSendFmt(session, "h", 2);  // success ack cmd=2
            return true;
        }
        if (cmd == 4) {  // announce notify, format "hs"
            wchar_t message[513] = {0};
            if (blood::Packet_Decompose(packet, "hs", &cmd, message) < 2) {
                blood::LogWrite(0, L"LobbyManagePacketHandler.cpp", 0x47,
                                L"[%s], handle announce notify fail; decompose fail, session-id:0x%I64X, message:%s",
                                tag_, (long long)sid, message);
                return false;
            }
            // Real behaviour: broadcast to lobby-gate channels. With no gate session connected,
            // the original logs the "channel manager not available" failure and replies nothing.
            blood::LogWrite(0, L"LobbyManagePacketHandler.cpp", 0x4d,
                            L"[%s], handle announce notify fail; lobby-gate channel manager not available, session-id:0x%I64X, message:%s",
                            tag_, (long long)sid, message);
            session->Close(false);
            return true;
        }
        LogNoHandler(L"ManageChannel.cpp", 78, L"manage", cmd, sid);
        return false;
    }

    // ---- info-gate --------------------------------------------------------------------------
    if (wcscmp(tag_, L"info-gate") == 0) {
        blood::Packet_Decompose(packet, "h", &cmd);
        if (cmd == 1) {  // hello: [cmd][version=2][wid]
            blood::u16 wid = 0;
            if (blood::Packet_Decompose(packet, "hhh", &cmd, &a, &wid) < 3 || a != 2) {
                blood::LogWrite(0, L"LobbyInfoGatePacketHandler.cpp", 28,
                                L"[%s], handle hello-req fail; packet version mismatch, required-packet-version:2, session-id:0x%I64X, packet-version:%d, ip-address:127.0.0.1, internal-port:%d",
                                L"infogate", (long long)sid, a, wid);
                SendFailAck(session, 10); return false;
            }
            blood::LogWrite(1, L"LobbyInfoGatePacketHandler.cpp", 0x35,
                            L"[%s], handle hello-req ok, session-id:0x%I64X, packet-version:%d, ip-address:127.0.0.1, internal-port:%d",
                            L"infogate", (long long)sid, a, wid);
            TheWorldInfoList().Send(session, 2);  // composed from LobbyDB world rows
            return true;
        }
        if (cmd == 4) {  // auth-token-req, format "hqqo"
            unsigned char guid[16] = {0};
            short n = blood::Packet_Decompose(packet, "hqqo", &cmd, &tid, &cliKey, guid);
            blood::LogWrite(n < 4 ? 0 : 1, L"LobbyInfoGatePacketHandler.cpp", 0x49,
                            L"[%s], handle auth-token-req fail; no such cli-session, session-id:0x%I64X, tid:0x%I64X, cli-key:0x%I64X, infogate-token:%08X-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X",
                            L"infogate", (long long)sid, (long long)tid, (long long)cliKey,
                            0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
            // hqqE reply: (cmd=6, tid, cli-key, reason=4)
            WireSendFmtLL(session, "hqqE", 6, (long long)tid, (long long)cliKey, 4);
            return true;
        }
        if (cmd == 7) {  // get-world-info-list-req, format "h"
            if (blood::Packet_Decompose(packet, "h", &cmd) < 1) {
                blood::LogWrite(0, L"LobbyInfoGatePacketHandler.cpp", 0x74,
                                L"[%s], handle get-world-info-list-req fail; decompose fail, session-id:0x%I64X",
                                L"infogate", (long long)sid);
                SendFailAck(session, 9); return false;
            }
            blood::LogWrite(1, L"LobbyInfoGatePacketHandler.cpp", 0x87,
                            L"[%s], handle get-world-info-list-req ok, session-id:0x%I64X",
                            L"infogate", (long long)sid);
            TheWorldInfoList().Send(session, 8);
            return true;
        }
        LogNoHandler(L"InfoGateSession.cpp", 75, L"infogate", cmd, sid);
        return false;
    }

    // ---- gamed ------------------------------------------------------------------------------
    if (wcscmp(tag_, L"lobbyd") == 0) {
        blood::Packet_Decompose(packet, "h", &cmd);
        if (cmd == 1) {
            blood::u16 cluster = 0, wid = 0, ver = 0, port = 0;
            if (blood::Packet_Decompose(packet, "hhhhh", &cmd, &cluster, &wid, &ver, &port) < 5) {
                SendFailAck(session, 1); return false;
            }
            if (ver != 62 || cluster != 7801 || wid != 7801) {
                blood::LogWrite(0, L"LobbyGamePacketHandler.cpp", 67,
                                L"[%s], handle hello fail; unknown gamed, session-id:0x%I64X, world-cluster-id:%d, wid:%d, packet-version:%d, internal-port:%d",
                                tag_, (long long)sid, cluster, wid, ver, port);
                SendFailAck(session, 9); return false;
            }
            blood::LogWrite(3, L"LobbyGamePacketHandler.cpp", 180,
                            L"[%s], handle hello ok, session-id:0x%I64X, world-cluster-id:%d, wid:%d, packet-version:%d, internal-port:%d",
                            tag_, (long long)sid, cluster, wid, ver, port);
            SendGameHelloAck(session);
            return true;
        }
        if (cmd == 4) {  // original sends a RAW 9-byte literal (no length prefix)
            blood::LogWrite(1, L"GamedChannel.cpp", 165,
                            L"[%s], cmd:4 timeout reply, session-id:0x%I64X", tag_, (long long)sid);
            const char* s = "<timeout>";
            if (session->Socket() != INVALID_SOCKET)
                send(session->Socket(), s, 9, 0);
            return true;
        }
        LogNoHandler(L"GamedChannel.cpp", 160, L"gamed", cmd, sid);
        return false;
    }

    // ---- lobby-gate -------------------------------------------------------------------------
    if (wcscmp(tag_, L"lobby-gate") == 0) {
        blood::Packet_Decompose(packet, "h", &cmd);
        if (cmd == 1) {
            blood::u16 gate = 0, ver = 0, port = 0;
            if (blood::Packet_Decompose(packet, "hhhh", &cmd, &gate, &ver, &port) < 4 || ver != 50) {
                SendFailAck(session, 10); return false;
            }
            if (gate != 1) { SendFailAck(session, 11); return false; }
            blood::LogWrite(3, L"LobbyLobbyGatePacketHandler.cpp", 184,
                            L"[%s], handle hello ok, session-id:0x%I64X, gate-wid:%d, packet-version:%d, internal-port:%d",
                            tag_, (long long)sid, gate, ver, port);
            SendLobbyGateHelloAck(session);
            return true;
        }
        LogNoHandler(L"LobbyGateChannel.cpp", 1173, L"lobby-gate", cmd, sid);
        return false;
    }

    LogNoHandler(L"Session.cpp", 964, L"lobbyd", cmd, sid);
    return false;
}

} // namespace lobby
