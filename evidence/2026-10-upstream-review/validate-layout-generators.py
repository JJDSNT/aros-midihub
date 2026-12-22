from pathlib import Path
import hashlib
import subprocess

root = Path('/home/jaime/aros-midihub')
source = root / 'build/upstream-pr-prep'
out = root / 'build/review-layout-2026-10-18'
tree = out / 'regenerated'
tree.mkdir(exist_ok=True)
def git(*args):
    return subprocess.check_output(['git', '-C', str(source), *args])
def run(*args):
    subprocess.run([str(a) for a in args], check=True)
for path in ['workbench/devs/camd/debugdriver/mmakefile.src', 'workbench/devs/camd/debugdriver/debugdriver.c']:
    target = tree / path
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(git('show', 'review/layout-drivers:' + path))
(tree / 'workbench/network').mkdir(parents=True, exist_ok=True)
for tool, args in [('cut-netmidi-drivers.sh', []), ('cut-netmidi-library.sh', ['n3']),
                   ('cut-netmidi2-library.sh', []), ('cut-netmidi-service.sh', ['n4'])]:
    run('sh', root / 'tools' / tool, *args, tree)
checked = 0
for ref, prefix in [('review/layout-drivers', 'workbench/devs/camd/'),
                     ('review/layout-service', 'workbench/network/netmidid/'),
                     ('review/layout-netmidi2', 'workbench/network/netmidid/netmidi2/')]:
    for name in git('ls-tree', '-r', '--name-only', ref, prefix).decode().splitlines():
        assert (tree / name).read_bytes() == git('show', ref + ':' + name), name
        checked += 1
print(f'PASS generators reproduce {checked} proposed files exactly', flush=True)

libraries = tree / 'workbench/network/netmidid'
def library_hashes():
    return {str(p.relative_to(libraries)): hashlib.sha256(p.read_bytes()).hexdigest()
            for lib in ['rtpmidi', 'netmidi2'] for p in (libraries / lib).rglob('*') if p.is_file()}
before = library_hashes()
run('sh', root / 'tools/cut-netmidi-status.sh', tree)
for stage in ['n7', 'n8', 'n9', 'n4', 'n4']:
    run('sh', root / 'tools/cut-netmidi-service.sh', stage, tree)
    assert library_hashes() == before, stage
    assert (libraries / 'netmidistat/netmidistat.c').is_file()
assert not (libraries / 'discovery.c').exists()
assert not (libraries / 'discovery.h').exists()
print('PASS n7/n8/n9/n4 and repeat preserve libraries and status tool; n4 removes stale discovery', flush=True)
for name in ['cut-netmidi-drivers.sh', 'cut-netmidi-library.sh', 'cut-netmidi2-library.sh', 'cut-netmidi-service.sh', 'cut-netmidi-status.sh']:
    run('sh', '-n', root / 'tools' / name)
print('PASS shell syntax', flush=True)
