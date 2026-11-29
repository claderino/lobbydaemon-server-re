// LobbyDaemon reconstruction - NP STS handshake over the outgoing NP connection.
#pragma once
#include <winsock2.h>
#include "Config.h"

namespace lobby {
// Sends the original's two STS frames (Connect + RegisterService) on an NP socket and
// reads the gateway replies. Returns true when the handshake completed.
bool NpStsHandshake(SOCKET sock, const AppConfig* cfg);
}
