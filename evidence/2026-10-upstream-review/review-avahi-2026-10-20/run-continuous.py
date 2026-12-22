from pathlib import Path
import os
import shutil
import subprocess
import threading
import time
import sys

root = Path('/home/jaime/aros-midihub')
out = Path(__file__).resolve().parent/'continuous'
image = out/'AROS'
assert not image.exists()
out.mkdir(exist_ok=True)
shutil.copytree(root/'build/review-publication-2026-10-20/AROS-native', image, symlinks=True)
if '--trace' in sys.argv:
    shutil.copy2(out.parent/'netmidid-trace-x64', image/'System/Network/Services/netmidid')
shutil.copy2(root/'build/review-publication-2026-10-20/MDNSStopProbe', image/'C/MDNSStopProbe')
db = image/'System/Network/AROSTCP/db'
with (db/'interfaces').open('a') as f:
    f.write('\neth1 DEV=DEVS:networks/eth.device UNIT=1 IP=192.168.166.2 NETMASK=255.255.255.0 UP\n')
(db/'netdb-myhost').write_text('HOST 192.168.166.2 arosbox.arosnet arosbox\nDOMAIN arosnet 192.168.166.\n')
p = db/'general.config'
p.write_text(p.read_text().replace('OPENGUI=YES', 'OPENGUI=NO'))
p = db/'services.d/mdns'
p.write_text(p.read_text().replace('Enabled=yes', 'Enabled=no'))
p = db/'services.d/netmidi'
p.write_text(p.read_text().replace('Enabled=no', 'Enabled=yes'))
(image/'Prefs/Env-Archive/NetMIDI').write_text('session_name=AROS Avahi Continuous 20261020\n')
(image/'Prefs/Env-Archive/netmidid.log').write_text('SYS:netmidid.log')
script = '''FailAt 21
CD SYS:System/Network/AROSTCP
Path C S ADD QUIET
Run >NIL: QUIET AROSTCP
WaitForPort AROSTCP
Wait 8
NetMIDIStatus >SYS:no-mdns-status.log
Wait 8
NetMIDIStatus >SYS:ip-only-counts.log
Run >SYS:mdns-first.log SYS:System/Network/Services/mdnsd
Wait 17
Echo >SYS:first-announcement.log ready
C:MDNSStopProbe >SYS:daemon-stop.log
Wait 3
Run >SYS:mdns-second.log SYS:System/Network/Services/mdnsd
Wait 23
Echo >SYS:second-announcement.log ready
Break `Status COMMAND=netmidi` C
Wait 4
NetMIDIStatus >SYS:stopped-status.log
Shutdown
'''
(image/'S/review-advertise').write_text(script)
(image/'S/User-Startup').write_text('Run >NIL: Execute S:review-advertise\n')
subprocess.run(['sudo','setcap','cap_net_raw,cap_net_admin+ep',str(image/'boot/linux/AROSBootstrap')],check=True)

def peer():
    for _ in range(600):
        if (image/'no-mdns-status.log').exists():
            env = dict(os.environ, NODE_PATH=str(root/'build/review-camd-2026-10-19/svc-all/node/node_modules'))
            with (out/'peer.log').open('w') as log:
                subprocess.run(['timeout','10','node',str(root/'tests/interop/node_rtpmidi_peer.js'),
                                '5114','192.168.166.2','5004'],env=env,stdout=log,stderr=subprocess.STDOUT)
            return
        time.sleep(.1)

thread = threading.Thread(target=peer,daemon=True)
thread.start()
with (out/'browse.log').open('w') as browse, (out/'serial.log').open('w') as serial:
    capture = subprocess.Popen(['sudo','timeout','100','tcpdump','-i','aroshost','-n','-U','-w',str(out/'mdns.pcap'),'udp','port','5353'],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
    browser = subprocess.Popen(['stdbuf','-oL','avahi-browse','-rp','_apple-midi._udp'],stdout=browse,stderr=subprocess.STDOUT)
    try:
        subprocess.run(['timeout','110','xvfb-run','-a','boot/linux/AROSBootstrap'],cwd=image,
                       stdout=serial,stderr=subprocess.STDOUT,check=True)
    finally:
        browser.terminate()
        browser.wait(timeout=5)
        capture.terminate()
        capture.wait(timeout=5)
thread.join(timeout=2)
for name in ['netmidid.log','no-mdns-status.log','ip-only-counts.log','stopped-status.log',
             'mdns-first.log','mdns-second.log','first-announcement.log','second-announcement.log','daemon-stop.log']:
    shutil.copy2(image/name,out/name)
serial = (out/'serial.log').read_text(errors='replace')
assert not any(s in serial for s in ['Guru Meditation','ALERT','SIGSEGV','tried to free']), serial[-2000:]
assert 'session "AROS Avahi Continuous 20261020"' in (out/'no-mdns-status.log').read_text()
assert 'in 4 messages in 1 packets' in (out/'ip-only-counts.log').read_text()
assert 'not running' in (out/'stopped-status.log').read_text()
advertisements = (out/'netmidid.log').read_text().count('advertised by the system mDNS service')
assert advertisements >= 2, (out/'netmidid.log').read_text()
lines = (out/'browse.log').read_text().replace('\\032', ' ').splitlines()
added = [s for s in lines if s.startswith('+;aroshost;IPv4;AROS Avahi Continuous 20261020;')]
removed = [s for s in lines if s.startswith('-;aroshost;IPv4;AROS Avahi Continuous 20261020;')]
resolved = [s for s in lines if s.startswith('=;aroshost;IPv4;AROS Avahi Continuous 20261020;') and ';192.168.166.2;5004;' in s]
subprocess.run(['python3', str(root/'tests/review/mdns_advertise_capture.py'), str(out/'mdns.pcap'), 'AROS Avahi Continuous 20261020'], check=True)
print('PASS IP MIDI while mdnsd absent; late announcement; daemon restart and re-registration; service-stop withdrawal')
assert len(added) >= 2 and len(removed) >= 2 and len(resolved) >= 2, '\n'.join(lines)
print('PASS Avahi continuous discovery:',len(added),'additions,',len(removed),'removals,',len(resolved),'resolved endpoints')
