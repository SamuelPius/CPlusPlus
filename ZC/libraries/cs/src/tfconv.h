#include    <stdio.h>

#ifdef QNX
#include    <sys/types.h>
#include    <unistd.h>
#include    <sys/uio.h>
#endif

#ifdef VMS
#include    <file.h>
#include <unixio.h>
#define tell(x)    lseek((x),0L,SEEK_CUR)
#endif

#include <string.h>
#include "cs.h"
#include "csintrnl.h"

#ifdef WNT
#include <io.h>
#endif

#include "tptxdef.h"
extern CS_CVT *pCsCvt;          /* common services impure data root */
#include "mhintrnl.h"
#include "mhtfmint.h"
#include "mhtfmint.p"

#ifdef QNX
#define TF_BUF_SIZE 100000
#else
#define TF_BUF_SIZE 2048000
#endif

typedef struct {
    ULONGWORD    ulLastSeqInTF;       /* Last expected squence number */
    BOOLEAN      bDoneWithRlink ;     /* continue processing on Rlink */
    MH_RLINK_STATUS *pLink ; 
} ARRAY  ;

extern ARRAY *gpArray ; 
extern int      gActiveScans ;

extern char *gsRlinkFile ;
extern char *gsTf ;
extern char *gsCpf1 ;
extern char *gsCpf2 ;

extern time_t gtUtcStartTime ;
extern time_t gtUtcEndTime ;
    
extern UCHAR gucStartMonth  ;
extern UCHAR gucStartDay ;
extern UWORD guwStartYear ;
extern UCHAR gucStartHour ;
extern UCHAR gucStartMin  ;
extern UCHAR gucStartSec  ;
extern UCHAR gucEndMonth  ;
extern UCHAR gucEndDay ;
extern UWORD guwEndYear ;
extern UCHAR gucEndHour ;
extern UCHAR gucEndMin ;
extern UCHAR gucEndSec ;

extern FILE *gOutfp ;
extern char *gsOutFile ;

#define SIZE_OF_ARRAY 20000
#define ARRAY_OFFSET(_a,_b)  (_a + (_b - 1)) 
/*
 * Prototypes
 */
int CheckandUpdateStates ( MH_STATUS *pMh , LONGWORD lLoc );
LONGWORD Main ( void );
RETCODE SetupArray ( void );
RETCODE rGetTimes ( void );
RETCODE rGetUCHARFromConfig( char *sKeyword, UCHAR *pucValue ) ;
TF_POSITION GetStartPos ( void );
void SetActiveScans ( void );
int msg_init( void ) ;
int msg_send( MH_STATUS *msg ) ;
int tfscan( int tf, ULONGWORD  startpos, ULONGWORD endpos,int (*dotrans)(MH_STATUS *,ULONGWORD) ) ;

int iDayFirstSundayAprilGivenYear( int iYear )  ;
int iDayLastSundayOctoberGivenYear( int iYear )  ;
void usage() ;

BOOLEAN
bCsItIsHomeDLST2(
    struct tm *pHomeTime    /* I  -> to Home date/time struct */
)  ;
RETCODE rMhTfmCpfOpen(char *sCpfName,OPEN_MODE eOpenMode) ;
