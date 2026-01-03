/* DSERVER.H - Debug server definitions. */

#define TX_SHUTDOWN CS_TX_SHUTDOWN
#define DSMSG_TEXT              0
#define DSMSG_ENCAP_IPC         1
#define DSMSG_SEND_MSG_STATUS   2
#define DSMSG_SEND_TEXT_FILE    3
#define DSMSG_SEND_BINARY_FILE  4
#define DSMSG_FILE_OPEN_STATUS  5
#define DSMSG_SENDING_FILE_DATA 6
#define DSMSG_FILE_DOWNLOAD_COMPLETE     7
#define DSMSG_SEND_IPC          8
#define DSMSG_ENCAP_VDIO        9

typedef struct  {
    UWORD uwFunc PACKED ;
} DSMSG_HDR ;

typedef struct  {
    DSMSG_HDR Hdr PACKED ;
    char sName[MH_SIZE_DEST_NAME] PACKED ;
    char sMsg[1] PACKED ;
} DSMSG_SEND_IPC_T ;

