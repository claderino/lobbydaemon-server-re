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

## 7. Known limitations

* No full business logic for character/guild services, matching, mileage or NP job state machine.
* Big hello replies are captured byte-exact for the shipped world data; a different DB/world set
  would need new captures.
* Post-config framework runtime lines differ from the original's internal session/NP output.
