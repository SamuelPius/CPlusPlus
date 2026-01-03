#include "cs.h"
#include "csintrnl.h"
#include "csnewio.h"
#include <string.h>

extern CS_CVT *pCsCvt ;
static CS_OBJECT_INFO *pObjectTable ;

static RETCODE
rNotTimerHandler( 
    void *pvParam
) {

    CS_OBJECT_INFO *pTable = pvParam ;
    RETCODE rIoStatus ;
    RETCODE rc ;
    RETCODE rcUser ;
    size_t  stTransferCount ;
    UWORD   uwTransferCount ;
    DESTID  SourceId ;
    CS_OBJECT_INFO *p ;
    CS_OBJECT_INFO *pHandler ;

    /*
     * get completion status of read
     */
    rc = rCsIoControl( pTable->fReadHandle,
                       CSIOCTL_GET( CSIOCTL_STATUS ),
                       0, &rIoStatus ) ;
    if ( !CS_SUCCESS( rc ) ) {
        return( rc ) ;
    }
    /*
     * get the number of bytes read
     */
    rc = rCsIoControl( pTable->fReadHandle,
                       CSIOCTL_GET( CSIOCTL_TRANSFER_COUNT ),
                       0, &uwTransferCount ) ;
    if ( !CS_SUCCESS( rc ) ) {
        return( rc ) ;
    }
    /*
     * If this is a message arriving on STDMHIN then
     * get the Id of the sender to see if there is a user-
     * specified read completion handler for messages from
     * that destination.
     */
    pHandler = pTable ;   /* default Handler object */
    if ( pTable->fReadHandle == STDMHIN ) {
        rc = rCsIoControl( pTable->fReadHandle,
                           CSIOCTL_GET( CSIOCTL_SOURCE ),
                           0, &SourceId ) ;
        if ( !CS_SUCCESS( rc ) ) {
            return( rc ) ;
        }
        /*
         * Search the object table to see if there are any
         * channels open to this destination
         */
        for ( p = pObjectTable ;
            p->iUserHandle != CS_OBJECT_TABLE_EOT ; p++ ) {
            if ( p->DestId == SourceId ) {
                /*
                 * Handler for messages from this destination found.
                 * Call the specified user handler function making it
                 * it look like the message came from a private channel
                 * to/from this destination.
                 */
                pHandler = p ;
                break ; /* Take the first match */
            }
        } 
    }
    /*
     * call the user-specified i/o completion handler
     */
    rcUser = (*(pHandler->Handler))(
        pHandler->iUserHandle,
        rIoStatus,
        pTable->sIoBuffer,
        (size_t)uwTransferCount,
        pCsCvt->pSB ) ;
    /*
     * queue another read
     */
    rc = rCsIoRead( pTable->sIoBuffer, 
                    sizeof( CHAR ),
                    pTable->ulIoLength,
                    &stTransferCount,
                    pTable->fReadHandle ) ;
    if ( !CS_SUCCESS( rc ) ) {
        if ( CS_SUCCESS( rcUser ) ) {
            return( rc ) ;
        }
    }
    return( rcUser ) ;
}


static
RETCODE
rCsInitializeNotTimer( 
    CS_OBJECT_INFO *pTable
) {

    RETCODE rc ;
    size_t stLen ;
    BOOLEAN bMhOutput = FALSE ;
    BOOLEAN bMhInput = FALSE ;
    CHAR *sName ;

    /*
     * find the beginning of the device/destination name
     */
    if (bCsStrMatch(pTable->sName,"mh"))  {
        bMhInput = TRUE ;
    }
    else  {
        /*
         * determine whether channel is for message handler output
         */
        bMhOutput = bCsStrNMatch("mh%",pTable->sName,3) ;
    }
    if ( !bMhOutput ) {
        /*
         * allocate read buffer. 
         */
        pTable->sIoBuffer = CS_CALLOC( pTable->ulIoLength ) ;
        if ( pTable->sIoBuffer == NULL ) {
            return( RETURN_CODE(CS_STATUS_ERROR, CS_REASON_INSUF_MEMORY)) ;
        }
    }
    if ( !bMhInput )  {
        /*
         * open write channel, except for STDMHIN
         */
        sName = strchr(pTable->sName,'%') ;
        if (sName == NULL)  {
            sName = pTable->sName ;
        }
        else  {
            sName++ ;
        }
        rc = rCsIoOpen( sName, 
                        ReadWrite, 
                        CSIO_FILE, 
                        &pTable->fWriteHandle ) ;
        if ( !CS_SUCCESS( rc ) ) {
            return( rc ) ;
        }
        /*
         * set write channel for blocking i/o
         */
        rc = rCsIoControl( pTable->fWriteHandle,
                           CSIOCTL_SET( CSIOCTL_BLOCKING ),
                           1, 0 ) ;
        if ( !CS_SUCCESS( rc ) ) {
            return( rc ) ;
        }
        /*
         * If a read handler has been specified then get
         * and save the DestId of the recipient so that
         * messages from that destination can be detected
         * later and directed to the appropriate handler.
         */
        if ( pTable->Handler != NULL ) {
            rc = rCsIoControl( pTable->fWriteHandle,
                               CSIOCTL_GET( CSIOCTL_DEST ),
                               0, &pTable->DestId ) ;
            if ( !CS_SUCCESS( rc ) ) {
                return( rc ) ;
            }
        }
    }
    if ( !bMhInput && !bMhOutput ) {
        /*
         * make a duplicate of write channel for reading, except MH channels
         */
        rc = rCsDupCsFile( &pTable->fReadHandle, pTable->fWriteHandle ) ;
        if ( !CS_SUCCESS( rc ) ) {
            return( rc ) ;
        }
    }
    else if ( bMhInput )  {
        pTable->fWriteHandle = STDMHOUT ;
        pTable->fReadHandle = STDMHIN ;
        /*
         * get CS allocated event number for STDMHIN
         */
        rc = rCsIoControl( pTable->fReadHandle,
                           CSIOCTL_GET( CSIOCTL_EVENT_NUMBER ),
                           0, &pTable->uwEvent ) ;
        if ( !CS_SUCCESS( rc ) ) {
            return( rc ) ;
        }                
    }
    if ( pTable->fReadHandle != 0 ) {
        /*
         * set read channel for non-blocking i/o, except MH%* files
         */
        rc = rCsIoControl( pTable->fReadHandle,
                           CSIOCTL_SET( CSIOCTL_BLOCKING ),
                           0, 0 ) ;
        if ( !CS_SUCCESS( rc ) ) {
            return( rc ) ;
        }
        if ( pTable->uwEvent == 0 ) {
            /*
             * allocate an event flag for i/o read completion
             * STDMHIN already has an event flag allocated.
             */
            rc = rCsGetEventNumber( &pTable->uwEvent ) ;
            if ( !CS_SUCCESS( rc ) ) {
                return( rc ) ;
            }
        }
        /*
         * associate the event flag with i/o read completion
         */
        rc = rCsIoControl( pTable->fReadHandle,
                           CSIOCTL_SET( CSIOCTL_EVENT_NUMBER ),
                           pTable->uwEvent, 0 ) ;
        if ( !CS_SUCCESS( rc ) ) {
            return( rc ) ;
        }
        /*
         * register the event and the handler
         */
        vCsEventWaitRoutine( pTable->uwEvent, rNotTimerHandler, pTable ) ;
        /*
         * post initial read on input channel
         */
        rc = rCsIoRead( pTable->sIoBuffer, 
                        1,
                        pTable->ulIoLength,
                        &stLen,
                        pTable->fReadHandle ) ;
        if ( !CS_SUCCESS( rc ) ) {
            return( rc ) ;
        }
    }
    return( CS_RETCODE_SUCCESS ) ;
}


static RETCODE
rTimerExpired(
    void    *pvParam
){
    CS_OBJECT_INFO *pTable = pvParam ;
    RETCODE rc ;

    rc = (*(pTable->Handler))(
        pTable->iUserHandle,
        CS_RETCODE_SUCCESS,
        pTable->sIoBuffer,
        (size_t)pTable->ulIoLength,
        pCsCvt->pSB) ;
    return(rc) ;
}

static CS_OBJECT_INFO *
pFindObject(
    int     iUserHandle
){
    CS_OBJECT_INFO *pTable = pObjectTable ;

    for ( ; pTable->iUserHandle != CS_OBJECT_TABLE_EOT ; pTable++)  {
        if (pTable->iUserHandle == iUserHandle)  {
            return(pTable) ;
        }
    }
    return(NULL) ;
}

RETCODE
rCsWrite(
    int     iUserHandle,
    void    *pvBuffer,
    ULONGWORD ulIoLength
){
    RETCODE rc = CS_RETCODE_SUCCESS ;
    CS_OBJECT_INFO *pTable ;
    size_t  nb ;

    if (pObjectTable == NULL)  {
        CS_LPRINTF("Call to rCsWrite with no valid object table!\n") ;
        exit(99) ;
    }
    pTable = pFindObject(iUserHandle) ;
    if (pTable != NULL)  {
        if (pTable->bTimer)  {
            if (pTable->bActive)  {
                rCsCancelTimer(pTable->uwEvent) ;
                pTable->bActive = FALSE ;
            }
            if (ulIoLength != CS_OBJECT_CANCEL_TIMER)  {
                if (pvBuffer == NULL)  {
                    rc = rCsSetTimer(pTable->uwEvent,
                        (ulIoLength != CS_OBJECT_CURRENT_TIMEOUT ? ulIoLength :
                        pTable->ulIoLength),pTable->uwEvent) ;
                }
                else  {
                    rc = rCsSetHighResTimer(pTable->uwEvent,pvBuffer,
                        pTable->uwEvent,ulIoLength) ;
                }
                if (CS_SUCCESS(rc))  {
                    pTable->bActive = TRUE ;
                }
            }
        }
        else if (pTable->fWriteHandle != 0) {
            rCsIoWrite(pvBuffer,1,(size_t)ulIoLength,&nb,
                pTable->fWriteHandle) ;
            rc = CS_RETCODE_SUCCESS ;
        }
        else  {
            CS_LPRINTF("Write detected to closed file %s\n",
                pTable->sName) ;
            return(RETURN_CODE(CS_STATUS_FATAL,CS_IOERR_INVALID_ARCS_NUM)) ;
        }
        return(rc) ;
    }
    return(RETURN_CODE(CS_STATUS_FATAL,CS_IOERR_INVALID_ARCS_NUM)) ;
}
    
RETCODE
rCsInitialize(
    COMP_ID  iCompId,
    CS_OBJECT_INFO *pTable,
    CS_CONFIG_KEYWORD_INFO *pKeyInfo,
    void    *pSB
){
    RETCODE rc ;
    PARSED_STRING Str ;
    PARSED_STRING *pStr = &Str ;
    CS_OBJECT_INFO *p ;

    rc = rCsInit() ;
    if (!CS_SUCCESS(rc))  {
        fprintf(stderr,"rCsInit: status %u reason %u\n",
            STATUS(rc),REASON(rc)) ;
        return(rc) ;
    }
    rc = rCsConfigureTask(pSB,iCompId,pKeyInfo) ;
    if (!CS_SUCCESS(rc))  {
        return(rc) ;
    }
    rc = rCsEventInit() ;
    if (!CS_SUCCESS(rc))  {
        CS_LPRINTF("EventInit failed status %u reason %u\n",
            STATUS(rc),REASON(rc)) ;
        return(rc) ;
    }
    pCsCvt->pSB = pSB ;
    pObjectTable = pTable ;
    /*
     * pass 1, find non-timer entries and handle them.
     */
    p = pTable ;
    rc = CS_RETCODE_SUCCESS ;
    for (p=pTable ; p->iUserHandle != CS_OBJECT_TABLE_EOT ; p++)  {
        if (bCsStrNMatch(p->sName,"timer%",6))  {
            p->bTimer = TRUE ;
            rc = rCsGetEventNumber(&p->uwEvent) ;
            if (CS_SUCCESS(rc))  {
                vCsEventWaitRoutine(p->uwEvent,rTimerExpired,p) ;
            }
        }
        else  {
            rc = rCsInitializeNotTimer(p) ;
        }
        if (!CS_SUCCESS(rc))  {
            CS_LPRINTF("Error opening \"%s\" - reason %u\n",p->sName,
                REASON(rc)) ;
            break ;
        }
    }
    if (!CS_SUCCESS(rc))  {
        return(rc) ;
    }
    if (!CS_SUCCESS(rc=rCsConfigOpen()))  {
        return(rc) ;
    }
    while (CS_SUCCESS(rCsConfigRead(pStr)))  {
        p = pTable ;
        for (p=pTable ; p->iUserHandle != CS_OBJECT_TABLE_EOT ; p++)  {
            if (p->bTimer &&
                bCsStrMatch(strchr(p->sName,'%')+1,pStr->sToken[0]))  {
                if (pStr->wNumTokens < 2)  {
                    CS_LPRINTF("Insufficient tokens: %s\n",pStr->sToken[0]) ;
                    return(RETURN_CODE(CS_STATUS_FATAL,
                        CS_CONFIG_DID_NOT_FIND_KEYWORD)) ;
                }
                p->ulIoLength = atoi(pStr->sToken[1]) ;
                break ;
            }
        }
    }
    vCsConfigClose() ;
    return(rc) ;
}
