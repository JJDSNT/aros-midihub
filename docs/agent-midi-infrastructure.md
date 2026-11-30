# Agent-accessible AROS MIDI infrastructure

Status: research proposal, not implemented or implementation-ready (2026-11-30).

## Purpose

Explore how external or local AI agents could discover and operate native AROS
MIDI infrastructure, independently of any particular composition model or
filmmaking application. MIDIHub is an incubator, not a required permanent
runtime. CAMD remains the application-facing MIDI graph; native subsystems
retain transport, hardware and audio ownership.

## Reference projects

- [MusicMCP](https://github.com/gmoddev/MusicMCP): structured MCP tools,
  deterministic execution, project revisions, MIDI interchange and rendering.
  Its .NET 10 composition/rendering engine is a reference, not a proposed port.
- [MCP Music Studio](https://github.com/linxule/mcp-music-studio): MCP session
  inspection and updates at musical boundaries, ABC and Strudel playback,
  human/agent collaboration. Node.js and AGPL-3.0-or-later; study contracts,
  not assume code reuse.
- [Strudel](https://strudel.cc/): programmable live musical patterns; investigate
  MIDI output and scheduling interoperability.
- [Music Skill](https://github.com/owoevan-dev/music-skill): agent-side
  composition, editable notes, MIDI export and expressive performance.
  A possible consumer of AROS capabilities, not an infrastructure dependency.
- [MIDI-GPT](https://github.com/Metacreation-Lab/MIDI-GPT) and
  [Basic Pitch](https://github.com/spotify/basic-pitch): optional external
  symbolic generation and transcription sources.

## Architectural hypotheses

An optional MCP adapter could expose a control plane over native AROS MIDI.
Compare a lightweight native server with an external host gateway using
existing network MIDI for performance data and a narrowly scoped management
interface where needed. Network MIDI alone does not expose the CAMD graph or
routing policy. MCP is not a real-time MIDI transport; agents submit bounded
timestamped batches or sequences, and native scheduling executes them.
Composition, synthesis and audio rendering need not be owned by the adapter.
Do not require MIDIHub to sit in every MIDI data path.

## Candidate capability inventory

| Capability | Existing foundation / gap to investigate |
| --- | --- |
| Enumerate endpoints and inspect topology | CAMD NextCluster, FindCluster, NextClusterLink, NextMidiLink and LockCAMD(CD_Linkages). Stable identifiers, direction and capability metadata need audit. |
| Observe endpoint lifecycle | StartClusterNotify/EndClusterNotify; cluster add/remove only, not every link-state change. |
| Inspect and manage routes | AddMidiLinkA, SetMidiLinkAttrsA, RemoveMidiLink, MidiLinkConnected; persistent policy belongs to its actual owner, not a second router. |
| Discover network peers | Native transport and system DNS-SD; verify current upstream interfaces and migration status. |
| Send, schedule, play and capture | Audit native CAMD message/SysEx APIs, clocks, queues, cancellation and capture; do not infer a general scheduler from RTP-MIDI timestamp handling. |
| Instrument selection and expression | MIDI channel messages, native synth and device capabilities; preserve UMP and per-note expression where supported, report conversion loss. |
| MIDI-CI discovery, profiles and properties | Audit actual CAMD proposal/upstream support; expose only implemented operations, distinguish MIDI-CI profiles from MIDIHub routing profiles. |

Illustrative tool names: list_endpoints, get_capabilities, list_routes,
create_route, remove_route, discover_peers, send_midi, schedule_events,
play_sequence, cancel_sequence, capture_midi, set_instrument, query_profiles,
get_property and set_property. These are not accepted API contracts.

## Safety, timing and lifecycle

Read-only discovery by default; explicit authorization for output, persistent
routing, recording and device configuration. Scope endpoints and sessions;
bound message sizes, queue lengths, rates and scheduling horizon. Prevent
routing loops, unapproved SysEx and property writes; release owned notes on
cancellation/disconnect without disrupting unrelated performers. Separate
agent request latency from musical execution latency; measure jitter and
clock-domain conversion. Report unsupported MIDI 2.0 features rather than
silently downconvert. Prefer local or authenticated access; no default
unauthenticated LAN control.

## Research and validation gates

1. Inventory current upstream CAMD, MIDIHub, transport and synth public APIs,
   active proposals and unpublished local work. Identify concrete missing
   capabilities and their natural AROS owner.
2. Compare MCP transports, native C implementation footprint, external gateway
   and existing reusable libraries; verify licenses and cross-target feasibility,
   including constrained m68k. No runtime or dependency selection yet.
3. Define minimal typed capability contracts, permissions, event observation,
   scheduling semantics and ownership only after the inventory.
4. If approved, prototype read-only discovery, then scoped playback/capture and
   routing against virtual CAMD endpoints. Test hotplug, cancellation, note
   cleanup, malformed requests, concurrency, queue limits, MIDI 1.0/UMP fidelity,
   network disconnect and measured timing under load. Validate physical devices
   separately and report unsupported capabilities honestly.

No new subsystem, port, service, roadmap priority or upstream change is approved
by this research record. Reference project READMEs were reviewed; no candidate
was executed and no AROS runtime validation was performed.

## Shared AROS MCP infrastructure

Generic protocol, client/server library, optional daemon, discovery and portability research now live in [aros-mcp](https://github.com/JJDSNT/aros-mcp). MIDIHub remains a candidate domain adapter and first consumer; CAMD and native subsystems retain ownership. Avoid duplicating generic MCP or DNS-SD machinery. The proposed mcp.library is not implemented or a required dependency. See the [discovery research](https://github.com/JJDSNT/aros-mcp/blob/main/docs/discovery.md) for the IETF Internet-Draft (not an approved RFC) and native DNS-SD integration.
