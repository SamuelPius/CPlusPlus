#ifdef VMS
#include    <descrip.h>         /* descriptor definitions */
#include    <iodef.h>           /* I/O function definitions */
#include    <string.h>
#include    <lnmdef.h>          /* LNM$ definitions */
#include    <psldef.h>          /* PSL$ definitions */
#include    <lib$routines.h>
#include    <unixlib.h>         /* getpid() definition */

#include    "cs.h"

struct item_list_3 {
    short int length ;
    short int code ;
    char *buf_pointer ;
    int *length_pointer ;
} ;

#define EQUIV(_x)  { (sizeof _x)-1,LNM$_STRING,_x,0 }
#define LISTEND()  { 0,0,0,0 }

#ifdef VMS
#pragma message disable (MACROREDEF)
#define DSC$K_DTYPE_T    0
#define DSC$K_CLASS_S    0
#pragma message enable (MACROREDEF)
#else
#define DSC$K_DTYPE_T    0
#define DSC$K_CLASS_S    0
#endif

/*
 * $ DEFINE/TABLE=LNM$PROCESS_DIRECTORY LNM$TEMPORARY_MAILBOX LNM_ARCS
 */
#define TABLE_NAME  "LNM_ARCS"
static $DESCRIPTOR(process_directory,"LNM$PROCESS_DIRECTORY") ;
static $DESCRIPTOR(temporary_mailbox,"LNM$TEMPORARY_MAILBOX") ;
static struct item_list_3 temporary_mailbox_equiv[] = {
  EQUIV(TABLE_NAME),
  LISTEND()
} ;

#define DBG_BUF_SIZE    8                       /* debug buffer size */
static LONGWORD lDebugMbxFlag ;                 /* debug mailbox event flag */
static UWORD uwDebugMbxChannel ;                /* debug mailbox channel */
static char pcDebugBuffer[DBG_BUF_SIZE+1] ;     /* debug read buffer */
static UWORD puwDebugIOSB[4] ;                  /* I/O status for debug read */
extern struct comp_table CompIdTable[] ;        /* component table */

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vDebugMsgAst - Debug message processing AST handler.
**************************************************************************
*
*-  Description:
*       Processes the message received in the debug mailbox and requeues
*       the read.
*
*-  Return Values:
*       None.
*
*-  System dependencies:
*       VMS
**************************************************************************
#endif

static void
vDebugMsgAst(
    void
){
    int     i ;
    struct comp_table *pComp ;              /* -> component table */

    if ((puwDebugIOSB[0]&1) && (puwDebugIOSB[1] == 4))  {
#if defined(VMS)
        if (memcmp(pcDebugBuffer,"exit",4) == 0)  {
            sys$exit(99) ;
        }
#endif
        pComp = CompIdTable ;                   /* -> first component entry */
        for (i=0 ; i<MAX_COMPONENTS ; i++)  {   /* for each component */
            if (strncmp(pComp->sMnemonic,pcDebugBuffer,2) == 0)  {
                switch (pcDebugBuffer[2])  {
                    case 'F':  {
                        pComp->uDbugEntryExit = pcDebugBuffer[3]-'0' ;
                        break ;
                    }
                    case 'C':  {
                        pComp->uDbugComment = pcDebugBuffer[3]-'0' ;
                        break ;
                    }
                    case 'D':  {
                        pComp->uDbugDump = pcDebugBuffer[3]-'0' ;
                        break ;
                    }
                }
                break ;
            }
            pComp++ ;                   /* advance to next component */
        }
    }
    sys$qio(                            /* requeue the read */
        lDebugMbxFlag,                  /* efn */
        uwDebugMbxChannel,              /* channel */
        IO$_READVBLK,                   /* func */
        puwDebugIOSB,                   /* iosb */
        vDebugMsgAst,                   /* astadr */
        0,                              /* astprm */
        pcDebugBuffer,                  /* p1 */
        DBG_BUF_SIZE,                   /* p2 */
        0,0,0,0                         /* p3-p6 */
    ) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vCsInitDebugControl - Initialize external debug control mechanism.
**************************************************************************
*
*-  Description:
*       This function creates a mailbox, assigns a channel to it, and
*       posts a read request to it.  Incoming data is used to affect
*       the dynamic equivalent of the DEBUG and FUNCTIONTRACE records
*       in the configuration file.
*
*-  Return Values:
*       None.
*
*-  System dependencies:
*       VMS
**************************************************************************
#endif

void
vCsInitDebugControl(
    void
){
    SERVSTAT    Status ;                /* system service status */
    static char sPid[] = "CS_xxxxxxxx" ; /* pid string */
    static struct dsc$descriptor MbxName = { sizeof sPid-1,0,0,sPid } ;

    lib$get_ef(&lDebugMbxFlag) ;        /* get an event number */
    if (lDebugMbxFlag < 0)  {           /* if we couldn't */
        return ;                        /* then we lose */
    }
    sprintf(&sPid[3],"%08X",getpid()) ; /* convert pid and store */
    Status = sys$crelnm(                /* redirect LNM$TEMPORARY_MAILBOX */
            &0,                         /* attr */
            &process_directory,         /* tabnam */
            &temporary_mailbox,         /* lognam */
            &PSL$C_SUPER,               /* acmode */
            temporary_mailbox_equiv     /* itmlst */
    ) ;
    Status = sys$crembx(0,&uwDebugMbxChannel,DBG_BUF_SIZE,DBG_BUF_SIZE,
        0xf000,0,&MbxName) ;
    sys$dellnm(&process_directory,&temporary_mailbox,&PSL$C_SUPER) ;
    if (Status&1)  {
        sys$qio(
            lDebugMbxFlag,                  /* efn */
            uwDebugMbxChannel,              /* channel */
            IO$_READVBLK,                   /* func */
            puwDebugIOSB,                   /* iosb */
            vDebugMsgAst,                   /* astadr */
            0,                              /* astprm */
            pcDebugBuffer,                  /* p1 */
            DBG_BUF_SIZE,                   /* p2 */
            0,0,0,0                         /* p3-p6 */
        ) ;
    }
}
#endif  /* VMS */
