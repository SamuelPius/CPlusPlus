#ifdef FILE_PROLOG
**************************************************************************
*- File: csioopen.c - File open routines.
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved
*
*-  Description:
*       This file contains the high level open function and associated
*       utility functions.
*
*-  Contents:
*       EXTFUNC  CsIoOpen           - High level open function.
*       PRIVATE  GetFileName        - Get actual or default file name.
*       INTERNAL wCsGetFileType     - Find file type in table
*       INTERNAL CsAllocIoControl   - Allocate an IO_CONTROL block.
*       INTERNAL CsGetArcsNum       - Get next ARCS file number.
*       INTERNAL rCsIOFailure       - function not implemented send fail
*
**************************************************************************
#endif

#include "cs.h"
#include "csintrnl.h"
#include <string.h>

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

extern CS_CVT *pCsCvt;

extern IO_FUNCTIONS IoFileFunctions ;
extern IO_FUNCTIONS IoMhFunctions ;
extern IO_FUNCTIONS IoDeviceFunctions ;
extern IO_FUNCTIONS IoNetFunctions ;
extern IO_FUNCTIONS IoDirFunctions ;
extern IO_FUNCTIONS IoPipeFunctions ;
extern IO_FUNCTIONS IoAMQueueFunctions ;

IO_FUNCTIONS IoFailFunctions = {
    rCsIOFailure,NULL,NULL,NULL,NULL
} ;

struct _filetable {
    CHAR *sIoType ;
    IO_FUNCTIONS *IoFunctions ;
} ;
/*
 * NOTE WELL.  This table is ordered based on I/O type.  The index into the
 * table matches the CSIO_FILE, MH, DEVICE, NET definitions.
 */
static  struct _filetable FileTypes[] = {
    { "FILE",    &IoFileFunctions },
    { "MH",      &IoMhFunctions },
    { "DEVICE",  &IoDeviceFunctions },
    { "NET",
#if defined(VMS) || defined(WNT) || defined(CS_UNIX_IO) || defined(NOS)
                &IoNetFunctions },
#else
                &IoFailFunctions },
#endif

    { "DIR",
#if defined(ARCS_POSIX_1) || defined(WNT) || defined(VMS)
                &IoDirFunctions },
#else
                &IoFailFunctions },
#endif
    { "PIPE",
#if defined(VMS) || defined(CS_UNIX_IO)
                &IoPipeFunctions },
#else
                &IoFailFunctions },
#endif
    { "AMQ",
#if defined(AMQ_SUPPORT)
                &IoAMQueueFunctions }
#else
                &IoFailFunctions }
#endif
} ;
#define MAX_IO_TYPE ((sizeof FileTypes)/(sizeof FileTypes[0]))

static const COMP_ID CompId = CS ;

#ifdef INTERNAL_PROLOG
**************************************************************************
*-  Name: wCsGetFileType - Map file I/O type string to type value.
**************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       INT16
*       wCsGetFileType(
*           char *sFileType                 /* I  file type string */
*       ) ;
*
*-  Description:
*       Performs a case-insensitive search of the valid file type table
*       for the specified file type string.
*
*-  Algorithm:
*       Search the table.
*       IF the string was found THEN
*           RETURN the table index.
*       ELSE
*           RETURN -1 (not found).
*       ENDIF.
*  
*-  Implicit Inputs:
*       FileTypes[]         - Table containing file type strings
*
*-  Implicit Outputs:
*       None.
*
*-  Return Values:
*       The file type number, or -1 to indicate the specified type was invalid
*
*-  Messages Generated:
*       None.
*              
*+  External Calls Referenced:
*       None.
*              
*-  Screens Displayed:
*       None.
*              
*-  Database Tables Accessed:
*       None.
*              
*-  System Dependencies:
*       None.
*              
*-  Notes:
*       None.
*
*+  Revision History:
**************************************************************************
#endif

INT16
wCsGetFileType(
    char    *sIoType                    /* I  -> I/O type string */
){
    unsigned    wIoType ;

    for (wIoType = 0 ; wIoType < MAX_IO_TYPE ; wIoType++) {
    if (bCsStrMatch(sIoType,FileTypes[wIoType].sIoType)) {
        return(wIoType) ;           /* yield I/O type */
    }
    }
    return(-1) ;                        /* not found */
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: pGetFileName - Locate filename table entry for specified file.
**************************************************************************
*
*-  Description:
*       Searches the filename table built by CsInit() for an I/O record
*       with a name matching the specified name.
*
*-  Return Values:
*       If a matching record is found, a pointer to the associated table
*       entry is returned.  If not found, a NULL pointer is returned.
**************************************************************************
#endif

struct _io_filename *
pGetFileName(                                   
    CHAR *sFileName
){
    struct _io_filename *pFileInfo ;

    pFileInfo = pCsCvt->filenames ;     /* -> first table entry */
    while (pFileInfo != NULL) {         /* while more entries remaining */
    if (bCsStrMatch(pFileInfo->sFileName, sFileName)) {
        break ;                     /* found a match */
    }
    pFileInfo = pFileInfo->next ;   /* advance to next table entry */
    }
    return(pFileInfo) ;                 /* yield result */
}

#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name: rCsTranslateFileName
**************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       RETCODE
*       rCsTranslateFileName(
*          CHAR    *sSourceFileName,        /* I  -> source file name */
*          CHAR    **psTargetFileName,      /* O  ->-> target file name */
*          UWORD   *uwTargetFileType        /* O  -> target file I/O type */
*       ) ;
*
*-  Description:
*       Searches the file name table for a match on the specified source
*       file name.  If found, returns the associated target file name and
*       file I/O type.  also handles special character (currently %) which
*       allows specification of the I/O type as part of the file name.
*
*-  Algorithm:
*       CALL pGetFileName WITH the source file name to search the filename
*           list.
*       IF the file was in the filename list THEN
*           Store a pointer to the target file name.
*           Store the I/O type.
*           Set return code to CS_RETCODE_SUCCESS.
*       ELSE
*           Store a pointer to the source file name.
*           Store an I/O type of CSIO_FILE.
*           Set return code to CS_STATUS_WARNING,
*               CS_CONFIG_DID_NOT_FIND_KEYWORD.
*       ENDIF.
*       RETURN the return code.
*  
*-  Implicit Inputs:
*       pCsCvt->filenames       - The file name table
*
*-  Implicit Outputs:
*       None.
*
*-  Return Values:
*       CS_RETCODE_SUCCESS      - The specified file was in the filename list.
*       CS_STATUS_WARNING,CS_CONFIG_DID_NOT_FIND_KEYWORD -
*           The specified file was not found in the filename list.
*
*-  Messages Generated:
*       None.
*              
*+  External Calls Referenced:
*       pGetFileName
*              
*-  Screens Displayed:
*       None.
*              
*-  Database Tables Accessed:
*       None.
*              
*-  System Dependencies:
*       None.
*              
*-  Notes:
*       In the case where the file name is found, the resulting target
*       file name pointer is to statically allocated storage.  In the
*       case where the file name is not found, it is to the originally
*       specified source file name string - which may or may not be static
*       (in duration as opposed to privacy) depending on the caller.
*
*+  Revision History:
**************************************************************************
#endif

RETCODE
rCsTranslateFileName(    
    CHAR    *sSourceFileName,           /* I  -> source file name */
    CHAR    **psTargetFileName,         /* O  ->-> target file name */
    UWORD   *uwTargetFileType           /* O  -> target file I/O type */
){
    RETCODE rRetCode ;                  /* return code */
    CS_DEF_FUNCNAME("rCsTranslateFileName") ;
    struct _io_filename *pFileInfo ;    /* -> file info table entry */
    char    *s ;
    char    sFileType[32] ;
    unsigned     iLen ;
    INT16   wIoType ;

    CSDEBUG_ENTER ;

    rRetCode = CS_RETCODE_SUCCESS ;     /* assume success */
    pFileInfo = pGetFileName(sSourceFileName) ; /* find table entry */
    if (pFileInfo != NULL)  {           /* if we found an entry */
        *psTargetFileName = pFileInfo->sResultName ;/* store name pointer */
        *uwTargetFileType = pFileInfo->wIoType ;    /*  and I/O type */
    }
    else  {                             /* didn't find an entry */
        *psTargetFileName = sSourceFileName ;   /* point to source file name */
        *uwTargetFileType = CSIO_FILE ; /*  and default to file I/O */
        /*
         * if we have the magic character, then separate the I/O type
         * string from the file name and look up the I/O type.  if we get
         * a match, use that I/O type instead of CS_FILE.
         */
        if ((s=strchr(sSourceFileName,'%')) != NULL)  {
            rRetCode = RETURN_CODE(CS_STATUS_ERROR,CS_IOERR_INVALID_FILETYPE) ;
            *psTargetFileName = s+1 ;   /* store file name pointer */
            iLen = s-sSourceFileName ;  /* length of I/O type string */
            if (iLen < sizeof sFileType)  {    /* I/O type is OK */
                strncpy(sFileType,sSourceFileName,iLen) ;
                sFileType[iLen] = 0 ;   /* guarantee termination */
                if ((wIoType=wCsGetFileType(sFileType)) != -1)  {
                    *uwTargetFileType = (UWORD)wIoType ;
                    rRetCode = CS_RETCODE_SUCCESS ;
                }
            }
        }
        else  {
            rRetCode = RETURN_CODE(CS_STATUS_WARNING,
                CS_CONFIG_DID_NOT_FIND_KEYWORD) ;   /* set return code */
        }
    }
    CSDEBUG_EXITR(rRetCode) ;           /* yield status */
}

#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name: CsIoOpen - open an ARCS file or device.
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*
*       CS_FILE CsIoOpen(
*           CHAR *sFileName,            /* I file name to open          */
*           OPEN_MODE OpenMode,         /* I open mode                  */
*           UWORD uwFlags               /* I flags                      */
*       );
*
*
*-  Description:
*       This function will open a file, device, network, or message handler
*       entity.  The objective is to make actual type of I/O transparent
*       to the caller.  This function will call an appropriate low-level open
*       function to perform the actual open process:
*
*           CsLowFileOpen   - opens a file.
*           CsLowDeviceOpen - opens a device.
*           CsLowMHOpen     - opens a message handler destination.
*           CsLowNetOpen    - opens a network destination.
*
*       During startup processing, CsInit will table the file names from
*       the "IO" statements, and the offset in the file of the "IO"
*       statement.  When a caller wants to open a file, this table is
*       checked for "sFileName".  If found, the information in the
*       configuration file record is used to determine the characteristics
*       of the open, subsequent I/O, and the lower level functions used
*       for subsequent I/O.
*
*       If sFileName is not found in the table, then sFileName will
*       default to a file on DASD.
*
*       OpenMode - mode in which the file is to be opened and must be
*                   one of the following:
*
*                   Read            - open for reading only            
*                   Write,          - open for write only              
*                   Append,         - open for write append            
*                   ReadWrite       - open for read and write          
*                   WriteExclusive  - open for write no share
*
*       Though not an input the vaild file types are listed below simply
*       for documentation purposes:
*
*           FILE_MH         - Message handler I/O    
*           FILE_DEVICE     - Device I/O
*           FILE_FILES      - File I/O
*
*
*-  Algorithm:
*       Translate the specified file name through the filename table.
*       IF there was no translation THEN
*           IF the file type was invalid THEN
*               Signal an appropriate error.
*               RETURN.
*           ENDIF.
*       ENDIF.
*
*       Create IO_CONTROL block
*       Set low level routines based on file type
*       Call low level open routine.
*
*       IF successful open THEN
*           Get next ARCS file number
*           Link ARCS file number to IO_CONTROL
*           RETURN ARCS file number to caller.
*       ELSE
*           Free IO_CONTROL block
*           RETURN ZERO to caller
*       ENDIF
*
*-  Implicit Inputs:
*       Common Services CVT
*       Tabled list of files names in the configuration file.
*       IO_CONTROL table linked list
*       CS_FILE open file table
*       
*-  Implicit Outputs:
*       IO_CONTROL block is created.
*       CS_FILE open file table entry generated.
*              
*-  Return Values:
*       CS_FILE - ARCS file number used for subsequent I/O calls.
*       ZERO    - If an error occured
*
*-  Messages Generated:
*       CS_IOERR_INVALID_FILETYPE
*       CS_IOERR_IOCONTROL_ALLOC
*              
*+  External Calls Referenced:
*       None.
*              
*-  Screens Displayed:
*       None.
*              
*-  Database Tables Accessed:
*       None.
*              
*-  System Dependencies:
*       None.
*              
*-  Notes:
*       None.
*
*+  Revision History:
*   
**************************************************************************
#endif

RETCODE
rCsIoOpen(
    CHAR *sFileName,                    /* I file name to open          */
    OPEN_MODE eOpenMode,                /* I open mode                  */
    UWORD uwFlags,                      /* I flags                      */
    CS_FILE *pFile                      /* O -> file handle on success  */
){
    IO_CONTROL *pIoControl ;
    RETCODE     rc ;
    UWORD       wIoType ;               /* I/O type */
    CHAR        *sTargetFileName ;      /* -> target file name */
    CS_DEF_FUNCNAME("CsIoOpen") ;
    CS_FILE filenum ;

    CSDEBUG_ENTER ;

    if(!CS_SUCCESS(rc=rCsTranslateFileName(
        sFileName,&sTargetFileName,(UWORD *)&wIoType)))  {
        /*
         * if we couldn't translate the name, see if it was because there
         * was no IO statement in the configuration file.  if so, that is
         * OK and we'll use the supplied I/O type instead.  unless it is
         * invalid, in which case we fail with an appropriate error.
         */
        if (REASON(rc) == CS_CONFIG_DID_NOT_FIND_KEYWORD)  {
            wIoType = OPEN_FLAGS_IOTYPE(uwFlags) ;  /* set I/O type */
            if (wIoType > MAX_IO_TYPE)  {           /* if invalid I/O type */
                rCsMsgPut(CS_IOERR_INVALID_FILETYPE, "%d",wIoType) ;
                CSDEBUG_EXITR(RETURN_CODE(CS_STATUS_ERROR,
                    CS_IOERR_INVALID_FILETYPE)) ;
            }
        }
        else  {
            CSDEBUG_EXITR(RETURN_CODE(CS_STATUS_ERROR,REASON(rc))) ;
        }
    }

    /*********************************************************************
     * Allocate the IO_CONTROL block
     *********************************************************************
     */                                         
    rc = RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INSUF_MEMORY) ;
    if ((pIoControl = CsAllocIoControl()) == NULL)  {
        CSDEBUG_EXITR(rc) ;
    }
    pIoControl->IoFunctions = FileTypes[wIoType].IoFunctions;
    /*
     * note somewhat indecent liberties taken with assigning integers to
     * enum's, but we know the values match because of the stuff at the
     * beginning of CS_IO.H.
     */
    pIoControl->eIoType = wIoType ;             /* set I/O type */
    pIoControl->pFileInfo->uwReferenceCount++ ; /* bump ref. count */

    if ((filenum=CsGetArcsNum(pIoControl)) != 0)  {
        if (sCsStrClone(&pIoControl->pFileInfo->sFileName,sTargetFileName)
            != NULL)  {                     /* if cloned file name string */
            if (CS_SUCCESS(rc=(*(pIoControl->IoFunctions->
                rCsLowLevelOpen))(pIoControl,eOpenMode,uwFlags)) ) {
                *pFile = filenum ;          /* store handle */
                CSDEBUG_EXITR(rc) ;         /* success return */
            }
        }
    }
    vCsFreeIoControl(pIoControl) ;          /* drop everything */
    CSDEBUG_EXITR(rc) ;
}

CS_FILE
CsIoOpen(
    CHAR *sFileName,                    /* I file name to open          */
    OPEN_MODE eOpenMode,                /* I open mode                  */
    UWORD uwFlags                       /* I flags                      */
){
    CS_FILE File ;

    if (!CS_SUCCESS(rCsIoOpen(sFileName,eOpenMode,uwFlags,&File)))  {
        File = 0 ;
    }
    return(File) ;
}

#ifdef INTERNAL_PROLOG
***************************************************************************
*-  Name: CsAllocIoControl - Allocate an I/O control structure.
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       IO_CONTROL 
*       CsAllocIoControl (
*           void
*           ) ;
*
*-  Description:
*       This function allocates and initializes an IO_CONTROL block
*       for an ARCS file.
*              
*-  Algorithm:
*       Allocate a new I/O control structure.
*       IF allocation of new I/O control structure failed THEN
*           return CS_STATUS_ERROR, CS_IOERR_IOCONTROL_ALLOC.
*       ENDIF.
*       Allocate a file information block.
*       IF allocation of the file information block failed THEN
*           return CS_STATUS_ERROR, CS_IOERR_IOCONTROL_ALLOC.
*       ENDIF.
*       RETURN CS_RETCODE_SUCCESS.
*
*-  Implicit Inputs:
*       pIoControl->pFileInfo           -> O file information block.
*
*-  Implicit Outputs:
*-  Return Values:
*-  Return Values:
*       Pointer to an IO_CONTROL block if allocation successful or
*       NULL if allocation failed.
*
*-  Messages Generated:
*+  External Calls Referenced:
*       None.
*              
*-  Screens Displayed:
*       None.
*              
*-  Database Tables Accessed:
*       None.
*              
*-  System Dependencies:
*       None.
*              
*-  Notes:
*       None.
*
*+  Revision History:
*   
**************************************************************************
#endif

IO_CONTROL *
CsAllocIoControl (
    void
){
    IO_CONTROL *pIoControl ;
    CS_DEF_FUNCNAME("CsAllocIoControl") ;

    CSDEBUG_ENTER ;

    /*********************************************************************
     * Allocate an IO_CONTROL block.  If an allocation failure, leave
     * a message in the log
     *********************************************************************
     */
    if ((pIoControl = CS_CALLOC( sizeof(IO_CONTROL))) == NULL) {
        rCsMsgPut(CS_IOERR_IOCONTROL_ALLOC, NULL) ;
        CSDEBUG_EXIT(pIoControl,
            RETURN_CODE(CS_STATUS_ERROR, CS_IOERR_IOCONTROL_ALLOC)) ;
    }
    if ((pIoControl->pFileInfo = CS_CALLOC(sizeof (FILE_INFO))) == NULL)  {
        rCsMsgPut(CS_IOERR_IOCONTROL_ALLOC, NULL) ;
        CSDEBUG_EXIT(NULL,
            RETURN_CODE(CS_STATUS_ERROR, CS_IOERR_IOCONTROL_ALLOC)) ;
    }
#if defined(WNT)
    pIoControl->hRead = pIoControl->hWrite = (HANDLE)-1 ;
#else
#if defined(CS_UNIX_IO)
    pIoControl->ReadFd = pIoControl->WriteFd = -1 ;
#endif
#endif

    CSDEBUG_EXIT(pIoControl, CS_RETCODE_SUCCESS) ;
}

#ifdef INTERNAL_PROLOG
**************************************************************************
*-  Name: CsGetArcsNum
**************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       IO_CONTROL 
*       CsAllocIoControl (
*           void
*           ) ;
*
*-  Description:
*       This function returns the next available ARCS file number.  Before
*       returning the file number, the IO_CONTROL block is chained to the
*       ARCS file number.
*
*-  Algorithm:
*       Find first available file handle in communication vector table.
*       Allocate a new vector entry.
*       RETURN file number for handle.
*  
*-  Implicit Inputs:
*       None.
*
*-  Implicit Outputs:
*       None.
*
*-  Return Values:
*      ARCS CS_FILE file number
*
*-  Messages Generated:
*       None.
*              
*+  External Calls Referenced:
*       None.
*              
*-  Screens Displayed:
*       None.
*              
*-  Database Tables Accessed:
*       None.
*              
*-  System Dependencies:
*       None.
*              
*-  Notes:
*       None.
*
*+  Revision History:
*   
**************************************************************************
*-  Return Values:
**************************************************************************
#endif

CS_FILE 
CsGetArcsNum (
    IO_CONTROL *pIoControl              /* I IO_CONTROL block           */
){
    CS_FILE arcsnum ;
    RETCODE rRetCode ;
    CS_DEF_FUNCNAME("CsGetArcsNum") ;

    CSDEBUG_ENTER ;

    for (arcsnum = IO_ARCS_LOW; arcsnum < pCsCvt->wFileCount; arcsnum++) {
        if (!(pCsCvt->pArcsFiles[arcsnum].pIoControl)) {
            pCsCvt->pArcsFiles[arcsnum].pIoControl = pIoControl ;
            pIoControl->FileNo = arcsnum ;
            CSDEBUG_EXIT(arcsnum, 0L) ;
        }
    }

    rRetCode = rCsFileTableAlloc((INT16)(pCsCvt->wFileCount + 1)) ;

    if (CS_SUCCESS(rRetCode)) { 
        pCsCvt->pArcsFiles[arcsnum].pIoControl = pIoControl ;
        pIoControl->FileNo =(CS_FILE)(pCsCvt->wFileCount - 1) ;
        CSDEBUG_EXIT((CS_FILE)(pCsCvt->wFileCount - 1), 0L) ;
    }
    else {
        CSDEBUG_EXIT((CS_FILE) 0, rRetCode) ;
    }
}

#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: rCsIOFailure - ARCS IO failure function not supported
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "csintrnl.h"
*
*       RETCODE rCsLowFileOpen(
*           IO_CONTROL *pIoControl,     /* IO io control block           */
*           OPEN_MODE OpenMode,         /* I  open mode                  */
*           UWORD uwFlags               /* I  flags                      */
*       );           
*
*-  Description:
*       This function justs returns to the caller a failure status.
*
*-  Algorithm:
*       return failure 
*
*-  Implicit Inputs:
*       None
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       CS_ERROR, CS_FUNCTION_NOT_IMPLEMENTED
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
*       This function is internal to common services and is called
*       only from CsIoOpen.
*              
*-  Notes:
*       None
*
*+  Revision History:
*   
**************************************************************************
#endif

RETCODE
rCsIOFailure(
    IO_CONTROL *pIoControl,             /* IO io control block          */
    OPEN_MODE OpenMode,                 /* I  open mode                 */
    UWORD uwFlags                       /* I  flags                     */
){
    // unused parameters
    (void)pIoControl;
    (void)OpenMode;
    (void)uwFlags;
    
    CS_DEF_FUNCNAME("rCsIOFailure") ;
    CSDEBUG_ENTER ;
    CSDEBUG_EXITR(RETURN_CODE(CS_STATUS_ERROR,
                    CS_REASON_INVALID_FUNCTION)) ;

}
