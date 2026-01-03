#ifdef FILE_PROLOG
**************************************************************************
*- File:  CSTXDEF.H - Common Services Transaction ID Header File
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved.
*
*-  Description:
*       This include file contains the Common Services message 
*       definition information.
*
*+  Revision History:
**************************************************************************
#endif

#ifndef _CSTXDEF_H_DEFINED
#define _CSTXDEF_H_DEFINED
#define CS_TX_SHUTDOWN          0xFFFF  /* value for Shutdown */
#define CS_TXID_LINK_STATUS     0x8000  /* value for this transaction */
#define CS_TXID_PING            0x8001  /* Ping uwTxId */
#define CS_TXID_PING_RESPONSE   0x8002  /* Ping Response uwTxId */

#define CS_TXID_RLINK_BUMPFENCE 0x8100  /* RLink in-band bump request (TFM) */

#define CS_TXID_AMTECH_MSG      0x8fff  /* TX is an Amtech message */
#endif
