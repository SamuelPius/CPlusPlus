#include "cs.h"
/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;
/*
 * In response to a CS_TXID_PING, reply back with a CS_TXID_PING_RESPONSE
 */
RETCODE
rCsSendPingResponse(
    void
){
    RETCODE rCode;
    UWORD uwTxId = CS_TXID_PING_RESPONSE;
    size_t stSize;
    vCsSetReply() ;
    rCode = rCsIoWrite( &uwTxId, 1, sizeof( uwTxId ), &stSize, STDMHOUT );
    return( rCode );
}
