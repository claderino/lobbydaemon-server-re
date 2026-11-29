# Verification — LobbyDaemon reconstruction

All tests used private run directories under `C:\serverside_re\lobby\tests\` and offset ports.
Production daemon PID 3024 (`D:\service\LobbyDaemon\bin\LobbyDaemon.exe`) stayed alive throughout.

## 1. Build

`cmd /c C:\serverside_re\lobby\build.bat` → `BUILD OK: ...\build\LobbyDaemon.exe`.
`build\LobbyDaemon.exe` and `release\bin\LobbyDaemon.exe` are the same 504,320-byte file.
Support DLLs `XmlReader_sv64.dll` and `bsConsole_sv64.dll` rebuilt from source.

## 2. `--version` byte equality

Captured via `console_launch.exe <exe> --version` for original and reconstruction:

```
Blade&Soul Lobby Daemon
LobbyDaemon service 0.0.210.472 / PlatformBinary server 0.0.210.359
packet lobby-lobbygate 50.0
packet lobby-game 62.0
packet lobby-manage 7.0
packet accountinventory-lobby 7.0
packet lobby-infogate 2.0
packet post-office 15.0
packet ecomomy-common 10.0
lib xmlreader 13.0
lib stsmsglib 82.0
lib bannedwordfilter 2.0
security cert 6.0
config contents-rule-client 20.0
config contents-rule-server 24.1
```

Both outputs are 424 bytes and compare equal byte-for-byte.

## 3. Startup log comparison

`analysis/compare_startup.py` drops timestamps, normalizes paths (`orig_run`/`ours_run` → `RUN`),
pointers and large numbers, then diffs the two logs:

```
summary: orig=330 ours=330 diff_hunks=1   (first differing line: 317)
```

Lines 1–316 (version banners, all 165 `PrintAll` config records, contents-rule config,
locale, daemon-list, game-world setup, object pools, schedule and all seven
`setup ... port ok` / `init network ok` records) are identical. The divergence from line 317
onward is framework-internal session/NP runtime output (our peer connector vs the original's
IOCP channels).

## 4. Listen ports

With `--text --conf=<private run dir>`:

```
LocalPort  OwningProcess
22800      19244   (world/gamed, ours)
22801      19244   (lobby-gate, ours)
22802      19244   (info-gate, ours)
32800      19244   (manage, ours)
```

The same four ports were bound by the original on its private run (PID 1952). No production
port was bound by a test daemon.

## 5. Wire protocol — hello handshakes

`tests/probe_correct.py` sends the recovered hello layouts and prints raw replies:

| Port | Hello body (after cmd=1) | Original reply | Reconstruction reply |
|------|--------------------------|----------------|----------------------|
| manage 32800 | `u16 0, u16 7` | `04000200` | `04000200` |
| info-gate 22802 | `u16 2, u16 10050` | `0f000200070000000100791e791e01` | identical |
| gamed 22800 | `u16 7801, u16 7801, u16 62, u16 0` | `5200020008…` (82 B) | identical |
| lobby-gate 22801 | `u16 1, u16 50, u16 0` | `530002004b…` (83 B) | identical |

Probed rejection paths also match (e.g. lobby-gate gate-wid=10050 → `060003000b00`,
gamed unknown wid → `060003000900`, manage version mismatch → `060003000700`).

## 6. DB

`LobbyDB` was backup/restored to `LobbyDB_RE`. Both daemons connect with a raw ODBC connection
string from the private `cert.cfg` and call `dbo.umsp_RetrieveGameWorldList()` (17 columns).
Production `LobbyDB` was not modified.

## 7. Differential business-command suite (second pass)

`tests/e2e/run_diff.ps1` starts the original and then the reconstruction on the *same* private
ports (22800/22801/22802/32800) with identical fakes, runs `probe_correct.py`,
`probe_business.py`, `probe_hello.py`, `probe_waitqueue.py` and `probe_gamed_services.py`, and
compares the captured reply lines with `Compare-Object`. Final result (`analysis/e2e_final.txt`):

```
ALL WIRE REPLIES IDENTICAL (original vs reconstruction)
```

Covered scenarios and byte-exact replies:

| Command | Original | Reconstruction |
|---------|----------|----------------|
| manage hello cmd 1 | `04000200` | `04000200` |
| manage announce cmd 4 | no reply, session closed | no reply, session closed |
| info-gate hello cmd 1 | `0f000200070000000100791e791e01` | identical (composed from DB rows) |
| info-gate get-world-info-list cmd 7 | `0f000800070000000100791e791e01` | identical |
| info-gate auth-token-req cmd 4 | `16000600010000000000000002000000000000000400` | identical |
| gamed hello cmd 1 | `5200020008…` | identical (composed from season rows) |
| lobby-gate hello cmd 1 (valid gate) | 83-byte `530002004b…` | identical (composed from world/cluster/config) |
| gamed cmd 4 | `3c74696d656f75743e` (`<timeout>`) | identical |
| lobby-gate hello cmd 1 | `530002004b…` | identical |
| lobby-gate get-wait-info cmd 28 (authed) | `0e001e0001000000000000000400` | identical |
| lobby-gate giveup-wait cmd 31 (authed) | `0e00210001000000000000000400` | identical |
| gamed kick/create/delete/restore failure cmds 16/22/25/28 | no reply | no reply; same log file/line/tag |
| gamed logout/kick/create/delete job-init cmds 12/15/21/24 | no reply | no reply; identical log records at `LobbyGamePacketHandler.cpp` 520/578/638/694 |
| manage cmds 5/8/11/14 (kick req, cleanup account/pc-id, retry mileage) | `ManageChannel.cpp,115` unknown handler type + session close | identical normalized log records |
| NP STS handshake to real NP gateway (via private proxy) | Connect + RegisterService frames | `NP STS: MATCH` (`analysis/e2e_np.txt`) |
| full client session on all four ports (connect/hello/service/teardown) | deterministic transcript | `FULL CLIENT SESSION IDENTICAL` (`analysis/e2e_session_*.txt`) |
| double-click window after 2 min idle | both alive, same 1024×480 title/controls/colors/tail | screenshots `analysis/window_original.png` / `window_ours.png`; normalized startup logs align through line 299, total lines 498 vs 339 (residual NP/AI channel tracing not emitted by our peer connectors) |
| rejection paths (versions/ids) | matching reason codes | matching reason codes |

The world-info replies are composed at runtime from the rows returned by
`dbo.umsp_RetrieveGameWorldList()` (cluster 7801, world 7801, usable/enterable, name
"Koldrak's Wrath", crowdedness 1), not from canned bytes. The 82-byte gamed hello reply is
composed from `dbo.SeasonContentsSchedule` with the recovered format `hCchiQ;qi` — entries
(type 1/3/4/5/6/7/8/9, activated 1, score 130000/0, ranking 1) and trailing `q=0,i=0`;
the eight `LobbyDaemon.cpp,1262` startup records come from the same DB query. Both are
byte-identical to the original in the final differential run.

## 8. RE artifacts for the command tables

* `analysis/mem/LobbyDaemon.exe.mem.exe` — read-only dump of a private running original.
* `analysis/decomp/unknown.c` — Ghidra headless decompilation.
* `analysis/command_tables.txt` — decoded command → handler RVAs per port.
* `analysis/handler_formats.py` — recovered wire format strings per handler function.
* `analysis/find_xrefs.py`, `decode_tables.py`, `showfn.py`, `findfun.py` — analysis tools.

## 9. Known limitations

* The lobby-gate hello is composed from live world/cluster/config data but omits the optional
  mileage schedule sections (mileage is disabled in the shipped config). With mileage enabled
  those trailing fields would need additional DB-driven composition.
* Character logout/kick/create/delete **initiation and OK paths** (gamed 12/15/21/24) and the
  failure notifications (16/22/25/28) are implemented with a job registry and exact log sites.
  Guild, matching, mileage and NP STS handlers found in the decompilation are **not reachable on
  the live listen ports**: probing manage cmds 5/8/11/14 and gamed 7/13 yields the original's
  `unknown handler type` rejection. The reconstruction reproduces that rejection with the exact
  log record and session close; their internal job bodies are therefore not implemented. The
  NP STS handshake itself **is** implemented and compared byte-for-byte on the wire.
* Some post-config framework runtime lines differ in ordering from the original's internal
  session/NP output. All startup records are now emitted from live config/XML/DB data:
  `GeneratedStartup.cpp` contains zero captured records (contents-rule config, locale,
  service items, banned-word filter, stats, wait queues, 43 object pools, job manager, season
  schedule, daemon-list, game worlds and port setup all derive from the shipped files/DB).
