/**
 * routing.c    Message routing module.
 *
 *  Created on: 14-May-2019
 *      Author: procters
 */

#include "zcphase2.h"

#include "routing.h"


/****
  Constants
 */

#define CFG_FOR_PARENT      "forParent"         // route to parent
#define CFG_FOR_CHILDREN    "forChildren"       // route to children
#define CFG_NULL            "null"              // route to null (discard)
#define CFG_CHILD           "child"             // name of child
#define CFG_TYPES           "types"             // message types

#define ROUTEMSG_NULL       ((void*)-1)

#define ROUTE_TO_ALL        "ALL"               // token to route to all


/****
  Data structures
 */

// the class
struct _routing {
    const char*     name;           // the module name
    zhashx_t*       routes;         // the routes
    zlistx_t*       routeMsgs;      // route messages (lifecycle mgmt)
};


/****
  Helpers
 */

// add a set of routes
static void
s_add_routes(
    routing_t* self,
    const config_setting_t* types,
    zmsg_t* msg,
    modulectx_t* ctx
){
    // iterate through the message types
    int num_types = config_setting_length(types);
    for (int i = 0; i < num_types; ++i) {
        // create a route for this type
        const char* type = config_setting_get_string_elem(types, i);
        zhashx_insert(self->routes, type, msg);

        // register for the message
        modulectx_register(ctx, type);
    }

    // if the routing message is defined
    if (msg != ROUTEMSG_NULL) {
        // store the message in the list so we can clean it up later
        zlistx_add_end(self->routeMsgs, msg);
    }
}

// receive and route a message
static int
s_recv(
    zloop_t* reactor,
    zsock_t* src,
    void* arg
){
    // unused parameters
    (void)reactor;

    // receive the message
    zmsg_t* msg = zmsg_recv(src);
    if (!msg)
        return -1;

    // pop the first frame from the message
    routing_t* self = arg;
    int rc = 0;
    char* token = zmsg_popstr(msg);
    if (!token) {
        // just warn about the empty message
        zsys_warning("[%s]: Empty message", self->name);
    }
    // check for termination
    else if (streq(token, "$TERM") || streq(token, "")) {
        // the application was shut down
        rc = -1;
    }
    else {
        // find the route
        zmsg_t* route = zhashx_lookup(self->routes, token);
        if (!route) {
            // warn about the unknown message type
            zsys_warning("[%s]: Unknown message type %s", self->name, token);
        }
        // else if the route is non-null
        else if (route != ROUTEMSG_NULL) {
            // write the message back to the socket, prepending the route
            zsock_send(src, "msm", route, token, msg);
        }
    }

    // free the token string
    zstr_free(&token);

    // destroy the received message
    zmsg_destroy(&msg);

    // return the result code
    return rc;
}


/****
  Implementation
 */

// constructor
routing_t*
routing_new(
    modulectx_t* ctx
){
    // allocate storage
    routing_t* self = zmalloc(sizeof(routing_t));
    assert(self);

    // set the module name
    modulectx_set_name(ctx, MODULE_NAME);

    // create the container for the routes
    self->routes = zhashx_new();
    assert(self->routes);

    // create the container for the routing messages
    self->routeMsgs = zlistx_new();
    assert(self->routeMsgs);
    zlistx_set_destructor(self->routeMsgs, (zlistx_destructor_fn*)zmsg_destroy);

    // if we have parent routes
    config_setting_t* cfg = modulectx_cfg(ctx);
    const config_setting_t* for_parent = config_setting_lookup(cfg,
          CFG_FOR_PARENT);
    if (for_parent) {
        // create the prefix message for routing to the parent
        zmsg_t* msg = zmsg_new();
        assert(msg);
        zmsg_addstr(msg, "PARENT");

        // add routes for the specified types
        s_add_routes(self, for_parent, msg, ctx);
    }

    // if we have child routes
    const config_setting_t* for_children = config_setting_lookup(cfg,
          CFG_FOR_CHILDREN);
    if (for_children) {
        // iterate through the children
        int num_children = config_setting_length(for_children);
        for (int i = 0; i < num_children; ++i) {
            // get the settings for this child
            config_setting_t* child_cfg =
                  config_setting_get_elem(for_children, i);

            // get the name of the child
            const char* name;
            config_setting_lookup_string(child_cfg, CFG_CHILD, &name);

            // create the prefix message for routing to the child
            zmsg_t* msg = zmsg_new();
            assert(msg);

            // if we're routing to all children
            if (streq(name, ROUTE_TO_ALL)) {
                // just add the CHILDREN token
                zmsg_addstr(msg, "CHILDREN");
            }
            else {
                // single child - add CHILD token plus child name
                zmsg_addstr(msg, "CHILD");
                zmsg_addstr(msg, name);
            }

            // get the message types
            const config_setting_t* types =
                  config_setting_lookup(child_cfg, CFG_TYPES);

            // add routes for the specified types
            s_add_routes(self, types, msg, ctx);
         }
    }

    // if we have null routes
    const config_setting_t* null = config_setting_lookup(cfg, CFG_NULL);
    if (null) {
        // add routes for the specified types
        s_add_routes(self, null, ROUTEMSG_NULL, ctx);
    }

    // return the new object
    return self;
}

// destructor
void
routing_destroy(
    routing_t** p_self
){
    routing_t* self = *p_self;
    if (self) {
        // destroy the routes
        zhashx_destroy(&self->routes);

        // destroy the routing messages
        zlistx_destroy(&self->routeMsgs);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the module
int
routing_run(
    routing_t* self,
    zsock_t* pipe
){
    // create the reactor
    zloop_t* reactor = zloop_new();

    // start receiving from the pipe
    zloop_reader(reactor, pipe, s_recv, self);

    // start the reactor
    zloop_start(reactor);

    // destroy the reactor
    zloop_destroy(&reactor);

    // return successfully
    return 0;
}
