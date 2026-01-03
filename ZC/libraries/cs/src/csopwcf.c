#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name:  rCsIoOpenWConfigLookup - Connect to device
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include "cs.h"
*+
*       RETCODE
*       rCsIoOpenWConfigLookup(
*           CS_FILE        *pIOChanDevice,         /* IO IO chan to device */
*           const char     *sDevicePath,           /* I  Path to device */
*           const char     *sKeyword,              /* I  Keyword for device path */
*           const INT16    wTokenIndex,            /* I  Position of token in line */
*           const UWORD    uwConnectRetryMax,      /* I  Open retry max tries */
*           const UWORD    uwConnectRetrySleepSec  /* I  Open retry max tries */
*       )  ;
*
*-  Description:
*       This function connects to the device (if not already connected).
*       The arguments govern whether this function does the open or not.
*
*       pIOChanDevice = The IO number that is returned by the Common
*                       Service rCsIoOpen function. If the caller of
*                       this function wants to handle the IO then the
*                       connection to the device should have been
*                       established prior to calling this function. If
*                       the caller wants this function to handle connecting
*                       to the device, set the value of this argument to
*                       CS_DEVICE_NOT_CONNECTED.
*
*       sDevicePath  =  This string is not examined if the argument
*                       pIOChanDevice in NOT CS_DEVICE_NOT_CONNECTED. 
*                       If the argument pIOChanDevice is equal to
*                       CS_DEVICE_NOT_CONNECTED and if this string is
*                       NOT set to CS_NO_IO_PATH, then this function 
*                       will open a connection to the device using this 
*                       argument as the path to the device.
*
*                       If the argument pIOChanDevice is 
*                       CS_DEVICE_NOT_CONNECTED and  this string is equal
*                       to CS_NO_IO_PATH, then this function will 
*                       examine the configuration data to find a path 
*                       to the device. If the path is found it will be 
*                       used to connect to the device. If the path is not 
*                       found, this function will return an error status.
*
*       sKeyword     =  This is a pointer to a config. data keyword
*                       string. This argument should be set to "" if
*                       the caller opens the connection or supplies a
*                       path to the device.
*
*       wTokenIndex  =  The position of the path token in the config.
*                       data line.
*
*       uwConnectRetryMax
*                    =  The maximum number of times to retry connecting
*                       if the connection fails.
*
*       uwConnectRetrySleepSec
*                    =  The number of seconds to sleep between connection
*                       retries.
*
*-  Algorithm:
*       CALL CS_ENTER.
*
*       SET return_code  to SUCCESS.
*
*       IF the argument IO_channel_device is equal to 
*           device_not_connected THEN
*
*           CALL CS_COMMENT to say that the device was not connected to
*               by the user. This  function will connect.
*
*           IF the string_compare, strcmp, of the argument sDevicePath,
*               which is the path to the device, and CS_NO_IO_PATH is
*               an exact match THEN
*
*               CALL CS_COMMENT to say path to device not supplied by user.
*
*               CALL CS_COMMENT to say CS will get the path to the device
*                   from the configuration data.
*
*               CALL CS_MALLOC to allocate memory for a PARSED_STRING
*                   structure.
*
*               IF memory NOT allocated by CS_MALLOC THEN
*
*                   CALL CS_COMMENT and say "Failed to allocate memory for\
*                       configuration data".
*
*                   SET return_code to status error, reason_message_number
*                       CS_FAILED_MEMORY_ALLOCATION.
*
*                   CALL rCsMsgPut to send the message from the return_code.
*
*                   CALL CS_EXIT.
*
*                   Return the return_code.
*
*               ENDIF.
*
*               CALL rCsConfigFindKey to get the device path from the 
*                   configuration data.
*
*               IF NOT SUCCESS from rCsConfigFindKey THEN
*
*                   CALL CS_COMMENT and say "Path to device not found in\
*                       configuration data".
*
*                   SET return_code to status error, reason_message_number
*                       CS_CONFIG_DID_NOT_FIND_KEYWORD.
*
*                   CALL rCsMsgPut to send the message from the return_code.
*
*                   CALL CS_FREE to free-up the memory allocated to the
*                       PARSED_STRING structure.
*
*                   CALL CS_EXIT.
*
*                   Return the return_code.
*
*               ENDIF.
*
*               CALL CS_COMMENT to say that the device path was found in
*                   the configuration data.
*
*               CALL strcpy to capture the device_path from the configuration
*                   token string.
*
*               CALL CS_FREE to free-up the memory allocated to the
*                   PARSED_STRING structure.
*
*           ELSE
*
*               CALL CS_COMMENT to say that the device path has been 
*                   supplied by the caller.
*
*               CALL strcpy to capture the device_path from the argument
*                   sDevicePath.
*
*           ENDIF.
*
*           CALL rCsIoOpenWithRetry to connect to the device. Return the
*               file_number and return_code.
*
*           IF the return_code is NOT SUCCESS THEN
*
*               CALL CS_COMMENT to say that the connection to the device
*                   failed.
*
*               Set return_code to status error and reason_message_number
*                   CS_IOERR_OPEN_FAILURE.
*
*               CALL rCsMsgPut to send the message from the return_code.
*
*               SET argument io_chan to CS_DEVICE_NOT_CONNECTED ;
*               
*               CALL CS_EXIT.
*
*               Return return_code.
*
*           ELSE
*
*               Call CS_COMMENT to say "Successfully opened connection \
*                   to device".
*
*               SET argument io_chan to the file number from 
*                   rCsIoOpenWithRetry from above.
*
*           ENDIF.
*
*       ELSE
*
*           Call CS_COMMENT to say "User provided connection to device".
*
*       ENDIF.
*
*-  Implicit Inputs:
*       Configuration data: Path to magnetic card device
*
*-  Implicit Outputs:
*       NONE
*
*-  Return Values:
*       RETURN_CODE( CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED )
*       RETURN_CODE( CS_STATUS_ERROR, CS_IOERR_OPEN_FAILURE ) 
*       RETURN_CODE( CS_STATUS_ERROR, CS_FAILED_MEMORY_ALLOCATION )
*       RETURN_CODE( CS_STATUS_ERROR, CS_CONFIG_DID_NOT_FIND_KEYWORD ) 
*
*-  Messages Generated:
*       CS_IOERR_OPEN_FAILURE 
*       CS_FAILED_MEMORY_ALLOCATION
*       CS_CONFIG_DID_NOT_FIND_KEYWORD
*
*+  External Calls Referenced:
*       CS_ENTER
*       CS_EXIT
*       CS_COMMENT
*       strcpy
*       CS_MALLOC
*       strcmp
*       CS_FREE
*       rCsIoOpenWithRetry
*       RETURN_CODE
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

#include "cs.h"
#include <string.h>                             /* string definitions */

static const COMP_ID CompId = CS ;


RETCODE
rCsIoOpenWConfigLookup(
    CS_FILE     *pIOChanDevice,         /* IO IO chan to device */
    const char  *sDevicePath,           /* I  Path to device */
    const char  *sKeyword,              /* I  Keyword for device path */
    const INT16 wTokenIndex,            /* I  Position of token in line */
    const UWORD uwConnectRetryMax,      /* I  Open retry max tries */
    const UWORD uwConnectRetrySleepSec  /* I  Open retry max tries */
)  {
    CS_DEF_FUNCNAME("rCsIoOpenWConfigLookup") ;
    RETCODE rResult ;
    PARSED_STRING *pParString ;
    char sPathToDevice[CS_DEVICE_PATH_BUFFER_LENGTH] ;
    CS_FILE DeviceTag ;

    CS_ENTER( sFuncName ) ;

    rResult = RETURN_CODE( CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED ) ;

    if ( *pIOChanDevice == CS_DEVICE_NOT_CONNECTED )  { 

        CS_COMMENT("Device not connected to by caller. Will connect.") ;

        if ( strcmp( sDevicePath, CS_NO_IO_PATH ) == CS_STR_EXACT_MATCH )  {

            CS_COMMENT("Path to device not provided by user." ) ;
            CS_COMMENT("Will get path to device from config. data." ) ;

            pParString = 
                ( PARSED_STRING *) CS_MALLOC( sizeof( PARSED_STRING ) ) ;

            if ( pParString == NULL )  {

                CS_COMMENT( "Failed to allocate memory for config. data." ) ;

                rResult = 
                    RETURN_CODE( CS_STATUS_ERROR, 
                        CS_FAILED_MEMORY_ALLOCATION ) ;

                rCsMsgPut( REASON( rResult ), "" ) ;

                CS_EXIT( sFuncName, rResult ) ;

                return rResult ;
            }

            rResult = rCsConfigFindKey( (char *)sKeyword, pParString ) ;

            if ( ! CS_SUCCESS( rResult ) )  {

                CS_COMMENT("Path to device not found in config. data." ) ;

                rResult = 
                    RETURN_CODE( CS_STATUS_ERROR, 
                    CS_CONFIG_DID_NOT_FIND_KEYWORD ) ;

                rCsMsgPut( REASON( rResult ), "%s", sKeyword ) ;

                CS_FREE( (void *) ( pParString ) ) ;

                CS_EXIT( sFuncName, rResult ) ;

                return rResult ;
            }

            CS_COMMENT("Path to device found in config. data." ) ;

            strcpy( sPathToDevice, pParString->sToken[wTokenIndex] ) ;

            CS_FREE( (void *) ( pParString ) ) ;

        }
        else {

            CS_COMMENT("Path to device provided by user." ) ;

            strcpy( sPathToDevice, sDevicePath ) ;

        }

        rResult = rCsIoOpenWithRetry(
            sPathToDevice,
            Write,
            uwConnectRetryMax,
            uwConnectRetrySleepSec,
            &DeviceTag,
            0 ) ;

        if ( ! CS_SUCCESS( rResult ) ) {

            CS_COMMENT("Failed to open connection." ) ;

            rResult = RETURN_CODE( CS_STATUS_ERROR, 
                CS_IOERR_OPEN_FAILURE ) ;

            rCsMsgPut( REASON( rResult ), "%s", sPathToDevice ) ;

            *pIOChanDevice = CS_DEVICE_NOT_CONNECTED ;

            CS_EXIT( sFuncName, rResult ) ;

            return rResult ;

        }
        else  {

            CS_COMMENT("Successfully opened connection to device." ) ;

            *pIOChanDevice = DeviceTag ;

            }
    }
    else {

        CS_COMMENT("Caller provided connection to device." ) ;

    }

    CS_EXIT( sFuncName, rResult ) ;

    return rResult ;

}
