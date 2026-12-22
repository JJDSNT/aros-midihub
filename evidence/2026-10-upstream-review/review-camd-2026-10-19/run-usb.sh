#!/bin/sh
# run-usb.sh DRIVER_FILE CLASS WORK : DEVS:Midi/usbmidi with no USB device.
set -eu
src=/home/jaime/aros-build-netmidi-clean/bin/linux-x86_64/AROS
work=$(realpath -m "$3"); rm -rf "$work"; mkdir -p "$work"; sys="$work/AROS"
cp -a --reflink=auto "$src" "$sys"
cp ${CAMD:-out-control/make-build/AROS/Libs/camd.library} "$sys/Libs/camd.library"
cp "$1" "$sys/Devs/Midi/usbmidi"
cp "$2" "$sys/Libs/camdusbmidi.class"
cat > "$sys/S/usb-run" <<'RUN'
SYS:Extras/aros-midihub/C/MIDIHubCAMDProbe >SYS:send.log --send usbmidi.out.0
SYS:Extras/aros-midihub/C/MIDIHubCAMDProbe >SYS:send2.log --send usbmidi.out.0
Echo >SYS:done.log done
Shutdown
RUN
printf 'Run >NIL: Execute S:usb-run\n' > "$sys/S/User-Startup"
(cd "$sys" && timeout 60 xvfb-run -a boot/linux/AROSBootstrap > "$work/serial.log" 2>&1) || true
echo "== $3"; cat "$sys/send.log" "$sys/send2.log" "$sys/done.log" 2>/dev/null || echo "logs missing"
grep -a -E "Trap|Guru|ALERT|usbmidi|LoadDriver" "$work/serial.log" | head -5 || true
