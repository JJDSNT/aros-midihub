from pathlib import Path
import os
import re
import subprocess

root = Path('/home/jaime/aros-midihub')
out = Path(__file__).resolve().parent
advertise = root/'build/netmidid-advertise'
service = advertise/'workbench/network/netmidid'
status = root/'build/netmidistat/workbench/network/netmidid/netmidistat'
parts = 'rtpmidi sender receiver timing applemidi session peers ports clock'.split()

def run(args, label):
    path = out/(label+'.log')
    with path.open('w') as log:
        result = subprocess.run([str(a) for a in args], stdout=log, stderr=subprocess.STDOUT,
                                env=dict(os.environ, ASAN_OPTIONS='detect_leaks=0:halt_on_error=1'))
    if result.returncode:
        print(path.read_text(), flush=True)
        raise SystemExit(result.returncode)
    print('PASS', label, flush=True)

for arch,cc,sdk in [
    ('x64',root/'build-aros-linux/bin/linux-x86_64/tools/crosstools/x86_64-aros-gcc',
     Path('/home/jaime/aros-build-netmidi-clean/bin/linux-x86_64/AROS/Developer')),
    ('m68k',Path('/home/jaime/aros-build-emu68-m68k/bin/linux-x86_64/tools/crosstools/m68k-aros-gcc'),
     Path('/home/jaime/aros-build-amiga-m68k/bin/amiga-m68k/AROS/Developer'))]:
    if arch != 'x64': continue
    flags=[cc,'--sysroot='+str(sdk),'-std=gnu99','-O2','-Wall','-Wextra','-Werror']
    if arch=='m68k': flags+=['-Wno-volatile-register-var']
    run(flags+['-I'+str(status.parent),status/'netmidistat.c','-o',out/('NetMIDIStatus-'+arch)],
        'status-'+arch)
    includes=['-I'+str(out/('generated-advertise-'+arch)/'make-build/AROS/Developer/include'),
              '-I'+str(service),'-I'+str(service/'include'),'-I'+str(service/'rtpmidi/include'),
              '-I'+str(advertise/'workbench/devs/camd/networkmidi2'),
              '-I'+str(advertise/'workbench/network/mdns/include')]
    sources=[service/(p+'.c') for p in 'main adapters network config'.split()]
    sources += [out/'discovery-trace.c']
    sources += [service/'rtpmidi'/(p+'.c') for p in parts]
    run(flags+['-DNETMIDI_SERVICE']+includes+sources+['-o',out/('netmidid-trace-'+arch)],
        'advertise-'+arch)
