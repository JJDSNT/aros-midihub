from pathlib import Path
import shutil
import subprocess
import sys

root = Path('/home/jaime/aros-midihub')
tree = Path(sys.argv[1]).resolve()
out = Path(sys.argv[2]).resolve()
out.mkdir(exist_ok=True)
sdk = Path('/home/jaime/aros-build-amiga-m68k/bin/amiga-m68k/AROS/Developer')
genmf = root / 'build-aros-linux/bin/linux-x86_64/tools/genmf.py'
cc = Path('/home/jaime/aros-build-emu68-m68k/bin/linux-x86_64/tools/crosstools/m68k-aros-gcc')
includes = out / 'include'
for name in ['proto', 'clib', 'defines', 'inline']:
    (includes / name).mkdir(parents=True, exist_ok=True)
    (out / 'make-build/gen/workbench/network/mdns/library/bonami/include' / name).mkdir(parents=True, exist_ok=True)
    (out / 'make-build/gen/workbench/libs/camd/camd/include' / name).mkdir(parents=True, exist_ok=True)
    (out / 'make-build/AROS/Developer/include' / name).mkdir(parents=True, exist_ok=True)
(includes / 'midi').mkdir(parents=True, exist_ok=True)
shutil.copy2(tree / 'compiler/include/midi/camd.h', includes / 'midi/camd.h')
(out / 'make-build/gen/compiler/libinit').mkdir(parents=True, exist_ok=True)
shutil.copy2(Path('/home/jaime/aros-build-amiga-m68k/bin/amiga-m68k/gen/compiler/libinit/libentry.o'),
             out / 'make-build/gen/compiler/libinit/libentry.o')
for name in []:
    (includes / name).mkdir(exist_ok=True)
    for file in (tree / 'workbench/network/mdns/include' / name).iterdir():
        shutil.copy2(file, includes / name / file.name)
# Every install path make.cfg derives from AROSDIR, recomputed for the
# output tree: they are expanded with ':=' before our AROSDIR is set, and
# would otherwise point into the real build tree (derived_block).
mk = (tree / 'config/make.cfg.in').read_text().splitlines()
start = next(i for i, l in enumerate(mk) if l.startswith('AROSDIR '))
end = next(i for i, l in enumerate(mk) if l.startswith('AROS_CONTRIB_INCLUDES'))
derived = '\n'.join(l.replace('?=', ':=') for l in mk[start + 1:end + 1]
                     if l and not l.startswith('#') and not l.startswith(('ifneq', 'endif', 'AROS_LIB32')))
# Headers of the tree under test come before the SDK's.
for sub in ['workbench/network/mdns/include']:
    if (tree / sub).is_dir():
        shutil.copytree(tree / sub, includes, dirs_exist_ok=True)
config = f'''include $(SRCDIR)/config/aros.cfg
GENDIR := {out}/make-build/gen
OBJDIR := $(GENDIR)/$(CURDIR)
TARGETDIR := {out}/make-build
AROSDIR := {out}/make-build/AROS
{derived}
GENINCDIR := {includes}
AROS_SYSTEM := {out}/make-build/System
AROS_LIBRARIES := {out}/make-build/Libs
TARGET_CC := {cc}
AROS_CC := {cc}
TARGET_SYSROOT := --sysroot={sdk}
TARGET_LDFLAGS := -L{out}/current-lib -L{out}/make-build/AROS/Developer/lib
LDFLAGS := -L{out}/current-lib -L{out}/make-build/AROS/Developer/lib $(LDFLAGS)
TARGET_ISA_CFLAGS :=
TARGET_ISA_LDFLAGS :=
GENMODULE := {root}/build-aros-linux/bin/linux-x86_64/tools/genmodule
TARGET_CFLAGS := -O2 -Wno-volatile-register-var -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -Wno-pointer-sign -std=gnu99
TARGET_CPPFLAGS = -I{out}/current-include -I{includes} $(USER_INCLUDES) $(USER_CPPFLAGS)
TARGET_LTO :=
TARGET_FUNCINSTR :=
TARGET_COVERAGEINSTR :=
TARGET_STRIP := true
DEBUG := yes
'''
jobs = [tuple(j.split(':')) for j in sys.argv[3:]]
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
