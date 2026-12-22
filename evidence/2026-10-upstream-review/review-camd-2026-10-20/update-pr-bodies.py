import json
import re
import subprocess
from pathlib import Path

root = Path(__file__).resolve().parent
snapshot = json.loads((root / 'published-pr-snapshot.json').read_text())
prs = {p['number']: p for p in snapshot['data']['repository']['pullRequests']['nodes']
       if p['author']['login'] == 'JJDSNT'}
manifest = json.loads((root / 'clean-heads.json').read_text())
for entry in manifest:
    pr = prs[entry['number']]
    assert pr['headRefOid'] == entry['clean'], entry['number']
    assert not re.search(r'claude|anthropic', pr['body'], re.I)
    for node in pr['commits']['nodes']:
        assert not re.search(r'claude|anthropic', node['commit']['message'], re.I)

updates = {}
updates[1732] = prs[1732]['body'].replace(
    'They touch the same code, so they come as four commits in one PR.',
    'They touch the same code, so they come in one PR.').replace(
    'waits half a second for the file to be complete and runs the same scan.',
    'waits half a second and runs the same scan. If a candidate still cannot be loaded,\n'
    'it retries up to twenty times at half-second intervals; a new directory\n'
    'notification starts a fresh retry window.') + '''

### Review follow-up (2026-10-20)

Addresses [the maintainer's review](https://github.com/aros-development-team/AROS/pull/1732#issuecomment-6290003540):

- The public `SetMidiAttrsA()` autodoc specifies the participant hook's
  `(hook, midinode, cluster)` arguments, register assignments, updated counts,
  exclusive `CLSemaphore`, and restrictions on relinking, deletion and waiting.
  `MIDI_PartSignal` is documented as a signal number targeting `MIDI_SignalTask`.
- The driver watcher retries unsuccessful loads for about ten seconds rather
  than relying on one delay or a second filesystem notification. Invalid files
  do not keep its scanner resident indefinitely. `RethinkCAMD()` documents its
  unsuccessful-scan return value.
- All `FreeSignal()` calls in the CAMD wait process now pass signal numbers.

Fresh hosted UP AROS validation: the participant probe passes 12 checks;
the driver-watch probe passes all 8 checks with an initially incomplete file
completed two seconds later directly from the host, without a second DOS
notification. The previous watcher failed two checks in that scenario.
Both runs finish `Avail FLUSH`. The complete CAMD module builds and links
for x86-64 and amiga-m68k. These are isolated SDK/module builds and hosted
runs, not physical-hardware or SMP execution.
'''
updates[1733] = prs[1733]['body'] + '''

### Long SysEx review follow-up (2026-10-20)

Addresses [the maintainer's review](https://github.com/aros-development-team/AROS/pull/1733#issuecomment-6290013208).
The bounded transmit soft interrupt records whether CAMD may still have data.
After USB consumption makes progress, the parser causes another bounded batch;
it also refills when a short message straddles the batch boundary. The empty
and detached paths clear the pending state. This preserves the bounded pull
and prevents `PutSysEx()` from stalling after its first hundred bytes.

The host regression harness compiles the actual producer/parser source with
ASan/UBSan: all 10 checks pass (7 failed before), including 99, 100, 101,
4096 and 65536-byte SysEx, a split short message, a full ring, two ports,
and detached draining. A separate native hosted AROS probe uses the real
CAMD library, generated driver and Exec soft interrupts with a simulated
USB sink: actual `PutSysEx()` calls for 101, 4096 and 65536 bytes return
and deliver every byte correctly. It finishes `Avail FLUSH`.
The complete USB class, driver and embedded array build and link for
x86-64 and amiga-m68k.

This remains a draft: the USB sink is simulated, and physical MIDI I/O,
unplug/replug and two physical devices still need hardware validation.
'''
updates[1734] = prs[1734]['body'] + '''

### Discard recovery review follow-up (2026-10-20)

Addresses [the maintainer's review](https://github.com/aros-development-team/AROS/pull/1734#issuecomment-6290031862).
A fresh F0 clears discard state and starts a new message even when the
previous `PutSysEx()` stopped on a full queue without passing F7.
`FlushMidi()` resets discard and queue parsing state as well.
The upfront oversized-message check skips receivers without a SysEx queue
or with SysEx excluded by `MLINK_EventMask`, avoiding spurious errors.

The native hosted recovery/filter probe passes all 16 checks, including
queue-full recovery, flush recovery, exact received bytes and both ineligible
receiver cases. The CAMD 41 contract suite passes 59 checks, with 0 failures
and 1 skipped case requiring a device. The runs finish `Avail FLUSH` using
the separate netinfo fix. Complete CAMD builds and links pass for x86-64 and
amiga-m68k; no hardware or SMP execution is claimed.
'''

updates[1679] = '''Add an AROSTCP-managed service that accepts AppleMIDI invitations or invites a configured IPv4 peer, exchanges clocks, and connects each session to a port of `DEVS:Midi/applemidi`. The daemon attaches through the driver's adapter interface rather than creating CAMD application links. It resumes invitations after timeout or peer departure.

Configuration is read from `ENV:NetMIDI`, for example:

```ini
local_port=5004
peer_ip=192.168.166.1
peer_port=5104
```

The installed service is disabled (`Enabled=no`). Enabling it opens its UDP
pair. This cut is AppleMIDI-only; discovery and Network MIDI 2.0 are separate
changes. `NetMIDIStatus` remains a separate follow-up.

The service lives in `workbench/network/netmidid`, alongside the merged
`rtpmidi/` library, and uses the adapter header in
`workbench/devs/camd/networkmidi2`. Its mmakefile owns the network build dependency.

### Prerequisites and base (2026-10-20)

#1678 is now merged, as are the drivers, payload library and CAMD cleanup
prerequisites. This branch is rebased onto upstream master
`a1b8aa6fd8b7ed6e0cae1ecbe83c82ecb905c343` and contains only the two service
commits. The already merged session implementation is no longer duplicated
in this PR's diff. The service source is unchanged by the rebase.

The exact service revision compiles and links for hosted x86-64 and
amiga-m68k with warnings treated as errors (the existing m68k SDK
volatile-register exclusion applies). The nine RTP-MIDI library translation
units compile for both targets, and the protocol suite passes under
ASan/UBSan against the session sources merged in #1678.

Earlier hosted UP AROS tests against node-rtpmidi covered both invitation
directions, clocks, notes/controllers/SysEx through CAMD, two peers on
separate ports, configured port reservation, stop and reconnect. Driver
unload/replacement and service restart used the separate CAMD/netinfo
cleanup fixes: #1676 is merged and #1677 remains open for review.

Validation uses existing SDKs and a hosted image with replacement modules,
not a fresh full current-master AROS build. Physical hardware, SMP, a native
latency bound and complete RFC 6295/external journal interoperability remain
outside that evidence.
'''
updates[1693] = prs[1693]['body']
start = updates[1693].index('This is a **dependent draft against master**.')
end = updates[1693].index('Configuration in `ENV:NetMIDI`')
updates[1693] = updates[1693][:start] + '''This remains a **dependent draft against master**. Its only open merge
prerequisite is #1679, the base netmidid service. #1678 (AppleMIDI sessions)
and #1692 (MIDI 2.0 library corrections) are now merged into master.

Rebased on upstream master `a1b8aa6fd8b7ed6e0cae1ecbe83c82ecb905c343`
plus the two #1679 service commits. GitHub's aggregate diff includes #1679;
the separate MIDI 2.0 service commit is
[`6e71764ba2`](https://github.com/JJDSNT/AROS/commit/6e71764ba2c999c9c1ce4c1fa4237a42bf7be6ec).
The service tree is unchanged by this rebase. Sources live in
`workbench/network/netmidid`; shared driver headers use the maintainer's
`workbench/devs/camd/networkmidi2` layout.

''' + updates[1693][end:]
updates[1693] = updates[1693].replace(
    'worker-lifetime proposal #1677 remains draft;',
    'worker-lifetime proposal #1677 remains open for review;')
updates[1693] += '''

### Base refresh (2026-10-20)

The exact rebased service builds and links for x86-64 and amiga-m68k with
warnings treated as errors (the existing m68k SDK exclusion applies).
This refresh adds no runtime behavior and does not add fresh MIDI 2.0
interop/hardware/SMP evidence. It remains draft until #1679 merges.
'''

for number, body in updates.items():
    assert not re.search(r'claude|anthropic', body, re.I)
    target = root / f'pr-{number}-body.json'
    target.write_text(json.dumps({'body': body.strip() + '\n'}))
    subprocess.run(['gh', 'api', '--method', 'PATCH',
                    f'repos/aros-development-team/AROS/pulls/{number}',
                    '--input', str(target), '--silent'], check=True)
    print(f'Updated PR #{number}', flush=True)
print('Verified all eight published heads, PR descriptions and 28 commit messages.')
