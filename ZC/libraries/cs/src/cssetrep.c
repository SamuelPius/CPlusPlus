#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name: vCsSetReply - set reply destination id
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*
*       void vCsSetReply(
*           void
*       ) ;
*
*-  Description:
*       This function set the destination ID of STDMHOUT with the 
*       source ID of the last message received in STDMH
*
*-  Algorithm:
*       CALL rCsIoControl to get STDMH source ID.
*       CALL rCsIoCOntrol to set STDMHOUT source ID.
*
*-  Implicit Inputs:
*       None
*              
*-  Implicit Outputs:
*       None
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

#include "cs.h"

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

void
vCsSetReply (
    void
) {
    
    DESTID      DestId ;

    rCsIoControl (STDMH, CSIOCTL_GET(CSIOCTL_SOURCE), 0l, &DestId) ;

    rCsIoControl (STDMHOUT, CSIOCTL_SET(CSIOCTL_DEST), DestId, (void *)0) ;

}
