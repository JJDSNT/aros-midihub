#!/bin/sh
# Plays a MIDI file inside Linux-hosted AROS, with MIDIHubPlay and MIDIHub Synth.
#
#   tools/midi-play-hosted.sh [--silent] [--direct] FILE.mid [AROS_PAIR]
#
# The file goes through the MT-32 converter, as music for the MT-32 needs; with --direct straight to
# the synthesizer, as General MIDI. AROS opens on your display and plays on your sound output;
# --silent uses neither, and only counts messages. AROS_PAIR is only read, as in
# tools/mt32-service-hosted.sh, which must have run once: it builds the services used here.
set -eu

here=$(cd "$(dirname "$0")/.." && pwd)
work=$here/build/midi-play
stage=$here/build/mt32-service/stage

if [ "${1:-}" = --inside ]; then
    # In the namespaces: $2 is the pair, $3 the destination, $4 is 1 for silence.
    guest=$work/guest
    mount -t overlay overlay -o \
        "userxattr,lowerdir=$work/stage:$stage:$2/guest,upperdir=$work/upper,workdir=$work/overlay" "$guest"
    cp "$here/soundfonts/GeneralUser-GS/GeneralUser-GS.sf2" "$guest/bank.sf2"
    cd "$guest"
    printf '\nmemory 512\n' >> boot/linux/AROSBootstrap.conf
    printf 'route\t1\t1\tMIDIHub MT-32 Out\tMIDIHub Synth\n' > routes
    cat > S/Startup-Sequence <<END
FailAt 30
MakeDir RAM:ENV RAM:T
MakeDir RAM:ENV/MidiHub
Assign ENV: RAM:ENV
Assign T: RAM:T
Assign MIDIHUB: SYS:Extras/aros-midihub
Copy SYS:routes ENV:MidiHub/Routes
Run >NIL: <NIL: Execute S:play
END
    cat > S/play <<END
FailAt 30
Stack 1048576
Run >SYS:synth.log <NIL: MIDIHUB:C/MIDIHubSynth SYS:bank.sf2
Wait 4
Run >SYS:mt32.log <NIL: MIDIHUB:C/MIDIHubMT32
Run >SYS:router.log <NIL: MIDIHUB:C/MIDIHubRouter
Wait 2
MIDIHUB:C/MIDIHubPlay LIST >SYS:list.log
MIDIHUB:C/MIDIHubPlay SYS:tune.mid "$3" >SYS:play.log
Wait 2
MIDIHUB:C/MIDIHubMT32 STATUS >SYS:status.log
C:Shutdown
END
    if [ "$4" = 1 ]; then
        rm -f Devs/AudioModes/*
        cp Storage/AudioModes/VOID Devs/AudioModes/VOID
        unset DISPLAY WAYLAND_DISPLAY
        set -- xvfb-run -a
    else
        set --
        # Without a sound card, as under WSL, ALSA needs to be told about PulseAudio.
        if [ -z "${ALSA_CONFIG_PATH:-}" ] && [ ! -e /proc/asound/cards ] && [ ! -e /etc/asound.conf ] &&
           [ ! -e "$HOME/.asoundrc" ]; then
            printf '%s\n' '</usr/share/alsa/alsa.conf>' 'pcm.!default { type pulse }' \
                'ctl.!default { type pulse }' > "$work/alsa.conf"
            export ALSA_CONFIG_PATH="$work/alsa.conf"
        fi
    fi
    timeout "${PLAY_SECONDS:-900}" "$@" boot/linux/AROSBootstrap > "$work/boot.log" 2>&1 < /dev/null || true
    for log in list play status; do
        [ ! -f "$log.log" ] || { echo "== $log"; cat "$log.log"; }
    done
    exit 0
fi

silent=0
destination="MIDIHub MT-32 In"
while :; do
    case "${1:-}" in
        --silent) silent=1 ;;
        --direct) destination="MIDIHub Synth" ;;
        *) break ;;
    esac
    shift
done
[ -f "${1:-}" ] || { sed -n '2,11p' "$0"; exit 2; }
pair=$(realpath "${2:-$HOME/aros-sdk/hosted-x86_64/current}")
[ -x "$stage/Extras/aros-midihub/C/MIDIHubSynth" ] || { echo "Run make test-mt32-aros first"; exit 1; }
[ ! -d "$work/overlay" ] || chmod -R u+rwx "$work/overlay"
rm -rf "$work"
mkdir -p "$work/stage/Extras/aros-midihub/C" "$work/upper" "$work/overlay" "$work/guest"
cp "$1" "$work/stage/tune.mid"
"$pair/bin/x86_64-aros-gcc" -O2 -std=gnu11 -Wall -Wextra -Werror -I"$here/include" \
    -o "$work/stage/Extras/aros-midihub/C/MIDIHubPlay" "$here/ports/aros/midi_play.c" "$here/src/smf.c"
unshare -rm --pid --fork --kill-child --mount-proc sh "$0" --inside "$pair" "$destination" "$silent" | tee "$work/report.log"
grep -q '^MIDIHubPlay: end, ' "$work/report.log"
