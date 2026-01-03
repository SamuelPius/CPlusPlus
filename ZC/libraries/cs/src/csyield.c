#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name: csyield.c - Yield CPU to another task.
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include    "cs.h"
*
*       Macro call:
*           YIELD ;
*+
*       void
*       vCsYield(
*           void
*       ) ;
*
*-  Description:
*       This function yields control of the CPU to the next eligible task.
*
*-  Algorithm:
*       NOS:
*           CALL vNOSSwitch to yield the CPU.
*       VMS:
*           Not used.
*
*-  Implicit Inputs:
*-  Implicit Outputs:
*-  Return Values:
*       None.
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*       NOS:  vNOSSwitch()  - the NOS task switcher.
*-  Notes:
*+  Revision History:
**************************************************************************
#endif

#include "cs.h"                         /* CS definitions */
#include "csintrnl.h"                   /* CS internal definitions */

void
vCsYield(
    void
){
#ifdef NOS
    vNOSSwitch() ;
#endif
}
