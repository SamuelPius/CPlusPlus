/**
 * builder.h    RTDC message builder.
 *
 *  Created on: 13-Jun-2017
 *      Author: procters
 */

#ifndef BUILDER_H_
#define BUILDER_H_

#include "zcphase2.h"


/****
  Data structures
 */

// the class
typedef struct _builder builder_t;


/****
  Interface
 */

// constructor
builder_t*
builder_new(
    const char* location,
    const char* trxn_num_path
);

// destructor
void
builder_destroy(
    builder_t** p_self
);

// build a transaction message
char*
builder_trxnmsg(
    builder_t* self,
    const char* site,
    trxn_t* trxn,
    const char* state,
    bool blacklisted
);

// build an event message
char*
builder_eventmsg(
    builder_t* self,
    const char* site,
    trxnid_t* id,
    char code,
    zframe_t* state
);

// build a heartbeat message
char*
builder_hbmsg(
    builder_t* self
);

#endif // BUILDER_H_
