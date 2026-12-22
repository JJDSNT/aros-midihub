# Evidence of the October 2026 upstream reviews

Probes, scripts and guest logs of the CAMD, AppleMIDI, Network MIDI 2.0,
mDNS and netinfo.device reviews. They were in the ignored `build/` until
2026-12-22, when the test images there were removed. A document that names
`build/<name>` refers to `<name>` here.

- `guest/` stands for the root of the AROS test image of that run.
- Only files that were not already in this repository or in AROS are here.
  A log identical in several runs appears once.
- Not kept: AROS images, compiler output, copies of upstream sources and pull
  request snapshots. The branches used are in AROS, in the fork JJDSNT/AROS or
  in the local bundle described in `docs/camd43-dnssd2-preservation.md`.
- Network captures are kept locally, not published.
- The host name and addresses outside the test network were replaced.

The logs are raw. The conclusions are in the documents under `docs/`.
