#ifdef FILE_PROLOG
**************************************************************************
*-  File:  cscvt.c - CS CVT get/set routines.
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved.
*
*-  Description:
*       Routines to get and set the address of the CS CVT.
*
*+  Contents:
*       EXTERNAL pvCsGetCvt             - Get the address of the CVT
*       EXTERNAL vCsSetCvt              - Set the address of the CVT
*
*+  Revision History:
**************************************************************************
#endif

#include    "cs.h"                          /* CS definitions */
#include    "csintrnl.h"                    /* CS internal definitions */

extern CS_CVT *pCsCvt ;                     /* -> CVT */

#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  pvCsGetCvt - Get the address of the CVT.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       void *
*       pvCsGetCvt(
*           void
*       ) ;
*
*-  Description:
*       Returns the address of the CS CVT as a void pointer.
*
*-  Algorithm:
*       RETURN the CVT pointer cast to a void pointer.
*
*-  Implicit Inputs:
*       pCsCvt                  -> CS CVT
*
*-  Implicit Outputs:
*
*-  Return Values:
*       Pointer to the CVT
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
*
*-  Notes:
***************************************************************************
#endif

void *
pvCsGetCvt(
    void
){
    return((void *)pCsCvt) ;                /* return the CVT pointer */
}

#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  vCsSetCvt - Set the address of the CVT.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       void
*       vCsSetCvt(
*           void    *pvNewCvt                   /* I  -> new CVT */
*       ) ;
*
*-  Description:
*       Sets the CVT pointer to the specified value.
*
*-  Algorithm:
*       Set the CVT pointer to the specified value.
*       RETURN.
*
*-  Implicit Inputs:
*
*-  Implicit Outputs:
*       pCsCvt                  -> Specified CS CVT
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
*
*-  Notes:
***************************************************************************
#endif

void
vCsSetCvt(
    void    *pvNewCvt                           /* I  -> new CS CVT */
){
    pCsCvt = (CS_CVT *)pvNewCvt ;               /* set new CVT */
}
