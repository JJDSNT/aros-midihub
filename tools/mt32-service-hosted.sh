#!/bin/sh
# Builds MIDIHubMT32 and runs tests/aros/mt32_service.c with it on Linux-hosted AROS.
#
#   tools/mt32-service-hosted.sh [AROS_PAIR]
#
# AROS_PAIR has the compiler in bin/ and a hosted x86_64 system in guest/; by default
# ~/aros-sdk/hosted-x86_64/current. It is only read: the system runs in an overlay that is mounted
# in namespaces of its own and is gone at the end. What it wrote stays in build/mt32-service/.
# Two boots: the converter alone, and with the router and MIDIHub Synth. The second needs the
# submodules third_party/TinySoundFont and soundfonts/GeneralUser-GS, and is left out without
# them. There is no sound: AHI gets its VOID mode, which only keeps time.
# Needs xvfb-run, and unshare with user namespaces. Exit status: 0 when no check failed.
set -eu

here=$(cd "$(dirname "$0")/.." && pwd)
work=$here/build/mt32-service
seconds=${MT32_SECONDS:-90}

if [ "${1:-}" = --inside ]; then
    # In the namespaces: $2 is the pair, $3 the run.
    run=$work/$3
    guest=$run/guest
    mount -t overlay overlay -o \
        "userxattr,lowerdir=$work/stage:$2/guest,upperdir=$run/upper,workdir=$run/overlay" "$guest"
    # Copied before the start: AROS opens files for writing, which makes the overlay copy them.
    [ "$3" != synth ] || cp "$here/soundfonts/GeneralUser-GS/GeneralUser-GS.sf2" "$guest/bank.sf2"
    cd "$guest"
    rm -f Devs/AudioModes/*
    cp Storage/AudioModes/VOID Devs/AudioModes/VOID
    printf '\nmemory 256\n' >> boot/linux/AROSBootstrap.conf
    # The tests run in a shell of their own: the one that starts the system does not share the
    # processor while a command runs.
    printf '%s\n' 'FailAt 30' 'MakeDir RAM:ENV' 'MakeDir RAM:T' 'Assign ENV: RAM:ENV' \
        'Assign T: RAM:T' 'Assign MIDIHUB: SYS:Extras/aros-midihub' \
        'Run >NIL: <NIL: Execute S:mt32-tests' > S/Startup-Sequence
    printf '%s\n' 'FailAt 30' 'Stack 262144' "SYS:mt32-service-test $3 >SYS:report.log" \
        'C:Shutdown' > S/mt32-tests
    unset DISPLAY WAYLAND_DISPLAY
    timeout "$seconds" xvfb-run -a boot/linux/AROSBootstrap > "$run/boot.log" 2>&1 < /dev/null || true
    cp report.log "$run/" 2>/dev/null || true
    exit 0
fi

pair=$(realpath "${1:-$HOME/aros-sdk/hosted-x86_64/current}")
compiler=$pair/bin/x86_64-aros-gcc
test -x "$compiler" && test -x "$pair/guest/boot/linux/AROSBootstrap" || {
    echo "No compiler and hosted system in $pair"
    exit 1
}
# An overlay leaves a directory without any permission.
drop_overlays() {
    for overlay in "$work"/*/overlay; do
        [ ! -d "$overlay" ] || { chmod -R u+rwx "$overlay" && rm -rf "$overlay"; }
    done
}
drop_overlays
check=$HOME/aros-sdk/tools/disk-check.sh
[ ! -x "$check" ] || "$check" "$here/build"

rm -rf "$work"
package=$work/stage/Extras/aros-midihub/C
mkdir -p "$package"
compile() {
    output=$1
    shift
    "$compiler" -O2 -std=gnu11 -Wall -Wextra -Werror -I"$here/include" -o "$output" "$@"
}
cd "$here"
compile "$package/MIDIHubMT32" ports/aros/mt32_service.c src/mt32gm.c src/mt32_memory.c
compile "$work/stage/mt32-service-test" tests/aros/mt32_service.c src/mt32gm.c src/mt32_memory.c
runs=alone
if [ -f third_party/TinySoundFont/tsf.h ] && [ -f soundfonts/GeneralUser-GS/GeneralUser-GS.sf2 ]; then
    compile "$package/MIDIHubRouter" ports/aros/router.c src/routes.c
    compile "$package/MIDIHubSynth" -Ithird_party/TinySoundFont ports/aros/synth_service.c src/synth.c -lm
    runs="alone synth"
else
    echo "SKIP the run with MIDIHub Synth: its submodules are not here"
fi

status=0
for run in $runs; do
    mkdir -p "$work/$run/upper" "$work/$run/overlay" "$work/$run/guest"
    echo "== $run"
    # Every process of the guest ends with this command, also at the time limit.
    unshare -rm --pid --fork --kill-child --mount-proc sh "$0" --inside "$pair" "$run" || status=1
    drop_overlays
    if [ -s "$work/$run/report.log" ]; then
        cat "$work/$run/report.log"
    fi
    if ! tail -n 1 "$work/$run/report.log" 2>/dev/null | grep -q "^mt32 service, $run: .* checks, 0 failed\$" ||
       grep -aqi 'guru\|software failure\|segmentation fault' "$work/$run/boot.log"; then
        echo "FAIL $run: see $work/$run"
        status=1
    fi
done
exit $status
