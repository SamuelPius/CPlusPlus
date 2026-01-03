/**
 * activity.c   HxGN EAM activity for a fault.
 *
 *  Created on: 12-Jun-2023
 *      Author: procters
 */

#include "zcphase2.h"

#include "activity.h"


/****
  Data structures
 */

// the class definition
struct _activity {
    char*           fault;          // the fault
    int             code;           // the activity code
    int             recordId;       // the record ID
};


/****
  Implementation
 */

// constructor
activity_t*
activity_new(
    const char* fault,
    int code
){
    // allocate storage
    activity_t* self = zmalloc(sizeof(activity_t));
    assert(self);

    // store the fault and activity code
    self->fault = strdup(fault);
    self->code = code;

    // return the new object
    return self;
}

// destructor
void
activity_destroy(
    activity_t** p_self
){
    activity_t* self = *p_self;
    if (self) {
        // free the fault
        zstr_free(&self->fault);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// get the fault
const char*
activity_fault(
    activity_t* self
){
    return self->fault;
}

// get the activity code
int
activity_code(
    activity_t* self
){
    return self->code;
}

// get the record ID
int
activity_record_id(
    activity_t* self
){
    return self->recordId;
}

// set the record ID
void
activity_set_record_id(
    activity_t* self,
    int recordId
){
    self->recordId = recordId;
}
