/* CSNEWDEB.H - NEWIO debug interface. */

typedef struct __arcs_csio_debug_tx  { 
    UWORD uwTxId PACKED ; 
    UWORD uwSubTxId PACKED ; 

#define     CSIO_DEBUG_READFLAGS    0
#define     CSIO_DEBUG_WRITEFLAGS   1
#define     CSIO_DEBUG_READXXSB     2
#define     CSIO_DEBUG_WRITEXXXSB   3
#define     CSIO_DEBUG_ENUMOBJECTS  4   /* enumerate all objects */
#define     CSIO_DEBUG_ZEROCOUNT    5   /* zero object counters */
#define     CSIO_DEBUG_COMPIDDEBUG  6   /* old style component debug */
#define     CSIO_DEBUG_USER         7   /* user debug */

    UWORD uwFlags PACKED ; 

#define CS_OBJECT_READ_TRACE        0x0001
#define CS_OBJECT_READ_TRACE_D      0x0002

#define CS_OBJECT_WRITE_TRACE       0x0004
#define CS_OBJECT_WRITE_TRACE_D     0x0008
    CHAR  pcName[1] PACKED ; 

} ARCS_CSIO_DEBUG_TX ; 
