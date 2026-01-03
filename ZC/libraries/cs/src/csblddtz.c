#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  CsBuildDLSTTzEmbedded - Build Daylight Savings and Time Zone
*                                  Embedded pair
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*+
*       TIME_OFFSETS
*       CsBuildDLSTTzEmbedded(
*           char cTimeZoneOffset ,              /* I  Time Zone Offset value */
*           BOOLEAN bIsDLST                     /* I  Daylight Savings status */
*       ) ;
*
*-  Description:
*       This function is build the variable that will hold both the 
*       Time Zone Offset and the Daylight Savingstime(DLST) status.
*
*       The Time Zone will occupy the upper 6 bits of the byte and
*       the DLST will occupy the least significant bit (LSB).
*
*       The 2nd bit (bit 2, of 0->7) is reserved for declaring that
*       the DLST/Tz data in this byte was acquired before the
*       TCS Time Services was initialized. In this function this
*       bit is always left as value zero.
*        
*
*-  Algorithm:
*       SET the output variable equal to the Time Zone Offset.
*
*       SHIFT the output variable LEFT two bits.
*
*       IF it is DLST THEN
*
*           FORCE the LSB of the output variable to 1.
*
*       ENDIF.
*
*       Return the output variable.
*
*-  Implicit Inputs:
*       None
*
*-  Implicit Outputs:
*       None
*
*-  Return Values:
*       The value with the DLST and Time Zone Offset embedded.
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
*
***************************************************************************
#endif

#include    "cs.h"

static const COMP_ID CompId = CS ;

TIME_OFFSETS
CsBuildDLSTTzEmbedded(
    char cTimeZoneOffset ,      /* I  Time Zone Offset value */
    BOOLEAN bIsDLST             /* I  Daylight Savings status */
)  {
    CS_DEF_FUNCNAME("CsBuildDLSTTzEmbedded") ;
    RETCODE      rResult ;
    TIME_OFFSETS Out ;

    CS_ENTER( sFuncName ) ;

    rResult = RETURN_CODE( CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED ) ;

    /* Shift the TZ offset, into upper 6 bits */
    Out = (TIME_OFFSETS) (cTimeZoneOffset << 2) ;  

    if ( bIsDLST )  {

        Out |= CS_DLST_MASK ;         /* It is DLST, set the DLST bit */

    }

    CS_EXIT( sFuncName, rResult ) ;

    return Out ;
}


