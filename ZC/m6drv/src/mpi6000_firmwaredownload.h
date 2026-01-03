#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_firmwaredownload.h - MPI6000 firmware download definitions
**************************************************************************
*   Copyright (c) 2006 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains definitions for symbols exported by the
*   mpi6000_firmwaredownload.c module.
*
*+  Revision History:
*        6-Mar-2006         M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _mpi6000_firmwaredownload
#define _mpi6000_firmwaredownload

#define FIRMWARE_DOWNLOAD_STATUS_INACTIVE                   0
#define FIRMWARE_DOWNLOAD_STATUS_REFUSED_NOT_READY          1
#define FIRMWARE_DOWNLOAD_STATUS_REFUSED_BUSY               2
#define FIRMWARE_DOWNLOAD_STATUS_REFUSED_IN_PROGRESS        3
#define FIRMWARE_DOWNLOAD_STATUS_REFUSED_NOT_SUPPORTED      4
#define FIRMWARE_DOWNLOAD_STATUS_STARTED                    5
#define FIRMWARE_DOWNLOAD_STATUS_REQUEST_NEXT_RECORD        6
#define FIRMWARE_DOWNLOAD_STATUS_ERROR_START_TIMEOUT        7
#define FIRMWARE_DOWNLOAD_STATUS_ERROR_INTERRUPTED          8
#define FIRMWARE_DOWNLOAD_STATUS_ERROR_BAD_CHECKSUM         9
#define FIRMWARE_DOWNLOAD_STATUS_ERROR_UNKNOWN              10
#define FIRMWARE_DOWNLOAD_STATUS_COMPLETED                  11


void vStartFirmwareDownload(
    CommandInterface    *pCI,
    FirmwareType        eFirmwareType
) ;

void vStopFirmwareDownload(
    CommandInterface    *pCI
) ;

void vSendNextFirmwareRecordToReader(
    CommandInterface    *pCI
) ;

void vFirmwareDownloadComplete(
    CommandInterface    *pCI
) ;

void vProcessFirmwareData(
    CommandInterface    *pCI,
    ByteString          *pbsMsg
) ;

void vFirmwareDownloadError(
    CommandInterface    *pCI,
    UWORD               uwStatus
) ;

void vSendMaintPortResponse(
    CommandInterface    *pCI,
    CHAR                *sFmtStr,
    void                *pvArg1,
    void                *pvArg2,
    void                *pvArg3
) ;


#endif
