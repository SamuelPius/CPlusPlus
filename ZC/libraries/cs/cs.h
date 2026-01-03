/* CS.H - Common services. */

#ifndef CS_H_DEFINED
#define CS_H_DEFINED

#include        "csconfig.h"

#include        <stdlib.h>
#include        <stdio.h>
#include        <time.h>
#include        <string.h>

#if defined(__linux__)
#define stricmp(a,b)  bCsStrMatch(a,b)
#endif

#if defined(CS_UNIX_IO) && (!defined(WNT))
#include        <sys/time.h>
#endif

#ifdef NOS
#include        <utime.h>
#endif

#if defined(I_UNIX)
#include        <unix.h>
#endif

#if defined(STRPACK)
#define PACKED __attribute__((packed))
#else
#define PACKED
#endif

#include        "cs_types.h"            /* ARCS type defs               */
#include        "cs_defs.h"             /* ARCS defines                 */
#include        "cs_msgs.h"             /* Common services message defs */
#include        "cs_io.h"               /* ARCS IO sub component        */
#include        "cs_text.h"             /* Language dependent text      */
#include        "csqueue.h"             /* Queueing definitions */
#include        "cs_lock.h"             /* Lock definitions */
#include        "mh_msgs.h"             /* MH message definitions */
#include        "cscompid.h"            /* Component definitions */
/**********************************************************************
 * component identification table
 **********************************************************************
 */

struct comp_table {
    COMP_ID CompId PACKED ;                 /* numeric component id             */
    CHAR    sMnemonic[3] PACKED ;           /* component mnemonic               */
    unsigned char uDbugEntryExit  PACKED ;  /* trace func entry and exit        */
    unsigned char uDbugDump       PACKED ;  /* debug dump active                */
    unsigned char uDbugComment    PACKED ;  /* debug comments active            */
};
#ifndef CS_INIT
extern struct comp_table CompIdTable[MAX_COMPONENTS];
#endif

extern UCHAR ucCsFlags1;

#include    "csextern.p"

#endif
