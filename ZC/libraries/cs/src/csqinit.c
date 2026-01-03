#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  vCsQueueInit - Initialize a queue listhead.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       void
*       vCsQueueInit(
*           QUEUE   *pListHead,                 /* I  -> queue listhead */
*       ) ;
*
*-  Description:
*       Initializes the specified listhead - resulting in an empty queue.
*
*-  Algorithm:
*       NOS:
*           Normalize the supplied pointer.
*           Store pointer in next and previous elements of specified listhead.
*       VMS||UNIX:
*           Not used.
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
*       NOS - huge pointer arithmetic.
*-  Notes:
*+  Revision History:
***************************************************************************
#endif

#include    "cs.h"                              /* CS definitions */
#include    "csqueue.h"                         /* CS queue definitions */

#ifdef NOS
typedef struct  {
    UWORD   uwOff ;                             /* offset */
    UWORD   uwSeg ;                             /* segment */
} F_PTR ;
#endif

void
vCsQueueInit(
    QUEUE   *pListHead                          /* I  -> queue listhead */
){

#if defined(NOS)
#if 1
    PTR_NORM(pListHead);    
#else
    F_PTR   *ppListHead ;                       /* ->-> listhead */
    ppListHead = (F_PTR *) &pListHead ;         /* ->-> listhead */
    ppListHead->uwSeg += (ppListHead->uwOff>>4) ;   /* fix up segment */
    ppListHead->uwOff &= 0xf ;                  /*  and offset */
#endif    
    pListHead->pNext = pListHead->pPrev = pListHead ;   /* initialize queue */
#else
    // unused parameters
    (void)pListHead;
#endif
}
