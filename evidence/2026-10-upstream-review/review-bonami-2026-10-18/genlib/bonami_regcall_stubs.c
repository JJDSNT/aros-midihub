/*
    *** Automatically generated from '/home/jaime/aros-midihub/build/upstream-pr-prep/workbench/network/mdns/library/bonami.conf'. Edits will be lost. ***
    Copyright (C) 1995-2026, The AROS Development Team. All rights reserved.
*/
#ifdef  NOLIBINLINE
#undef  NOLIBINLINE
#endif  /* NOLIBINLINE */
#ifdef  NOLIBDEFINES
#undef  NOLIBDEFINES
#endif  /* NOLIBDEFINES */
#define NOLIBINLINE
#define NOLIBDEFINES
/* Be sure that the libbases are included in the stubs file */
#ifdef  __NOLIBBASE__
#undef  __NOLIBBASE__
#endif  /* __NOLIBBASE__ */
#ifdef  __BONAMI_NOLIBBASE__
#undef  __BONAMI_NOLIBBASE__
#endif  /* __BONAMI_NOLIBBASE__ */
#include <proto/bonami.h>
#include <stddef.h>

#include <aros/cpu.h>
#include <aros/genmodule.h>
#include <aros/libcall.h>
#include <aros/symbolsets.h>


LONG OpenMDNSEngine()
{
    return AROS_LC0(LONG, OpenMDNSEngine,\
                    struct Library *, __aros_getbase_BonamiBase(), 5, Bonami);
}

void CloseMDNSEngine()
{
    AROS_LC0NR(void, CloseMDNSEngine,\
                    struct Library *, __aros_getbase_BonamiBase(), 6, Bonami);
}

LONG RegisterServiceA(struct TagItem *tags)
{
    return AROS_LC1(LONG, RegisterServiceA,\
         AROS_LCA(struct TagItem *, tags, A0), \
                    struct Library *, __aros_getbase_BonamiBase(), 7, Bonami);
}

LONG UpdateServiceA(MDNSRegisterRef ref, struct TagItem *tags)
{
    return AROS_LC2(LONG, UpdateServiceA,\
         AROS_LCA(MDNSRegisterRef, ref, A0), \
         AROS_LCA(struct TagItem *, tags, A1), \
                    struct Library *, __aros_getbase_BonamiBase(), 8, Bonami);
}

void DeregisterService(MDNSRegisterRef ref)
{
    AROS_LC1NR(void, DeregisterService,\
         AROS_LCA(MDNSRegisterRef, ref, A0), \
                    struct Library *, __aros_getbase_BonamiBase(), 9, Bonami);
}

LONG BrowseServiceTypeA(STRPTR type, struct Hook * hook, struct TagItem * tags)
{
    return AROS_LC3(LONG, BrowseServiceTypeA,\
         AROS_LCA(STRPTR, type, A0), \
         AROS_LCA(struct Hook *, hook, A1), \
         AROS_LCA(struct TagItem *, tags, A2), \
                    struct Library *, __aros_getbase_BonamiBase(), 10, Bonami);
}

void StopBrowse(MDNSBrowseRef ref)
{
    AROS_LC1NR(void, StopBrowse,\
         AROS_LCA(MDNSBrowseRef, ref, A0), \
                    struct Library *, __aros_getbase_BonamiBase(), 11, Bonami);
}

LONG ResolveServiceA(STRPTR name, STRPTR type, struct Hook * hook, struct TagItem * tags)
{
    return AROS_LC4(LONG, ResolveServiceA,\
         AROS_LCA(STRPTR, name, A0), \
         AROS_LCA(STRPTR, type, A1), \
         AROS_LCA(struct Hook *, hook, A2), \
         AROS_LCA(struct TagItem *, tags, A3), \
                    struct Library *, __aros_getbase_BonamiBase(), 12, Bonami);
}

void StopResolve(MDNSResolveRef ref)
{
    AROS_LC1NR(void, StopResolve,\
         AROS_LCA(MDNSResolveRef, ref, A0), \
                    struct Library *, __aros_getbase_BonamiBase(), 13, Bonami);
}

LONG MakeTXTRecordA(struct TagItem * tags, APTR * record, ULONG * recordLen)
{
    return AROS_LC3(LONG, MakeTXTRecordA,\
         AROS_LCA(struct TagItem *, tags, A0), \
         AROS_LCA(APTR *, record, A1), \
         AROS_LCA(ULONG *, recordLen, A2), \
                    struct Library *, __aros_getbase_BonamiBase(), 14, Bonami);
}

void FreeTXTRecord(APTR record)
{
    AROS_LC1NR(void, FreeTXTRecord,\
         AROS_LCA(APTR, record, A0), \
                    struct Library *, __aros_getbase_BonamiBase(), 15, Bonami);
}

LONG GetMDNSStatusA(struct TagItem * tags)
{
    return AROS_LC1(LONG, GetMDNSStatusA,\
         AROS_LCA(struct TagItem *, tags, A0), \
                    struct Library *, __aros_getbase_BonamiBase(), 16, Bonami);
}

LONG InquiryFromNIPCTagsA(struct Hook * hook, ULONG maxTime, ULONG maxResponses, struct TagItem * tags)
{
    return AROS_LC4(LONG, InquiryFromNIPCTagsA,\
         AROS_LCA(struct Hook *, hook, A0), \
         AROS_LCA(ULONG, maxTime, D0), \
         AROS_LCA(ULONG, maxResponses, D1), \
         AROS_LCA(struct TagItem *, tags, A1), \
                    struct Library *, __aros_getbase_BonamiBase(), 17, Bonami);
}

LONG PublishNIPCEntitiesA(struct TagItem * tags)
{
    return AROS_LC1(LONG, PublishNIPCEntitiesA,\
         AROS_LCA(struct TagItem *, tags, A0), \
                    struct Library *, __aros_getbase_BonamiBase(), 18, Bonami);
}

void UnpublishNIPCEntitiesA()
{
    AROS_LC0NR(void, UnpublishNIPCEntitiesA,\
                    struct Library *, __aros_getbase_BonamiBase(), 19, Bonami);
}
