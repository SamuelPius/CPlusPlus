/**
 * clustermgr.c         Cluster manager.
 *
 *  Created on: 23-Jan-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "cluster.h"
#include "clustermgr.h"
#include "event.h"
#include "modulectx.h"
#include "router.h"


/****
  Constants
 */

#define CFG_INTERVAL            "interval"
#define CFG_CLUSTERS            "clusters"

#define DEFAULT_INTERVAL        2000

#define APPSTATE_DELIMITER      '='


/****
  Data structures
 */

// the class definition
struct _clustermgr {
    zsock_t*        pipe;           // the pipe to the application
    msec_t          interval;       // the state publish interval
    zhashx_t*       clusters;       // the clusters
};


/****
  Helpers
 */

// create the clusters
static int
s_create_clusters(
    clustermgr_t* self,
    const config_setting_t* cfg
){
    // make sure the cluster configuration is iterable
    if (!config_setting_is_array(cfg) && !config_setting_is_list(cfg)) {
        zsys_warning("[" MODULE_NAME "]: Cluster list is not iterable");
        return -1;
    }

    // iterate through the clusters
    int num_clusters = config_setting_length(cfg);
    zsys_notice("[" MODULE_NAME "]: Creating %d cluster%s", num_clusters,
          num_clusters != 1? "s": "");
    for (int i = 0; i < num_clusters; ++i) {
        // create the cluster
        config_setting_t* clustercfg = config_setting_get_elem(cfg, i);
        cluster_t* cluster = cluster_new(clustercfg, self);

        // if the cluster was created successfully
        if (cluster) {
            // add the cluster to the collection
            const char* application = cluster_app(cluster);
            zhashx_insert(self->clusters, application, cluster);
            zsys_info("[" MODULE_NAME "]: Created cluster for %s",
                  application);
        }
    }

    // return successfully
    num_clusters = zhashx_size(self->clusters);
    zsys_notice("[" MODULE_NAME "]: Created %d cluster%s",
          num_clusters, num_clusters != 1? "s": "");
    return 0;
}

// send application state to our peers
static int
s_send_apps(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)reactor;
    (void)timer_id;

    // create the state message
    zmsg_t* msg = zmsg_new();
    assert(msg);

    // iterate through the clusters
    clustermgr_t* self = arg;
    cluster_t* cluster = zhashx_first(self->clusters);
    while (cluster) {
        // append a frame containing the application identity and state
        zmsg_addstrf(msg, "%s%c%d", cluster_app(cluster),
              APPSTATE_DELIMITER, cluster_state(cluster));

        // move to the next cluster
        cluster = zhashx_next(self->clusters);
    }

    // send the application state to our peers
    zsys_debug("[" MODULE_NAME "]: Sending application state");
    zsock_send(self->pipe, "sssm", "SENDTO", "ALL", "PEERAPPS", msg);

    // destroy the message
    zmsg_destroy(&msg);

    // return successfully
    return 0;
}

// send fault notification
static void
s_fault(
    clustermgr_t* self,
    const char* peername_,
    const char* type
){
    // check if the peer name has an embedded location
    char* peername = strdup(peername_);
    char* location = strchr(peername, '@');
    if (location) {
        // separate the location from the node name
        *location++ = '\0';
    }

    // send the fault notification
    zsock_send(self->pipe, "ssss8s", type, location? location: "-",
          peername, "N.00", zclock_time(), "ZC");
}

// handle a newly active peer
static void
s_peer_up(
    void* receiver,
    event_t* event
){
    // receive the peer name
    char* peername = zmsg_popstr(event_msg(event));
    if (!peername) {
        // no peer name specified
        event_set_error(event, "Malformed PEERUP message");
        return;
    }

    // send a "peer ok" location event
    clustermgr_t* self = receiver;
    zsock_send(self->pipe, "sss", "LOCEVENT", peername, STATE_OK);

    // send fault cleared
    s_fault(self, peername, "FAULT_CLEARED");

    // free the received data
    zstr_free(&peername);
}

// handle peer failure
static void
s_peer_down(
    void* receiver,
    event_t* event
){
    // receive the peer name
    char* peername = zmsg_popstr(event_msg(event));
    if (!peername) {
        // no peer name specified
        event_set_error(event, "Malformed PEERDOWN message");
        return;
    }

    // send a "peer failed" location event
    clustermgr_t* self = receiver;
    zsock_send(self->pipe, "sss", "LOCEVENT", peername, STATE_FAIL);

    // send fault detected
    s_fault(self, peername, "FAULT_DETECTED");

    // iterate through the clusters
    zloop_t* reactor = event_reactor(event);
    cluster_t* cluster = zhashx_first(self->clusters);
    while (cluster) {
        // tell the cluster that the peer failed
        cluster_not_running_on_peer(cluster, peername, reactor);

        // move to the next cluster
        cluster = zhashx_next(self->clusters);
    }

    // free the received data
    zstr_free(&peername);
}

// process a peer application state
static void
s_process_state(
    clustermgr_t* self,
    const char* node,
    const char* identity,
    int state,
    zloop_t* reactor
){
    // if we're not interested in the application, return silently
    cluster_t* cluster = zhashx_lookup(self->clusters, identity);
    if (!cluster)
        return;

    // if the application is running on the peer
    if (state == STATECODE_OK) {
        // update the cluster accordingly
        cluster_running_on_peer(cluster, node, reactor);
    }
    else {
        // update the cluster accordingly
        cluster_not_running_on_peer(cluster, node, reactor);
    }
}

// handle peer application state
static void
s_peer_apps(
    void* receiver,
    event_t* event
){
    // the name of the source node is in the final frame
    zmsg_t* msg = event_msg(event);
    zframe_t* node_frame = zmsg_last(msg);
    if (!node_frame) {
        // malformed message
        event_set_error(event, "Malformed PEERAPPS message");
        return;
    }

    // remove the node name from the message
    zmsg_remove(msg, node_frame);

    // extract the node name from the frame, and destroy the frame
    char* node = zframe_strdup(node_frame);
    zframe_destroy(&node_frame);

    // receive application states
    clustermgr_t* self = receiver;
    zloop_t* reactor = event_reactor(event);
    char* appstate;
    while ((appstate = zmsg_popstr(msg)) != NULL) {
        // find the delimiter
        zsys_debug("[" MODULE_NAME "]: Received application state %s "
              "from %s", appstate, node);
        char* delim = strchr(appstate, APPSTATE_DELIMITER);
        if (delim) {
            // extract the application identity
            *delim = '\0';
            const char* identity = appstate;
            const char* state = delim + 1;

            // process the state
            s_process_state(self, node, identity, atoi(state), reactor);
        }
        else {
            // warn about the malformed data
            zsys_warning("[" MODULE_NAME "]: Invalid application state %s",
                  appstate);
        }

        // free the received application state data
        zstr_free(&appstate);
    }

    // free the received node name
    zstr_free(&node);
}

// handler for child state messages
static void
s_child_state(
    void* receiver,
    event_t* event
){
    // receive the app identity and state
    zmsg_t* msg = event_msg(event);
    char* identity = zmsg_popstr(msg);
    char* state = zmsg_popstr(msg);
    if (!identity || !state) {
        // no peer name specified
        event_set_error(event, "Malformed CHILDSTATE message");
        return;
    }

    // update the relevant cluster
    clustermgr_t* self = receiver;
    cluster_t* cluster = zhashx_lookup(self->clusters, identity);
    if (cluster) {
        // if the application is now running
        if (streq(state, STATE_OK)) {
            // the cluster is running
            zsys_notice("[" MODULE_NAME "]: %s is running on this node",
                  identity);
            cluster_running(cluster, event_reactor(event));
        }
        else {
            // the cluster is not running
            zsys_notice("[" MODULE_NAME "]: %s %s", identity,
                  streq(state, STATE_ERRATIC)? "stopping": "terminated");
            cluster_not_running(cluster, event_reactor(event));
        }
    }

    // free the received data
    zstr_free(&identity);
    zstr_free(&state);
}

// cast a vote
static void
s_cast_vote(
    void* receiver,
    event_t* event
){
    // receive the app identity and the name of the requesting peer
    zmsg_t* msg = event_msg(event);
    char* identity = zmsg_popstr(msg);
    char* peername = zmsg_popstr(msg);
    if (!identity || !peername) {
        // missing data
        event_set_error(event, "Malformed CASTVOTE message");
        return;
    }

    // look for the relevant cluster - abstain if we are not involved
    clustermgr_t* self = receiver;
    const char* vote = "ABSTAIN";
    cluster_t* cluster = zhashx_lookup(self->clusters, identity);
    if (cluster) {
        // we are involved in the cluster, so vote yes or no
        vote = cluster_vote(cluster, peername)? "YES": "NO";
    }

    // send the vote back to the requestor
    zsock_send(self->pipe, "sssss", "SENDTO", peername, "VOTE",
          identity, vote);

    // free the received data
    zstr_free(&identity);
    zstr_free(&peername);
}

// process a vote
static void
s_process_vote(
    void* receiver,
    event_t* event
){
    // receive the app identity and the vote
    char* identity = zmsg_popstr(event_msg(event));
    char* vote = zmsg_popstr(event_msg(event));
    if (!identity || !vote) {
        // missing data
        event_set_error(event, "Malformed VOTE message");
        return;
    }

    // find the relevant cluster
    clustermgr_t* self = receiver;
    cluster_t* cluster = zhashx_lookup(self->clusters, identity);
    if (cluster) {
        // process the vote
        cluster_process_vote(cluster, vote, event_reactor(event));
    }

    // free the received data
    zstr_free(&identity);
    zstr_free(&vote);
}


/****
  Implementation
 */

// constructor
clustermgr_t*
clustermgr_new(
    modulectx_t* ctx
){
    // allocate space
    clustermgr_t* self = zmalloc(sizeof(clustermgr_t));
    assert(self);

    // set the module name
    modulectx_set_name(ctx, MODULE_NAME);

    // create a container for the clusters
    self->clusters = zhashx_new();
    zhashx_set_destructor(self->clusters,
          (zhashx_destructor_fn*)cluster_destroy);

    // get the cluster configuration
    config_setting_t* cfg = modulectx_cfg(ctx);
    config_setting_t* clusters = config_setting_lookup(cfg, CFG_CLUSTERS);
    if (clusters) {
        // create the clusters
        s_create_clusters(self, clusters);
    }
    else {
        zsys_warning("[" MODULE_NAME "]: No clusters configured");
    }

    // get the state publish interval
    int interval = DEFAULT_INTERVAL;
    config_setting_lookup_int(cfg, CFG_INTERVAL, &interval);
    self->interval = interval;

    // register for messages of interest
    modulectx_register(ctx, "PEERUP");
    modulectx_register(ctx, "PEERDOWN");
    modulectx_register(ctx, "PEERAPPS");
    modulectx_register(ctx, "CHILDSTATE");
    modulectx_register(ctx, "CASTVOTE");
    modulectx_register(ctx, "VOTE");

    // return the new object
    return self;
}

// destructor
void
clustermgr_destroy(
    clustermgr_t** p_self
){
    clustermgr_t* self = *p_self;
    if (self) {
        // destroy the clusters
        zhashx_destroy(&self->clusters);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the cluster manager
int
clustermgr_run(
    clustermgr_t* self,
    zsock_t* pipe
){
    // store the pipe to the application
    self->pipe = pipe;

    // publish initial down state for each cluster
    cluster_t* cluster = zhashx_first(self->clusters);
    while (cluster) {
        // publish child state
        char* key = zsys_sprintf("Child/%s", cluster_app(cluster));
        zsock_send(self->pipe, "sss", "STATE", key, "Down");
        zstr_free(&key);

        // move to the next cluster
        cluster = zhashx_next(self->clusters);
    }

    // create the reactor
    zloop_t* reactor = zloop_new();
    assert(reactor);

    // create the router
    router_t* router = router_new();
    router_add(router, "PEERUP", handler_new(s_peer_up, self));
    router_add(router, "PEERDOWN", handler_new(s_peer_down, self));
    router_add(router, "PEERAPPS", handler_new(s_peer_apps, self));
    router_add(router, "CHILDSTATE", handler_new(s_child_state, self));
    router_add(router, "CASTVOTE", handler_new(s_cast_vote, self));
    router_add(router, "VOTE", handler_new(s_process_vote, self));

    // start receiving events from the pipe
    router_start(router, pipe, reactor);

    // regularly send our application state to our peers
    int timer = zloop_timer(reactor, self->interval, 0, s_send_apps, self);

    // start the reactor loop
    zloop_start(reactor);

    // stop the timer
    zloop_timer_end(reactor, timer);

    // destroy the reactor
    zloop_destroy(&reactor);

    // destroy the router
    router_destroy(&router);

    // return successfully
    return 0;
}

// access the state publish interval
msec_t
clustermgr_interval(
    clustermgr_t* self
){
    return self->interval;
}

// send a message to the application
int
clustermgr_send(
    clustermgr_t* self,
    const char* picture,
    ...
){
    // send the message
    va_list argptr;
    va_start(argptr, picture);
    int rc = zsock_vsend(self->pipe, picture, argptr);
    va_end(argptr);

    // warn if we failed to send
    if (rc) {
        zsys_notice("[" MODULE_NAME "]: Failed to send to application: %s",
              zmq_strerror(errno));
    }

    // return the result code
    return rc;
}
