#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_udptransport.c - MPI6000 UDP transport layer functions
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains all of the functions which implement the
*   lowest level communication protocol functions.  The code here only
*   assumes that whole datagrams are delivered from the MPI6000 and
*   this code prepares datagrams to be sent to the MPI6000 without
*   further modification.
*
*+  Revision History:
*       02-Nov-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"
#include "mpi6000_ITransport.h"
#include "mpi6000_interface.h" 


typedef struct {
    void                *pvClientSB ;
    vDataProcessingFunc pvfSendBytes ;
    vDataProcessingFunc pvfProcessMessage ;
    vAuditIoFunc        pvfAuditIo ;
    vDataProcessingFunc pvOutOfBandHandler ;

    ByteString          *pbsWriteBuffer ;
    ByteString          bsClientView ;
} UdpTransport ;


PRIVATE UCHAR
ucChecksum(
    UCHAR   *pucBuffer,
    UCHAR   ucLen
) {
    UCHAR   ucResult = 0 ;
    UCHAR   i ;

    for ( i = 0 ; i < ucLen ; i++, pucBuffer++ ) {
        ucResult = (UCHAR) ( ucResult + *pucBuffer ) ;
    }
    return( ucResult ) ;
}

PRIVATE void
vSendRawBytes(
    void                *pvITransport,
    ByteString          *pbsBytes
) {
    ITransport *pTSB = (ITransport*) pvITransport ;    
    UdpTransport *pSB = (UdpTransport*) pTSB->pvInternals ;
    /*
     * Send copy of outgoing data to I/O auditor
     */
    pSB->pvfAuditIo( pSB->pvClientSB, 2, pbsBytes ) ;
    /*
     * Send datagram to MPI6000 device
     */
    pSB->pvfSendBytes( pSB->pvClientSB, pbsBytes ) ;
}

PRIVATE void
vSendMpi6000UdpMsg(
    void                *pvITransport,
    ByteString          *pbsMsg
) {
    ITransport *pTSB = (ITransport*) pvITransport ;    
    UdpTransport *pSB = (UdpTransport*) pTSB->pvInternals ;
    UWORD uwLength ;
    /*
     * Add length word and checksum to message to generate datagram.
     * 
     * Checksum includes length word.
     */
    vBsSetBigEndian( pSB->pbsWriteBuffer ) ;
    uwLength = (UWORD) ( ulBsLength( pbsMsg ) + 3 ) ;
    vBsClear( pSB->pbsWriteBuffer ) ;
    vBsAppendInt16( pSB->pbsWriteBuffer, uwLength ) ;                   /* length word */
    vBsAppendByteString( pSB->pbsWriteBuffer, pbsMsg ) ;                /* message body */
    vBsAppendByte( pSB->pbsWriteBuffer, 
        ucChecksum( pucBsGetByteArray( pSB->pbsWriteBuffer ), 
            (UCHAR) ulBsLength( pSB->pbsWriteBuffer ) ) ) ;             /* checksum */
    /*
     * Send out bytes
     */
    vSendRawBytes( pvITransport, pSB->pbsWriteBuffer ) ;
}

PRIVATE void 
vProcessMpi6000UdpData(
    void        *pvITransport,
    ByteString  *pbsData
) {
    UCHAR ucMsgChkSum ;
    UCHAR ucCalcChkSum ;
   
    ITransport *pTSB = (ITransport*) pvITransport ;    
    UdpTransport *pSB = (UdpTransport*) pTSB->pvInternals ;
    /*
     * Send copy of incoming data to I/O auditor
     */
    pSB->pvfAuditIo( pSB->pvClientSB, 1, pbsData ) ;
    /*
     * Check for out-of-band messages using the Trace/Debug protocol.
     */
    if ( uwBsGetInt16At( pbsData, 0 ) == 0xFFFF ) {
        /*
         * Call out-of-band event handler if one specified.
         */
        if ( pSB->pvOutOfBandHandler != NULL ) {
            pSB->pvOutOfBandHandler( pSB->pvClientSB, pbsData ) ;
        }
        /* 
         * Do not process the message, whether or not there was a handler specified.
         */
        return ;
    }
    /*
     * Calculate checksum
     */
    ucMsgChkSum = ucBsGetByteAt( pbsData, (UCHAR) ( ulBsLength( pbsData ) - 1  ) ) ;
    ucCalcChkSum = ucChecksum( 
        pucBsGetByteArray( pbsData ), (UCHAR) ( ulBsLength( pbsData ) - 1  ) ) ;
    /*
     * verify checksum
     */
    if ( ucMsgChkSum == ucCalcChkSum ) {
        /*
         * Provide a ByteString view of the data to the rest of the code
         * which excludes the length word and the checksum.
         */
        vBsAttachToByteString( &pSB->bsClientView, pbsData, 2, 
            (UCHAR) ( ulBsLength( pbsData ) - 3 ) ) ;
        /*
         * Data coming from the MPI6000 is Big Endian
         */
        vBsSetBigEndian( &pSB->bsClientView ) ;
        /*
         * Process message
         */
        pSB->pvfProcessMessage( pSB->pvClientSB, &pSB->bsClientView ) ;
    }
    else {
        CS_LPRINTF( "Message checksum error, calculated = %u, message = %u.\n",
            ucCalcChkSum, ucMsgChkSum ) ;
        /*
         ***!!! It is assumed here that the protocol is just supposed to time out and retransmit
         */
    }
}

ITransport *
pCreateUdpTransport(
    void                *pvClientSB,
    vDataProcessingFunc pvfSendBytes,
    vDataProcessingFunc pvfProcessMessage,
    vAuditIoFunc        pvfAuditIo,
    vDataProcessingFunc pvOutOfBandHandler
) {
    ITransport *pTSB = (ITransport*) pvCsAllocateOrDie( sizeof *pTSB ) ;
    UdpTransport *pSB = (UdpTransport*) pvCsAllocateOrDie( sizeof *pSB ) ;    
    
    pSB->pvClientSB = pvClientSB ;
    pSB->pvfSendBytes = pvfSendBytes ;
    pSB->pvfProcessMessage = pvfProcessMessage ;
    pSB->pvfAuditIo = pvfAuditIo ;
    pSB->pvOutOfBandHandler = pvOutOfBandHandler ;

    pSB->pbsWriteBuffer = pBsCreateByteString( 300 ) ;

    pTSB->pvfProcessBytes = vProcessMpi6000UdpData ;
    pTSB->pvfSendMessage = vSendMpi6000UdpMsg ;
    pTSB->pvfSendBytes = vSendRawBytes ;
    pTSB->pvInternals = pSB ;
    return( pTSB ) ;
}
