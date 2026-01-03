#ifdef FILE_PROLOG
**************************************************************************
*- File: cstcp.c - CS Interface to TCP/IP 
**************************************************************************
*  Copyright (c) 1991, 1996 Science Applications International Corporation
*  All rights reserved
*
*-  Description:
*      High level interface between CS Interface and TCP/IP 
*
*-  Contents:
*
**************************************************************************
#endif

#include    "cs.h"
#include    "csintrnl.h"
#include    "csdib.h"
#include    <string.h>
#include    <ctype.h>
#if defined(CS_UNIX_IO) && !defined(WNT)
#include    <unistd.h>
#endif

#define CS_NET_BUF_SIZE 1500

#if defined(__linux__)
#include <netinet/tcp.h>
#include <sys/types.h>
#define SET_SEND_TIMEOUT
#endif

#if defined(WNT)
#include <windows.h>
#include <winsock2.h>
#include <WS2tcpip.h>
#include    <errno.h>
#undef  NetError
#define NetError WSAGetLastError()
#define SockClose(x)  closesocket(x)

#else   /* !WNT */
#define INVALID_SOCKET  (-1)

#if !defined(VMS)

#include    <errno.h>
#define NetError errno
#define SockClose(x)  close(x)

#else   /* VMS */

/*
 * S. Freyder 1-Feb-2000
 *
 * for Alpha DECC these definitions were copied from
 * multinet_root:[multinet.include]errno.h because the original
 * code had "#include errno" which can't be swallowed by the
 * DECC compiler as far as I was able to determine.
 *
 */
#include <errno.h>
int *multinet_get_vmserrno_addr(void);
int *multinet_get_socket_errno_addr(void);
# define vmserrno       (*multinet_get_vmserrno_addr())
# define socket_errno   (*multinet_get_socket_errno_addr())
#define NetError vmserrno
#define SockClose(x)  sys$dassgn(x)

#endif  /* !VMS */
/*
 * TCP/IP sockets include files.
 */

#if defined(VMS)

#include "multinet_root:[multinet.include.sys]types.h"
#include "multinet_root:[multinet.include.netinet]in.h"
#include "multinet_root:[multinet.include.sys]socket.h"
#include "multinet_root:[multinet.include.arpa]inet.h"
#include "multinet_root:[multinet.include]netdb.h"

#else   /* !VMS */

#include <netinet/in.h>
#include <netdb.h>
#include <sys/socket.h>
#if !defined(WNT)
#include <arpa/inet.h>
#endif  /* !defined(__QNX4__) */

#endif

#endif  /* VMS */

#define CompId CS

extern CS_CVT *pCsCvt ;

RETCODE
rCsTCPMapHostError(
    int     Error
){
/*
 * this routine maps the values of Error, and h_errno to the appropriate
 * RETCODE value.  it is very important to distinguish between errors which
 * are transcient, and those which are not.
 */
    fprintf(stderr,"gethostbyname errno = %d, h_errno = %d\n",Error,
        h_errno) ;
    return(SERVSTAT_TO_RETCODE(Error)) ;
}

#if defined(CS_UNIX_IO)

void
vCsUnixNonBlockingTCPOpenDone(
    IO_CONTROL  *pIoControl,
    RETCODE     rc
){
/*
 * called when we're all done doing a non-blocking TCP open.  get rid of
 * the NetInfo and set the desired event.
 */
    P_IOPB pIOPB = &_IOPB(pIoControl) ;
    CS_NET_FILE_INFO *pNetInfo ;

    if (pIoControl->pvProcessSpecificImpureData != NULL)  {
        pNetInfo = pIoControl->pvProcessSpecificImpureData ;
        if (pNetInfo->Socket != INVALID_SOCKET)  {
#ifdef UNIX_DEBUG
            fprintf(stderr,"Closing socket %d\n",pNetInfo->Socket) ;
#endif
            SockClose(pNetInfo->Socket) ;
        }
#if !defined(__linux__)
        CS_FREE(pIoControl->pvProcessSpecificImpureData) ;
        pIoControl->pvProcessSpecificImpureData = NULL ;
        pIoControl->ProcessSpecificImpureSize = 0 ; /* safety */
#endif
    }
    pIOPB->rIoStatus = rc ;
    rCsSetEvent(pIOPB->uwEventFlag) ;
}

#endif

static RETCODE
rCsBlockingTCPOpen(
    IO_CONTROL *pIoControl                          /* IO -> I/O control */
){
    int         Socket ;
    int         AccSocket ;
    struct      hostent *pHostEnt ;
    struct      sockaddr_in SockAddr ;
    struct      sockaddr ConAddr ;
    socklen_t   iAddrLen ;
    int         Error ;
    char        *s ;
    struct  {
        unsigned char vn ;
        unsigned char fc ;
        unsigned short port ;
        unsigned long addr ;
        char username ;
    } SocksConnect = { 4, 1, 0, 0, 0 } ;
    struct  {
        unsigned char vn ;
        unsigned char cd ;
        unsigned short port ;
        unsigned long addr ;
    } SocksReply ;
    DIB *pDIB = pIoControl->pvSystemSpecificImpureData ;

    CS_NET_FILE_INFO *pNetInfo = pIoControl->pvProcessSpecificImpureData ;

    Socket = pNetInfo->Socket ;                     /* get socket */
    pDIB->pvParam = NULL ;                          /* no recvfrom */
    memset((void *)&SockAddr,0,sizeof SockAddr) ;   /* zero sockaddr */
    /*
     * if no colon, it's just a port number.  otherwise it's ip:port
     */
    if (pNetInfo->psKeyword[NETKEY_PORT][0] != 0)  {    /* specified a port */
        SockAddr.sin_family = AF_INET ;
        s = strchr(pNetInfo->psKeyword[NETKEY_PORT],':') ;
        if (s == NULL)  {
            SockAddr.sin_port = htons((u_short)atoi(pNetInfo->psKeyword[NETKEY_PORT])) ;
        }
        else  {
            *s++ = 0 ;
            SockAddr.sin_port = htons((u_short)atoi(s)) ;
            if (isdigit(pNetInfo->psKeyword[NETKEY_PORT][0]))  {
                SockAddr.sin_addr.s_addr =
                    inet_addr(pNetInfo->psKeyword[NETKEY_PORT]) ;
            }
            else  {                         /* by name */
                pHostEnt = gethostbyname(pNetInfo->psKeyword[NETKEY_PORT]) ;
                if (pHostEnt == NULL)  {    /* hostname lookup error */
                    Error = NetError ;
                    return(rCsTCPMapHostError(Error)) ;
                }
                SockAddr.sin_addr =
                    *((struct in_addr *)pHostEnt->h_addr_list[0]) ;
            }
            *--s = ':' ;                            /* restore original */
        }
    }
    else  {                             /* port not specified - bad news */
        return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INSUF_ARG)) ;
    }
    if (pNetInfo->psKeyword[NETKEY_HOSTNAME][0] != 0)  {    /* if host specified */
        s = pNetInfo->psKeyword[NETKEY_HOSTNAME] ;
        if (*s == '+')  {               /* enable broadcast emulation */
            s++ ;
#if defined(__linux__)
            pIoControl->Flags.bBroadEmu = TRUE ;
#endif
        }
        if (isdigit(s[0]))  {
            SockAddr.sin_addr.s_addr = inet_addr(s) ;
        }
        else  {                         /* by name */
            pHostEnt = gethostbyname(s) ;
            if (pHostEnt == NULL)  {    /* hostname lookup error */
                Error = NetError ;
                return(rCsTCPMapHostError(Error)) ;
            }
            SockAddr.sin_addr =
                *((struct in_addr *)pHostEnt->h_addr_list[0]) ;
        }
        if ((s=getenv("socks")) != NULL)  {
            SocksConnect.port = SockAddr.sin_port ;
            SocksConnect.addr = SockAddr.sin_addr.s_addr ;
            SockAddr.sin_port = htons(1080) ;
            SockAddr.sin_addr.s_addr = inet_addr(s) ;
        }
        else if (pNetInfo->psKeyword[NETKEY_DEVICE])  {
            struct sockaddr_in BindAddr ;
            memset(&BindAddr,0,sizeof BindAddr) ;
            { char *str = strchr(pNetInfo->psKeyword[NETKEY_DEVICE],':') ;
            if (str != NULL)  {
                *str++ = 0 ;
                BindAddr.sin_addr.s_addr =
                    inet_addr(pNetInfo->psKeyword[NETKEY_DEVICE]) ;
            }
            BindAddr.sin_family = AF_INET ;
            BindAddr.sin_port = htons((u_short)atoi(
                (str != NULL ? str : pNetInfo->psKeyword[NETKEY_DEVICE]))) ;
            if (str != NULL)  {
                *--str = ':' ;        /* restore original */
            }
            }
            while (bind(Socket,(struct sockaddr *)&BindAddr,
                sizeof BindAddr) != 0)  {
                if (NetError == EINTR)  {
                    continue ;
                }
                Error = NetError ;
                CS_CLPRINTF("bind failed\n") ;
#if defined(VMS)
                switch (socket_errno)  {
                    case EADDRINUSE:  {
                        return(RETURN_CODE(CS_STATUS_ERROR,
                            CS_REASON_CONNECTFAIL)) ;
                    }
                }
#endif
                return(SERVSTAT_TO_RETCODE(Error)) ;
            }
        }
        if (pIoControl->Flags.bIsUDP &&
            (SockAddr.sin_addr.s_addr == INADDR_BROADCAST))  {

            int bBroad = TRUE ;
            if (setsockopt(Socket,SOL_SOCKET,SO_BROADCAST,
                (char *)&bBroad,sizeof bBroad) != 0)  {
                CS_LPRINTF("Error setting SO_BROADCAST\n") ;
                return(SERVSTAT_TO_RETCODE(NetError)) ;
            }
#if defined(__linux__)
            *((struct sockaddr_in *)(pNetInfo->pvAddr)) = SockAddr ;
#endif
        }
        while (connect(Socket,(struct sockaddr *)&SockAddr,
            sizeof SockAddr) != 0)  {
            if (NetError == EINTR)  {
                CS_CLPRINTF("Interrupted connect() - retrying...\n") ;
                continue ;
            }
#if defined(VMS)
            {
                char sTempString[256];
                sprintf(sTempString,"TCP/IP Connect to Socket %s failed",
                        pNetInfo->psKeyword[NETKEY_PORT] );
                socket_perror(sTempString);
            }
#endif
            Error = NetError ;
            return(SERVSTAT_TO_RETCODE(Error)) ;
        }
        if (s != NULL)  {       /* if Socks connection */
            int     n ;
            send(Socket,(void *)&SocksConnect,sizeof SocksConnect,0) ;
            n = recv(Socket,(void *)&SocksReply,sizeof SocksReply,0) ;
            if (n == sizeof SocksReply && SocksReply.cd == 90)  {
                CS_LPRINTF("Socks connect successful.\n") ;
            }
            else  {
                CS_LPRINTF("Socks reply len %d, status %d\n",n,
                    SocksReply.cd) ;
            }
        }
    }
    else  {                         /* we're doing a listen */
        { int on = 1 ;
        if ((setsockopt(Socket, SOL_SOCKET, SO_REUSEADDR,
                (char *) &on, sizeof on)) != 0)  {
            return(SERVSTAT_TO_RETCODE(NetError)) ;
        }
        }
        while (bind(Socket,(struct sockaddr *)&SockAddr,
            sizeof SockAddr) != 0)  {
            if (NetError == EINTR)  {
                continue ;
            }
            Error = NetError ;
            CS_CLPRINTF("bind failed\n") ;
#if defined(VMS)
            switch (socket_errno)  {
                case EADDRINUSE:  {
                    return(RETURN_CODE(CS_STATUS_ERROR,
                        CS_REASON_CONNECTFAIL)) ;
                }
            }
#endif
            return(SERVSTAT_TO_RETCODE(Error)) ;
        }
        if (!pIoControl->Flags.bIsUDP)  {
            while (listen(Socket,1) != 0)  {
                if (NetError == EINTR)  {
                    continue ;
                }
                Error = NetError ;
                return(SERVSTAT_TO_RETCODE(Error)) ;
            }
            iAddrLen = sizeof ConAddr ;
            while ((AccSocket = accept(Socket,
                (struct sockaddr *)&ConAddr,&iAddrLen)) == INVALID_SOCKET)  {
                if (NetError == EINTR)  {
                    continue ;
                }
                Error = NetError ;
                return(SERVSTAT_TO_RETCODE(Error)) ;
            }
            SockClose(Socket) ;         /* close listening socket */
            Socket = AccSocket ;        /* set up for common code below */
            pNetInfo->Socket = AccSocket ;  /* substitute accepting socket */
        }
        else  {
            pDIB->pvParam = calloc(1,sizeof SockAddr) ;
            if (pDIB->pvParam == NULL)  {
                return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INSUF_MEMORY)) ;
            }
        }
    }
/*
 * if we got this far, then we've got a valid socket in hand, and we need to
 * complete the open processing.
 */
#if defined(CS_UNIX_IO)
    return(rCsUnixOpenSocket(pIoControl,Socket,pNetInfo->uwFlags)) ;
#endif

#if defined(VMS)
    {
        DIB *pDIB = pIoControl->pvSystemSpecificImpureData ;

        pNetInfo->Socket = INVALID_SOCKET ;     /* pass ownership of socket */
                                                /* to the DIB */
        pDIB->uwChannel = (UWORD)Socket ;       /* set channel number */
        pIoControl->Flags.bIsSocket = TRUE ;    /* flag this is a socket */
        return(rCsVMSOpenSocket(pIoControl,pNetInfo->uwFlags)) ;
    }
#endif  /* VMS */
}

static void
vTcpOpenFreeIoc(
    IO_CONTROL  *pIoControl
){
/*
 * this is an IOC free routine that is called if an open failure occurrs during
 * the early part of the TCP open - while we are in this module.  once control
 * transitions out of this module, this routine is no longer called.  the sole
 * purpose is to ensure that the socket is closed.
 */
    CS_NET_FILE_INFO *pNetInfo = pIoControl->pvProcessSpecificImpureData ;
    DIB *pDIB = pIoControl->pvSystemSpecificImpureData ;
    IOPB *pIOPB = &_IOPB(pIoControl) ;

    if (pIOPB->Flags.bFreeEventOnClose)  {  /* if should free the event */
        rCsFreeEventNumber(pIOPB->uwEventFlag) ;    /* do so */
    }
    if (pNetInfo != NULL)  {
        if (pNetInfo->Socket != INVALID_SOCKET)  {
            SockClose(pNetInfo->Socket) ;
        }
    }
    if (pDIB != NULL)  {
        if (pDIB->pvParam != NULL)  {
            free(pDIB->pvParam) ;
            pDIB->pvParam = NULL ;
        }
    }
}

static int
iGetSocket(
    int Af,
    int Type,
    int Proto
){
#if defined(WNT)
    int Socket ;

    do  {
        Socket = socket(Af,Type,Proto) ;
        if (Socket == INVALID_SOCKET)  {
            break ;
        }
    } while (bNtIsActiveSocket(Socket)) ;
    return(Socket) ;
#else
    return(socket(Af,Type,Proto)) ;
#endif
}

#if defined(SET_SEND_TIMEOUT)

void
vSetSendTimeout(
    int Socket
){
    struct timeval Timeout ;

    Timeout.tv_sec = 5 ;
    Timeout.tv_usec = 0 ;

    if (setsockopt(Socket,SOL_SOCKET,SO_SNDTIMEO,
        (void *)&Timeout,sizeof Timeout) != 0)  {
        CS_LPRINTF("SO_SNDTIMEO error %lu\n",(long)errno) ;
    }
}

#endif


RETCODE
rCsTCPOpen(
    IO_CONTROL *pIoControl,                 /* IO -> I/O control */
    OPEN_MODE mode,                         /* I  -  mode for open */
    UWORD   uwFlags
){
/*
 * this is the primary open routine for TCP/IP network files.  it is called
 * when rCsLowNetOpen detects the TCP transport type.  the file name string
 * has the format:
 *
 *      transport/device/host/port/username/password
 *
 * depending on the implementation, the transport, device, username, and
 * password fields may not be implemented.  however, host and port MUST be
 * implemented as follows:
 *
 * if host is empty, do a bind, listen, accept sequence.  this is the
 * canonical name string format used by a server wishing to wait for a
 * connection on a particular port.  if host is non-empty, it indicates that
 * an active connection request is desired.  in this case port is the target
 * port on the specified host to which the connection will be attempted.
 */
    RETCODE rc ;
    CS_NET_FILE_INFO *pNetInfo ;
    int     Socket ;
#if defined(WNT)
    WORD        wVer ;
    WSADATA     wsaData ;
#endif
    struct sockaddr_in *pSockAddr ;

#if defined(WNT)
    if (!pCsCvt->csflags1.bSockInitDone)  { // if sockets not init'ed
        wVer = MAKEWORD(1,1) ;              // request WinSock version 1.1
        if (WSAStartup(wVer,&wsaData) != 0)  {  // if startup failed
            CS_CLPRINTF("WSAStartup failed status %lu\n",GetLastError()) ;
            return(SERVSTAT_TO_RETCODE(NetError)) ; // bail w/error
        }
        pCsCvt->csflags1.bSockInitDone = TRUE ; // remember init'ed
    }
#endif  /* defined(WNT) */

    if (!CS_SUCCESS(rc=rCsParseNetFile(pIoControl->pFileInfo->sFileName,
        &pNetInfo,sizeof (struct sockaddr_in))))  {
        return(rc) ;
    }

    ((DIB *)pIoControl->pvSystemSpecificImpureData)->IOPB.ReadBuf.uwAllocated =
        CS_NET_BUF_SIZE ;     /* set buffer size we'll want */
/*
 * record the address of the NetInfo structure in the process specific impure
 * data pointer in the I/O control block.  we don't set the associated size
 * member (it will be zero) which inhibits DupCsFile from cloning the
 * NetInfo structure if this file is ever duplicated.  however, the I/O
 * control freeing routines look only at the pointer to determine whether to
 * do a CS_FREE.  this means that we'll end up with a NetInfo structure that
 * doesn't get cloned by a DupCsFile, and does get free'd if the open fails,
 * or when the file is otherwise closed.  that's why the remainder of this
 * routine does not pay any attention to pNetInfo in the case of a non
 * CS_SUCCESS return.  note also that in some cases, the structure will have
 * been freed before the open routines return.
 */
    pIoControl->pvProcessSpecificImpureData = pNetInfo ;
    pNetInfo->Socket = INVALID_SOCKET  ;    /* no socket yet */
/*
 * make sure the port was specified - no point in continuing if not.
 */
    if (pNetInfo->psKeyword[NETKEY_PORT][0] == 0)  {    /* no port! */
        return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INSUF_ARG)) ;
    }
    pNetInfo->Mode = mode ;
    pSockAddr = pNetInfo->pvAddr ;          /* get sockaddr pointer */
    pSockAddr->sin_family = AF_INET ;
    pSockAddr->sin_port = htons((u_short)atoi(
        pNetInfo->psKeyword[NETKEY_PORT])) ;
    if (pNetInfo->psKeyword[NETKEY_TRANSPORT][0] == 'u' ||
        pNetInfo->psKeyword[NETKEY_TRANSPORT][0] == 'U')  {

        pIoControl->Flags.bIsUDP = TRUE ;
        uwFlags &= ~(CSIO_PACKET) ;         /* kill packet mode for UDP - implied */
        /*
         * set immediate mode because this is a datagram socket and stream
         * mode makes no sense.
         */
        rCsIoControl(pIoControl->FileNo,CSIOCTL_SET(CSIOCTL_IMMEDIATE),1,0) ;
        Socket = iGetSocket(AF_INET,SOCK_DGRAM,IPPROTO_UDP) ;
    }
    else  {
        pIoControl->Flags.bIsUDP = FALSE ;
        Socket = iGetSocket(AF_INET,SOCK_STREAM,IPPROTO_TCP) ;
    }
    /*
     * at this point, we've either got a TCP or a UDP socket in hand, OR we failed
     * to get a socket.  weed out the latter case right away.
     */
    if (Socket == INVALID_SOCKET)  {        /* can't get a socket ! */
        return(SERVSTAT_TO_RETCODE(NetError)) ;
    }

#if defined(ARCS_POSIX_1)
    vCsSetFileInheritance(Socket,FALSE) ;
#endif

#if defined(SET_SEND_TIMEOUT)
    vSetSendTimeout(Socket) ;
#endif

/*
 * store the socket, and set the IOC free routine to make sure the socket is
 * freed if we fail before we finish the listen/connect sequence.
 */
    pNetInfo->Socket = Socket ;
    pNetInfo->Mode = mode ;
    if ((uwFlags & (CSIO_RAW|CSIO_PACKET)) == 0)  {
        uwFlags |= CSIO_RAW ;
    }
    pNetInfo->uwFlags = uwFlags ;
    pIoControl->vFreeIoc = vTcpOpenFreeIoc ;    /* set IOC free routine */

#if defined(SOL_TCP) && defined(TCP_NODELAY)

    if (!pIoControl->Flags.bIsUDP)  {           /* TCP sockets only */
        if ((uwFlags & CSIO_PACKET) == 0)  {    /* not in packet mode */
            int on = 1 ;
            if ((setsockopt(Socket, SOL_TCP, TCP_NODELAY,
                    (char *) &on, sizeof on)) != 0)  {
                return(SERVSTAT_TO_RETCODE(NetError)) ;
            }
        }
    }

#endif

    /*
     * check for asynchronous open.  handle UDP sockets here.
     */
    if ((uwFlags & CSIO_ASYOPEN) != 0)  {

#if defined(__QNX4__) || defined(__linux__) || defined(WNT)

        if (pIoControl->Flags.bIsUDP)  {
            if (!CS_SUCCESS(rc=rCsGetEventNumber(
                &_IOPB(pIoControl).uwEventFlag)))  {
                return(rc) ;                        /* no event - we lose */
            }
            _IOPB(pIoControl).Flags.bFreeEventOnClose = TRUE ;
            if (CS_SUCCESS(rc=rCsBlockingTCPOpen(pIoControl)))  {
                pNetInfo->Socket = INVALID_SOCKET ;
            }
            vCsUnixNonBlockingTCPOpenDone(pIoControl,rc) ;
        }
        else  {
            rc = rCsNonBlockingTCPOpen(pIoControl) ;
        }
#else

        rc = RETURN_CODE(CS_STATUS_ERROR,CS_REASON_UNSUPPORTED_CONFIG) ;
#endif

    }
    else  {
        rc = rCsBlockingTCPOpen(pIoControl) ;
    }
    return(rc) ;
}

void
vCsTCPGetSourceAddress(
    IO_CONTROL *pIoControl,
    void *pvSource
){
    char *sSource = pvSource ;
    struct sockaddr_in *pSockAddr ;
    DIB *pDIB ;
    socklen_t iAddrLen = sizeof *pSockAddr ;

    sSource[0] = 0 ;
    pDIB = pIoControl->pvSystemSpecificImpureData ;
    pSockAddr = pDIB->pvParam ;
    if (pSockAddr != NULL)  {
        getpeername(
#if !defined(WNT)
        pIoControl->Fd,
#else
        (int)pIoControl->hRead,
#endif
        (void *)pSockAddr,&iAddrLen) ;
        sprintf(sSource,"%s//%s/%u",
            (pIoControl->Flags.bIsUDP ? "udp" : "tcp"),
            inet_ntoa(pSockAddr->sin_addr),
            ntohs(pSockAddr->sin_port)) ;
    }
}



#if defined(__linux__)

#define CS_DATADUMP_DO  (CompIdTable[CompId].uDbugDump)
#define CS_DLPRINTF if  (CS_DATADUMP_DO)  vCsLogPrintF

static int
iDoBroadcast(
    int Socket,
    u_short sin_port,
    void *pvData,
    size_t Length
){
    FILE *fp = fopen("/proc/net/udp","r") ;

    if (fp != NULL)  {
        char buf[256] ;
        struct sockaddr_in Addr ;

        Addr.sin_family = AF_INET ;

        while (fgets(buf,sizeof buf-1,fp) != NULL)  {
            unsigned long addr ;
            unsigned sidx ;
            unsigned port ;
            if (sscanf(buf," %x: %lx:%x",&sidx,&addr,&port) == 3)  {
                Addr.sin_addr.s_addr = addr ;
                Addr.sin_port = htons(port) ;
                if (addr != 0 && Addr.sin_port == sin_port)  {
                    CS_DLPRINTF("%08lX:%u\n",addr,port) ;
                    while (sendto(Socket,pvData,Length,0,
                        (struct sockaddr *)&Addr,sizeof Addr) <= 0)  {
                        if (errno != EINTR)  {
                            perror("sendto") ;
                            break ;
                        }
                    }
                }
            }
        }
        fclose(fp) ;
    }
    return(0) ;
}

void
vCsLinuxCheckBroadcast(
    IO_CONTROL *pIOCTL,
    void *pvBuffer,
    size_t NumItemsToWrite
){
    CS_NET_FILE_INFO *pNetInfo = pIOCTL->pvProcessSpecificImpureData ;
    struct sockaddr_in *pSockAddr = pNetInfo->pvAddr ;

    CS_DLPRINTF("udp %p %08lX:%u\n",pSockAddr,pSockAddr->sin_addr.s_addr,
        ntohs(pSockAddr->sin_port)) ;
    if (pSockAddr->sin_addr.s_addr == INADDR_BROADCAST)  {
        iDoBroadcast(pIOCTL->Fd,pSockAddr->sin_port,
            pvBuffer,NumItemsToWrite) ;
    }
}

#endif

