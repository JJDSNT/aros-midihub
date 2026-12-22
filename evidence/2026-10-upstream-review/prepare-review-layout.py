from pathlib import Path
import subprocess

root = Path('/home/jaime/aros-midihub')
tree = root / 'build/upstream-pr-prep'

def git(*args):
    return subprocess.check_output(['git', '-C', str(tree), *args], text=True)

def read(ref, path):
    return subprocess.check_output(['git', '-C', str(tree), 'show', f'{ref}:{path}'])

def write(path, data):
    dest = tree / path
    dest.parent.mkdir(parents=True, exist_ok=True)
    dest.write_bytes(data.encode() if isinstance(data, str) else data)

def copy_tree(ref, old, new):
    paths = git('ls-tree', '-r', '--name-only', ref, old).splitlines()
    assert paths, (ref, old)
    for path in paths:
        write(new + path[len(old):], read(ref, path))

def commit(message):
    git('add', '--all')
    git('diff', '--cached', '--check')
    git('commit', '-m', message)
    print(git('log', '-1', '--oneline').strip(), flush=True)

def parent(drivers):
    return ('include $(SRCDIR)/config/aros.cfg\n\n'
            '#MM- workbench-devs-complete : workbench-devs-camd\n'
            '#MM- workbench-devs-camd : ' + ' \\\n#MM      '.join('workbench-devs-camd-' + d for d in drivers) + '\n')

def prepare_drivers():
    git('switch', '-c', 'review/layout-drivers', 'upstream/master')
    write('workbench/devs/camd/debugdriver/debugdriver.c', read('HEAD', 'workbench/devs/midi/debugdriver.c'))
    debug = read('HEAD', 'workbench/devs/midi/mmakefile.src').decode()
    debug = debug.replace('#MM- workbench-devs-complete : workbench-devs-midi\n', '')
    debug = debug.replace('workbench-devs-midi', 'workbench-devs-camd-debugdriver')
    write('workbench/devs/camd/debugdriver/mmakefile.src', debug)
    write('workbench/devs/camd/mmakefile.src', parent(['debugdriver']))
    copy_tree('HEAD', 'arch/all-unix/devs/midi/', 'arch/all-unix/devs/camd/hostmidi/')
    host = tree / 'arch/all-unix/devs/camd/hostmidi/mmakefile.src'
    host.write_text(host.read_text().replace('workbench-devs-hostmidi-unix', 'workbench-devs-camd-hostmidi-unix'))
    git('rm', '-r', 'workbench/devs/midi', 'arch/all-unix/devs/midi')
    ignore = tree / '.gitignore'
    ignore.write_text(ignore.read_text().replace('/arch/all-unix/devs/midi/', '/arch/all-unix/devs/camd/hostmidi/').replace('/workbench/devs/midi/', '/workbench/devs/camd/debugdriver/'))
    commit('camd: group debugdriver and Unix hostmidi under devs/camd')
    copy_tree('fork/netmidi-drivers', 'workbench/devs/midi/netmidi/', 'workbench/devs/camd/common/')
    (tree / 'workbench/devs/camd/common/mmakefile.src').unlink()
    write('workbench/devs/camd/mmakefile.src', parent(['debugdriver', 'applemidi', 'networkmidi2']))
    for driver in ('applemidi', 'networkmidi2'):
        content = ('include $(SRCDIR)/config/aros.cfg\n\n'
                   f'#MM workbench-devs-camd-{driver} : includes linklibs\n\n'
                   f'%build_prog mmake=workbench-devs-camd-{driver} \\\n    progname={driver} targetdir=$(AROS_DEVS)/Midi \\\n    files=../common/netmididriver')
        if driver == 'networkmidi2':
            content += ' \\\n    cppflags="-DNETMIDI_DRIVER_NETWORKMIDI2"'
        write(f'workbench/devs/camd/{driver}/mmakefile.src', content + '\n\n%common\n')
    with (tree / '.gitignore').open('a') as out:
        out.write('\n# CAMD subsystem build files\n/workbench/devs/camd/mmakefile\n/workbench/devs/camd/applemidi/mmakefile\n/workbench/devs/camd/networkmidi2/mmakefile\n')
    commit('camd: add network MIDI drivers in separate subsystem directories')

def prepare_library(branch, source, library):
    git('switch', '-c', branch, source)
    old = f'workbench/network/netmidi/{library}'
    new = f'workbench/network/netmidid/{library}'
    (tree / new).parent.mkdir(parents=True, exist_ok=True)
    git('mv', old, new)
    makefile = tree / new / 'mmakefile.src'
    makefile.write_text(''.join(line for line in makefile.read_text().splitlines(True)
                                if not line.startswith('#MM- workbench-network')))
    commit(f'{library}: keep the link library under its netmidid consumer')

def prepare_sessions():
    git('switch', '-c', 'review/layout-sessions', 'review/layout-rtpmidi')
    copy_tree('fork/review/applemidi-sessions', 'workbench/network/netmidi/rtpmidi/', 'workbench/network/netmidid/rtpmidi/')
    makefile = tree / 'workbench/network/netmidid/rtpmidi/mmakefile.src'
    makefile.write_text(''.join(line for line in makefile.read_text().splitlines(True)
                                if not line.startswith('#MM- workbench-network')))
    commit('rtpmidi: add AppleMIDI sessions, peers and clock sync')

def prepare_service():
    git('switch', '-c', 'review/layout-service', 'review/layout-drivers')
    git('merge', '--no-edit', 'review/layout-sessions')
    copy_tree('fork/review/netmidid-service', 'workbench/network/netmidi/netmidid/', 'workbench/network/netmidid/')
    makefile = tree / 'workbench/network/netmidid/mmakefile.src'
    makefile.write_text(makefile.read_text().replace('$(CURDIR)/../rtpmidi/include', '$(CURDIR)/rtpmidi/include').replace('workbench/devs/midi/netmidi', 'workbench/devs/camd/common').replace('#MM- workbench-network-netmidi :', '#MM- workbench-network :'))
    commit('netmidid: connect AppleMIDI sessions to CAMD ports')

if __name__ == '__main__':
    prepare_drivers()
    prepare_library('review/layout-rtpmidi', 'fork/netmidi-rtpmidi', 'rtpmidi')
    prepare_library('review/layout-netmidi2', 'fork/netmidi-ump', 'netmidi2')
    prepare_sessions()
    prepare_service()
