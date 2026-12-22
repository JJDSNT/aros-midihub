I audited the current public interface and the older local prototype before
preparing the next BonAmi slice.

The current upstream contract has queued browse/resolve at LVOs 20 and 21.
The older prototype placed `LookupHostA()`, `QueryRecordA()` and `StopQuery()`
there and delivered query records by calling a client Hook from mdnsd, so it
cannot be brought over unchanged: those vector positions are occupied, and
the callback has the same cross-task safety problem already removed from
browse/resolve.

The proposed focused contract is:

- append `LookupHostA()`, `QueryRecordA()`, `StopQuery()` and
  `ReadMDNSRecordEvent()` at LVOs 22 through 25;
- make the new AROS `QueryRecordA(name, type, tags)` queue-native, requiring
  `MDNS_EventMode=MDNS_EVENT_QUEUE` and an output `MDNS_QueryRef`; the local
  prototype was never an upstream ABI, so its unsafe Hook parameter does not
  need to be preserved;
- use a separate fixed `MDNSRecordEvent`, rather than enlarging
  `MDNSDiscoveryEvent` and overwriting structures allocated by 41.2 callers;
- let the existing `RequestMDNSEvent()` wake browse, resolve or record-query
  references; the caller drains a query with `ReadMDNSRecordEvent()`;
- preserve task ownership, bounded queues, explicit `MDNSERR_BUSY`, stop
  cancellation and daemon-incarnation checks from queued discovery;
- make `LookupHostA()` a synchronous, bounded consumer of the same query
  engine (`MDNS_Timeout`, 1..60 seconds, default 3), without adding another
  callback or daemon-held output pointer;
- expand compressed names in PTR and SRV RDATA before queueing an event, so
  no public event refers to a received packet.

The minimum implementation asks and repeats mDNS questions, forwards matching
IN answers with interface and TTL, coalesces an unread repeat of the same
record, and answers this host's own A name locally. Explicit reflection of
registered local services remains a separate follow-up, as listed in this
issue; so do TXT/status helpers, the commodity, IPv6 and protocol-wide
known-answer continuation.

Validation criteria are: host fixtures for A/PTR and compressed RDATA,
coalescing, overflow, timeout, cancellation, task/daemon ownership and packet
filtering; all existing discovery/responder regressions; x86-64 and m68k
builds; and a hosted AROS run through the generated public library ABI against
an independently encoded Linux mDNS peer.

This does not depend on the tools PR: it is based directly on current master.
