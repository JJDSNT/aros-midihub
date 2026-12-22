#!/bin/sh
# run-watch.sh CAMD_LIBRARY WORK
set -eu
src=/home/jaime/aros-build-netmidi-clean/bin/linux-x86_64/AROS
work=$(realpath -m "$2"); rm -rf "$work"; mkdir -p "$work"; sys="$work/AROS"
cp -a --reflink=auto "$src" "$sys"
cp "$1" "$sys/Libs/camd.library"
rm -f "$sys/Devs/Midi/debugdriver"
cp out-control/make-build/gen/workbench/devs/camd/debugdriver/debugdriver "$sys/watch-debugdriver"
cp WatchProbe "$sys/C/WatchProbe"
cp ${NETINFO:-../review-netinfo-2026-10-19/make-build/AROS/Devs/netinfo.device} "$sys/Devs/netinfo.device"
cat > "$sys/S/watch-run" <<'RUN'
FailAt 21
C:WatchProbe >SYS:watch.log
SymbolDump
Avail FLUSH >NIL:
Wait 1
SYS:Extras/aros-midihub/C/MIDIHubCAMDProbe >SYS:after.log --send debugdriver.out.0
Avail FLUSH >NIL:
Echo >SYS:done.log done
Shutdown
RUN
printf 'Run >NIL: Execute S:watch-run\n' > "$sys/S/User-Startup"
(cd "$sys" && timeout 90 xvfb-run -a boot/linux/AROSBootstrap > "$work/serial.log" 2>&1) || true
echo "== $2"; cp "$sys/symbols.out" "$work/" 2>/dev/null || true; cat "$sys/watch.log" "$sys/after.log" "$sys/done.log" 2>/dev/null || echo "logs missing"
grep -a -E "Trap|Guru|ALERT" "$work/serial.log" | head -3 || true
