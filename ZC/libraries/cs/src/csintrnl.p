#ifdef FILE_PROLOG
**************************************************************************
*-  File:csintrnl.p - ARCS CS Internal Prototyping
**************************************************************************
*   Copyright (c) 1994,1996 Science Applications International Corporation
*   All rights reserved.
*
*-  Description:
*       This file contains the internal prototyping for the ARCS Common 
*       Services.  It shall be included as part of Common Services and 
*       available to all components of the system.  
*
*+  Revision History:
*       Feb-1996 J. Jerpseth -- Update for Alpha Based Products
**************************************************************************
#endif

    /*  CSVMSPKT.C */
RETCODE rCsVMSOpenSocket(IO_CONTROL  *pIoControl,UWORD uwFlags) ;

    /* CSFICTL.C */
RETCODE rCsFileIndependentControl ( IO_CONTROL *pIOCTL, UWORD uwFunctionCode, 
    ULONGWORD lArgValue , void *pvArg );

    /* CSGTEXT.C */
void vCsTextSort ( void );

    /* CSINIT.C */
RETCODE rOpenMsgHandler ( void );

    /* CSIOMISC.C */
IO_CONTROL *CsIoGetIOC ( CS_FILE filenum );
RETCODE rCsFileTableAlloc ( INT16 wCount );

    /* CSIOOPEN.C */
IO_CONTROL *CsAllocIoControl ( void );
CS_FILE CsGetArcsNum ( IO_CONTROL *pIoControl );
INT16 wCsGetFileType (char *) ;
RETCODE rCsIOFailure (IO_CONTROL *pIoControl,OPEN_MODE OpenMode,UWORD uwFlags);

    /* CSLODCLO.C */
RETCODE rCsLowDeviceClose ( IO_CONTROL *pIOCTL );

    /* CSLODCTL.C */
RETCODE rCsLowDeviceControl ( IO_CONTROL *pIOCTL , UWORD uwFunctionCode , 
    ULONGWORD lArgValue , void *pvArg );

    /* CSLODOPN.C */
RETCODE rCsLowDeviceOpen ( IO_CONTROL *pIoControl, OPEN_MODE mode, 
    UWORD uwFlags );

    /* CSLODREA.C */
RETCODE rCsReturnIoStatus(IO_CONTROL *pIoControl,SERVSTAT Status, 
    size_t *pNumItemsTransferred) ;
RETCODE rCsLowDeviceRead ( void *pvBuffer , size_t ItemSize , 
    size_t NumItemsToRead , size_t *pNumItemsRead, IO_CONTROL *pIOCTL );

    /* CSLODWRI.C */
RETCODE rCsLowDeviceWrite ( void *pvBuffer, size_t ItemSize, 
    size_t NumItemsToWrite , size_t *pNumItemsWritten, IO_CONTROL *pIOCTL );

#if defined(AMQ_SUPPORT)

/* CSLOAMQ.C */

RETCODE rCsLowAMQClose ( IO_CONTROL *pIOCTL );

RETCODE rCsLowAMQControl ( IO_CONTROL *pIOCTL , UWORD uwFunctionCode , 
    ULONGWORD lArgValue , void *pvArg );

RETCODE rCsLowAMQOpen ( IO_CONTROL *pIoControl, OPEN_MODE mode, 
    UWORD uwFlags );

RETCODE rCsLowAMQRead ( void *pvBuffer , size_t ItemSize , 
    size_t NumItemsToRead , size_t *pNumItemsRead, IO_CONTROL *pIOCTL );

RETCODE rCsLowAMQWrite ( void *pvBuffer, size_t ItemSize, 
    size_t NumItemsToWrite , size_t *pNumItemsWritten, IO_CONTROL *pIOCTL );

#endif  /* AMQ_SUPPORT */


    /* CSLOFCLO.C */
RETCODE rCsLowFileClose ( IO_CONTROL *pIoControl );

    /* CSLOFCTL.C */
RETCODE rCsLowFileControl ( IO_CONTROL *pIoControl , UWORD uwFunctionCode , 
    ULONGWORD ulOffset , void *pvOrigin );

    /* CSLOFOPN.C */
void vCsSetFileInheritance(
    int fd,
    BOOLEAN bInherit
) ;

RETCODE rCsLowFileOpen ( IO_CONTROL *pIoControl , OPEN_MODE OpenMode , 
    UWORD uwFlags );

    /* CSLOFREA.C */
RETCODE rCsLowFileRead ( P_VOID pvBuffer , size_t size , size_t icount , 
    size_t *ocount , IO_CONTROL *pIoControl );

    /* CSLOFWRI.C */
RETCODE rCsLowFileWrite ( P_VOID pvBuffer , size_t size , size_t icount , 
    size_t *ocount , IO_CONTROL *pIoControl );

    /* CSLOMCLO.C */
RETCODE rCsLowMHClose ( IO_CONTROL *pIoControl );

    /* CSLOMCTL.C */
RETCODE rCsLowMHControl ( IO_CONTROL *pIoControl , UWORD uwFunctionCode , 
    ULONGWORD ulArg , void *pvArg );

    /* CSLOMOPN.C */
RETCODE rCsLowMHOpen ( IO_CONTROL *pIoControl , OPEN_MODE OpenMode , 
    UWORD uwFlags );

    /* CSLOMREA.C */
RETCODE rCsLowMHRead ( P_VOID pvBuffer , size_t size , size_t icount , 
    size_t *ocount , IO_CONTROL *pIoControl );

    /* CSLOMWRI.C */
RETCODE rCsLowMHWrite ( P_VOID pvBuffer , size_t size , size_t icount , 
    size_t *ocount , IO_CONTROL *pIoControl );

    /* CSLONCLO.C */
RETCODE rCsLowNetClose ( IO_CONTROL *pIoControl );

    /* CSLONOPN.C */
RETCODE rCsDecnetOpen ( IO_CONTROL *pIoControl , OPEN_MODE mode , UWORD);
RETCODE rCsLowNetOpen ( IO_CONTROL *pIoControl , OPEN_MODE mode , 
    UWORD uwFlags );

    /* CSLONREA.C */
RETCODE rCsLowNetRead ( void *pvBuffer , size_t ItemSize , 
    size_t NumItemsToRead , size_t *pNumItemsRead , IO_CONTROL *pIoControl );

    /* CSLONWRI.C */
RETCODE rCsLowNetWrite ( void *pvBuffer, size_t ItemSize, 
    size_t NumItemsToWrite, size_t *pNumItemsWritten, IO_CONTROL *pIoControl );

    /* CSLOWDIR.C */
RETCODE rCsLowDirOpen ( IO_CONTROL *pIoControl , OPEN_MODE OpenMode , 
    UWORD uwFlags );
RETCODE rCsLowDirClose ( IO_CONTROL *pIoControl );
RETCODE rCsLowDirRead ( P_VOID pvBuffer , size_t size , size_t icount , 
    size_t *ocount , IO_CONTROL *pIoControl );

    /* CSMSGPUT.C */
void vCsMsgSend ( ARCS_MSG *pArcsMsg , CHAR *sMessage );
CHAR *sCsMsgIdBuild(ARCS_MSG *, CHAR *) ;

    /* CSOPWCF.C */
RETCODE rCsIoOpenWConfigLookup ( CS_FILE *pIOChanDevice, 
    const char *sDevicePath , const char *sKeyword , const INT16 wTokenIndex , 
    const UWORD uwConnectRetryMax , const UWORD uwConnectRetrySleepSec );

    /* CSPROCFG.C */
RETCODE rCsProcessConfig ( void );

    /* CSTASKID.C */
void vCsTaskId ( void );

    /* CSTSINIT.C */
#if defined(SYSCLOCK_TZSET)
BOOLEAN bCsSysClockTzSetCheck ( void );
#endif

    /* CSMTABLE.C */
ARCS_MSG *pCsMsgFindMsg ( INT16 wMsgId );
void vCsMsgSortMsg ( void );

    /* CSIOCLOS.C */
void vCsFreeIoControl(IO_CONTROL *pIoControl) ;

    /* CSDEBUG.C */
void vCsQuickSend( ARCS_MSG *pArcsMsg, CHAR *sMessage );
void vCsAlterDebugStates(char *pcDebugBuffer) ;

RETCODE rCsDoWaitX(UWORD,__CS_EVENT_T *) ;

#if defined(CS_UNIX_IO)

    /* CSUNIXIO.C */
void vCsUnixFreeIoc(IO_CONTROL *pIoControl) ;
SERVSTAT CsUnixQueueIo(int iHandlerType, IO_CONTROL *pIoControl,
    void *pvBuffer, UWORD uwLen) ;
void vCsUnixWaitEvents(__CS_EVENT_T *EventMask) ;
RETCODE rCsUnixInit(void) ;
RETCODE rCsUnixCancelIo(IO_CONTROL *) ;

RETCODE rCsUnixSetTimer(UWORD,ULONGWORD,ULONGWORD) ;
RETCODE
rCsUnixSetHighResTimer(
    UWORD       uwEvent,                        /* I  - event  */
    CS_HIGHRES_TIME_T *pTime,                   /* I -> time information */
    ULONGWORD   ulTimerId,                      /* I  - timer ID */
    int         iFlags
) ;
RETCODE rCsUnixCancelTimer(ULONGWORD) ;
RETCODE rCsUnixDuplicateFile(IO_CONTROL *) ;
RETCODE rCsUnixOpenDevice(IO_CONTROL *) ;
RETCODE rCsUnixOpenSocket(IO_CONTROL *,int,UWORD) ;
RETCODE rCsUnixCloseFile(IO_CONTROL *) ;


#if defined(__QNX__)

RETCODE rCsQnxCreateEvent(CSU_EVENT_MSG *,pid_t *) ;
BOOLEAN bCsQnxCreateEvent(CSU_EVENT_MSG *,pid_t *) ;
RETCODE rCsQnxDeleteEvent(pid_t *) ;
int iCsQnxRegisterHandler(void (*vHandler)(pid_t *,CSU_EVENT_MSG *)) ;

#endif

#if !defined(__QNX__) && !defined(WNT)
void vCsUnixSetSignals(BOOLEAN) ;
void vCsUnixQueueWaitAction(CS_ACTION *,void (*)(void *),void *) ;
#endif

#endif /* CS_UNIX_IO */

#if defined(TS_SM_LOCK)

RETCODE rCsTsSharedMemoryLockOpen(void) ;
RETCODE rCsLockTsSharedMemory(int iLockMode) ;
RETCODE rCsUnlockTsSharedMemory(void) ;

#endif  /* TS_SM_LOCK */

RETCODE rCsParseNetFile(char *sFileName,CS_NET_FILE_INFO **ppNetInfo,
    size_t AddrStrSize) ;
RETCODE rCsNonBlockingTCPOpen(IO_CONTROL *pIoControl) ;
void vCsNonBlockingTCPOpenDone(IO_CONTROL *pIoControl,RETCODE rc) ;
RETCODE rCsTCPMapHostError(int Error) ;

/* CSLOPOPN.C */
RETCODE rCsLowPipeOpen ( IO_CONTROL *pIoControl , OPEN_MODE OpenMode , 
    UWORD uwFlags );

#if defined(WNT)
RETCODE
rCsNtOpenHandle(
    IO_CONTROL  *pIoControl,
    HANDLE  hDevice
) ;

BOOLEAN
bNtIsActiveSocket(
    int iSocket
) ;
#endif

#if defined(CS_UNIX_IO)
RETCODE rCsUnixOpenHandle(IO_CONTROL *pIoControl,int Fd) ;
#endif

RETCODE rMhTfmMain(void) ;
RETCODE rMhInit(void) ;

void vCsTCPGetSourceAddress(IO_CONTROL *,void *) ;

RETCODE rCsErrnoToRetCode(SERVSTAT) ;
