#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  vCsQInsTailInt - Queue insertion at tail with interlocking.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       void
*       vCsQInsTailInt(
*           QUEUE   *pListHead,                 /* I  -> queue listhead */
*           QUEUE   *pNewEntry                  /* I  -> entry to insert */
*       ) ;
*
*-  Description:
*       Inserts the specified entry at the tail of the queue implied by the
*       specified listhead - with interlocking.
*
*-  Algorithm:
*       NOS:
*           Set the next pointer in the new entry to point to the listhead.
*           Set the previous pointer in the new entry to point to the previous
*               last entry.
*           Set the next pointer in the previous last entry to point to the new
*               entry.
*           Set the previous pointer in the listhead to point to the new
*               entry.
*       VMS:
*           CALL ''LIB$INSQTI'' WITH the entry pointer and the listhead pointer.
*
*-  Implicit Inputs:
*-  Implicit Outputs:
*       Listhead and entry next and previous pointers modified.
*-  Return Values:
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*       VMS - LIB$INSQTI
*-  Notes:
*       The queue linkage ("next" and "previous" pointers) MUST be the first
*       two elements of each entry - as well as the listhead.  The pointer
*       storage size must be the default pointer size.  For VMS, this is
*       32 bits.  For NOS, this is the default pointer size for the selected
*       memory model.  Also, for VMS, listheads and entries MUST be quadword
*       aligned.
*       For NOS, there is no need to disable interrupts because this function
*       is not called from interrupt level and the scheduler is non-preemptive.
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

void
vCsQInsTailInt(
    QUEUE   *pListHead,                         /* I  -> queue listhead */
    QUEUE   *pNewEntry                          /* I  -> entry to insert */
){
#ifndef VMS
    QUEUE   *pLastEntry ;                       /* -> original last entry */

    pLastEntry = Q_GET_PREV(pListHead) ;        /* "olast", or prev(new) */
    Q_SET_NEXT(pNewEntry,pListHead) ;           /* next(new) -> listhead */
    Q_SET_PREV(pNewEntry,pLastEntry) ;          /* prev(new) = olast */
    Q_SET_NEXT(pLastEntry,pNewEntry) ;          /* next(olast) -> new (last) */
    Q_SET_PREV(pListHead,pNewEntry) ;           /* prev(lhd) -> new (last) */
   
#else
    ULONGWORD ulCode;

    /* retry until secondary interlock cleared */

    do {
      ulCode = LIB$INSQTI(pNewEntry,pListHead) ;      /* insert the entry */
    } while (ulCode == LIB$_SECINTFAI);
#endif

}
