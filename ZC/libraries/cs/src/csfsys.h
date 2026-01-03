#define CS_FSYS_CACHE_LOOKUPS 0
#define CS_FSYS_CACHE_WRITES 1
#define CS_FSYS_CACHE_HITS 2
#define CS_FSYS_CACHE_MISSES 3
#define CS_FSYS_DISK_READS 4
#define CS_FSYS_DISK_WRITES 5
#define CS_FSYS_NAMEI_CALLS 6
#define CS_FSYS_OPEN_CALLS 7
#define CS_FSYS_STAT_CALLS 8
#define CS_FSYS_FSTAT_CALLS 9
#define CS_FSYS_READ_CALLS 10
#define CS_FSYS_WRITE_CALLS 11
#define CS_FSYS_CACHE_DELAYED_HITS 12
#define CS_FSYS_METADATA_HITS 13
#define CS_FSYS_METADATA_MISSES 14
#define CS_FSYS_ICACHE_HITS 15
#define CS_FSYS_ICACHE_MISSES 16
#define CS_FSYS_NCACHE_HITS 17
#define CS_FSYS_NCACHE_MISSES 18
#define CS_FSYS_NCACHE_2LONG  19
#define CS_FSYS_NCACHE_NEGHITS 20
#define CS_FSYS_NCACHE_BADHITS 21
#define CS_FSYS_NUM_INODES_USED 22
#define CS_FSYS_MAX_INODES_USED 23
#define CS_FSYS_NUM_INODES 24
#define CS_FSYS_NUM_FILES_USED 25
#define CS_FSYS_MAX_FILES_USED 26
#define CS_FSYS_NUM_FILES 27
#define CS_FSYS_NUM_LOCKS_USED 28
#define CS_FSYS_MAX_LOCKS_USED 29
#define CS_FSYS_NUM_LOCKS 30
#define CS_FSYS_NUM_THREADS_ACTIVE 31
#define CS_FSYS_MAX_THREADS_ACTIVE 32
#define CS_FSYS_NUM_THREADS 33
#define CS_FSYS_NUM_INODES_ALLOCD 34
#define CS_FSYS_NUM_NAMES_ALLOCD 35
#define CS_FSYS_MAX_NAMES 36

#define _CS_FSYS_IRQCOUNT 37

#define _CS_FSYS_N_COUNTERS (_CS_FSYS_IRQCOUNT+16)

typedef struct  {
    ULONGWORD pulCounters[_CS_FSYS_N_COUNTERS] ;
} CS_FSYS_INFO ;

RETCODE
rCsGetFileSystemInfo(
    CS_FSYS_INFO *pInfo
) ;

void
vCsDiffFileSystemInfo(
    CS_FSYS_INFO *pOut,
    CS_FSYS_INFO *pIn1,
    CS_FSYS_INFO *pIn2
) ;

char *
sCsGetFileSystemCounterName(
    ULONGWORD   ulCounter
) ;

void *
pvAllocProcCpuInfo(
    void
) ;

char *
sProcCpuInfo(
    void *pvParam,
    char *sBuffer,
    int iLength
) ;

void
vGetProcCpuInfo(
    void *pvParam
) ;

void
vDiffProcCpuInfo(
    void *pvResult,
    void *pvCpu1,
    void *pvCpu2
) ;
