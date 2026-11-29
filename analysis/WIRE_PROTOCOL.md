# LobbyDaemon wire protocol (recovered)

Frame: `[u16 length including itself][u16 cmd][fields...]`, little endian, max 4000.
Field widths: `c/Q` u8, `h/E/U/C/u` u16, `i/d` u32, `f` float, `q` u64, `o` 16 B,
`s` u16 UTF-16 char count + chars.

## Recovered command tables (stride 0x30, slot k serves cmd 1+3k)

| Port | Commands (handler RVA) |
|------|------------------------|
| manage (31800) | 1 hello (0x51840), 4 announce notify (0x51a20) |
| info-gate (21802) | 1 hello (0x50160), 4 auth-token-req (0x50460), 7 get-world-info-list-req (0x509a0), 22, 25, 31, 34 |
| gamed (21800) | 1 hello (0x7c500), 4 (0x7cf30), 16, 22, 25, 28 |
| lobby-gate (21801) | 1 hello (0xafca0), 19, 28, 31 |
| account-inventory (incoming) | 1, 4, 7, 10, 13, 16, 19, 22, 25, 28 |

Recovered handler wire formats include `hs` (announce notify), `hqqo`/`hqqE`
(auth-token request/reply), `h` (get-world-info-list request), and `hiChhQ;`
(world-info-list reply composition).

## Service state machines observed on the wire

* lobby-gate 28 (get-wait-info) / 31 (giveup-wait): require a completed hello; with no
  registered cli-session the original replies `cmd+2` (30 / 33), `u64 cli-key`, `u16 reason=4`:
  `0e001e0001000000000000000400` and `0e00210001000000000000000400`.
* lobby-gate 19 (lost-connection notify): log only, no reply.
* gamed 16/22/25/28 (kick / create-character / delete-character / restore-character failure):
  `u64 tid`, `u32 reason`; no wire reply, job state transition plus log at
  `LobbyGamePacketHandler.cpp` lines 607/665/721/775 (`[gamed]` tag).

## Hello (cmd=1) layouts and success replies

### manage (31800)
Request: `u16 mgt-wid, u16 packet-version(=7)`.
Success: `u16 len=4, u16 cmd=2`.
Failure: `len=6, cmd=3, reason=7` (version mismatch).

### lobby-gate (21801)
Request: `u16 gate-wid, u16 packet-version(=50), u16 internal-port`.
Only `gate-wid=1` is registered in the shipped `lobby-gated-list.config.xml`.
Success (wid=1): 83-byte reply containing `cmd=2`, `u32 75`, `u16 1`, `u16 7801`,
`u16 7801`, `u16 15`, UTF-16 `"Koldrak's Wrath"`, world flags.
Failure: `cmd=3, reason=1` (version mismatch), `11` (unknown gate).

### info-gate (21802)
Request: `u16 packet-version(=2), u16 internal-port`.
Success: `0f000200070000000100791e791e01`
(`cmd=2, u32 7, u16 1, u16 7801, u16 7801, u8 1`).
Failure: `cmd=3, reason=10` (decompose/version).

### gamed / world (21800)
Request: `u16 world-cluster-id, u16 wid, u16 packet-version(=62), u16 internal-port`.
The shipped daemon accepts `cluster-id=7801, wid=7801`.
Success: 82-byte world-list reply (`cmd=2`, cluster entries for wids 7801…7809).
Failure: `cmd=3, reason=1` (decompose), `8` (version), `9` (unknown gamed).

## Outgoing peers

* NP gateway: `np-address:np-port` (production 127.0.0.1:6601), initial STS messages
  cmd 1001 and 2606.
* account-inventory: `account-inventory-adress:port` (127.0.0.1:21700), hello `0d0001000f0000000a00422700`
  captured from the original (`cmd=1, u32 15, u16 10, u16 10050, u8 0`).
* post-office: `post-office-address:port` (127.0.0.1:20500), same hello shape with u32 15.
