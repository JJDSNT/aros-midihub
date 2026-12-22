Generic mDNS record questions and bounded IPv4 host lookup are now available
through `bonami.library`, without running client callbacks in mdnsd.

This is the next standalone BonAmi slice tracked by #1794. It is one commit
directly on current `master` and does not depend on the tools PR.

### Public contract

- Append `LookupHostA()`, queue-native `QueryRecordA()`, `StopQuery()` and
  `ReadMDNSRecordEvent()` at LVOs 22 through 25. The unmerged local prototype
  had put three of those names in positions now occupied by queued discovery
  and delivered records through a client Hook; neither detail becomes part of
  the AROS ABI.
- `QueryRecordA(name, type, tags)` requires
  `MDNS_EventMode=MDNS_EVENT_QUEUE` and an output `MDNS_QueryRef`.
  `RequestMDNSEvent()` wakes query references as well as browse/resolve
  references; callers drain queries with `ReadMDNSRecordEvent()`.
- `MDNSRecordEvent` has no pointers. It carries owner, type, class, TTL,
  receiving interface and up to 512 bytes of RDATA. Compressed PTR targets and
  SRV target names are expanded into self-contained DNS wire labels.
- `LookupHostA()` is a synchronous consumer of the same query engine, with a
  1..60 second `MDNS_Timeout` (default 3). Bare names are placed in `.local`,
  and the output address is unchanged on failure.
- Query references retain the accepted task ownership, daemon-incarnation,
  lent-request cancellation and explicit-overflow contract. There are eight
  queries, at most four per task, and eight queued records per query. Unread
  repeats of the same record are coalesced with their newest TTL.

The library becomes 41.3 and private IPC becomes version 4; they must be
installed together. Since `OpenLibrary()` checks only the major version,
clients using the new LVOs must also require revision 3.

The local host's own announced A record is answered directly. Reflection of
locally registered services remains the next separate follow-up. This slice
also does not add a retained query cache, known-answer lists, IPv6, TXT/status
helpers, the commodity or Envoy.

### Validation

- **12/12 new host query fixtures pass under ASan/UBSan**: remote and local A,
  compressed PTR RDATA, coalescing, queue exhaustion, timeout, lent-request
  cancellation, owner/daemon checks, network reset, wrong class/source port
  and invalid inputs.
- **38/38 queued-discovery fixtures** and **26/26 responder/registration
  fixtures** still pass under ASan/UBSan.
- `bonami.library`, `mdnsd` and a public-ABI query probe compile and link for
  **linux-x86_64** and **amiga-m68k** using the generated AROS bindings; no
  compiler warning was emitted.
- On **hosted x86-64 AROS**, the generated 41.3 library and IPC-v4 daemon pass
  the public-ABI probe against an independently encoded Linux mDNS peer:
  queued PTR query/read, wakeup, cancellation, A lookup and lookup timeout.
  A packet capture was retained.
- The companion repository's full `make test` passes.

No native amiga-m68k, SMP/hardware, Apple Bonjour or Windows runtime result is
claimed.

The two new implementation files are AROS-specific and use the standard AROS
copyright notice. Existing BonAmi-derived files retain their BSD-2-Clause
notices.
