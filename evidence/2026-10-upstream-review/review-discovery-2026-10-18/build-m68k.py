from pathlib import Path
import shutil
import subprocess

root = Path('/home/jaime/aros-midihub')
tree = root / 'build/upstream-pr-prep'
out = root / 'build/review-discovery-2026-10-18/m68k'
out.mkdir(exist_ok=True)
sdk = Path('/home/jaime/aros-build-amiga-m68k/bin/amiga-m68k/AROS/Developer')
genmf = root / 'build-aros-linux/bin/linux-x86_64/tools/genmf.py'
cc = Path('/home/jaime/aros-build-emu68-m68k/bin/linux-x86_64/tools/crosstools/m68k-aros-gcc')
includes = out / 'include'
for name in ['proto', 'clib', 'defines', 'inline']:
    (includes / name).mkdir(parents=True, exist_ok=True)
    (out / 'make-build/gen/workbench/network/mdns/library/bonami/include' / name).mkdir(parents=True, exist_ok=True)
    (out / 'make-build/AROS/Developer/include' / name).mkdir(parents=True, exist_ok=True)
(out / 'make-build/gen/compiler/libinit').mkdir(parents=True, exist_ok=True)
shutil.copy2(Path('/home/jaime/aros-build-amiga-m68k/bin/amiga-m68k/gen/compiler/libinit/libentry.o'),
             out / 'make-build/gen/compiler/libinit/libentry.o')
for name in ['bonami', 'libraries']:
    (includes / name).mkdir(exist_ok=True)
    for file in (tree / 'workbench/network/mdns/include' / name).iterdir():
        shutil.copy2(file, includes / name / file.name)
config = f'''include $(SRCDIR)/config/aros.cfg
GENDIR := {out}/make-build/gen
OBJDIR := $(GENDIR)/$(CURDIR)
TARGETDIR := {out}/make-build
AROSDIR := {out}/make-build/AROS
GENINCDIR := {includes}
AROS_SYSTEM := {out}/make-build/System
AROS_LIBRARIES := {out}/make-build/Libs
TARGET_CC := {cc}
AROS_CC := {cc}
TARGET_SYSROOT := --sysroot={sdk}
TARGET_LDFLAGS :=
TARGET_ISA_CFLAGS :=
TARGET_ISA_LDFLAGS :=
GENMODULE := {root}/build-aros-linux/bin/linux-x86_64/tools/genmodule
TARGET_CFLAGS := -O2 -Wno-volatile-register-var -Wall -Wextra -Werror -Wno-unused-parameter -Wno-missing-field-initializers -Wno-pointer-sign -std=gnu99
TARGET_CPPFLAGS = -I{includes} $(USER_INCLUDES) $(USER_CPPFLAGS)
TARGET_LTO :=
TARGET_FUNCINSTR :=
TARGET_COVERAGEINSTR :=
TARGET_STRIP := true
DEBUG := yes
'''
jobs = [('workbench/network/mdns/library', 'workbench-network-mdns-bonami'),
        ('workbench/network/mdns', 'workbench-network-mdnsd')]
for directory, target in jobs:
    generated = out / 'makefiles' / directory / 'mmakefile'
    generated.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(['python3', str(genmf), str(tree / 'config/make.tmpl'),
                    str(tree / directory / 'mmakefile.src'), str(generated)], check=True)
    wrapper = generated.with_name('validate.mk')
    wrapper.write_text(generated.read_text().replace('include $(SRCDIR)/config/aros.cfg', config, 1))
    command = ['make', '--no-print-directory', '-f', str(wrapper), target, 'TARGET=' + target,
               'TOP=/home/jaime/aros-build-amiga-m68k', 'SRCDIR=' + str(tree), 'CURDIR=' + directory,
               'AROS_TARGET_ARCH=amiga', 'AROS_TARGET_CPU=m68k', 'AROS_HOST_ARCH=linux', 'AROS_HOST_CPU=x86_64',
               'GENMODULE_DEPS=']
    with (out / (target + '-make.log')).open('w') as log:
        result = subprocess.run(command, stdout=log, stderr=subprocess.STDOUT)
    if result.returncode:
        print((out / (target + '-make.log')).read_text())
        raise SystemExit(result.returncode)
    print('PASS generated make build:', target, flush=True)
