Add an AROSTCP-managed service that accepts AppleMIDI invitations or
invites a configured IPv4 peer, exchanges clocks, and connects each
session to a port of `DEVS:Midi/applemidi`. The daemon attaches through
the driver's adapter interface rather than creating CAMD application
links. It resumes invitations after timeout or peer departure.

Configuration is read from `ENV:NetMIDI`. For example, invite a peer at
a specified address:

```ini
local_port=5004
peer_ip=192.168.166.1
peer_port=5104
```

Install the service disabled (`Enabled=no`); enabling it opens its UDP
pair. This N4 cut contains AppleMIDI only, with no mDNS/BONAMI or Network
MIDI 2.0 dependency. It includes the runtime call required by the SysEx
sequence correction in #1587.

Dependencies: #1586, corrected #1587, and #1678 (AppleMIDI sessions). The service
delta is 11 new files / 2,261 lines. `NetMIDIStatus` is a separate N5
follow-up; the shared status header is provided here.

Validation on hosted UP AROS against node-rtpmidi: both invitation
directions, clocks, notes/controllers/SysEx through CAMD, two peers on
separate ports, configured port reservation, stop and reconnect. With the
separate CAMD/netinfo cleanup fixes installed, driver unload/replacement,
output without a running service, and service restart also pass without
native faults. Discovery is excluded. This does not establish a native
latency bound or complete RFC 6295 conformance.

The regenerated cut compiles with the existing AROS SDK and produces the
same service binary as those native tests. Current-master mmake template
expansion passes; a full current-master AROS rebuild remains outstanding.

This is a dependent draft against master. Until the prerequisites merge, it includes their driver/library/session commits. The isolated service change is [dd61159d16018b382a0ad2876bc6d7c7c09fd8c3](https://github.com/JJDSNT/AROS/commit/dd61159d16018b382a0ad2876bc6d7c7c09fd8c3). It will be rebased after those prerequisites merge.

The unload/restart validation additionally used the independent cleanup fixes proposed in #1676 and #1677. They are separate from this service diff.
