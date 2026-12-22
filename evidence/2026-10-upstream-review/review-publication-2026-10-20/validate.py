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

# Compile the exact exported advertisement source against mocked Bonami calls.
source = (service/'discovery.c').read_text()
source = re.sub(r'^#include [<"].*[>"]\s*$', '', source, flags=re.M)
fixture = '#include "mdns_advertise_mock.h"\n'+source+'\n'+(root/'tests/review/mdns_advertise_cases.c').read_text()
(out/'advertise-fixture.c').write_text(fixture)
run(['cc','-D__AROS__','-std=c99','-g','-O1','-Wall','-Wextra','-Werror',
     '-fsanitize=address,undefined','-fno-sanitize-recover=all',
     '-I'+str(service),'-I'+str(root/'tests/review'),out/'advertise-fixture.c',
     '-o',out/'advertise-fixture'], 'advertise-host-build')
run([out/'advertise-fixture'], 'advertise-host-run')

for arch,cc,sdk in [
    ('x64',root/'build-aros-linux/bin/linux-x86_64/tools/crosstools/x86_64-aros-gcc',
     Path('/home/jaime/aros-build-netmidi-clean/bin/linux-x86_64/AROS/Developer')),
    ('m68k',Path('/home/jaime/aros-build-emu68-m68k/bin/linux-x86_64/tools/crosstools/m68k-aros-gcc'),
     Path('/home/jaime/aros-build-amiga-m68k/bin/amiga-m68k/AROS/Developer'))]:
    flags=[cc,'--sysroot='+str(sdk),'-std=gnu99','-O2','-Wall','-Wextra','-Werror']
    if arch=='m68k': flags+=['-Wno-volatile-register-var']
    run(flags+['-I'+str(status.parent),status/'netmidistat.c','-o',out/('NetMIDIStatus-'+arch)],
        'status-'+arch)
    includes=['-I'+str(out/('generated-advertise-'+arch)/'make-build/AROS/Developer/include'),
              '-I'+str(service/'include'),'-I'+str(service/'rtpmidi/include'),
              '-I'+str(advertise/'workbench/devs/camd/networkmidi2'),
              '-I'+str(advertise/'workbench/network/mdns/include')]
    sources=[service/(p+'.c') for p in 'main adapters network config discovery'.split()]
    sources += [service/'rtpmidi'/(p+'.c') for p in parts]
    run(flags+['-DNETMIDI_SERVICE']+includes+sources+['-o',out/('netmidid-advertise-'+arch)],
        'advertise-'+arch)
