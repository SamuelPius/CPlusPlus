/*  FILE CSEXTERN.P 
 *  
 *  Description:  This file contains the prototypes for the CS functions
 *                that are referenced from outside CS itself.  The
 *                prototypes for the modules that are internal to CS are
 *                in another file CSINTRNL.P.
 *
 */

TIME_OFFSETS CsBuildDLSTTzEmbedded( char cTimeZoneOffset, BOOLEAN bIsDLST ) ;

BOOLEAN bCsItIsUSDLST( time_t  UTCCalendarTime ) ;

BOOLEAN bCsItIsHomeDLST( time_t UTCCalendarTimeNow, 
                         INT16 wTimeZoneOffsetHours )  ;

time_t CsUTCCalTimeLastUSDLSTChange( time_t  UTCCalendarTime  )  ;

int iDayFirstSundayAprilGivenYear( int iYear )  ;
int iDayLastSundayOctoberGivenYear( int iYear )  ;

BOOLEAN
bCsItIsHomeDLST2(
    struct tm *pHomeTime    /* I  -> to Home date/time struct */
)  ;


void vCsFixTime( CS_TIME_T *pTimeData1, CS_TIME_T *pTimeData2 )  ;

TIME_OFFSETS CsGetDLSTTz( void ) ;

void vCsGetTime( CS_TIME_T *pCsTimeData ) ;

void vCsGetHighResTime( CS_HIGHRES_TIME_T *pTime ) ;

time_t CsGetLocalTime(time_t *pTime);

time_t CsGetUTCTime( void ) ;

BOOLEAN bCsObserveDLSTAtHome( void ) ;

RETCODE rCsSetSystemTimeClock( CS_TIME_T *pTimeData )  ;

RETCODE rCsTimeServicesInit( void ) ; 

RETCODE rCsUpdateTimeServices( CS_TIME_T *pTimeData, BOOLEAN bUpdateTime, 
                   BOOLEAN bObserveHomeDLST) ;

RETCODE rCsUpdateTimeServDLSTTz( TIME_OFFSETS DLSTTz ) ;

/* CSBAUD.C */

RETCODE rCsSetBaud(
    CS_FILE fDevice,
    ULONGWORD   ulBaud
) ;


/* CSCANTIM.C */

RETCODE rCsCancelTimer ( ULONGWORD ulTimerId );

/* CSCFGCL.C  */

void vCsConfigClose ( void );

/* CSCFGFK.C  */

RETCODE rCsConfigFindKey ( CHAR *sKey , PARSED_STRING *pString );

/* CSCFGGF.C  */

RETCODE rCsConfigGetFirst ( CHAR *sKey , PARSED_STRING *pString );

/* CSCFGGN.C */

RETCODE rCsConfigGetNext ( void );

/* CSCFGOP.C */

RETCODE rCsConfigOpen ( void );

/* CSCFGRD.C */

RETCODE rCsConfigRead ( PARSED_STRING *pString );
RETCODE rCsConfigReadParsed(
    PARSED_STRING *pString,             /* IO pointer to parsed string
                                           structure                    */ 
    void (*vParser)(
        PARSED_STRING *pParsedString ,
        const CHAR *cString , const CHAR *cWhiteChars )
) ;

/* CSCFGRO.C */

RETCODE rCsConfigReadOffset ( PARSED_STRING *pParsedString , fpos_t ulOffSet );

/* CSCLREVT.C */

RETCODE rCsClearEvent ( UWORD uwEvent );

/* CSCREMEM.C */

RETCODE rCsCreateMapMem ( char *sName , ULONGWORD ulSize , void **ppvRetAddr , UWORD uwProt , UWORD uwFlags );

  /* CSDEBUG.C;1 */
void vCsFunctionEnter ( COMP_ID ciCompId , const CHAR *sFunctionName , 
                        const CHAR *sModuleName , int iLineNum );
void vCsFunctionExit  ( COMP_ID ciCompId , const CHAR *sFunctionName , 
            RETCODE rRetCode , int iLineNum );
void vCsDump          ( COMP_ID ciCompId , const CHAR *sComment , 
            void *pvMemory , INT16 wLength );
void vCsDebugComment  ( COMP_ID ciCompId , const CHAR *sFileName , 
            int iLineNum , INT16 wMessageID, CHAR *sComment , ... );
void vCsLogPrintF(char *sFmt,...) ;

/* CSDEQLCK.C */

RETCODE rCsDequeLock ( LOCK_STATUS *pLockStatus );

/* CSDGET.C */

CHAR *sCsDateGet ( CHAR *sDate );
CHAR *sCsGetFormattedHighresTime( CHAR *sDate );
  
void
vCsTimeTToLocalTimeT(
    CS_LOCAL_TIME_T   *pTime,
    time_t  Time
) ;

void
vCsHighresTimeTToLocalTimeT(
    CS_LOCAL_TIME_T *pTime,
    CS_HIGHRES_TIME_T *pHTime
) ;

char *
sCsFormatLocalTimeT(
    char *sTime,
    CS_LOCAL_TIME_T *pTime
) ;

/* CSENQLCK.C */

RETCODE rCsEnqueLock ( char *sName , LOCK_STATUS *pLockStatus , CS_LOCK_MODE LockMode , LONGWORD lFlags , BOOLEAN bBlocking , UWORD uwEventFlg );

/* CSFREEVT.C */

RETCODE rCsFreeEventNumber ( UWORD uwEventNumber );

/* CSGDEST.C */

DESTID CsGetDestId ( CHAR *sName );

/* CSGETEVT.C */

RETCODE rCsGetEventNumber ( UWORD *puwEventNumber );

/* CSGETTID.C */

CHAR *sCsGetTaskId ( void );

/* CSGMAXPR.C */

COUNT CsGetMaxPriority ( DESTID DestId );

/* CSGTEXT.C */

CHAR *sCsTextGet ( TEXT_ID TextId );

/* CSINIT.C */

RETCODE rCsInit ( void );
void vCsInit ( void ) ;

/* CSIOCLOS.C */

RETCODE rCsIoClose ( CS_FILE filenum );

/* CSIOCNTL.C */

RETCODE rCsIoControl ( CS_FILE filenum , UWORD uwFunctionCode , ULONGWORD ulParam1 , void *pvArg );

/* CSIOERR.C */

int iCsIoFEof ( CS_FILE filenum );
int iCsIoFError ( CS_FILE filenum );

/* CSIOFPF.C */

RETCODE rCsIoFPrintf ( CS_FILE filenum , const CHAR *sFormat , ...);

/* CSIOGETS.C */

CHAR *sCsIoFGets ( CHAR *sBuffer , INT16 wMaxLength , CS_FILE filenum );

/* CSIOOPEN.C */

CS_FILE CsIoOpen ( CHAR *sFileName , OPEN_MODE eOpenMode , UWORD uwFlags );
RETCODE rCsIoOpen ( CHAR *sFileName , OPEN_MODE eOpenMode , UWORD uwFlags,
    CS_FILE *) ;

CS_FILE CsTranslateFileName ( CHAR *sFileName , CHAR **psTranslation ,
                              UWORD *uwFileType );

/* CSIOREAD.C */

RETCODE rCsIoRead ( P_VOID pvBuffer , size_t size , size_t icount , 
                    size_t *ocount , CS_FILE filenum );

/* CSIOREN.C */
RETCODE rCsIoRename( CHAR * , CHAR * ) ;

/* CSIORM.C */
RETCODE rCsIoRemove( CHAR * ) ;

/* CSIOWRIT.C */

RETCODE rCsIoWrite ( const P_VOID pvBuffer , size_t size , size_t icount , size_t *ocount , CS_FILE filenum );

/* CSLOCKID.C */

ULONGWORD ulCsReturnLockId ( LOCK_STATUS *pLockStatus );

/* CSMAPMEM.C */

RETCODE rCsMapMem ( char *sName , ULONGWORD *pulSize , void **ppvRetAddr , UWORD uwFlags );

/* CSMEM.C */

P_VOID pvCsMemAlloc ( size_t stNumBytes , CHAR *cCallerFileName , int iLineNum );
P_VOID pvCsClrAlloc ( size_t stNumBytes , CHAR *cCallerFileName , int iLineNum );
P_VOID pvCsMemRealloc ( P_VOID pvOldAlloc , size_t stNumBytes , CHAR *cCallerFileName , int iLineNum );
void vCsMemFree ( P_VOID pvAlloc , CHAR *cCallerFileName , int iLineNum );
void vCsMemStatReport ( void );

    /* CSMSGPUT.C */
RETCODE rCsMsgPut ( INT16 wMessageId , const CHAR *sControl , ...);
RETCODE rCsLogRetcodeMsg(int iCompId,RETCODE rc,char *sMsg) ;

    /* CSOPNWR.C */
RETCODE rCsIoOpenWithRetry ( const char *sOpenPath , const OPEN_MODE eOpenMode , const UWORD uwRetryMax , const UWORD uwRetrySleepSecs , CS_FILE *pFileIndex , UWORD uwFlags );

    /* CSPASSWD.C */
RETCODE rCsSetPassword( char *sComputerName, char *sUserName, 
                        char *sOldPassword, char *sNewPassword );
/* CSPNGRSP.C */
RETCODE rCsSendPingResponse( void );

    /* CSQINSHI.C */
void vCsQInsHeadInt ( QUEUE *pListHead, QUEUE *pNewEntry );

    /* CSQINSTI.C */
void vCsQInsTailInt ( QUEUE *pListHead , QUEUE *pNewEntry );

    /* CSQREMHI.C */
BOOLEAN bCsQRemHeadInt ( QUEUE *pListHead , QUEUE **ppEntry );

    /* CSRETCODE.C */
CHAR *sCsReason( RETCODE rRetCode ) ;
CHAR *sCsStatus( RETCODE rRetCode ) ;

    /* CSSETEVT.C */
RETCODE rCsSetEvent ( UWORD uwEvent );

    /* CSSETIMR.C */
RETCODE rCsSetTimer ( UWORD uwEvent , ULONGWORD ulNumTicks , ULONGWORD ulTimerId );
RETCODE
rCsSetHighResTimer(
    UWORD       uwEvent,                        /* I  - event  */
    CS_HIGHRES_TIME_T *pTime,                   /* I -> time information */
    ULONGWORD   ulTimerId,                      /* I  - timer ID */
    int         iFlags
) ;

    /* CSSSTORC.C */
RETCODE rCsServStatToRetCode ( SERVSTAT Status );

    /* CSSTR.C */
CHAR *sCsBlankStrip ( CHAR *cString , INT16 wWhichBlanks );
CHAR *sCsBlankPad ( CHAR *cString , int iLength );
BOOLEAN bCsStrIsWhite ( CHAR *cStr );
CHAR *sCsStrnCpy ( CHAR *cTarget , const CHAR *cSource , INT16 wSize );
void vCsStringParse ( PARSED_STRING *pParsedString , const CHAR *cString , const CHAR *cWhiteChars );
CHAR *sCsStrToUpper ( CHAR *cString );
CHAR *sCsStrToLower ( CHAR *cString );
BOOLEAN bCsStrMatch ( CHAR *cStr1 , CHAR *cStr2 );
BOOLEAN bCsStrNMatch ( CHAR *cStr1 , CHAR *cStr2, int iLen );
char *sCsStrClone ( char **psStr1 , char *sStr2 );
void *pvCsAllocateOrDie(size_t size) ;
void *pvCsReAllocateOrDie(size_t size,void *old) ;

char * sCsScanToken(
    CHAR  **psOut,          /* O ->-> destination to copy token to */
    const CHAR *in,         /* I -> string to scan */
    const CHAR **ppNewIn,   /* O -> pointer to delimiting character */
    const CHAR *sDelimiters,/* I -> set of characters that delimit token */
    const CHAR *sStringDelimiter
) ;

char * sCsScanQuotedToken(
    CHAR *out,                          /* destination to copy token to */
    const CHAR *in,                     /* string to scan */
    const CHAR **ppNewIn,               /* output pointer to delimiting character */
    const CHAR *sDelimiters             /* set of characters that delimit token */
) ;

void vCsExtendedParse(
    PARSED_STRING *pParStr,
    const CHAR *sConfigLine,
    const CHAR *sDelimiters,
    const CHAR *sStringDelimiter
) ; 

void vCsExtendedStringParse(
    PARSED_STRING *pParStr,
    const CHAR *sConfigLine,
    const CHAR *sDelimiters
) ;

void vCsPrintQuotedTokenBinary( 
    CHAR        *sOut,
    const CHAR  *sIn,
    ULONGWORD   ulInSize,
    ULONGWORD   ulMaxChars
) ;

    /* CSSYSCAL.C */
RETCODE rCsSystemProcess ( const CHAR *sProcessName , CHAR *sControl , ...);

    /* CSTERM.C */
void vCsTerm ( void );

    /* CSTOKEN.C */
RETCODE rCsTokenVoteSetup ( CS_TOKEN_VOTE *pTokens , PARSED_STRING *pParString , const char *sKeyword , const INT16 wMaxTokensExpected , const BOOLEAN *pbRequiredToken );
RETCODE rCsTokenToWORDData ( const INT16 wTokenIndex , CS_TOKEN_VOTE *pTokens , PARSED_STRING *pParString , INT16 *pwTokenValueTaker , const INT16 wDefaultValue , const INT16 wRangeLow , const INT16 wRangeHigh , const BOOLEAN bAllowZero );
RETCODE rCsTokenToBOOLEANData ( const INT16 wTokenIndex , CS_TOKEN_VOTE *pTokens , PARSED_STRING *pParString , BOOLEAN *pbTokenValueTaker , const BOOLEAN bDefaultValue );
RETCODE rCsTokenToSTRINGData ( const INT16 wTokenIndex , CS_TOKEN_VOTE *pTokens , PARSED_STRING *pParString , char *sTokenValueTaker , const char *sDefaultValue , const INT16 wMaxStringLength );

    /* CSWTEVT.C */
RETCODE rCsWaitEvents ( UWORD uwEvent1 , ...);

    /* CSSETREP.C */
void vCsSetReply(void) ;

    /* CSGUAR.C */
RETCODE rCsGuaranteedFenceBump(CS_TIME_T *pTimeStamp, BOOLEAN bPropagate);

    /* CSDUP.C */
RETCODE rCsDupCsFile ( CS_FILE *pDup , CS_FILE Source );
RETCODE rCsWaitEventsMask ( ULONGWORD ulEventMask ) ;
RETCODE rCsWaitEventsMaskP ( ULONGWORD *pulEventMask ) ;
void vCsYield(void) ;
void vCsQueueInit(QUEUE *) ;

    /* CSCRC16.C  */
UWORD uwCsCRC16 ( UCHAR *pucbuffer , LONGWORD lLength , UWORD uwAcc );
RETCODE rCsTranslateFileName(CHAR *sSourceFileName, CHAR **psTargetFileName,  
                             UWORD   *uwTargetFileType );

    /* CSCRC32.C */
ULONGWORD ulCheckSum32(UCHAR *pucBuffer,ULONGWORD ulLength) ;
ULONGWORD ulCheckSum32Continue(UCHAR *pucBuffer,ULONGWORD ulLength,ULONGWORD crc) ;

    /* CSEVTHAN.C */
RETCODE rCsEventInit(void) ;
void vCsEventEnableWait(UWORD uwEvent) ;
void vCsEventDisableWait(UWORD uwEvent) ;
void vCsEventWaitRoutine(UWORD uwEvent,RETCODE (*rRoutine)(void *pvParam),
                         void *pvParam) ;
RETCODE rCsEventWaitAndDispatch(void) ;

    /* CSDSKUSE.C */
RETCODE rCsGetDiskSpaceInfo(char *sDisk,ULONGWORD *pulTotalBlocks,
                            ULONGWORD *pulFreeBlocks) ;

RETCODE rCsReadTCP37Time(CS_FILE,CS_TIME_T *) ;
RETCODE rCsGetFileCreateTime( CHAR *sFileName,  time_t *pTimeData ) ;

/* CSSPAWN.C */

RETCODE rCsSpawnCommand( char *sCommand, CS_FILE fStdin, CS_FILE fStdout,
                         CS_FILE fStderr, UWORD   uwCompletionEvent,
                         ULONGWORD *pulProcessId, RETCODE *pProcStatus,
                         BOOLEAN bWait ) ;

void vCsDebugRegister(char *,DEBUGVAR_T **) ;
RETCODE rCsDebugAttachMem(char *,ULONGWORD,LOCK_STATUS *,void **) ;
/*
 * miscellaneous MH-related prototypes.
 */
RETCODE rMhTfmMain(void) ;
RETCODE rMhNetTalker(void) ;
RETCODE rMhInit(void) ;
RETCODE rMhTfmMain(void) ;
RETCODE rMhTfmCreate(void) ;
RETCODE rMhTfmReset(void) ;
RETCODE rMhTfmSyncRequest(void *,size_t,
    RETCODE (*rUserGetRLink)(void *,int,MH_RLINK_SYNC_INFO *)) ;
RETCODE rCsGuaranteedRetransmit(DESTID,DESTID,ULONGWORD) ;


  /* MHTFSRCH.C */

RETCODE  rMhTfmSyncRequest( void *pvSearchData, size_t  stNumRLinks, 
         RETCODE (*rUserGetRLink)(void *,int,MH_RLINK_SYNC_INFO *) );

/* CSFLOAT.C */

void
vCsDoubleToFloatNumber(
    double Double,
    CS_FLOAT_NUMBER *pFloatNumber
) ;

double
dCsFloatNumberToDouble(
    CS_FLOAT_NUMBER *pFloatNumber
) ;

/* CSLOFOPN.C */

void vCsFileInheritance(BOOLEAN bInherit) ;
