#ifdef FILE_PROLOG
**************************************************************************
*- File: MHNETTLK.C - Network talker routines
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved
*
*-  Description:
*       Everythang needed to breed a network talker.
*
*-  Contents:
*       EXTERNAL rMhNetTalker       - Network talker main routine.
*       PRIVATE  uwPickUpMessages   - Pick up messages for network delivery.
*       PRIVATE  rCheckNetworkError - Check for fatal network error.
*       PRIVATE  rDeliverMessages   - Deliver the remote messages to the people.
*       PRIVATE  bPostNetworkRead   - Post read to network
*
**************************************************************************
#endif

#include    <string.h>                              /* string definitions */

#if defined(_CSAPI_BETA)

#include "csapi.h"

#else

#include    "cs.h"                                  /* CS definitions */

#endif

#include    "mh_msgs.h"                             /* MH error messages */

#include    "mhintrnl.h"
#include    "csintrnl.h"
#include    "mhtfm1gw.h"

#define NETWORK_FILESPEC        "SYSNET"            /* network file spec */
#define NETTALKER_CONFIG_KEY    "NETTALK_PARAMS"    /* nettalker config. key */
#define NETTALKER_CONFIG_VALID  "NETTALK_VALIDATE"  /* nettalker config. key */
#define NETTALKER_CONFIG_FORCE  "NETTALK_FORCE"     /* nettalker config. key */
#define UTC_CONFIG_KEY          "UTC_INTERVAL"      /* update interval (secs) */
#define UTC_UPDATE_INTERVAL     1                   /* index into token array */
#define KEEPALIVE_CONFIG_KEY    "KEEPALIVE"         /* periodic keepalives */
#define KEEPALIVE_INTERVAL      1                   /* index into token array */
#define KEEPALIVE_MAX           2
#define MAX_NET_MSG_SIZE        (MH_MAX_MSG_SIZE*2) /* max. network buffer */
#define SLEEP_TIME              1                   /* index into token array */
#define RETRY_COUNT             2                   /* index into token array */
#define LINK_ID                 3                   /* Index to Link ID param */
#define MINIMUM_NETTALK_PARAMS  3                   /* minimum params */
#define NT_GATEWAY              4                   /* optional T/F gateway */
#define NT_VALIDATION           5                   /* optional validation */
#define NT_FORCE_VALUES         6                   /* optional forced values */
#define LINK_STATUS_FILE        "LINKSTAT"          /* name of link sts. file */
#define LINK_STATUS_PRIORITY    2                   /* priority to send at */
#define LINK_DOWN               0
#define LINK_UP                 1
#define LINK_STARTUP            0xffff

/* Define if nettalker is to pass only one mh message at a time across links.*/
#define MH_NT_ONE_AT_A_TIME     1

/* First word of network message buffer for internal nettalker control msgs. */
#define MH_NT_CONTROL_MSG       0                   /* control string */
#define MH_NT_UTC_MSG           1                   /* UTC update */
/*
 * 21-Jan-2000  S. Freyder
 *
 * add MH_NT_TFM2_MSG.  this causes NetTalker to send a link status message
 * with bLinkStatus == 2.  given that recipients are using the CS_LINK_UP
 * macro to test whether a given message indicates a link up condition, this
 * message will appear (correctly) to be a link up indication.  TFM2 gives
 * the message additional meaning when bLinkStatus == 2, in that it
 * recognizes the upstream node as a TFM2 node, and then sends an upstream
 * SYNC message.  this is particularly important when a TFM2 system is running
 * in TFM1 <--> TFM2 gateway mode because the normal "generate sync message on
 * link up notification" logic is defeated because the TFM can't send anything
 * upstream until it knows whether the node is running TFM1 or TFM2.  this
 * would normally be determined when the first MHTFM_RELIABLE message was
 * received from the upstream node.  in the case of getseq however, no such
 * message can (or will) be received because the job of getseq is to ASK the
 * downstream node for a list of its RLink states (AKA a SYNC message).
 */
#define MH_NT_TFM2_MSG          2                   /* remote is TFM2 */

#define DEBUG_MSG_SIZE          132                 /* debug buffer size */
#define MH_NT_SERVER (pIDA->uwRetryMax == 0)        /* true if task is server */

#define COMMENT_LOG(_msg, _err)                                         \
    CS_COMMENT_BEGIN \
        "%s, STATUS=%d, REASON=%d", _msg, STATUS(_err), REASON(_err) \
    CS_COMMENT_END 

#define ERR_LOG(_err)       \
    rCsMsgPut(_err, NULL) ;

extern FILE *GpfArcsLog ;
extern CS_CVT *pCsCvt ;

#ifdef SIMULATOR
UWORD uwSimSource       = 0 ;           /* simulator source base */
UWORD uwSimDest         = 0 ;           /* simulator dest base */
UWORD uwSimNumSource    = 0 ;           /* simulator number of sources */
#endif

#define MH_DEBUG

#ifdef MH_DEBUG

#define     FMT_SIZE    16      /* format size */
/*
 * INPUTS:
 *  buffer      = pointer to input buffer
 *  n_bytes     = number of bytes to dump in the buffer
 *  record      = record number for header (0 = no header)
 *  output      = file pointer to receive resulting output
 *
 * OUTPUTS:
 *
 * RETURNS:
 *
 * CALLS:
 *
 * DESCRIPTION:
 *
 */

static void
dumper(
    char    *buffer,
    int     n_bytes,
    int     record,
    FILE    *output
){
    register int i, j ;         /* loop counters */
    int offset_count ;          /* offset counter */
    int working_size ;          /* current working size */
    int c ;             /* a character */
    char    *ch_ptr ;           /* a character pointer */
    char    hex_buf[(FMT_SIZE*3)+1] ;   /* hex buffer */
    char    asc_buf[FMT_SIZE+1] ;       /* ascii buffer */
    static  char hex_digits[] = { "0123456789ABCDEF" } ;


    if (record > 0)  {          /* if want header */
      fprintf(
            output,
            "Record number %d (%08X), %d (%04X) byte%s\n\n",
            record,record,n_bytes,n_bytes,
            (n_bytes!=1 ? "s" : "")
            ) ;
    }

    offset_count = 0 ;          /* reset offset counter */
    hex_buf[(FMT_SIZE*3)] = '\0' ;      /* terminate hex buffer */
    asc_buf[FMT_SIZE] = '\0' ;      /*   and ascii buffer */

    for (i=0; n_bytes > 0; ) {      /* for entire buffer */
      if (n_bytes >= FMT_SIZE)  {   /* if number of remaining bytes GE */
        working_size = FMT_SIZE ;       /* format size then */
      }                 /*   set working size to max */
      else {                /* otherwise... */
        working_size = n_bytes ;        /*   just keep the number */
      }
      ch_ptr = &hex_buf[3*FMT_SIZE-1] ; /* pointer to hex buffer */
      for(j=0 ; j < working_size ; j++)  {  /* for each byte */
        c = buffer[i++]&0xff ;      /* get next byte */
        if ((c < 32) || (c>=127)) {     /* if c is a non-printable */
          asc_buf[j] = '.' ;        /*  subsitute a dot for it */
        }
        else {              /* otherwise... */
          asc_buf[j] = c ;          /* just keep the character */
        }
        *ch_ptr-- = hex_digits[c&0xf] ; /* bottom */
        *ch_ptr-- = hex_digits[(c>>4)&0xf] ; /* and top */
        *ch_ptr-- = ' ' ;           /*   and a blank */
      }

      while (ch_ptr >= hex_buf)  {      /* while not start of buffer */
        *ch_ptr-- = ' ' ;           /* make it a blank */
      }

      for (j=working_size ; j<FMT_SIZE ; j++)  {
        asc_buf[j] = '.' ;          /* blank out unused ascii */
      }

      fprintf(output, "%s %s %06X\n", hex_buf, asc_buf, offset_count) ;
      offset_count = offset_count + working_size ;
      n_bytes = n_bytes - working_size ;
    }
}
#define DUMP_MSG(_p, _s)  if (CompIdTable[CompId].uDbugDump) \
    dumper(_p, _s, __LINE__, GpfArcsLog) ;
#else
#define DUMP_MSG(_p, _s)
#endif

typedef struct  {
    UCHAR   ucValType ;                         /* type of validation and/or */
#define VAL_TYPE_LITTLE_AND         0           /* and previous node */
#define VAL_TYPE_LITTLE_OR          1           /* or previous validation */
#define VAL_TYPE_BIG_AND            2           /* and previous validation */
#define VAL_TYPE_END                3           /* end of validation */
    UCHAR   ucValPosition ;                     /* position to be validated */
    UCHAR   ucValValue ;                        /* value required */
} NETTALK_VALIDATION ;

typedef struct  {
    UCHAR   ucForceType ;                       /* type of force node */
#define FORCE_TYPE_FORCE            0           /* force the value node */
#define FORCE_TYPE_END              1           /* end of force node */
#define FORCE_TYPE_COPY             2
    UCHAR   ucForcePosition ;                   /* position to be forced */
    UCHAR   ucForceValue ;                      /* forced value */
    UCHAR   ucForcePositionFrom ;               /* position to be forced from */
} NETTALK_FORCE ;

typedef struct  {
    CS_FILE LinkStatusFile ;                    /* link status file */
    ULONGWORD ulLinkId ;                        /* link ID */
    UWORD   uwLinkState ;                       /* last reported state */
    CS_FILE ReadHandle ;                        /* read handle */
    CS_FILE WriteHandle ;                       /* write handle */
    UWORD   uwNetReadEvent ;                    /* Net read event number */
    UWORD   uwNetWriteEvent ;                   /* Net write event number */
    UWORD   uwMhEvent ;                         /* MH read event */
    UWORD   uwSleepTime ;                       /* number of seconds to sleep */
    UWORD   uwSleepEvent ;                      /* event number for sleeping */
    ULONGWORD ulUTCTime ;                       /* ticks between UTC updates */
    ULONGWORD ulKeepAliveTime ;                 /* ticks between keepalives */
    time_t  tStartup ;                          /* when we started */
    UWORD   uwKeepAliveCount ;                  /* # of keepalives */
    UWORD   uwKeepAliveMax ;                    /* max before disconnect */
    UWORD   uwUTCEvent ;                        /* e.n. for UTC update timer */
    UWORD   uwKeepAliveEvent ;                  /* keepalive timer event */
    UWORD   uwRetryMax ;                        /* max retry count */
    UWORD   uwState ;                           /* current MH/NET state */
#define STATE_M_INIT                1           /* No outstanding requests */
#define STATE_M_NET_WRITE_POSTED    2           /* network I/O posted */
#define STATE_M_MH_READ_COMPLETED   4           /* MH read request completed */
#define STATE_M_NET_WRITE_REPOST    8           /* net. write repost needed */
#define STATE_M_NET_READ_POSTED     16          /* network read posted */
#define STATE_M_MH_READ_POSTED      32          /* read posted to MH */
    UWORD   uwMaxValidationArrayIdx ;
    UWORD   uwMaxForceArrayIdx ;
    DESTID  MyDestId ;
    BOOLEAN bSleepDone ;                        /* TRUE when sleep is done */
    BOOLEAN bExit ;
    char    pucNetWriteBuffer[MAX_NET_MSG_SIZE] ; /* network write buffer */
    char    pucNetReadBuffer[MAX_NET_MSG_SIZE] ; /* network read buffer */
    char    pucMhBuffer[MH_MAX_MSG_SIZE+sizeof (UWORD)]  ;  /* MH buffer */
    NETTALK_VALIDATION *pValidationArray ;      /* ptr to validation array */ 
    NETTALK_FORCE *pForceArray ;                /* ptr to force array */ 
} NETTALK_IMPURE_DATA ;

MODULE_ID ;                                         /* module information */

static const COMP_ID CompId = MH ;                  /* set the comp. id. */

static UWORD uwPickUpMessages(NETTALK_IMPURE_DATA *pIDA) ;

static RETCODE rCheckNetworkError(NETTALK_IMPURE_DATA *pIDA) ;

static RETCODE rDeliverMessages(NETTALK_IMPURE_DATA *pIDA,
    char *pcNetBuf, UWORD uwNetBufSize) ;

static BOOLEAN bOpenNetwork(NETTALK_IMPURE_DATA *pIDA);

static BOOLEAN bMessageIsValid(NETTALK_IMPURE_DATA *pIDA,
    char *pcNetBuf, size_t uwNetBufSize) ;

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: bPostNetworkRead - Post a read request to the network.
**************************************************************************
*
*-  Description:
*       Posts a read request to the network.  Issues appropriate messages
*       to the log if it fails.
*
*-  Return Values:
*       TRUE    - Network read successfully posted
*       FALSE   - Network read was not posted
**************************************************************************
#endif

static BOOLEAN
bPostNetworkRead(
    NETTALK_IMPURE_DATA *pIDA               /* -> impure area */
){
    RETCODE rStatus ;
    size_t  NetNumRead ;                    /* # of bytes read from net */

    rStatus = rCsIoRead(                    /* post a read to the net */
        pIDA->pucNetReadBuffer,             /* buffer */
        sizeof (char),                      /* item size */ 
        sizeof (pIDA->pucNetReadBuffer),    /* # of items */
        &NetNumRead,                        /* # of items read */
        pIDA->ReadHandle) ;
    if (!(CS_SUCCESS(rStatus)))  {          /* if error posting */
        COMMENT_LOG("Network read", rStatus) ;  /* log this error */
        ERR_LOG(MH_NETWORK_READ_FAILURE) ;  /* send message to the log */
    }
    else  {                                 /* otherwise... */
        CS_COMMENT("NetRead posted") ;
        pIDA->uwState |= (STATE_M_NET_READ_POSTED) ;    /* flag read posted */
        return(TRUE) ;                      /* success */
    }
    return(FALSE) ;                         /* failure */    
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vNetTalkLogError - Log error message to arcs log.
**************************************************************************
*
*-  Description:
*       Logs the specified error text, status and reason to the arcs log.
*
*-  Return Values:
*       None.
**************************************************************************
#endif

static void
vNetTalkLogError(
    char    *sErrorText,
    RETCODE rc
){
    CS_LPRINTF("%s status %d reason %d",sErrorText,STATUS(rc),REASON(rc)) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vReportLinkStatus - Report change in link state.
**************************************************************************
*
*-  Description:
*       Generates link status change message and updates shared memory
*       task status to reflect new link state (up or down).  If the
*       link is down, future sends are disabled.
*
*-  Return Values:
*       None.
**************************************************************************
#endif

void
vReportLinkStatus(
    NETTALK_IMPURE_DATA *pIDA,              /* I  -> impure data area */
    UWORD   uwLinkState                     /* I  new link state */
){
    size_t  stNumItems ;                    /* # of items written */
    CS_TX_LINK_STATUS LinkStatus ;          /* link status info */
    UWORD   uwBytesFlushed ;

    rCsIoControl(STDMHIN,CSIOCTL_SET(CSIOCTL_TASK_STATUS),
        uwLinkState|(uwLinkState == LINK_DOWN ? MH_SEND_DISABLED : 0),0) ;
    pIDA->uwKeepAliveCount = 0 ;
    if (uwLinkState == pIDA->uwLinkState)  {    /* if no change in state */
        return ;                            /* we're done */
    }
    pIDA->uwLinkState = uwLinkState ;       /* remember new link state */
    vTfm1GwLinkStatusChange((BOOLEAN)(pIDA->uwLinkState == LINK_UP)) ;
    if (uwLinkState == LINK_DOWN)  {        /* link going down */
        CS_COMMENT_BEGIN
            "Flushing messages"
        CS_COMMENT_END;
        while ((uwBytesFlushed=uwPickUpMessages(pIDA)) != 0)  {
            CS_COMMENT_BEGIN
                "%d bytes flushed",
                 *((UWORD *)pIDA->pucMhBuffer)
            CS_COMMENT_END ;
            *((UWORD *)pIDA->pucMhBuffer) = 0 ; /* clear the length */
        }
        CS_COMMENT("Flush done") ;
        *((UWORD *)pIDA->pucMhBuffer) = 0 ; /* reset count */
    }
    else if (uwLinkState == LINK_UP)  {     /* link is coming up */
        CS_COMMENT_BEGIN
            "Link up"
        CS_COMMENT_END;

    }
    /*
     * if link status messages are enabled, then send one.
     */
    if (pIDA->LinkStatusFile != -1)  {      /* if have link status file */
        LinkStatus.uwTxId = CS_TXID_LINK_STATUS ;   /* set transaction ID */
        LinkStatus.ulLinkId = pIDA->ulLinkId ;      /*  and link ID */
        LinkStatus.bLinkStatus = (BOOLEAN)uwLinkState ; /*  and link state */
        rCsIoWrite((P_VOID)&LinkStatus,sizeof (char),sizeof LinkStatus,
            &stNumItems,pIDA->LinkStatusFile) ;     /* send the message */
    }
}

static RETCODE
rNetTalkSendControlMsg(
    NETTALK_IMPURE_DATA *pIDA,
    UWORD   uwMsgType,
    void    *pvMsgData,
    UWORD   uwDataLen
){
/*
 * sends the specified control message to the remote node if the write channel
 * is available.  if the write channel is not available, returns with a warning
 * status.
 */
    RETCODE rc ;
    size_t  stNumItems ;

    if( pIDA->uwLinkState==LINK_UP && 
        !(pIDA->uwState & STATE_M_NET_WRITE_POSTED) &&
        !(pIDA->uwState & STATE_M_NET_WRITE_REPOST) &&
        !(pIDA->uwState & STATE_M_MH_READ_COMPLETED) )  {
        ((UWORD *)(pIDA->pucNetWriteBuffer))[0] = uwMsgType ;
        if (uwDataLen != 0)  {
            memcpy(&pIDA->pucNetWriteBuffer[sizeof (UWORD)],pvMsgData,uwDataLen) ;
        }
        rc = rCsIoWrite(
            pIDA->pucNetWriteBuffer,        /* send the buffer */
            1,sizeof (UWORD)+uwDataLen,     /* to the remote node */
            &stNumItems,
            pIDA->WriteHandle) ;
        DUMP_MSG(pIDA->pucNetWriteBuffer, sizeof(UWORD)+uwDataLen) ;
        
        if (!(CS_SUCCESS(rc)))  {           /* if error writing */
            vNetTalkLogError("CTL Msg write",rc) ;
            rc = rCheckNetworkError(pIDA) ;
        }
        else  {
            CS_COMMENT_BEGIN
                "Sent CTL msg type 0x%04X",
                uwMsgType
            CS_COMMENT_END
            pIDA->uwState |= STATE_M_NET_WRITE_POSTED ;
        }
    }
    else  {
        rc = RETURN_CODE(CS_STATUS_WARNING,CS_REASON_UNSPECIFIED) ;
    }
    return(rc) ;
}

static void
vRequestUTCUpdate(
    NETTALK_IMPURE_DATA *pIDA               /* I  -> impure data area */
){
    RETCODE rStatus ;                           /* call status */
    time_t  UtcTime ;
/*
 * if this is a client with time updates enabled, reset the timer to trigger the
 * next time update request, then send the time.
 */
    if((!MH_NT_SERVER) && (pIDA->ulUTCTime != 0)){
        rStatus = rCsSetTimer(pIDA->uwUTCEvent, 
            pIDA->ulUTCTime, pIDA->uwUTCEvent) ;
        if (!(CS_SUCCESS(rStatus)))  {          /* if error setting timer */
            vNetTalkLogError("UTC SetTimer",rStatus) ; /* log error */
        }
    }
/*
 * fire off the current UTC time.  this could be either a request for UTC time,
 * or a reply to a request.
 */
    UtcTime = CS_GET_UTC_TIME ;
    if (CS_SUCCESS(rNetTalkSendControlMsg(pIDA,MH_NT_UTC_MSG,&UtcTime,
        sizeof UtcTime)))  {
        CS_COMMENT_BEGIN
            "Sent UTC time 0x%lX",
            UtcTime
        CS_COMMENT_END;
    }
    return ;                        /* return w/o status */
}

#ifdef INTERNAL_PROLOG
***************************************************************************
*-  Name:  rMhNetTalker - Network talker.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       RETCODE
*       rMhNetTalkMain(
*           );
*
*-  Description:
*       Reads messages from the network link and calls the appropriate
*       routine to queue the message to the correct message queue.  Pulls
*       message from the outbound message queue for the remote node and
*       sends those message across the network link to the remote
*       network talker.
*
*-  Algorithm:
*       Initialize variables as needed.
*       CALL ''rCsInit'' in order to initialize CS.
*       IF the call to rCsInit indicates failure THEN
*           Use the macro COMMENT_LOG in order to log the error when
*               debug is turned on for MH.
*           RETURN the status from the call to ''rCsInit''.
*       ENDIF.
*       Read the needed configuration information from the config. file.
*       IF the lookup failed THEN
*           Use the macro COMMENT_LOG in order to log the error when
*               debug is turned on for MH.
*           RETURN the status from the lookup.
*       ENDIF.
*       Convert the parameters to the needed type as required.
*       Enable raw data mode for STDMHIN.
*       IF failed THEN
*           Use the macro COMMENT_LOG in order to log the error when
*               debug is turned on for MH.
*           RETURN the status.
*       ENDIF.
*       Enable raw data mode for STDMHOUT.
*       IF failed THEN
*           Use the macro COMMENT_LOG in order to log the error when
*               debug is turned on for MH.
*           RETURN the status.
*       ENDIF.
*       Enable non-blocking for STDMHIN.
*       IF failed THEN
*           Use the macro COMMENT_LOG in order to log the error when
*               debug is turned on for MH.
*           RETURN the status.
*       ENDIF.
*       Get the event number for STDMHIN.
*       IF failed THEN
*           Use the macro COMMENT_LOG in order to log the error when
*               debug is turned on for MH.
*           RETURN the status.
*       ENDIF.
*       CALL ''bOpenNetwork'' WITH a pointer to a CS file handle for reading
*           information, a pointer to a CS file handle for sending, 
*           thea network read event number, the network write event number,
*           the time to sleep when opening a connection fails, and a counter
*           which specifies the number of times to retry a connection before
*           logging the failure, and a pointer to the impure data area.
*       IF ''bOpenNetwork'' returns ''FALSE'' THEN
*           RETURN CS_STATUS_ERROR, CS_REASON_UNSPECIFIED.
*       ENDIF.
*       IF an initial read cannot be posted THEN
*           CALL ''CheckNetworkError'' to process the failure.
*           IF ''CheckNetworkError'' returns a non-success status THEN
*               RETURN that same status.
*           ENDIF.
*       ENDIF.
*
*       LOOP FOREVER
*           IF we have no outstanding I/O requests OR we have no network I/Os
*               posted AND we no longer have a read posted to MH THEN
*               IF a network repost is not needed THEN
*                   CALL ''uwPickUpMessages'' in order to fill the network
*                       message buffer.
*               ENDIF.
*               IF there is some information in our network message buffer THEN
*                   CALL ''rCsIoWrite'' WITH a pointer to a write buffer, the size
*                       of the write buffer, a pointer to receive the number of
*                       characters written and the write file handle, this is a
*                       non-blocking write.
*                   IF the call to ''rCsIoWrite'' indicates failure THEN
*                       Use the macro COMMENT_LOG in order to log the error when
*                           debug is turned on for MH.
*                       Use the macro ERR_LOG to log the error to the log file.
*                       CALL ''rCheckNetworkError'' WITH pointers to needed
*                           variables.
*                       IF the call to ''rCheckNetworkError'' indicates 
*                           FAILURE THEN
*                           RETURN the status using RETURN_ERROR macro.
*                       ENDIF.
*                       Flag that we need to repost the network buffer.
*                   ELSE
*                       Flag we have posted a write to the network.
*                       Clear the repost flag.
*                   ENDIF.
*               ENDIF.
*           ENDIF.
*
*           Wait for one of the outstanding requests to complete.
*           IF failed THEN
*               Use the macro COMMENT_LOG in order to log the error when
*                   debug is turned on for MH.
*               RETURN the status using RETURN_ERROR macro.
*           ENDIF.
*
*           IF the read to MH completed THEN
*               Use the macro COMMENT_LOG in order to log the fact that
*                   the read to MH has completed.
*               Flag that the read to MH completed.
*           ENDIF.
*
*           IF the network read request completed THEN
*               Use the macro COMMENT_LOG in order to log the fact that
*                   the network read has completed.
*               Flag that the network read completed.
*               IF the status of the read request indicates failure THEN
*                   Use the macro COMMENT_LOG in order to log this failure
*                       when debug is turned on for MH.
*                   CALL ''rCheckNetworkError'' WITH pointers to needed variables.
*                   IF the call to ''rCheckNetworkError'' indicates 
*                       FAILURE THEN
*                       RETURN the status using RETURN_ERROR macro.
*                   ENDIF.
*               ELSE
*                   Obtain the number of bytes read.
*                   CALL ''rDeliverMessages'' with a pointer to the network read
*                       buffer, and the number of bytes read.
*                   IF the call to ''rDeliverMessages'' indicates failure THEN
*                       Use the macro COMMENT_LOG in order to lof this failure
*                           when debug is turned on for MH.
*                   ENDIF.
*                   CALL ''rCsIoRead'' WITH a pointer to the network read
*                       buffer, the size of the network read buffer, a pointer
*                       to a UWORD to for the returned size, and  a pointer to
*                       the network using the network file handle returned by
*                       the previous call to ''bOpenNetwork''.
*                   IF failed THEN
*                       Use the macro COMMENT_LOG in order to log the error when
*                           debug is turned on for MH.
*                       Use the macro ERR_LOG to log the error to the log file.
*                       CALL ''rCheckNetworkError'' WITH pointers to needed
*                           variables.
*                       IF the call to ''rCheckNetworkError'' indicates 
*                           failure THEN
*                           RETURN the status using RETURN_ERROR macro.
*                       ENDIF.
*                   ELSE
*                       Flag that we have a network read posted.
*                   ENDIF.
*               ENDIF.
*           ENDIF.
*
*           IF the network write request completed THEN
*               Use the macro COMMENT_LOG in order to log the fact that
*                   the network write has completed.
*               IF the status of the read request indicates failure THEN
*                   Use the macro COMMENT_LOG in order to log this failure
*                       when debug is turned on for MH.
*                   CALL ''rCheckNetworkError'' WITH pointers to needed variables.
*                   IF the call to ''rCheckNetworkError'' indicates 
*                       FAILURE THEN
*                       RETURN the status using RETURN_ERROR macro.
*                   ENDIF.
*                   Flag that we need a network write repost.
*               ELSE
*                   Flag that the network write has completed.
*               ENDIF.
*           ENDIF.
*       ENDLOOP.
*
*-  Implicit Inputs:
*       None.
*
*-  Implicit Outputs:
*       None.
*
*-  Return Values:
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:

*       None.
*
*-  Database Tables Accessed:
*       None.
*
*-  System Dependencies:
*       None.
*
*-  Notes:
*       None.
*
*+  Revision History:
*       3-Oct-1996  S. Freyder      Do not enable UTC updates if UTC_INTERVAL
*                                   is set to 0.
*       10-Oct-1996 S. Freyder      Move rCsInit call out of rMhNetTalkMain
*                                   so that we don''t alter link status if rCsInit
*                                   fails (causes an access violation).
*       12-Oct-1996 S. Freyder      Remove UTC_INTERVAL default of one minute so
*                                   the default is now "no UTC update requests".
*       29-Jun-1999 R. Viele        Add message validation for RMA messages
*        7-Jun-2000 S. Freyder      TFM1 gateway support (TFM2-->TFM1 flow)
*       29-Nov-2001 J. Flowers      Add Force support to copy characters from
*                                   one location within the buffer to another.
*
***************************************************************************
#endif

static RETCODE rMhNetTalkMain(NETTALK_IMPURE_DATA *) ;

#if defined(_CSAPI_BETA)

typedef struct  {
    UWORD ulLinkId ;
    CSOBJECT csoLink ;
} MYSB ;

static RETCODE
rLinkRead(
    CSOBJECT Object,
    RETCODE rc,
    char    *sBuffer,
    ULONGWORD ulLength,
    void    *pvParam
){
    MYSB *pSB = pvParam ;

    return(CS_RETCODE_SUCCESS) ;

}

#endif

RETCODE
rMhNetTalker(
    void
){
    RETCODE rc ;
    NETTALK_IMPURE_DATA *pImpureData ;          /* impure data area */

    if (!CS_SUCCESS(rc=rCsInit()))  {           /* if failure */
        return(rc) ;                            /* return w/status */
    }

#if defined(_CSAPI_BETA)
    {

    MYSB *pSB ;

static CS_OBJ_BEGIN(Objects)
    CS_OBJ(MYSB,csoLink,    "link",         1024,  rLinkRead),
        CS_OBJ_IMMEDIATE,
CS_OBJ_END

static CS_CFG_BEGIN(ConfigTable)
    CS_CFG(MYSB,ulLinkId,       "link_id",          CS_KT_INTEGER,0),
CS_CFG_END

        rc = rCsInitialize(Objects,ConfigTable,&pSB) ;
    }

#endif

    pImpureData = CS_CALLOC(sizeof *pImpureData) ;
    if (pImpureData == NULL)  {
        CS_LPRINTF("Impure data alloc failure (%u bytes).\n",
            sizeof *pImpureData) ;
        return(RETURN_CODE(CS_STATUS_FATAL,CS_REASON_INSUF_MEMORY)) ;
    }

    pImpureData->LinkStatusFile = -1 ;          /* assume no link status */
    pImpureData->uwLinkState = LINK_STARTUP ;   /* link starting */
    pImpureData->tStartup = CS_GET_UTC_TIME ;   /* remember startup time */
    rc = rMhNetTalkMain(pImpureData) ;          /* be a nettalker */
    vReportLinkStatus(pImpureData,LINK_DOWN) ;  /* link is now down */
    return(rc) ;                                /* yield result */
}

RETCODE
rMhToFromNetwork(
    NETTALK_IMPURE_DATA *pIDA                   /* I  -> impure data */
){
    RETCODE rStatus ;                           /* call status */
    RETCODE rIoStatus ;                         /* call status */
    UWORD   uwBufferLength ;                    /* length of buffer */
    size_t  stNumItems ;                        /* items written */
    UWORD   uwTransferCount ;                   /* transfer count */

    if ((pIDA->uwState & STATE_M_INIT) ||   /* if no outstanding requests */
        ((!(pIDA->uwState & STATE_M_NET_WRITE_POSTED)) && /* or No network I/O */
         (pIDA->uwState & STATE_M_MH_READ_COMPLETED))) {  /*  and no MH read */

        pIDA->uwState &= (~STATE_M_INIT) ;  /* clear init flag */
        if (!(pIDA->uwState &
            STATE_M_NET_WRITE_REPOST))  {   /* no repost needed */
            uwBufferLength = uwPickUpMessages(pIDA) ;
        }
        if (uwBufferLength > 0)  {          /* if have a network buffer */
            rStatus = rCsIoWrite(
                pIDA->pucNetWriteBuffer,        /* send the buffer */
                sizeof (char), uwBufferLength,  /* to the remote node */
                &stNumItems,
                pIDA->WriteHandle) ;
            CS_COMMENT("NetWrite posted") ;
            DUMP_MSG(pIDA->pucNetWriteBuffer, uwBufferLength) ;
            if (!(CS_SUCCESS(rStatus)))  {      /* if error posting */
                COMMENT_LOG("Network write", rStatus) ; /* log this error */
                ERR_LOG(MH_NETWORK_WRITE_FAILURE) ;
                rStatus = rCheckNetworkError(pIDA) ;
                if (!(CS_SUCCESS(rStatus)))  {  /* if failure */
                    return(rStatus) ;           /* return w/status */
                }
#if 0
                pIDA->uwState |=                /* flag repost needed */
                    (STATE_M_NET_WRITE_REPOST) ;
#endif
            }
            else  {
                pIDA->uwState |=                    /* remember we posted */
                    (STATE_M_NET_WRITE_POSTED) ;    /* a write to the net */
                pIDA->uwState &=                    /* clear repost flag */
                    (~STATE_M_NET_WRITE_REPOST) ;
            }
        }
    }
    CS_COMMENT_BEGIN
        "State: %s %s %s\n",    /* the newline is intentional */
        (pIDA->uwState & STATE_M_NET_WRITE_POSTED)?"NetWritePosted":"",
        (pIDA->uwState & STATE_M_NET_READ_POSTED)?"NetReadPosted":"",
        (pIDA->uwState & STATE_M_MH_READ_COMPLETED)?"MhReadCompleted":""
    CS_COMMENT_END

    if (pIDA->bExit)  {
        return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED)) ;
    }

    rStatus = rCsWaitEvents(                /* wait for */
        pIDA->uwNetWriteEvent,              /*  network write complete */
        pIDA->uwNetReadEvent,               /*   or net read complete */
        pIDA->uwMhEvent,                    /*    or MH read complete */
        pIDA->uwSleepEvent,                 /* retry timer */
        pIDA->uwUTCEvent,                   /* UTC update timer */
        pIDA->uwKeepAliveEvent,             /* keepalive timer */
        CS_NULLEVENT) ;                     /* completes */
    if (!(CS_SUCCESS(rStatus)))  {          /* if error in wait */
        COMMENT_LOG("rCsWaitEvents", rStatus) ; /* log this error */
    }

    rStatus = rCsClearEvent(
        pIDA->uwSleepEvent) ;               /* clear sleep event */
    if (!(CS_SUCCESS(rStatus)))  {          /* if can't clear it */
        COMMENT_LOG("rCsClearEvent", rStatus) ; /* log this error */
        return(rStatus) ;                   /* yield error */
    }
    else if (REASON(rStatus) == CS_REASON_EVENT_WAS_SET)  {  /* if sleep done */
        pIDA->bSleepDone = TRUE ;           /* remember so */
    }

    rStatus = rCsClearEvent(
        pIDA->uwUTCEvent) ;                 /* clear UTC event */
    if (!(CS_SUCCESS(rStatus)))  {          /* if can't clear it */
        COMMENT_LOG("rCsClearEvent", rStatus) ; /* log this error */
        return(rStatus) ;                   /* yield error */
    }
    else if (REASON(rStatus) ==             /* if the flag is set */
        CS_REASON_EVENT_WAS_SET)  {         /*  update UTC */
        CS_COMMENT("UTC update event") ;
        vRequestUTCUpdate(pIDA);
    }

    if (REASON(rCsClearEvent(pIDA->uwKeepAliveEvent)) == CS_REASON_EVENT_WAS_SET) {
        rCsSetTimer(pIDA->uwKeepAliveEvent,pIDA->ulKeepAliveTime,
            pIDA->uwKeepAliveEvent) ;
        CS_COMMENT("Keepalive Event") ;
        if (pIDA->uwKeepAliveMax > 0)  {
            if (pIDA->uwKeepAliveCount >= pIDA->uwKeepAliveMax)  {
                CS_LPRINTF("Keepalive Timeout %d %d\n",
                    pIDA->uwKeepAliveCount,pIDA->uwKeepAliveMax) ;
                rStatus = rCheckNetworkError(pIDA) ;
                if (!(CS_SUCCESS(rStatus)))  {   /* if failure */
                    return(rStatus) ;           /* return w/status */
                }
            }
        }
        if (CS_SUCCESS(rNetTalkSendControlMsg(pIDA,MH_NT_CONTROL_MSG,
            "Alive",6)))  {
            pIDA->uwKeepAliveCount++ ;
        }
        else  {
            CS_CLPRINTF("Keepalive transmission suppressed.\n") ;
        }
    }
    if (!(pIDA->uwState &                   /* if mh read is pending.. */
        STATE_M_MH_READ_COMPLETED))  {
        rStatus = rCsClearEvent(
            pIDA->uwMhEvent) ;              /* clear MH event flag */
        if (!(CS_SUCCESS(rStatus)))  {      /* if can't clear it */
            COMMENT_LOG("rCsClearEvent", rStatus) ; /* log this error */
            return(rStatus) ;               /* yield status */
        }
        if (REASON(rStatus) ==              /* if the flag is set */
            CS_REASON_EVENT_WAS_SET)  {     /*  then we have a message */
            CS_COMMENT("MH read event") ;
            pIDA->uwState = pIDA->uwState |
                STATE_M_MH_READ_COMPLETED ; /* remember we have data */
        }
    }

    rStatus = rCsClearEvent(
        pIDA->uwNetReadEvent) ;             /* check network read */
    if (!(CS_SUCCESS(rStatus)))  {          /* if can't clear it */
        COMMENT_LOG("rCsClearEvent", rStatus) ; /* log this error */
        return(rStatus) ;                   /* yield status */
    }
    if (REASON(rStatus) ==                  /* if flag was set */
        CS_REASON_EVENT_WAS_SET)  {         /*  then net read is done */
        CS_COMMENT("NetRead event") ;
        pIDA->uwState &=                    /* flag no network read */
            (~STATE_M_NET_READ_POSTED) ;    /*  is posted */
        rStatus = rCsIoControl(
            pIDA->ReadHandle,               /* get network read status */
            CSIOCTL_GET(CSIOCTL_STATUS), 0, &rIoStatus) ;
        if (!(CS_SUCCESS(rStatus)))  {      /* if error getting status */
            COMMENT_LOG("rCsIoControl()", rStatus) ;    /* log the error */
            return(rStatus) ;               /* yield status */
        }
        if (!(CS_SUCCESS(rIoStatus)))  {    /* if failure reading data */
            COMMENT_LOG("rCsIoControl()", rIoStatus) ;  /* log the error */
            rStatus = rCheckNetworkError(pIDA) ;
            if (!(CS_SUCCESS(rStatus)))  {   /* if failure */
                return(rStatus) ;           /* return w/status */
            }
        }
        else  {                             /* got good data - send to MH */
            rStatus = rCsIoControl(
                pIDA->ReadHandle,           /* get number of bytes read */
                CSIOCTL_GET(CSIOCTL_TRANSFER_COUNT),0,
                &uwTransferCount) ;
            if (!(CS_SUCCESS(rStatus)))  {  /* if error */
                COMMENT_LOG("rCsIoControl()", rStatus) ;    /* log it */
                return(rStatus) ;           /* yield status */
            }
            if (!pIDA->pValidationArray ||
                (uwTransferCount >= sizeof(MH_STATUS))) {
                rStatus = rDeliverMessages(     /* post the network packet */
                    pIDA,                       /* -> impure area */
                    pIDA->pucNetReadBuffer,     /* network read buffer */
                    uwTransferCount             /* number of bytes read */
                ) ;
                if (!(CS_SUCCESS(rStatus)))  {  /* if error */
                    COMMENT_LOG("rDeliverMessages()", rStatus) ;
                }
            }
            if (!bPostNetworkRead(pIDA))  {     /* if can't repost read */
                rStatus = rCheckNetworkError(pIDA) ;    /* check status */
                if (!(CS_SUCCESS(rStatus)))  {  /* if failure */
                    return(rStatus) ;           /* return w/status */
                }
            }
        }
    }

    rStatus = rCsClearEvent(
        pIDA->uwNetWriteEvent) ;            /* clear the event flag */
    if (!(CS_SUCCESS(rStatus)))  {          /* if can't clear it */
        COMMENT_LOG("rCsClearEvent", rStatus) ; /* log the error */
        return(rStatus) ;                   /* yield status */
    }
    if (REASON(rStatus) == CS_REASON_EVENT_WAS_SET)  { /* if flag was set */
        CS_COMMENT("NetWrite event") ;
        pIDA->uwState = pIDA->uwState &     /* clear the Net I/O posted */
            (~STATE_M_NET_WRITE_POSTED) ;   /* flag */
        rStatus = rCsIoControl(
            pIDA->WriteHandle,              /* get network read status */
            CSIOCTL_GET(CSIOCTL_STATUS), 0, &rIoStatus) ;
        if (!(CS_SUCCESS(rStatus)))  {      /* if error getting status */
            COMMENT_LOG("rCsIoControl()", rStatus) ;    /* log the error */
            return(rStatus) ;               /* yield status */
        }
        if (!(CS_SUCCESS(rIoStatus)))  {    /* if error sending data */
            COMMENT_LOG("rCsIoControl()", rIoStatus) ; /* log the error */
            rStatus = rCheckNetworkError(pIDA) ;
            if (!(CS_SUCCESS(rStatus)))  {  /* if failure */
                return(rStatus) ;           /* return w/status */
            }
#if 0
            pIDA->uwState =                 /* remember need to repost */
                (pIDA->uwState | STATE_M_NET_WRITE_REPOST) ;
#endif
        }
    }     
    return(rStatus) ;           /* return w/status */
}

static RETCODE
rMhNetTalkMain(
    NETTALK_IMPURE_DATA *pIDA                   /* I  -> impure data */
){
    RETCODE rStatus ;                           /* call status */
    PARSED_STRING   ParsedString ;              /* our config. information */
    size_t  MhNumRead ;
    UWORD   uwHoldValNumber ;
    int     iHoldPosition ;
    int     iHoldValue ;
    int     iHoldPositionFrom ;
    UWORD   uwI ;
    char    *pStr ;

    if (!bTfm1GwInit(&ParsedString))  {
        CS_LPRINTF("TFM1 gateway initialization failed!\n") ;
        return(RETURN_CODE(CS_STATUS_FATAL,CS_REASON_UNSPECIFIED)) ;
    }

    *((UWORD *)pIDA->pucNetWriteBuffer) = 0 ;   /* flag buffer empty */
    *((UWORD *)pIDA->pucMhBuffer) = 0 ;         /*  and this one too */

    rCsIoControl(STDMHOUT,CSIOCTL_GET(CSIOCTL_SOURCE),0,&pIDA->MyDestId) ;
    rStatus = rCsConfigFindKey(                 /* get my config. information */
        NETTALKER_CONFIG_KEY,                   /* the key to search on */
        &ParsedString                           /* buffer to place string */
        ) ;
    if (!(CS_SUCCESS(rStatus)))  {              /* if error */
        COMMENT_LOG("rCSConfigFindKey()", rStatus) ;    /* log the error */
        return(rStatus) ;                       /* return w/status */
    }
    if (ParsedString.wNumTokens < MINIMUM_NETTALK_PARAMS)  {
        CS_COMMENT("Insuf. nettalk_params") ;
        return(RETURN_CODE(CS_STATUS_ERROR, CS_REASON_UNSPECIFIED)) ;
    }
    /*
     * check here for the optional gateway parameter.  when true, gateway mode is
     * enabled.  this means that guaranteed messages will not be routed to the
     * TFM.  this is used when building transparent gateways.  an example of this
     * is a DECnet/TCP gateway where one nettalker speaks TCP, and the other speaks
     * DECnet.  in this case we won't have or want a local TFM - we just want
     * the protocol conversion.  the way to keep messages from going to the TFM is
     * to set the "I am the TFM" flag that is referenced in MHSEND.
     */
    if (ParsedString.wNumTokens > NT_GATEWAY)  {
        if (atoi(ParsedString.sToken[NT_GATEWAY]))  {
            pCsCvt->csflags1.uIsTFM = TRUE;     /* pretend to be the TFM */
            CS_LPRINTF("Gateway mode enabled.") ;
        }
    }
    /*
     * check to see if message validation is required and allocate memory 
     */
    CS_COMMENT("Checking for Validation nettalk_params") ;
    pIDA->pValidationArray = NULL ;
    if (ParsedString.wNumTokens > NT_VALIDATION)  {
        if (atoi(ParsedString.sToken[NT_VALIDATION]))  {
            CS_COMMENT("Validation enabled") ;
            pIDA->uwMaxValidationArrayIdx = 
                atoi(ParsedString.sToken[NT_VALIDATION]) ; 
            pIDA->pValidationArray =
                CS_MALLOC((sizeof(NETTALK_VALIDATION))*
                          (pIDA->uwMaxValidationArrayIdx+1)) ;
            if (pIDA->pValidationArray == NULL)  {
                CS_LPRINTF("Validation array alloc failure (%u bytes).\n",
                    ((sizeof(NETTALK_VALIDATION))*
                     pIDA->uwMaxValidationArrayIdx)) ;
                return(RETURN_CODE(CS_STATUS_FATAL,CS_REASON_INSUF_MEMORY)) ;
            }
        }
    }
    /*
     * check to see if forcing of message values is required and allocate
     * memory 
     */
    pIDA->pForceArray = NULL ;
    if (ParsedString.wNumTokens > NT_FORCE_VALUES)  {
        if (atoi(ParsedString.sToken[NT_FORCE_VALUES]))  {
            pIDA->uwMaxForceArrayIdx = 
                atoi(ParsedString.sToken[NT_FORCE_VALUES]) ; 
            pIDA->pForceArray =
                CS_MALLOC((sizeof(NETTALK_FORCE))*
                          (pIDA->uwMaxForceArrayIdx+1)) ;
            if (pIDA->pForceArray == NULL)  {
                CS_LPRINTF("Force array alloc failure (%u bytes).\n",
                    ((sizeof(NETTALK_FORCE))*
                     pIDA->uwMaxForceArrayIdx)) ;
                return(RETURN_CODE(CS_STATUS_FATAL,CS_REASON_INSUF_MEMORY)) ;
            }
        }
    }
    pIDA->uwSleepTime = atoi(ParsedString.sToken[SLEEP_TIME])*CS_TPS ;
    pIDA->uwRetryMax = (UWORD) atoi(ParsedString.sToken[RETRY_COUNT]) ;
    pIDA->ulLinkId = strtol(ParsedString.sToken[LINK_ID],NULL,0) ;
    /*
     * if message validation required, load the validation array 
     */
    if (pIDA->pValidationArray) {
        uwHoldValNumber = 0 ;
        uwI = 0 ;
        rStatus = rCsConfigGetFirst(NETTALKER_CONFIG_VALID, &ParsedString);
        while ( CS_SUCCESS( rStatus ) ) {
            if (ParsedString.wNumTokens > 2) {
                CS_COMMENT_BEGIN
                    "%s", ParsedString.sToken[2]
                CS_COMMENT_END
                pStr = ParsedString.sToken[2] ;
                if (uwHoldValNumber != (UWORD) atoi(ParsedString.sToken[1])) {
                    pIDA->pValidationArray[uwI].ucValType = VAL_TYPE_BIG_AND ;
                    uwHoldValNumber = (UWORD) atoi(ParsedString.sToken[1]);
                }
                else {
                    pIDA->pValidationArray[uwI].ucValType = VAL_TYPE_LITTLE_OR ;
                }
                while ( *pStr != '\0' ) { 
                    if (*pStr == '|') {
                        pStr++ ;
                        pIDA->pValidationArray[uwI].ucValType =
                            VAL_TYPE_LITTLE_OR ;
                    }
                    if (*pStr != '\0') {
                        sscanf(pStr, "%2d%2x", &iHoldPosition, &iHoldValue) ;
                        CS_COMMENT_BEGIN 
                            "Loading Validation %d,%d,%02x-",
                            pIDA->pValidationArray[uwI].ucValType,
                            iHoldPosition,
                            iHoldValue
                        CS_COMMENT_END
                        pIDA->pValidationArray[uwI].ucValPosition =
                            (UCHAR) iHoldPosition ;
                        pIDA->pValidationArray[uwI].ucValValue =
                            (UCHAR) iHoldValue ;
                        pStr += 4 ;
                        uwI++ ;
                        if (uwI > pIDA->uwMaxValidationArrayIdx) {
                            break ;
                        } 
                        pIDA->pValidationArray[uwI].ucValType =
                            VAL_TYPE_LITTLE_AND ;
                    }  
                }

            }
            if (uwI > pIDA->uwMaxValidationArrayIdx) {
                CS_LPRINTF ("Attempting to process data beyond size of Validation array!\n" ) ; 
                CS_LPRINTF ("Probably caused from Validation values being larger than params allow\n" ) ; 
                CS_LPRINTF ("Exiting.\n" ) ;
                return(RETURN_CODE(CS_STATUS_FATAL,CS_M_TOKEN_CONFIG_FILE_ERROR)) ;
            } 
            rStatus = rCsConfigGetNext() ;
        }
        pIDA->pValidationArray[uwI].ucValType = VAL_TYPE_END ;
    }
    /*
     * if forcing of message values required, load the force array 
     */
    if (pIDA->pForceArray) {
        uwI = 0 ;
        rStatus = rCsConfigGetFirst(NETTALKER_CONFIG_FORCE, &ParsedString);
        while ( CS_SUCCESS( rStatus ) ) {
            if (ParsedString.wNumTokens > 1) {
                pStr = ParsedString.sToken[1] ;
                while ( *pStr != '\0' ) { 
                    pIDA->pForceArray[uwI].ucForceType = FORCE_TYPE_FORCE ;
                    sscanf(pStr, "%2u%2x", &iHoldPosition, &iHoldValue) ;
                    CS_COMMENT_BEGIN 
                        "Loading Force %d,%02x-",
                        iHoldPosition,
                        iHoldValue
                    CS_COMMENT_END
                    pIDA->pForceArray[uwI].ucForcePosition =
                        (UCHAR) iHoldPosition ;
                    pIDA->pForceArray[uwI].ucForceValue =
                        (UCHAR) iHoldValue ;
                    pStr += 4 ;
                    uwI++ ;
                    if (uwI > pIDA->uwMaxForceArrayIdx) {
                        break ;
                    } 
                }
            }

            if (ParsedString.wNumTokens > 2 && uwI <= pIDA->uwMaxForceArrayIdx) {
                pStr = ParsedString.sToken[2] ;
                while ( *pStr != '\0' ) { 
                    pIDA->pForceArray[uwI].ucForceType = FORCE_TYPE_COPY ;
                    sscanf(pStr, "%2u%2u", &iHoldPosition, &iHoldPositionFrom) ;
                    CS_COMMENT_BEGIN 
                        "Loading Force Copy %d,%d-",
                        iHoldPosition,
                        iHoldPositionFrom
                    CS_COMMENT_END
                    pIDA->pForceArray[uwI].ucForcePosition =
                        (UCHAR) iHoldPosition ;
                    pIDA->pForceArray[uwI].ucForcePositionFrom =
                        (UCHAR) iHoldPositionFrom ;
                    pStr += 4 ;
                    uwI++ ;
                    if (uwI > pIDA->uwMaxForceArrayIdx) {
                        break ;
                    }  
                }
            }

            if (uwI > pIDA->uwMaxForceArrayIdx) {
                CS_LPRINTF ("Attempting to process data beyond size of Force array!\n" ) ; 
                CS_LPRINTF ("Probably caused from Force values being larger than params allow\n" ) ; 
                CS_LPRINTF ("Exiting.\n" ) ;
                return(RETURN_CODE(CS_STATUS_FATAL,CS_M_TOKEN_CONFIG_FILE_ERROR)) ;
            } 
            rStatus = rCsConfigGetNext() ;
        }
        pIDA->pForceArray[uwI].ucForceType = FORCE_TYPE_END ;
    }
/*
 * if keepalive is enabled, set the event to trigger the keepalive actions.
 */
    rCsGetEventNumber(&pIDA->uwKeepAliveEvent) ;    /* get keepalive event */
    if (CS_SUCCESS(rCsConfigFindKey(KEEPALIVE_CONFIG_KEY,&ParsedString)))  {
        pIDA->ulKeepAliveTime = atoi(ParsedString.sToken[KEEPALIVE_INTERVAL])*
            CS_TPS ;
        if (pIDA->ulKeepAliveTime != 0)  {      /* if keepalive desired */
            rCsSetEvent(pIDA->uwKeepAliveEvent) ; /* trigger keepalive actions */
        }
        if (ParsedString.wNumTokens >= KEEPALIVE_MAX)  {
            pIDA->uwKeepAliveMax = atoi(
                ParsedString.sToken[KEEPALIVE_MAX]) ;
        }
    }
/*
 * if UTC updates are enabled, set the event to trigger the update actions.
 */
    rCsGetEventNumber(&pIDA->uwUTCEvent) ;          /* get UTC update event */
    if (CS_SUCCESS(rCsConfigFindKey(UTC_CONFIG_KEY,&ParsedString)))  {
        pIDA->ulUTCTime = atoi(ParsedString.sToken[UTC_UPDATE_INTERVAL])*
            CS_TPS ;
        if (pIDA->ulUTCTime != 0)  {        /* if UTC updates requests desired */
            rCsSetEvent(pIDA->uwUTCEvent) ; /* trigger update request */
        }
    }
    vCsConfigClose() ;
    pIDA->uwState = STATE_M_INIT ;              /* reset MH/NET state */

    rStatus = rCsIoControl(STDMHIN,             /* set raw mode for MH */
        CSIOCTL_SET(CSIOCTL_RAW_DATA_MODE), TRUE, 0) ;
    if (!(CS_SUCCESS(rStatus)))  {              /* if failed then */
        COMMENT_LOG("rCsIoControl()", rStatus) ;    /* log this error */
        return(rStatus) ;                       /* return w/status */
    }
    pIDA->LinkStatusFile = CsIoOpen(LINK_STATUS_FILE,Write,CSIO_MH) ;
    if (pIDA->LinkStatusFile <= 0)  {           /* if can't open link status */
        COMMENT_LOG("Link status disabled",0) ; /* say so */
        pIDA->LinkStatusFile = -1 ;             /* remember no link info */
    }
    else  {                                     /* file was opened, set pri. */
        rCsIoControl(pIDA->LinkStatusFile,CSIOCTL_SET(CSIOCTL_PRIORITY),
            LINK_STATUS_PRIORITY,0) ;
    }

    rStatus = rCsIoControl(STDMHOUT,            /* set raw mode for MH */
        CSIOCTL_SET(CSIOCTL_RAW_DATA_MODE), TRUE, 0) ;
    if (!(CS_SUCCESS(rStatus)))  {              /* if failed then */
        COMMENT_LOG("rCsIoControl()", rStatus) ;    /* log this error */
        return(rStatus) ;                       /* return w/status */
    }
    rStatus = rCsIoControl(STDMHOUT,            /* set flow control for MH */
        CSIOCTL_SET(CSIOCTL_FLOW_CONTROL), TRUE, 0) ;
    if (!(CS_SUCCESS(rStatus)))  {              /* if failed then */
        COMMENT_LOG("rCsIoControl(FLOW_CONTROL)", rStatus) ;/* log this error */
        return(rStatus) ;                       /* return w/status */
    }
    rStatus = rCsIoControl(STDMHIN,             /* set non-blocking for */
        CSIOCTL_SET(CSIOCTL_BLOCKING), FALSE, 0) ;  /* MH reading */
    if (!(CS_SUCCESS(rStatus)))  {              /* if failed then */
        COMMENT_LOG("rCsIoControl()", rStatus) ;    /* log this error */
        return(rStatus) ;                       /* return w/status */
    }

#ifdef NEW_EVENT
    rStatus = rCsGetEventNumber(&pIDA->uwMhEvent) ;   /* get an event number */
    if (!(CS_SUCCESS(rStatus)))  {              /* if failed then */
        COMMENT_LOG("rCsGetEventNumber()", rStatus) ;    /* log this error */
        return(rStatus) ;                       /* return w/status */
    }
    rStatus = rCsIoControl(STDMHIN,             /* set the event number for */
        CSIOCTL_SET(CSIOCTL_EVENT_NUMBER),      /* MH reading */
        pIDA->uwMhEvent, 0) ;
    if (!(CS_SUCCESS(rStatus)))  {              /* if failed then */
        COMMENT_LOG("rCsIoControl()", rStatus) ;    /* log this error */
        return(rStatus) ;                       /* return w/status */
    }
#else
    rStatus = rCsIoControl(STDMHIN,             /* get the event number for */
        CSIOCTL_GET(CSIOCTL_EVENT_NUMBER),      /* MH reading */
        0, &pIDA->uwMhEvent) ;
    if (!(CS_SUCCESS(rStatus)))  {              /* if failed then */
        COMMENT_LOG("rCsIoControl()", rStatus) ;    /* log this error */
        return(rStatus) ;                       /* return w/status */
    }

#endif
    rStatus = rCsGetEventNumber(&pIDA->uwSleepEvent) ; /* get an event number */
    if (!(CS_SUCCESS(rStatus)))  {              /* if failed then */
        COMMENT_LOG("rCsGetEventNumber()", rStatus) ;   /* log this error */
        return(rStatus) ;                       /* we lose */
    }

#ifdef MH_NT_ONE_AT_A_TIME
/*  Post first read. */
    rStatus = rCsIoRead(
        &pIDA->pucMhBuffer[sizeof (UWORD)],
        sizeof (char),
        MH_MAX_MSG_SIZE, &MhNumRead,              /* message */
        STDMHIN) ;
    CS_COMMENT("MhRead posted (initialization)") ;
    if (!(CS_SUCCESS(rStatus)))  {      /* if error posting */
        COMMENT_LOG("MH read", rStatus) ;   /* log the error */
        ERR_LOG(MH_READ_FAILURE) ;
    }
#endif
    rStatus = rCsGetEventNumber(&pIDA->uwNetReadEvent) ;  /* get an event number */
    if (!(CS_SUCCESS(rStatus)))  {                  /* if failed then */
        COMMENT_LOG("rCsGetEventNumber", rStatus) ; /* log the error */
        return(rStatus) ;                           /* we lose */
    }

    rStatus = rCsGetEventNumber(&pIDA->uwNetWriteEvent) ; /* get an event number */
    if (!(CS_SUCCESS(rStatus)))  {                  /* if failed then */
        COMMENT_LOG("rCsGetEventNumber", rStatus) ; /* log the error */
        return(rStatus) ;                           /* we lose */
    }

    if (!bOpenNetwork(pIDA))  {                 /* open the net */
        return(RETURN_CODE(CS_STATUS_ERROR,     /* if it fails, return */
            CS_REASON_UNSPECIFIED)) ;           /*  with error */
    }

    if (!bPostNetworkRead(pIDA))  {             /* if can't post read */
        rStatus = rCheckNetworkError(pIDA) ;    /* check the error */
        if (!CS_SUCCESS(rStatus))  {            /* if fatal error */
            return(rStatus) ;                   /* yield it */
        }
    }

    while (!pIDA->bExit)  {
        rStatus = rMhToFromNetwork(pIDA) ;      /* transfer data net <--> MH */
        if (!(CS_SUCCESS(rStatus)))  {              /* if failed then */
            COMMENT_LOG("rMhToFromNetwork()", rStatus) ;/* log this error */
            return(rStatus) ;                       /* return w/status */
        }
    }
    if (pIDA->bExit)  {
        CS_LPRINTF("Exiting.\n") ;
    }
    return(CS_RETCODE_SUCCESS) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: uwPickUpMessages - Pick up messages for the network.
**************************************************************************
*
*-  Description:
*       Read information from the message handler, build a "network" buffer
*       and send the "network" buffer to the remote node.
*
*-  Algorithm:
*       CALL ''rCsClearEvent'' WITH the message handler read event as
*           the event number.
*       IF the call to ''rCsClearEvent'' failed THEN
*           Use the macro COMMENT_LOG in order to log this failure
*               when debug is turned on for MH.
*       ENDIF.
*       IF the event was set THEN
*           Flag that the read to MH has completed.
*       ENDIF.
*       Reset the index into the network write buffer.
*       Calculate the length of the current message in the MH read buffer.
*       IF the length is non-zero THEN
*           Use the DUMP_MSG macro to dump the message in hex.
*           Copy the message from the MH read buffer into the network write
*               buffer.
*           Calculate the new index into the network write buffer.
*           Reset the length of the message in the MH read buffer to 0.
*       ENDIF.
*
*       LOOP FOREVER
*           IF the flag indicates that there are no read requests to MH THEN
*               CALL ''rCsIoRead'' WITH a pointer to the data portion of the
*                   message handler buffer, the number of items as
*                   MH_MAX_MSG_SIZE, a pointer to a UWORD, and a file handle
*                   for the message handler.
*               IF the call to ''rCsIoRead'' failed THEN
*                   Use the macro COMMENT_LOG in order to log this failure
*                       when debug is turned on for MH.
*                   Use the macro ERR_LOG to log the error to the log file.
*                   EXITLOOP.
*               ENDIF.
*           ENDIF.
*           CALL ''rCsClearEvent'' WITH the message handler read event as
*               the event number.
*           IF the call to ''rCsIoRead'' failed THEN
*               Use the macro COMMENT_LOG in order to log this failure
*                   when debug is turned on for MH.
*           ENDIF.
*           IF the event was set THEN
*               Flag that the read to MH has completed.
*           ENDIF.
*
*           IF the flag indicates that the read to MH has completed THEN
*               CALL ''rCsIoControl'' to get the transfer count.
*               Store the entire message size of the message into the first
*                   UWORD of storage in the message handler buffer.
*               IF the current message handler message will not fit in 
*                   the network buffer THEN
*                   EXITLOOP.
*               ENDIF.
*               Use the DUMP_MSG macro to dump the message in hex.
*               Copy the message handler buffer into the network buffer.
*               Zero the size of the message handler buffer in the first
*                   UWORD of the message handler buffer.
*               Calculate the amount of space left in the network buffer.
*               Flag that the read to MH has completed.
*           ELSE
*               EXITLOOP.
*           ENDIF.
*       ENDLOOP.
*           RETURN with the length of the network buffer.
*
*-  Return Values:
*       0           - Network buffer is empty.
*       >0          - Network buffer has messages to be sent.
*
**************************************************************************
#endif

static UWORD
uwPickUpMessages(
    NETTALK_IMPURE_DATA *pIDA                   /* -> impure data */
){
    RETCODE rStatus ;                           /* call status */
    UWORD   uwIndex ;                           /* index into buffer */
    size_t  NumRead ;                           /* number of bytes from read */
    UWORD   uwDataLength ;                      /* length of data packet */
    MH_STATUS *pMsg ;                           /* -> message header/data */

    uwIndex = 0 ;                               /* reset index */

    CS_COMMENT("PickupMessges") ;
    rStatus = rCsClearEvent(pIDA->uwMhEvent) ;  /* clear the event flag */
    if (!(CS_SUCCESS(rStatus)))  {              /* if error setting timer */
        COMMENT_LOG("rCsClearEvent", rStatus) ; /* log the error */
    }
    if (REASON(rStatus) == CS_REASON_EVENT_WAS_SET)  { /* if event set */
        CS_COMMENT("MH read event (PickupMesssages 1)") ;
        pIDA->uwState = pIDA->uwState | STATE_M_MH_READ_COMPLETED ;
    }
#ifndef MH_NT_ONE_AT_A_TIME
    uwDataLength = *((UWORD *)pIDA->pucMhBuffer) ;  /* get length of message */
    if (uwDataLength != 0)  {                   /* something in the buffer */
        {  MH_STATUS *pMhSts ;
        pMhSts = (MH_STATUS *)&pIDA->pucMhBuffer[sizeof (UWORD)] ;

        if (pMhSts->DestId == pIDA->MyDestId)  {    /* message is to ME! */
            if ((pMhSts->uwMsgSize >= (sizeof *pMhSts+sizeof (UWORD))) &&
                ((UWORD *)(&pMhSts[1]))[0] == CS_TX_SHUTDOWN)  {
                if (CS_GET_UTC_TIME >= pIDA->tStartup)  {
                    pIDA->bExit = TRUE ;
                }
                else  {
                    CS_LPRINTF("Ignored stale shutdown message.\n") ;
                }
                return(0) ;
            }
        }

#ifdef SIMULATOR
/*
 * see comments in DeliverMessages() for an explanation of the following code.
 * what we're doing here is asking the question "Is this message going from
 * an injector to a Virtual TP?" and if the answer is "YES!" then we convert
 * the dest id to that of the Real TP.
 */
        if ((pMhSts->SrcId > uwSimSource &&     /* source above source base */
             pMhSts->SrcId <= (uwSimSource+uwSimNumSource)) &&  /* below top */
            (pMhSts->DestId > uwSimDest &&      /* dest above dest base */
             pMhSts->DestId <= (uwSimDest+uwSimNumDest)))  {    /* below top */
            pMhSts->DestId = uwSimDest ;        /* set new destination */
        }
#endif  /* SIMULATOR */
        }

        DUMP_MSG(pIDA->pucMhBuffer, uwDataLength) ;
        memcpy(pIDA->pucNetWriteBuffer,     /* copy MH read data */
            pIDA->pucMhBuffer,                  /*  into the network */
            uwDataLength) ;                     /*   write buffer */
        uwIndex += uwDataLength ;               /* count bytes copied */
        *((UWORD *)pIDA->pucMhBuffer) = 0 ;     /* reset the length */
        pIDA->uwState = pIDA->uwState &         /* mark that we copied MH */
            (~STATE_M_MH_READ_COMPLETED) ;      /*  data into network packet */
    }

    for ( ;; )  {
        if (!(pIDA->uwState & STATE_M_MH_READ_COMPLETED))  {
            rStatus = rCsIoRead(
                &pIDA->pucMhBuffer[sizeof (UWORD)],     /* read another */
                sizeof (char),
                MH_MAX_MSG_SIZE, &NumRead,              /* message */
                STDMHIN) ;
            CS_COMMENT("MhRead posted (pickupmessages)") ;
            if (!(CS_SUCCESS(rStatus)))  {      /* if error posting */
                COMMENT_LOG("MH read", rStatus) ;   /* log the error */
                ERR_LOG(MH_READ_FAILURE) ;
                break ;                         /* break from loop */
            }
            rStatus = rCsClearEvent(
                pIDA->uwMhEvent) ;              /* clear the event flag */
            if (!(CS_SUCCESS(rStatus)))  {      /* if error setting timer */
                COMMENT_LOG("rCsClearEvent", rStatus) ; /* log the error */
            }
            if (REASON(rStatus) ==
                CS_REASON_EVENT_WAS_SET)  {     /* if event set, have messge */
                CS_COMMENT("MH read event (PickupMesssages 2)") ;
                pIDA->uwState = pIDA->uwState | STATE_M_MH_READ_COMPLETED ;
            }
        }
        if (pIDA->uwState & STATE_M_MH_READ_COMPLETED)  {   /* if have data */
            rStatus = rCsIoControl(STDMHIN,     /* get message size */
                CSIOCTL_GET(CSIOCTL_TRANSFER_COUNT), 0, &uwDataLength) ;
            uwDataLength += sizeof (UWORD) ;    /* need room for length word */
            *((UWORD *)pIDA->pucMhBuffer) =
                uwDataLength ;                  /* set length in packet */
            if ((uwIndex + uwDataLength) > 
                sizeof pIDA->pucNetWriteBuffer)  {  /* won't fit in buffer */
                break ;                         /* time to send message(s) */
            }

#ifdef SIMULATOR
/*
 * see comments in DeliverMessages() for an explanation of the following code.
 * what we're doing here is asking the question "Is this message going from
 * an injector to a Virtual TP?" and if the answer is "YES!" then we convert
 * the dest id to that of the Real TP.
 */
        {  MH_STATUS *pMhSts ;
        pMhSts = (MH_STATUS *)&pIDA->pucMhBuffer[sizeof (UWORD)] ;
        if ((pMhSts->SrcId > uwSimSource &&     /* source above source base */
             pMhSts->SrcId <= (uwSimSource+uwSimNumSource)) &&  /* below top */
            (pMhSts->DestId > uwSimDest &&      /* dest above dest base */
             pMhSts->DestId <= (uwSimDest+uwSimNumDest)))  {    /* below top */
            pMhSts->DestId = uwSimDest ;        /* set new destination */
        }
        }
#endif  /* SIMULATOR */

            DUMP_MSG(pIDA->pucMhBuffer, uwDataLength) ;
            memcpy(
                &pIDA->pucNetWriteBuffer[uwIndex],  /* copy data into packet */
                pIDA->pucMhBuffer,
                uwDataLength) ;
            *((UWORD *)pIDA->pucMhBuffer) = 0 ; /* clear the length */
            pIDA->uwState = pIDA->uwState &     /* mark that we copied MH */
                (~STATE_M_MH_READ_COMPLETED) ;  /* data into network packet */
            uwIndex = uwIndex +                 /* move past newly copied */
                uwDataLength ;                  /*  data */
        }
        else  {                                 /* otherwise...no data yet */
            break ;                             /*  exit from loop and send */
        }                                       /*  anydata which we might */
    }                                           /*  have in the net buffer */
#else
        if (pIDA->uwState & STATE_M_MH_READ_COMPLETED)  {   /* if have data */
            rStatus = rCsIoControl(STDMHIN,     /* get message size */
                CSIOCTL_GET(CSIOCTL_TRANSFER_COUNT), 0, &uwDataLength) ;
            pMsg = ((MH_STATUS *)(&pIDA->pucMhBuffer[2])) ;

            if (pMsg->DestId == pIDA->MyDestId)  {    /* message is to ME! */
                if ((pMsg->uwMsgSize >= (sizeof (UWORD))) &&
                    ((UWORD *)(&pMsg[1]))[0] == CS_TX_SHUTDOWN)  {
                    if (CS_GET_UTC_TIME >= pIDA->tStartup)  {
                        pIDA->bExit = TRUE ;
                    }
                    else  {
                        CS_LPRINTF("Ignored stale shutdown message.\n") ;
                    }
                    return(0) ;
                }
            }
            /*
             * S. Freyder 8-Jun-2000
             *
             * note that we recalculate uwDataLength after return from
             * the gateway code because the gateway code may elect to
             * modify the message content/length.
             */
            if (bTfm1GwOutgoingMessage(pMsg))  {
                uwDataLength = pMsg->uwMsgSize+sizeof (MH_STATUS)+
                    sizeof (UWORD) ;            /* need room for length word */
                *((UWORD *)pIDA->pucMhBuffer) =
                    uwDataLength ;              /* set length in packet */
                DUMP_MSG(pIDA->pucMhBuffer, uwDataLength) ;
                memcpy(
                    &pIDA->pucNetWriteBuffer[uwIndex],  /* copy data into packet */
                    pIDA->pucMhBuffer,
                    uwDataLength) ;
                pIDA->uwState = pIDA->uwState &     /* mark that we copied MH */
                    (~STATE_M_MH_READ_COMPLETED) ;  /* data into network packet */
                uwIndex = uwIndex +                 /* move past newly copied */
                    uwDataLength ;                  /*  data */
            }
            *((UWORD *)pIDA->pucMhBuffer) = 0 ;     /* clear the length */
            rStatus = rCsIoRead(
                &pIDA->pucMhBuffer[sizeof (UWORD)],     /* read another */
                sizeof (char),
                MH_MAX_MSG_SIZE, &NumRead,              /* message */
                STDMHIN) ;
            CS_COMMENT("MhRead posted (PickupMessages)") ;
            if (!(CS_SUCCESS(rStatus)))  {      /* if error posting */
                COMMENT_LOG("MH read", rStatus) ;   /* log the error */
                ERR_LOG(MH_READ_FAILURE) ;
            }
        }
#endif
    return(uwIndex) ;                           /* return with uwIndex */
}

#ifdef PRIVATE_PROLOG
***************************************************************************
*-  Name:  bOpenNetwork - Open the network for network operations.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*-  Description:
*       Opens a read and a write CS file handle for network communications.
*
*-  Algorithm:
*       IF task is not a server THEN
*           CALL ''rCsGetEventNumber'' to obtain an event number for
*               the sleep timer when failures occur.
*       ENDIF.
*       Reset retry accumulator.
*       WHILE ''network link not ready'' DO
*           CALL ''CsIoOpen'' WITH the SYSNET specified as the
*               file name, ReadWrite as the mode, and 0 for the open flags,
*               this file handle will be for reading information, therefore
*               use the calling parameters to return this file handle to the
*               caller.
*           IF call to ''CsIoOpen'' fails THEN
*               IF need to retry connection THEN
*                   Log this error every nth time -- (nth time defined in
*                       configuration file).
*                   Sleep for a time which is specified in the config. file.
*               ELSE
*                   Log this error.
*                   RETURN ''FALSE''.
*               ENDIF.
*           ENDIF.
*       ENDLOOP.
*       CALL ''rCsFreeEvent'' in order to free the event number for the timer.
*       WHILE duplication of file handle not complete DO
*           CALL ''rCsDupCsFile'' WITH the file number from the call to
*               ''CsIoOpen'', this file handle will be for sending information,
*               therefore use use the calling parameters to return this file
*               handle to the caller.
*           IF the call to ''rCsDupCsFile'' failed THEN
*               Log this error to the log file.
*           ENDIF.
*       ENDLOOP.
*       Get an event number for use later in sending data.
*       IF failed THEN
*           Use the macro COMMENT_LOG in order to log the error when
*               debug is turned on for MH.
*           RETURN FALSE.
*       ENDIF.
*       Set the event number in the write I/O control structure.
*       IF failed THEN
*           Use the macro COMMENT_LOG in order to log the error when
*               debug is turned on for MH.
*           RETURN FALSE.
*       ENDIF.
*       Get an event number for use later in reading data.
*       IF failed THEN
*           Use the macro COMMENT_LOG in order to log the error when
*               debug is turned on for MH.
*           RETURN FALSE.
*       ENDIF.
*       Set the event number in the read I/O control structure.
*       IF failed THEN
*           Use the macro COMMENT_LOG in order to log the error when
*               debug is turned on for MH.
*           RETURN FALSE.
*       ENDIF.
*       Clear the write event.
*       Clear the read event.
*       Declare the link state is ''UP''.
*       RETURN ''TRUE''.
*
*-  Return Values:
*       TRUE            - opened the both read and write channels to the net.
*       FALSE           - open to the network failed.
*
***************************************************************************
#endif

static BOOLEAN
bOpenNetwork(
    NETTALK_IMPURE_DATA *pIDA                   /* I  -> impure data area */
){
    UWORD   uwAttemptNumber ;                   /* retry accumulator */
    RETCODE rStatus ;                           /* call status */

#ifdef TEST
    fprintf(GpfArcsLog,"NetTalker opening network.\n") ;
#endif
    pIDA->uwState &= ~(STATE_M_NET_READ_POSTED|STATE_M_NET_WRITE_REPOST|
            STATE_M_NET_WRITE_POSTED) ;         /* no write repost/posted */
    uwAttemptNumber = 1 ;                       /* reset attempt counter */
    for (; ((pIDA->ReadHandle =                 /* attempt to open connection */
                CsIoOpen(NETWORK_FILESPEC, ReadWrite, CSIO_PACKET))
        == 0); uwAttemptNumber++)  {
        if (pIDA->ReadHandle == 0)  {           /* if open failed then */
            CS_COMMENT("Open network error") ;
            vReportLinkStatus(pIDA,LINK_DOWN) ; /* report link is down */
            if (!MH_NT_SERVER)  {       /* if task is not server */
                if (uwAttemptNumber >= pIDA->uwRetryMax)  {  /* time to log */
                    ERR_LOG(MH_NETWORK_OPEN_FAILURE) ;  /* log the error */
                    uwAttemptNumber = 0 ;       /* reset attempt number */
                }
                rStatus = rCsSetTimer(pIDA->uwSleepEvent, 
                    pIDA->uwSleepTime, pIDA->uwSleepEvent) ;
                if (!(CS_SUCCESS(rStatus)))  {  /* if error setting timer */
                    COMMENT_LOG("rCsSetTimer()", rStatus) ; /* log error */
                }
                rStatus = rCsWaitEvents(pIDA->uwSleepEvent,CS_NULLEVENT) ;
                if (!(CS_SUCCESS(rStatus)))  {  /* if error setting timer */
                    COMMENT_LOG("rCsWaitEvents", rStatus) ; /* log error */
                }
            }
            else  {                         /* otherwise...this is a server */
                ERR_LOG(MH_NETWORK_OPEN_FAILURE) ;  /* log the error */
                return(FALSE) ;                 /* return w/status */
            }
        }
    }
    for (;                                      /* clone the handle */
        (!(CS_SUCCESS((rStatus =
            rCsDupCsFile(&pIDA->WriteHandle, pIDA->ReadHandle))))) ;
        )  {
        CS_COMMENT("CsDupCsFile error") ;       /* log the error */
        ERR_LOG(MH_NET_HANDLE_CLONING_FAILURE) ;
        return(FALSE) ;                     /* return w/status */
    }

    rStatus = rCsIoControl(pIDA->ReadHandle,    /* set the event number */
        CSIOCTL_SET(CSIOCTL_EVENT_NUMBER), pIDA->uwNetReadEvent, 0) ;
    if (!(CS_SUCCESS(rStatus)))  {              /* if failed then */
        COMMENT_LOG("rCsIoControl()", rStatus) ;    /* log the error */
        return(FALSE) ;                         /* return w/status */
    }
    rStatus = rCsIoControl(pIDA->WriteHandle,   /* set the event number */
        CSIOCTL_SET(CSIOCTL_EVENT_NUMBER), pIDA->uwNetWriteEvent, 0) ;
    if (!(CS_SUCCESS(rStatus)))  {              /* if failed then */
        COMMENT_LOG("rCsIoControl()", rStatus) ;    /* log the error */
        return(FALSE) ;                         /* return w/status */
    }
    rCsClearEvent(pIDA->uwNetWriteEvent) ;      /* clear write event */
    vReportLinkStatus(pIDA,LINK_UP) ;           /* report link is up */
    return(TRUE) ;                              /* network open for business */
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rCheckNetworkError - Check for fatal network error.
**************************************************************************
*
*-  Description:
*       Close the handles currently associated with the network and retry
*       the connection, via opening the network filespec again.
*
*-  Algorithm:
*       IF a write is in process THEN
*           Cancel write I/O.
*           Wait for cancel complete.
*       ENDIF.
*       IF a read is in process THEN
*           Cancel read I/O.
*           Wait for cancel complete.
*       ENDIF.
*       Report ''Link DOWN''.
*       FOREVER LOOP
*           Close the read handle.
*           Close the write handle.
*           IF this is a server THEN
*               RETURN CS_STATUS_FATAL, CS_REASON_UNSPECIFIED.
*           ENDIF.
*           CALL ''bOpenNetwork'' to reopen the connection.
*           IF the call to ''bOpenNetwork'' returns ''FALSE'' THEN
*               RETURN CS_STATUS_ERROR, CS_REASON_UNSPECIFIED.
*           ENDIF.
*           Post a read on the ''network read'' file handle.
*           IF failed THEN
*               Use the macro COMMENT_LOG in order to log the error when
*                   debug is turned on for MH.
*               Use the macro ERR_LOG to log the error to the log file.
*               CALL ''rCheckNetworkError'' WITH pointers to needed variables.
*               IF the call to ''rCheckNetworkError'' indicates FAILURE THEN
*                   RETURN the status using RETURN_ERROR macro.
*               ENDIF.
*           ELSE
*               Flag network read posted.
*               EXITFOREVER.
*           ENDIF.
*       ENDFOREVER.
*       RETURN CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED.
*
*-  Return Values:
**************************************************************************
#endif

static RETCODE
rCheckNetworkError(
    NETTALK_IMPURE_DATA *pIDA                   /* I  -> impure data area */
){
    RETCODE rStatus ;                           /* call status */

    if (pIDA->uwState & STATE_M_NET_WRITE_POSTED) {    /* if write active */
        rCsIoControl(pIDA->WriteHandle,CSIOCTL_SET(CSIOCTL_CANCEL),0,0) ;
#ifdef TEST
        fprintf(GpfArcsLog,"NetTalker waiting on write cancel.\n") ;
#endif
        rCsWaitEvents(pIDA->uwNetWriteEvent,CS_NULLEVENT) ;
    }
    if (pIDA->uwState & STATE_M_NET_READ_POSTED)  {    /* if read active */
        rCsIoControl(pIDA->ReadHandle,CSIOCTL_SET(CSIOCTL_CANCEL),0,0) ;
#ifdef TEST
        fprintf(GpfArcsLog,"NetTalker waiting on read cancel.\n") ;
#endif
        rCsWaitEvents(pIDA->uwNetReadEvent,CS_NULLEVENT) ;
    }
#ifdef TEST
    fprintf(GpfArcsLog,"NetTalker closing network handles.\n") ;
#endif
    vReportLinkStatus(pIDA,LINK_DOWN) ;         /* report link outage */
    for (;;)  {
        rStatus = rCsIoClose(pIDA->WriteHandle) ;   /* close write handle */
        if (!(CS_SUCCESS(rStatus)))  {              /* if failed then */
            COMMENT_LOG("rCsClose()", rStatus) ;    /* log the error */
        }
        rStatus = rCsIoClose(pIDA->ReadHandle) ;    /* close read handle */
        if (!(CS_SUCCESS(rStatus)))  {              /* if failed then */
            COMMENT_LOG("rCsClose()", rStatus) ;    /* log the error */
        }
        if (pIDA->uwRetryMax == 0)  {           /* if in server mode */
            return(RETURN_CODE(CS_STATUS_FATAL,CS_REASON_UNSPECIFIED)) ;
        }
        if (!bOpenNetwork(pIDA))  {             /*  if can't open the net */
            return(RETURN_CODE(CS_STATUS_ERROR, CS_REASON_UNSPECIFIED)) ;
        }
        if (bPostNetworkRead(pIDA))  {          /* if read posted */
            break ;
        }
    }
    return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED)) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rDeliverMessages - Deliver the remote messages to the people.
**************************************************************************
*
*-  Description:
*       For all MH entries in the "network" buffer, enter the messages
*       into the message handling facility.
*
*-  Algorithm:
*       FOR all messages in the network buffer DO
*           Calculate the length of the next message.
*           CALL ''rCsIoWrite'' WITH a pointer into the data portion
*               of the network buffer, the size of the data area,
*               a pointer to a UWORD to get the number of bytes written,
*               and a MH file handle.
*           Use the DUMP_MSG macro in order to dump the message in hex.
*           YIELD the CPU to the next task using the YIELD macro.
*           IF call to ''rCsIoWrite'' failed OR the number of bytes written
*               is unequal to the number of bytes specified THEN
*               Use the macro COMMENT_LOG in order to log the error when
*                   debug is turned on for MH.
*               Log the error to the log file.
*           ENDIF.
*       ENDLOOP.
*       RETURN CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED.
*
*-  Return Values:
*       None.
**************************************************************************
#endif

static RETCODE
rDeliverMessages(
    NETTALK_IMPURE_DATA *pIDA,              /* -> impure data area */
    char    *pcNetBuf,                      /* -> Network buffer */
    UWORD   uwNetBufSize                    /* network buffer size */
){
    RETCODE rStatus ;                       /* call status */
    UWORD   uwIndex ;                       /* index into network buffer */
    size_t  NumWritten ;                    /* number of bytes written */
    size_t  DataLength ;                    /* length of information */
    MH_STATUS *pMhSts;
    UWORD    uwTries;
    BOOLEAN bFlowControl ;                  /* saved flow control state */
    CS_TIME_T CsTimeT;
            
    CS_COMMENT("DeliverMessages") ;
    pIDA->uwKeepAliveCount = 0 ;
    DUMP_MSG(pcNetBuf, uwNetBufSize) ;
/*  IF this is a nettalker control message THEN */
    if ((uwNetBufSize < sizeof (MH_STATUS)))  {
        CS_COMMENT_BEGIN
            "Received CTL msg type 0x%04X",
            *((UWORD *)pcNetBuf)
        CS_COMMENT_END
        if ((*(UWORD *)pcNetBuf) == MH_NT_CONTROL_MSG)  {
            ((char *)pcNetBuf)[uwNetBufSize] = 0 ;      /* terminate string */
            if (strcmp(&pcNetBuf[2],"Exit") == 0)  {    /* exit request */
                exit(20) ;                              /* do it */
            }
            else if (strcmp(&pcNetBuf[2],"Alive") == 0)  {  /* keepalive */
                CS_COMMENT("Received keepalive") ;
            }
        }
/*      ELSE IF this is a time update THEN */
        else if ((*((UWORD *)pcNetBuf)) == MH_NT_UTC_MSG)  {
/*          IF this is the server or if a client without time update THEN */
            if (MH_NT_SERVER || (pIDA->ulUTCTime == 0))  {
                vRequestUTCUpdate(pIDA);
            }
            else  {
/*              This is a client nettalker so update the time. */
                /*
                 * build a CS_TIME_T structure consisting of the delivered UTC
                 * time, and the current time zone and "daylight savings time is
                 * observed" flag from shared memory.  we need to do this because
                 * rCsSetSystemTimeClock expects a fully populated CS_TIME_T
                 * structure.  the net effect of this (no pun intended) is that
                 * we change ONLY the UTC time of the system clock, and we DO NOT
                 * actually change the time zone or the "daylight savings time is
                 * observed" flag.
                 */
                CS_SET_UTC_TIME(
                    CsTimeT,
                    ((time_t *)(&((UWORD *)pcNetBuf)[1]))[0]
                );
                CS_SET_DLST_TZ(
                    CsTimeT,
                        POINTER_TO_SM->CsMhImpureData.TimeServicesData
                    .
                        DLSTTz
                );
      
                IF_ERROR_LOG_AND_RETURN(rCsSetSystemTimeClock(&CsTimeT));
                /*
                 * if we set the time successfully, update the "UTC time is valid"
                 * flag in the time services shared memory.
                 */
                POINTER_TO_SM->CsMhImpureData.TimeServicesData.bUTCTimeValid =
                    TRUE ;
                CS_COMMENT_BEGIN
                    "UTC time set to 0x%lX",
                    CsTimeT.CalendarTime
                CS_COMMENT_END
            }
        }
        else if ((*((UWORD *)pcNetBuf)) == MH_NT_TFM2_MSG)  {
            vReportLinkStatus(pIDA,2) ;
        }
        return(RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED)) ;
    }
    for (uwIndex=0 ; uwIndex < uwNetBufSize ; uwIndex += DataLength)  {
        DataLength = *((UWORD *) (&pcNetBuf[uwIndex])) ;    /* get length */
        if ((DataLength < sizeof (MH_STATUS)) || /* if too small to be valid */
            (DataLength > MH_MAX_MSG_SIZE))  {  /*  or too large */
            fprintf(GpfArcsLog,
                "*** NetTalker (%s): invalid msg, size %zd, index %d, bufsiz %d",
                    pCsCvt->sTaskId,
                    DataLength,
                    uwIndex,uwNetBufSize) ;
            break ;                             /* then get out */
        }

        pMhSts=(MH_STATUS *)(pcNetBuf+uwIndex+sizeof(UWORD));

#ifdef SIMULATOR
#ifdef SIMULATOR_INTERNAL_PROLOG
/*
 * simulator hack.  if a message from the simulator destination, (ie, the TP)
 * is coming into the system bound for one of the known simulator sources
 * (ie, the injectors) then convert the source ID back to the one that
 * injector is using for it''s "Virtual TP" dest id.  this is primarily to
 * make sure that reverse TFM traffic does not generate the dreaded
 * "no such Rlink exists" error when looking up the Rlink.  For example,
 * consider the following sets of input variables to the following code:
 *
 * Remember - these numbers are NOT hard-coded - you can set them to whatever
 * values you like...
 *
 *  uwSimSource    = 1000        the base source ID for injectors
 *
 *  uwSimDest      = 100         the base dest ID range for TP''s, and
 *                                 also the dest ID of the "TRUE TP"
 *
 *  uwSimNumSource = 24          number of sources (ie, injectors)
 *
 * this implies the following:
 *
 *  The "Real TP" is at DestId 100.
 *
 *  Injector #1  (DestId 1001) sends to Virtual TP #1  (DestId 101)
 *  Injector #2  (DestId 1002) sends to Virtual TP #2  (DestId 102)
 *  ...
 *  Injector #24 (DestId 1024) sends to Virtual TP #24 (DestId 124)
 *
 * on the way out:
 *  Injector #1 sends to TP - that''s SourceId 1001 -> DestId 101, or in
 *      TFM terms, Rlink (1001:101)
 *  Before sending the message out, this is converted to (1001:100), so that
 *      when the message hits the MH on the plaza, it will be routed properly
 *      to the TRUE TP.
 *  Now let''s say the TP requests a retransmit for Rlink (1001:100).  That''s
 *      just fine with the TFM on the plaza - it knows about that Rlink.  Now
 *      it sends the retransmit request back down to the TFM on the simulator
 *      machine.  The message is addressed to DestId 1001 (which was the SOURCE
 *      of the original message).  This flows from the TFM on the plaza,
 *      through the plaza nettalker back to this piece of code right here.
 *      What happens if we send this message to the TFM as-is?  Well, the
 *      answer is it will BARF - because it''s going to see an Rlink of
 *      (1001:100) (which it doesn''t know about) and not (1001:101) which it
 *      DOES know about.  So, our job here is to convert the 100 back to 101.
 *      We can do this because the DestId ranges of the injectors and
 *      their associated "Virtual TP''s" have a direct mapping to each other.
 *      Injector #1 is DestId 1001, and Virtual TP #1 is DestId 101, etc.  So,
 *      we just subtract off the base of the injector DestId range from the
 *      DestId value in the incoming message to obtain the OFFSET from the
 *      base, and ADD it to the SourceId of the incoming message.  Trivial, eh?
 *
 *  In the above example, the ''if'' below resolves to:
 *        
 *      if (100 == 100) &&
 *          1001 > 1000 &&
 *          1001 < (1000+24)  {
 *          pMhSts->SrcId = 100+(1001-1000) ;
 *
 *  So, finally, in the end, pMhSts->SrcId becomes...  101!
 */
#endif  /* end SIMULATOR_INTERNAL_PROLOG */

        if (pMhSts->SrcId == uwSimDest &&       /* if from correct source */
            (pMhSts->DestId > uwSimSource &&    /* and within correct DestId */
             pMhSts->DestId <= (uwSimSource+uwSimNumSource)))  { /* range... */
            pMhSts->SrcId = uwSimDest+          /* add on */
                (pMhSts->DestId-uwSimSource) ;  /*  the appropriate offset */
        }
#endif  /* SIMULATOR */

/*
 * validate message before sending it.
 */
      if (bTfm1GwIncomingMessage(pMhSts) &&
         bMessageIsValid(pIDA,(char *)pMhSts,DataLength-sizeof(UWORD))) {
/*
 * save flow control state and enable flow control.
 */
        rStatus = rCsIoControl(STDMHOUT,        /* get flow ctl. state */
            CSIOCTL_GET(CSIOCTL_FLOW_CONTROL), 0, &bFlowControl) ;
        if (!(CS_SUCCESS(rStatus)))  {          /* if can't get state */
            COMMENT_LOG("rCsIoControl(FLOW_CONTROL)", rStatus) ;
            return(rStatus) ;                   /* return w/status */
        }
        rCsIoControl(STDMHOUT,CSIOCTL_SET(CSIOCTL_FLOW_CONTROL),1,0) ;
        for (uwTries=0 ; uwTries < 100 ; uwTries++)  {  /* for each attempt */
            rStatus = rCsIoWrite(                   /* write to MH */
                &pcNetBuf[uwIndex+sizeof (UWORD)],  /* buffer */
                sizeof (char),                      /* item size */
                DataLength-sizeof (UWORD),          /* number of items */
                &NumWritten,                        /* -> # of bytes written */
                STDMHOUT
            ) ;
            CS_COMMENT("MhWrite done") ;
            DUMP_MSG((char *) (&pcNetBuf[uwIndex + sizeof (UWORD)]),
                DataLength-sizeof (UWORD)) ;
            YIELD ;                                 /* yield the CPU */
            if ( (!(CS_SUCCESS(rStatus))) ||        /* if error or didn't write */
                (NumWritten !=                      /* the requested */
                (DataLength-sizeof (UWORD))))  {    /*  number of bytes */
                CS_COMMENT_BEGIN
                    "MH write failed Reason: %d, Src: %d, Dest: %d, Seq: %08lX\n",
                    REASON(rStatus),pMhSts->SrcId,pMhSts->DestId,
                    pMhSts->ulSequence
                CS_COMMENT_END
                pIDA->bSleepDone = 0 ;              /* clear sleep done flag */
                /*
                 * set the timer for 1, 2, 3, or 4 ticks.
                 */
                rStatus = rCsSetTimer(pIDA->uwSleepEvent,(uwTries&3)+1,
                    pIDA->uwSleepEvent) ;
                if (!CS_SUCCESS(rStatus))  {        /* if can't set timer */
                    break ;                         /* then get out */
                }
                while (!pIDA->bSleepDone)  {        /* while sleep not done */
/*
 * the following call is recursive on rMhToFromNetwork, but not on the
 * routine we're in now.  this is because the network read completion event
 * is clear - and we can't queue another read on the net until we exit this
 * routine.  this means the call to this routine in rMhToFromNetwork can't
 * be executed when rMhToFromNetwork is called here.  rMhToFromNetwork let's
 * us know via the SleepDone flag when we should try to write to MH again.
 */
                    rMhToFromNetwork(pIDA) ;        /* propagate net output */
                    if (pIDA->bExit)  {
                        break ;
                    }
                }
            }
            else  {
                break ;
            }
            if (pIDA->bExit)  {
                break ;
            }
        }
        if (uwTries != 0)  {                    /* if we had to retry */
            CS_LPRINTF("%u retries (%u:%u) L=%u S=%lu T=%02X P=%u\n",
                uwTries,pMhSts->DestId,pMhSts->SrcId,
                pMhSts->uwMsgSize,pMhSts->ulSequence,pMhSts->ucTFMType,
                pMhSts->Priority) ;
        }
        rCsIoControl(STDMHOUT,CSIOCTL_SET(CSIOCTL_FLOW_CONTROL),
            bFlowControl,0) ;                       /* reset flow state */
      }
    }
    return(RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED)) ;
}

#ifdef PRIVATE_PROLOG
***************************************************************************
*-  Name:  bMessageIsValid - Validates Messages based on config data.
***************************************************************************
*   Copyright (C) 1999 Science Applications International Corporation
*   All Rights Reserved.
*
*-  Description:
*       Validates the message based on the VALIDATE configuration
*       parameters specified in the config file and forces message values
*       based on the FORCE configuration values.  If there are no VALIDATE
*       parameters, TRUE is always returned.
*
*-  Return Values:
*       TRUE            - message is valid.
*       FALSE           - message is not valid and was written to the log.
*
***************************************************************************
#endif

static BOOLEAN
bMessageIsValid(
    NETTALK_IMPURE_DATA *pIDA,                  /* I  -> impure data area */
    char    *pcNetBuf,                          /* I  -> Network buffer */
    size_t  stNetBufSize                        /* I  network buffer size */
){
    BOOLEAN bValidMessage ;                     /* TRUE when message valid */
    UWORD   uwI ;
    char    *pcValue ;

    bValidMessage = TRUE ;
    if (pIDA->pValidationArray) {
        CS_COMMENT("Validating Message") ;
        uwI = 0 ;
        /*
         * loop thru validation array until message validity determined 
         */
        while ( bValidMessage &&
                (pIDA->pValidationArray[uwI].ucValType != VAL_TYPE_END) ) {
            pcValue = pcNetBuf + pIDA->pValidationArray[uwI].ucValPosition ;
            if (pIDA->pValidationArray[uwI].ucValPosition >= 
                (UCHAR) stNetBufSize) {
                CS_COMMENT_BEGIN 
                    "Character Validation %d,%d,%02x,past end of data-",
                    pIDA->pValidationArray[uwI].ucValType,
                    pIDA->pValidationArray[uwI].ucValPosition, 
                    pIDA->pValidationArray[uwI].ucValValue
                CS_COMMENT_END
            }
            else {
                CS_COMMENT_BEGIN 
                    "Character Validation %d,%d,%02x,%02x-",
                    pIDA->pValidationArray[uwI].ucValType,
                    pIDA->pValidationArray[uwI].ucValPosition, 
                    pIDA->pValidationArray[uwI].ucValValue,
                    *pcValue
                CS_COMMENT_END
            }
            /*
             * if message byte does not match the validation criteria 
             */
            if ((pIDA->pValidationArray[uwI].ucValPosition >= 
                 (UCHAR) stNetBufSize) ||
                (pIDA->pValidationArray[uwI].ucValValue != *pcValue)) {
                uwI++ ;
                /*
                 * skip thru validation array until we find an OR 
                 */
                while ( pIDA->pValidationArray[uwI].ucValType ==
                        VAL_TYPE_LITTLE_AND ) {
                    uwI++ ;
                }
                /*
                 * if we did not find an OR condition, the message is invalid 
                 */
                if (pIDA->pValidationArray[uwI].ucValType !=
                    VAL_TYPE_LITTLE_OR) {
                    bValidMessage = FALSE ;
                    dumper(pcNetBuf,
                           (int) stNetBufSize,
                           (int) pIDA->pValidationArray[uwI].ucValPosition, 
                           GpfArcsLog) ;
                }
            }
            /*
             * else, message byte matches the validation criteria 
             */
            else {
                uwI++ ;
                /*
                 * if the next byte in the validation array is an OR 
                 */
                if (pIDA->pValidationArray[uwI].ucValType ==
                    VAL_TYPE_LITTLE_OR) {
                    /*
                     * skip thru validation array until we find a BIG AND 
                     */
                    while ( (pIDA->pValidationArray[uwI].ucValType ==
                               VAL_TYPE_LITTLE_AND) ||
                              (pIDA->pValidationArray[uwI].ucValType ==
                               VAL_TYPE_LITTLE_OR) ) {
                        uwI++ ;
                    }
                }
            }
        }
    }
    if (pIDA->pForceArray && bValidMessage) {
        uwI = 0 ;
        /*
         * loop thru force array
         */
        while ( pIDA->pForceArray[uwI].ucForceType != FORCE_TYPE_END ) {
            if (pIDA->pForceArray[uwI].ucForceType == FORCE_TYPE_FORCE ) {
                if (pIDA->pForceArray[uwI].ucForcePosition >= 
                    (UCHAR) stNetBufSize) {
                    CS_COMMENT_BEGIN 
                        "Character Force %d,%02x,past end of data-",
                        pIDA->pForceArray[uwI].ucForcePosition, 
                        pIDA->pForceArray[uwI].ucForceValue
                    CS_COMMENT_END
                }
                else {
                    CS_COMMENT_BEGIN 
                        "Character Force %d,%02x-",
                        pIDA->pForceArray[uwI].ucForcePosition, 
                        pIDA->pForceArray[uwI].ucForceValue
                    CS_COMMENT_END
                    /*
                     * force the message byte to the specified value
                     */
                    pcNetBuf[pIDA->pForceArray[uwI].ucForcePosition] =
                        pIDA->pForceArray[uwI].ucForceValue ;
                }
            }
            else if (pIDA->pForceArray[uwI].ucForceType == FORCE_TYPE_COPY ) {
                if (pIDA->pForceArray[uwI].ucForcePosition >= 
                    (UCHAR) stNetBufSize || 
                    pIDA->pForceArray[uwI].ucForcePositionFrom >= 
                    (UCHAR) stNetBufSize) {
                    CS_COMMENT_BEGIN 
                        "Character Force Copy %d,%d,past end of data-",
                        pIDA->pForceArray[uwI].ucForcePosition, 
                        pIDA->pForceArray[uwI].ucForcePositionFrom
                    CS_COMMENT_END
                }
                else {
                    CS_COMMENT_BEGIN 
                        "Character Force Copy %d,%d-",
                        pIDA->pForceArray[uwI].ucForcePosition, 
                        pIDA->pForceArray[uwI].ucForcePositionFrom
                    CS_COMMENT_END
                    /*
                     * force the message byte to the specified value
                     */
                    pcNetBuf[pIDA->pForceArray[uwI].ucForcePosition] =
                        pcNetBuf[pIDA->pForceArray[uwI].ucForcePositionFrom] ;
                }
            }
            uwI++ ;
        }
    }
    return(bValidMessage) ;
}
