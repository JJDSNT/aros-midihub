from pathlib import Path
import re

root = Path('/home/jaime/aros-midihub')
tree = root / 'build/upstream-pr-prep/workbench/network/mdns'
original = root / 'build/review-bonami-2026-10-18/Bonami/Source/include'
header = (original / 'bonami/mdns.h').read_text()
header = header.replace('#define BONAMI_LIB_VERSION   40', '#define BONAMI_LIB_VERSION   41')
header = header.replace('/* STRPTR dns-sd txt blob */', '/* STRPTR, escaped space-separated TXT items */')
anchor = '/* GetMDNSStatusA output counters (ti_Data = ULONG *) */'
header = header.replace(anchor, '''/* AROS registration extensions; these values do not overlap upstream tags.
 * TXT items are separated by spaces; escape an item's space or backslash
 * with a backslash. Each decoded item becomes one DNS-SD TXT string. */
#define MDNS_HostAddr           (MDNS_Dummy + 14)  /* ULONG IPv4, network order */
#define MDNS_TimeToLive         (MDNS_Dummy + 17)  /* ULONG seconds, 1..4500 */

''' + anchor)
notice = '/* SPDX-License-Identifier: BSD-2-Clause\n * Copyright 2026 amigazen project\n * Copyright 2026 Jaime Dias\n */\n'
for name in ['bonami/mdns.h', 'bonami/nipc.h', 'bonami/bonami.h']:
    (tree / 'include' / name).write_text(notice + (header if name == 'bonami/mdns.h' else (original / name).read_text()))
path = tree / 'include/libraries/bonamibase.h'
path.write_text(path.read_text().replace('typedef APTR MDNSRegisterRef;', 'typedef APTR MDNSRegisterRef;\ntypedef APTR MDNSBrowseRef;\ntypedef APTR MDNSResolveRef;'))

functions = [
    ('LONG', 'BrowseServiceTypeA', [('STRPTR', 'type', 'A0'), ('struct Hook *', 'hook', 'A1'), ('struct TagItem *', 'tags', 'A2')]),
    ('void', 'StopBrowse', [('MDNSBrowseRef', 'ref', 'A0')]),
    ('LONG', 'ResolveServiceA', [('STRPTR', 'name', 'A0'), ('STRPTR', 'type', 'A1'), ('struct Hook *', 'hook', 'A2'), ('struct TagItem *', 'tags', 'A3')]),
    ('void', 'StopResolve', [('MDNSResolveRef', 'ref', 'A0')]),
    ('LONG', 'MakeTXTRecordA', [('struct TagItem *', 'tags', 'A0'), ('APTR *', 'record', 'A1'), ('ULONG *', 'recordLen', 'A2')]),
    ('void', 'FreeTXTRecord', [('APTR', 'record', 'A0')]),
    ('LONG', 'GetMDNSStatusA', [('struct TagItem *', 'tags', 'A0')]),
    ('LONG', 'InquiryFromNIPCTagsA', [('struct Hook *', 'hook', 'A0'), ('ULONG', 'maxTime', 'D0'), ('ULONG', 'maxResponses', 'D1'), ('struct TagItem *', 'tags', 'A1')]),
    ('LONG', 'PublishNIPCEntitiesA', [('struct TagItem *', 'tags', 'A0')]),
    ('void', 'UnpublishNIPCEntitiesA', []),
]
path = tree / 'library/bonami.conf'
conf = path.read_text().replace('version 41.0', 'version 41.1')
declarations = ''.join(f'{result} {name}(' + ', '.join(t + ' ' + n for t, n, reg in args) + ') (' + ','.join(reg for t, n, reg in args) + ')\n' for result, name, args in functions)
conf = conf.replace('##end functionlist', declarations + '##end functionlist')
path.write_text(conf)
source = notice + '''
/* Reserve upstream Bonami's remaining ABI slots until their engines are
 * implemented. These stubs never deliver hooks or take ownership of data. */
#include <exec/types.h>
#include <utility/hooks.h>
#include <aros/libcall.h>
#include "bonami_intern.h"

'''
for slot, (result, name, args) in enumerate(functions, 10):
    source += f'/*****************************************************************************\n\n    NAME */\n        AROS_LH{len(args)}({result}, {name},\n\n/*  SYNOPSIS */\n'
    for t, n, reg in args:
        source += f'        AROS_LHA({t}, {n}, {reg}),\n'
    source += f'''\n/*  LOCATION */
        struct BonamiIntern *, BonamiBase, {slot}, Bonami)

/*  FUNCTION
        Compatibility stub for the upstream Bonami ABI. This registration
        release does not implement this operation. No callback is invoked,
        output buffer modified, or memory/reference freed.

    RESULT
        {'MDNSERR_NOTREADY.' if result == 'LONG' else 'None; this call does nothing.'}

*****************************************************************************/
{{
    AROS_LIBFUNC_INIT
    (void)BonamiBase;
'''
    source += ''.join(f'    (void){n};\n' for t, n, reg in args)
    if result == 'LONG':
        source += '    return MDNSERR_NOTREADY;\n'
    source += '    AROS_LIBFUNC_EXIT\n}\n\n'
(tree / 'library/bonami_stubs.c').write_text(source)
path = tree / 'library/mmakefile.src'
path.write_text(path.read_text().replace('files="bonami_init bonami_api bonami_ipc"', 'files="bonami_init bonami_api bonami_ipc bonami_stubs"'))
print('Prepared public definitions and all 15 function slots; original Bonami headers preserved locally.')
