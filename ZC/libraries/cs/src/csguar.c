#ifdef FILE_PROLOG
**************************************************************************
*- File:  csguar.c - Guaranteed message processing routines.
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved.
*
*-  Description:
*       Guaranteed message processing routines for requesting retransmission
*       and bumping the data overwrite fence.
*
*+  Contents:
*       EXTERNAL rCsGuaranteedRetransmit - Retransmit request initiator
*       EXTERNAL rCsGuaranteedFenceBump  - Fence bump request initiator
*       EXTERNAL rCsGuaranteedAckBump    - Ack bump request initiator
*
*+  Revision History:
**************************************************************************
#endif

#include "cs.h"                                 /* CS definitions */
#include "mhintrnl.h"                           /* MH internal definitions */

#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  rCsGuaranteedRetransmit - Request a message retransmission.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*-  Calling Convention:
*       RETCODE
*       rCsGuaranteedRetransmit(
*           DESTID       SID,                  /* I  Source Id */
*           DESTID       DID,                  /* I  Destination Id */
*           ULONGWORD   ulTail                  /* I  Seq # to re-xmit from */
*       ) ;
*
*-  Description:
*       Given a reliable link identifier -- (source,destination) id pair --
*       and a starting sequence number, request that the guaranteed
*       message delivery system (Transaction File Manager) resend all
*       messages up to the present.
*
*-  Algorithm:
*       Construct message header with TfmType MHTFM_RETRANSMIT.
*       Save raw data mode state.
*       Enable raw data mode.
*       Send message header with zero length body.
*       Restore raw data mode state.
*       RETURN ''status from send''.
*
*-  Implicit Inputs:
*       None
*
*-  Implicit Outputs:
*   STDMHOUT
*
*-  Return Values:
*   Error codes from internally called CS routines.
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
*   None
*
*+  Revision History:
***************************************************************************
#endif

RETCODE
rCsGuaranteedRetransmit(
    DESTID       SID,                          /* I  Source Id */
    DESTID       DID,                          /* I  Destination Id */
    ULONGWORD   ulTail                          /* I  Seq # to re-xmit from */
){
    MH_STATUS   MessageHeader ;                 /* a message header */
    BOOLEAN     bRdm;                          /* saved raw data mode state */
    RETCODE     rc ;                            /* general return code */
    size_t      iNumItems;                      /* # of items for CsIoWrite */

    MessageHeader.uwMsgSize = 0;                /* zero message length */
    MessageHeader.DestId = SID;               /* set destination id = src */
    MessageHeader.SrcId = DID;                /* set source id = dest */
    MessageHeader.ulSequence = ulTail ;         /* set sequence # */
#if 0
    MessageHeader.ucTFMType = MHTFM_RETRANSMIT ;    /* set request type */
#endif
    MessageHeader.Priority = 2 ;                 /* TFM controls priority 2*/

    if(!CS_SUCCESS( 
        rc = rCsIoControl(STDMHOUT,CSIOCTL_GET(CSIOCTL_RAW_DATA_MODE),1,&bRdm) 
        ) )  {
        return rc ;
    }
        
    if(!CS_SUCCESS( 
        rc = rCsIoControl(STDMHOUT,CSIOCTL_SET(CSIOCTL_RAW_DATA_MODE),1,0) 
        ) )  {
        return rc ;
    }

    rc = rCsIoWrite(
            (P_VOID *)&MessageHeader,               /* buffer */
            1,                                      /* item size */
            sizeof(MH_STATUS),                      /* # of items to write */
            (size_t *)&iNumItems,                   /* # of items written */
            STDMHOUT) ;                             /* file */
    rCsIoControl(STDMHOUT,CSIOCTL_SET(CSIOCTL_RAW_DATA_MODE),bRdm,0) ;
    return rc;
}

#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  rCsGuaranteedFenceBump -- Request a overwrite fence bump
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       RETCODE
*       rCsGuaranteedFenceBump(
*           DESTID       SID,                  /* I  Source Id */
*           DESTID       DID,                  /* I  Destination Id */
*           ULONGWORD   ulFence                /* I  Latest seq # backed up */
*       ) ;
*
*-  Description:
*       Given a reliable link identifier -- (source,destination) id pair --
*       and a fence sequence number, inform the guaranteed message delivery 
*       system (Transaction File Manager) that no further retransmits will
*       be requested up to and including the fence sequence number.
*
*-  Algorithm:
*       Construct message header with TfmType MHTFM_FENCE_BUMP.
*       Save raw data mode state.
*       Enable raw data mode.
*       Send message header with zero length body.
*       Restore raw data mode state.
*       RETURN ''status from send''.
*
*-  Implicit Inputs:
*       None
*
*-  Implicit Outputs:
*   STDMHOUT
*
*-  Return Values:
*   Error codes from internally called CS routines.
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
*   None
*
*+  Revision History:
***************************************************************************
#endif

RETCODE
rCsGuaranteedFenceBump(
    CS_TIME_T   *pTimeStamp,
    BOOLEAN     bPropagate
){
    MH_STATUS MessageHeader ;
    BOOLEAN   bRdm;
    RETCODE rc ;
    size_t iNumItems;

    MessageHeader.uwMsgSize = 0;
    MessageHeader.DestId = 0 ;
    MessageHeader.SrcId = 0 ;
    MessageHeader.ulSequence = 0 ;
    MessageHeader.TimeStamp = *pTimeStamp ;
    if (bPropagate)  {
        MessageHeader.ucTFMType = MHTFM_BUMP_FENCE_FWD ;
    }
    else  {
        MessageHeader.ucTFMType = MHTFM_BUMP_FENCE;
    }
    MessageHeader.Priority = 1 ;

    if(!CS_SUCCESS( 
        rc = rCsIoControl(STDMHOUT,CSIOCTL_GET(CSIOCTL_RAW_DATA_MODE),1,&bRdm) 
        ) )  {
        return rc ;
    }

    if(!CS_SUCCESS( 
        rc = rCsIoControl(STDMHOUT,CSIOCTL_SET(CSIOCTL_RAW_DATA_MODE),1,0) 
        ) )  {
        return rc ;
    }
    rc = rCsIoWrite((P_VOID *)&MessageHeader,1,
        sizeof(MH_STATUS),(size_t *)&iNumItems,STDMHOUT) ;
    rCsIoControl(STDMHOUT,CSIOCTL_SET(CSIOCTL_RAW_DATA_MODE),bRdm,0) ;
    return rc ;
}
