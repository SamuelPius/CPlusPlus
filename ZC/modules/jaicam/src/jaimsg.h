/**
 * jaimsg.h     JAI EN camera message structure.
 *
 *  Created on: 11-Jul-2017
 *      Author: procters
 */

#ifndef JAIMSG_H_
#define JAIMSG_H_

#include "trigid.h"


/****
  Constants
 */

// max message data length (Manual_LC_to_EN_v6_13g_160612A0.pdf p21)
#define MAX_MSG_DATA_LEN    512

// message sources (Manual_LC_to_EN_v6_13g_160612A0.pdf p21)
enum _source {
    SOURCE_EN               = 0x10,     // the EN camera
    SOURCE_LC               = 0x20,     // the lane controller
};

// message types (Manual_LC_to_EN_v6_13g_160612A0.pdf p22)
enum _msg {
    MSG_ERROR               = 0x01,     // error message
    MSG_DATA_RDY            = 0x02,     // data ready message
    MSG_TRIGGER             = 0x04,     // trigger message
    MSG_SEND_DATA           = 0x05,     // send data message
    MSG_DEL_DATA            = 0x06,     // delete data message
    MSG_CONFIG              = 0x07,     // config message
    MSG_STATUS              = 0x08,     // status message
    MSG_FTP                 = 0x0D,     // FTP message
    MSG_TRIG_DATAID_ASSOC   = 0x16,     // trig/data assoc message
};

// error states (Manual_LC_to_EN_v6_13g_160612A0.pdf p30)
enum _error_state {
    STATE_ONETIME           = 1,        // one-time error
    STATE_PRESENT           = 2,        // latched error present
    STATE_CLEARED           = 3,        // latched error cleared
};

// image data types (Manual_LC_to_EN_v6_13g_160612A0.pdf p50)
enum _data_type {
    DATA_TYPE_JPEG          = 7,        // JPEG image data
};

// data deletion ranges (Manual_LC_to_EN_v6_13g_160612A0.pdf p53)
enum _delete_range {
    DELETE_ONE              = 1,        // delete specified data
    DELETE_ALL              = 2,        // delete all data
    DELETE_OLDER            = 3,        // delete older data
    DELETE_ALREADY_SENT     = 4,        // delete if already sent
};

// config items
enum _config_item {
    CONFIG_BOOT             = 103,      // boot options
};

// boot options (Manual_LC_to_EN_v6_13g_160612A0.pdf p66)
enum _boot_option {
    BOOT_REBOOT             = 3,        // reboot
    BOOT_SOURCE             = 4,        // boot source
};

// boot sources (Manual_LC_to_EN_v6_13g_160612A0.pdf p66)
enum _boot_source {
    BOOTSOURCE_DEBUG        = 1,        // get code from TFTP
    BOOTSOURCE_NORMAL       = 2,        // use flash code
    BOOTSOURCE_UPDATE       = 3,        // get from TFTP and save
};

// status items (Manual_LC_to_EN_v6_13g_160612A0.pdf p76)
enum _status_item {
    STATUS_ERROR            = 202,      // latched error status
};

// FTP configuration options (Manual_LC_to_EN_v6_13g_160612A0.pdf p84)
enum _ftp_config_option {
    FTPCFG_ENABLE           = 2,        // enable/disable FTP
};

// Enable FTP transmit modes (Manual_LC_to_EN_v6_13g_160612A0.pdf p87)
enum _ftp_enable {
    FTPXMIT_DISABLE         = 1,        // disable FTP
    FTPXMIT_ENABLE          = 2,        // enable FTP
    FTPXMIT_ENABLE_DEL      = 3,        // enable FTP and delete
};


/****
  Data structures

  :NOTE: All integers are big-endian, so it's necessary to apply
         ntohl()/ntohs() to convert to the host representation.
 */

// store current alignment setting and disable alignment/padding
#pragma pack(push,1)

// message header (Manual_LC_to_EN_v6_13g_160612A0.pdf p21)
typedef struct _jai_hdr {
    uint32_t        imglen;             // image data length
    uint16_t        msglen;             // message data length
    uint8_t         command;            // command
    uint8_t         source;             // source
} jai_hdr_t;

// generic message - large enough to hold any message type (excl image data)
typedef struct _jai_msg {
    jai_hdr_t       hdr;                // the message header
    byte            data[MAX_MSG_DATA_LEN]; // the message data
} jai_msg_t;

// error message (Manual_LC_to_EN_v6_13g_160612A0.pdf p30)
typedef struct _jai_error {
    jai_hdr_t       hdr;                // the message header
    uint8_t         code;               // the error code
    uint8_t         state;              // the error state
    uint32_t        timestamp;          // the timestamp
    uint16_t        msec;               // timestamp milliseconds
    uint8_t         datalen;            // optional data length
    byte            data;               // first byte of optional data
} jai_error_t;

// data ready message (Manual_LC_to_EN_v6_13g_160612A0.pdf p39)
typedef struct _jai_data_rdy {
    jai_hdr_t       hdr;                // the message header
    uint8_t         idsize;             // the trig/data ID size
    byte            id[TRIGID_SIZE];    // the trig/data ID
    uint8_t         seq;                // the image sequence number
    uint8_t         type;               // the image data type
    uint32_t        timestamp;          // the timestamp
    uint16_t        msec;               // timestamp milliseconds
} jai_data_rdy_t;

// trig/data ID assoc message (Manual_LC_to_EN_v6_13g_160612A0.pdf p44)
typedef struct _jai_trig_dataid_assoc {
    jai_hdr_t       hdr;                // the message header
    uint8_t         state;              // the association state
    uint8_t         type;               // the trigger type
    uint32_t        timestamp;          // the timestamp
    uint16_t        msec;               // timestamp milliseconds
} jai_trig_dataid_assoc_t;

// trigger message (Manual_LC_to_EN_v6_13g_160612A0.pdf p48)
typedef struct _jai_trigger {
    jai_hdr_t       hdr;                // the message header
    uint8_t         mode;               // the trigger mode
    uint8_t         idsize;             // the trig/data ID size
    byte            id[TRIGID_SIZE];    // the trig/data ID
} jai_trigger_t;

// trigger ack message (Manual_LC_to_EN_v6_13g_160612A0.pdf p49)
typedef struct _jai_trigger_ack {
    jai_hdr_t       hdr;                // the message header
    uint8_t         error;              // the error code
    uint8_t         idsize;             // the trig/data ID size
    byte            id[TRIGID_SIZE];    // the trig/data ID
    uint32_t        timestamp;          // the timestamp
    uint16_t        msec;               // timestamp milliseconds
} jai_trigger_ack_t;

// send data message (Manual_LC_to_EN_v6_13g_160612A0.pdf p50)
typedef struct _jai_send_data {
    jai_hdr_t       hdr;                // the message header
    uint8_t         idsize;             // the trig/data ID size
    byte            id[TRIGID_SIZE];    // the trig/data ID
    uint8_t         seq;                // the image sequence number
    uint8_t         type;               // the data type
} jai_send_data_t;

// send data ack message (Manual_LC_to_EN_v6_13g_160612A0.pdf p51)
typedef struct _jai_send_data_ack {
    jai_hdr_t       hdr;                // the message header
    uint8_t         error;              // the error code
    uint8_t         idsize;             // the trig/data ID size
    byte            id[TRIGID_SIZE];    // the trig/data ID
    uint8_t         seq;                // the image sequence number
    uint8_t         type;               // the data type
    uint32_t        timestamp;          // the timestamp
    uint8_t         presence;           // the presence status
    uint8_t         auxsize;            // the auxiliary data size
    uint16_t        auxwidth;           // the auxiliary data width
    uint16_t        auxheight;          // the auxiliary data height
    // variable     auxdata;            // auxiliary data - not sent
    uint32_t        datasize;           // the data size
    byte            data;               // the first byte of the data
} jai_send_data_ack_t;

// delete data message (Manual_LC_to_EN_v6_13g_160612A0.pdf p53)
typedef struct _jai_del_data {
    jai_hdr_t       hdr;                // the message header
    uint8_t         range;              // the range of data to delete
    uint8_t         idsize;             // the trig/data ID size
    byte            id[TRIGID_SIZE];    // the trig/data ID
    uint8_t         seq;                // the image sequence number
    uint8_t         type;               // the data type
} jai_del_data_t;

// delete data ack message (Manual_LC_to_EN_v6_13g_160612A0.pdf p54)
typedef struct _jai_del_data_ack {
    jai_hdr_t       hdr;                // the message header
    uint8_t         error;              // the error code
} jai_del_data_ack_t;

// config message (Manual_LC_to_EN_v6_13g_160612A0.pdf p55)
typedef struct _jai_config {
    jai_hdr_t       hdr;                // the message header
    uint8_t         item;               // the item to be configured
    uint32_t        value;              // the new value
} jai_config_t;

// status message (Manual_LC_to_EN_v6_13g_160612A0.pdf p76)
typedef struct _jai_status {
    jai_hdr_t       hdr;                // the message header
    uint8_t         nitems;             // the number of items requested
    uint8_t         item;               // the first item
} jai_status_t;

// status ack message (Manual_LC_to_EN_v6_13g_160612A0.pdf p76)
typedef struct _jai_status_ack {
    jai_hdr_t       hdr;                // the message header
    uint8_t         item;               // the status item
    uint32_t        value;              // the status item value
} jai_status_ack_t;

// Enable FTP message (Manual_LC_to_EN_v6_13g_160612A0.pdf p84/87)
typedef struct _jai_ftp_enable {
    jai_hdr_t       hdr;                // the message header
    uint8_t         option;             // the config option
    uint8_t         transmit;           // the status item value
} jai_ftp_enable_t;

// restore previous alignment setting
#pragma pack(pop)

#endif // JAIMSG_H_
