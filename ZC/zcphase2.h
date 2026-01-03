/**
 * zcphase2.h   Data types and common definitions for the Zone
 *              Controller Phase 2 project.
 *
 *  Created on: 29-Jun-2017
 *      Author: procters
 */

#ifndef ZCPHASE2_H_
#define ZCPHASE2_H_

// CZMQ for messaging
#include <czmq.h>

// libconfig for config file parsing
#include <libconfig.h>

// CURL for networking
#include <curl/curl.h>

// jansson for JSON handling
#include <jansson.h>


/****
  Constants
 */

// default admin port for ZC applications
#define DEFAULT_ADMIN_PORT      9000

// device state codes
#define STATECODE_OK            0
#define STATECODE_ERRATIC       1
#define STATECODE_FAIL          2

// stringified device state codes
#define STR(x)                  #x
#define XSTR(x)                 STR(x)
#define STATE_OK                XSTR(STATECODE_OK)
#define STATE_ERRATIC           XSTR(STATECODE_ERRATIC)
#define STATE_FAIL              XSTR(STATECODE_FAIL)


/****
  Base data structures
 */

// millisecond-precision timestamps
typedef int64_t msec_t;

// device IDs
typedef uint16_t device_id_t;

// a device type ID consists of the following fields:
//  - bits  0- 7: lane ID
//  - bits  8-11: device subtype (entry/exit scanner, front/rear camera)
//  - bits 12-15: device type (reader, scanner, camera)
#define DEVICE_LANE_MASK        0x00FF
#define DEVICE_SUBTYPE_MASK     0x0F00
#define DEVICE_TYPE_MASK        0xF000

// extract fields from device ID
#define DEVICE_LANE(x)          ((x) & DEVICE_LANE_MASK)
#define DEVICE_SUBTYPE(x)       ((x) & DEVICE_SUBTYPE_MASK)
#define DEVICE_TYPE(x)          ((x) & DEVICE_TYPE_MASK)

// device types
enum _device_type {
    DEVICE_TYPE_READER          = 0x1000,
    DEVICE_TYPE_SCANNER         = 0x2000,
    DEVICE_TYPE_CAMERA          = 0x3000,
};

// lane IDs
typedef enum _lane_id {
    LANE_LS                     = 0,
    LANE_01                     = 1,
    LANE_12                     = 12,
    LANE_02                     = 2,
    LANE_23                     = 23,
    LANE_03                     = 3,
    LANE_34                     = 34,
    LANE_04                     = 4,
    LANE_45                     = 45,
    LANE_05                     = 5,
    LANE_56                     = 56,
    LANE_06                     = 6,
    LANE_67                     = 67,
    LANE_07                     = 7,
    LANE_78                     = 78,
    LANE_08                     = 8,
    LANE_89                     = 89,
    LANE_09                     = 9,
    LANE_RS                     = 99,
    LANE_NONE                   = -1,
} lane_id_t;

// lane type macros (careful, no error checking!)
#define LANE_IS_SHOULDER(x)     ((x) == LANE_LS || (x) == LANE_RS)
#define LANE_IS_TRAVEL(x)       ((x) > 0 && (x) < 10)
#define LANE_IS_STRADDLE(x)     ((x) > 10 && (x) < 90)
#define LANE_PREV_STRADDLE(x)   ((x) * 11 - 10)
#define LANE_NEXT_STRADDLE(x)   ((x) * 11 + 1)
#define LANE_PREV_TRAVEL(x)     ((x) / 10)
#define LANE_NEXT_TRAVEL(x)     ((x) % 10)

// an event in a lane
typedef struct _laneevt {
    lane_id_t       lane;           // the lane ID
    msec_t          timestamp;      // the timestamp, msec
} laneevt_t;


/****
  Camera-related data structures
 */

// camera types
typedef enum _camera_type {
    CAMERA_TYPE_FRONT           = 0x0100,
    CAMERA_TYPE_REAR            = 0x0200,
} camera_type_t;

// camera device types
enum _camera_device_type {
    DEVICE_TYPE_CAMERA_FRONT    = DEVICE_TYPE_CAMERA | CAMERA_TYPE_FRONT,
    DEVICE_TYPE_CAMERA_REAR     = DEVICE_TYPE_CAMERA | CAMERA_TYPE_REAR,
};

// generate camera ID from lane ID
#define CAMERA_FRONT(x)         ((x) | DEVICE_TYPE_CAMERA_FRONT)
#define CAMERA_REAR(x)          ((x) | DEVICE_TYPE_CAMERA_REAR)


/****
  Scanner-related data structures
 */

// scanner types
typedef enum _scanner_type {
    SCANNER_TYPE_ENTRY          = 0x0100,
    SCANNER_TYPE_EXIT           = 0x0200,
} scanner_type_t;

// scanner device types
enum _scanner_device_type {
    DEVICE_TYPE_SCANNER_ENTRY   = DEVICE_TYPE_SCANNER | SCANNER_TYPE_ENTRY,
    DEVICE_TYPE_SCANNER_EXIT    = DEVICE_TYPE_SCANNER | SCANNER_TYPE_EXIT,
};

// generate scanner ID from lane ID
#define SCANNER_ENTRY(x)        ((x) | DEVICE_TYPE_SCANNER_ENTRY)
#define SCANNER_EXIT(x)         ((x) | DEVICE_TYPE_SCANNER_EXIT)

// scanner outputs
#define SCANNER_OUTPUTS         6

enum _output {
    OUTPUT_1                    = 0x01,
    OUTPUT_2                    = 0x02,
    OUTPUT_3                    = 0x04,
    OUTPUT_4                    = 0x08,
    OUTPUT_5                    = 0x10,
    OUTPUT_6                    = 0x20,
};

// scanner fields
#define SCANNER_FIELDS          6

enum _field {
    FIELD_A                     = 0x01,
    FIELD_B                     = 0x02,
    FIELD_C                     = 0x04,
};

// type to hold a set of scanner field states
typedef uint8_t fields_t;

// structure to hold a set of scanner fields
typedef struct _fieldset {
    device_id_t     scanner;        // the scanner ID
    fields_t        fields;         // the field state
} fieldset_t;

// structure to hold information about a scanner field state change event
typedef struct _fieldevent {
    fieldset_t      state;          // state data
    fields_t        changed;        // what has changed in the state
    msec_t          time;           // event time
} fieldevent_t;

// structure to hold scanner configuration parameters
typedef struct _scancfg {
    int             height;         // scanner height
    int             laneWidth;      // lane width
    double          frequency;      // scan frequency
    double          startAngle;     // starting scan angle
    double          angleInterval;  // scan angle interval
    int             steps;          // number of steps per scan
} scancfg_t;

// structure to hold scanner field configuration parameters
typedef struct _fieldcfg {
    unsigned        mask[SCANNER_FIELDS];
                                    // field masks
} fieldcfg_t;

// enumeration of vehicle types
typedef enum _vehicle_type {
    VEHICLE_UNKNOWN             = 0,
    VEHICLE_MOTORCYCLE          = 1,
    VEHICLE_GENERAL             = 2,
    VEHICLE_OVERHEIGHT          = 3,
    VEHICLE_TRACTOR_TRAILER     = 4
} vehicle_type_t;

// vehicle dimensions produced by the classifier
typedef struct _dims {
    int             width;          // vehicle width, cm
    int             height;         // vehicle height, cm
    vehicle_type_t  type;           // vehicle type/class
} dims_t;


/****
  Reader-related data structures
 */

// generate reader ID from lane ID
#define READER(x)               ((x) | DEVICE_TYPE_READER)

// a tag ID is a 64-bit integer (usually represented as 16 hex digits)
typedef uint64_t tagid_t;

// enumeration of tag flush types
typedef enum _flushtype {
    FLUSH_NONE,                     // not a flushed tag
    FLUSH_EOV,                      // old tag flushed from lane at EOV
    NOTUSED_FLUSH_QFULL,            // not used (queue is now unlimited)
    FLUSH_MAXAGE,                   // very old tag flushed
    FLUSH_BUFFERED,                 // buffered tag flushed
    FLUSH_BLACKLISTED,              // blacklisted tag flushed
    FLUSH_INVALID,                  // invalid tag number flushed
} flushtype_t;

// tag info encapsulates a tag ID and a flush type
typedef struct _taginfo {
    tagid_t         id;             // the tag ID
    flushtype_t     flushType;      // the flush type
} taginfo_t;

// a tag event consists of a lane event and the tag info
typedef struct _tagevt {
    laneevt_t       evt;            // the lane event
    taginfo_t       tag;            // the tag info
} tagevt_t;


/****
  Transaction-related data structures
 */

// a transaction ID consists of the transaction timestamp to 1-second
// precision, and a tick number to ensure transaction IDs are unique
// within a site
typedef struct _trxnid {
    time_t          timestamp;      // the timestamp
    int             tick;           // the tick number
} trxnid_t;

// a transaction consists of a transaction ID, a lane ID, the SOV and
// EOV times, vehicle speed and length, details of any images which were
// captured, vehicle dimensions, and tag information
#define MAX_FRONT_CAPTURES      6   // support up to 6 front captures
typedef struct _trxn {
    trxnid_t        id;             // the transaction ID
    lane_id_t       lane;           // the lane ID
    msec_t          sov;            // the SOV time
    msec_t          eov;            // the EOV time
    int             speed;          // the vehicle speed, km/h
    int             length;         // the vehicle length, cm
    laneevt_t       frontCapturesA[MAX_FRONT_CAPTURES];
                                    // the front image captures, lane A
    laneevt_t       frontCapturesB[MAX_FRONT_CAPTURES];
                                    // the front image captures, lane B
    laneevt_t       rearCaptureA;   // the rear image capture, lane A
    laneevt_t       rearCaptureB;   // the rear image capture, lane B
    dims_t          dims;           // the vehicle dimensions
    taginfo_t       tag;            // the tag information
} trxn_t;


#endif // ZCPHASE2_H_
