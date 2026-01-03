/**
 * arcam.c      Adaptive Recognition camera interface module.
 *
 *  Created on: 23-Mar-2022
 *      Author: procters
 */

#include "zcphase2.h"

#include "arcam.h"
#include "base64.h"
#include "event.h"
#include "handler.h"
#include "modulectx.h"
#include "params.h"
#include "router.h"
#include "sockaddr.h"
#include "trigid.h"


/****
  Data structures
 */

// the class
struct _arcam {
    params_t*           params;         // the camera parameters
    char*               msgType;        // the message type
    CURL*               curl;           // the cURL handle
    zlistx_t*           queue;          // the queue of triggers
};


/****
  Helpers
 */

// write function to discard any responses from the camera
static size_t
s_discard(
    char* ptr,
    size_t size,
    size_t nmemb,
    void* userdata
){
    // unused parameters
    (void)ptr;
    (void)userdata;

    // we took care of all the data
    return size * nmemb;
}

// send a trigger message to the camera
static void
s_do_send_trigger(
    arcam_t* self,
    msec_t timestamp
){
    // create the trigger ID
    lane_id_t lane = params_lane(self->params);
    laneevt_t capture = { lane: lane, timestamp: timestamp };
    trigid_t* id = trigid_new(&capture, params_type(self->params));
    const char* trigid = trigid_str(id);

    // pretend the trigger ID is base64-encoded, and "decode" it; so when
    // the camera base64-encodes it, we'll get the original trigger ID back
    char decoded[32];
    int len = Base64decode(decoded, trigid);

    // escape (i.e. percent-encode) the binary data
    char* data = curl_easy_escape(self->curl, decoded, len);
    assert(data);

    // send the trigger message to the camera
    const char* name = params_name(self->params);
    char* url = zsys_sprintf("http://%s:%d/trigger/swtrigger?sendtrigger=1"
          "&trigger_data=%s&wfilter=1", params_ipaddr(self->params),
          params_port(self->params), data);
    zsys_info("[%s]: Sending trigger message %s", name, trigid);
    zsys_debug("[%s]: URL is %s", name, url);
    curl_easy_setopt(self->curl, CURLOPT_URL, url);
    CURLcode rc = curl_easy_perform(self->curl);
    if (rc != CURLE_OK) {
        // log the error
        zsys_notice("[%s]: Failed to send trigger: %s", name,
            curl_easy_strerror(rc));
    }

    // free the trigger data and the URL
    curl_free(data);
    zstr_free(&url);

    // destroy the trigger ID
    trigid_destroy(&id);
}

// send a delayed trigger
static int
s_send_trigger(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)reactor;
    (void)timer_id;

    // pop the trigger timestamp from the queue
    arcam_t* self = arg;
    msec_t timestamp = (msec_t)zlistx_detach(self->queue, NULL);
    if (timestamp) {
        // send the trigger
        s_do_send_trigger(self, timestamp);
    }
    else {
        // no queued timestamp
        zsys_error("[%s]: No trigger queued", params_name(self->params));
    }

    // return successfully
    return 0;
}

// send a trigger message to the camera
static void
s_trigger(
    void* receiver,
    event_t* event
){
    // receive the trip timestamp
    arcam_t* self = receiver;
    char* timestamp_str = zmsg_popstr(event_msg(event));
    if (!timestamp_str) {
        // malformed message
        char* errmsg = zsys_sprintf("Malformed %s message", self->msgType);
        event_set_error(event, errmsg);
        zstr_free(&errmsg);
        return;
    }

    // if a delay is configured
    msec_t timestamp = strtoll(timestamp_str, NULL, 10);
    if (params_delay(self->params)) {
        // enqueue the trigger timestamp
        zlistx_add_end(self->queue, (void*)timestamp);

        // create a ticket to send the trigger after the delay
        zloop_ticket(event_reactor(event), s_send_trigger, self);
    }
    else {
        // we are triggering immediately - just send the trigger
        s_do_send_trigger(self, timestamp);
    }

    // free the received data
    zstr_free(&timestamp_str);
}

// reboot the camera
static void
s_reboot(
    void* receiver,
    event_t* event
){
    // unused parameters
    (void)event;

    // send the reboot command
    arcam_t* self = receiver;
    const char* name = params_name(self->params);
    char* url = zsys_sprintf("http://%s/setup/exit?retcode=3",
          params_ipaddr(self->params));
    zsys_notice("[%s]: Rebooting...", name);
    curl_easy_setopt(self->curl, CURLOPT_URL, url);
    CURLcode rc = curl_easy_perform(self->curl);
    if (rc != CURLE_OK) {
        // log the error
        zsys_notice("[%s]: Failed to send reboot command: %s", name,
            curl_easy_strerror(rc));
    }

    // free the URL
    zstr_free(&url);
}


/****
  Implementation
 */

// constructor
arcam_t*
arcam_new(
    modulectx_t* ctx
){
    // get the camera parameters
    const config_setting_t* cfg = modulectx_cfg(ctx);
    params_t* params = params_new(cfg);
    if (!params)
        return NULL;

    // allocate storage
    arcam_t* self = zmalloc(sizeof(arcam_t));
    assert(self);

    // set the module name
    const char* name = params_name(params);
    modulectx_set_name(ctx, name);

    // store the parameters
    self->params = params;

    // create the cURL handle
    self->curl = curl_easy_init();
    if (!self->curl) {
        zsys_warning("[%s]: Failed to create cURL handle", name);
        arcam_destroy(&self);
        return NULL;
    }

    // set cURL options
    curl_easy_setopt(self->curl, CURLOPT_WRITEFUNCTION, s_discard);

    // register for TRIGGER messages
    self->msgType = zsys_sprintf("%s_TRIGGER", params_trigger(params));
    modulectx_register(ctx, self->msgType);

    // register for REBOOT messages
    char* reboot_msg = zsys_sprintf("%s_REBOOT", name);
    modulectx_register(ctx, reboot_msg);
    zstr_free(&reboot_msg);

    // return the new object
    return self;
}

// destructor
void
arcam_destroy(
    arcam_t** p_self
){
    arcam_t* self = *p_self;
    if (self) {
        // clean up the cURL handle
        curl_easy_cleanup(self->curl);

        // free the message type
        zstr_free(&self->msgType);

        // destroy the trigger queue
        zlistx_destroy(&self->queue);

        // destroy the camera parameters
        params_destroy(&self->params);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the module
int
arcam_run(
    arcam_t* self,
    zsock_t* pipe
){
    // create the reactor
    zloop_t* reactor = zloop_new();

    // create the router
    router_t* router = router_new();
    router_add(router, self->msgType, handler_new(s_trigger, self));
    const char* name = params_name(self->params);
    char* reboot_msg = zsys_sprintf("%s_REBOOT", name);
    router_add(router, reboot_msg, handler_new(s_reboot, self));
    zstr_free(&reboot_msg);

    // create the trigger queue
    self->queue = zlistx_new();
    assert(self->queue);

    // set the trigger delay
    zloop_set_ticket_delay(reactor, params_delay(self->params));

    // start receiving events from the pipe
    router_start(router, pipe, reactor);

    // start the reactor
    zloop_start(reactor);

    // destroy the router
    router_destroy(&router);

    // destroy the reactor
    zloop_destroy(&reactor);

    // return successfully
    return 0;
}
