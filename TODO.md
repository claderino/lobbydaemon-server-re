# TODO - outstanding work on the LobbyDaemon reconstruction

This file records what is **not** finished, so the next agent does not mistake the current
state for full feature equivalence. Verified state is in `SUMMARY.md` and
`analysis/verification.md`; reusable techniques are in `SUGGESTIONS.md`.

Current evidence (last run):
```
BUILD OK; release/bin/LobbyDaemon.exe == build output; --version byte-identical (424 B)
FULL CLIENT SESSION IDENTICAL (connect + hello + service + teardown)
NP STS: MATCH
ALL WIRE REPLIES IDENTICAL (49 evidence lines)
double-click 2 min: both alive; logs original 499 lines vs reconstruction 494
GeneratedStartup.cpp: 0 captured log records
```

---

## 1. Internal job bodies (largest item)

**Status:** not implemented. Their *handlers* are reachable only as internal peer-daemon
callbacks, and the original **rejects** them on this install's live listen ports:

```
manage cmds 5/8/11/14 (kick req, cleanup account/pc-id, retry mileage):
  ManageChannel.cpp,115 - handle packet fail; unknown handler type, session closed
gamed cmds 7/13:
  GamedChannel.cpp,160 - handler not exists
```

The reconstruction reproduces those rejection records exactly. What is missing is the job
execution itself:

- [ ] guild create/delete/invite/accept job state machines
- [ ] matching / wait-queue job progression beyond the get-wait-info / giveup-wait failure path
- [ ] mileage deposit job and its DB state transitions (`DepositMileageJob.cpp` log sites in
      `analysis/decomp/unknown.c`, lines ~42629-43233)
- [ ] full NP STS service protocol beyond Connect + RegisterService (cmd 1001/2606/1002,
      `NPLobbyMessageHandler` handlers)
- [ ] character create/delete/restore initiation jobs — the OK/fail notifications are done
      (gamed 12/15/21/24 and 16/22/25/28), the jobs that *start* them are not

**Why they were deferred:** probing one valid payload at a time showed no wire reply and an
explicit `unknown handler type` rejection, so there is no observable behaviour on these ports to
drive differentially. If a peer daemon that actually drives them becomes available, recover the
handlers from `analysis/decomp/unknown.c` and add differential cases.

## 2. Two-minute double-click log residue

**Status:** cosmetic, ~5 lines out of ~499. Content matches; only ordering/formatting differs:

- [ ] thread-interleaving of records emitted by `onStart()` vs the peer reader thread
      (`Daemon.cpp,530 start`, `start np channel ok`, scheduler/perfmon/ready vs
      `Port.cpp,648 created`, `Session.cpp,431 connect to`) - varies run to run in the original too
- [ ] hardcoded pointer-shaped text in our session bookkeeping
      (`000000004ABD0000` / `000000004ABD0188`) vs the original's runtime addresses
- [ ] `Connection.cpp,151` addr text: ours `(0.0.0.0:57718)`, original `(127.0.0.1:<port>)`

Risk: changing framework threading order to chase this could break the wire behaviour that
currently matches. Treat as low priority.

## 3. Optional lobby-gate hello fields

**Status:** omitted by design. The 83-byte lobby-gate hello is composed live from world/cluster
rows and config, but the trailing mileage-schedule sections of the format
`hiChhsQQiihhiQQQQQQQ;QQqCqqiQiic;` are left zero because `enable-mileage=no` in the shipped
config.

- [ ] if a config with `enable-mileage=yes` is used, compose the mileage sections from
      `umsp_RetrieveCurrentSeasonContentsSchedule`/pc-cafe mileage DB rows and re-verify bytes.

## 4. Framework fidelity

- [ ] 43 object-pool registrations are emitted from a generated typed table (`PoolTable.h`) with
      config-driven capacities; the original's actual pool allocation/recycling behaviour is the
      shared framework's, not the original's internals. Not observable on the wire today.
- [ ] `init-client-session-count=500000` preallocation is logged but not actually allocated in
      our build; memory footprint differs from the original.

## 5. Generalisation beyond this install

- [ ] The byte-exact hello replies depend on the shipped DB rows (one world/cluster, eight season
      types). A different DB/world set needs re-capture of the large hellos, or re-derivation of
      their formats (already recovered and documented in `analysis/WIRE_PROTOCOL.md`).
- [ ] `window_orig` / `window_ours` test dirs contain private configs with offset ports; they are
      test artifacts, not part of `release/`. Keep them out of production layouts.

## Explicitly NOT TODO (verified complete)

- CLI/--version byte equality, config `PrintAll`, all startup records from live data,
  four listen ports, all probed wire commands/rejection reasons, all four hello replies, DB
  reads, three peer connections, NP STS wire frames, per-peer message logging, double-click
  console UI, release folder with configs/data/DLLs, GitHub commits.

---

Update this file when an item is completed; keep the evidence block at the top current.
