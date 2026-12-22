from pathlib import Path
import hashlib
import json
import subprocess

root = Path('/home/jaime/aros-midihub')
tree = root / 'build/upstream-pr-prep'
out = root / 'build/review-ready-2026-10-18'
out.mkdir(exist_ok=True)
def git(*args):
    return subprocess.check_output(['git', '-C', str(tree), *args])
def run(args, name):
    with (out / (name + '.log')).open('w') as log:
        result = subprocess.run([str(a) for a in args], stdout=log, stderr=subprocess.STDOUT)
    if result.returncode:
        print((out / (name + '.log')).read_text(), flush=True)
        raise SystemExit(result.returncode)
    print('PASS', name, flush=True)


for old, new, paths in [("review/layout-sessions", "review/ready-sessions", ["workbench/network/netmidid/rtpmidi"]), ("review/layout-service", "review/ready-service", ["workbench/devs/camd", "workbench/network/netmidid/rtpmidi"]), ("upstream/master", "review/ready-service", ["workbench/devs/camd", "workbench/network/netmidid/netmidi2"])]:
    run(["git", "-C", tree, "diff", "--exit-code", old, new, "--", *paths], "source-equality-" + old.replace("/", "-"))
for ref in ["review/ready-sessions", "review/ready-service"]:
    run(["git", "-C", tree, "diff", "--check", "upstream/master..." + ref], ref.replace("/", "-"))
# Compile the exact proposed cuts, not the broader MIDIHub implementation.
sdk = Path('/home/jaime/aros-build-netmidi-clean/bin/linux-x86_64/AROS/Developer')
cc = root / 'build-aros-linux/bin/linux-x86_64/tools/crosstools/x86_64-aros-gcc'
base = [cc, '--sysroot', sdk, '-O2', '-Wall', '-Wextra', '-Werror']
service = tree / 'workbench/network/netmidid'
lib = service / 'rtpmidi'
driver = tree / 'workbench/devs/camd/common'
parts = 'rtpmidi sender receiver timing applemidi session peers ports clock'.split()
run(base + ['-DNETMIDI_SERVICE', '-I' + str(service / 'include'), '-I' + str(lib / 'include'), '-I' + str(driver)] +
    [service / (p + '.c') for p in 'main adapters network config'.split()] +
    [lib / (p + '.c') for p in parts] + ['-o', out / 'netmidid'], 'cross-service')
for name, defines in [('applemidi', []), ('networkmidi2', ['-DNETMIDI_DRIVER_NETWORKMIDI2'])]:
    run(base + defines + [driver / 'netmididriver.c', '-o', out / name], 'cross-' + name)
legacy = [cc, '--sysroot', sdk, '-O2', '-Wall']
run(legacy + [tree / 'workbench/devs/camd/debugdriver/debugdriver.c', '-o', out / 'debugdriver'], 'cross-debugdriver')
run(legacy + [tree / 'arch/all-unix/devs/camd/hostmidi/hostmidi.c', '-nostartfiles', '-o', out / 'hostmidi'], 'cross-hostmidi')

run(['cc', '-O1', '-g', '-std=c99', '-Wall', '-Wextra', '-Werror', '-fsanitize=address,undefined',
     '-DNETMIDI_MIDI2', '-DNETMIDI_DISCOVERY', '-DNETMIDI_BROWSE',
     '-fno-omit-frame-pointer', '-I' + str(lib / 'include'), '-I' + str(root / 'include'),
     root / 'tests/protocol.c'] + [lib / (p + '.c') for p in parts] +
    [root / 'src/config.c', root / 'src/routes.c', '-o', out / 'protocol-test'], 'compile-protocol')
run([out / 'protocol-test'], 'protocol')

genmf = root / 'build-aros-linux/bin/linux-x86_64/tools/genmf.py'
for path in list((tree / 'workbench/devs/camd').rglob('mmakefile.src')) + list(service.rglob('mmakefile.src')) + list((tree / 'arch/all-unix/devs/camd').rglob('mmakefile.src')):
    relative = path.relative_to(tree)
    target = out / 'makefiles' / relative.parent / 'mmakefile'
    target.parent.mkdir(parents=True, exist_ok=True)
    run(['python3', genmf, tree / 'config/make.tmpl', path, target], 'genmf-' + str(relative.parent).replace('/', '-'))
hashes = {name: hashlib.sha256((out / name).read_bytes()).hexdigest() for name in ['netmidid', 'applemidi', 'networkmidi2', 'debugdriver', 'hostmidi']}
(out / 'sha256.json').write_text(json.dumps(hashes, indent=2) + '\n')
print(json.dumps(hashes, indent=2))
