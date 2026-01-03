/**
 * activity_get.c        'Get activity' action.
 *
 *  Created on: 07-Jun-2023
 *      Author: procters
 */

#include "zcphase2.h"

#include "action.h"
#include "activity.h"
#include "activity_get.h"
#include "device.h"
#include "zhttp_shim.h"


/****
  Data structures
 */

// the class definition
struct _activity_get {
    char*           fault;          // the fault
};


/****
  Helpers
 */

// build the HTTP request
static zhttp_request_t*
s_build(
    activity_get_t* self,
    device_t* device,
    params_t* params,
    char** id
){
    // make sure we have a work order
    const char* workorder = device_workorder(device);
    if (!workorder)
        return NULL;

    // get the activity for the fault
    activity_t* activity = device_activity(device, self->fault);
    if (!activity)
        return NULL;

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

    // create the request
    zhttp_request_t* request = zhttp_request_new();
    assert(request);

    // configure the request
    zhttp_request_set_method(request, "GET");
    zhttp_request_set_url(request, url);

    // free the URL and parent ID strings
    zstr_free(&url);
    curl_free(parent_id_encoded);
    zstr_free(&parent_id);

    // create the action ID
    *id = zsys_sprintf("%s/%s/%s/Get", device_id(device), workorder,
          self->fault);

    // return the request
    return request;
}

// destructor
static void
s_destroy(
    activity_get_t** p_self
){
    activity_get_t* self = *p_self;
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
activity_get_new(
    const char* fault
){
    // allocate storage
    activity_get_t* self = zmalloc(sizeof(activity_get_t));
    assert(self);

    // store the parameters
    self->fault = strdup(fault);
    assert(self->fault);

    // create the action - takes ownership of this object
    return action_new(ACTION_ACTIVITY_GET, self,
          (request_builder_fn*)s_build, (details_destructor_fn*)s_destroy);
}

// get the fault
const char*
activity_get_fault(
    activity_get_t* self
){
    return self->fault;
}
