# CAMD 43 and DNS-SD 2: where the work is, and how to take it up again

2026-12-01. Read this before touching CAMD 42/43, MIDI-CI, native UMP drivers,
dnssd.library 2, NetServices or netmidid's discovery, and before closing,
rebasing or deleting any branch of theirs. Kept whole whatever becomes of the
pull requests. The same record is in aros-matter,
`AI_context/research/2026-12-01-camd43-dnssd2-preservation.md`.

## CAMD upstream acceptance strategy (2026-12-16)

The preferred strategy for the next CAMD submission is to consolidate AROS
#1972 and #2101 into one upstream PR with exactly one library version bump
from the then-current upstream version. Do not retain separate v42 and v43
bumps in the consolidated series. Keep logically separated reviewable commits.

This supersedes the CAMD-specific sequential submission/reopening plan below;
the historical record and DNS-SD plan remain unchanged. Preserve both archive
branches and all existing work. Reconcile the combined series with current
upstream, review ABI compatibility and outstanding gaps, and qualify the
combined result before submission. Keep the PR description concise and focused
on code, public API, compatibility and validation rather than agent context
files. The objective is to improve acceptance prospects, not to guarantee
approval. Do not close, reopen or rewrite either existing PR or its branches
merely to record this decision; execute the transition in a future development
cycle after validation.

## Both initiatives are active

#2101 and #2447 were closed on 2026-12-01, as Kal asked, with a comment that
they will be reopened when what they depend on and what blocks them is
resolved. **Closed is not abandoned, cancelled or finished:** CAMD 43 and
DNS-SD 2 stay active on the roadmap, the work done is kept whole (below), and
it is taken up again from there.

| initiative | waits for | then |
|---|---|---|
| CAMD 43, #2101 | #1972 merged (open; conflicts with master in `camd.conf`); the gaps B29 and B31 and the ABI, still provisional | rebase, validate, reopen |
| DNS-SD 2, #2447 | #2364 merged (open; merges); m68k again; NetServices by hand | rebase, validate, reopen |

**Reopening:** do not push to `review/camd-v43` or `review/dnssd-find` while
the PRs are closed: GitHub may refuse to reopen one whose branch was
force-pushed or recreated. Reopen first, then push the rebased branch, and
take it out of draft. Where it refuses, a new PR that names the old one.

## Pull requests

| PR | State (2026-12-01) | Branch of the review | Head | Copy that is not to move | On `master` 51ea4b9cec |
|---|---|---|---|---|---|
| [#1972](https://github.com/aros-development-team/AROS/pull/1972) CAMD 42 | open, ready | `review/camd-v42` | `a0ca679f449e1ccef23e5cfd5d8276e089f8817a` | `archive/camd42-pr1972` | conflict in `workbench/libs/camd/camd.conf` only |
| [#2101](https://github.com/aros-development-team/AROS/pull/2101) CAMD 43 | **closed for now**, to be reopened | `review/camd-v43` | `e82edc928704dcbcc1a231615b38fc0cc1e335ec` | `archive/camd43-pr2101` | conflict in `workbench/libs/camd/camd.conf` only |
| [#2364](https://github.com/aros-development-team/AROS/pull/2364) tools' catalog, NetServices | open, ready | `review/mdns-commodity` | `4173fca3e9286f4d09f311f4d2f6eddd4f69cb76` | `archive/netservices-pr2364` | merges |
| [#2447](https://github.com/aros-development-team/AROS/pull/2447) dnssd.library 2, `DNSSD_FindA()` | **closed for now**, to be reopened | `review/dnssd-find` | `3d93c86f5b4510d0b804c46a9c6f43f62b9e9d20` | `archive/dnssd2-pr2447` | merges |

Dependencies: #2101 stands on #1972 (its first commit). #2447 stands on #2364
(its first two). Related, not required: #2444 (browse pace), #2445 (mdnsd's
stack). netmidid's `arc4random()` change (`review/netmidid-crt-random`) waits
for #2464 and touches other lines than #2447: rebase whichever comes second.

## Other copies in the fork JJDSNT/AROS

| branch | what | is it contained elsewhere |
|---|---|---|
| `archive/camd43-wip-function-block` `92d56b787a` | uncommitted work of `~/AROS-camd43-fb` | all of it in #2101 (its delta to `camd_intern.h` is #2101's) |
| `archive/camd43-wip-native-ump` `d823384b86` | uncommitted work of `~/AROS-camd43-ump` | all of it in #2101 (same) |
| `archive/camd43-wip-aros-main` `120986216d` | uncommitted work of `~/AROS` on 95a501ff47 | `patches/camd-series` without its last, `camd-function-block-capabilities` |
| `archive/camd43-old-memory-drivers` `bf63d73303` | first version of the drivers registered in memory | superseded by #2101 |
| `archive/dnssd2-wip-20261130`, `archive/netservices-852fd73a46`, `archive/mdns-tools-v2`, `archive/netmidid-discovery-stash0` | earlier forms, a stash | superseded, kept for reference |

The working trees, their branches and the review branches were not touched.
The branches `netmidi-*`, `camd-robustness`, `camd-64bit-fixes`, `m2-check`,
`bluetooth-le-midi`, `btmidi-class-v3` are **only in the local bundle**: their
commit messages name an AI. Never push them as they are.

## Not published as a pull request

| work | where | what is missing (as recorded) |
|---|---|---|
| MIDI-CI engine, codecs, Responder | here: `src/midici.c`, `include/midici/`, `tests/midici*.c`, `ports/aros/midici_coordinator_probe.c`; `docs/MIDI_CI_*.md` | CI03 on: the Initiator's state machine, Profiles, Property Exchange, the coordinator and its IPC, a run through camd.library 43, any conformance claim |
| UMP, Network MIDI 2.0 | `src/ump.c`, `src/netmidi2.c`, `docs/ump-backlog.md`, `docs/ump-flex-data-backlog.md` (proposed only) | other implementations, flex data, SysEx8 |
| Driver side of CAMD 43 | #2101; `docs/camd-pr2101-driver-gaps.md`, `docs/CAMD43_GAP_AUDIT.md`, `ports/aros/camd_ump_driver_probe.c`, `tools/camd-ump-driver-hosted.sh` | B29 (physical identity) and B31 (name of a port) open; B30 and B32 with a real driver |
| netmidid on CAMD 43 endpoints | nowhere | not begun; netmidid uses the CAMD drivers `applemidi` and `networkmidi2` |
| Bluetooth, USB UMP drivers | `docs/ble-midi2-research.md`, `docs/future-driver-ahi-ble-midi2.md` | not begun |

Tests and fixtures: `tests/`, `tests/review/`, `tests/interop/`,
`prototypes/camd/`. Decisions: `docs/camd-endpoint-architecture-decision.md`,
`docs/camd-endpoint-abi-draft.md`, `docs/mdns-integration-agreements.md`; the
design of `DNSSD_FindA()` and the mDNS evidence are in aros-matter
(`research/2026-11-21-dnssd-find-design.md`, `evidence/2026-11-30-mdns-prs/`,
`tests/mdns/`). Validation: `docs/MIDI_CI_VALIDATION.md`. The MIDI
specifications (PDF) stay local.

## The local copy

`~/backups/camd43-dnssd2-2026-12-01/` (about 1.1 GB): `README.md`,
`SHA256SUMS`, `restore.sh`, `bundles/` (four git bundles, each with its whole
history: AROS with 63 refs listed in `aros-refs-hashes.txt`; this repository;
aros-matter; and the clone under `build/upstream-pr-prep`, a folder git
ignores), `conversations/` (the PRs as JSON and patch), `results/` (logs, old
snapshots). **One disk of one machine**: copy it elsewhere as well.

Checked on 2026-12-01: every bundle verifies and is complete; restored with
no network, fsck clean, all 63 refs and the four trees the same. From the
restored copy alone: camd.library of #2101 (113 compilations), dnssd.library,
netmidid, NetServices and the dnssd tool of #2447 built for hosted
linux-x86_64 without an error, and `make test` of this repository passed.
Not checked: running those builds, m68k and aarch64 builds, the other
architectures, a build on today's master.

## Taking it up again

1. From the fork: `git fetch origin archive/camd43-pr2101` (or the bundle:
   `restore.sh DEST`, which checks the sums first).
2. `git switch -c <work branch> <archive branch>`, not the review branch yet
   (see Reopening); the archive branch stays.
3. `git rebase --onto upstream/master <base>`: base `6ebbf49bb6` for CAMD,
   `746c36819d` for DNS-SD. Expect `camd.conf`: master has changed it since.
   #2101 after #1972, #2447 after #2364.
4. If a build tree says to run configure or uses old rules, it is the files'
   dates: configure again, do not trust the old tree.
5. The ABI of 43 is provisional. Recheck the audit and the driver gaps.
6. No AI attribution, and no draft pull requests: reopen when mature and when
   what they stand on is merged (see Reopening, above).
