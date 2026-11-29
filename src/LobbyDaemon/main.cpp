// LobbyDaemon process entry. The original parses CLI args only when a console exists and
// checks --version before everything else; blood::DaemonMain implements exactly that.
#include "LobbyDaemon.h"
#include "../BloodLib/Daemon.h"

namespace lobby {
namespace {
LobbyDaemon g_daemon;
}

int DaemonEntry(int argc, wchar_t** argv, wchar_t** envp) {
    return blood::DaemonMain(argc, argv, envp, NULL);
}

} // namespace lobby

int wmain(int argc, wchar_t** argv, wchar_t** envp) {
    return lobby::DaemonEntry(argc, argv, envp);
}
