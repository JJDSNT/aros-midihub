#!/bin/sh
# run-flush.sh CAMD_LIBRARY WORK KEEP_DEBUGDRIVER(yes|no) "COMMANDS"
set -eu
src=/home/jaime/aros-build-netmidi-clean/bin/linux-x86_64/AROS
work=$(realpath -m "$2"); rm -rf "$work"; mkdir -p "$work"; sys="$work/AROS"
cp -a --reflink=auto "$src" "$sys"
cp "$1" "$sys/Libs/camd.library"
cp ../review-netinfo-2026-10-19/make-build/AROS/Devs/netinfo.device "$sys/Devs/netinfo.device"
cp out-control/make-build/gen/workbench/devs/camd/debugdriver/debugdriver "$sys/Devs/Midi/debugdriver"
[ "$3" = yes ] || rm -f "$sys/Devs/Midi/debugdriver"
cp WatchProbe "$sys/C/WatchProbe"
cp StallProbe "$sys/C/StallProbe"
P=SYS:Extras/aros-midihub/C/MIDIHubCAMDProbe
printf '%b\nEcho >SYS:done.log done\nShutdown\n' "$(echo "$4" | sed "s|PROBE|$P|g")" > "$sys/S/flush-run"
printf 'Run >NIL: Execute S:flush-run\n' > "$sys/S/User-Startup"
(cd "$sys" && timeout 60 xvfb-run -a boot/linux/AROSBootstrap > "$work/serial.log" 2>&1) || true
printf '%-28s done=%s loads=%s traps=%s\n' "$2" "$(cat $sys/done.log 2>/dev/null || echo NO)" "$(grep -a -c 'trying to open' $work/serial.log)" "$(grep -a -c 'Trap signal' $work/serial.log)"
