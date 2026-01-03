/**
 * activity_create.c        'Create an activity' action.
 *
 *  Created on: 07-Jun-2023
 *      Author: procters
 */

#include "zcphase2.h"

#include "action.h"
#include "activity_create.h"
#include "device.h"
#include "json_utils.h"
#include "params.h"
#include "zhttp_shim.h"


/****
  Data structures
 */

// the class definition
struct _activity_create {
    char*           fault;          // the fault
    msec_t          timestamp;      // the timestamp
};


/****
  Helpers
 */

// set the user defined fields
static void
s_set_user_defined_fields(
    activity_create_t* self,
    json_t* obj,
    bool yearAsUtc
){
    // create the UserDefinedFields object
    json_t* udfs = json_object();
    assert(udfs);

    // set the fault code under UserDefinedFields
    json_object_set_new(udfs, "UDFCHAR01", json_string(self->fault));

    // create and add the UDFDATE01 (failure time) object
    json_set_timestamp(udfs, "UDFDATE01", self->timestamp, yearAsUtc);

    // set the UserDefinedFields object under the base object
    json_object_set_new(obj, "UserDefinedFields", udfs);
}

// build the HTTP request
static zhttp_request_t*
s_build(
    activity_create_t* self,
    device_t* device,
    params_t* params,
    char** id
){
    // make sure we have a work order
    const char* workorder = device_workorder(device);
    if (!workorder)
        return NULL;

    // check if the fault is already registered
    activity_t* activity = device_activity(device, self->fault);
    if (activity) {
        // just log and ignore the fault notification
        zsys_info("[" MODULE_NAME "]: %s: Fault %s already registered "
              "(activity %d)", device_id(device), self->fault,
              activity_code(activity));
        return NULL;
    }

    // create the request body
    json_t* body = json_object();
    assert(body);

    // create the ACTIVITYID object
    json_t* activity_id = json_create_activity_id(
          params_organisation(params), workorder,
          device_next_activity_code(device));
    assert(activity_id);

    // create and add the ACTIVITYNOTE field
    json_t* description = json_sprintf("%s: fault %s detected",
          device_id(device), self->fault);
    json_object_set_new(activity_id, "ACTIVITYNOTE", description);

    // set the ACTIVITYID object in the body
    json_object_set_new(body, "ACTIVITYID", activity_id);

    // create and add the ACTIVITYSTARTDATE and ACTIVITYENDDATE objects
    bool year_as_utc = params_year_as_utc(params);
    json_set_date(body, "ACTIVITYSTARTDATE", self->timestamp, year_as_utc);
    json_set_date(body, "ACTIVITYENDDATE", self->timestamp, year_as_utc);

    // create and add the UserDefinedFields object
    s_set_user_defined_fields(self, body, year_as_utc);

    // create and add the recordid field
    json_object_set_new(body, "recordid", json_integer(0));

    // create the content
    char* content = json_dumps(body, 0);
    assert(content);

    // create the request
    zhttp_request_t* request = zhttp_request_new();
    assert(request);

    // configure the request - request takes ownership of content
    zhttp_request_set_method(request, "POST");
    zhttp_request_set_url(request, "workorders/activities");
    zhttp_request_set_content(request, &content);

    // destroy the JSON body
    json_decref(body);

    // create the action ID
    *id = zsys_sprintf("%s/%s/%s/Create", device_id(device), workorder,
          self->fault);

    // return the request
    return request;
}

// destructor
static void
s_destroy(
    activity_create_t** p_self
){
    activity_create_t* self = *p_self;
    if (self) {
        // free the fault
        zstr_free(&self->fault);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}


/****
  Implementation
 */

// constructor
action_t*
activity_create_new(
    const char* fault,
    msec_t timestamp
){
    // allocate storage
    activity_create_t* self = zmalloc(sizeof(activity_create_t));
    assert(self);

    // store the fault and timestamp
    self->fault = strdup(fault);
    self->timestamp = timestamp;

    // create the action - takes ownership of this object
    return action_new(ACTION_ACTIVITY_CREATE, self,
          (request_builder_fn*)s_build, (details_destructor_fn*)s_destroy);
}

// get the fault
const char*
activity_create_fault(
    activity_create_t* self
){
    return self->fault;
}

// get the timestamp
msec_t
activity_create_timestamp(
    activity_create_t* self
){
    return self->timestamp;
}
