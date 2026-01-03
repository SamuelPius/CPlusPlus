/**
 * staticpeermgr.c  Static peer manager.
 *
 *  Created on: 12-Jan-2022
 *      Author: procters
 */

#include "zcphase2.h"

#include "event.h"
#include "modulectx.h"
#include "peer.h"
#include "router.h"


/****
  Constants
 */

#define CFG_ADDR                "addr"
#define CFG_DEFAULT_TIMEOUT     "defaultTimeout"
#define CFG_PEERS               "peers"
#define CFG_LOCATION            "location"
#define CFG_NAME                "name"
#define CFG_PORT                "port"
#define CFG_TIMEOUT             "timeout"

#define DEFAULT_NAME            "ZC"
#define DEFAULT_TIMEOUT         5000


/****
  Data structures
 */

// the class definition
struct _staticpeermgr {
    char*           identity;       // our identity
    msec_t          defaultTimeout; // the default peer timeout
    zhashx_t*       peers;          // the peer nodes
};


/****
  Helpers
 */

// get node identity from configuration
static char*
s_get_identity(
    const config_setting_t* cfg
){
    // get the node name
    const char* name = NULL;
    config_setting_lookup_string(cfg, CFG_NAME, &name);

    // get the node location
    const char* location = NULL;
    config_setting_lookup_string(cfg, CFG_LOCATION, &location);

    // make sure that either name or location is specified
    if (!name && !location)
        return NULL;

    // create the node identity
    return location?
          zsys_sprintf("%s@%s", name? name: DEFAULT_NAME, location):
          strdup(name);
}

// create configured peers
static int
s_create_peers(
    staticpeermgr_t* self,
    const config_setting_t* cfg
){
    // make sure the list of peers is iterable
    if (!config_setting_is_array(cfg) && !config_setting_is_list(cfg)) {
        zsys_warning("[" MODULE_NAME "]: Peer list is not iterable");
        return -1;
    }

    // create container for peers
    self->peers = zhashx_new();
    assert(self->peers);
    zhashx_set_destructor(self->peers, (zhashx_destructor_fn*)peer_destroy);

    // get a list of local interfaces
    ziflist_t* interfaces = ziflist_new();
    assert(interfaces);

    // iterate through the configured peers
    int rc = 0;
    const int num_peers = config_setting_length(cfg);
    for (int i = 0; i < num_peers; ++i) {
        // get the config setting for the peer
        const config_setting_t* peercfg = config_setting_get_elem(cfg, i);
        assert(peercfg);

        // get the mandatory peer IP address
        const char* addr;
        if (!config_setting_lookup_string(peercfg, CFG_ADDR, &addr)) {
            // IP address not specified - give up
            zsys_warning("[" MODULE_NAME "]: No IP address specified "
                  "for peer %d", i);
            rc = -1;
            continue;
        }

        // get the peer identity
        char* identity = s_get_identity(peercfg);
        if (!identity) {
            zsys_warning("[" MODULE_NAME "]: Unable to get identity for "
                  "peer at %s (either name or location must be specified)",
                  addr);
            rc = -1;
            continue;
        }

        // if we have not yet found our own identity
        if (!self->identity) {
            // search for the IP address in our list of interfaces
            const char* ours = ziflist_first(interfaces);
            while (ours && strneq(addr, ziflist_address(interfaces))) {
                // move to the next interface
                ours = ziflist_next(interfaces);
            }

            // if the peer address is ours
            if (ours) {
                // store our identity and move to the next peer
                self->identity = identity;
                continue;
            }
        }

        // get the port number
        int port = DEFAULT_ADMIN_PORT;
        config_setting_lookup_int(peercfg, CFG_PORT, &port);

        // get the timeout
        int timeout = self->defaultTimeout;
        config_setting_lookup_int(peercfg, CFG_TIMEOUT, &timeout);

        // create and store the peer
        char* endpoint = zsys_sprintf("tcp://%s:%d", addr, port);
        assert(endpoint);
        peer_t* peer = peer_new(endpoint, identity, timeout);
        assert(peer);
        zhashx_insert(self->peers, identity, peer);

        // free the peer identity
        zstr_free(&identity);
    }

    // destroy the list of local interfaces
    ziflist_destroy(&interfaces);

    // make sure that we found our own address in the list
    if (!rc && !self->identity) {
        zsys_warning("[" MODULE_NAME "]: Local address not found in "
              "list of peers");
        rc = -1;
    }

    // return the result code
    return rc;
}

// send a message to a peer, or to all peers
static void
s_send_to(
    void* receiver,
    event_t* event
){
    // receive the message and extract the target node
    zmsg_t* msg = event_msg(event);
    char* target = zmsg_popstr(msg);
    if (!target) {
        event_set_error(event, "Malformed SENDTO message");
        return;
    }

    // if we're sending to all peers
    staticpeermgr_t* self = receiver;
    if (streq(target, "ALL")) {
        // iterate through the peers
        peer_t* peer = zhashx_first(self->peers);
        while (peer) {
            // send the message to the peer
            peer_send(peer, event_msg(event), self->identity);

            // move to the next peer
            peer = zhashx_next(self->peers);
        }
    }
    else {
        // find the specified peer
        peer_t* peer = zhashx_lookup(self->peers, target);
        if (peer) {
            // send the message to the peer
            peer_send(peer, event_msg(event), self->identity);
        }
        else {
            // warn about the unknown peer
            zsys_notice("[" MODULE_NAME "]: Unknown peer %s", target);
        }
    }

    // destroy the received data
    zstr_free(&target);
}


/****
  Implementation
 */

// constructor
staticpeermgr_t*
staticpeermgr_new(
    modulectx_t* ctx
){
    // set the module name
    modulectx_set_name(ctx, MODULE_NAME);

    // get the peer configuration
    config_setting_t* cfg = modulectx_cfg(ctx);
    config_setting_t* peers = config_setting_lookup(cfg, CFG_PEERS);
    if (!peers) {
        // no peer configuration - give up
        zsys_warning("[" MODULE_NAME "]: No peer configuration found");
        return NULL;
    }

    // allocate space
    staticpeermgr_t* self = zmalloc(sizeof(staticpeermgr_t));
    assert(self);

    // get the default peer communications timeout
    int timeout = DEFAULT_TIMEOUT;
    config_setting_lookup_int(cfg, CFG_TIMEOUT, &timeout);
    self->defaultTimeout = timeout;

    // create the configured peers
    if (s_create_peers(self, peers) < 0) {
        // peer creation failed - destroy and give up
        staticpeermgr_destroy(&self);
    }
    else {
        // register for SENDTO messages
        modulectx_register(ctx, "SENDTO");
    }

    // return the new object
    return self;
}

// destructor
void
staticpeermgr_destroy(
    staticpeermgr_t** p_self
){
    staticpeermgr_t* self = *p_self;
    if (self) {
        // destroy the peers
        zhashx_destroy(&self->peers);

        // free our identity
        zstr_free(&self->identity);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the peer manager
int
staticpeermgr_run(
    staticpeermgr_t* self,
    zsock_t* pipe
){
    // create the reactor
    zloop_t* reactor = zloop_new();
    assert(reactor);

    // start the peer connections
    peer_t* peer = zhashx_first(self->peers);
    while (peer) {
        // start the peer connection
        peer_start(peer, pipe, reactor);

        // move to the next peer
        peer = zhashx_next(self->peers);
    }

    // create the router
    router_t* router = router_new();
    router_add(router, "SENDTO", handler_new(s_send_to, self));

    // start receiving events from the pipe
    router_start(router, pipe, reactor);

    // start the reactor loop
    zloop_start(reactor);

    // destroy the reactor
    zloop_destroy(&reactor);

    // destroy the router
    router_destroy(&router);

    // return successfully
    return 0;
}
