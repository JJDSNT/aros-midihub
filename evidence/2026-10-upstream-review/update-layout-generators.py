from pathlib import Path
import subprocess

root = Path('/home/jaime/aros-midihub')
tree = root / 'build/upstream-pr-prep'
def content(ref, path):
    return subprocess.check_output(['git', '-C', str(tree), 'show', f'{ref}:{path}'])

for name, path in [('mmakefile.src.cut', 'mmakefile.src'),
                   ('applemidi.mmakefile.src.cut', 'applemidi/mmakefile.src'),
                   ('networkmidi2.mmakefile.src.cut', 'networkmidi2/mmakefile.src')]:
    (root / 'upstream/n1-drivers' / name).write_bytes(content('review/layout-drivers', 'workbench/devs/camd/' + path))
for stage, ref, library in [('n2-library', 'review/layout-rtpmidi', 'rtpmidi'),
                            ('n3-sessions', 'review/layout-sessions', 'rtpmidi'),
                            ('n6-midi2', 'review/layout-netmidi2', 'netmidi2')]:
    (root / 'upstream' / stage / 'mmakefile.src.cut').write_bytes(content(ref, f'workbench/network/netmidid/{library}/mmakefile.src'))
(root / 'upstream/n4-service/mmakefile.src.cut').write_bytes(content('review/layout-service', 'workbench/network/netmidid/mmakefile.src'))

for stage in ['n7-service-midi2', 'n8-discovery']:
    path = root / 'upstream' / stage / 'mmakefile.src.cut'
    path.write_text(path.read_text().replace('$(CURDIR)/../rtpmidi/', '$(CURDIR)/rtpmidi/').replace('$(CURDIR)/../netmidi2/', '$(CURDIR)/netmidi2/').replace('workbench/devs/midi/netmidi', 'workbench/devs/camd/common').replace('#MM- workbench-network-netmidi :', '#MM- workbench-network :'))
path = root / 'upstream/n5-status/mmakefile.src.cut'
path.write_text(path.read_text().replace('$(CURDIR)/../netmidid', '$(CURDIR)/..').replace('#MM- workbench-network-netmidi :', '#MM- workbench-network-netmidid :'))

for name in ['cut-netmidi-library.sh', 'cut-netmidi2-library.sh', 'cut-netmidi-service.sh', 'cut-netmidi-status.sh']:
    path = root / 'tools' / name
    text = path.read_text().replace('workbench/network/netmidi/netmidid', 'workbench/network/netmidid').replace('workbench/network/netmidi/', 'workbench/network/netmidid/').replace('workbench/devs/midi/netmidi', 'workbench/devs/camd/common')
    if name == 'cut-netmidi-library.sh':
        text = text.replace('remove workbench/network/netmidi.', 'remove the rtpmidi directory it wrote.')
    if name == 'cut-netmidi-service.sh':
        text = text.replace('directory it wrote.', 'service files it wrote; keep the protocol subdirectories.')
        text = text.replace('rm -rf "$cut"', '# Protocol libraries live below the service now; do not remove them.\nrm -f "$cut/discovery.c" "$cut/discovery.h"')
    path.write_text(text)

path = root / 'tools/cut-netmidi-drivers.sh'
text = path.read_text().replace('workbench/devs/midi/netmidi', 'workbench/devs/camd').replace('test -f "$tree/workbench/devs/midi/mmakefile.src"', 'test -f "$tree/workbench/devs/camd/debugdriver/mmakefile.src"')
text = text.replace('mkdir -p "$cut"', 'mkdir -p "$cut/common" "$cut/applemidi" "$cut/networkmidi2"')
text = text.replace('netmidi_camd.h" "$cut/"', 'netmidi_camd.h" "$cut/common/"')
text = text.replace('echo "$cut"', 'for driver in applemidi networkmidi2; do\n    cp "$here/upstream/n1-drivers/$driver.mmakefile.src.cut" \\\n       "$cut/$driver/mmakefile.src"\ndone\necho "$cut"')
text = text.replace('remove the directory it wrote.', 'remove applemidi, networkmidi2 and common, and their parent metatarget entries.\n# The existing debugdriver remains part of the CAMD subsystem.')
path.write_text(text)

path = root / 'tools/review-netmidi2.py'
text = path.read_text().replace('    prefix = "workbench/network/netmidi/netmidi2/"', '''    prefix = "workbench/network/netmidid/netmidi2/"
    if subprocess.run(["git", "-C", str(args.aros_tree), "cat-file", "-e",
                       revision + ":" + prefix + "netmidi2.c"],
                      stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode:
        prefix = "workbench/network/netmidi/netmidi2/"''')
path.write_text(text)

for name in ['docs/upstream-pr-graph.md', 'docs/network-midi-integration.md']:
    path = root / name
    text = path.read_text().replace('workbench/network/netmidi/netmidid', 'workbench/network/netmidid').replace('workbench/network/netmidi/', 'workbench/network/netmidid/').replace('workbench/devs/midi/netmidi', 'workbench/devs/camd/common')
    path.write_text(text)
