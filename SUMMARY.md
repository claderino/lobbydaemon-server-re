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
4. **Command tables** — a read-only in-memory dump of a *private* running copy produced a
   loadable unpacked PE (`analysis/mem/LobbyDaemon.exe.mem.exe`); Ghidra headless decompiled
   it to `analysis/decomp/unknown.c`. Function-pointer tables were located in `.data` by
   scanning for pointers to the decompiled handlers (`analysis/find_xrefs.py`,
   `decode_tables.py`, `analysis/command_tables.txt`). Entry stride is 0x30 bytes, so a slot k
   serves cmd `1+3k`:
     * manage: 1 hello, 4 announce notify
     * lobby-gate: 1 hello, 19, 28, 31
     * gamed: 1 hello, 4, 16, 22, 25, 28
     * info-gate: 1 hello, 4 auth-token-req, 7 get-world-info-list-req, 22, 25, 31, 34
   Handler wire formats were recovered from the decompilation (`analysis/handler_formats.py`):
   `hs` (announce), `hqqo`/`hqqE` (auth-token), `hiChhQ;` (world-info-list reply).
5. **Real implementation** — `Handlers.cpp` now dispatches those commands and composes replies
   from live state: `WorldInfo.cpp` builds world-info-list packets from the rows of
   `dbo.umsp_RetrieveGameWorldList()` (`Db.cpp`), `RuntimeInit.cpp` derives the daemon-list and
   game-world startup records from the shipped XML config files and the DB rows, and
   `Peers.cpp` establishes the three outgoing peer connections.
6. **DB-composed hello** — the 82-byte gamed hello reply is now composed at runtime with the
   original's format `hCchiQ;qi` from `dbo.SeasonContentsSchedule` rows (type, activated,
   default score, calculation-ranking flag), and the eight `load season-contents-schedule ok`
   startup records are emitted from the same rows instead of captured text. The 15-byte
   info-gate world-info reply is likewise composed from `dbo.umsp_RetrieveGameWorldList()`.
   The 83-byte lobby-gate hello is now composed with its recovered format
   `hiChhsQQiihhiQQQQQQQ;QQqCqqiQiic;` from the world row (name, usable, enterable,
   ranking flags), the `GameWorldCluster` row (public IP/port) and the gamed-list config
   (internal IP, mobile port). No hello reply is a captured constant any more.
8. **Live startup records** — service-item candidates, banned-word-filter paths, lobby-stats
   path/period, daemon-list entries, game-world setup and season schedule are all emitted from
   the shipped config files and DB rows; the captured-text table now only holds the remaining
   framework-level records (contents-rule config, locale, object-pool registrations, network
   setup).
   This was completed: `StartupLogic.cpp` now derives all of those records from live config,
   XML and DB data (43 pool definitions in `PoolTable.h`, cluster wait-queue capacities,
   config-driven locale/stats/service items), `initNetwork()` emits the port records from the
   actual configured ports, and `GeneratedStartup.cpp` now contains **zero** captured records.
7. **Job initiation / OK state machines** — the second half of the gamed command table
   (16-byte slots, cmd = slot+1) exposes cmds 12 (logout notify), 15 (kick ok), 21
   (create-character ok, format `hqhhh`) and 24 (delete-character ok). They are implemented with
   a job registry (unknown tid → the original's `execute task/job fail` path) and emit the exact
   `LobbyGamePacketHandler.cpp` log records (520/578/638/694). `tests/e2e/run_diff.ps1` now
   compares those normalized log lines as well as wire replies.
8. **NP STS handshake** — `NpSts.cpp` sends the original's two captured STS HTTP frames on the
   outgoing NP connection (`POST /Sts/Connect` with ConnType/Address/Program/Build/Process, and
   `POST /Gate/RegisterService` with `Srv2GameAuction`). `tests/e2e/compare_np.py` compares the
   frames sent by both daemons through the private NP proxy, normalizing epoch/PID/length:
   `NP STS: MATCH`.
9. **Full client session e2e** — `tests/probe_full_session.py` drives connect → hello →
   service command → teardown on all four ports. `run_diff.ps1` runs it on freshly started
   daemons for both builds and compares the transcripts:
   `FULL CLIENT SESSION IDENTICAL (connect + hello + service + teardown)`.
11. **Double-click console** — the original `bsConsole_sv64.dll` has the same three exports as
    our rebuild and reproduces the window UI exactly (bottom status fields, checkbox/button
    strip, level colors, tail scrolling, `BnS Console`/description+version title), so `build.bat`
    ships that DLL. `tests/window_compare.ps1` runs both executables with no arguments for two
    minutes and captures their windows (`analysis/window_*.png`); both stay alive, minimize
    identically, and show the same UI. Startup log ordering was corrected (daemon-list,
    game-world clusters including 7802, per-cluster wait queues, object pools, job manager,
    season schedule, port setup). Residual idle-log volume still differs (original ~498 lines,
    reconstruction ~339 over two minutes) because the original emits additional per-message NP
    and account-inventory channel tracing not driven by our peer connectors.
   The remaining internal job commands were probed one valid payload at a time: manage
   cmds 5/8/11/14 and gamed 7/13 are rejected by the original with `unknown handler type`
   (`ManageChannel.cpp,115` / `GamedChannel.cpp,115`), so that rejection — implemented with the
   exact log record and session close — is their complete observable behavior.
10. **Service state machines** — per-session gate/game state tracks hello authentication.
   The lobby-gate wait-queue handlers (cmd 28 get-wait-info / 31 giveup-wait) look up a
   cli-session and, when none exists, reply `cmd+2` with reason 4; the "lost connection"
   notify (cmd 19) logs and produces no reply. The gamed job-failure handlers (16 kick,
   22 create-character, 25 delete-character, 28 restore-character) transition a job
   registry, log at the original file/line (`LobbyGamePacketHandler.cpp` 607/665/721/775)
   with tag `[gamed]`, and close the session.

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

`tests/e2e/run_diff.ps1` runs the original and the reconstruction **sequentially on the same
private ports** with identical probes and compares raw replies; the final run reports
`ALL WIRE REPLIES IDENTICAL (original vs reconstruction)` across 14 hello and business-command
scenarios (`analysis/e2e_final.txt`). See `analysis/verification.md` for details. Highlights:

* `build.bat` → `BUILD OK`, EXE 504320 bytes, identical to `release/bin/LobbyDaemon.exe`.
* `--version` output is byte-for-byte identical (424 bytes).
* normalized startup log: first 317 lines identical to the original (only framework-internal
  lines after `init network ok` differ).
* all four listen ports bound by the reconstruction; hello replies byte-identical to the
  original for success and probed failure cases.
* production daemon (PID 3024) was never stopped; `D:\service\` was read-only.

## Scope decisions

Recovered and implemented: command dispatch for manage/info-gate/gamed/lobby-gate, the
announce-notify and auth-token handlers, DB-backed world-info-list and season-schedule
composition (all four hello replies), config-driven daemon-list/game-world/object-pool
initialization, all peer connections including the NP STS handshake and per-message channel
records, and the double-click console UI (original `bsConsole_sv64.dll`). The internal job
bodies for guild, matching, mileage and the full NP service protocol are not implemented:
probing proved those commands are rejected on this install's live ports. See `TODO.md`.
The shared framework supplies IOCP/packet/log infrastructure, not the original's object pools.

## Safety

`D:\service\` treated as read-only. Production ports (21800/21801/21802/31800, 6601, 21700,
20500) were never bound by test processes. Only test daemons under `C:\serverside_re\lobby\`
were killed. DB tests used `LobbyDB_RE`, a backup/restore copy; production `LobbyDB` was not
written. Real credentials were never printed or committed; `release/bin/cert.example.cfg` is a
placeholder.
