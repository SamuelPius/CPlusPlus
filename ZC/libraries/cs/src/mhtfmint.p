/* MHTFMINT.P - TFM internal prototypes. */

RETCODE     rMhAmLoop(void);
RETCODE     rMhTfmLoop(void);
RETCODE     rRespondToAm(MHAM_OPERATION AmOp);

ULONGWORD ulCheckSum32(UCHAR *ucBuffer,ULONGWORD ulLength);
RETCODE rMhAmRetransmit(void);
RETCODE rRespondTo (
    DESTID      Dest,       /* I  DESTID to receive */
    UWORD       uwResponse  /* I  Operation enum */
) ;

RETCODE rCheckPoint(void);
RETCODE rWriteWordToFile(CS_FILE FileHandle,LONGWORD lLoc,UWORD uwWord);
void ShowRLink(MH_RLINK_STATUS *p);
void ShowCheckPoint(void);
RETCODE rMhTfmOpen(OPEN_MODE eOpenMode);
MH_RLINK_STATUS *pFindRLink(DESTID SrcID, DESTID DestId);
RETCODE rMarkEndOfTransactionFile(void) ;
RETCODE rMhTfmReadMessageHeader(LONGWORD lLoc,MH_STATUS *pMessageHeader) ;
RETCODE rMhTfmBuildRLinkIndex(void) ;
RETCODE rMhTfmCpfOpen(char *sCpfName,OPEN_MODE eOpenMode) ;
