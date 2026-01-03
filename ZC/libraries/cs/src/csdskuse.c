/* CSDSKUSE.C - Disk Usage. */

#include "cs.h"
#include "csintrnl.h"

#if defined(__QNX4__)
#include <fcntl.h>
#include <sys/types.h>
#include <sys/disk.h>
#endif

RETCODE
rCsGetDiskSpaceInfo(
    char        *sDiskName,
    ULONGWORD   *pulTotalBlocks,                                       
    ULONGWORD   *pulFreeBlocks
){
#if defined(__QNX4__)
#define GENERATED
    int     File ;
    int     Status ;

    File = open(sDiskName,O_RDONLY) ;   /* open up the disk */
    if (File != -1)  {                  /* if we opened it */
        Status = disk_space(File,(long *)pulFreeBlocks,
            (long *)pulTotalBlocks) ;
        close(File) ;
        if (Status != -1)  {
            return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED)) ;
        }
    }
    return(SERVSTAT_TO_RETCODE(errno)) ;

#endif

#if !defined(GENERATED)

    // unused parameters
    (void)sDiskName;

    *pulTotalBlocks = *pulFreeBlocks = 100 ;
    return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_UNSPECIFIED)) ;

#endif

}
