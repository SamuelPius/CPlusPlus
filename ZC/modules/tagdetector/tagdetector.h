/**
 * tagdetector.h        Tag detector module.
 *
 *  Created on: 27-Mar-2017
 *      Author: procters
 */

#ifndef TAGDETECTOR_H_
#define TAGDETECTOR_H_

#include "../shared/entrypoints.h"

#include "sockaddr.h"


/****
  Constants
 */

// module name
#define MODULE_NAME         "Tag-Detector"


/****
  Interface
 */

// send a message to a reader driver
int
tagdetector_send(
    tagdetector_t* self,
    sockaddr_t* addr,
    const void* msg,
    ssize_t len
);

// handle a new tag
void
tagdetector_new_tag(
    tagdetector_t* self,
    tagid_t id,
    lane_id_t lane,
    msec_t timestamp
);

// handle a new buffered tag
void
tagdetector_new_buffered(
    tagdetector_t* self,
    tagid_t id,
    lane_id_t lane,
    msec_t timestamp
);

// handle a seen tag
void
tagdetector_tag_seen(
    tagdetector_t* self,
    tagid_t tag,
    lane_id_t lane,
    int count
);

// attempt timed correlation
bool
tagdetector_correlate_timed(
    tagdetector_t* self,
    lane_id_t lane,
    trxnid_t* trxn_id
);

// correlate a tag at EOV
void
tagdetector_correlate(
    tagdetector_t* self,
    lane_id_t lane,
    trxnid_t* trxn_id,
    int speed
);

// generate an event
void
tagdetector_event(
    tagdetector_t* self,
    const char* id,
    int state
);

// send a numerical fault code
void
tagdetector_send_fault_code(
    tagdetector_t* self,
    const char* id,
    const char* type,
    int code
);

// send a ZC-defined fault
void
tagdetector_send_fault_zc(
    tagdetector_t* self,
    const char* id,
    const char* type,
    const char* fault
);

#endif // TAGDETECTOR_H_
