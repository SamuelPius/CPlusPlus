#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  rCsCreateMapMem - Create and/or map a memory region.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       RETCODE
*       rCsCreateMapMem(
*           char        *sName,             /* I  -> memory section name */
*           ULONGWORD   ulSize,             /* I  - size of section (bytes) */
*           void        **ppvRetAddr,       /* O  ->-> address where mapped */
*           UWORD       uwProt,             /* I  - protection (VMS format) */
*           UWORD       uwFlags             /* I  - flags (specify as 0) */
*       ) ;
*
*-  Description:
*       Creates or maps a shared memory section.  If the specified section
*       does not already exist, it is created.  If it does exist, it is
*       mapped.
*
*-  Algorithm:
*       VMS:
*           Convert the section size into a multiple of pages.
*           Build a zeroed input address array to cause pages to be mapped
*               into P0 space.
*           Build a fixed string descriptor for the section name.
*           Compute page count by dividing size by page size (rounded up).
*           CALL ''SYS$CRMPSC'' WITH the section name descriptor, input address
*               array, protection, page count, and a ''return address'' array.
*           IF ''SYS$CRMPSC'' succeeded THEN
*               Copy the first element of the return address array into the
*                   specified return address ''ppvRetAddr''.
*           ENDIF.
*           RETURN ''SERVSTAT_TO_RETCODE(status from ''SYS$CRMPSC'')''.
*       NOS:
*           CALL ''wNOSCreateMapMem'' WITH the section name, size, and return
*               address pointer.
*           RETURN ''SERVSTAT_TO_RETCODE(status from ''wNOSCreateMapMem'')''.
*           
*-  Implicit Inputs:
*-  Implicit Outputs:
*       The shared memory section - initialized to zero.
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED       - The section already existed and
*                                         was mapped.
*           CS_REASON_CREATED           - The section did not already exist,
*                                         and was successfully created and
*                                         mapped.
*       CS_STATUS_ERROR:
*           CS_REASON_INSUF_PRIV        - The caller had insufficient privileges
*                                         to create or map to the specified
*                                         section.
*           CS_REASON_UNSPECIFIED       - An unknown system error occurred.
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*       NOS - wNOSCreateMapMem
*       VMS - SYS$CRMPSC
*-  Notes:
*       The specified section is mapped for read/write access.
*       Length of the section name is limited to SHMEM_NAME_MAX characters.
*       Flags are reserved for future expansion.
*       For NOS, protection is ignored.
*+  Revision History:
***************************************************************************
#endif

#include    <string.h>

#include    "cs.h"                          /* CS definitions */
#include    "csintrnl.h"                    /* CS internal definitions */

#if defined(WNT)
#include <windows.h>
#endif  /* WNT */

#ifdef VMS
#include    <descrip.h>                     /* descriptor definitions */
#include    <secdef.h>                      /* SEC$ definitions */
#include    <stsdef.h>                      /* STS$ definitions */
#define PAGE_SIZE   512L                    /* page size in bytes */
#endif

#if defined(SYSV_IPC)
#include  <unistd.h>
#include  <sys/types.h>
#include  <sys/ipc.h>
#include  <sys/shm.h>
#include  <sys/stat.h>
#include <errno.h>
#endif

#if defined(ARCS_SHMEM_POSIX_4)
#include <sys/mman.h>
#include <errno.h>
#include  <sys/stat.h>

#if !defined(MAP_FAILED)
/*
 * so far, we know that QNX does not define this.
 */
#define MAP_FAILED NULL
#endif

#if !defined(PAGESIZE)
#define PAGESIZE __PAGESIZE
#endif

#endif

extern CS_CVT *pCsCvt ;

RETCODE
rCsCreateMapMem(
    char        *sName,                     /* I  -> memory section name */
    ULONGWORD   ulSize,                     /* I  size of section (bytes) */
    void        **ppvRetAddr,               /* O  ->-> address where mapped */
    UWORD       uwProt,                     /* I  protection (VMS format) */
    UWORD       uwFlags                     /* I  flags (specify as 0) */
){
    // unused parameters
    (void)uwFlags;

#ifdef VMS
    SERVSTAT    Status ;                    /* service status */
    ULONGWORD   ulInAddr[2] ;               /* input address array */
    ULONGWORD   ulRetAddr[2] ;              /* return address array */
    struct dsc$descriptor NameDesc ;        /* section name descriptor */

    NameDesc.dsc$a_pointer = sName ;        /* set pointer */
    NameDesc.dsc$b_dtype = DSC$K_DTYPE_T ;  /* text */
    NameDesc.dsc$b_class = DSC$K_CLASS_S ;  /* static */
    NameDesc.dsc$w_length = strlen(NameDesc.dsc$a_pointer) ;    /* length */

    ulInAddr[0] = 0 ;                       /* set up input address array to */
    ulInAddr[1] = 0 ;                       /*  map in P0 space */

    Status = sys$crmpsc(                    /* create and map section */
        ulInAddr,                           /* inadr */
        ulRetAddr,                          /* retadr */
        0,                                  /* acmode */
        SEC$M_GBL|SEC$M_WRT|SEC$M_EXPREG|SEC$M_PAGFIL,  /* flags */
        &NameDesc,                          /* gsdnam */
        0,                                  /* ident */
        0,                                  /* relpag */
        0,                                  /* chan */
        (ulSize+(PAGE_SIZE-1))/PAGE_SIZE,   /* pagcnt */
        0,                                  /* vbn */
        uwProt,                             /* prot */
        0                                   /* pfc */
        ) ;
    if ($VMS_STATUS_SUCCESS(Status))  {     /* if successful */
        *ppvRetAddr = (void *) ulRetAddr[0] ;   /* store address where mapped */
    }
    return(SERVSTAT_TO_RETCODE(Status)) ;   /* yield appropriate return code */
#else

    // unused parameter
    (void)uwProt;

#endif  /* VMS */

#if defined(NOS)
    SERVSTAT    Status ;                    /* service status */

    uwProt++ ; uwFlags++ ;                  /* compiler quiet */
    Status = wNOSCreateMapMem(              /* create and/or map memory */
        sName,                              /* -> name */
        ulSize,                             /* size in bytes */
        ppvRetAddr,                         /* ->-> return address */
        TRUE                                /* create if does not exist */
    ) ;
    return(SERVSTAT_TO_RETCODE(Status)) ;   /* yield appropriate return code */
#endif  /* NOS */

#ifdef SYSV_IPC
    key_t ShMemKey ;
    int   ShMemId ;
    int   fd ;
    char sShmName[256] ;

    strcpy(sShmName,pCsCvt->sLockPrefix) ;
    strcat(sShmName,"_SHM_") ;
    strcat(sShmName,sName) ;
    while ((fd=creat(sShmName,S_IRWXU|S_IRWXG)) == -1)  {
        if (errno == EINTR)  {
            continue ;
        }
        break ;
    }
    if (fd == -1)  {
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }
    close(fd) ;
    ShMemKey = ftok(sShmName,0) ;
    if (ShMemKey == -1)   {
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }
    ShMemId = shmget(ShMemKey,ulSize,IPC_CREAT|IPC_EXCL|S_IRWXU|S_IRWXG) ;
    if (ShMemId == -1)   {
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }
    *ppvRetAddr = shmat(ShMemId,NULL,0) ;
    if (*ppvRetAddr == (void *)-1)   {
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }
    return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_CREATED)) ;
#endif   /* SYSV_IPC */
    
#if defined(ARCS_SHMEM_POSIX_4)
    int ShmDesc ;
    ULONGWORD ulShmSize ;
    ULONGWORD *pulShMem ;
    
#if defined(UNIX_DEBUG)
    printf("in cremem\n") ;
#endif
    uwProt++; uwFlags++;  /* quiet compiler warnings */

    ulShmSize = ulSize+sizeof (ULONGWORD) ;  /* add size size to size */
    ulShmSize = PAGESIZE*((ulShmSize+PAGESIZE-1)/PAGESIZE) ; /* round up */
    do  {
        ShmDesc = shm_open(sName,O_CREAT|O_EXCL|O_RDWR,S_IRWXU|S_IRWXG) ;
    } while ((ShmDesc == -1) && (errno == EINTR)) ;
    if (ShmDesc == -1)   {
        if (errno == EEXIST)  {
            return(CS_RETCODE_SUCCESS) ;
        }
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }
#if defined(UNIX_DEBUG)
printf("ltrunc desc %d\n",ShmDesc) ;
#endif

#if defined(ARCS_POSIX_1)
    vCsSetFileInheritance(ShmDesc,FALSE) ;
#endif

    if (ltrunc(ShmDesc,ulShmSize,SEEK_SET) < 0)   {
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }
#if defined(UNIX_DEBUG)
printf("mmapping\n") ;
#endif
    if ((pulShMem = mmap(0,ulShmSize,PROT_READ|PROT_WRITE,MAP_SHARED,
        ShmDesc,(long)0)) == MAP_FAILED)   {
        *ppvRetAddr = NULL ;            /* in case MAP_FAILED != NULL */
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }
/*
 * now store the requested size in the first longword of the shared memory.
 * this is used by rCsMapMemory to determine the proper mapping length because
 * POSIX.4 does not specify a way to determine this.
 */
#if defined(UNIX_DEBUG)
    printf("Storing size %lu\n",ulShmSize) ;
#endif
    *pulShMem = ulShmSize ;               /* store length for rCsMapMemory() */
    *ppvRetAddr = &pulShMem[1] ;          /* set shared memory address */

    return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_CREATED)) ;
#endif

#if defined(WNT)
    HANDLE  Handle ;
    DWORD   Error ;

    Handle = CreateFileMapping(
        (HANDLE)0xffffffff,         // allocate in pagefile
        NULL,                       // optional security attributes 
        PAGE_READWRITE,             // protection for mapping object 
        0,                          // high-order 32 bits of object size  
        ulSize,                     // low-order 32 bits of object size  
        sName                       // name of file-mapping object 
        );  
    Error = GetLastError() ;
    if (Handle == NULL)  {          /* we lost */
        return(SERVSTAT_TO_RETCODE(Error)) ;
    }
    /*
     * we created the mapping object, now actually map it into our address
     * space.
     */
    *ppvRetAddr = MapViewOfFile(
        Handle,                     // file mapping object handle
        FILE_MAP_WRITE,             // read/write access
        0,0,                        // high/low offset
        0                           // bytes to map (0==map entire file)
        ) ;
    if (*ppvRetAddr == NULL)  {     /* sorry - we lost */
        Error = GetLastError() ;    /* get error */
        CloseHandle(Handle) ;       /* get rid of file mapping object */
        return(SERVSTAT_TO_RETCODE(Error)) ;
    }
    if (Error == ERROR_ALREADY_EXISTS)  {   /* if previously existed */
        return(CS_RETCODE_SUCCESS) ;
    }
    return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_CREATED)) ;
        

#endif  /* WNT */

}
