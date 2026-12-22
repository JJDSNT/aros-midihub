Add the AppleMIDI session layer to the RTP-MIDI link library: invitation
exchange on control/data ports, peer/session state, driver-port assignment,
clock synchronization and timestamp conversion. The portable C library
owns no sockets or tasks; callers supply network I/O and the clock.

This is the session protocol around RFC 6295's payload, based on Apple's
MIDI Network Driver Protocol. The following daemon change supplies its
AROS/CAMD user.

Dependency: #1587, including its segmented-SysEx correction. The isolated
N3 delta is 11 files, 1,278 additions and five removals, including its
library build-file update. It has no dependency on Bonami or #1588.

Validation: the prepared library passed the protocol suite under
ASan/UBSan. Its generated mmakefile expands with the current upstream
template. The combined N3/N4 service and driver cross-build produces the
same binaries already exercised against node-rtpmidi on hosted UP AROS.
This is not a fresh full build of current upstream master.

This is a dependent draft against master. Until #1587 merges, this PR includes its prerequisite library and correction commits. The isolated session change is [54256f805fe3bfe937bca779c292ea59cb9a5469](https://github.com/JJDSNT/AROS/commit/54256f805fe3bfe937bca779c292ea59cb9a5469). It will be rebased after the prerequisite merges.
