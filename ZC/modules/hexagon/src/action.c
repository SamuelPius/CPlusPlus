/**
 * action.c     An action to be performed on HxGN EAM.
 *
 *  Created on: 07-Jun-2023
 *      Author: procters
 */

#include "zcphase2.h"

#include "action.h"
#include "device.h"
#include "params.h"
#include "zhttp_shim.h"


/****
  Data structures
 */

// the class definition
struct _action {
    char*                   id;         // the action ID
    action_type_t           type;       // the action type
    void*                   details;    // the action details
    request_builder_fn*     builder;    // HTTP request builder function
    details_destructor_fn*  destructor; // destructor for details
    response_handler_fn*    onSuccess;  // success handler function
    response_handler_fn*    onFailure;  // failure handler function
};


/****
  Helpers
 */

// custom initialisation for the curl object
static void
s_init(
    CURL* curl,
    void* arg
){
    // set the username and password
    params_t* params = arg;
    curl_easy_setopt(curl, CURLOPT_USERNAME, params_username(params));
    curl_easy_setopt(curl, CURLOPT_PASSWORD, params_password(params));
}


/****
  Implementation
 */

// constructor
action_t*
action_new(
    action_type_t type,
    void* details,
    request_builder_fn* builder,
    details_destructor_fn* destructor
){
    // allocate storage
    action_t* self = zmalloc(sizeof(action_t));
    assert(self);

    // store the parameters
    self->type = type;
    self->details = details;
    self->builder = builder;
    self->destructor = destructor;

    // return the new object
    return self;
}

// destructor
void
action_destroy(
    action_t** p_self
){
    action_t* self = *p_self;
    if (self) {
        // destroy the details
        if (self->destructor)
            (self->destructor)(&self->details);

        // free the ID
        zstr_free(&self->id);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// get the action type
action_type_t
action_type(
    action_t* self
){
    return self->type;
}

// get the action ID
const char*
action_id(
    action_t* self
){
    return self->id;
}

// get the action details
void*
action_details(
    action_t* self
){
    return self->details;
}

// get the success handler function
response_handler_fn*
action_success_handler(
    action_t* self
){
    return self->onSuccess;
}

// set the success handler function
void
action_set_success_handler(
    action_t* self,
    response_handler_fn* handler
){
    self->onSuccess = handler;
}

// get the failure handler function
response_handler_fn*
action_failure_handler(
    action_t* self
){
    return self->onFailure;
}

// set the failure handler function
void
action_set_failure_handler(
    action_t* self,
    response_handler_fn* handler
){
    self->onFailure = handler;
}

// build an HTTP request to perform the action
zhttp_request_t*
action_build_request(
    action_t* self,
    device_t* device,
    params_t* params
){
    // build the request
    zstr_free(&self->id);
    zhttp_request_t* request = (self->builder)(self->details, device,
          params, &self->id);
    if (!request)
        return NULL;

    // configure the request
    zhttp_request_set_init(request, s_init, params);
    zhttp_request_set_content_type(request, "application/json");

    // prepend the base URL
    char* url = zsys_sprintf("%s/%s", params_base_url(params),
          zhttp_request_url(request));
    zhttp_request_set_url(request, url);
    zstr_free(&url);

    // add the tenant and organisation headers
    zhash_t* headers = zhttp_request_headers(request);
    assert(headers);
    zhash_insert(headers, "tenant", (void*)params_tenant(params));
    zhash_insert(headers, "organization", (void*)params_organisation(params));

    // return the request
    return request;
}
