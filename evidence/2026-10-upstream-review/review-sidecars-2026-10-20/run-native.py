from pathlib import Path
import argparse,shutil,subprocess,threading,time
p=argparse.ArgumentParser();p.add_argument('library',type=Path);p.add_argument('work',type=Path);p.add_argument('--probe',type=Path,required=True);p.add_argument('--watch',action='store_true');p.add_argument('--compat',action='store_true');p.add_argument('--flush',action='store_true');p.add_argument('--partial',action='store_true');p.add_argument('--usb-class',type=Path);p.add_argument('--usb-driver',type=Path);a=p.parse_args()
work=a.work.resolve();image=work/'AROS';assert not image.exists();work.mkdir(parents=True,exist_ok=True)
shutil.copytree('/home/jaime/aros-build-netmidi-clean/bin/linux-x86_64/AROS',image)
shutil.move(str(image/'Devs/Midi'),str(image/'original-midi'));(image/'Devs/Midi').mkdir();shutil.copy2('build/review-camd-2026-10-19/out-dbg/make-build/gen/workbench/devs/camd/debugdriver/debugdriver',image/'watch-debugdriver');shutil.copy2(a.library,image/'Libs/camd.library');shutil.copy2(a.probe,image/'C/ReviewProbe')
netinfo=Path('build/review-netinfo-2026-10-19/make-build/AROS/Devs/netinfo.device')
if netinfo.exists():shutil.copy2(netinfo,image/'Devs/netinfo.device')
if a.usb_class:shutil.copy2(a.usb_class,image/'Libs/camdusbmidi.class')
if a.usb_driver:shutil.copy2(a.usb_driver,image/'Devs/Midi/usbmidi')
if a.watch:
    driver=image/'Devs/Midi/debugdriver'
    if driver.exists():driver.unlink()
    shutil.copy2('build/review-camd-2026-10-19/out-control/make-build/gen/workbench/devs/camd/debugdriver/debugdriver',image/'watch-debugdriver')
commands=['FailAt 21','C:ReviewProbe >SYS:result.log']
if a.flush:commands+=['Avail FLUSH >NIL:','Wait 1','Echo >SYS:flush-done.log done']
commands+=['Shutdown']
(image/'S/review-run').write_text('\n'.join(commands)+'\n');(image/'S/User-Startup').write_text('Run >NIL: Execute S:review-run\n')
if a.partial:
    def finish_driver():
        for _ in range(300):
            if (image/'partial-ready').exists():
                time.sleep(2)
                shutil.copyfile(image/'watch-debugdriver',image/'Devs/Midi/debugdriver')
                return
            time.sleep(.1)
    threading.Thread(target=finish_driver,daemon=True).start()
with (work/'serial.log').open('w') as log:
    try:r=subprocess.run(['xvfb-run','-a','boot/linux/AROSBootstrap'],cwd=image,stdout=log,stderr=subprocess.STDOUT,timeout=65)
    except subprocess.TimeoutExpired: print('BOOT TIMEOUT',flush=True)
result=image/'result.log'
if not result.exists():raise SystemExit('No probe result')
shutil.copy2(result,work/'result.log');print(result.read_text(),flush=True)
if a.flush:assert (image/'flush-done.log').exists(),'flush did not complete'
serial=(work/'serial.log').read_text(errors='replace')
assert not any(s in serial for s in ['Guru Meditation','ALERT','SIGSEGV','tried to free']), 'native fault in serial log'
raise SystemExit(int('FAIL' in result.read_text()))
