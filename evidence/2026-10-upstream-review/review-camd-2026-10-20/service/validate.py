from pathlib import Path
import io, json, os, subprocess, tarfile
root=Path('/home/jaime/aros-midihub'); tree=root/'build/upstream-pr-prep'; out=root/'build/review-camd-2026-10-20/service'
refs={'1678':'review/applemidi-review','1679':'review/netmidid-after-merge','1693':'review/midi2-after-merge'}
parts='rtpmidi sender receiver timing applemidi session peers ports clock'.split()
def run(args,label):
    with (out/(label+'.log')).open('w') as log:
        r=subprocess.run([str(a) for a in args],stdout=log,stderr=subprocess.STDOUT,env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0:halt_on_error=1'))
    if r.returncode:
        print((out/(label+'.log')).read_text()); raise SystemExit(r.returncode)
    print('PASS',label,flush=True)
ccs=[('x64',root/'build-aros-linux/bin/linux-x86_64/tools/crosstools/x86_64-aros-gcc',Path('/home/jaime/aros-build-netmidi-clean/bin/linux-x86_64/AROS/Developer')),
     ('m68k',Path('/home/jaime/aros-build-emu68-m68k/bin/linux-x86_64/tools/crosstools/m68k-aros-gcc'),Path('/home/jaime/aros-build-amiga-m68k/bin/amiga-m68k/AROS/Developer'))]
heads={}
for number,ref in refs.items():
    heads[number]=subprocess.check_output(['git','-C',str(tree),'rev-parse',ref],text=True).strip()
    paths=['workbench/network/netmidid']
    if number!='1678': paths+=['workbench/devs/camd/networkmidi2']
    data=subprocess.check_output(['git','-C',str(tree),'archive',ref,*paths])
    src=out/number; src.mkdir(exist_ok=True)
    with tarfile.open(fileobj=io.BytesIO(data)) as archive: archive.extractall(src,filter='data')
    service=src/'workbench/network/netmidid'; lib=service/'rtpmidi'
    if number=='1678':
        host=['cc','-std=c99','-O1','-g','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-fno-sanitize-recover=undefined','-fno-omit-frame-pointer','-DNETMIDI_MIDI2','-DNETMIDI_DISCOVERY','-DNETMIDI_BROWSE','-I'+str(lib/'include'),'-I'+str(root/'include')]
        run(host+[root/'tests/protocol.c',*[lib/(p+'.c') for p in parts],root/'src/config.c',root/'src/routes.c','-o',out/'protocol-pinned'],'protocol-pinned-compile')
        run([out/'protocol-pinned'],'protocol-pinned-run')
    for arch,cc,sdk in ccs:
        flags=[cc,'--sysroot='+str(sdk),'-O2','-std=gnu99','-Wall','-Wextra','-Werror']
        if arch=='m68k': flags+=['-Wno-volatile-register-var']
        includes=['-I'+str(lib/'include')]
        if number=='1678':
            objdir=out/('objects-'+arch);objdir.mkdir(exist_ok=True)
            for part in parts:
                run(flags+includes+['-c',lib/(part+'.c'),'-o',objdir/(part+'.o')],arch+'-library-'+part)
        else:
            driver=src/'workbench/devs/camd/networkmidi2'
            includes+=['-I'+str(service/'include'),'-I'+str(driver)]
            sources=[service/(p+'.c') for p in ['main','adapters','network','config']]+[lib/(p+'.c') for p in parts]
            if number=='1693':
                midi2=service/'netmidi2';includes+=['-I'+str(midi2/'include')]
                sources+=[midi2/'netmidi2.c',midi2/'ump.c']
            run(flags+['-DNETMIDI_SERVICE']+includes+sources+['-o',out/('netmidid-'+number+'-'+arch)],'service-'+number+'-'+arch)
(out/'heads.json').write_text(json.dumps(heads,indent=2)+'\n')
