#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  bCsQRemHeadInt - Queue removal at head with interlock.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       BOOLEAN
*       bCsQRemHeadInt(
*           QUEUE   *pListHead,                 /* I  -> queue listhead */
*           QUEUE   **ppEntry                   /* O  ->-> entry removed */
*       ) ;
*
*-  Description:
*       Removes the first entry in the specified queue, and yields a pointer
*       to the entry.  Yields TRUE/FALSE indication of whether an
*       entry was removed.
*
*-  Algorithm:
*       NOS:
*           IF the next pointer in the listhead points to the listhead (the
*               queue is empty) THEN
*               RETURN ''FALSE''.
*           ENDIF.
*       VMS:
*           CALL ''LIB$REMQHI'' WITH the listhead pointer and the specified
*               removed entry pointer.
*           IF an entry was removed THEN
*               RETURN ''TRUE''.
*           ELSE
*               RETURN ''FALSE''.
*           ENDIF.
*-  Implicit Inputs:
*-  Implicit Outputs:
*       Listhead next and previous pointers modified.
*-  Return Values:
*       TRUE                    -  An entry was successfully removed.
*       FALSE                   -  The queue was empty - no entry was removed.
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*       VMS - LIB$REMQHI
*-  Notes:
*       The queue linkage ("next" and "previous" pointers) MUST be the first
*       two elements of each entry - as well as the listhead.  The pointer
*       storage size must be the default pointer size.  For VMS, this is
*       32 bits.  For NOS, this is the default pointer size for the selected
*       memory model.  Also, for VMS, listheads and entries MUST be quadword
*       aligned.
*+  Revision History:
***************************************************************************
#endif

#include    "cs.h"                              /* CS definitions */
#include    "csqueue.h"                         /* CS queue definitions */

#ifdef VMS
#if defined(__ALPHA)
#include <lib$routines.h>
#endif
#include <libdef.h>
#endif

BOOLEAN
bCsQRemHeadInt(
    QUEUE    *pListHead,                        /* I  -> queue listhead */
    QUEUE    **ppEntry                          /* O  ->-> entry removed */
){

#ifndef VMS
   
    QUEUE   *pEntry ;                           /* -> entry removed */

    pEntry = Q_GET_NEXT(pListHead) ;            /* -> possible first entry */
    if (pEntry == pListHead)  {                 /* if queue is empty */
        return(FALSE) ;                         /* say so */
    }
    Q_SET_NEXT(pListHead,Q_GET_NEXT(pEntry)) ;  /* next(lhd) = next(entry) */
    Q_SET_PREV(Q_GET_NEXT(pListHead),pListHead) ; /* prev(next(lhd)) = lhd */
    *ppEntry = pEntry ;                         /* store entry pointer */
    return(TRUE) ;                              /* success */
   
#else

    ULONGWORD ulCode;

    /* retry until secondary interlock clears */

    do {
      ulCode = LIB$REMQHI(pListHead,ppEntry) ;   /* try to remove the entry */
    } while (ulCode == LIB$_SECINTFAI);
    return(*ppEntry != pListHead) ;              /* yield removal status */
      
#endif

}
