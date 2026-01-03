#ifdef FILE_PROLOG
**************************************************************************
*-  File:  nostrace.h - NOS tracing definitions.
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved.
*
*-  Description:
*       This file contains macros and data definitions related to
*       the high-speed event tracing facility.
*
*+  Revision History:
**************************************************************************
#endif

#ifndef EVENT_DECL
#define EVENT_DECL
#endif

#ifndef _NOSTRACE_H_DEFINED
#define _NOSTRACE_H_DEFINED 1

#if defined(__QNX4__) || defined(TEST_ON_NT)
#include <sys/trace.h>
#include <sys/tracecod.h>
#endif

typedef struct  {
    unsigned len ;
    unsigned code ;
    unsigned long ticks ;       /* time_t under QNX */
    unsigned short nano_ticks_high ;
} EVENT_HEADER ;

/*
 * event codes.  each transaction logged across the tracing interface
 * has one of these codes in it's header.
 */
#define EVC_TRBUF           1           /* trace buffer dump */
#define EVC_DEVCONFIG       2           /* device configuration */
#define EVC_CREATE_TASK     3           /* task creation */
#define EVC_DISK_WAIT       4           /* disk wait */
#define EVC_DISK_POST       5           /* disk post */
#define EVC_INT13           6           /* INT13H - BIOS disk I/O */
#define EVC_ASYNC_INPUT     7           /* async input */
#define EVC_DISCRETE_INPUT  8           /* discrete input */
#define EVC_RUN_TASK        9           /* request task to run */
#define EVC_START_TASK      10          /* start task slice */
#define EVC_END_TASK        11          /* end task slice */
#define EVC_FINISH_IO       12          /* finish I/O on device */
#define EVC_MH_SEND         13          /* MH send */
#define EVC_MH_RECV         14          /* mh receive */
#define EVC_LC_GENERIC      15          /* LC generic trace info */

#define EVC_NEVENTS         32          /* change TRACE.ASM if you raise this */
/*
 * event with codes >= EVC_NEVENTS cannot be disabled.
 */
#define EVC_FASTCON         0xfcfc      /* fast console output */

#define _ARCS_LC_TRACE_MAX_EVENT_LENGTH    512

#ifdef EVL

void vInsertTraceLog(int,int,...) ;
typedef int (*FMTFUNC)(void *,char *,...) ;

/*
 * logging function codes for vInsertTraceLog().
 */

#define _ARCS_TRACE_END     (-1)
#define _ARCS_TRACE_VARBUF  0
#define _ARCS_TRACE_WORD    1
#define _ARCS_TRACE_LONG    2

#define T_WORD(x)           _ARCS_TRACE_WORD,(unsigned short)(x)
#define T_LONG(x)           _ARCS_TRACE_LONG,(unsigned long)(x)
#define T_VARBUF(len,buf)   _ARCS_TRACE_VARBUF,(unsigned)(len),(void *)(buf)
#define T_END       (-1)

#define _SYNTONIC_ARCS      _TRACE_TEMPORARY    /* temp till get from QNX */
#define ARCS_LC_TRACE       (0<<8)

#endif

#endif
