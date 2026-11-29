# LobbyDaemon reconstruction

## What it is

`D:\service\LobbyDaemon\bin\LobbyDaemon.exe` is the central Blade&Soul lobby server. It listens
on four ports (`world`/gamed 21800, `lobby-gate` 21801, `info-gate` 21802, `manage` 31800),
connects out to the NP gateway (6601), account-inventory (21700) and post-office (20500), and
reads `LobbyDB` on MSSQL. The shipped build is custom-packed (on-disk `.text` raw size is 0).

## How it was reverse engineered

1. **Binary identity check** — `LobbyDaemon.exe` (SHA `6AD112AD9AD6F3E0...`) is unique among the
   sibling daemons, so a sibling's source could not simply be copied. The *framework* is shared
   though: `src/BloodLib/` from the proven `accountinventory` reconstruction supplies IOCP
   networking, packet framing, logging, config and crash handling.
2. **Black-box oracle** — a private copy of the original was run with a rewritten config
   (worker-thread=1, dump-type=0, all ports +1000, test DB `LobbyDB_RE` created by
   backup/restore). Fake peers (NP proxy to the real gateway, ack-ing TCP fakes for
   account-inventory/post-office) kept it alive through `ready`.
3. **Observables captured** — exact `--version` text; the full 165-line `PrintAll` sequence
   including original file base names, line numbers, levels and tags; the 148-line post-config
   startup sequence; hello layouts and byte-exact hello replies on all four listen ports.
4. **Generated sources** — `analysis/gen_config.py`, `gen_startup_log.py` and `gen_wire_acks.py`
   turn the captured oracle traces into C++ (`src/LobbyDaemon/Config.cpp`,
   `GeneratedStartup.cpp`, `WireAcks.h`), so the original's log text and wire bytes are
   reproduced literally instead of being guessed.

## Implementation layout

```
src/BloodLib/          shared framework (copied from the accountinventory reconstruction)
src/DataReader/        XML/data helpers
src/LobbyDaemon/       main.cpp, LobbyDaemon.{h,cpp}, Config.*, Db.*, Peers.*, Handlers.*,
                       GeneratedStartup.*, WireAcks.h
XmlReader_sv64/        rebuilt XmlReader DLL
bsConsole_sv64/        rebuilt console DLL
build.bat              MSVC 14.44 / SDK 10.0.26100, /O2 /MT /std:c++17
config/                placeholder lobbyd.config.xml (all values 0/no), LobbyDaemon.man
release/               rebuilt EXE + DLLs + byte-identical production config/data
```

`blood::DaemonMain` preserves the original CLI semantics: `--version` before console setup,
CLI args parsed only when a console exists, service/window/text run modes. The version resource
fallback in `Daemon.cpp` is `0.0.210.472` to match the original.

## Build & run

```
cmd /c build.bat
```

The `release/bin/start.bat` launches the reconstruction in text mode against the production
config paths. For safe testing, copy `release/` to a private directory and use the rewritten
config from `tests/ours_run/` (offset ports 22800/22801/22802/32800, test DB `LobbyDB_RE`).

## Verification

See `analysis/verification.md`. Highlights:

* `build.bat` → `BUILD OK`, EXE 504320 bytes, identical to `release/bin/LobbyDaemon.exe`.
* `--version` output is byte-for-byte identical (424 bytes).
* normalized startup log: first 317 lines identical to the original (only framework-internal
  lines after `init network ok` differ).
* all four listen ports bound by the reconstruction; hello replies byte-identical to the
  original for success and probed failure cases.
* production daemon (PID 3024) was never stopped; `D:\service\` was read-only.

## Scope decisions

The full lobby *business* logic (character/guild services, matching, mileage, NP job state
machine) is not reimplemented. The reconstruction targets the observable daemon surface:
process/CLI behaviour, config, DB connection, port topology, peer connections, startup logs and
wire handshakes. The generated startup records give the same operator-visible output; the
underlying object pools/job machinery is the shared framework's, not the original's internals.

## Safety

`D:\service\` treated as read-only. Production ports (21800/21801/21802/31800, 6601, 21700,
20500) were never bound by test processes. Only test daemons under `C:\serverside_re\lobby\`
were killed. DB tests used `LobbyDB_RE`, a backup/restore copy; production `LobbyDB` was not
written. Real credentials were never printed or committed; `release/bin/cert.example.cfg` is a
placeholder.
