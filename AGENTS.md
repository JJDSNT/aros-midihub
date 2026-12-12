@/home/jaime/.codex/RTK.md

Commits and pull requests must not contain references to Claude Code,
including co-author trailers, generated-by footers or session links.

Merged AROS components must use the upstream implementation. Do not keep a
parallel local runtime implementation unless it contains identified work
being prepared for a subsequent upstream proposal. Record that work and its
blockers in the backlog. Tests should compile the canonical upstream source
or the active proposal branch. Unrelated UI improvements must not block
retirement of an obsolete implementation.

Before calling a backlog item implementation-ready, identify the existing
public interfaces and source behavior, demonstrate the missing capability,
and record the minimum change, real dependencies and validation criteria.
No external dependency does not mean the design is already established.


Cross-project AROS upstream coordination: before changing shared AROSTCP, mdnsd, Bonami or DNS-SD code/contracts, follow [docs/upstream-coordination.md](docs/upstream-coordination.md) and reconcile relevant entries in [docs/upstream-work-in-progress.md](docs/upstream-work-in-progress.md). Inventory local-only branches/commits in your own checkout; GitHub absence does not prove absence of unpublished work. Preserve autonomous project prioritization and do not introduce blanket cross-project blockers.

CAMD 42/43, MIDI-CI, native UMP drivers, dnssd.library 2 and NetServices: read [docs/camd43-dnssd2-preservation.md](docs/camd43-dnssd2-preservation.md) before changing, rebasing or closing anything of theirs. The fork's `archive/*` branches do not move. AROS #2101 and #2447 are closed only until their dependencies (#1972, #2364) and blockers are resolved; both initiatives remain active on the roadmap.

## Endianness independence (required)

Follow the [shared endianness policy](https://github.com/JJDSNT/aros-sdk/blob/main/POLICY.md#7-endianness-independence). Design portable code for both little-endian and big-endian targets; never implicitly depend on host byte order. Use explicit format/protocol conversions at binary boundaries, preserving existing native ABI semantics. Do not infer big-endian runtime qualification from cross-compilation or host tests.

Retrospective audit: schedule an explicit open work item in the existing tracker or backlog at the next relevant development cycle. Apply the requirement immediately to new or modified code.

Audit focus: RTP/AppleMIDI, BLE MIDI, UMP word/byte conventions, CAMD IFF persistence, audio samples and the documented TinySoundFont little-endian SF2 loader limitation. Record exact revisions, configurations, findings, corrective actions, byte-vector/interoperability tests and actual LE/BE qualification or blockers. Preserve approved priorities and Express scope.

## AROS toolchains, SDKs and shared workspaces

AROS toolchains, SDKs and working rules live in `~/aros-sdk` (own git repository, https://github.com/JJDSNT/aros-sdk). Follow `~/aros-sdk/POLICY.md` and `~/aros-sdk/WORKFLOW.md`; read and update `~/aros-sdk/WORKSPACES.md` before creating, switching, building in, testing with or deleting any AROS worktree, build, image or shared host resource. Work only in directories your agent owns.
