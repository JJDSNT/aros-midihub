#!/bin/sh
# run.sh CAMD_LIBRARY DEBUGDRIVER WORK : boots the clean hosted image once.
set -eu
src=/home/jaime/aros-build-netmidi-clean/bin/linux-x86_64/AROS
work=$(realpath -m "$3"); rm -rf "$work"; mkdir -p "$work"; sys="$work/AROS"
cp -a --reflink=auto "$src" "$sys"
cp "$1" "$sys/Libs/camd.library"
cp "$2" "$sys/Devs/Midi/debugdriver"
cp out-fix/make-build/gen/workbench/devs/camd/portwatch/portwatch "$sys/Devs/Midi/portwatch"
cp PortOpenProbe "$sys/C/PortOpenProbe"
cat > "$sys/S/camd-run" <<'RUN'
FailAt 21
C:PortOpenProbe >SYS:portopen.log
SYS:Extras/aros-midihub/C/MIDIHubCAMDProbe >SYS:send.log --send debugdriver.out.0
Echo >SYS:done.log done
Shutdown
RUN
printf 'Run >NIL: Execute S:camd-run\n' > "$sys/S/User-Startup"
(cd "$sys" && timeout 40 xvfb-run -a boot/linux/AROSBootstrap > "$work/serial.log" 2>&1) || true
for f in portopen.log send.log done.log; do cp "$sys/$f" "$work/" 2>/dev/null || true; done
echo "== $3"; grep -E "PORTWATCH|Trap|Guru|ALERT" "$work/serial.log" || true
cat "$work/portopen.log" "$work/send.log" "$work/done.log" 2>/dev/null
