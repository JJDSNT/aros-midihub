/*
    *** Automatically generated from '/home/jaime/aros-midihub/build/upstream-pr-prep/workbench/network/mdns/library/bonami.conf'. Edits will be lost. ***
    Copyright (C) 1995-2026, The AROS Development Team. All rights reserved.
*/
/* For comments and explanation of generated code look in writestart.c source code
   of the genmodule program */
#define MODULE_START_INTERNAL

#include <exec/types.h>
#include <exec/libraries.h>
#include <exec/resident.h>
#include <aros/libcall.h>
#include <aros/asmcall.h>
#include <aros/symbolsets.h>
#include <aros/genmodule.h>
#include <dos/dos.h>

#include "bonami_libdefs.h"


#undef SysBase
#undef OOPBase
#undef UtilityBase

#include <proto/exec.h>
#include <proto/task.h>
#include <proto/alib.h>

#include <utility/tagitem.h>
#include <bonami/mdns.h>
#ifndef GM_SEGLIST_FIELD
static BPTR __attribute__((unused)) GM_UNIQUENAME(seglist);
#define GM_SEGLIST_FIELD(LIBBASE) (GM_UNIQUENAME(seglist))
#endif
#define LIBBASESIZE (sizeof(LIBBASETYPE) + sizeof(struct Library *)*0)
AROS_LD0(LONG, OpenMDNSEngine,
         LIBBASETYPEPTR, BonamiBase, 5, Bonami
);
AROS_LD0(void, CloseMDNSEngine,
         LIBBASETYPEPTR, BonamiBase, 6, Bonami
);
AROS_LD1(LONG, RegisterServiceA,
         AROS_LDA(struct TagItem *, tags, A0),
         LIBBASETYPEPTR, BonamiBase, 7, Bonami
);
AROS_LD2(LONG, UpdateServiceA,
         AROS_LDA(MDNSRegisterRef, ref, A0),
         AROS_LDA(struct TagItem *, tags, A1),
         LIBBASETYPEPTR, BonamiBase, 8, Bonami
);
AROS_LD1(void, DeregisterService,
         AROS_LDA(MDNSRegisterRef, ref, A0),
         LIBBASETYPEPTR, BonamiBase, 9, Bonami
);
AROS_LD3(LONG, BrowseServiceTypeA,
         AROS_LDA(STRPTR, type, A0),
         AROS_LDA(struct Hook *, hook, A1),
         AROS_LDA(struct TagItem *, tags, A2),
         LIBBASETYPEPTR, BonamiBase, 10, Bonami
);
AROS_LD1(void, StopBrowse,
         AROS_LDA(MDNSBrowseRef, ref, A0),
         LIBBASETYPEPTR, BonamiBase, 11, Bonami
);
AROS_LD4(LONG, ResolveServiceA,
         AROS_LDA(STRPTR, name, A0),
         AROS_LDA(STRPTR, type, A1),
         AROS_LDA(struct Hook *, hook, A2),
         AROS_LDA(struct TagItem *, tags, A3),
         LIBBASETYPEPTR, BonamiBase, 12, Bonami
);
AROS_LD1(void, StopResolve,
         AROS_LDA(MDNSResolveRef, ref, A0),
         LIBBASETYPEPTR, BonamiBase, 13, Bonami
);
AROS_LD3(LONG, MakeTXTRecordA,
         AROS_LDA(struct TagItem *, tags, A0),
         AROS_LDA(APTR *, record, A1),
         AROS_LDA(ULONG *, recordLen, A2),
         LIBBASETYPEPTR, BonamiBase, 14, Bonami
);
AROS_LD1(void, FreeTXTRecord,
         AROS_LDA(APTR, record, A0),
         LIBBASETYPEPTR, BonamiBase, 15, Bonami
);
AROS_LD1(LONG, GetMDNSStatusA,
         AROS_LDA(struct TagItem *, tags, A0),
         LIBBASETYPEPTR, BonamiBase, 16, Bonami
);
AROS_LD4(LONG, InquiryFromNIPCTagsA,
         AROS_LDA(struct Hook *, hook, A0),
         AROS_LDA(ULONG, maxTime, D0),
         AROS_LDA(ULONG, maxResponses, D1),
         AROS_LDA(struct TagItem *, tags, A1),
         LIBBASETYPEPTR, BonamiBase, 17, Bonami
);
AROS_LD1(LONG, PublishNIPCEntitiesA,
         AROS_LDA(struct TagItem *, tags, A0),
         LIBBASETYPEPTR, BonamiBase, 18, Bonami
);
AROS_LD0(void, UnpublishNIPCEntitiesA,
         LIBBASETYPEPTR, BonamiBase, 19, Bonami
);

extern const char GM_UNIQUENAME(End)[];
extern const APTR GM_UNIQUENAME(FuncTable)[];
struct InitTable
{
    IPTR              Size;
    const APTR       *FuncTable;
    struct DataTable *DataTable;
    APTR              InitLibTable;
};
static const struct InitTable GM_UNIQUENAME(InitTable);

extern const char GM_UNIQUENAME(LibName)[];
extern const char GM_UNIQUENAME(LibID)[];
extern const char GM_UNIQUENAME(Copyright)[];

#define __freebase(LIBBASE)\
do {\
    UWORD negsize, possize;\
    UBYTE *negptr = (UBYTE *)LIBBASE;\
    negsize = ((struct Library *)LIBBASE)->lib_NegSize;\
    negptr -= negsize;\
    possize = ((struct Library *)LIBBASE)->lib_PosSize;\
    FreeMem (negptr, negsize+possize);\
} while(0)

AROS_UFP3 (LIBBASETYPEPTR, GM_UNIQUENAME(InitLib),
    AROS_UFPA(LIBBASETYPEPTR, LIBBASE, D0),
    AROS_UFPA(BPTR, segList, A0),
    AROS_UFPA(struct ExecBase *, sysBase, A6)
);
AROS_LD1(BPTR, GM_UNIQUENAME(ExpungeLib),
    AROS_LDA(LIBBASETYPEPTR, extralh, D0),
    LIBBASETYPEPTR, LIBBASE, 3, Bonami
);

__section(".text.romtag") struct Resident const GM_UNIQUENAME(ROMTag) =
{
    RTC_MATCHWORD,
    (struct Resident *)&GM_UNIQUENAME(ROMTag),
    (APTR)&GM_UNIQUENAME(End),
    RESIDENTFLAGS,
    VERSION_NUMBER,
    NT_LIBRARY,
    RESIDENTPRI,
    (CONST_STRPTR)&GM_UNIQUENAME(LibName)[0],
    (CONST_STRPTR)&GM_UNIQUENAME(LibID)[6],
    (APTR)&GM_UNIQUENAME(InitTable)
};

__section(".text.romtag") static struct InitTable const GM_UNIQUENAME(InitTable) =
{
    LIBBASESIZE,
    &GM_UNIQUENAME(FuncTable)[0],
    NULL,
    (APTR)GM_UNIQUENAME(InitLib)
};

#if defined(MOD_NAME_STRING)
__section(".text.romtag") const char GM_UNIQUENAME(LibName)[] = MOD_NAME_STRING;
#endif
#if defined(VERSION_STRING)
__section(".text.romtag") const char GM_UNIQUENAME(LibID)[] = VERSION_STRING;
#endif
#if defined(COPYRIGHT_STRING)
__section(".text.romtag") const char GM_UNIQUENAME(Copyright)[] = COPYRIGHT_STRING;
#endif

THIS_PROGRAM_HANDLES_SYMBOLSET(INIT)
THIS_PROGRAM_HANDLES_SYMBOLSET(EXIT)
DECLARESET(INIT)
DECLARESET(EXIT)
THIS_PROGRAM_HANDLES_SYMBOLSET(PROGRAM_ENTRIES)
DECLARESET(PROGRAM_ENTRIES)
THIS_PROGRAM_HANDLES_SYMBOLSET(CTORS)
THIS_PROGRAM_HANDLES_SYMBOLSET(DTORS)
DECLARESET(CTORS)
DECLARESET(DTORS)
THIS_PROGRAM_HANDLES_SYMBOLSET(INIT_ARRAY)
THIS_PROGRAM_HANDLES_SYMBOLSET(FINI_ARRAY)
DECLARESET(INIT_ARRAY)
DECLARESET(FINI_ARRAY)
THIS_PROGRAM_HANDLES_SYMBOLSET(INITLIB)
THIS_PROGRAM_HANDLES_SYMBOLSET(EXPUNGELIB)
DECLARESET(INITLIB)
DECLARESET(EXPUNGELIB)
THIS_PROGRAM_HANDLES_SYMBOLSET(LIBS)
DECLARESET(LIBS)
THIS_PROGRAM_HANDLES_SYMBOLSET(OPENLIB)
THIS_PROGRAM_HANDLES_SYMBOLSET(CLOSELIB)
DECLARESET(OPENLIB)
DECLARESET(CLOSELIB)

static const struct __aros_libinit_sets GM_UNIQUENAME(InitSets) =
{
    SETNAME(LIBS),
    NULL,
    SETNAME(INIT),
    NULL,
    SETNAME(CTORS),
    SETNAME(INIT_ARRAY),
    SETNAME(INITLIB),
    SETNAME(EXPUNGELIB),
    SETNAME(FINI_ARRAY),
    SETNAME(DTORS),
    SETNAME(EXIT),
    NULL
};

extern const LONG __aros_libreq_SysBase __attribute__((weak));

AROS_UFH3 (LIBBASETYPEPTR, GM_UNIQUENAME(InitLib),
    AROS_UFHA(LIBBASETYPEPTR, LIBBASE, D0),
    AROS_UFHA(BPTR, segList, A0),
    AROS_UFHA(struct ExecBase *, sysBase, A6)
)
{
    AROS_USERFUNC_INIT

    int ok;
    struct ExecBase *SysBase = sysBase;

    if (!SysBase || SysBase->LibNode.lib_Version < __aros_libreq_SysBase)
        return NULL;

#ifdef GM_OOPBASE_FIELD
    GM_OOPBASE_FIELD(LIBBASE) = OpenLibrary("oop.library",0);
    if (GM_OOPBASE_FIELD(LIBBASE) == NULL)
        return NULL;
#endif

#ifdef GM_SYSBASE_FIELD
    GM_SYSBASE_FIELD(LIBBASE) = (APTR)SysBase;
#endif

#if defined(REVISION_NUMBER)
    ((struct Library *)LIBBASE)->lib_Revision = REVISION_NUMBER;
#endif
    GM_SEGLIST_FIELD(LIBBASE) = segList;
    ok = set_libinit(&GM_UNIQUENAME(InitSets), LIBBASE);

    if (!ok)
    {

        __freebase(LIBBASE);
        return NULL;
    }
    else
    {
        return  LIBBASE;
    }

    AROS_USERFUNC_EXIT
}

AROS_LH1 (LIBBASETYPEPTR, GM_UNIQUENAME(OpenLib),
    AROS_LHA (ULONG, version, D0),
    LIBBASETYPEPTR, LIBBASE, 1, Bonami
)
{
    AROS_LIBFUNC_INIT

    if ( set_call_libfuncs(SETNAME(OPENLIB), 1, 1, LIBBASE) )
    {
        ((struct Library *)LIBBASE)->lib_OpenCnt++;
        ((struct Library *)LIBBASE)->lib_Flags &= ~LIBF_DELEXP;
        return LIBBASE;
    }

    return NULL;

    AROS_LIBFUNC_EXIT
}

AROS_LH0 (BPTR, GM_UNIQUENAME(CloseLib),
    LIBBASETYPEPTR, LIBBASE, 2, Bonami
)
{
    AROS_LIBFUNC_INIT

    ((struct Library *)LIBBASE)->lib_OpenCnt--;
    set_call_libfuncs(SETNAME(CLOSELIB), -1, 0, LIBBASE);
    if
    (
        (((struct Library *)LIBBASE)->lib_OpenCnt == 0)
        && (((struct Library *)LIBBASE)->lib_Flags & LIBF_DELEXP)
    )
    {
        return AROS_LC1(BPTR, GM_UNIQUENAME(ExpungeLib),
                   AROS_LCA(LIBBASETYPEPTR, LIBBASE, D0),
                   LIBBASETYPEPTR, LIBBASE, 3, Bonami
        );
    }

    return BNULL;

    AROS_LIBFUNC_EXIT
}

AROS_LH1 (BPTR, GM_UNIQUENAME(ExpungeLib),
    AROS_LHA(LIBBASETYPEPTR, extralh, D0),
    LIBBASETYPEPTR, LIBBASE, 3, Bonami
)
{
    AROS_LIBFUNC_INIT

#ifdef GM_SYSBASE_FIELD
    struct ExecBase *SysBase = (struct ExecBase *)GM_SYSBASE_FIELD(LIBBASE);
#endif

    if ( ((struct Library *)LIBBASE)->lib_OpenCnt == 0 )
    {
        BPTR seglist = GM_SEGLIST_FIELD(LIBBASE);

        if(!set_call_libfuncs(SETNAME(EXPUNGELIB), -1, 1, LIBBASE))
        {
            ((struct Library *)LIBBASE)->lib_Flags |= LIBF_DELEXP;
            return BNULL;
        }

        Remove((struct Node *)LIBBASE);

        set_libexpunge(&GM_UNIQUENAME(InitSets), LIBBASE);
#ifdef GM_OOPBASE_FIELD
        CloseLibrary((struct Library *)GM_OOPBASE_FIELD(LIBBASE));
#endif

        __freebase(LIBBASE);

        return seglist;
    }

    ((struct Library *)LIBBASE)->lib_Flags |= LIBF_DELEXP;

    return BNULL;

    AROS_LIBFUNC_EXIT
}

AROS_LH0 (LIBBASETYPEPTR, GM_UNIQUENAME(ExtFuncLib),
    LIBBASETYPEPTR, LIBBASE, 4, Bonami
)
{
    AROS_LIBFUNC_INIT
    return NULL;
    AROS_LIBFUNC_EXIT
}

DEFINESET(INIT)
DEFINESET(EXIT)
DEFINESET(CTORS)
DEFINESET(DTORS)
DEFINESET(INIT_ARRAY)
DEFINESET(FINI_ARRAY)
DEFINESET(INITLIB)
DEFINESET(EXPUNGELIB)
DEFINESET(OPENLIB)
DEFINESET(CLOSELIB)


__section(".text.romtag") const APTR GM_UNIQUENAME(FuncTable)[]=
{
    &AROS_SLIB_ENTRY(GM_UNIQUENAME(OpenLib),Bonami,1),
    &AROS_SLIB_ENTRY(GM_UNIQUENAME(CloseLib),Bonami,2),
    &AROS_SLIB_ENTRY(GM_UNIQUENAME(ExpungeLib),Bonami,3),
    &AROS_SLIB_ENTRY(GM_UNIQUENAME(ExtFuncLib),Bonami,4),
    /* Version 41 */
    &AROS_SLIB_ENTRY(OpenMDNSEngine,Bonami,5),
    &AROS_SLIB_ENTRY(CloseMDNSEngine,Bonami,6),
    &AROS_SLIB_ENTRY(RegisterServiceA,Bonami,7),
    &AROS_SLIB_ENTRY(UpdateServiceA,Bonami,8),
    &AROS_SLIB_ENTRY(DeregisterService,Bonami,9),
    &AROS_SLIB_ENTRY(BrowseServiceTypeA,Bonami,10),
    &AROS_SLIB_ENTRY(StopBrowse,Bonami,11),
    &AROS_SLIB_ENTRY(ResolveServiceA,Bonami,12),
    &AROS_SLIB_ENTRY(StopResolve,Bonami,13),
    &AROS_SLIB_ENTRY(MakeTXTRecordA,Bonami,14),
    &AROS_SLIB_ENTRY(FreeTXTRecord,Bonami,15),
    &AROS_SLIB_ENTRY(GetMDNSStatusA,Bonami,16),
    &AROS_SLIB_ENTRY(InquiryFromNIPCTagsA,Bonami,17),
    &AROS_SLIB_ENTRY(PublishNIPCEntitiesA,Bonami,18),
    &AROS_SLIB_ENTRY(UnpublishNIPCEntitiesA,Bonami,19),
    (void *)-1
};
