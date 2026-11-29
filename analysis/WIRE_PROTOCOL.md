# LobbyDaemon wire protocol (recovered)

Frame: `[u16 length including itself][u16 cmd][fields...]`, little endian, max 4000.
Field widths: `c/Q` u8, `h/E/U/C/u` u16, `i/d` u32, `f` float, `q` u64, `o` 16 B,
`s` u16 UTF-16 char count + chars.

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
