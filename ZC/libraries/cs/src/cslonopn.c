#ifdef FILE_PROLOG
**************************************************************************
*- File:  CSLONOPN.C - Common Services low network device open routines.
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved.
*
*-  Description:
*       CSLONOPN.C - Common Services low network device open routines.
*
*+  Contents:
*       INTERNAL    rCsLowNetOpen       - Open a network device.
*       INTERNAL    rCsDecnetOpen       - Open a DECnet network device.
*
*+ Revision History:
**************************************************************************
#endif

#include    "cs.h"                          /* standard CS definitions */
#include    "csintrnl.h"                    /* CS internal definitions */
#include    "csdib.h"                       /* device information block */
#include    <string.h>                      /* string functions */

#ifdef VMS
#include    <descrip.h>                     /* descriptor definitions */
#endif

#if defined(NOS) || defined(VMS)
#define HAVE_DECNET
#endif

struct transportspecificopen {
    char        *sTransport ;               /* transport name */
    RETCODE     (*rTransportOpen)(IO_CONTROL *,
                    OPEN_MODE,UWORD) ;      /* transport open routine */
} ;

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rCsParseNetFile - Parse network file specification string.
**************************************************************************
*
*-  Description:
*       Parses a string in the format:
*
*           transport/device/hostname/objectname/username/password
*
*       and yields a set of pointers to the NUL terminated parsed strings.
*
*-  Return Values:
*       STATUS_SUCCESS,REASON_UNSPECIFIED   - Successful completion
*       STATUS_ERROR,REASON_INSUF_MEMORY    - Memory allocation failure
*
*+  Revision History:
*       3-Oct-1996  S. Freyder      Removed code which converted empty strings
*                                   to a NULL value for their associated pointer.
**************************************************************************
#endif

RETCODE
rCsParseNetFile(
    char                *sFileName,
    CS_NET_FILE_INFO    **ppNetInfo,
    size_t              AddrStrSize
){
/*
 * parses a network file name into a dynamically allocated CS_NET_FILE_INFO
 * structure and returns a pointer to it.  the resulting token pointers will
 * be NULL if the corresponding token was not specified, or was an empty
 * string.  the resulting structure will include storage for and a pointer
 * to an address structure of the requested size.
 */
    CS_NET_FILE_INFO *pNetInfo ;
    char    *p ;
    int     i ;
    int     iFileNameLength ;

/*
 * get enough space for the base structure, a copy of the (null terminated)
 * file name string, and an address structure of the specified size.
 */
    iFileNameLength = strlen(sFileName) ;
    if ((pNetInfo=CS_CALLOC(sizeof *pNetInfo+iFileNameLength)) == NULL)  {
        return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INSUF_MEMORY)) ;
    }
/*
 * that flew, copy the file name.  also if an address structure was
 * requested (size was non-zero) then set the pointer to it.  otherwise leave
 * the pointer alone - it will be NULL.  this is an attempt to force an
 * error (ACCVIO/SIGSEGV, etc) if the requestor tries to access an address
 * structure that was not allocated.
 */
    strcpy(pNetInfo->sFileName,sFileName) ; /* copy the file name string */
    if (AddrStrSize != 0)  {                /* if addr structure requested */
        if (AddrStrSize > sizeof pNetInfo->pucAddr)  {
            free(pNetInfo) ;
            return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INSUF_MEMORY)) ;
        }
        pNetInfo->pvAddr = (void *)pNetInfo->pucAddr ;
    }

    p = pNetInfo->sFileName ;               /* point to it */
    for (i=0 ; i<N_NET_FILE_KEYWORDS ; i++)  {  /* for each keyword */
        pNetInfo->psKeyword[i] = p ;        /* point to start of keyword */
        p = strchr(p,'/') ;                 /* search for next separator */
        if (p != NULL)  {                   /* if there is one */
            *p++ = 0 ;                      /* terminate string there */
        }
        else  {
            p = &pNetInfo->sFileName[iFileNameLength] ;
        }
    }

    *ppNetInfo = pNetInfo ;
    return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED)) ;
}

#ifdef INTERNAL_PROLOG
***************************************************************************
*-  Name:  rCsDecnetOpen - Open a DECnet logical link.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       RETCODE
*       rCsDecnetOpen(
*           IO_CONTROL *pIoControl,         /* IO -> I/O control */
*           OPEN_MODE mode                  /* I  -  mode for open */
*       ) ;
*
*-  Description:
*       Open a DECnet network device.
*
*-  Algorithm:
*       VMS:
*           Parse string supplied in the I/O control to extract device, node,
*               and access control information.
*           CALL ''SYS$ASSIGN'' WITH appropriate connection information, and
*               a pointer to a word which the channel number will be stored.
*           Store the returned channel in the device information block which is
*               contained in the I/O control structure.
*           RETURN(SERVSTAT_TO_RETCODE(status from call to ''SYS$ASSIGN'')).
*       NOS:
*           CALL ''sscanf'' WITH the connection information, control string,
*               pointer to a string to receive the device name, and pointer to
*               a UWORD to receive the index to the start of the node name.
*           CALL wNOSAssignChannel WITH the device name and a pointer to a
*               UWORD into which the channel number will be stored.
*           IF ''wNOSAssignChannel'' failed THEN
*               RETURN(SERVSTAT_TO_RETCODE(status from call to
*                   ''wNosAssignChannel'')).
*           ENDIF.
*           Get an event number, return error indication if none available.
*           Store the event number in the IOPB and set the blocking status
*               to TRUE.
*           CALL ''wNOSQueueIo'' WITH IO_CONNECT, the channel number, the connect
*               string (node/object/user/pass) to initiate the connection.
*           IF the I/O was queued THEN
*               Set status to I/O completion status.
*           ENDIF.
*           Free the event number.
*           IF the connect failed THEN
*               CALL ''wNOSDeassignChannel'' WITH the channel number to deassign
*                   the channel.
*               RETURN SERVSTAT_TO_RETCODE(status from ''wNOSQueueIo'').
*           ENDIF.
*           Zero the event number in the IOPB.
*           Reset non-blocking I/O mode in the IOPB.
*           RETURN RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED).
*
*-  Implicit Inputs:
*       pIoControl->pFileInfo->sFileName        -> remote access information
*              
*-  Implicit Outputs:
*       pIoControl->pvSystemSpecificImpureData->
*           uwChannel                           -  channel assigned to device
*              
*-  Return Values:
*       RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED)   - the specifed
*           network device was opened successfully.
*       RETURN_CODE(CS_STATUS_ERROR, CS_REASON_CONNECTFAIL) - the connection to
*           a network object timed out or failed.
*       RETURN_CODE(CS_STATUS_ERROR, CS_REASON_INVALID_LOGIN)  - the access
*           control information was found to be invalid on the local or
*           remote node.
*       RETURN_CODE(CS_STATUS_ERROR, CS_REASON_UNSPECIFIED) - an unspecified
*           system specific error has occured.
*
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*       NOS, VMS
*-  Notes:
*+  Revision History:
*       07-May-1996 M.Ginsburg, Coleman PTR 006
*           Substituted new code for parsing the transport/device/node/object/
*           user/password string.  The C Runtime Library sscanf() for
*           DEC C V4.1-001 fails for null fields.
*
*       19-Sep-1996 S. Freyder
*           Removed PTR 006 fix mentioned above.  Use new ParseNetFile
*           routine instead.
***************************************************************************
#endif

#if defined(HAVE_DECNET)

RETCODE
rCsDecnetOpen(
    IO_CONTROL *pIoControl,                 /* IO -> I/O control */
    OPEN_MODE mode,                         /* I  -  mode for open */
    UWORD     uwFlags
){
    SERVSTAT    Status ;                    /* system service status */
    DIB         *pDIB ;                     /* -> device information */
    P_IOPB      pIOPB ;                     /* -> I/O parameter block */
    RETCODE     rRetCode ;                  /* return code */
    char        sDevice[DECNET_DEVICE_MAXSIZE+1] ;  /* DECnet device name */

#ifdef NOS
    UCHAR       *sConnectStr ;              /* -> connect string */
    UWORD       uwNodeIndex ;               /* node name index */

    uwFlags++ ;                             /* compiler quiet */
    pDIB = pIoControl->pvSystemSpecificImpureData ; /* device information */
    pIOPB = &(pDIB->IOPB) ;                 /* get -> IOPB */
    sscanf(pIoControl->pFileInfo->sFileName,"%*[^/]/%[^/]/%n",
        sDevice,                            /* resulting device name */
        &uwNodeIndex                        /* index to node name */
    ) ;
    if (!CS_SUCCESS(rRetCode=rCsGetEventNumber(&(pIOPB->uwEventFlag))))  {
        mode++ ;                            /* compiler quiet */
        return(rRetCode) ;                  /* if can't get event number */
    }
    sConnectStr = (UCHAR *) &pIoControl->pFileInfo->sFileName[uwNodeIndex] ;
    Status = wNOSAssignChannel(&(pDIB->uwChannel),sDevice) ;
    if (!NOS_SUCCEEDED(Status))  {          /* if assign failed */
        rCsFreeEventNumber(pIOPB->uwEventFlag) ;    /* free the event */
        return(SERVSTAT_TO_RETCODE(Status)) ;   /* yield failure indication */
    }
    pIOPB->bBlocking = 1 ;                  /* set blocking I/O */
    Status = wNOSQueueIo(
        IO_CONNECT,                         /* function code */
        pDIB->uwChannel,                    /* channel */
        sConnectStr,                        /* buffer */
        strlen((char *)sConnectStr),        /* length */
        pIOPB                               /* IOPB pointer */
    ) ;
    if (NOS_SUCCEEDED(Status))  {           /* if I/O was queued */
        Status = pIOPB->puwIoStatus[IOS_STATUS] ;   /* get I/O status */
    }
    rCsFreeEventNumber(pIOPB->uwEventFlag) ;    /* free the event */
    if (!NOS_SUCCEEDED(Status))  {              /* if connect failed */
        wNOSDeassignChannel(pDIB->uwChannel) ;  /* deassign the channel */
        return(SERVSTAT_TO_RETCODE(Status)) ;   /* yield failure indication */
    }
    pIOPB->uwEventFlag = 0 ;                /* zero event number */
    pIOPB->bBlocking = 0 ;                  /* reset non-blocking I/O */
    return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED)) ;

#endif  /* NOS */

#ifdef VMS
    RETCODE     rc ;
    CS_NET_FILE_INFO *pNetInfo ;
    BOOLEAN     bQuoted ;                   /* flag for quotes */
    struct      dsc$descriptor AccessDesc ; /* access descriptor */
    char        sAccessInformation[DECNET_DEVICE_MAXSIZE +
        DECNET_NODENAME_MAXSIZE + DECNET_OBJECT_MAXSIZE +
        USERNAME_MAXSIZE + PASSWORD_MAXSIZE + 5] ;
#define NIKW(x) pNetInfo->psKeyword[x]
#define SDEVICE     NIKW(NETKEY_DEVICE)
#define SNODENAME   NIKW(NETKEY_NODENAME)
#define SUSERNAME   NIKW(NETKEY_USERNAME)
#define SPASSWORD   NIKW(NETKEY_PASSWORD)
#define SOBJECTNAME NIKW(NETKEY_OBJECT)

    mode++ ;                                        /* compiler quiet */
    pDIB = pIoControl->pvSystemSpecificImpureData ; /* device information */
    pIOPB = &(pDIB->IOPB) ;                 /* get -> IOPB */

    if (!CS_SUCCESS(rc=rCsParseNetFile(pIoControl->pFileInfo->sFileName,
        &pNetInfo,(size_t)0)))  {
        return(rc) ;
    }

    if (SDEVICE[0] != 0)  {                         /* if device specified */
        strcpy(sAccessInformation,SDEVICE) ;        /*  copy device name */
    }
    else {                                          /* otherwise... */
        bQuoted = FALSE ;                           /* no quotes yet */
        strcpy(sAccessInformation,SNODENAME) ;
        if (SUSERNAME[0] != 0)  {                   /* if have username */
            strcat(sAccessInformation, "\"") ;      /* add the first quote */
            bQuoted = TRUE ;                        /* flag first quote */
            strcat(sAccessInformation,SUSERNAME) ;  /* add the username */
        }
        if (SPASSWORD[0] != 0)  {                   /* if have password */
            if (!bQuoted)  {                        /* if no quotes yet */
              strcat(sAccessInformation, "\"") ;    /*  add the first quote */
            }
            else  {                                 /* otherwise... */
              strcat(sAccessInformation, " ") ;     /*  add a space */
            }
            strcat(sAccessInformation,SPASSWORD) ;  /* add the password */
        }
        if (bQuoted)  {                             /* if end quote needed */
            strcat(sAccessInformation, "\"") ;      /*  add the quote */
        }
        strcat(sAccessInformation, "::\"TASK=") ;   /* add task= */
        strcat(sAccessInformation,SOBJECTNAME) ;    /* add object name */
        strcat(sAccessInformation, "\"") ;          /*  add the last quote */
    }
    AccessDesc.dsc$a_pointer = sAccessInformation ;     /* set pointer */
    AccessDesc.dsc$b_dtype = DSC$K_DTYPE_T ;    /* text */
    AccessDesc.dsc$b_class = DSC$K_CLASS_S ;    /* static */
    AccessDesc.dsc$w_length = strlen(AccessDesc.dsc$a_pointer) ;    /* length */

    CS_FREE(pNetInfo) ;                         /* drop parsed name info */
    Status = sys$assign(&AccessDesc, &pDIB->uwChannel, 0, 0) ;
    return(SERVSTAT_TO_RETCODE(Status)) ;   /* return W/status */
#endif  /* VMS */

}

#endif  /* HAVE_DECNET */

#ifdef INTERNAL_PROLOG
***************************************************************************
*-  Name:  rCsLowNetOpen - Open a network device.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       RETCODE
*       rCsLowNetOpen(
*           IO_CONTROL  *pIoControl,        /* IO -> I/O control */
*           OPEN_MODE   mode,               /* I  -  mode for open */
*           UWORD       uwFlags             /* I  -  open flags */
*       ) ;
*
*-  Description:
*       Open a network device based on the transport type which is contained
*       in the I/O control structure.
*
*-  Algorithm:
*       Parse string supplied in the I/O control to extract transport type.
*       CALL the appropriate transport specific open routine WITH a pointer
*           to the I/O control and the requested mode.
*       RETURN ''SERVSTAT_TO_RETCODE(''status from transport specific call'')''.
*
*-  Implicit Inputs:
*       pIoControl->pFileInfo->sFileName        -> remote access information
*              
*-  Implicit Outputs:
*-  Return Values:
*       Any return code from the transport specific open routines.
*       RETURN_CODE(CS_STATUS_ERROR, CS_REASON_UNKOWN_TRANSPORT_TYPE)
*
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*-  Notes:
*+  Revision History:
*       19-Sep-1996     S. Freyder
*           Modify table creation technique based on #defines of the form
*           HAVE_<transportname> (currently DECNET and TCP).  Also
*           conditionalize on certain operating systems - for downward
*           compatibility.
***************************************************************************
#endif

RETCODE
rCsLowNetOpen(
    IO_CONTROL  *pIoControl,                /* IO -> I/O control */
    OPEN_MODE   mode,                       /* I  -  mode for open */
    UWORD       uwFlags                     /* I  -  open flags */
){
    unsigned i ;                            /* loop control */
    char    sTransportType[TRANSPORT_NAME_MAXSIZE+1] ;  /* transport name */
    DIB     *pDIB ;
    extern RETCODE rCsTCPOpen(IO_CONTROL *,OPEN_MODE,UWORD) ;
    static struct transportspecificopen pTransportTable[] = {
#if defined(HAVE_DECNET) || defined(VMS)
        { "DECNET", rCsDecnetOpen },
#endif
#if defined(HAVE_TCP) || defined(CS_UNIX_IO)
        { "TCP", rCsTCPOpen },
        { "UDP", rCsTCPOpen },
#endif
        { "", NULL }                        /* terminator */
    } ;
#define N_TRANSPORTS \
    (((sizeof pTransportTable)/(sizeof pTransportTable[0]))-1)

    pDIB = (DIB *)CS_CALLOC(sizeof (DIB)) ; /* get a DIB */
    if (pDIB == NULL)  {                    /* if we can't get one */
        return(RETURN_CODE(CS_STATUS_ERROR, CS_REASON_INSUF_MEMORY)) ;
    }
    pIoControl->pvSystemSpecificImpureData = pDIB ; /* save DIB pointer */
    pIoControl->SystemSpecificImpureSize = sizeof (DIB) ;
    pDIB->IOPB.bBlocking = FALSE ;          /* default to non-blocking I/O */

    sscanf(pIoControl->pFileInfo->sFileName, "%[^/]/", sTransportType) ;

    for(i=0; i < N_TRANSPORTS; i++)  {      /* for all transport types */
        if (bCsStrMatch(sTransportType, pTransportTable[i].sTransport))  {
            return((*(pTransportTable[i].rTransportOpen))(pIoControl, mode,
                uwFlags)) ;
        }
    }
    return(RETURN_CODE(CS_STATUS_ERROR, CS_REASON_UNKNOWN_TRANSPORT_TYPE)) ;
}
