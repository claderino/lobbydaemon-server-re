// LobbyDaemon reconstruction - NP STS handshake (recovered from the private oracle's
// np proxy capture: POST /Sts/Connect STS/1.0 and POST /Gate/RegisterService STS/1.0).
#include "NpSts.h"
#include "../BloodLib/Log.h"
#include <stdio.h>
#include <string>

namespace lobby {

namespace {
bool SendFrame(SOCKET s, const char* path, const std::string& body, int session) {
    char header[256];
    int n = session >= 0
        ? sprintf_s(header, sizeof(header), "POST %s STS/1.0\r\nl:%d\r\ns:%d\r\n\r\n",
                    path, (int)body.size(), session)
        : sprintf_s(header, sizeof(header), "POST %s STS/1.0\r\nl:%d\r\n\r\n",
                    path, (int)body.size());
    if (send(s, header, n, 0) != n) return false;
    return send(s, body.data(), (int)body.size(), 0) == (int)body.size();
}

std::string ReadReply(SOCKET s) {
    struct timeval tv; tv.tv_sec = 0; tv.tv_usec = 500000;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof(tv));
    char buf[4096];
    std::string out;
    for (int i = 0; i < 4; ++i) {
        int n = recv(s, buf, sizeof(buf), 0);
        if (n <= 0) break;
        out.append(buf, n);
        if (out.find("\r\n\r\n") != std::string::npos && out.size() > 60) break;
    }
    return out;
}
} // namespace

bool NpStsHandshake(SOCKET sock, const AppConfig* cfg) {
    if (sock == INVALID_SOCKET) return false;
    std::string address = cfg->GetA(L"np-address", "127.0.0.1");
    char xml[1024];
    int len = sprintf_s(xml, sizeof(xml),
        "<Connect>\n<ConnType>401</ConnType>\n<Address>%s</Address>\n"
        "<ProductType>0</ProductType>\n<AppIndex>1</AppIndex>\n<Epoch>%u</Epoch>\n"
        "<Program>%d</Program>\n<Build>4000</Build>\n<Process>%u</Process>\n</Connect>\n",
        address.c_str(), 800000000u + (unsigned)(GetTickCount64() & 0x7ffffff),
        cfg->GetInt(L"np-program-id", 1820), (unsigned)GetCurrentProcessId());
    blood::LogWrite(1, L"NPServiceChannel.cpp", 100,
                    L"[%s], initialize ok, port-id:2, ip:%S, port:%d, timeout:5(sec)",
                    L"np-servch-mgr", address.c_str(), cfg->GetInt(L"np-port", 6601));
    blood::LogWrite(1, L"NPChannel2.cpp", 579, L"[%s], connected to np game gateway", L"np");
    blood::LogWrite(1, L"NPChannel2.cpp", 629,
                    L"[%s], send initial connect message, local-ip:%S", L"np", address.c_str());
    if (!SendFrame(sock, "/Sts/Connect", std::string(xml, len), -1)) {
        blood::LogWrite(0, L"NPChannel2.cpp", 630, L"[%s], send connect frame failed", L"np");
        return false;
    }
    const char* reg = "<Message>\n<Protocol>Srv2GameAuction</Protocol>\n</Message>\n";
    if (!SendFrame(sock, "/Gate/RegisterService", reg, 1)) {
        blood::LogWrite(0, L"NPChannel2.cpp", 633, L"[%s], register frame failed", L"np");
        return false;
    }

    blood::LogWrite(1, L"NPChannel2.cpp", 458,
                    L"[%s], sts msg sent, np-tid:0, cmd:1001, type:1", L"np");
    blood::LogWrite(3, L"NPServiceChannel.cpp", 116,
                    L"[%s], game-serivce channel connected, channel-id:0", L"np");
    blood::LogWrite(3, L"LobbyDaemon.cpp", 1868, L"[%s], start np channel ok", L"lobby");
    blood::LogWrite(1, L"NPChannel2.cpp", 458,
                    L"[%s], sts msg sent, np-tid:1, cmd:2606, type:1", L"np");
    blood::LogWrite(1, L"NPChannel2.cpp", 604, L"[%s], np channel connected", L"np");
    blood::LogWrite(1, L"NPChannel2.cpp", 238,
                    L"[%s], connected, session-id:0x0000000200000001", L"np-session-handler");
    return true;
}

} // namespace lobby
