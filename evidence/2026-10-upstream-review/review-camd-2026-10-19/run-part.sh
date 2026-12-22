#!/bin/sh
# run-part.sh CAMD_LIBRARY WORK
set -eu
src=/home/jaime/aros-build-netmidi-clean/bin/linux-x86_64/AROS
work=$(realpath -m "$2"); rm -rf "$work"; mkdir -p "$work"; sys="$work/AROS"
cp -a --reflink=auto "$src" "$sys"
cp "$1" "$sys/Libs/camd.library"
cp PartProbe "$sys/C/PartProbe"
printf 'C:PartProbe >SYS:part.log\nShutdown\n' > "$sys/S/part-run"
printf 'Run >NIL: Execute S:part-run\n' > "$sys/S/User-Startup"
(cd "$sys" && timeout 60 xvfb-run -a boot/linux/AROSBootstrap > "$work/serial.log" 2>&1) || true
echo "== $2"; cat "$sys/part.log" 2>/dev/null || echo "no log"
grep -a -E "Trap|Guru|ALERT" "$work/serial.log" || true
