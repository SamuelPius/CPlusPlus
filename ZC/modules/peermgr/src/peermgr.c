/**
 * peermgr.c    Peer manager.
 *
 *  Created on: 18-Aug-2020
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

#define CFG_PORT                "port"
#define CFG_ADMIN_PORT          "adminPort"
#define CFG_TIMEOUT             "timeout"

#define DEFAULT_PORT            9999
#define DEFAULT_TIMEOUT         5000


/****
  Data structures
 */

// the class definition
struct _peermgr {
    char            node[HOST_NAME_MAX];    // our node name
    zsock_t*        pipe;           // the pipe to the application
    int             beaconPort;     // the beacon port
    int             adminPort;      // the application admin port
    msec_t          timeout;        // the peer communications timeout
    zactor_t*       beacon;         // the beacon
    zhashx_t*       peers;          // the peer nodes
};


/****
  Helpers
 */

// receive a broadcast from a peer node beacon
static int
s_recv(
    zloop_t* reactor,
    zsock_t* src,
    void* arg
){
    // receive the peer IP address and node identifier
    char* ipaddr;
    char* node;
    if (zsock_recv(src, "ss", &ipaddr, &node) < 0)
        return -1;

    // find the hostname/port separator - ignore if not present
    char* sep = strchr(node, ':');
    if (!sep)
        return 0;

    // separate the port from the node name and generate the endpoint
    *sep = '\0';
    char* endpoint = zsys_sprintf("tcp://%s:%s", ipaddr, sep + 1);
    assert(endpoint);

    // check if we have a record of this peer node
    peermgr_t* self = arg;
    peer_t* peer = zhashx_lookup(self->peers, node);
    if (!peer) {
        // create and store the new peer
        peer = peer_new(node, endpoint, self->timeout, self->pipe, reactor);
        assert(peer);
        zhashx_insert(self->peers, node, peer);
    }
    else {
        // update the peer
        peer_update(peer, endpoint, reactor);
    }

    // free the received data and the endpoint
    zstr_free(&ipaddr);
    zstr_free(&node);
    zstr_free(&endpoint);

    // flush the socket
    zsock_flush(src);

    // return successfully
    return 0;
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
    peermgr_t* self = receiver;
    if (streq(target, "ALL")) {
        // iterate through the peers
        peer_t* peer = zhashx_first(self->peers);
        while (peer) {
            // send the message to the peer
            peer_send(peer, event_msg(event), self->node);

            // move to the next peer
            peer = zhashx_next(self->peers);
        }
    }
    else {
        // find the specified peer
        peer_t* peer = zhashx_lookup(self->peers, target);
        if (peer) {
            // send the message to the peer
            peer_send(peer, event_msg(event), self->node);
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
peermgr_t*
peermgr_new(
    modulectx_t* ctx
){
    // allocate space
    peermgr_t* self = zmalloc(sizeof(peermgr_t));
    assert(self);

    // set the module name
    modulectx_set_name(ctx, MODULE_NAME);

    // create container for peers
    self->peers = zhashx_new();
    assert(self->peers);
    zhashx_set_destructor(self->peers, (zhashx_destructor_fn*)peer_destroy);

    // get the beacon port
    const config_setting_t* cfg = modulectx_cfg(ctx);
    self->beaconPort = DEFAULT_PORT;
    config_setting_lookup_int(cfg, CFG_PORT, &self->beaconPort);

    // get the application admin port
    self->adminPort = DEFAULT_ADMIN_PORT;
    config_setting_lookup_int(cfg, CFG_ADMIN_PORT, &self->adminPort);

    // get the peer communications timeout
    int timeout = DEFAULT_TIMEOUT;
    config_setting_lookup_int(cfg, CFG_TIMEOUT, &timeout);
    self->timeout = timeout;

    // create the beacon
    self->beacon = zactor_new(zbeacon, NULL);
    assert(self->beacon);

    // configure the beacon
    if (zsock_send(self->beacon, "si", "CONFIGURE", self->beaconPort) < 0) {
        // beacon configuration failed - give up
        zsys_warning("[" MODULE_NAME "]: Failed to configure beacon "
              "on port %d", self->beaconPort);
        peermgr_destroy(&self);
        return NULL;
    }

    // receive the IP address string
    char* ipaddr = zstr_recv(self->beacon);
    assert(ipaddr);

    // convert the string to an IP address
    struct sockaddr_in addr = { sin_family: AF_INET };
    if (!inet_aton(ipaddr, &addr.sin_addr)) {
        // invalid IP address - give up
        zsys_warning("[" MODULE_NAME "]: Invalid IP address %s", ipaddr);
        peermgr_destroy(&self);
    }
    else {
        // get the host name
        int rc = getnameinfo((struct sockaddr*)&addr, sizeof addr, self->node,
              sizeof self->node, NULL, 0, NI_NOFQDN | NI_NAMEREQD);
        if (rc) {
            // warn about failure to resolve hostname
            zsys_notice("[" MODULE_NAME "]: Failed to resolve IP address "
                  "%s to hostname: %s", ipaddr, gai_strerror(rc));

            // use the IP address instead
            strcpy(self->node, ipaddr);
        }

        // convert the node name to uppercase
        for (char* p = self->node; *p; ++p)
            *p = toupper(*p);
    }

    // free the IP address
    zstr_free(&ipaddr);

    // if we're still OK
    if (self) {
        // register for SENDTO messages
        modulectx_register(ctx, "SENDTO");
    }

    // return the new object
    return self;
}

// destructor
void
peermgr_destroy(
    peermgr_t** p_self
){
    peermgr_t* self = *p_self;
    if (self) {
        // destroy the beacon
        zactor_destroy(&self->beacon);

        // destroy the peers
        zhashx_destroy(&self->peers);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the peer manager
int
peermgr_run(
    peermgr_t* self,
    zsock_t* pipe
){
    // store the pipe to the application
    self->pipe = pipe;

    // subscribe to peer beacon broadcasts
    int rc = zsock_send(self->beacon, "sb", "SUBSCRIBE", "", 0);
    if (!rc) {
        // create the node identifier
        char* id = zsys_sprintf("%s:%d", self->node, self->adminPort);
        assert(id);

        // start broadcasting the node identifier
        rc = zsock_send(self->beacon, "ssi", "PUBLISH", id, self->timeout);
        if (!rc)
            zsys_notice("[" MODULE_NAME "]: Broadcasting node "
                  "identifier %s", id);

        // destroy the node identifier
        zstr_free(&id);
    }

    // if beacon creation failed, give up
    if (rc < 0) {
        zsys_warning("[" MODULE_NAME "]: Failed to create beacon: %s",
              zmq_strerror(errno));
        zactor_destroy(&self->beacon);
        return -1;
    }

    // create the reactor
    zloop_t* reactor = zloop_new();
    assert(reactor);

    // create the router
    router_t* router = router_new();
    router_add(router, "SENDTO", handler_new(s_send_to, self));

    // start receiving events from the pipe
    router_start(router, pipe, reactor);

    // receive and handle peer broadcasts
    zloop_reader(reactor, zactor_sock(self->beacon), s_recv, self);

    // start the reactor loop
    zloop_start(reactor);

    // destroy the reactor
    zloop_destroy(&reactor);

    // destroy the router
    router_destroy(&router);

    // destroy the beacon
    zactor_destroy(&self->beacon);

    // return successfully
    return 0;
}
