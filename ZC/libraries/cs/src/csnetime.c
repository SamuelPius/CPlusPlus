/* CSNETIME.C - CS network time related routines. */

#include    "cs.h"
#include    "csintrnl.h"
#include    "csdib.h"
#include    <string.h>
#include    <ctype.h>
#include    <errno.h>
#if defined(CS_UNIX_IO) && !defined(WNT)
#include    <unistd.h>
#endif

#define NetError errno
#define CS_NET_BUF_SIZE 1500

#if defined(WNT)
#include <windows.h>
#include <winsock2.h>
#undef  NetError
#define NetError WSAGetLastError()
#define SockClose(x)  closesocket(x)

#else   /* !WNT */
#define INVALID_SOCKET  (-1)
#if !defined(VMS)
#define SockClose(x)  close(x)
#else   /* VMS */
#define SockClose(x)  sys$dassgn(x)
#endif  /* !VMS */
/*
 * TCP/IP sockets include files.
 */

#if defined(VMS)

#include "multinet_root:[multinet.include.sys]types.h"
#include "multinet_root:[multinet.include.sys]socket.h"
#include "multinet_root:[multinet.include]netdb.h"
#include "multinet_root:[multinet.include.netinet]in.h"

#else   /* !VMS */

#include <netinet/in.h>
#include <netdb.h>
#include <sys/socket.h>
#if !defined(__QNX4__) && !defined(WNT)
#include <arpa/inet.h>
#endif  /* !defined(__QNX4__) */

#endif

#endif  /* VMS */

extern CS_CVT *pCsCvt ;

#define SECDAY      (24UL*3600UL)
#define TIME_DELTA  ((70UL*365UL*SECDAY)+((70/4)*SECDAY))

RETCODE
rCsReadTCP37Time(
    CS_FILE     TimeLink,
    CS_TIME_T   *pTime
){
    RETCODE     rc, rResult ;
    ULONGWORD   ulNetTime ;
    size_t      stNumItems ;
    UWORD       uwOldTimeLinkEvent ;
    UWORD       bOldTimeLinkBlocking ;
    UWORD       uwTimeLinkReadEvent ;
    UWORD       uwTimeLinkReadTimerEvent ;

    memset(pTime,0,sizeof *pTime) ;     /* zap everything */

    /*
     * Get old event number associated with Timelink.
     */
    rResult = rCsIoControl( TimeLink ,
                            CSIOCTL_GET(CSIOCTL_EVENT_NUMBER) ,
                            0 ,
                            &uwOldTimeLinkEvent
                            ) ;

    if ( !CS_SUCCESS( rResult ) )  {

        CS_LPRINTF("rCsReadTCP37Time(): Couldn't retrive old event number associated with TimeLink.") ;
        return rResult ;
    }

    /*
     * Get old read blocking flag for TimeLink.
     */
    rResult = rCsIoControl( TimeLink ,
                            CSIOCTL_GET(CSIOCTL_BLOCKING) ,
                            0 ,
                            &bOldTimeLinkBlocking
                            ) ;

    if ( !CS_SUCCESS( rResult ) )  {

        CS_LPRINTF("rCsReadTCP37Time(): Couldn't retrive old read blocking flag set to TimeLink.") ;
        return rResult ;
    }

    rResult = rCsGetEventNumber( &uwTimeLinkReadEvent) ;

    if ( !CS_SUCCESS( rResult ) )  {

        CS_LPRINTF("rCsReadTCP37Time(): Couldn't get event number for TimeLink read event.") ;
        return rResult ;
    }

    rResult = rCsGetEventNumber( &uwTimeLinkReadTimerEvent) ;

    if ( !CS_SUCCESS( rResult ) )  {

        CS_LPRINTF("rCsReadTCP37Time(): Couldn't get event number for TimeLink read timeout event.") ;
        rCsFreeEventNumber( uwTimeLinkReadEvent ) ;
        return rResult ;
    }

    rResult = rCsIoControl( TimeLink ,
                            CSIOCTL_SET( CSIOCTL_EVENT_NUMBER ) ,
                            uwTimeLinkReadEvent ,
                            0 ) ;

    if ( !CS_SUCCESS( rResult ) )  {

        CS_LPRINTF("rCsReadTCP37Time(): Couldn't associate a event number with TimeLink.") ;
        rCsFreeEventNumber( uwTimeLinkReadEvent ) ;
        rCsFreeEventNumber( uwTimeLinkReadTimerEvent ) ;
        return rResult ;
    }

    rResult = rCsIoControl( TimeLink ,
                            CSIOCTL_SET(CSIOCTL_BLOCKING) ,
                            0 ,
                            0 ) ;

    if ( !CS_SUCCESS( rResult ) )  {

        CS_LPRINTF("rCsReadTCP37Time(): Failed to set TimeLink to non-blocking read.") ;
        rCsClearEvent( uwTimeLinkReadEvent ) ;
        rCsFreeEventNumber( uwTimeLinkReadEvent ) ;
        rCsFreeEventNumber( uwTimeLinkReadTimerEvent ) ;
        return rResult ;
    }

    rc = rCsIoRead( (P_VOID)&ulNetTime ,
                    1 ,
                    sizeof ulNetTime ,
                    &stNumItems ,
                    TimeLink
                    ) ;

    if ( !CS_SUCCESS( rc )  )  {

        CS_LPRINTF("rCsReadTCP37Time(): rCsIoRead failed.") ;
        rCsClearEvent( uwTimeLinkReadEvent ) ;
        rCsFreeEventNumber( uwTimeLinkReadEvent ) ;
        rCsFreeEventNumber( uwTimeLinkReadTimerEvent ) ;
        return rc ;
    }

    rResult = rCsSetTimer( uwTimeLinkReadTimerEvent ,
                           1000 , /* try 10 secs now - hsiao */
                           uwTimeLinkReadTimerEvent ) ;

    if ( !CS_SUCCESS( rResult ) )  {
        CS_LPRINTF("rCsReadTCP37Time(): Couldn't set TimeLink read timer.") ;
        rCsClearEvent( uwTimeLinkReadEvent ) ;
        rCsFreeEventNumber( uwTimeLinkReadEvent ) ;
        rCsFreeEventNumber( uwTimeLinkReadTimerEvent ) ;
        return rResult ;
    }

    rResult = rCsWaitEvents( uwTimeLinkReadEvent ,
                             uwTimeLinkReadTimerEvent ,
                             CS_NULLEVENT
                             ) ;

    if ( !(CS_SUCCESS( rResult ))) {

        CS_LPRINTF("rCsReadTCP37Time(): rCsWaitEvent() failed in rCsReadTCP37Time().") ;
        rCsClearEvent( uwTimeLinkReadEvent ) ;
        rCsClearEvent( uwTimeLinkReadTimerEvent ) ;
        rCsFreeEventNumber( uwTimeLinkReadEvent ) ;
        rCsFreeEventNumber( uwTimeLinkReadTimerEvent ) ;
        return rResult ;
    }

    if ( (rResult = rCsClearEvent(uwTimeLinkReadEvent)) ==
         RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_EVENT_WAS_SET) )  {

        rResult = rCsCancelTimer( uwTimeLinkReadTimerEvent ) ;

        if ( !CS_SUCCESS( rResult ) )  {

            CS_LPRINTF("rCsReadTCP37Time(): Warning: Cancel TimeLink read timer failed.") ;
        }

        rResult = rCsClearEvent( uwTimeLinkReadTimerEvent ) ;

        if ( !CS_SUCCESS( rResult ) )  {

            CS_LPRINTF("rCsReadTCP37Time(): Failed to clear TimeLink read timer event.") ;
        }
    }

    if ( (rResult = rCsClearEvent(uwTimeLinkReadTimerEvent)) ==
        RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_EVENT_WAS_SET) )  {

        CS_LPRINTF("rCsReadTCP37Time(): TimeLink read timeout.") ;

        /*
         * Cancel the read that was posted before the timeout.
         */
        rResult = rCsIoControl( TimeLink ,
                                CSIOCTL_SET( CSIOCTL_CANCEL ) ,
                                0 ,
                                0 ) ;

        if ( !(CS_SUCCESS( rResult ))) {

            CS_LPRINTF("rCsReadTCP37Time(): Cancel TimeLink read failed after timeout.") ;
        }

        rResult = rCsClearEvent( uwTimeLinkReadEvent ) ;

        if ( !CS_SUCCESS( rResult ) )  {

            CS_LPRINTF("rCsReadTCP37Time(): Failed to clear TimeLink read event.") ;
        }

        rCsFreeEventNumber( uwTimeLinkReadEvent ) ;
        rCsFreeEventNumber( uwTimeLinkReadTimerEvent ) ;
        return RETURN_CODE(CS_STATUS_WARNING,CS_REASON_UNSPECIFIED) ;
    }

    rResult = rCsIoControl( TimeLink ,
                            CSIOCTL_GET(CSIOCTL_TRANSFER_COUNT) ,
                            0 ,
                            &stNumItems
                            ) ;

    if ( CS_SUCCESS( rResult ) && stNumItems == sizeof ulNetTime )  {
        pTime->CalendarTime = ntohl(ulNetTime) - TIME_DELTA ;
    }
    else  {
        CS_LPRINTF("rCsReadTCP37Time(): Failed to get transfer count.") ;
        rc = RETURN_CODE(CS_STATUS_WARNING, CS_REASON_UNSPECIFIED) ;
    }

    rCsFreeEventNumber( uwTimeLinkReadEvent ) ;
    rCsFreeEventNumber( uwTimeLinkReadTimerEvent ) ;

    /*
     * Associate old event number with Timelink.
     */
    rResult = rCsIoControl( TimeLink ,
                            CSIOCTL_SET(CSIOCTL_EVENT_NUMBER) ,
                            uwOldTimeLinkEvent ,
                            0 ) ;

    if ( !CS_SUCCESS( rResult ) )  {

        CS_LPRINTF("rCsReadTCP37Time(): Couldn't associate old event number back with TimeLink.") ;
        return rResult ;
    }

    /*
     * Set old read blocking flag back to TimeLink.
     */
    rResult = rCsIoControl( TimeLink ,
                            CSIOCTL_SET(CSIOCTL_BLOCKING) ,
                            bOldTimeLinkBlocking ,
                            0 ) ;

    if ( !CS_SUCCESS( rResult ) )  {

        CS_LPRINTF("rCsReadTCP37Time(): Couldn't set old read blocking flag to TimeLink.") ;
        return rResult ;
    }

    return(rc) ;
}
