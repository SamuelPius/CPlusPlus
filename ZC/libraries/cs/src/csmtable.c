#ifdef FILE_PROLOG
**************************************************************************
*- File: csmtable.c
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved
*
*-  Description:
*       This file contains the functions required to support error
*       message processing.  The ARCS error messages are also contained
*       in this file.
*
*-  Contents:
*       INTFUNC pCsMsgFindMsg - Find a message in the message table
*       INTFUNC vCsMsgSortMsg - Sort the message table
*       PRIVATE iMsgCompare   - Compare function for sort
*
*   
**************************************************************************
#endif

#include "cs.h"
#include "csintrnl.h"

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID ;

#if !defined(HUGE)
#define HUGE
#endif

extern CS_CVT *pCsCvt ;
extern ARCS_MSG const HUGE ArcsMsgTab[] ;
extern UWORD HUGE uwNumArcsMsgs ;
typedef int (*fptr)(const void*, const void*) ;
static int iMsgCompare(const ARCS_MSG *, const ARCS_MSG *) ;
void vCsMsgs(void) ;                /* to force VMS to haul in csmsgs.c */

#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: pCsMsgFindMsg - find a message in the message table
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       #include "csintrnl.h"
*
*       ARCS_MSG *p
*       pCsMsgFindMsg (       
*           INT16 wMsgId                 /* I Message number             */
*       ) ;
*
*-  Description:
*       This function finds the requested message in the ARCS message
*       table.  If the message is not found, an error message is placed
*       in the log.
*
*-  Algorithm:
*       IF wMsgId is not in table THEN
*           CALL rCsMsgPut to indicate error.
*           Return NULL.
*       ELSE
*           Return message table entry.
*       ENDIF.
*
*
*-  Implicit Inputs:
*       Commons Services CVT
*       ARCS message table
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       None
*              
*-  Messages Generated:
*       CS_ARCS_MSG_NOT_FOUND
*              
*+  External Calls Referenced:
*       None
*              
*-  Screens Displayed:
*       None
*              
*-  Database Tables Accessed:
*       None
*              
*-  System Dependencies:
*       None
*              
*-  Notes:
*       None
*
*+  Revision History:
*   
**************************************************************************
#endif

ARCS_MSG *
pCsMsgFindMsg(
    INT16 wMsgId                         /* I Message ID                 */
){
 
    ARCS_MSG *pArcsMsg, TempArcsMsg ;

    TempArcsMsg.wMsgId = wMsgId ;

    /*********************************************************************
     * search the message table for the requested message
     *********************************************************************
     */
    pArcsMsg = (ARCS_MSG *)bsearch(&TempArcsMsg,
                                ArcsMsgTab,
                                uwNumArcsMsgs,
                                sizeof(ARCS_MSG),
                                (fptr)iMsgCompare) ;

    /*********************************************************************
     * If the message wasn't found, display a our error message in the
     * log
     *********************************************************************
     */
    if (pArcsMsg == NULL) {
        rCsMsgPut(CS_ARCS_MSG_NOT_FOUND, "%d", wMsgId) ;
    }

    return pArcsMsg ;
}

#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: vCsMsgSortMsg - Sort message table
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       #include "csintrnl.h"
*
*       void vCsMsgSortMsg(
*           void
*       ) ;
*
*-  Description:
*       Verifies that the message table is in ascending order.
*
*-  Algorithm:
*       CALL vCsMsgs to force linker to include csmsgs.c module.
*       FOR each message LOOP
*          IF message id LE last ID THEN
*              Issue error message and abort.
*          ENDIF
*       ENDFOR
*
*-  Implicit Inputs:
*       Common Services CVT
*       ARCS message table.
*              
*-  Implicit Outputs:
*       wMsgCount in Commons Services Cvt
*              
*-  Return Values:
*       None
*              
*-  Messages Generated:
*       None
*              
*+  External Calls Referenced:
*       None
*              
*-  Screens Displayed:
*       None
*              
*-  Database Tables Accessed:
*       None
*              
*-  System Dependencies:
*       None
*              
*-  Notes:
*       None
*
*+  Revision History:
*   
**************************************************************************
#endif

void
vCsMsgSortMsg (
    void
){
    int i ;
    INT16 wLastId ;

    vCsMsgs() ;                         /* force csmsgs.c in from library */
#if 0
    qsort(ArcsMsgTab, uwNumArcsMsgs,
        sizeof(ARCS_MSG), (fptr)iMsgCompare) ;
#endif
    wLastId = -1 ;
    for (i=0 ; i<uwNumArcsMsgs ; i++)  {
        if (ArcsMsgTab[i].wMsgId <= wLastId)  {
            fprintf(stderr,
                "ARCS Msg table out of order @ index %d, id %d\n",i,
                ArcsMsgTab[i].wMsgId) ;
            exit(2) ;
        }
        else  {
            wLastId = ArcsMsgTab[i].wMsgId ;
        }
    }
#if 0
    fprintf(stderr,"Total of %d msgs, last ID = %d\n",i,ArcsMsgTab[i-1].
    wMsgId) ;
#endif

}


#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: wMsgCompare
**************************************************************************
*
*-  Description:
*       This function is the compare function used by the sort and find
*       routines of message processing.
*
*-  Return Values:
*      results of compare.
**************************************************************************
#endif

static int
iMsgCompare (
    const ARCS_MSG *pElement1,         /* I element 1 for compare      */
    const ARCS_MSG *pElement2          /* I element 2 for compare      */      
){


    int i;

    i = 0 ;

    if (pElement1->wMsgId > pElement2->wMsgId) {
        i = 1 ;
    }
    else {
        if (pElement1->wMsgId < pElement2->wMsgId) {
            i = -1 ;
        }
    }


    return i;
}

