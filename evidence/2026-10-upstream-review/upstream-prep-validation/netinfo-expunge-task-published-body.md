The device's expunge callback replies to its worker's death message and
immediately authorizes unloading, including when it cannot acquire the
device semaphore. The worker can still be cleaning maps and calling
`EndNotify()` after module teardown has closed its DOS library base.
`Avail FLUSH` reproduces a native fault in `EntCleanup()`.

Refuse expunge while the worker remains or the lock is unavailable. At
worker shutdown, keep task switching forbidden from clearing `nid_Task`
through the return to DOS exit code, following the existing UP pattern
in the startup failure path. A later expunge can succeed.

Validation: with CAMD corrected and otherwise the same hosted UP image,
original netinfo traps in `EntCleanup`; corrected netinfo completes two
open/close/flush cycles without a native fault. Driver unload, replacement
and service restart also pass.

Review status: candidate with native UP evidence. The cross-CPU shutdown
contract needs SMP review; `Forbid()` alone is not a cross-CPU barrier.
This is separate from the MIDI and mDNS PRs.

This draft is based on upstream ecdc52080ac8dfc593a27888695b8fba8c836eb2. Native validation used the older SDK/module baseline; the newer Accounts changes in current master were not rebuilt as a full system.
