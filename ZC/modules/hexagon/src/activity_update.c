/**
 * activity_update.c        'Update activity' action.
 *
 *  Created on: 07-Jun-2023
 *      Author: procters
 */

#include "zcphase2.h"

#include "action.h"
#include "activity_update.h"
#include "device.h"
#include "json_utils.h"
#include "params.h"
#include "zhttp_shim.h"


/****
  Data structures
 */

// the class definition
struct _activity_update {
    char*           fault;          // the fault
    msec_t          timestamp;      // the timestamp
};


/****
  Helpers
 */

// set the user defined fields
static void
s_set_user_defined_fields(
    activity_update_t* self,
    json_t* obj,
    bool yearAsUtc
){
    // create the UserDefinedFields object
    json_t* udfs = json_object();
    assert(udfs);

    // create and add the UDFDATE02 (repair time) object
    json_set_timestamp(udfs, "UDFDATE02", self->timestamp, yearAsUtc);

    // create and add the (string, not Boolean!!) UDFCHKBOX01 (cleared) field
    json_object_set_new(udfs, "UDFCHKBOX01", json_string("true"));

    // set the UserDefinedFields object under the base object
    json_object_set_new(obj, "UserDefinedFields", udfs);
}

// build the HTTP request
static zhttp_request_t*
s_build(
    activity_update_t* self,
    device_t* device,
    params_t* params,
    char **id
){
    // make sure we have a work order
    const char* workorder = device_workorder(device);
    if (!workorder)
        return NULL;

    // get the activity for the fault
    activity_t* activity = device_activity(device, self->fault);
    if (!activity) {
        // just log and ignore the fault clear notification
        zsys_info("[" MODULE_NAME "]: %s: Fault %s already cleared",
              device_id(device), self->fault);
        return NULL;
    }

    // create the request body
    json_t* body = json_object();
    assert(body);

    // create the ACTIVITYID object
    json_t* activity_id = json_create_activity_id(
          params_organisation(params), workorder,
          activity_code(activity));
    assert(activity_id);

    // set the ACTIVITYID object in the body
    json_object_set_new(body, "ACTIVITYID", activity_id);

    // create and add the UserDefinedFields object
    bool year_as_utc = params_year_as_utc(params);
    s_set_user_defined_fields(self, body, year_as_utc);

    // create and add the record ID field
    int record_id = activity_record_id(activity);
    json_object_set_new(body, "recordid", json_integer(record_id));

    // create the parent ID
    char* parent_id = zsys_sprintf("%s#%s", workorder,
          params_organisation(params));
    assert(parent_id);

    // encode the parent ID
    char* parent_id_encoded = curl_easy_escape(NULL, parent_id, 0);
    assert(parent_id_encoded);

    // create the URL
    char* url = zsys_sprintf("workorders/%s/activities/%d",
          parent_id_encoded, activity_code(activity));
    assert(url);

    // create the content
    char* content = json_dumps(body, 0);
    assert(content);

    // create the request
    zhttp_request_t* request = zhttp_request_new();
    assert(request);

    // configure the request - request takes ownership of content
    zhttp_request_set_method(request, "PATCH");
    zhttp_request_set_url(request, url);
    zhttp_request_set_content(request, &content);

    // free the URL and parent ID strings
    zstr_free(&url);
    curl_free(parent_id_encoded);
    zstr_free(&parent_id);

    // destroy the JSON body
    json_decref(body);

    // create the action ID
    *id = zsys_sprintf("%s/%s/%s/Clear", device_id(device), workorder,
          self->fault);

    // return the request
    return request;
}

// destructor
static void
s_destroy(
    activity_update_t** p_self
){
    activity_update_t* self = *p_self;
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
activity_update_new(
    const char* fault,
    msec_t timestamp
){
    // allocate storage
    activity_update_t* self = zmalloc(sizeof(activity_update_t));
    assert(self);

    // store the parameters
    self->fault = strdup(fault);
    assert(self->fault);
    self->timestamp = timestamp;

    // create the action - takes ownership of this object
    return action_new(ACTION_ACTIVITY_UPDATE, self,
          (request_builder_fn*)s_build, (details_destructor_fn*)s_destroy);
}

// get the fault
const char*
activity_update_fault(
    activity_update_t* self
){
    return self->fault;
}
