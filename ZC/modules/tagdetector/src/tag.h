/**
 * tag.h        A tag.
 *
 *  Created on: 02-Apr-2017
 *      Author: procters
 */

#ifndef TAG_H_
#define TAG_H_

#include "zcphase2.h"


/****
  Data structures
 */

// the class
typedef struct _tag tag_t;


/****
  Interface
 */

// constructor
tag_t*
tag_new(
    tagid_t id,
    int position,
    msec_t detected
);

// constructor for inactive tag
tag_t*
tag_inactive(
    tagid_t id
);

// destructor
void
tag_destroy(
    tag_t** p_self
);

// is the tag active?
bool
tag_active(
    tag_t* self
);

// access the tag ID
tagid_t
tag_id(
    tag_t* self
);

// access the tag detection time
msec_t
tag_detected(
    tag_t* self
);

// access the first seen time
msec_t
tag_first_seen(
    tag_t* self
);

// access the last seen time
msec_t
tag_last_seen(
    tag_t* self
);

// access the tag seen count at a position
int
tag_seen_count(
    tag_t* self,
    int position
);

// update the tag seen count in a position
int
tag_seen(
    tag_t* self,
    int position,
    int count
);

// get the tag centre of gravity
double
tag_cog(
    tag_t* self
);

#endif // TAG_H_
