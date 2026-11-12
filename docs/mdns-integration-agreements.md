# mDNS/DNS-SD integration: agreements between areas

**Status:** agreed by the project owner on 2026-11-10. Each section has an
owner; an owner may refine its section, and a change that crosses sections
is agreed with the project owner first and dated here.

This records what the network stack, the system resolver, `mdnsd` and
`dnssd.library` may expect of each other. It complements the architecture
decision on the Codex branch `review/mdns-modernization-plan`,
`docs/dnssd-native-architecture-decision.md` (the ADR), which is the
baseline for this work; it does not repeat it.

## Decisions

1. The ADR is the baseline. `dnssd.library` replaces `bonami.library` as the
   public API; `mdnsd` owns all mDNS state and may be redesigned.
2. Three layers:
   - clients: applications, tools, and **the system resolver**;
   - `mdnsd`: policy and shared state (names, probing, conflicts, cache,
     registrations, browse/resolve/query);
   - the network stack: mechanisms only (interfaces, addresses, UDP,
     multicast, notifications).
3. The system resolver in `bsdsocket.library` resolves `.local` names as a
   client of `dnssd.library` (section "System resolver").
4. A capability the stack lacks is added to the stack, in a stack change of
   its own, and consumed afterwards (the ADR's dependency rule). It is not
   emulated in `mdnsd` or `dnssd.library`.

## Owners

| Area | Owner | Where |
|---|---|---|
| Network stack (AROSTCP): the binding below, and anything it lacks | Claude | AROS `workbench/network/stacks/AROSTCP`; tracked in aros-matter `AI_context` |
| System resolver (`gethostbyname`, `gethostbyname2`, `gethostbyaddr`, `getaddrinfo` in `bsdsocket.library`/`miami.library`) | Claude | same |
| `mdnsd`, `dnssd.library`, migration of consumers | Claude (taken over from Codex on 2026-11-12, by the project owner's decision; the ADR stays the baseline) | AROS branches based on `proposal/dnssd-canonical-model`; the ADR and roadmap on `review/mdns-modernization-plan` |
| IPP printer discovery (`workbench/devs/ipp/dnssd.c`) | its author (terminills) | proposals only |

## Functional contract and its AROSTCP binding

What `mdnsd` needs from a stack (left), and how AROSTCP provides it (right).
Another stack that provides the left column can run `mdnsd`.

| # | Capability | AROSTCP binding |
|---|---|---|
| F1 | Enumerate interfaces: index, name, flags, link type | `SIOCGIFCONF`, `SIOCGIFFLAGS`, `SIOCGIFINDEX`, `if_nameindex()` |
| F2 | Every address of an interface, several per family, with its usability | `SIOCGIFCONF` / `SIOCGLIFADDR`; state by `SIOCGIFAFLAG_IN` (IPv4: `IN_IFF_TENTATIVE`, `IN_IFF_DUPLICATED`; RFC 5227) and `SIOCGIFAFLAG_IN6` (tentative, duplicated, detached, deprecated) |
| F3 | Be told that interfaces or addresses changed | `SBTC_SIG_ADDRESS_CHANGE_MASK`: on add and delete, and when an address's probing ends (IPv4 conflict detection, IPv6 DAD), passed or duplicated; also `RTM_NEWADDR`/`RTM_DELADDR` on a routing socket |
| F4 | Join 224.0.0.251 and `ff02::fb` on a chosen interface | `IP_ADD_MEMBERSHIP` by an address of the interface (`struct ip_mreqn`, by index: on demand); `IPV6_JOIN_GROUP` (by index) |
| F5 | Learn, per datagram, the interface it came in by and its destination | IPv4: one socket per interface (`SO_BINDTODEVICE`) + `IP_RECVDSTADDR` (`IP_RECVIF`: on demand); `IPV6_RECVPKTINFO` |
| F6 | Choose, per datagram, the output interface and source | IPv4: the interface's socket and `IP_MULTICAST_IF` by address (`IP_SENDSRCADDR`: on demand); `IPV6_PKTINFO`, `sin6_scope_id` |
| F7 | Several sockets on port 5353 | `SO_REUSEADDR`, `SO_REUSEPORT` |
| F8 | Multicast TTL / hop limit and loopback control | `IP_MULTICAST_TTL`, `IP_MULTICAST_LOOP`; `IPV6_MULTICAST_HOPS`, `IPV6_MULTICAST_LOOP` |
| F9 | Conventional (any-source) multicast delivery in both families | As now (the source-specific multicast group was cancelled on 2026-11-12). `mdnsd` is the only owner of port 5353, so it does not depend on a socket receiving only the groups it joined |
| F10 | Be told when the stack reconfigures | `netservices.library` reconfigure-begin/end (close and reopen `bsdsocket.library`) |

F2's IPv4 state is in AROS PR #2218 (in review, reduced on 2026-11-12 to address conflict detection, the DHCP decline and ARP reachability). The IPv4 options marked "on demand" (`IP_RECVIF`, `IP_SENDSRCADDR`, `ip_mreqn`) are added to the stack, as hooks of its IPv4 family, if `mdnsd` moves to a single IPv4 socket. The stack is modular since AROS 64d00bf2da: IPv4 and IPv6 are `inet.prot` and `inet6.prot`, chosen with `PROTOCOLS=`; `mdnsd` must work with either family absent.

## Interface tracking in `mdnsd`

- **Snapshot** of interfaces and addresses at start and after each reopen
  (F10).
- **Events** (F3) drive the immediate reaction: probe, announce, withdraw.
- **Reconciliation** at an interval compares the snapshot with the stack
  and repairs differences, against a lost event or a change between the
  snapshot and the first event. With F3 available the interval may be long;
  the value is `mdnsd`'s (its owner's) choice, documented with it.

## System resolver

- **Names:** those ending in `.local` (any case, final dot optional), and the
  reverse names of the link-local ranges (`254.169.in-addr.arpa`,
  `8.e.f.ip6.arpa` through `b.e.f.ip6.arpa`), RFC 6762 sections 3 and 4.
  The host's own `<name>.local` too: `mdnsd` owns it.
- **Order:** an address literal or a localhost name (RFC 6761 section 6.3)
  is answered by the resolver itself, as now; then the hosts file; then a
  `.local` name goes to mDNS only (RFC 6762 section 3), any other name to
  DNS, as now.
- **Mechanism:** the resolver opens `dnssd.library` when it first needs it,
  as `miami.library` opens `usergroup.library` on demand. There is no build
  or link dependency. Without the library or `mdnsd`, a `.local` lookup
  fails with "host not found"; nothing else is affected.
- **What `dnssd.library` must offer for it:** an address lookup usable
  synchronously from any task, with a timeout and cancellation, returning
  IPv4 and IPv6 addresses with the interface index of each (the scope of a
  link-local address).
- **No cycle:** `mdnsd` never resolves a `.local` name through the system
  resolver.

## Order of work (2026-11-12)

1. `mdnsd` on the canonical link/address model (`proposal/dnssd-canonical-model`), validated on the
   modular stack, hosted and on an emulated Amiga (m68k), against Avahi.
2. The neutral private protocol between `dnssd.library` and `mdnsd`: sessions, operation IDs,
   sized messages; no Bonami type.
3. `dnssd.library` v0: session, cancellation and **address lookup** (a name to its IPv4/IPv6
   addresses with interface indices, with a timeout - what the system resolver needs, as
   `DNSServiceGetAddrInfo`); ABI layout checked on 32/64-bit and m68k.
4. The system resolver's `.local` names, in the stack's resolver module (`resolver.atcp`).
5. Browse, resolve and register in `dnssd.library`; then `netmidid`, the mdns tools and IPP move to
   it, and `bonami.library` leaves the production build.

`bonami.library` is amigazen's interface (Kal, AROS PR #2123): no AROS-only extension goes into it;
the dual-stack API is `dnssd.library`'s.

## Open

- `dnssd.library` names and ABI (the ADR's gate).
- The resolver's timeout for a `.local` lookup.
- `mdnsd`'s reconciliation interval.
