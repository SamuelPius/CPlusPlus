/**
 * reader.h     A reader.
 *
 *  Created on: 02-Apr-2017
 *      Author: procters
 */

#ifndef READER_H_
#define READER_H_

#include "zcphase2.h"

#include "drivercfg.h"
#include "params.h"
#include "processmgr.h"
#include "tagdetector.h"


/****
  Data structures
 */

// the class
typedef struct _reader reader_t;


/****
  Interface
 */

// constructor
reader_t*
reader_new(
    lane_id_t lane,
    params_t* params,
    drivercfg_t* drivercfg,
    tagdetector_t* detector,
    processmgr_t* drivers
);

// destructor
void
reader_destroy(
    reader_t** p_self
);

// access the reader ID
const char*
reader_id(
    reader_t* self
);

// send a message to the reader
int
reader_send(
    reader_t* self,
    const void* data,
    ssize_t len
);


// start reporting faults
void
reader_start_reporting_faults(
    reader_t* self
);

// access the reader position
int
reader_position(
    reader_t* self
);

// handle a new tag
void
reader_new_tag(
    reader_t* self,
    tagid_t tag,
    msec_t timestamp
);

// update tag seen count
void
reader_tag_seen(
    reader_t* self,
    int count
);

// handle start-of-vehicle
void
reader_sov(
    reader_t* self,
    trxnid_t* id,
    zloop_t* reactor
);

// handle end-of-vehicle
void
reader_eov(
    reader_t* self,
    int speed,
    zloop_t* reactor
);

// drain the reader buffer
bool
reader_drain(
    reader_t* self,
    int buffered,
    bool buffering
);

// flush a buffered tag
void
reader_flush_buffered(
    reader_t* self,
    tagid_t tag,
    msec_t timestamp
);

// request the next buffered tag
void
reader_next_buffered(
    reader_t* self
);

// handle reader status
void
reader_status(
     reader_t* self,
     int status,
     int reason
);

// handle command failure
void
reader_cmd_failed(
    reader_t* self,
    const char* cmd,
    unsigned txId,
    unsigned reason,
    zloop_t* reactor
);

// handle a correlated tag
void
reader_correlated(
    reader_t* self,
    int seen
);

#endif // READER_H_
