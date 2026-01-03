/**
 * statemgr.c   Receives, caches, and publishes state data, in the
 *              style of the server side of the Clone pattern described
 *              in Chapter 5 of the 0MQ guide.
 *
 *  Created on: 22-Nov-2016
 *      Author: procters
 */

#include <czmq.h>

#include "servercfg.h"
#include "statemgr.h"


/****
  Data structures
 */

// the class
typedef struct _statemgr {
    zhash_t*        state;              // the collection of state
    zsock_t*        publisher;          // the update publisher
    int             seq;                // the current sequence number
} statemgr_t;


/****
  Helpers
 */

// free a zframe
static void
s_free_zframe(
    void* arg
){
    zframe_t* self = arg;
    zframe_destroy(&self);
}


/****
  Implementation
 */

// constructor
statemgr_t*
statemgr_new(
    servercfg_t* cfg
){
    // allocate storage
    statemgr_t* self = zmalloc(sizeof(statemgr_t));
    assert(self);

    // create the state map
    self->state = zhash_new();
    assert(self->state);

    // create the publisher and configure TCP keepalive
    self->publisher = zsock_new(ZMQ_PUB);
    assert(self->publisher);
    zsock_set_tcp_keepalive(self->publisher, 1);
    zsock_set_tcp_keepalive_idle(self->publisher, servercfg_keepalive_intvl(cfg));
    zsock_set_tcp_keepalive_intvl(self->publisher, servercfg_keepalive_intvl(cfg));
    zsock_set_tcp_keepalive_cnt(self->publisher, servercfg_keepalive_cnt(cfg));

    // bind the publisher
    const char* endpoints = servercfg_state_endpoints(cfg);
    if (zsock_attach(self->publisher, endpoints, true) < 0) {
        zsys_warning("Failed to bind to %s: %m", endpoints);
        statemgr_destroy(&self);
        return NULL;
    }
    else
        zsys_notice("State publisher listening at %s", endpoints);

    // return the new object
    return self;
}

// destructor
void
statemgr_destroy(
    statemgr_t** p_self
){
    statemgr_t* self = *p_self;
    if (self) {
        // destroy the publisher
        zsock_destroy(&self->publisher);

        // destroy the state map
        zhash_destroy(&self->state);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// update state
void
statemgr_update(
    statemgr_t* self,
    const char* key,
    zframe_t** value
){
    // if the value is unchanged, just destroy the new value
    zframe_t* current = zhash_lookup(self->state, key);
    if (zframe_eq(*value, current)) {
        zframe_destroy(value);
        return;
    }

    // update the cached value
    zhash_update(self->state, key, *value);
    zhash_freefn(self->state, key, s_free_zframe);

    // increment the current sequence number and send the update
    zsock_send(self->publisher, "sf4", key, *value, ++self->seq);
}

// create a snapshot of the state data
zmsg_t*
statemgr_snapshot(
    statemgr_t* self,
    const char* prefix
){
    // create the snapshot message
    zmsg_t* msg = zmsg_new();
    zmsg_addstr(msg, "SNAPSHOT");

    // add the key-value pairs
    zframe_t* value = zhash_first(self->state);
    while (value) {
        // if we haave a prefix, ensure the key matches
        const char* key = zhash_cursor(self->state);
        if (!prefix || strncmp(key, prefix, strlen(prefix)) == 0) {
            // append the key and value to the message
            zframe_t* value_copy = zframe_dup(value);
            zmsg_addstr(msg, key);
            zmsg_append(msg, &value_copy);
        }

        // move to next value
        value = zhash_next(self->state);
    }

    // add the end token and sequence number
    zmsg_addstr(msg, "SNAPSHOT_END");
    zmsg_addstrf(msg, "%d", self->seq);

    // return the snapshot message
    return msg;
}
