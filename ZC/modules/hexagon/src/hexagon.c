/**
 * hexagon.c    HxGN EAM interface module.
 *
 *  Created on: 18-May-2023
 *      Author: procters
 */

#include "zcphase2.h"

#include "action.h"
#include "client.h"
#include "device.h"
#include "event.h"
#include "modulectx.h"
#include "hexagon.h"
#include "params.h"
#include "router.h"


/****
  Data structures
 */

// the class definition
struct _hexagon {
    const char*     location;           // our location
    zsock_t*        pipe;               // the pipe to the application
    client_t*       client;             // the HxGN EAM client
    zhashx_t*       devices;            // records for each device
    params_t*       params;             // the module parameters
};


/****
  Helpers
 */

// normalise a fault code
static char*
s_normalise(
    char** code
){
    // if the current code consists of a single decimal digit
    char* current = *code;
    if (strlen(current) == 1 && isdigit(current[0])) {
        // make a new code, padded with a leading zero
        char* new = zsys_sprintf("0%s", current);

        // free the old code and replace with the new one
        zstr_free(code);
        *code = new;
    }

    // return the code
    return *code;
}

// handle fault detected
static void
s_fault(
    void* receiver,
    event_t* event
){
    // unused parameters
    (void)receiver;

    // extract the fault information
    zmsg_t* msg = event_msg(event);
    char* site = zmsg_popstr(msg);
    char* id = zmsg_popstr(msg);
    char* code = zmsg_popstr(msg);
    char* timestamp_str = zmsg_popstr(msg);
    char* vendor = zmsg_popstr(msg);
    if (!site || !id || !code || !timestamp_str || !vendor) {
        event_set_error(event, "Malformed FAULT_DETECTED message");
        return;
    }

    // form the full device identifier
    hexagon_t* self = receiver;
    char* full_id = zsys_sprintf("%s.%s",
          streq(site, "-")? params_location(self->params): site, id);
    assert(full_id);

    // find the device record
    device_t* device = zhashx_lookup(self->devices, full_id);
    if (!device) {
        // create the device and store it in the map
        device = device_new(full_id, self->params);
        assert(device);
        zhashx_insert(self->devices, full_id, device);
    }

    // process the device fault
    msec_t timestamp = strtoull(timestamp_str, NULL, 10);
    char* fault = zsys_sprintf("%s.%s", vendor, s_normalise(&code));
    zsys_info("[" MODULE_NAME "]: %s: Registering fault %s", full_id, fault);
    device_fault(device, fault, timestamp, self->client);
    zstr_free(&fault);

    // free the received data
    zstr_free(&site);
    zstr_free(&id);
    zstr_free(&full_id);
    zstr_free(&code);
    zstr_free(&timestamp_str);
    zstr_free(&vendor);
}

// handle faults cleared
static void
s_clear(
    void* receiver,
    event_t* event
){
    // unused parameters
    (void)receiver;

    // extract the site/location ID and device name
    zmsg_t* msg = event_msg(event);
    char* site = zmsg_popstr(msg);
    char* id = zmsg_popstr(msg);
    char* code = zmsg_popstr(msg);
    char* timestamp_str = zmsg_popstr(msg);
    char* vendor = zmsg_popstr(msg);
    if (!site || !id || !code || !timestamp_str || !vendor) {
        event_set_error(event, "Malformed FAULT_CLEARED message");
        return;
    }

    // form the full device identifier
    hexagon_t* self = receiver;
    char* full_id = zsys_sprintf("%s.%s",
          streq(site, "-")? params_location(self->params): site, id);
    assert(full_id);

    // find the device record
    device_t* device = zhashx_lookup(self->devices, full_id);
    if (device) {
        // clear the fault
        msec_t timestamp = strtoull(timestamp_str, NULL, 10);
        char* fault = zsys_sprintf("%s.%s", vendor, s_normalise(&code));
        zsys_info("[" MODULE_NAME "]: %s: Clearing fault %s", full_id, fault);
        device_clear(device, fault, timestamp, self->client);
        zstr_free(&fault);
    }

    // free the received data
    zstr_free(&site);
    zstr_free(&id);
    zstr_free(&full_id);
    zstr_free(&code);
    zstr_free(&timestamp_str);
    zstr_free(&vendor);
}


/****
  Implementation
 */

// constructor
hexagon_t*
hexagon_new(
    modulectx_t* ctx
){
    // set the module name
    modulectx_set_name(ctx, MODULE_NAME);

    // load the parameters
    params_t* params = params_new(modulectx_cfg(ctx));
    if (!params)
        return NULL;

    // allocate storage
    hexagon_t* self = zmalloc(sizeof(hexagon_t));
    assert(self);

    // store the parameters
    self->params = params;

    // create the device map
    self->devices = zhashx_new();
    assert(self->devices);
    zhashx_set_destructor(self->devices, (zhashx_destructor_fn*)device_destroy);

    // create the client
    self->client = client_new(self->params);
    assert(self->client);

    // register for messages of interest
    modulectx_register(ctx, "FAULT_DETECTED");
    modulectx_register(ctx, "FAULT_CLEARED");

    // return the new object
    return self;
}

// destructor
void
hexagon_destroy(
    hexagon_t** p_self
){
    hexagon_t* self = *p_self;
    if (self) {
        // destroy the devices
        zhashx_destroy(&self->devices);

        // destroy the client
        client_destroy(&self->client);

        // destroy the parameters
        params_destroy(&self->params);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the module
int
hexagon_run(
    hexagon_t* self,
    zsock_t* pipe
){
    // store the pipe to the application
    self->pipe = pipe;

    // create the reactor
    zloop_t* reactor = zloop_new();
    assert(reactor);

    // create the event router
    router_t* router = router_new();
    assert(router);
    router_add(router, "FAULT_DETECTED", handler_new(s_fault, self));
    router_add(router, "FAULT_CLEARED", handler_new(s_clear, self));

    // receive responses from the client
    client_recv(self->client, reactor);

    // start receiving from the pipe
    router_start(router, pipe, reactor);

    // start the reactor
    zloop_start(reactor);

    // destroy the reactor
    zloop_destroy(&reactor);

    // destroy the event router
    router_destroy(&router);

    // return successfully
    return 0;
}
