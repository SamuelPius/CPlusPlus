#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  rCsMapMem - Map an existing shared memory section.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       RETCODE
*       rCsMapMem(
*           char        *sName,             /* I  -> memory section name */
*           ULONGWORD   *pulSize,           /* O  -> size of section (bytes) */
*           void        **ppvRetAddr,       /* O  ->-> address where mapped */
*           UWORD       uwFlags             /* I  - flags (specify as 0) */
*       ) ;
*
*-  Description:
*       Maps an existing shared memory section.
*
*-  Algorithm:
*       NOS:
*           CALL ''wNOSCreateMapMem'' WITH the section name, size, and return
*               address pointer.
*           RETURN ''SERVSTAT_TO_RETCODE(status from ''wNOSCreateMapMem'')''.
*       VMS:
*           Build a fixed string descriptor for the section name.
*           Build a zeroed ''input address'' array to cause the section to
*               be mapped into P0 space.
*           CALL ''SYS$MGBLSC'' WITH the section name descriptor, input address
*               array, protection, and a ''return address array''.
*           IF ''SYS$MGBLSC'' succeeded THEN
*               Copy the first element of the return address array into the
*                   specified return address ''ppvRetAddr''.
*           ENDIF.
*           RETURN ''SERVSTAT_TO_RETCODE(status from ''SYS$MGBLSC'')''.
*           
*-  Implicit Inputs:
*-  Implicit Outputs:
*       The shared memory section.
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED       - The section was successfully mapped.
*       CS_STATUS_ERROR:
*           CS_REASON_UNSPECIFIED       - An unknown system error occurred,
*                                         the section was not mapped.
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*       NOS - wNOSCreateMapMem
*       VMS - SYS$MGBLSC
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
#endif

#if defined(SYSV_IPC)
#include  <sys/types.h>
#include  <sys/ipc.h>
#include  <sys/shm.h>
#include  <sys/stat.h>
#endif

#if defined(ARCS_POSIX_1)
#include  <errno.h>
#endif

#if defined(ARCS_SHMEM_POSIX_4)
#include  <sys/mman.h>
#include  <sys/stat.h>
#include  <limits.h>
#if !defined(MAP_FAILED)
#define MAP_FAILED NULL

#endif
#if !defined(PAGESIZE)
#define PAGESIZE __PAGESIZE
#endif
#endif

extern CS_CVT *pCsCvt ;

RETCODE
rCsMapMem(
    char        *sName,                     /* I  -> memory section name */
    ULONGWORD   *pulSize,                   /* O  - size of section (bytes) */
    void        **ppvRetAddr,               /* O  ->-> address where mapped */
    UWORD       uwFlags                     /* I  - flags (specify as 0) */
){
    // unused parameter
    (void)uwFlags;
    
#if defined(NOS) && !defined(SYSV_IPC)
    SERVSTAT    Status ;                    /* service status */

    pulSize++ ; uwFlags++ ;                 /* compiler quiet */
    Status = wNOSCreateMapMem(              /* create and/or map memory */
        sName,                              /* -> name */
        0,                                  /* size in bytes */
        ppvRetAddr,                         /* ->-> return address */
        FALSE                               /* don't create if doesn't exist */
    ) ;
    return(SERVSTAT_TO_RETCODE(Status)) ;   /* yield appropriate return code */
#endif  /* NOS */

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

    Status = sys$mgblsc(                    /* map global section */
        ulInAddr,                           /* inadr */
        ulRetAddr,                          /* retadr */
        0,                                  /* acmode */
        SEC$M_WRT|SEC$M_EXPREG,             /* flags */
        &NameDesc,                          /* gsdnam */
        0,                                  /* ident */
        0                                   /* relpag */
        ) ;
    if ($VMS_STATUS_SUCCESS(Status))  {     /* if mapped successfully */
        *ppvRetAddr = (void *) ulRetAddr[0] ;   /* store address where mapped */
        *pulSize = ulRetAddr[1]-ulRetAddr[0]+1 ;    /*  and size of section */
    }
    return(SERVSTAT_TO_RETCODE(Status)) ;   /* yield appropriate return code */
#endif  /* VMS */

#ifdef SYSV_IPC
    key_t ShMemKey ;
    int   ShMemId ;
    struct shmid_ds ShMemInfo ;
    char sShmName[256] ;

    strcpy(sShmName,pCsCvt->sLockPrefix) ;
    strcat(sShmName,"_SHM_") ;
    strcat(sShmName,sName) ;
    ShMemKey = ftok(sShmName,0) ;
    if (ShMemKey == -1)   {
    return(SERVSTAT_TO_RETCODE(errno)) ;
    }
    ShMemId = shmget(ShMemKey,0,S_IRWXU|S_IRWXG) ;
    if (ShMemId == -1)   {
    return(SERVSTAT_TO_RETCODE(errno)) ;
    }
    *ppvRetAddr = shmat(ShMemId,NULL,0) ;
    if (*ppvRetAddr == (void *)-1)   {
    *ppvRetAddr = NULL ;
    return(SERVSTAT_TO_RETCODE(errno)) ;
    }
    if (pulSize != NULL)   {
    if (shmctl(ShMemId,IPC_STAT,&ShMemInfo) == 0)   {
        *pulSize = ShMemInfo.shm_segsz ;
    }
    else   {
        *pulSize = 0 ;
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }
    }
    return(CS_RETCODE_SUCCESS) ;
#endif   /* SYSV_IPC */
    
#if defined(ARCS_SHMEM_POSIX_4)
    int ShmDesc ;
    ULONGWORD *pulShMem ;
    ULONGWORD ulShMemSize ;
    
#if defined(UNIX_DEBUG)
    printf("In mapmem\n") ;
#endif
    pulSize++ ; uwFlags++ ;                 /* compiler quiet */
    do  {
        ShmDesc = shm_open(sName,O_RDWR,S_IRWXU|S_IRWXG) ;
    } while ((ShmDesc == -1) && (errno == EINTR)) ;
#if defined(UNIX_DEBUG)
printf("shm_open returns %d\n",ShmDesc) ;
#endif
    if (ShmDesc == -1)   {
#if defined(UNIX_DEBUG)
        printf("shm_open failed errno = %d\n",errno) ;
#endif
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }
#if defined(ARCS_POSIX_1)
    vCsSetFileInheritance(ShmDesc,FALSE) ;
#endif
    if ((pulShMem = mmap(0,PAGESIZE,PROT_READ|PROT_WRITE,MAP_SHARED,
        ShmDesc,(long)0)) == MAP_FAILED)   {
        *ppvRetAddr = NULL ;              /* in case MAP_FAILED != NULL */
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }
/*
 * extract the shared memory size from the first longword of what we mapped.
 * then unmap the region and remap with the appropriate size.
 */
    ulShMemSize = *pulShMem ;             /* extract size */
    if (munmap((void *)pulShMem,PAGESIZE) == -1)   {
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }
    if ((pulShMem = mmap(0,ulShMemSize,PROT_READ|PROT_WRITE,MAP_SHARED,
        ShmDesc,(long)0)) == MAP_FAILED)   {
        *ppvRetAddr = NULL ;              /* in case MAP_FAILED != NULL */
    return(SERVSTAT_TO_RETCODE(errno)) ;
    }
    *ppvRetAddr = &pulShMem[1] ;          /* point just beyond length */
#if defined(UNIX_DEBUG)
printf("RetAddr=%p, length %lu\n",*ppvRetAddr,ulShMemSize) ;
#endif
    return(CS_RETCODE_SUCCESS) ;

#endif  /* ARCS_SHMEM_POSIX_4 */

#if defined(WNT)
    HANDLE  Handle ;
    DWORD   Error ;

    Handle = OpenFileMapping(
        FILE_MAP_WRITE,             // access mode (read/write)
        FALSE,                      // inherit flag
        sName                       // name of file-mapping object 
        );  
    if (Handle == NULL)  {          /* we lost */
        return(SERVSTAT_TO_RETCODE(GetLastError())) ;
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
    return(CS_RETCODE_SUCCESS) ;

#endif  /* WNT */
}
