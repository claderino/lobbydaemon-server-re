// LobbyDaemon reconstruction - per-port session handlers.
// Hello layouts and reply bytes recovered by probing the original on private ports.
#include "Handlers.h"
#include "WireAcks.h"
#include "../BloodLib/Log.h"
#include "../BloodLib/Session.h"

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

bool LobbySessionHandler::PacketHandler(blood::Session* session, blood::Packet* packet) {
    if (!session || !packet) return false;
    blood::u16 cmd = 0, a = 0, b = 0, c = 0, d = 0;
    const blood::u16 id = session ? session->id : 0;

    if (wcscmp(tag_, L"manage") == 0) {
        // [cmd][mgt-wid][packet-version=7]
        if (blood::Packet_Decompose(packet, "hhh", &cmd, &a, &b) < 3) {
            blood::LogWrite(0, L"LobbyManagePacketHandler.cpp", 35,
                            L"[%s], handle hello fail; decompose fail, session-id:0x%I64X, mgt-wid:%d, packet-version:%d",
                            tag_, (long long)id, a, b);
            SendFailAck(session, 1); return false;
        }
        if (b != 7) {
            blood::LogWrite(0, L"LobbyManagePacketHandler.cpp", 41,
                            L"[%s], handle hello fail; packet version mismatch, require-packet-version:7, session-id:0x%I64X, mgt-wid:%d, packet-version:%d",
                            tag_, (long long)id, a, b);
            SendFailAck(session, 7); return false;
        }
        blood::LogWrite(3, L"LobbyManagePacketHandler.cpp", 51,
                        L"[%s], handle hello ok, session-id:0x%I64X, mgt-wid:%d, packet-version:%d",
                        tag_, (long long)id, a, b);
        SendManageHelloAck(session); return true;
    }

    if (wcscmp(tag_, L"info-gate") == 0) {
        // [cmd][packet-version=2][wid]
        if (blood::Packet_Decompose(packet, "hhh", &cmd, &a, &b) < 2) {
            blood::LogWrite(0, L"LobbyInfoGatePacketHandler.cpp", 28,
                            L"[%s], handle hello-req fail; decompose fail, session-id:0x%I64X, packet-version:%d, ip-address:127.0.0.1, internal-port:%d",
                            L"infogate", (long long)id, a, b);
            SendFailAck(session, 10); return false;
        }
        if (a != 2) {
            blood::LogWrite(0, L"LobbyInfoGatePacketHandler.cpp", 34,
                            L"[%s], handle hello-req fail; packet version mismatch, required-packet-version:2, session-id:0x%I64X, packet-version:%d, ip-address:127.0.0.1, internal-port:%d",
                            L"infogate", (long long)id, a, b);
            SendFailAck(session, 10); return false;
        }
        blood::LogWrite(1, L"LobbyInfoGatePacketHandler.cpp", 53,
                        L"[%s], handle hello-req ok, session-id:0x%I64X, packet-version:%d, ip-address:127.0.0.1, internal-port:%d",
                        L"infogate", (long long)id, a, b);
        SendInfoGateHelloAck(session); return true;
    }

    if (wcscmp(tag_, L"lobby-gate") == 0) {
        // [cmd][gate-wid][packet-version=50][internal-port]
        if (blood::Packet_Decompose(packet, "hhhh", &cmd, &a, &b, &c) < 4) {
            blood::LogWrite(0, L"LobbyLobbyGatePacketHandler.cpp", 60,
                            L"[%s], handle hello fail; decompose fail, session-id:0x%I64X",
                            tag_, (long long)id);
            SendFailAck(session, 1); return false;
        }
        if (b != 50) {
            blood::LogWrite(0, L"LobbyLobbyGatePacketHandler.cpp", 68,
                            L"[%s], handle hello fail; packet version mismatch, required:50, session-id:0x%I64X, gate-wid:%d, packet-version:%d, internal-port:%d",
                            tag_, (long long)id, a, b, c);
            SendFailAck(session, 1); return false;
        }
        if (a != 1) {  // only lobby-gate wid 1 is registered in the shipped daemon-list
            blood::LogWrite(0, L"LobbyLobbyGatePacketHandler.cpp", 79,
                            L"[%s], handle hello fail; unknown lobby-gate or mobile-gate, session-id:0x%I64X, gate-wid:%d, packet-version:%d, internal-port:%d",
                            tag_, (long long)id, a, b, c);
            SendFailAck(session, 11); return false;
        }
        blood::LogWrite(3, L"LobbyLobbyGatePacketHandler.cpp", 184,
                        L"[%s], handle hello ok, session-id:0x%I64X, gate-wid:%d, packet-version:%d, internal-port:%d",
                        tag_, (long long)id, a, b, c);
        SendLobbyGateHelloAck(session); return true;
    }

    // gamed / world port: [cmd][world-cluster-id][wid][packet-version=62][internal-port]
    if (blood::Packet_Decompose(packet, "hhhhh", &cmd, &a, &b, &c, &d) < 5) {
        blood::LogWrite(0, L"LobbyGamePacketHandler.cpp", 54,
                        L"[%s], handle hello fail; decompose fail, session-id:0x%I64X, world-cluster-id:%d, wid:%d, packet-version:%d, internal-port:%d",
                        tag_, (long long)id, a, b, c, d);
        SendFailAck(session, 1); return false;
    }
    if (c != 62) {
        blood::LogWrite(0, L"LobbyGamePacketHandler.cpp", 60,
                        L"[%s], handle hello fail; packet version mismatch, session-id:0x%I64X, world-cluster-id:%d, wid:%d, packet-version:%d, internal-port:%d",
                        tag_, (long long)id, a, b, c, d);
        SendFailAck(session, 8); return false;
    }
    if (a != 7801 || b != 7801) {
        blood::LogWrite(0, L"LobbyGamePacketHandler.cpp", 67,
                        L"[%s], handle hello fail; unknown gamed, session-id:0x%I64X, world-cluster-id:%d, wid:%d, packet-version:%d, internal-port:%d",
                        tag_, (long long)id, a, b, c, d);
        SendFailAck(session, 9); return false;
    }
    blood::LogWrite(3, L"LobbyGamePacketHandler.cpp", 180,
                    L"[%s], handle hello ok, session-id:0x%I64X, world-cluster-id:%d, wid:%d, packet-version:%d, internal-port:%d",
                    tag_, (long long)id, a, b, c, d);
    SendGameHelloAck(session);
    return true;
}

} // namespace lobby
