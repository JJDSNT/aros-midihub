from pathlib import Path
import subprocess

root = Path('/home/jaime/aros-midihub')
tree = root / 'build/upstream-pr-prep'
out = root / 'build/review-layout-2026-10-18'
sdk = Path('/home/jaime/aros-build-netmidi-clean/bin/linux-x86_64/AROS/Developer')
genmf = root / 'build-aros-linux/bin/linux-x86_64/tools/genmf.py'
cc = root / 'build-aros-linux/bin/linux-x86_64/tools/crosstools/x86_64-aros-gcc'
isolated_sdk = out / 'make-sdk'
isolated_sdk.mkdir(exist_ok=True)
for item in sdk.iterdir():
    if item.name != 'lib' and not (isolated_sdk / item.name).exists():
        (isolated_sdk / item.name).symlink_to(item)
(isolated_sdk / 'lib').mkdir(exist_ok=True)
for item in (sdk / 'lib').iterdir():
    target = isolated_sdk / 'lib' / item.name
    if not target.exists() and not target.is_symlink():
        target.symlink_to(out / 'make-build/lib/librtpmidi.a' if item.name == 'librtpmidi.a' else item)

config = f'''include $(SRCDIR)/config/aros.cfg
GENDIR := {out}/make-build/gen
TARGETDIR := {out}/make-build
AROS_DEVS := {out}/make-build/Devs
AROS_SYSTEM := {out}/make-build/System
AROS_LIB := {out}/make-build/lib
TARGET_CC := {cc}
AROS_CC := {cc}
TARGET_SYSROOT := --sysroot={isolated_sdk}
TARGET_LDFLAGS := -L{out}/make-build/lib
TARGET_ISA_CFLAGS :=
TARGET_ISA_LDFLAGS :=
TARGET_CFLAGS := -O2 -Wall
TARGET_CPPFLAGS = $(USER_INCLUDES) $(USER_CPPFLAGS)
TARGET_LTO :=
TARGET_FUNCINSTR :=
TARGET_COVERAGEINSTR :=
TARGET_STRIP := true
DEBUG := yes
'''
jobs = [('workbench/network/netmidid/rtpmidi', 'linklibs-rtpmidi'),
        ('workbench/network/netmidid/netmidi2', 'linklibs-netmidi2'),
        ('workbench/devs/camd/applemidi', 'workbench-devs-camd-applemidi'),
        ('workbench/devs/camd/networkmidi2', 'workbench-devs-camd-networkmidi2'),
        ('workbench/devs/camd/debugdriver', 'workbench-devs-camd-debugdriver'),
        ('arch/all-unix/devs/camd/hostmidi', 'workbench-devs-camd-hostmidi-unix'),
        ('workbench/network/netmidid', 'workbench-network-netmidid')]
for directory, target in jobs:
    generated = out / 'makefiles' / directory / 'mmakefile'
    sources = tree
    if target == 'linklibs-netmidi2':
        sources = out / 'regenerated'
        for name in ['config', 'scripts', 'tools']:
            if not (sources / name).exists():
                (sources / name).symlink_to(tree / name)
        generated.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run(['python3', str(genmf), str(tree / 'config/make.tmpl'),
                        str(sources / directory / 'mmakefile.src'), str(generated)], check=True)
    wrapper = generated.with_name('validate.mk')
    wrapper.write_text(generated.read_text().replace('include $(SRCDIR)/config/aros.cfg', config, 1))
    command = ['make', '--no-print-directory', '-f', str(wrapper), target, 'TARGET=' + target,
               'TOP=' + str(root / 'build-aros-linux'), 'SRCDIR=' + str(sources), 'CURDIR=' + directory,
               'AROS_TARGET_ARCH=linux', 'AROS_TARGET_CPU=x86_64', 'AROS_HOST_ARCH=linux', 'AROS_HOST_CPU=x86_64']
    with (out / (target + '-make.log')).open('w') as log:
        result = subprocess.run(command, stdout=log, stderr=subprocess.STDOUT)
    if result.returncode:
        print((out / (target + '-make.log')).read_text())
        raise SystemExit(result.returncode)
    print('PASS generated make build:', target, flush=True)
