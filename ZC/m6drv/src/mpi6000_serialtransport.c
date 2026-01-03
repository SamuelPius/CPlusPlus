#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_serialtransport.c - MPI6000 serial transport layer functions
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains all of the functions which implement the
*   lowest level serial communication protocol functions. 
*
*+  Revision History:
*       16-Nov-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"
#include "mpi6000_ITransport.h"
#include "mpi6000_serialtransport.h"

#define START_OF_MESSAGE        '&'
#define END_OF_MESSAGE          '%'

typedef enum {
    AWAITING_START_OF_MESSAGE   = 0,
    AWAITING_MESSAGE_LENGTH     = 1,
    AWAITING_MESSAGE_BODY       = 2
} CommState ;

typedef struct {
    void                *pvClientSB ;
    vDataProcessingFunc pvfSendBytes ;
    vDataProcessingFunc pvfProcessMessage ;
    vAuditIoFunc        pvfAuditIo ;
    vDataProcessingFunc pvOutOfBandHandler ;
    
    UCHAR               eCommState ;
    UCHAR               ucBytesExpected ;
    ByteString          *pbsReadBuffer ;
    ByteString          *pbsWriteBuffer ;
    ByteString          bsClientView ;
} SerialTransport ;


PRIVATE void
vProcessMpi6000SerialData(
    void            *pvITransport,
    ByteString      *pbsData
) {
    UCHAR ucData ;
    UCHAR ucMsgLen ;
    ITransport *pTSB = (ITransport*) pvITransport ;
    SerialTransport *pSB = (SerialTransport*) pTSB->pvInternals ;

    vBsReset( pbsData ) ;
    while ( bBsBytesAvailable( pbsData, &ucData ) ) {
        switch ( pSB->eCommState ) {
            case AWAITING_START_OF_MESSAGE : {
                if ( ucData == START_OF_MESSAGE ) {
                    vBsClear( pSB->pbsReadBuffer ) ;
                    vBsAppendByte( pSB->pbsReadBuffer, ucData ) ;
                    pSB->eCommState = AWAITING_MESSAGE_LENGTH ;
                }
                break ;
            }
            case AWAITING_MESSAGE_LENGTH : {
                vBsAppendByte( pSB->pbsReadBuffer, ucData ) ;
                pSB->ucBytesExpected = ucData ;
                pSB->eCommState = AWAITING_MESSAGE_BODY ;
                break ;
            }
            case AWAITING_MESSAGE_BODY : {
                if ( ulBsLength( pSB->pbsReadBuffer ) < pSB->ucBytesExpected ) {
                    vBsAppendByte( pSB->pbsReadBuffer, ucData ) ;
                }
                if ( ulBsLength( pSB->pbsReadBuffer ) == pSB->ucBytesExpected ) {
                    ucMsgLen = (UCHAR) ( ulBsLength( pSB->pbsReadBuffer ) - 5 ) ; /* exclude green bytes */
                    // TODO strip off SOM, length, check checksum, strip off EOM
                    /*
                     * Provide a ByteString view of the data for the client
                     */
                    vBsAttachToByteArray( &pSB->bsClientView, 
                        pucBsGetByteArray( pSB->pbsReadBuffer ) + 2,/* prolog not included */
                        ucMsgLen,                                   /* extending buffer not allowed */
                        ucMsgLen ) ;                                /* length of message portion */
                    /*
                     * Call client message processing function
                     */
                    vBsSetBigEndian( &pSB->bsClientView ) ;
                    pSB->pvfProcessMessage( pSB->pvClientSB, &pSB->bsClientView ) ;
                    pSB->eCommState = AWAITING_START_OF_MESSAGE ;
                }
                break ;
            }
        }
    }
}

PRIVATE void
vSendRawBytes(
    void                *pvITransport,
    ByteString          *pbsBytes
) {
    ITransport *pTSB = (ITransport*) pvITransport ;
    SerialTransport *pSB = (SerialTransport*) pTSB->pvInternals ;

    CS_LPRINTF( "Writing packet:\n" ) ;
    vBsAnnotate( pbsBytes ) ;
    pSB->pvfSendBytes( pSB->pvClientSB, pbsBytes ) ;
}

PRIVATE void
vSendMpi6000SerialMsg(
    void                *pvITransport,
    ByteString          *pbsMsg
) {
    ITransport *pTSB = (ITransport*) pvITransport ;
    SerialTransport *pSB = (SerialTransport*) pTSB->pvInternals ;
    UWORD uwPacketLength = (UWORD) ( ulBsLength( pbsMsg ) + 5 ) ;
    UWORD uwCRC ;

    vBsClear( pSB->pbsWriteBuffer ) ;
    vBsAppendByte( pSB->pbsWriteBuffer, (UCHAR) START_OF_MESSAGE ) ;
    vBsAppendInt16( pSB->pbsWriteBuffer, uwPacketLength ) ;
    vBsAppendByteString( pSB->pbsWriteBuffer, pbsMsg ) ;
    uwCRC = 0 ;
    vBsAppendInt16( pSB->pbsWriteBuffer, uwCRC ) ;
    vBsAppendByte( pSB->pbsWriteBuffer, (UCHAR) END_OF_MESSAGE ) ;
    /*
     * Send raw bytes
     */
    vSendRawBytes( pvITransport, pSB->pbsWriteBuffer ) ;
}


ITransport *
pCreateSerialTransport(
    void                *pvClientSB,
    vDataProcessingFunc pvfSendBytes,           /* function which sends raw bytes over transport */
    vDataProcessingFunc pvfProcessMessage,      /* function which processes fully decoded messages */
    vAuditIoFunc        pvfAuditIo,             /* function which audits I/O */
    vDataProcessingFunc pvfOutOfBandHandler     /* function that handles out-of-band messages */
) {
    ITransport *pTSB = (ITransport*) pvCsAllocateOrDie( sizeof *pTSB ) ;
    SerialTransport *pSB = (SerialTransport*) pvCsAllocateOrDie( sizeof *pSB ) ;    

    pSB->pvClientSB = pvClientSB ;
    pSB->pvfSendBytes = pvfSendBytes ;
    pSB->pvfProcessMessage = pvfProcessMessage ;
    pSB->pvfAuditIo = pvfAuditIo ;
    pSB->pvOutOfBandHandler = pvfOutOfBandHandler ;

    pSB->pbsReadBuffer = pBsCreateByteString( 100 ) ;
    pSB->pbsWriteBuffer = pBsCreateByteString( 100 ) ;

    pTSB->pvfProcessBytes = vProcessMpi6000SerialData ;
    pTSB->pvfSendMessage = vSendMpi6000SerialMsg ;
    pTSB->pvfSendBytes = vSendRawBytes ;
    pTSB->pvInternals = pSB ;
    return( pTSB ) ;
}
