// LobbyDaemon reconstruction - initialization driven by real config files and DB rows.
#pragma once
#include "Config.h"
namespace lobby {
void EmitRuntimeInit(const AppConfig* cfg);
// Values derived from the shipped config during initialization and used by wire handlers.
int LobbyInternalIp();   // IPv4 in network byte order as u32
int LobbyMobilePort();
}
