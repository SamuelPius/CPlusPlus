#ifdef FILE_PROLOG
**************************************************************************
*-  File:cs_types.h - ARCS typdef definitions.
**************************************************************************
*   Copyright (c) 1996 Science Applications International Corporation
*   All rights reserved.
*
*-  Description:
*       The ARCS typedef definitions for the Common Services Modules.  It
*       shall be included as part of Common Services and available to all
*       components of the system.  
*
*+  Revision History:
*          Feb-1996 J. Jerpseth -- Update for Alpha Based Products
**************************************************************************
#endif

#ifndef _CS_TYPES_H_DEFINED
#define _CS_TYPES_H_DEFINED

#if !defined(PACKED)
#define PACKED
#endif

#ifdef VMS
#include <types.h>
#else
#include <sys/types.h>
#endif
#if defined(SYS_SELECT)
#include <sys/select.h>
#endif

#include <time.h>

typedef short                   INT16 ;
#if !defined(WNT)
/*
 * conflict under NT resolved by INT16 definition.  applications do not
 * include <windows.h> so there is no problem except in CS.  still though, we
 * should ultimately convert to INT16 which is more descriptive anyway.
 */
typedef short                   WORD ;
#endif
typedef unsigned short          UWORD ;
typedef long                    LONGWORD ;
typedef unsigned long           ULONGWORD ;
typedef char                    CHAR ;
typedef unsigned char           UCHAR ;
typedef unsigned char           FLAG ;
typedef unsigned char           BOOLEAN ;
typedef int                     CS_FILE ;
typedef UWORD                   DESTID ;
typedef char            TIME_OFFSETS ;

typedef struct {
    LONGWORD lInteger ;
    LONGWORD lFrac ;
} CS_FLOAT_NUMBER ;


typedef struct {
    DESTID Destination PACKED ;
    DESTID Source PACKED ;
} CS_LINK_ID;

/*
 * TFM related definitions.  used only by TFM and TFM-aware applications.
 */
typedef LONGWORD    TF_POSITION ;
#define MHTFM_POSITION_UNKNOWN ((TF_POSITION)-1)

typedef struct  {
    CS_LINK_ID  Id PACKED ;
    ULONGWORD   ulSequence PACKED ;
    TF_POSITION Position PACKED ;
} MH_RLINK_SYNC_INFO ;
/*
 * message trailer definition.  the TFM appends a trailer to provide
 * enhanced routing control.  the trailer is stripped on non-raw reads.
 * since no trailer length information is being added to MH_STATUS, we need
 * to have the length at the END of the trailer.  this seems strange, but what
 * we have is two variable length buffers that are being sent in one
 * contiguous buffer.  the only place we know now to locate the second
 * buffer's length is at a fixed offset from the END of the second buffer.
 * remember - uwMsgSize includes the size of the trailer - so that raw
 * readers/writers like NetTalkers don't need to be trailer-aware.  whew!
 */
#define __MHT_DEST_DECL_LEN 1
typedef struct  {
    TF_POSITION Position ;          /* message position in TF */
    ULONGWORD   ulFence ;           /* fence sequence number */
    UCHAR   ucType PACKED ;         /* trailer type */
#define MH_TRAILER_NORMAL       0   /* normal trailer - no excl/incl list */
#define MH_TRAILER_DEST_INCL    1   /* include list of destinations */
#define MH_TRAILER_DEST_EXCL    2   /* exclude list of destinations */
    UCHAR   ucNumDest PACKED ;      /* number of entries in Dest */
/* add new members immediately before this comment. */
    DESTID  Dest[__MHT_DEST_DECL_LEN] PACKED ;  /* variable length dest list */
/*  UWORD   uwTrailerSize PACKED ;  follows variable length array */
} MH_MSG_TRAILER ;
/*
 * this macro computes the size of the trailer based on the
 * number of entries in the Dest array.  it takes care of the fact that the
 * Dest array is variable length, and has a non-zero dimension in its
 * declaration.  some compilers do not allow a dimension of zero!  note also
 * that this DOES include the length UWORD that is implicitly stored at the
 * end of the trailer.  this macro is used only inside this file.
 */
#define _MH_MSG_TRAILER_SIZE(_nde)              \
    (sizeof (MH_MSG_TRAILER)+sizeof (UWORD)+    \
    ((((int)(_nde))-__MHT_DEST_DECL_LEN)*sizeof (DESTID)))
/*
 * given a trailer with valid ucNumDest, this macro returns a pointer to
 * the size UWORD at the end of the trailer.  used only inside this file.
 */
#define _MH_MSG_TRAILER_SIZE_PTR(_pt)     \
    ((UWORD *)(((char *)(_pt))+_MH_MSG_TRAILER_SIZE(_pt->ucNumDest)-    \
    sizeof (UWORD)))
/*
 * given a trailer with valid ucNumDest, this macro sets the size UWORD at
 * the end of the trailer.
 */
#define MH_MSG_TRAILER_SET_SIZE(_pt)    \
    (*_MH_MSG_TRAILER_SIZE_PTR(_pt) = _MH_MSG_TRAILER_SIZE(_pt->ucNumDest))
/*
 * given a message header pointer and a message data pointer, this macro
 * returns the size of the trailer.  subtracting this value from uwMsgSize
 * in the header yields the original message size (the value that would have
 * been in uwMsgSize if the trailer were not present).
 */
#define MH_MSG_TRAILER_GET_SIZE(_h,_m)  \
    (*((UWORD *)(((char *)_m)+(_h)->uwMsgSize-sizeof (UWORD))))

/*
 * network link status definitions.
 */
typedef struct {
    UWORD   uwTxId  PACKED ;            /* transaction ID */
    ULONGWORD ulLinkId  PACKED ;        /* link ID (comes from config file for NT) */
    BOOLEAN bLinkStatus  PACKED ;       /* link status (TRUE==UP, FALSE==DOWN) */
} CS_TX_LINK_STATUS ;
#define CS_LINK_UP(_ctls)  ((_ctls).bLinkStatus)
#define CS_LINK_LANE(_ctls)  (((_ctls).ulLinkId)&0xffff)
#define CS_LINK_PLAZA(_ctls) (((_ctls).ulLinkId)>>16)

typedef unsigned long           RETCODE ;
typedef unsigned long       CS_FILEPOS ;

typedef void *                  P_VOID ;

typedef INT16                   COMP_ID ;

typedef INT16                   TEXT_ID ;

typedef UWORD                   COUNT ;
typedef UWORD                   INDEX ;

typedef ULONGWORD               SEQ_NUM ;

/* Structure for TFM Alarms */
typedef struct {
    UWORD   uwTxId  PACKED ;               /* Transaction ID */
    UWORD   uwAlarmType  PACKED ;          /* Type of alarm for the device */
} CS_TFM_ALARM_TX ;

/* Structure for TFM ERROR Notification */
typedef struct {
    UWORD   uwTxId  PACKED ;               /* Transaction ID */
    ULONGWORD ulLineNumber PACKED ;
    RETCODE rc PACKED;
    ULONGWORD ulOsError PACKED ;
} CS_TFM_ERROR_LOG_TX ;

#if defined(NOS)
/*
 * for NOS, if MHHUGE is defined, MH shared memory may be > 64K in size, and
 * may not be placed in the 64K HMA.  When MHHUGE is not defined, the MH
 * shared memory size must be <64K (actually 65536-16 == 65520) and may be
 * located in the HMA.  Also, the offset is ULONGWORD for huge, and UWORD
 * for non-huge.
 */
#if defined(MHHUGE)
#define MH_HUGE huge
typedef ULONGWORD               OFFSET ;
#else
#define MH_HUGE
typedef UWORD                   OFFSET ;
#endif
typedef char MH_HUGE *          P_SHMEM ;
#endif  /* NOS */

#if defined(VMS) || defined(CS_UNIX_IO) || defined(WNT)
#define MH_HUGE
typedef char *                  P_SHMEM ;
typedef ULONGWORD               OFFSET ;
#endif  /* VMS */

#if defined(NOS)
#define SHMEM_PTR(x) ((P_SHMEM)(x))
#else
#define SHMEM_PTR(x) (x)
#endif

/*
 * SERVSTAT was created for those routines which need to call system
 * specific routines and need to check status returned from those
 * routines in a generic form.
 */

#if defined(VMS) || defined(WNT)
typedef unsigned long           SERVSTAT ;
#else
#if defined(CS_UNIX_IO)
typedef int                     SERVSTAT ;
#endif
#endif

#if defined(NOS)
typedef short                   SERVSTAT ;
#endif  /* NOS */

/*************************************************************************
 * PARSED STRING 
 *************************************************************************
 */
#define PARSED_STRING_MAX_TOKENS 50
#define PARSED_STRING_MAX_LENGTH 256

typedef struct {
    INT16  wNumTokens PACKED ;
    CHAR  *sToken [PARSED_STRING_MAX_TOKENS + 1] PACKED ;
    CHAR   cParsedString[PARSED_STRING_MAX_LENGTH + 1] PACKED ;
} PARSED_STRING;

typedef struct {
    BOOLEAN     bTokenIsaRequiredValue[PARSED_STRING_MAX_TOKENS]  PACKED ;
    INT16       wMaxTokensExpected  PACKED ;
    INT16       wTotalRequiredTokenVoters  PACKED ;
    INT16       wSuccessfulRequiredTokenVoters  PACKED ;
    char        *sDefault  PACKED ;
    char        *sRequired  PACKED ;

} CS_TOKEN_VOTE ;

/*
 * ================== Time Services ============================
 */

typedef struct {
    BOOLEAN     bInitDone  PACKED ;     /* DLSTTz and TZ has been set*/
    BOOLEAN             bNtInitFail  PACKED ;   /* Can't init UTC from nettalker. */
    BOOLEAN             bTmInitFail  PACKED ;   /* Can't init UTC from time monitor. */
    BOOLEAN             bUTCTimeValid  PACKED ;  /* If UTC time has been initialized. */
    TIME_OFFSETS    DLSTTz  PACKED ;
    BOOLEAN     bObserveDLSTAtHome  PACKED ;
} CS_TIME_SERVICES ;

typedef struct {
    TIME_OFFSETS DLSTTz  PACKED ;       /* Combined DLST and TZ offset */
    time_t   CalendarTime  PACKED ;     /* Local calendar time */
} CS_TIME_T ;

typedef struct {
    long Seconds ;
    long NanoSeconds ;
} CS_HIGHRES_TIME_T ;
#define CS_TIME_ABSOLUTE        1       /* low bit set means absolute */
#define CS_TIME_RELATIVE        0

typedef struct  {
    ULONGWORD   ulYear ;                /* the REAL year */
    ULONGWORD   ulMonth ;               /* month - 1-12 */
    ULONGWORD   ulDay ;                 /* day - 1-31 */
    ULONGWORD   ulHour ;                /* hour - 0-23 */
    ULONGWORD   ulMinute ;              /* minute - 0-59 */
    ULONGWORD   ulSecond ;              /* second - 0-59 */
    ULONGWORD   ulNanoSeconds ;         /* nanoseconds into second */
} CS_LOCAL_TIME_T ;

typedef struct {
    RETCODE (*rRoutine)(void *) ;
    void *pvParam ;
} CS_EVENT_ROUTINE_BINDING ;

/*
 * ===================  CS MH Shared Memory Data  =======================
 */
typedef struct {
    CS_TIME_SERVICES    TimeServicesData  PACKED ;
//    ULONGWORD       ulMessageId PACKED ;        /* unique message id */ 
/* add new stuff before this comment. */
} CS_MH_SM_DATA ;

#endif  /* _CS_TYPES_H_DEFINED */
