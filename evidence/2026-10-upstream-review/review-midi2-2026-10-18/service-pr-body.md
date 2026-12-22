Extend the AppleMIDI service proposed in #1679 with Network MIDI 2.0 over
UDP, using the merged `netmidi2`/UMP library and `DEVS:Midi/networkmidi2`.
Accept Clients as a Host, or invite a configured Host by IPv4 address,
assign sessions to CAMD driver ports, translate UMP/MIDI traffic, and
handle peer departure and the existing session recovery mechanisms.

This is a **dependent draft against master**. Merge prerequisites:

- #1679: the base netmidid service (itself still depends on #1678).
- #1692: identity-buffer and malformed-acceptance corrections in the
  Network MIDI 2.0 library, already incorporated into this draft branch.

Until those merge, GitHub's aggregate diff includes their changes.
The isolated integration commit is
[7ddf7e46a82523a4700369bf2b6bd03f26db14d9](https://github.com/JJDSNT/AROS/commit/7ddf7e46a82523a4700369bf2b6bd03f26db14d9):
seven service/config/build files, 577 additions and nine removals.
Rebase onto actual master after the prerequisites merge.

The service and libraries live under `workbench/network/netmidid`.
This branch also includes the latest maintainer layout change,
`9bf9977d8d`: the shared driver source and header live in
`workbench/devs/camd/networkmidi2`. The service uses that include path;
the corresponding AppleMIDI-only adjustment is already in #1679.

Configuration in `ENV:NetMIDI`, for example:

```ini
midi2_port=5673
session_name=AROS Net MIDI
```

To invite a Host, additionally set:

```ini
midi2_peer_ip=192.168.166.1
midi2_peer_port=5683
```

Network MIDI 2.0 remains disabled when its local port is zero; the installed
service entry remains `Enabled=no`. This cut does not advertise or browse
services, include Bonami, or require #1591. CAMD traffic is MIDI 1.0, carried
as UMP and translated on receive; this does not introduce a native UMP CAMD
application API or add authentication support.

Validation of the proposed cut:

- Both protocol libraries, all four CAMD drivers and netmidid compile/link
  through generated makefiles with the existing hosted x86-64 SDK in an
  isolated build. Direct service/driver cross-builds pass too.
- The RTP-MIDI protocol suite passes under ASan/UBSan. The nine MIDI 2.0
  regression/suite cases pass against the exact #1692 library revision.
- Fresh service/driver binaries on hosted UP AROS, as a Host: a peer's
  notes, controller and SysEx reach CAMD; CAMD's eight notes and SysEx reach
  the peer; its Bye produces All Notes Off on all sixteen channels.
- Hosted AROS as a Client by IP: it invites the configured Host, preserves
  its persisted product identity, receives the Host's four MIDI messages
  through CAMD, and sends the CAMD scale/SysEx back to the Host.
- The two hosted serial logs contain no detected native fault signatures.
- Separately, the corrected portable library exchanges notes/controller/
  SysEx and goodbye with independent NetUMP `f74b0b8` / BEBSDK `022d0f2`, as
  Host and Client over Linux loopback. The hosted AROS tests use our own
  peer, so they are not independent on-wire interoperability evidence.

The native tests reuse the existing hosted image with newly compiled
service/driver binaries, not a fresh full current-master AROS build.
Real hardware, SMP, simultaneous AppleMIDI/MIDI 2.0 stress, driver
unload/restart under MIDI 2.0 load and independent loss-recovery
interoperability remain follow-up validation. The separate netinfo
worker-lifetime proposal #1677 remains draft; this change does not resolve
that concurrency review or claim full M2-124-UM conformance.
