#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  vCsQInsHeadInt - Queue insertion at head with interlocking.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       void
*       vCsQInsHeadInt(
*           QUEUE   *pListHead,                 /* I  -> queue listhead */
*           QUEUE   *pNewEntry                  /* I  -> entry to insert */
*       ) ;
*
*-  Description:
*       Inserts the specified entry at the head of the queue implied by the
*       specified listhead - with interlocking.
*
*-  Algorithm:
*       NOS:
*           Copy listhead next pointer to new entry next pointer.
*           Set previous pointer in old first entry to point to new first entry.
*           Set listhead next pointer to point to new entry.
*           Set previous pointer in new entry to point to listhead.
*       VMS:
*           CALL ''LIB$INSQHI'' WITH the entry pointer and the listhead pointer.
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
vCsQInsHeadInt(
    QUEUE   *pListHead,                        /* I  -> queue listhead */
    QUEUE   *pNewEntry                         /* I  -> entry to insert */
){

#if !defined(VMS)
   QUEUE    *pNextEntry ;                      /* -> entry after new one */
   
   pNextEntry = Q_GET_NEXT(pListHead) ;        /* will become next(new) */
   Q_SET_NEXT(pNewEntry,pNextEntry) ;          /* next(new) = next(lhd) */
   Q_SET_PREV(pNextEntry,pNewEntry) ;          /* prev(next(new)) = new */
   Q_SET_NEXT(pListHead,pNewEntry) ;           /* next(lhd) = new */
   Q_SET_PREV(pNewEntry,pListHead) ;           /* prev(new) = lhd */
#else
    ULONGWORD ulCode;
         
    /* retry until secondary interlock cleared */

    do {
      ulCode = LIB$INSQHI(pNewEntry,pListHead) ;     /* insert the entry */
    } while (ulCode == LIB$_SECINTFAI);
#endif

}
