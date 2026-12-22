#!/bin/sh
# run-compat.sh CAMD_LIBRARY WORK : CAMD 41 contract suite, then RethinkCAMD
# with debugdriver installed only after boot. Clean upstream hosted image.
set -eu
src=/home/jaime/aros-build-netmidi-clean/bin/linux-x86_64/AROS
compat=/home/jaime/aros-midihub/build-aros-linux/bin/linux-x86_64/AROS/Extras/aros-midihub/C/MIDIHubCAMDCompat
work=$(realpath -m "$2"); rm -rf "$work"; mkdir -p "$work"; sys="$work/AROS"
cp -a --reflink=auto "$src" "$sys"
cp "$1" "$sys/Libs/camd.library"
cp ${DEBUGDRIVER:-out-control/make-build/gen/workbench/devs/camd/debugdriver/debugdriver} "$sys/Devs/Midi/debugdriver"
cp "$compat" "$sys/C/MIDIHubCAMDCompat"
boot() {
    printf '%b\nShutdown\n' "$1" > "$sys/S/compat-run"
    printf 'Run >NIL: Execute S:compat-run\n' > "$sys/S/User-Startup"
    (cd "$sys" && timeout 120 xvfb-run -a boot/linux/AROSBootstrap > "$work/serial-$2.log" 2>&1) || true
    cp "$sys/compat-$2.log" "$work/" 2>/dev/null || echo "no $2 log"
}
boot "C:MIDIHubCAMDCompat >SYS:compat-contract.log" contract
mv "$sys/Devs/Midi/debugdriver" "$sys/camdcompat-debugdriver"
boot "C:MIDIHubCAMDCompat --rethink >SYS:compat-rethink.log" rethink
for r in contract rethink; do
    echo "== $r: $(grep -c '^PASS' $work/compat-$r.log 2>/dev/null) pass, $(grep -c '^FAIL' $work/compat-$r.log 2>/dev/null) fail, $(grep -c '^SKIP' $work/compat-$r.log 2>/dev/null) skip"
    grep -E '^FAIL' "$work/compat-$r.log" 2>/dev/null || true
    tail -1 "$work/compat-$r.log" 2>/dev/null
done
grep -a -E "Trap|Guru|ALERT" "$work"/serial-*.log || true
