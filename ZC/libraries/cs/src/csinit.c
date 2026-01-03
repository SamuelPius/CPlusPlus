#ifdef FILE_PROLOG
**************************************************************************
*- File: csinit.c - Common services initialization
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved
*
*-  Description:
*       This file contain the ARCS initialization function and its
*       supporting functions.
*
*-  Contents:
*       EXTFUNC rCsInit         - ARCS initialization
*       PRIVATE rOpenStdOut     - Open "stdout"
*       PRIVATE rOpenLogFile    - Open the ARCS log
*   
**************************************************************************
#endif

#define CS_INIT
#include "cs.h"
#include "csintrnl.h"                   /* common services internal hdr */
#include "mhintrnl.h"                   /* message handler internal hdr */

#if defined(__QNX4__)
#include <sys/stat.h>
#endif

CS_CVT *pCsCvt = NULL ;                 /* cs communications vector     */
/*
 * generate the component ID table from CSCOMPID.H.
 */

#define CS_GEN_COMPID_TABLE
#include    "cscompid.h"
#undef  CS_GEN_COMPID_TABLE

#ifdef VMS
void vCsInitDebugControl(void) ;        /* debug control initializer */
#endif

/*************************************************************************
 * Low level "FILE" IO functions
 *************************************************************************
 */
IO_FUNCTIONS IoFileFunctions = {
    rCsLowFileOpen,
    rCsLowFileRead,
    rCsLowFileWrite,
    rCsLowFileControl,
    rCsLowFileClose
} ;

/*************************************************************************
 * Low level Message Handler IO functions
 *************************************************************************
 */
IO_FUNCTIONS IoMhFunctions = {
    rCsLowMHOpen, rCsLowMHRead, rCsLowMHWrite, rCsLowMHControl, rCsLowMHClose
} ;

/************************************************************************
 * Low level "DEVICE" IO functions
 *************************************************************************
 */
IO_FUNCTIONS IoDeviceFunctions = {
    rCsLowDeviceOpen, rCsLowDeviceRead, rCsLowDeviceWrite, rCsLowDeviceControl,
    rCsLowDeviceClose
} ;

/*************************************************************************
 * Low level "NETWORK" IO functions
 *************************************************************************
 */
#if defined(NOS)
/*
 * for NOS, the read, write, control, and close routines share the device
 * read, write, control, and close routines.
 */
IO_FUNCTIONS IoNetFunctions = {
    rCsLowNetOpen, rCsLowDeviceRead, rCsLowDeviceWrite,
    rCsLowDeviceControl, rCsLowDeviceClose
} ;
#endif  /* NOS */

#ifdef VMS
IO_FUNCTIONS IoNetFunctions = {
    rCsLowNetOpen, rCsLowNetRead, rCsLowNetWrite, rCsLowDeviceControl,
    rCsLowNetClose
} ;
#endif  /* VMS */

#if defined(CS_UNIX_IO)
IO_FUNCTIONS IoNetFunctions = {
    rCsLowNetOpen, rCsLowDeviceRead, rCsLowDeviceWrite,
    rCsLowDeviceControl, rCsLowDeviceClose
} ;
#endif

/************************************************************************
 * Low level "DIRECTORY" IO functions
 *************************************************************************
 */

#if defined(ARCS_POSIX_1) || defined(WNT) || defined(VMS)
IO_FUNCTIONS IoDirFunctions = {
    rCsLowDirOpen, 
    rCsLowDirRead, 
    NULL, 
    NULL,
    rCsLowDirClose
} ;
#endif

#if defined(CS_UNIX_IO) || defined(VMS)
IO_FUNCTIONS IoPipeFunctions = {
    rCsLowPipeOpen,rCsLowDeviceRead,rCsLowDeviceWrite,rCsLowDeviceControl,
    rCsLowDeviceClose
} ;
#endif
        
#if defined(AMQ_SUPPORT)
IO_FUNCTIONS IoAMQueueFunctions = {
    rCsLowAMQOpen,rCsLowAMQRead,rCsLowAMQWrite,rCsLowMHControl,
    rCsLowAMQClose
} ;
#endif
        
FILE *GpfArcsLog = NULL ;
BOOLEAN GbHeapCheck = 0 ;

CS_TIME_SERVICES    *GpTimeServices = NULL ;

static RETCODE rOpenStdOut( void ) ;
static RETCODE rOpenLogFile( void ) ;

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vCsQnxSetStdioBuffering - Fix stdio buffering for QNX.
**************************************************************************
*
*-  Description:
*       Sets buffering on stdout/stderr for QNX based on device type.
*
*-  Return Values:
*       None
**************************************************************************
#endif

#if defined(__QNX4__)

static void
vCsQnxSetBuffering(
    FILE *fp
){
    struct stat statbuf ;

    if (fstat(fileno(fp),&statbuf) == -1)  {
        perror("fstat") ;
    }
    else  {
        if (S_ISFIFO(statbuf.st_mode))  {   /* its a fifo */
            setvbuf(fp,NULL,_IOLBF,1024) ;     /* make it line buffered */
        }
    }
}

static void
vCsQnxSetStdioBuffering(
    void
){
    vCsQnxSetBuffering(stdout) ;
    vCsQnxSetBuffering(stderr) ;
}

#endif  /* __QNX4__ */

#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  NAME: rCsInit - initialize the common services component.
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*  
*       #include "cs.h"
*
*       RETCODE wCsInit(
*       void
*       );
*
*-  Description:
*       This function performs whatever initialization logic is
*       required for the common services component. The wRC return
*       code is set to reflect the success of initialization activity.
*
*       This function should be called at task startup, and should be
*       called only once.
*
*-  Algorithm:
*       Allocate Common Services CVT
*       CALL vCsMemStatInit to initialize the memory monitor.
*       CALL pCsFileOpen to open the CONSOLE.
*       CALL pCsFileOpen to open the LOG file.
*       CALL wCsInitGetMiscOptions to get miscellaneous options.
*
*-  Implicit Inputs:
*       None
*
*-  Implicit Outputs:
*       Common Services CVT
*       IO_CONTROL for stdin, stdout
*
*-  Return Values:
*       CS_STATUS_FATAL CS_IOERR_IOCONTROL_ALLOC
*       CS_STATUS_FATAL CS_INIT_DUPE_CALL
*       CS_STATUS_FATAL CS_FAILED_MEMORY_ALLOCATION
*       Return code from rCsFileTableAlloc
*       Return code from rCsProcessConfig
*
*-  Messages Generated:
*       CS_ARCS_INIT_COMPLETE
*       CS_INIT_DUPE_CALL
*
*-  External Calls Referenced:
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
*       This function is called once at program startup.
*
*+  Revision History:
**********************************************************************
#endif

RETCODE 
rCsInit(
     void 
){
    RETCODE rRetCode ;
    ULONGWORD ulSize ;                  /* MH shared memory size */

    /**********************************************************************
    *   allocate common services cvt
    ***********************************************************************
    */
#if defined(__QNX4__)
    vCsQnxSetStdioBuffering() ;
#endif
    pCsCvt = (CS_CVT *) calloc(1, sizeof(CS_CVT)) ;
    if (pCsCvt == NULL)  {              /* if can't get a CVT !! */
        return(RETURN_CODE(CS_STATUS_FATAL,CS_FAILED_MEMORY_ALLOCATION)) ;
    }
#ifdef NOS
    wNOSSetImpureArea((void**)&pCsCvt, pCsCvt) ;
    GbHeapCheck = (getenv("HEAP") != NULL) ;
#endif

#ifdef VMS
    vCsInitDebugControl() ;
#endif

#if 0
    /*
     * set up default message handler shared memory name.
     */
    pCsCvt->sMhSharedMemoryName = MH_SM_NAME ;  /* set default name */
#endif
    /*
     * set up default lock prefix string.
     */
    pCsCvt->sLockPrefix = "" ;                  /* default is null string */
    /*
     * set up available event number mask.
     */
    __CS_EVENT_SET(pCsCvt->EventNumbers,CS_MIN_EVENT_NUMBER) ;

    /**********************************************************************
    *   get our taskid
    ***********************************************************************
    */
    vCsTaskId() ;

    /*********************************************************************
     * Sort the message and language dependent text table 
     *********************************************************************
     */
    vCsMsgSortMsg() ;
    vCsTextSort() ;        

    /*********************************************************************
     * allocate the minimum ARCS file table
     *********************************************************************
     */
    if ( !CS_SUCCESS(rRetCode = rCsFileTableAlloc(IO_ARCS_LOW)) ) {
        return RETURN_CODE(CS_STATUS_FATAL, REASON(rRetCode)) ;
    }

    /**********************************************************************
     * open "stdout"
     **********************************************************************
     */
    if ( !CS_SUCCESS(rRetCode = rOpenStdOut()) ) {
        return rRetCode ;
    }

    /**********************************************************************
     *  open the log file
     **********************************************************************
     */

    if ( !CS_SUCCESS(rRetCode = rOpenLogFile()) ) {
        return rRetCode ;
    }

    pCsCvt->csflags1.uCsInit = TRUE ;

#if defined(CS_UNIX_IO)
    { void vCsUnixInit0(void) ;
        vCsUnixInit0() ;
    }
#endif

    /**********************************************************************
     * open and process the configuration file
     **********************************************************************
     */
    if ( !CS_SUCCESS(rRetCode = rCsProcessConfig()) ) {
        return rRetCode ;
    }


    /*
     * attach to the message handler shared memory area.  if we can't
     * attach to it, then no MH opens will be possible.  this is not really
     * an error - but we do log an informational message.
     */
    if (pCsCvt->sMhSharedMemoryName != NULL)  {
    if ( !(CS_SUCCESS(rCsMapMem(
        pCsCvt->sMhSharedMemoryName,
        &ulSize, 
        (void **)&(pCsCvt->pvMhSharedMemory),
        0
        )))) {
        pCsCvt->pvMhSharedMemory = 0 ;      /* flag no shared memory */

        CS_LPRINTF("Can't map MH shared memory <%s>\n",
            pCsCvt->sMhSharedMemoryName
        ) ;
    }
    else  {
#if defined(MH_SM_LOCK)
        if (!CS_SUCCESS(rRetCode=rMhSharedMemoryLockOpen()))   {
            /* need to decide what is really appropriate to return here!!! */
            CS_LPRINTF("MH shared memory lock status %u reason %u\n",
                STATUS(rRetCode),REASON(rRetCode)
            ) ;
            return(RETURN_CODE(CS_STATUS_FATAL,CS_REASON_UNSPECIFIED)) ;
        }
#endif
#if defined(TS_SM_LOCK)
        if (!CS_SUCCESS(rRetCode=rCsTsSharedMemoryLockOpen()))   {
            /* need to decide what is really appropriate to return here!!! */
            CS_LPRINTF("TS shared memory lock status %u reason %u\n",
                STATUS(rRetCode),REASON(rRetCode)
            ) ;
            return(RETURN_CODE(CS_STATUS_FATAL,CS_REASON_UNSPECIFIED)) ;
        }
#endif
        GpTimeServices = &((MH_SM_MAP *)pCsCvt->pvMhSharedMemory)->
            CsMhImpureData.TimeServicesData ;
    }
    }

    /*
     * open the standard message handler input and output channels.  note that
     * these files may be redirected such that they do not use MH at all.
     */
    if (CsIoOpen(STDMHIN_FILENAME,Read,CSIO_MH) != STDMHIN)  {
        return(RETURN_CODE(CS_STATUS_FATAL,CS_REASON_MH_OPEN_FAILED)) ;
    }

    if (CsIoOpen(STDMHOUT_FILENAME,Write,CSIO_MH) != STDMHOUT)  {
        return(RETURN_CODE(CS_STATUS_FATAL,CS_REASON_MH_OPEN_FAILED)) ;
    }

#if defined(CS_UNIX_IO) && !defined(WNT)
    if ( !CS_SUCCESS(rRetCode = rCsUnixInit()) ) {
        return rRetCode ;
    }
#endif

    /*
     * if we got this far, then all is well.  log the initialization complete
     * message and if that succeeded, return a success indication to the caller.
     */

    CS_LPRINTF("Initialization complete.\n") ;

    return CS_RETCODE_SUCCESS ;

}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rOpenStdOut - opens stdout
**************************************************************************
*
*-  Description:
*       This function simulates an ARCS open to "stdout"
*
*-  Return Values:
*       CS_STATUS_FATAL   CS_IOERR_IOCONTROL_ALLOC
*       CS_STATUS_SUCCESS CS_REASON_UNSPECIFIED
**************************************************************************
#endif

static RETCODE
rOpenStdOut(
    void
){

    if ( (pCsCvt->pIoConsole = CS_CALLOC(sizeof(IO_CONTROL))) == NULL ) {
        rCsMsgPut(CS_IOERR_IOCONTROL_ALLOC, NULL);
        return RETURN_CODE(CS_STATUS_FATAL, CS_IOERR_IOCONTROL_ALLOC) ;
    }
    if ((pCsCvt->pIoConsole->pFileInfo = 
            CS_CALLOC(sizeof (FILE_INFO))) == NULL)  {
        rCsMsgPut(CS_IOERR_IOCONTROL_ALLOC, NULL) ;
        return (RETURN_CODE(CS_STATUS_ERROR, CS_IOERR_IOCONTROL_ALLOC)) ;
    }

    pCsCvt->pArcsFiles[IO_ARCS_CONSOLE].pIoControl = pCsCvt->pIoConsole ;
    pCsCvt->pIoConsole->pFileInfo->uwReferenceCount++ ;/* increment reference */
    pCsCvt->pIoConsole->Fp = stdout ;
    pCsCvt->pIoConsole->FileNo = IO_ARCS_CONSOLE ;
    pCsCvt->pIoConsole->IoFunctions = &IoFileFunctions ;

    return CS_RETCODE_SUCCESS ;

}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rOpenLogFile  - open log file
**************************************************************************
*
*-  Description:
*       This function opens the ARCS log file.
*
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED
*       CS_STATUS_FATAL:
*           CS_IOERR_IOCONTROL_ALLOC
*
*      None.
**************************************************************************
#endif

static RETCODE
rOpenLogFile(
    void
){

    CHAR *sEnv ;
    RETCODE rRetCode ;

    if ( (pCsCvt->pIoLogFile = CS_CALLOC(sizeof(IO_CONTROL))) == NULL ) {
        rCsMsgPut(CS_IOERR_IOCONTROL_ALLOC, NULL) ;
        return RETURN_CODE(CS_STATUS_FATAL, CS_IOERR_IOCONTROL_ALLOC) ;
    }

    if ((pCsCvt->pIoLogFile->pFileInfo = 
            CS_CALLOC(sizeof (FILE_INFO))) == NULL)  {
        rCsMsgPut(CS_IOERR_IOCONTROL_ALLOC, NULL) ;
        return (RETURN_CODE(CS_STATUS_ERROR, CS_IOERR_IOCONTROL_ALLOC)) ;
    }

    pCsCvt->pArcsFiles[IO_ARCS_LOG].pIoControl = pCsCvt->pIoLogFile ;
    pCsCvt->pIoLogFile->pFileInfo->uwReferenceCount++ ;/* increment reference */
    pCsCvt->pIoLogFile->FileNo = IO_ARCS_LOG ;
    pCsCvt->pIoLogFile->IoFunctions = &IoFileFunctions ;
    pCsCvt->pIoLogFile->eIoType = IO_FILE ;
    
    if ( (sEnv = getenv(ARCS_LOG_ENV)) == NULL) {   /* no arcslog spec. */
        GpfArcsLog = stdout ;               /*  so default to stdout */
    }
    else {
        sCsStrClone(&pCsCvt->pIoLogFile->pFileInfo->sFileName, sEnv) ;
        if (bCsStrMatch(sEnv,"-"))  {
            GpfArcsLog = stdout ;
        }
        else if (bCsStrMatch(sEnv,"stdout"))  {
            GpfArcsLog = stdout ;
        }
        else if (bCsStrMatch(sEnv,"stderr"))  {
            GpfArcsLog = stderr ;
        }
    }

    if (GpfArcsLog == NULL) {
        rRetCode = pCsCvt->pIoLogFile->IoFunctions->rCsLowLevelOpen(
                                            pCsCvt->pIoLogFile,
                                            Append,
                                            CSIO_SHARE) ;
        GpfArcsLog = pCsCvt->pIoLogFile->Fp ;
    }
    else {
        pCsCvt->pIoLogFile->Fp = GpfArcsLog ;
        rRetCode = RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) ;
    }

    if (!CS_SUCCESS(rRetCode)) {
        rRetCode = RETURN_CODE(CS_STATUS_FATAL, REASON(rRetCode)) ;
    }
    else  {
#if defined(_IOLBF) && !defined(WNT)
        setvbuf(GpfArcsLog,NULL,_IOLBF,0) ;
#endif
    }

    return rRetCode ;
}

#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  NAME: vCsInit - initialize the common services component.
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*
*       vCsInit(
*           void
*       ) ;
*
*-  Description:
*       This function performs whatever initialization logic is
*       required for the common services component.  If the initialization
*       fails, an informative error message is issued to stderr, and the task
*       is aborted with a status of EXST_FAILURE.
*
*-  Algorithm:
*       CALL rCsInit.
*       IF not successful THEN
*           Issue message, and exit
*       ENDIF.
*
*-  Implicit Inputs:
*       None
*
*-  Implicit Outputs:
*       Common Services CVT
*       IO_CONTROL for stdin, stdout
*
*-  Return Values:
*-  Messages Generated:
*       CS_ARCS_INIT_COMPLETE
*       CS_INIT_DUPE_CALL
*
*-  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*-  Notes:
*       This function is called once at program startup.
*+  Revision History:
**********************************************************************
#endif

void
vCsInit(
     void 
){
    RETCODE rc ;

    if (!CS_SUCCESS(rc=rCsInit()))  {
        fprintf(stderr,"CsInit failed status %u reason %u\n",STATUS(rc),
            REASON(rc)) ;
        exit(EXST_FAILURE) ;
    }
}
