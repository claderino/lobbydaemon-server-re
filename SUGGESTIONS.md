# SUGGESTIONS - general techniques from the LobbyDaemon reconstruction

Lessons that saved (or would have saved) time on `LobbyDaemon.exe 0.0.210.472`. Concrete paths
and values come from `C:\serverside_re\lobby`, but the *techniques* apply to any packed NCSoft
Blade & Soul daemon under `D:\service\<Module>\bin\`. Re-derive the values for your module.

---

## 1. Safety first (never violate)

- `D:\service\` is **read-only**. Read configs, logs, DLLs and EXEs freely; never run, stop,
  patch or overwrite anything there. The production daemon stays alive on production ports.
- Never bind production ports. Use an offset for BOTH test instances (here: original 24800/34800,
  reconstruction 23800/33800, production 21800/31800). Check `Get-NetTCPConnection -State Listen`
  first: a sibling's test daemon was squatting on our ports and made results nondeterministic.
- Dump the packed binary from a *private copy* running with a rewritten config, or read-only via
  `OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ)` + `ReadProcessMemory`.
- Production DBs are read-only: `BACKUP DATABASE` then `RESTORE ... WITH MOVE` to a private copy
  (`LobbyDB_RE`) on `localhost\SQLEXPRESS`, connect with a raw ODBC string cert containing
  **no comments**: `DRIVER={ODBC Driver 17 for SQL Server};SERVER=localhost\SQLEXPRESS;DATABASE=<copy>;Trusted_Connection=yes;`
- `D:\service\DBConfig\*.cfg` holds `UID=sa;PWD=...`: never print it, never commit it. Ship only
  a `cert.example.cfg` placeholder.
- Kill only test processes by PID **and path**. Kill them before rebuilding (`build.bat` fails
  with LNK1104 while the EXE is locked). Also kill leftover Python fakes by matching their
  `CommandLine` for `np_proxy|fake_peer` - duplicates on the same port fail silently and wreck
  the oracle's startup.

## 2. Harness / environment quirks

- MSVC 14.44 at `C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207`,
  SDK 10.0.26100.0. Each `build.bat` compiles `src\**\*.cpp` with `/O2 /MT /std:c++17`.
- PowerShell here has no heredocs, no `&&`/`||`, no `sed`/`grep`. Use `Select-String`, absolute
  paths (.NET calls ignore `cd`), `$env:PYTHONIOENCODING='utf-8'` before `python`, and the
  write/edit tools instead of shell redirection for sources.
- PowerShell `>` redirection writes **UTF-16LE**. Python must open those files with
  `encoding='utf-16'`; a `for line in open(path)` with default encoding silently matches nothing.
- PowerShell `-replace` is case-insensitive: retargeting `dump_process.py` with `-replace` changed
  the lowercase comparison string too ("main module not found"). Edit literal strings with the
  edit tool instead.
- A child process started by a harness shell dies when that shell exits. For a two-minute run,
  do start + sleep + capture + stop **in one script invocation**.
- Processed with no console take service mode and exit. For text-mode tests use
  `console_launch.exe <exe> --text --conf=<dir>` (or `Start-Process -WindowStyle Hidden`); for a
  real double-click, plain `Start-Process` with no arguments.

## 3. Pick the right framework before decompiling

- `Get-FileHash` across sibling EXEs first. Identical hashes mean an existing reconstruction can
  be copied wholesale (fix config/build paths, then **re-verify** every claim - siblings can be
  wrong about version strings).
- For a hub daemon with listen ports **and** outgoing peers, the `accountinventory` BloodLib is a
  good base. Copy only `src/BloodLib/*` (and `src/DataReader/*` if the sibling has it); keep one
  copy per module. Fix `build.bat` include paths (e.g. a leftover `..\AchievementDaemon\...`).

## 4. Packed PE -> loadable image

1. Sections with `SizeOfRawData == 0` (`.bns0/.bns1`) mean a custom packer. Imports alone tell you
   a lot: `odbc32` present means DB work; `ConnectEx` means outgoing IOCP sessions.
2. Retarget a sibling's `dump_process.py` (EXE name + output name). It rebuilds a PE from
   committed pages: `.text`, `.rdata`, `.data` become readable.
3. Ghidra headless: copy a sibling's `run_ghidra.ps1` + `ghidra/ExportDecomp.java`, create an
   **empty** `functions.tsv` first or the post-script fails with FileNotFoundException. Decompile
   once (`-import ...`) then re-export with `-process -noanalysis -postScript` - the second pass
   is fast.
4. `analysis/decomp/unknown.c` is huge (5.5 MB here). Use tiny helpers: `showfn.py <line>` (find
   the function containing a log string line), `findfun.py <rva>` (print a function by RVA),
   `find_xrefs.py <rva>` (find who references a function). Log strings are the best anchors:
   search `handle hello`, `decompose fail`, `handle .*req`, etc.

## 5. Recover command tables by cross-references, not by guessing stride

- Find the hello handler's RVA via its log string, find the one pointer to it in `.data`
  (`find_xrefs.py`), then dump the surrounding table.
- **Do not assume the stride.** I first assumed 0x30 and got plausible-but-wrong command numbers
  (cmds 1/19/28/31). The real table was **16-byte entries** with `cmd = slot + 1` (cmds 1/4/5/8/...).
  Verify with a live probe: send cmd N and check whether the original logs `handler not exists`.
- A 16-byte entry looks like `[u64 handler_ptr][u64 flag=1]`; empty slots are zero. Decode with a
  script that prints `slot -> RVA -> function name`.
- Deferred/internal handlers may be in the same table at higher slots (here gamed 12/15/21/24
  were the kick/create/delete OK paths). Probe them with the format recovered from the handler's
  `Packet_Decompose` call before deciding they are unreachable.

## 6. Black-box oracle: fake peers, own ports, own DB

- Rewrite a private copy of the config: all paths to the private dir, `worker-thread=1`,
  `dump-type=0`, every port offset, cert to the test DB copy.
- A daemon that requires peers will exit before `ready` unless you fake them. Build tiny Python
  fakes: an HTTP-like proxy that logs both directions (the NP gateway uses STS frames), and
  generic TCP fakes that **hold the socket open** (ignore timeouts and keep looping). A fake that
  closes after one reply makes the daemon reconnect every 5 s and pollutes the log.
- Send the recovered peer hello bytes once connected. Captured bytes beat guesses:
  account-inventory hello `0d0001000f0000000a00422700` came straight from the proxy log.
- One payload at a time. A broad command sweep with garbage bodies **crashed the oracle** and made
  later comparisons invalid. Restart the oracle after any destructive probe.

## 7. Generate data tables from captures, but emit them with live logic

- `gen_config.py`, `gen_pool_table.py`, `gen_startup_log.py`, `gen_wire_acks.py` turn captured
  traces into C++ tables. Distinguish *data* (pool definitions with capacity/obj-size, config
  option order/line numbers/types) from *log text* (records). Data tables are legitimate
  reconstruction; captured log text is only a stopgap.
- Then replace the captured records with live logic: read the shipped XML, query the DB, emit
  records from actual rows. The goal is zero captured log lines (`GeneratedStartup.cpp` ended with
  zero). This is what makes the daemon "run the same way", not just print the same strings.
- DB column mapping: use `select c.name from sys.columns where object_id=object_id('dbo.T')` and
  `exec <proc>` to see real row order. Bind `SQL_C_SSHORT` for smallint, `SQL_C_SLONG` for int,
  `SQL_C_CHAR` for nvarchar; give every BindCol/BindParam its own indicator. I twice used the
  wrong column (Recommendation vs Crowdedness, type vs activated) and only found it by diffing
  wire bytes.

## 8. Wire formats and x64 varargs

- Field widths in this engine: `c Q` = u8; `h E U C u` = u16; `i d f` = u32; `q` = u64;
  `o` = 16 B; `s` = u16 character count + UTF-16 chars (a char count, NOT a byte count).
- `PacketBuffer::size` includes the size word and the command; `Fields()` points at the command.
  The framework's `Session_SendPacket` prepends the u16 length, so a captured reply's first two
  bytes must be stripped before feeding it to a format string.
- On x64, pass `long long` for `q` and `const wchar_t*` for `s`. Passing an `int` to `q` prints
  garbage in the upper 32 bits (I saw `f77f0000` where the original had zeros). Extra varargs are
  harmless; a **missing** vararg is not (it produced `eeb2f3f5` at the end of a packet). Count
  fields against the format exactly, and generate the switch cases rather than hand-writing them.
- Recover compose formats from the decompiled handler (`FUN_...1050(&x, "hiChhsQQ...", 2)`), then
  decode the captured reply field-by-field to confirm offsets before composing from DB data.

## 9. Differential harness that actually catches regressions

- Run original and reconstruction **sequentially on the same ports** with identical fakes. Give
  each run its own NP/fake logs; clear them before each run.
- Compare raw reply hex, not just "success/failure". Add a full-session transcript probe
  (connect -> hello -> service -> teardown) on fresh daemons - text mode and window mode schedule
  differently, and a connect race that is invisible in one shows up in the other.
- Normalize before diffing logs: timestamps, PIDs, pointers, session ids, paths, ports, loading
  time. Keep one normalization script per module.
- Make probes robust: read **exact frame lengths** with a deadline loop; a single `recv()` catches
  a fragment and produces a false diff. Insert ~0.5-1 s between gamed probes: the original needs
  time to tear down a channel (`channel duplicated` otherwise), and it answers `handler not
  exists` if you reconnect too fast.
- Start the full-session probe first: later destructive probes degrade the original's channels.
- Isolate the output: restrict log comparison to the records your probes trigger, or unrelated
  startup/peer chatter creates false diffs.
- Treat a "pass" where every probe says `ERR` as a failure; assert the daemon is alive and ports
  are bound before trusting the comparison.

## 10. Double-click (window) mode is a separate surface

- Console UI comes from `bsConsole_sv64.dll`. If the original DLL's exports match your rebuild
  (here 3 exports), **ship the original DLL** - it reproduces layout, level colors, auto-scroll,
  title and buttons exactly. Rebuilding the console UI is a distraction.
- Window title: `BnS Console` initially, then `<description> <version>` once running. Match both
  states; the daemon's `SetTitle` must use description+version, not tag+name.
- Capture with `PrintWindow(hwnd, hdc, PW_RENDERFULLCONTENT)` (needs `ctypes.WINFUNCTYPE` for
  `EnumWindows`, and `ctypes.c_ushort` for `BITMAPINFOHEADER`). Restore a minimized window with
  `ShowWindow(hwnd, SW_RESTORE)` first. Compare title/geometry/controls/log colors, not pixels.
- Window-mode logs differ from text-mode ordering; don't reuse one as proof of the other.

## 11. Peer messages are more than sockets

Opening a socket and sending a handshake is not "driving the channel". The original logs every
STS frame received, service registration, hello ack, `handle begin/end`, reconnect cycles and
channel close. Add a reader thread with `select()` that emits those records; otherwise a
two-minute idle log is hundreds of lines short even though all wire replies match.

## 12. Document scope honestly, with probe evidence

When a handler cannot be reached, **prove it**: send one valid payload and capture the original's
rejection (`ManageChannel.cpp,115 unknown handler type`, `GamedChannel.cpp,160 handler not
exists`). Record that in `SUMMARY.md` / `analysis/verification.md` instead of leaving a vague
"not implemented". That is defensible; an untested claim of equivalence is not.

## 13. Deliverables and hygiene

- `release/` = rebuilt EXE + byte-identical production config/data + the DLLs actually used
  (original `bsConsole_sv64.dll`, `dbghelp.dll`, etc.) + `cert.example.cfg` + `start.bat`.
- `.gitignore`: build outputs, logs, DB copies (`*.bak/*.mdf/*.ldf`), unpacked image binaries
  (`analysis/mem/*.exe`), Ghidra project. Never commit credentials.
- Commit after each verified pass; `git status -sb` clean, `git ls-remote origin master` equals
  local HEAD. Use `gh repo create <owner>/<module>-server-re --public --source=. --remote=origin --push`.
- Keep a final evidence block: `BUILD OK`, release==build hash, `--version` byte equality,
  differential suite result, window screenshots, and proof the production PID stayed alive.
