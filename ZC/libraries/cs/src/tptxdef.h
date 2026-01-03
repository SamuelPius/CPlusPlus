#ifdef FILE_PROLOG
**************************************************************************
*- File:  TPTXDEF.H - Transaction Processor message ID Header File
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved.
*
*-  Description:
*       This include file contains the Transaction Processor''s message 
*       definition information.
*
*+  Revision History:
**************************************************************************
#endif

#ifndef _TPTXDEF_H_DEFINED
#define _TPTXDEF_H_DEFINED

/***************************************************************/
/* Constants for Incoming TP transaction messages              */
/***************************************************************/
#define TP_MSGS_MIN                             0
#define TP_MSGS_MAX                             1999

#define TP_DISP_MIN                             TP_MSGS_MIN + 1000
#define TP_DISP_MAX                             TP_DISP_MIN + 499

#define TP_MONT_MIN                             TP_MSGS_MIN + 1500
#define TP_MONT_MAX                             TP_MONT_MIN + 499

/* the defines for the message numbers used by transaction processor. */
#define DE_MESSAGE_BASE                         1000

/* messages from the Host/Plaza Display Executive generated messages. */
#define TX_SC_AVI_ACTIVITY                      DE_MESSAGE_BASE + 1
#define TX_AVI_DETAIL_FAILED                    DE_MESSAGE_BASE + 2
#define TX_SEQ_NUM_UTILITY                      DE_MESSAGE_BASE + 3
#define TX_PA_HEARTBEAT                         DE_MESSAGE_BASE + 4

/* the defines for the message numbers used by transaction processor. */
#define MO_MESSAGE_BASE                         1500

/* messages from the Host/Plaza/Service Center monitoring processes.*/
#define TM_MESSAGE_ALARM_SET                    MO_MESSAGE_BASE + 0 
#define TM_MESSAGE_ALARM_CLEAR                  MO_MESSAGE_BASE + 1
#define TM_MESSAGE_STATUS                       MO_MESSAGE_BASE + 2 
#define TM_MESSAGE_TIME_UPDATE                  MO_MESSAGE_BASE + 3
#define UM_MESG_NUM_ALARM_SET                   MO_MESSAGE_BASE + 4 
#define UM_MESG_NUM_ALARM_CLEAR                 MO_MESSAGE_BASE + 5 
#define UM_MESG_NUM_STATUS                      MO_MESSAGE_BASE + 6 
#define UM_MESG_NUM_SHUTDOWN                    MO_MESSAGE_BASE + 7 
#define TX_RTM_ALARM_ACK                        MO_MESSAGE_BASE + 8
#define MD_MESSAGE_NUMBER_ALARM                 MO_MESSAGE_BASE + 9
#define TX_TFM_ALARM                            MO_MESSAGE_BASE + 10
#define TX_SECURITY_MON_EVENT                   MO_MESSAGE_BASE + 11
#define TX_SECURITY_MON_FAILURE                 MO_MESSAGE_BASE + 12
#define TX_CHNG_MAX_THRUPUT                     MO_MESSAGE_BASE + 13
/* Message from TP to MD */
#define TP_PAGE_REQUEST                         MO_MESSAGE_BASE + 14

#define TX_COMMON_ALARM                         MO_MESSAGE_BASE + 15
#define TX_MLT_AVI_DIAG_ALARM                   MO_MESSAGE_BASE + 16
#define TX_TFM_ERROR_LINE_NOTIFICATION          MO_MESSAGE_BASE + 16

#endif
