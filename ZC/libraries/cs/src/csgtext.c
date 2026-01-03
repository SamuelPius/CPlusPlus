#ifdef FILE_PROLOG
**************************************************************************
*- File: csgtext
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved
*
*-      Description:
*
*-      Contents:
*       EXTFUNC sCsTextGet   - Get a text entry
*       INTFUNC vCsTextSort  - Sort text table
*       PRIVATE iTextCompare - Used by sort and search routines
*      
**************************************************************************
#endif

#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name: sCsGetText
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*
*       CHAR
*       *sCsTextGet(
*           TEXT_ID TextId               /* I text ID of text to extract */
*       ) ;
*
*
*-  Description:
*       This function extracts a text string from the language dependent
*       text table.
*
*-  Algorithm:
*
*-  Implicit Inputs:
*       Language dependent text table
*              
*-  Implicit Outputs:
*       None.
*              
*-  Return Values:
*       Pointer to text.
*       Pointer to "<**TEXT ID NOT FOUND**>"
*              
*-  Messages Generated:
*       CS_TEXT_NOT_FOUND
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

#include "cs.h"
#include "csintrnl.h"

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

extern CS_CVT *pCsCvt ;

static COMP_ID CompId = CS ;

#define GEN_TEXT_TABLE_TEXT
TEXT_TABLE TextTable[] = {
#include "cs_text.h"
{ 0, NULL }
} ;
#define TEXT_COUNT   (sizeof(TextTable) / sizeof(TEXT_TABLE) ) - 1 

typedef int (*fptr)(const void*, const void*) ;
static int iTextCompare(const TEXT_TABLE *, const TEXT_TABLE *) ;

CHAR
*sCsTextGet(
    TEXT_ID TextId                      /* I text ID of text to extract */
){

    TEXT_TABLE *pText, TempText ;
    CS_DEF_FUNCNAME("sCsTextGet") ;
    unsigned i ;

    CSDEBUG_ENTER ;

    TempText.TextId = TextId ;

    pText = NULL ;

    for (i = 0; i <= TEXT_COUNT && pText == NULL; i++) {
        if (TextTable[i].TextId == TempText.TextId) {
            pText = &TextTable[i] ;
        }
    }
    /*********************************************************************
     * search the text table for the requested text entry
     *********************************************************************
     */
/*    pText = (TEXT_TABLE *)bsearch(&TempText,
                                  &TextTable,
                                  TEXT_COUNT,
                                  sizeof(TextTable),
                                  (fptr)iTextCompare) ;  */

    /*********************************************************************
     * If the entry wasn't found, display a our error message in the
     * log
     *********************************************************************
     */
    if (pText == NULL) {
        rCsMsgPut(CS_TEXT_NOT_FOUND, "%d", TextId) ;
        pText = &TextTable[TEXT_TEXT_ID_NOT_FOUND - 1] ;
    }

    CSDEBUG_EXIT(pText->sText, 0L) ;
}


#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: vCsTextSort
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       #include "csintrnl.h"
*
*       void
*       vCsTextSort(
*           void
*       ) ;
*
*-  Description:
*       This function sorts the language dependent text table during
*       Common Services initialization.
*
*-  Algorithm:
*
*-  Implicit Inputs:
*       Language dependent text table unsorted.
*              
*-  Implicit Outputs:
*       Language dependent text table sorted.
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
vCsTextSort(
){

     /*********************************************************************
     * Sort the message table
     *********************************************************************
     */

    qsort(&TextTable, TEXT_COUNT,
        sizeof(TEXT_TABLE), (fptr)iTextCompare) ;

}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: iTextCompare
**************************************************************************
*
*-  Description:
*       This function is called by the qsort and bsearch functions as
*       the comparison function.
*
*-  Return Values:
*       An integer value to indicating the result of the comparison.
**************************************************************************
#endif

static int
iTextCompare (
    const TEXT_TABLE *pElement1,       /* I element 1 for compare      */
    const TEXT_TABLE *pElement2        /* I element 2 for compare      */      
){


    int i;

    i = 0 ;

    if (pElement1->TextId > pElement2->TextId) {
        i = 1 ;
    }
    else {
        if (pElement1->TextId < pElement2->TextId) {
            i = -1 ;
        }
    }

    return i ;

}
