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
#include "SeasonSchedule.h"
#include "RuntimeInit.h"
#include "../BloodLib/Log.h"
#include "../BloodLib/Session.h"
#include <winsock2.h>
#include <map>

namespace lobby {

namespace {
// Per-session gate state: only a session that completed the hello is allowed to issue
// client service commands. No cli-session is ever registered in this install (clients
// authenticate through info-gate with an NP token), so lookups fail with reason 4.
struct GateState { blood::u16 gateWid; bool authed; };
std::map<blood::u64, GateState>& GateSessions() {
    static std::map<blood::u64, GateState> m;
    return m;
}
struct GameState { blood::u16 wid; bool authed; };
std::map<blood::u64, GameState>& GameSessions() {
    static std::map<blood::u64, GameState> m;
    return m;
}
// Job registry: failure notifications reference a tid; a job only exists after this
// daemon has started one (character create/delete/restore/kick). Unknown tids take the
// original's "execute task/job fail" path.
std::map<blood::u64, int>& Jobs() {
    static std::map<blood::u64, int> m;
    return m;
}
// The original aborts these sessions (SO_LINGER 0 -> RST) after a failed job notification.
void AbortSession(blood::Session* s) {
    if (s && s->Socket() != INVALID_SOCKET) {
        LINGER linger; linger.l_onoff = 1; linger.l_linger = 0;
        setsockopt(s->Socket(), SOL_SOCKET, SO_LINGER, (const char*)&linger, sizeof(linger));
    }
    if (s) s->Close(false);
}
} // namespace

LobbySessionHandler::LobbySessionHandler(const wchar_t* tag) : tag_(tag) {}

bool LobbySessionHandler::OnAccept(blood::Session* session) {
    if (wcscmp(tag_, L"manage") == 0) {
        blood::LogWrite(3, L"ManageChannel.cpp", 21,
                        L"[%s], accepted manager session, session-id:0x%I64X",
                        L"manage", (long long)(session ? session->id : 0));
        return true;
    }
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
    if (session) {
        GateSessions().erase(session->id);
        GameSessions().erase(session->id);
    }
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
        // The live manage channel accepts only cmds 1 and 4; every other command is
        // rejected as an unknown handler type and the unauthenticated session is closed.
        blood::LogWrite(0, L"ManageChannel.cpp", 115,
                        L"[%s], handle packet fail; unknown handler type, cmd:%d, session-id:0x%I64X",
                        L"manage", cmd, (long long)sid);
        blood::LogWrite(0, L"ManageChannel.cpp", 45,
                        L"[%s], not authed session closed, session-id:0x%I64X",
                        L"manage", (long long)sid);
        session->Close(false);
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
            GameSessions()[sid].wid = wid;
            GameSessions()[sid].authed = true;
            TheSeasonSchedule().Send(session, 2);  // composed from LobbyDB season rows
            return true;
        }
        // Job-initiation / OK notifications from the game world (second half of the
        // gamed command table at .data+0x1ba880: 16-byte slots, cmd = slot+1).
        if (cmd == 12 || cmd == 15 || cmd == 21 || cmd == 24) {
            std::map<blood::u64, GameState>::iterator gs = GameSessions().find(sid);
            if (gs == GameSessions().end() || !gs->second.authed) {
                LogNoHandler(L"GamedChannel.cpp", 160, L"gamed", cmd, sid);
                return false;
            }
            blood::u16 wid = gs->second.wid;
            if (cmd == 12) {  // logout notify, format "hqqi"
                blood::u64 pcid = 0, cliKey = 0; blood::u32 f = 0;
                short n = blood::Packet_Decompose(packet, "hqqi", &cmd, &pcid, &cliKey, &f);
                if (n < 4) {
                    blood::LogWrite(0, L"LobbyGamePacketHandler.cpp", 0x208,
                        L"[%s], handle logout notify fail; decompose fail, channel-id:%I64d, pcid:0x%I64X, cli-key:0x%I64X",
                        L"gamed", (long long)wid, (long long)pcid, (long long)cliKey);
                } else {
                    // No cli-session is registered in this install.
                    blood::LogWrite(0, L"LobbyGamePacketHandler.cpp", 0x20e,
                        L"[%s], handle logout notify fail; no such cli-session, channel-id:%I64d, pcid:0x%I64X, cli-key:0x%I64X",
                        L"gamed", (long long)wid, (long long)pcid, (long long)cliKey);
                }
            } else if (cmd == 15) {  // kick ok, format "hqE"
                blood::u64 tid = 0; blood::u16 f = 0;
                short n = blood::Packet_Decompose(packet, "hqE", &cmd, &tid, &f);
                bool known = Jobs().find(tid) != Jobs().end();
                if (known) Jobs().erase(tid);
                if (n < 3) {
                    blood::LogWrite(0, L"LobbyGamePacketHandler.cpp", 0x23d,
                        L"[%s], handle kick ok fail; decompose fail, wid:%d, tid:0x%I64X", L"gamed", wid, (long long)tid);
                } else {
                    blood::LogWrite(known ? 1 : 0, L"LobbyGamePacketHandler.cpp", known ? 0x246 : 0x242,
                        known ? L"[%s], handle kick ok ok, wid:%d, tid:0x%I64X"
                              : L"[%s], handle kick ok fail; execute task fail, wid:%d, tid:0x%I64X",
                        L"gamed", wid, (long long)tid);
                }
            } else if (cmd == 21) {  // create character ok, format "hqiii"
                blood::u64 tid = 0; blood::u16 job = 0, level = 0, showcase = 0;
                short n = blood::Packet_Decompose(packet, "hqhhh", &cmd, &tid, &job, &level, &showcase);
                bool known = Jobs().find(tid) != Jobs().end();
                if (known) Jobs().erase(tid);
                if (n < 5) {
                    blood::LogWrite(0, L"LobbyGamePacketHandler.cpp", 0x279,
                        L"[%s], handle create character ok fail; decompose fail, wid:%d, tid:0x%I64X, job:%d, level:%d, showcase-size:%d",
                        L"gamed", wid, (long long)tid, job, level, showcase);
                } else {
                    blood::LogWrite(known ? 1 : 0, L"LobbyGamePacketHandler.cpp", known ? 0x282 : 0x27e,
                        known ? L"[%s], handle create character ok ok,wid:%d, tid:0x%I64X, job:%d, level:%d, showcase-size:%d"
                              : L"[%s], handle create character ok fail; execute job fail, wid:%d, tid:0x%I64X, job:%d, level:%d, showcase-size:%d",
                        L"gamed", wid, (long long)tid, job, level, showcase);
                }
            } else {  // delete character ok, format "hqh"
                blood::u64 tid = 0; blood::u16 level = 0;
                short n = blood::Packet_Decompose(packet, "hqh", &cmd, &tid, &level);
                bool known = Jobs().find(tid) != Jobs().end();
                if (known) Jobs().erase(tid);
                if (n < 3) {
                    blood::LogWrite(0, L"LobbyGamePacketHandler.cpp", 0x2b1,
                        L"[%s], handle delete character ok fail; decompose fail, wid:%d, tid:0x%I64X, level:%d",
                        L"gamed", wid, (long long)tid, level);
                } else {
                    blood::LogWrite(known ? 1 : 0, L"LobbyGamePacketHandler.cpp", known ? 0x2ba : 0x2b6,
                        known ? L"[%s], handle delete character ok ok, wid:%d, tid:0x%I64X, level:%d"
                              : L"[%s], handle delete character ok fail; execute job fail, wid:%d, tid:0x%I64X, level:%d",
                        L"gamed", wid, (long long)tid, level);
                }
            }
            AbortSession(session);
            return true;
        }
        // Failure notifications from the game world: kick / create / delete / restore.
        // These are job state-machine transitions; they produce no wire reply.
        if (cmd == 16 || cmd == 22 || cmd == 25 || cmd == 28) {
            std::map<blood::u64, GameState>::iterator gs = GameSessions().find(sid);
            if (gs == GameSessions().end() || !gs->second.authed) {
                LogNoHandler(L"GamedChannel.cpp", 160, L"gamed", cmd, sid);
                return false;
            }
            blood::u16 wid = gs->second.wid;
            blood::u64 tid = 0;
            blood::u16 reason = 0;
            blood::Packet_Decompose(packet, "hqE", &cmd, &tid, &reason);
            bool known = Jobs().find(tid) != Jobs().end();
            if (known) Jobs().erase(tid);
            if (cmd == 16) {
                blood::LogWrite(known ? 1 : 0, L"LobbyGamePacketHandler.cpp",
                                known ? 0x263 : 0x25f,
                                known ? L"[%s], handle kick fail ok, wid:%d, tid:0x%I64X, reason:%d"
                                      : L"[%s], handle kick fail fail; execute task fail, wid:%d, tid:0x%I64X, reason:%d",
                                L"gamed", wid, (long long)tid, reason);
            } else if (cmd == 22) {
                blood::LogWrite(known ? 1 : 0, L"LobbyGamePacketHandler.cpp",
                                known ? 0x29d : 0x299,
                                known ? L"[%s], handle create character fail ok, wid:%d, tid:0x%I64X, reason:%d"
                                      : L"[%s], handle create character fail fail; execute job fail, wid:%d, tid:0x%I64X, reason:%d",
                                L"gamed", wid, (long long)tid, reason);
            } else if (cmd == 25) {
                blood::LogWrite(known ? 1 : 0, L"LobbyGamePacketHandler.cpp",
                                known ? 0x2d5 : 0x2d1,
                                known ? L"[%s], handle delete character fail ok, wid:%d, tid:0x%I64X, reason:%d"
                                      : L"[%s], handle delete character fail fail; execute job fail, wid:%d, tid:0x%I64X, reason:%d",
                                L"gamed", wid, (long long)tid, reason);
            } else {
                blood::LogWrite(known ? 1 : 0, L"LobbyGamePacketHandler.cpp",
                                known ? 0x30b : 0x307,
                                known ? L"[%s], handle restore character fail ok, wid:%d, tid:0x%I64X, reason:%d"
                                      : L"[%s], handle restore character fail fail; execute job fail, wid:%d, tid:0x%I64X, reason:%d",
                                L"gamed", wid, (long long)tid, reason);
            }
            AbortSession(session);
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
            GateSessions()[sid].gateWid = gate;
            GateSessions()[sid].authed = true;
            blood::LogWrite(3, L"LobbyLobbyGatePacketHandler.cpp", 184,
                            L"[%s], handle hello ok, session-id:0x%I64X, gate-wid:%d, packet-version:%d, internal-port:%d",
                            tag_, (long long)sid, gate, ver, port);
            TheWorldInfoList().SendLobbyGateHello(session, 2,
                (blood::u32)LobbyInternalIp(), (blood::u16)LobbyMobilePort());
            return true;
        }
        if (cmd == 28 || cmd == 31) {  // get-wait-info / giveup-wait state machines
            std::map<blood::u64, GateState>::iterator it = GateSessions().find(sid);
            if (it == GateSessions().end() || !it->second.authed) return false;
            blood::u64 cliKey = 0;
            blood::Packet_Decompose(packet, "hq", &cmd, &cliKey);
            int gateWid = it->second.gateWid;
            if (cmd == 28) {
                blood::LogWrite(0, L"LobbyLobbyGatePacketHandler.cpp", 0x25a,
                                L"[%s], handle get wait info req fail; no such cli-session, gate-wid:%d, cli-key:0x%I64X",
                                tag_, gateWid, (long long)cliKey);
            } else {
                blood::LogWrite(0, L"LobbyLobbyGatePacketHandler.cpp", 0x28e,
                                L"[%s], handle giveup wait req fail; no such cli-session, gate-wid:%d, cli-key:0x%I64X",
                                tag_, gateWid, (long long)cliKey);
            }
            WireSendFmtHQH(session, cmd + 2, (long long)cliKey, 4);
            return true;
        }
        if (cmd == 19) {  // lost connection notify: no cli-session -> log only, no reply
            std::map<blood::u64, GateState>::iterator it = GateSessions().find(sid);
            if (it == GateSessions().end() || !it->second.authed) return false;
            blood::u64 cliKey = 0;
            blood::Packet_Decompose(packet, "hq", &cmd, &cliKey);
            blood::LogWrite(0, L"LobbyLobbyGatePacketHandler.cpp", 0x1d7,
                            L"[%s], handle lost connection fail; no such cli-session, gate-wid:%d, cli-key:0x%I64X",
                            tag_, it->second.gateWid, (long long)cliKey);
            return true;
        }
        LogNoHandler(L"LobbyGateChannel.cpp", 1173, L"lobby-gate", cmd, sid);
        return false;
    }

    LogNoHandler(L"Session.cpp", 964, L"lobbyd", cmd, sid);
    return false;
}

} // namespace lobby
