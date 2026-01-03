#if !defined(_CSNEWIO_H_DEFINED)
#define _CSNEWIO_H_DEFINED

#include "cscfgpar.h"

typedef RETCODE (*P_EVENT_HANDLER)(
    int     iUserHandle,
    RETCODE rStatus,
    char    *sIoBuffer,
    size_t  stLength,
    void    *pSB
) ;

typedef struct  {
    int         iUserHandle ;
    char        *sName ;
    ULONGWORD   ulIoLength ;
    P_EVENT_HANDLER Handler ;
    char        *sIoBuffer ;
    CS_FILE     fReadHandle ;
    CS_FILE     fWriteHandle ;
    UWORD       uwEvent ;
    BOOLEAN     bActive ;
    BOOLEAN     bTimer ;
    DESTID      DestId ;
} CS_OBJECT_INFO ;

#define CS_OBJECT(uh,na,len,h) { uh,na,len,h }
#define CS_OBJECT_TABLE_EOT (-1)
#define CS_OBJECT_TABLE_TERMINATOR CS_OBJECT(CS_OBJECT_TABLE_EOT,NULL,0,0)
#define CS_OBJECT_CURRENT_TIMEOUT (0xffffffff)  /* use current timeout */
#define CS_OBJECT_CANCEL_TIMER    (0xfffffffe)  /* cancel timer */

#define CS_OBJECT_TABLE_BEGIN(x) CS_OBJECT_INFO x[] = {
#define CS_OBJECT_TABLE_END      CS_OBJECT_TABLE_TERMINATOR } ;

#define CS_DOBJECT_HANDLE_BASE      1000
#define CS_DOBJECT_HANDLE_UNUSED    (-1)
/*
 * 2000/01/20   S. Freyder - rename so no collision with new newio.
 */
#define rCsInitialize rCsInitialize_DEPRECATED
#define rCsWrite      rCsWrite_DEPRECATED

RETCODE
rCsInitialize(
    COMP_ID    iCompId,
    CS_OBJECT_INFO *pTable,
    CS_CONFIG_KEYWORD_INFO *pKeyInfo,
    void    *pSB
) ;

RETCODE
rCsWrite(
    int     iUserHandle,
    void    *pvBuffer,
    ULONGWORD ulIoLength
) ;

#endif
