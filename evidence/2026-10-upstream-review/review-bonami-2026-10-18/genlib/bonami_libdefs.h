#ifndef _BONAMI_LIBDEFS_H
#define _BONAMI_LIBDEFS_H

#include <exec/types.h>

#define GM_UNIQUENAME(n) Bonami_ ## n
#define LIBBASE          BonamiBase
#define LIBBASETYPE      struct BonamiIntern
#define LIBBASETYPEPTR   struct BonamiIntern *
#define MOD_NAME_STRING  "bonami.library"
#define MOD_DATE_STRING  "18.10.2026"
#define MOD_VERS_STRING  "41.1"
#define VERSION_NUMBER   41
#define MAJOR_VERSION    41
#define REVISION_NUMBER  1
#define MINOR_VERSION    1
#define VERSION_STRING   "$VER: bonami.library 41.1 (18.10.2026)\r\n"
#define COPYRIGHT_STRING ""
#define LIBEND           GM_UNIQUENAME(End)
#define LIBFUNCTABLE     GM_UNIQUENAME(FuncTable)
#define RESIDENTPRI      0
#define RESIDENTFLAGS    RTF_COLDSTART|RTF_AUTOINIT
#define FUNCTIONS_COUNT  19
#include "bonami_intern.h"

#endif /* _BONAMI_LIBDEFS_H */
