#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  rCsIoOpenWithRetry - rCsIoOpen with retry
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*+
*   RETCODE
*   rCsIoOpenWithRetry(
*       const char *sOpenPath,    /* I  Path to the Device or file */
*       const OPEN_MODE eOpenMode,    /* I  Open mode */
*       const UWORD uwRetryMax,   /* I  Max tries to connect */
*       const UWORD uwRetrySleepSecs, /* I  Sleep between tries */
*       CS_FILE *pFileIndex,      /* O  File Index */
*       UWORD uwFlags         /* I  Flags */
*           ) ;
*
*-  Description:
*   This function does a Common Service open with retry capability.
*
*   If no retry is desired, set uwRetryMax to zero.
*
*-  Algorithm:
*   CALL CS_ENTER.
*
*   SET return_code to success.
*
*   CALL CsIoOpen to attempt to open the connection and 
*       get back a file_index.
*
*   IF the file_index is equal to zero (The open has failed) THEN
*      
*       SET return_code to status error, reason failed_open_with_retry.
*
*       FOR retry_max_times LOOP
*
*       CALL library function ''sleep'' and sleep for 
*           retry_sleep_seconds.
*
*       CALL CsIoOpen to attempt to open the connection and 
*           get back a file_index.
*
*       IF the file_index is NOT equal to zero (The open has 
*           succeeded) THEN
*
*           SET return_code to success.
*
*           Break out of the for loop.
*
*       ENDIF.
*
*       ENDFOR.
*
*   ENDIF.
*
*   CALL CS_EXIT.
*
*   Return the return_code.
*
*-  Implicit Inputs:
*       None
*
*-  Implicit Outputs:
*       None
*
*-  Return Values:
*       RETCODE values:
*       CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED
*       CS_STATUS_ERROR, CS_IOERR_OPEN_WITH_RETRY_FAILED
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       Library: sleep
*   CsIoOpen
*   RETURN_CODE
*   CS_ENTER
*   CS_EXIT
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
*+  Revision History:
***************************************************************************
#endif

#include    "cs.h"                          /* Common Services definitions */
#include    "cssleep.h"                     /* sleep() definitions */

#if defined(WNT)
#include    <windows.h>
#endif  /* defined(WNT) */

static const COMP_ID CompId = CS ;

#if defined(WNT)
int
sleep(
    int     iSecs
){
    Sleep(((DWORD)iSecs)*1000) ;
    return(0) ;                     /* never more time cause not alertable */
}
#endif  /* defined(WNT) */

RETCODE
rCsIoOpenWithRetry(
    const char *sOpenPath,      /* I  Path to the Device or file */
    const OPEN_MODE eOpenMode,      /* I  Open mode */
    const UWORD uwRetryMax,     /* I  Max tries to connect */
    const UWORD uwRetrySleepSecs,   /* I  Sleep between tries */
    CS_FILE *pFileIndex,        /* O  File Index */
    UWORD uwFlags           /* I  Flags */
)  {
    CS_DEF_FUNCNAME("rCsIoOpenWithRetry") ;
    RETCODE rResult ;
    int     i ;

    CS_ENTER( sFuncName ) ;

    rResult = RETURN_CODE( CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) ;

    *pFileIndex = CsIoOpen( (char *) sOpenPath, eOpenMode , uwFlags ) ;

    if ( *pFileIndex == 0 )  {

        rResult = RETURN_CODE( CS_STATUS_ERROR, 
        CS_IOERR_OPEN_WITH_RETRY_FAILED ) ;

    for ( i=0 ; i < uwRetryMax ; i++ )  {

        sleep( uwRetrySleepSecs ) ;

        *pFileIndex = CsIoOpen( (char *) sOpenPath, eOpenMode , uwFlags ) ;

        if ( *pFileIndex != 0 )  {

        rResult = RETURN_CODE( CS_STATUS_SUCCESS, 
            CS_REASON_UNSPECIFIED) ;

        break ;

        }

    }

    }

    CS_EXIT( sFuncName, rResult ) ;

    return rResult ;

}
 
