// LobbyDaemon reconstruction - initialization driven by real config files and DB rows.
#pragma once
#include "Config.h"
namespace lobby {
void EmitRuntimeInit(const AppConfig* cfg);
}
