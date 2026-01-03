/**
 * router.c     Event router.
 *
 *  Created on: 19-Dec-2016
 *      Author: procters
 */

#include <czmq.h>

#include "event.h"
#include "handler.h"
#include "router.h"


/****
  Data structures
 */

// the class definition
struct _router {
    zhashx_t*   routes;             // the collection of route handlers
    zsock_t*    defaultRoute;       // socket to forward unhandled msgs
    bool        shutdown;           // true if the app was shut down
};


/****
  Helpers
 */

// receive and process a message
static int
s_recv(
    zloop_t* reactor,
    zsock_t* src,
    void* arg
){
    // create the event
    int rc = 0;
    router_t* self = arg;
    event_t* event = event_new(src, self, reactor);
    if (event) {
        // dispatch the event
        rc = event_dispatch(event, self->routes, self->defaultRoute);

        // destroy the event
        event_destroy(&event);
    }

    // if the application was shutdown
    if (rc == 1) {
        // set the shutdown flag and terminate the reactor loop
        self->shutdown = true;
        rc = -1;
    }

    // return the result code
    return rc;
}


/****
  Implementation
 */

// constructor
router_t*
router_new(
    void
){
    // allocate storage
    router_t* self = zmalloc(sizeof(router_t));
    assert(self);

    // create a container for the route handlers
    self->routes = zhashx_new();
    zhashx_set_destructor(self->routes,
          (zhashx_destructor_fn*)handler_destroy);

    // return the new object
    return self;
}

// destructor
void
router_destroy(
    router_t** p_self
){
    router_t* self = *p_self;
    if (self) {
        // destroy the routes
        zhashx_destroy(&self->routes);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// add a route
void
router_add(
    router_t* self,
    const char* type,
    handler_t* route
){
    // add the route
    if (zhashx_insert(self->routes, type, route) < 0) {
        zsys_warning("Ignoring duplicate route for %s", type);
        handler_destroy(&route);
    }
}

// delete a route
void
router_delete(
    router_t* self,
    const char* type
){
    // delete the route
    zhashx_delete(self->routes, type);
}

// forward messages to a socket
void
router_forward(
    router_t* self,
    const char* type,
    zsock_t* dst,
    bool prefix
){
    // check if we already have a handler
    handler_t* handler = zhashx_lookup(self->routes, type);
    if (handler) {
        // must be a forwarding handler
        if (!handler_is_fwd(handler)) {
            zsys_warning("%s is already routed", type);
        }
        else {
            // add the destination to the handler
            handler_add_dst(handler, dst);
        }
    }
    else {
        // create and add the new forwarding handler
        handler = handler_new_fwd(dst, prefix? type: NULL);
        zhashx_insert(self->routes, type, handler);
    }
}

// set default route
void
router_set_default_route(
    router_t* self,
    zsock_t* dst
){
    self->defaultRoute = dst;
}

// receive from a socket
int
router_recv(
    router_t* self,
    zsock_t* sock,
    zloop_t* reactor
){
    return s_recv(reactor, sock, self);
}

// start receiving from a socket
void
router_start(
    router_t* self,
    zsock_t* sock,
    zloop_t* reactor
){
    // receive from the socket
    zloop_reader(reactor, sock, s_recv, self);
}

// stop receiving from a socket
void
router_stop(
    router_t* self,
    zsock_t* sock,
    zloop_t* reactor
){
    // unused parameters
    (void)self;

    // receive from the socket
    zloop_reader_end(reactor, sock);
}

// check if the application was shut down
bool
router_is_shutdown(
    router_t* self
){
    return self->shutdown;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
 * Wrapper functions
 */

// wrap the event_new() function
event_t*
__wrap_event_new(
    zsock_t* src,
    router_t* router,
    zloop_t* reactor
){
    // unchecked parameters
    (void)router;

    // check expected parameters
    check_expected(src);
    check_expected(reactor);

    // return mock result
    return mock_type(event_t*);
}

// wrap the event_destroy() function
void 
__wrap_event_destroy(
    event_t** p_self
){
    (void)p_self;
}

// wrap the event_dispatch() function
int
__wrap_event_dispatch(
    event_t* self,
    zhashx_t* handlers,
    zsock_t* dflt
){
    //unchecked parameters
    (void)handlers;
    (void)dflt;

    // check expected parameters
    check_expected(self);

    // return mock result
    return mock_type(int);
}

// wrap the handler_destroy() function
void
__wrap_handler_destroy(
    handler_t** p_self
){
    // nullify the pointer
    *p_self = NULL;
}

// wrap the handler_is_fwd() function
bool
__wrap_handler_is_fwd(
    handler_t* self
){
    // check expected parameter
    check_expected(self);

    // return mock result
    return mock_type(bool);
}

// wrap the handler_add_dst() function
void
__wrap_handler_add_dst(
    handler_t* self,
    zsock_t* dst
){
    // unchecked parameter
    (void)self;

    // check expected parameter
    check_expected(dst);
}

// wrap the handler_new_fwd() function
handler_t*
__wrap_handler_new_fwd(
    zsock_t* dst,
    const char* prefix
){
    // unchecked parameter
    (void)prefix;

    // check expected parameters
    check_expected(dst);

    // return mock result
    return mock_type(handler_t*);
}

// wrap the zloop_reader() function
int
__wrap_zloop_reader(
    zloop_t* self,
    zsock_t* sock,
    zloop_reader_fn handler,
    void* arg
){
    // unchecked parameter
    (void)self;

    // check expected parameters
    check_expected(sock);
    check_expected(handler);
    check_expected(arg);

    // return successfully
    return 0;
}

// wrap the zloop_reader_end() function
void
__wrap_zloop_reader_end (
    zloop_t* self,
    zsock_t* sock
){
    // check expected parameters
    check_expected(self);
    check_expected(sock);
}


/****
 * Tests
 */

// receive and process the message
static void
s_test_s_recv(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate creation of an event...
    zsock_t* SOCK = g_fakeptr();
    zloop_t* REACTOR = g_fakeptr();
    event_t* EVENT = g_fakeptr();
    expect_value(__wrap_event_new, src, SOCK);
    expect_value(__wrap_event_new, reactor, REACTOR);
    will_return(__wrap_event_new, EVENT);

    // ... dispatch of the event
    router_t self;
    expect_value(__wrap_event_dispatch, self, EVENT);
    will_return(__wrap_event_dispatch, 0);

    // Test - receive and process a message
    int rc = s_recv(REACTOR, SOCK, &self);

    // Result - message dispatched successfully
    assert_int_equal(rc, 0);
}

// receive message when application was shutdown
static void
s_test_s_recv_shutdown(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate creation of an event...
    zsock_t* SOCK = g_fakeptr();
    zloop_t* REACTOR = g_fakeptr();
    event_t* EVENT = g_fakeptr();
    expect_value(__wrap_event_new, src, SOCK);
    expect_value(__wrap_event_new, reactor, REACTOR);
    will_return(__wrap_event_new, EVENT);

    // ... dispatch for application shutdown
    router_t self;
    expect_value(__wrap_event_dispatch, self, EVENT);
    will_return(__wrap_event_dispatch, 1);

    // Test - try to receive a message
    int rc = s_recv(REACTOR, SOCK, &self);

    // Result 1 - application is shutdown
    assert_true(self.shutdown);

    // Result 2 - return error
    assert_int_equal(rc, -1);
}

// test the constructor
static void
s_test_router_new(
    void** state
){
    // unused parameters
    (void)state;

    // Test - create the test object
    router_t* self = router_new();

    // Result 1 - object is created
    assert_non_null(self);

    // Result 2 - container is created for router handlers
    assert_non_null(self->routes);

    // Cleanup - destroy the object
    router_destroy(&self);
}

// test the destructor
static void
s_test_router_destructor(
    void** state
){
    // unused parameters
    (void)state;

    // Test - destroy the test object
    router_t* self = zmalloc(sizeof(router_t));
    self->routes = zhashx_new();
    router_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test the router_add() methods
static void
s_test_router_add(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object
    router_t* self = router_new();

    // Test - add a funtion call handler to the router
    const char* MSG_TYPE = "FUNCTIONCALLMSGTYPE";
    handler_t* HANDLER = g_fakeptr();
    router_add(self, MSG_TYPE, HANDLER);

    // Result - container consists of a single entry
    assert_int_equal(zhashx_size(self->routes), 1);

    // Cleanup - destroy the test object
    router_destroy(&self);
}

// test the router_add() method to fail, adding a duplicate handler
static void
s_test_router_add_fail(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object...
    router_t* self = router_new();

    // ... add a funtion call handler to the router of a particular
    // message type
    const char* MSG_TYPE = "FUNCTIONCALLMSGTYPE";
    handler_t* HANDLER = g_fakeptr();
    router_add(self, MSG_TYPE, HANDLER);

    // Test - try to add another handler for the same message type -
    //        should be ignored
    router_add(self, MSG_TYPE, HANDLER);

    // Result - container size remains the same
    assert_int_equal(zhashx_size(self->routes), 1);

    // Cleanup - destroy the test object
    router_destroy(&self);
}

// test the router_delete() methods
static void
s_test_router_delete(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object...
    router_t* self = router_new();

    // ... add a funtion call handler to the router
    const char* MSG_TYPE = "FUNCTIONCALLMSGTYPE";
    router_add(self, MSG_TYPE, g_fakeptr());

    // Test - delete the route
    router_delete(self, MSG_TYPE);

    // Result - route is not found in the container list
    assert_null(zhashx_lookup(self->routes, MSG_TYPE));

    // destroy the object
    router_destroy(&self);
}

// test the router_forward() method
static void
s_test_router_forward(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate creation of a forwarding handler
    zsock_t* DST = g_fakeptr();
    handler_t* HANDLER = g_fakeptr();
    expect_value(__wrap_handler_new_fwd, dst, DST);
    will_return(__wrap_handler_new_fwd, HANDLER);

    // Test - add the forwarding handler to a router
    router_t* self = router_new();
    const char* TOBEFORWARDED = "TOBEFORWARDED";
    router_forward(self, TOBEFORWARDED, DST, false);

    // Result - the forwarding message type is found
    assert_non_null(zhashx_lookup(self->routes, TOBEFORWARDED));

    // Cleanup - destroy the test object
    router_destroy(&self);
}

// test the router_forward() method for an existing forwarding handler
static void
s_test_router_forward_existing_forwardinghandler(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object...
    router_t* self = router_new();

    // ... add a forwarding handler to the router...
    const char* TOBEFORWARDED = "TOBEFORWARDED";
    handler_t* HANDLER = g_fakeptr();
    router_add(self, TOBEFORWARDED, HANDLER);

    // ... then simulate adding a destination to the handler
    zsock_t* DST = g_fakeptr();
    expect_value(__wrap_handler_is_fwd, self, HANDLER);
    will_return(__wrap_handler_is_fwd, true);

    // Test - add an existing forwarding handler - check to the expected
    //        values in __wrap_handler_add_dst() function verifies adding
    //        of the destination
    expect_value(__wrap_handler_add_dst, dst, DST);
    router_forward(self, TOBEFORWARDED, DST, false);

    // Result - container size is retained
    assert_int_equal(zhashx_size(self->routes), 1);

    // Cleanup - destroy the test object
    router_destroy(&self);
}

// test the router_forward() method for an existing non forwarding handler
static void
s_test_router_forward_existing_nonforwardinghandler(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - create the test object...
    router_t* self = router_new();

    // ... add a function call handler to the router of an already handled
    // message type
    const char* ALREADYHANDLED = "ALREADYHANDLED";
    handler_t* HANDLER = g_fakeptr(); 
    router_add(self, ALREADYHANDLED, HANDLER);

    // Setup 2 - check if the handler is not a forwording handler
    expect_value(__wrap_handler_is_fwd, self, HANDLER);
    will_return(__wrap_handler_is_fwd, false);

    // Test - try to add an existing non-forwarding handler
    router_forward(self, ALREADYHANDLED, NULL, false);

    // Result - container size is retained
    assert_int_equal(zhashx_size(self->routes), 1);

    // Cleanup - destroy the test object
    router_destroy(&self);
}

// test the router_set_default_route() method
static void
s_test_router_set_default_route(
    void** state
){
    // unused parameters
    (void)state;

    // Test - set a default route
    router_t self;
    zsock_t* DST = g_fakeptr();
    router_set_default_route(&self, DST);

    // Result - default route is set
    assert_ptr_equal(self.defaultRoute, DST);
}

// receive and process the message
static void
s_test_router_recv(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate creation of an event...
    zsock_t* SOCK = g_fakeptr();
    zloop_t* REACTOR = g_fakeptr();
    event_t* EVENT = g_fakeptr();
    expect_value(__wrap_event_new, src, SOCK);
    expect_value(__wrap_event_new, reactor, REACTOR);
    will_return(__wrap_event_new, EVENT);

    // ... simulate successful dispatch of the event
    expect_value(__wrap_event_dispatch, self, EVENT);
    will_return(__wrap_event_dispatch, 0);

    // Test - receive and process a message
    router_t self;
    int rc = router_recv(&self, SOCK, REACTOR);

    // Result - message dispatched successfully
    assert_int_equal(rc, 0);
}

// test the router_start() method
static void
s_test_router_start(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate receive from a socket
    zsock_t* SOCK = g_fakeptr();
    router_t self;
    expect_value(__wrap_zloop_reader, sock, SOCK);
    expect_value(__wrap_zloop_reader, handler, s_recv);
    expect_value(__wrap_zloop_reader, arg, &self);

    // Test - start the router - check to the expected values in
    //        __wrap_zloop_reader() function verifies this
    zloop_t* REACTOR = g_fakeptr();
    router_start(&self, SOCK, REACTOR);
}

// test router_stop() method
static void
s_test_router_stop(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - prepare to stop receiving from a socket
    zloop_t* REACTOR = g_fakeptr();
    zsock_t* SOCK = g_fakeptr();
    expect_value(__wrap_zloop_reader_end, self, REACTOR);
    expect_value(__wrap_zloop_reader_end, sock, SOCK);

    // Test - stop the router - check to the expected values in
    //        __wrap_zloop_reader_end() function verifies this
    router_t self;
    router_stop(&self, SOCK, REACTOR);
}

// test the router_is_shutdown() method
static void
s_test_router_is_shutdown(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object and assume application is terminated
    router_t self = { shutdown: true};

    // Test - check if the application was shut down
    bool rc = router_is_shutdown(&self);

    // Result - returns true
    assert_true(rc);
}

// self-test function
int
router_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_recv),
        cmocka_unit_test(s_test_s_recv_shutdown),
        cmocka_unit_test(s_test_router_new),
        cmocka_unit_test(s_test_router_destructor),
        cmocka_unit_test(s_test_router_add),
        cmocka_unit_test(s_test_router_add_fail),
        cmocka_unit_test(s_test_router_delete),
        cmocka_unit_test(s_test_router_forward),
        cmocka_unit_test(s_test_router_forward_existing_forwardinghandler),
        cmocka_unit_test(s_test_router_forward_existing_nonforwardinghandler),
        cmocka_unit_test(s_test_router_set_default_route),
        cmocka_unit_test(s_test_router_recv),
        cmocka_unit_test(s_test_router_start),
        cmocka_unit_test(s_test_router_stop),
        cmocka_unit_test(s_test_router_is_shutdown)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
