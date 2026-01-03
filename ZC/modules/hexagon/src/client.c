/**
 * client.c     HxGN EAM client.
 *
 *  Created on: 12-Jun-2023
 *      Author: procters
 */

#include "zcphase2.h"

#include "action.h"
#include "client.h"
#include "device.h"
#include "zhttp_shim.h"


/****
  Data structures
 */

// the class definition
struct _client {
    zhttp_client_t* client;         // the HTTP client
    params_t*       params;         // the module parameters
};

// structure to hold client, action, and device, for retrying
struct _retry {
    client_t*       self;
    action_t*       action;
    device_t*       device;
};


/****
  Helpers
 */

// timer function to retry an action
static int
s_do_retry(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)reactor;
    (void)timer_id;

    // retry the action
    struct _retry* retry = arg;
    client_send(retry->self, retry->action, retry->device);

    // free the retry data
    free(retry);

    // return successfully
    return 0;
}

// schedule a retry
static void
s_retry(
    client_t* self,
    action_t* action,
    device_t* device,
    msec_t delay,
    zloop_t* reactor
){
    // create a retry object to store the request details
    struct _retry* retry = zmalloc(sizeof(struct _retry));
    retry->self = self;
    retry->device = device;
    retry->action = action;

    // schedule the retry
    zloop_timer(reactor, delay, 1, s_do_retry, retry);
}

// receive responses from the HTTP client
static int
s_recv(
    zloop_t* reactor,
    zsock_t* src,
    void* arg
){
    // unused parameters
    (void)src;

    // create the response object
    zhttp_response_t* response = zhttp_response_new();
    assert(response);

    // receive the response
    client_t* self = arg;
    void* device = NULL;
    void* action = NULL;
    int rc = zhttp_response_recv(response, self->client, &device, &action);
    assert(device);
    assert(action);

    // check for a transport error
    const char* id = action_id(action);
    if (rc) {
        // if it was a timeout
        if (errno == ETIMEDOUT) {
            // log the error and retry immediately
            zsys_notice("[" MODULE_NAME "]: %s: PROBLEM: Timed out, "
                  "retrying", id);
            client_send(self, action, device);
        }
        else {
            // log the error
            msec_t timeout = params_timeout(self->params);
            zsys_notice("[" MODULE_NAME "]: %s: PROBLEM: Failed: "
                  "%s(%d): will retry in %d seconds", id,
                  curl_easy_strerror(rc), rc, timeout / 1000);

            // schedule a retry after the configured timeout
            s_retry(self, action, device, timeout, reactor);
        }
    }
    else {
        // check for a server error
        int status = zhttp_response_status_code(response);
        if (status >= 500) {
            // log the error
            msec_t delay = params_retry_delay(self->params);
            zsys_notice("[" MODULE_NAME "]: %s: PROBLEM: Server error %d: "
                  "will retry in %d seconds", id, status, delay / 1000);

            // optionally log the error message
            const char* content = zhttp_response_content(response);
            if (content && params_log_messages(self->params)) {
                zsys_info("[" MODULE_NAME "]: %s: Error message: %s",
                      id, content);
            }

            // schedule a retry after a short delay
            s_retry(self, action, device, delay, reactor);
        }
        else {
            // otherwise process the response
            device_process_response(device, response, self);
        }
    }

    // destroy the response
    zhttp_response_destroy(&response);

    // return successfully
    return 0;
}


/****
  Implementation
 */

// constructor
client_t*
client_new(
    params_t* params
){
    // allocate storage
    client_t* self = zmalloc(sizeof(client_t));
    assert(self);

    // store the parameters
    self->params = params;

    // create the HTTP client
    self->client = zhttp_client_new(false);
    assert(self->client);

    // return the new object
    return self;
}

// destructor
void
client_destroy(
    client_t** p_self
){
    client_t* self = *p_self;
    if (self) {
        // destroy the HTTP client
        zhttp_client_destroy(&self->client);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// send a request
int
client_send(
    client_t* self,
    action_t* action,
    device_t* device
){
    // build the request - return immediately if we have nothing to send
    zhttp_request_t* request = action_build_request(action, device,
          self->params);
    if (!request)
        return -1;

    // log the request
    const char* content = zhttp_request_content(request);
    zsys_info("[" MODULE_NAME "]: %s: Sending %s request to %s",
          action_id(action), zhttp_request_method(request),
          zhttp_request_url(request));
    if (content && params_log_messages(self->params)) {
        // log the request content
        zsys_info("[" MODULE_NAME "]: %s: Content: %s", action_id(action),
              content);
    }

    // send the request
    msec_t timeout = params_timeout(self->params);
    int rc = zhttp_request_send(request, self->client, timeout, device, action);
    assert(!rc);

    // destroy the request
    zhttp_request_destroy(&request);

    // return successfully
    return 0;
}

// receive responses
void
client_recv(
    client_t* self,
    zloop_t* reactor
){
    zsock_t* sock = zactor_sock((zactor_t*)self->client);
    zloop_reader(reactor, sock, s_recv, self);
}
