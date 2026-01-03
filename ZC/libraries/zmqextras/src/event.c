/**
 * event.c      An event.
 *
 *  Created on: 02-Feb-2017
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
struct _event {
    zsock_t*    src;                // the source of this event
    zmsg_t*     msg;                // the event message
    router_t*   router;             // the event router
    zloop_t*    reactor;            // the reactor
    zframe_t*   identity;           // the client identity, if routable
    char*       errmsg;             // the error message
};


/****
  Helpers
 */

// forward the event
static int
s_forward(
    event_t* self,
    handler_t* handler
){
    // forward the message
    if (handler_forward(handler, self->msg, &self->identity) < 0) {
        // failed to forward the message
        event_set_error(self, "Send failed");
        return -1;
    }

    // return successfully
    return 0;
}


/****
  Implementation
 */

// constructor
event_t*
event_new(
    zsock_t* src,
    router_t* router,
    zloop_t* reactor
){
    // allocate storage
    event_t* self = zmalloc(sizeof(event_t));
    assert(self);

    // store the source, router, and reactor
    self->src = src;
    self->router = router;
    self->reactor = reactor;

    // if we are dealing with a ROUTER socket
    if (zsock_type(src) == ZMQ_ROUTER) {
        // receive the client identity
        if (!(self->identity = zframe_recv(src))) {
            zsys_warning("Malformed request");
            event_destroy(&self);
            return NULL;
        }

        // receive the delimiter frame
        zframe_t* delimiter = NULL;
        if (!zsock_rcvmore(src) || !(delimiter = zframe_recv(src)))
            event_set_error(self, "No delimiter frame");
        else {
            // make sure the delimiter frame is empty
            if (zframe_size(delimiter))
                event_set_error(self, "Non-empty delimiter frame");

            // destroy the delimiter frame
            zframe_destroy(&delimiter);

            // receive the rest of the message
            self->msg = zsock_rcvmore(src)? zmsg_recv(src): zmsg_new();
        }
    }
    else {
        // receive the message
        if (!(self->msg = zmsg_recv(src)))
            self->msg = zmsg_new();
    }

    // return the new object
    return self;
}

// destructor
void
event_destroy(
    event_t** p_self
){
    event_t* self = *p_self;
    if (self) {
        // destroy the message
        zmsg_destroy(&self->msg);

        // free the error message
        zstr_free(&self->errmsg);

        // destroy the client identity
        zframe_destroy(&self->identity);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// access the router
router_t*
event_router(
    event_t* self
){
    return self->router;
}

// access the reactor
zloop_t*
event_reactor(
    event_t* self
){
    return self->reactor;
}

// access the message
zmsg_t*
event_msg(
    event_t* self
){
    // return the message
    return self->msg;
}

// set the error message
void
event_set_error(
    event_t* self,
    const char* errmsg
){
    // clear the existing error message, if there is one
    zstr_free(&self->errmsg);

    // store the new error message
    self->errmsg = strdup(errmsg);
}

// dispatch the event
int
event_dispatch(
    event_t* self,
    zhashx_t* handlers,
    zsock_t* dflt
){
    // pop the first frame from the message
    int rc = 0;
    char* token = zmsg_popstr(self->msg);
    if (!token) {
        event_set_error(self, "Empty event");
    }
    // check for termination
    else if (streq(token, "$TERM") || streq(token, "")) {
        // the application was shut down
        rc = 1;
    }
    // check for an originating client identity
    else if (streq(token, "$CLIENT")) {
        // pop the client identity from the message
        zstr_free(&token);
        if (!(self->identity = zmsg_pop(self->msg)))
            event_set_error(self, "Malformed command");
        else {
            // re-dispatch the event
            rc = event_dispatch(self, handlers, dflt);
        }
    }
    else {
        // find the appropriate handler
        handler_t* handler = zhashx_lookup(handlers, token);
        if (handler) {
            // check for a forwarding handler
            if (handler_is_fwd(handler)) {
                // forward the event
                s_forward(self, handler);
            }
            else {
                // handle the event normally
                handler_handle(handler, self);
            }
        }
        else if (dflt) {
            // send the whole message to the default route
            if (zsock_send(dflt, "sm", token, self->msg) < 0) {
                // failed to forward the message
                event_set_error(self, "Send failed");
            }
        }
        else {
            // unhandled
            event_set_error(self, "Unhandled");
        }
    }

    // if we have a token (ie. we didn't re-dispatch) and an error, log it
    if (token && self->errmsg)
        zsys_notice("%s: %s", token, self->errmsg);

    // free the token
    zstr_free(&token);

    // if we have a client who needs a response
    if (self->identity) {
        // respond with error message, or OK if no error
        const char* response = self->errmsg? self->errmsg: "OK";
        zsys_debug("Sending response: %s", response);
        event_reply(self, "s", response);
    }

    // return the result code
    return rc;
}

// send a reply in response to the event
void
event_reply(
    event_t* self,
    const char* picture,
    ...
){
    // if we have a client identity
    if (self->identity) {
        // if we are replying back to the client via the ROUTER socket
        if (zsock_type(self->src) == ZMQ_ROUTER) {
            // send the client identity and delimiter frames
            zframe_t* delimiter = zframe_new_empty();
            zframe_send(&self->identity, self->src, ZFRAME_MORE);
            zframe_send(&delimiter, self->src, ZFRAME_MORE);
        }
        else {
            // prefix with the the originating client identity and the
            // RESPONSE token
            zstr_sendm(self->src, "$CLIENT");
            zframe_send(&self->identity, self->src, ZFRAME_MORE);
            zstr_sendm(self->src, "RESPONSE");
        }
    }

    // send the body of the reply
    va_list argptr;
    va_start(argptr, picture);
    zsock_vsend(self->src, picture, argptr);
    va_end(argptr);
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
  Helpers
 */

// setup to test event_new() method
static void
s_setup_recvmsg_router(
    zframe_t* identity,
    zframe_t* delimiter,
    zmsg_t* msg
){
    // first receive the identity...
    will_return(__wrap_zsock_type, ZMQ_ROUTER);
    will_return(__wrap_zframe_recv, identity);

    // ... followed by the delimiter frame
    will_return(__wrap_zsock_rcvmore, 1);
    will_return(__wrap_zframe_recv, delimiter);

    // ... and finally the message itself
    will_return(__wrap_zsock_rcvmore, 1);
    will_return(__wrap_zmsg_recv, msg);
}

// setup handler to test event_dispatch() method 
static void
s_setup_handler(
    event_t* self
){
    // setting up a function call handler that handles event
    handler_t* HANDLER = g_fakeptr();
    will_return(__wrap_zmsg_popstr, "TOKEN");
    will_return(__wrap_zhashx_lookup, HANDLER);
    will_return(__wrap_handler_is_fwd, false);
    expect_value(__wrap_handler_handle, self, HANDLER);
    expect_value(__wrap_handler_handle, event, self);
}


/****
  Wrapper functions
 */

// wrap the handler_forward() function
int
__wrap_handler_forward(
    handler_t* self,
    zmsg_t* msg,
    zframe_t** identity
){
    // unchecked parameters
    (void)msg;
    (void)identity;

    // check expected parameter
    check_expected(self);

    // return mock result
    return mock_type(int);
}

// wrap the handler_handle() function
void
__wrap_handler_handle(
    handler_t* self,
    event_t* event
){
    // check expected parameters
    check_expected(self);
    check_expected(event);
}

// wrap the handler_is_fwd() function
bool
__wrap_handler_is_fwd(
    handler_t* self
){
    // unchecked parameter
    (void)self;

    // return mock result
    return mock_type(bool);
}

// wrap the zhashx_lookup() function
void*
__wrap_zhashx_lookup(
    zhashx_t* self,
    const void* key
){
    // unchecked parameters
    (void)self;
    (void)key;

    // return mock result
    return mock_type(zframe_t*);
}

// wrap the zframe_recv() function
zframe_t*
__wrap_zframe_recv(
    void* source
){
    // unchecked parameter
    (void)source;

    // return mock result
    return mock_type(zframe_t*);
}

// wrap the zframe_send() function
int
__wrap_zframe_send(
    zframe_t** self_p,
    void* dest,
    int flags
){
    // unchecked parameter
    (void)flags;

    // check expected parameter
    check_expected(dest);

    // destroy the frame
    zframe_t* self = *self_p;
    free(self);
    *self_p = NULL;

    // return successfully
    return 0;
}

// wrap the zsock_type() function
int
__wrap_zsock_type(
    void* self
){
    // unchecked parameter
    (void)self;

    // return mock result
    return mock_type(int);
}

// wrap the zsock_send() function
int
__wrap_zsock_send(
    void* self,
    const char* picture,
    ...
){
    // unchecked parameters
    (void)picture;

    // check expected parameter
    check_expected(self);

    // return mock result
    return mock_type(int);
}

// wrap the zsock_vsend() function
int
__wrap_zsock_vsend(
    void* self,
    const char* picture,
    va_list argptr
){
    // unchecked parameters
    (void)self;
    (void)argptr;

    // check expected parameter
    check_expected(picture);

    // return successfully
    return 0;
}

// wrap the zsock_rcvmore() function
int
__wrap_zsock_rcvmore(
    void* self
){
    // unchecked parameter
    (void)self;

    // return mock result
    return mock_type(int);
}

// wrap the zstr_sendm() function
int
__wrap_zstr_sendm(
    void *dest,
    const char *string
){
    // unchecked parameters
    (void)dest;
    (void)string;

    // return successfully
    return 0;
}

// wrap the zmsg_recv() function
zmsg_t*
__wrap_zmsg_recv(
    void* source
){
    // unchecked parameter
    (void)source;

    // return mock result
    return mock_type(zmsg_t*);
}

// wrap the zmsg_popstr() function
char*
__wrap_zmsg_popstr(
    zmsg_t *self
){
    // unchecked parameter
    (void)self;

    // return duplicate of mocked result string const if non-null
    const char* retval = mock_type(const char*); 
    return retval? strdup(retval): NULL;
}

// wrap the zmsg_pop() function
zframe_t*
__wrap_zmsg_pop(
    zmsg_t *self
){
    // unchecked parameter
    (void)self;

    // return mock result
    return mock_type(zframe_t*);
}


/****
  Tests
 */

// test the s_forward() method
static void
s_test_s_forward(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - simulate a successful call to handler_forward()
    handler_t* HANDLER = g_fakeptr();
    expect_value(__wrap_handler_forward, self, HANDLER);
    will_return(__wrap_handler_forward, 0);
    
    // Test - forward the event
    event_t self;
    int rc = s_forward(&self, HANDLER);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// test the s_forward() method where message forwarding fails
static void
s_test_s_forward_fail(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - simulate handler_forward() - returns error because it fails
    handler_t* HANDLER = g_fakeptr();
    expect_value(__wrap_handler_forward, self, HANDLER);
    will_return(__wrap_handler_forward, -1);

    // Test - try to forward the event
    event_t self = { errmsg: NULL };
    int rc = s_forward(&self, HANDLER);

    // Result 1 - returns error
    assert_int_equal(rc, -1);

    // Result 2 - send failed error is set
    assert_non_null(self.errmsg);

    // Cleanup - clear the error message
    zstr_free(&self.errmsg);
}

// test constructor for a message received on a non ROUTER socket
static void
s_test_event_new(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - simulate a receipt of message on a fake REQ socket
    zmsg_t* MSG = zmsg_new();
    will_return(__wrap_zsock_type, ZMQ_REQ);
    will_return(__wrap_zmsg_recv, MSG);

    // Test - initialize event components with fake pointers and create it
    zsock_t* SRC = g_fakeptr();
    router_t* ROUTER = g_fakeptr();
    zloop_t* REACTOR = g_fakeptr();
    event_t* self = event_new(SRC, ROUTER, REACTOR);

    // Result 1 - the event is created
    assert_non_null(self);

    // Result 2 - the components are stored correctly
    assert_ptr_equal(self->src, SRC);
    assert_ptr_equal(self->router, ROUTER);
    assert_ptr_equal(self->reactor, REACTOR);

    // Result 3 - the message is received
    assert_ptr_equal(self->msg, MSG);

    // Cleanup - destroy the event
    event_destroy(&self);
}

// test constructor for message fails to receive on a non ROUTER socket
static void
s_test_event_new_fail(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - REQ socket is used to simulate receipt of event message -
    //         receiving fails
    will_return(__wrap_zsock_type, ZMQ_REQ);
    will_return(__wrap_zmsg_recv, NULL);

    // Test - try to receive an event - since the receive fails, the
    //        constructor should create an empty message
    event_t* self = event_new(g_fakeptr(), NULL, NULL);

    // Result 1 - the event is created
    assert_non_null(self);

    // Result 2 - the empty message is created
    assert_non_null(self->msg);
    assert_int_equal(zmsg_size(self->msg), 0);

    // Cleanup - destroy the event
    event_destroy(&self);
}

// test construction of event from a message received on a ROUTER socket
static void
s_test_event_new_router(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - simulate receipt of a message on a ROUTER socket
    zframe_t* IDENTITY = zframe_from("IDENTITY");
    zframe_t* DELIMITER = zframe_new_empty();
    zmsg_t* MSG = zmsg_new();
    s_setup_recvmsg_router(IDENTITY, DELIMITER, MSG);

    // Test - create an event to receive message from ROUTER socket
    event_t* self = event_new(NULL, NULL, NULL);

    // Result 1 - event is created
    assert_non_null(self);

    // Result 2 - identity is received
    assert_ptr_equal(self->identity, IDENTITY);

    // Result 3 - message is received
    assert_ptr_equal(self->msg, MSG);

    // Cleanup - free the object pointer
    event_destroy(&self);
}

// test constructor - attempt to receive on a ROUTER socket with no message
static void
s_test_event_new_router_nomessage(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - no message is received on a ROUTER
    will_return(__wrap_zsock_type, ZMQ_ROUTER);
    will_return(__wrap_zframe_recv, NULL);

    // Test - try to create an event on the ROUTER - event shouldn't be
    //        created for ROUTER should start with identity
    event_t* self = event_new(NULL, NULL, NULL);

    // Result - event is not created
    assert_null(self);
}

// test constructor - for a truncated message received on a ROUTER socket
static void
s_test_event_new_router_msgtruncated(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - simulate receipt of a truncated message on a ROUTER socket.
    //         First, receive the identity...
    zframe_t* IDENTITY = zframe_from("IDENTITY");
    will_return(__wrap_zsock_type, ZMQ_ROUTER);
    will_return(__wrap_zframe_recv, IDENTITY);

    // ... and receive nothing after
    will_return(__wrap_zsock_rcvmore, 0);

    // Test - create an event for the message - this will provoke an
    //        error because a delimiter frame is expected after identity
    event_t* self = event_new(NULL, NULL, NULL);

    // Result 1 - event is created
    assert_non_null(self);

    // Result 2 - error message is set
    assert_non_null(self->errmsg);

    // Result 3 - identity is stored
    assert_ptr_equal(self->identity, IDENTITY);

    // Result 4 - no message is received
    assert_null(self->msg);

    // Cleanup - destroy the test object
    event_destroy(&self);
}

// test constructor - message with a non-empty delimiter received on a
// ROUTER
static void
s_test_event_new_router_nonemptydelimiter(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - simulate receipt of a message with a non-empty delimiter
    //         on a ROUTER socket 
    zframe_t* IDENTITY = zframe_from("IDENTITY");
    zmsg_t* MSG = zmsg_new();
    zframe_t* DELIMITER = zframe_from("NON EMPTY");
    s_setup_recvmsg_router(IDENTITY, DELIMITER, MSG);

    // Test - try to create an event for a message from DEALER socket -
    //        this will provoke an error because the client must explicitly
    //        send an empty delimiter frame when using a DEALER socket
    event_t* self = event_new(NULL, NULL, NULL);

    // Result 1 - event is created
    assert_non_null(self);

    // Result 2 - error message is set
    assert_non_null(self->errmsg);

    // Result 3 - identity is received
    assert_ptr_equal(self->identity, IDENTITY);

    // Result 4 - message is received
    assert_ptr_equal(self->msg, MSG);

    // Cleanup - free the object pointer
    event_destroy(&self);
}

// test destructor
static void
s_test_event_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the test object
    event_t* self = zmalloc(sizeof(event_t));
    self->msg = zmsg_new();
    self->errmsg = strdup("ERROR MSG");
    self->identity = zframe_new_empty();

    // Test - destroy it    
    event_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test event_router() method
static void
s_test_event_router(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the event router
    router_t* ROUTER = g_fakeptr();
    event_t self = { router: ROUTER };
    assert_ptr_equal(event_router(&self), ROUTER);
}

// test event_reactor() method
static void
s_test_event_reactor(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the reactor for the event
    zloop_t* REACTOR = g_fakeptr();
    event_t self = { reactor: REACTOR };
    assert_ptr_equal(event_reactor(&self), REACTOR);
}

// test event_msg() method
static void
s_test_event_msg(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the event message
    zmsg_t* MSG = g_fakeptr();
    event_t self = { msg: MSG };
    assert_ptr_equal(event_msg(&self), MSG);
}

// test event_set_error() method
static void
s_test_event_set_error(
    void** state
){
    // unused parameter
    (void)state;

    // Test - set an error message to the event
    event_t self = { errmsg: NULL };
    const char ERROR_MSG[] = "ERROR MSG";
    event_set_error(&self, ERROR_MSG);

    // Result - error message is stored
    assert_string_equal(self.errmsg, ERROR_MSG);

    // Cleanup - free the error message
    zstr_free(&self.errmsg);
}

// test the event_dispatch() method
static void
s_test_event_dispatch(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - setting up a function call handler that handles event
    event_t self = { identity: NULL, errmsg: NULL};
    s_setup_handler(&self);

    // Test - dispatch an event to a simulated function call handler
    int rc = event_dispatch(&self, NULL, NULL);

    // Result - returns successfully - function handler is verified at
    //          the wrapper function for handler_handle() method
    assert_int_equal(rc, 0);
}

// test the event_dispatch() method for a forwarding handler
static void
s_test_event_dispatch_forward(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - setting up a forwarding handler...
    handler_t* HANDLER = g_fakeptr();
    const char TOKEN[] = "TOKEN";
    will_return(__wrap_zmsg_popstr, TOKEN);
    will_return(__wrap_zhashx_lookup, HANDLER);

    // ... to forward the event
    will_return(__wrap_handler_is_fwd, true);
    expect_value(__wrap_handler_forward, self, HANDLER);
    will_return(__wrap_handler_forward, 0);

    // Test - dispatch an event to the forwarding handler
    event_t self = { identity: NULL , errmsg: NULL };
    int rc = event_dispatch(&self, NULL, NULL);

    // Result - returns successfully - forwarding handler is verified at
    //          the wrapper function for handler_forward() method
    assert_int_equal(rc, 0);
}

// test the event_dispatch() method with client identity
static void
s_test_event_dispatch_identity(
    void** state
){
    // unused parameter
    (void)state;

    // Setup 1 - create the test object
    zmsg_t* MSG =  g_fakeptr();
    zsock_t* SRC = g_fakeptr();
    event_t self = { 
        msg: MSG,
        src: SRC,
        errmsg: NULL
    };

    // Setup 2 - receive the event with client identity
    will_return(__wrap_zmsg_popstr, "$CLIENT");
    will_return(__wrap_zmsg_pop, zframe_from("IDENTITY"));
    
    // Setup 3 - simulate a function handler that handles the event
    s_setup_handler(&self);

    // Setup 4 - preparing an auto-generated response
    will_return(__wrap_zsock_type, ZMQ_REQ);
    expect_value(__wrap_zframe_send, dest, SRC);
    expect_value(__wrap_zsock_vsend, picture, "s");

    // Test - dispatch the event to the handler which doesn't generates
    //        a reply
    int rc = event_dispatch(&self, NULL, NULL);

    // Result - returns successfully
    assert_int_equal(rc, 0);

    // Cleanup - free the identity frame
    zframe_destroy(&self.identity);
}

// test the event_dispatch() method when application is shutdown
static void
s_test_event_dispatch_shutdown(
    void** state
){
    // unused parameter
    (void)state;

    // Test - dispatch a termination message
    event_t self = { identity: NULL, errmsg: NULL };
    will_return(__wrap_zmsg_popstr, "$TERM");
    int rc = event_dispatch(&self, NULL, NULL);

    // Result - returns code for termination
    assert_int_equal(rc, 1);
}

// test the event_dispatch() method to send message to default route
static void
s_test_event_dispatch_default(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - prepare to send an unhandled message to a default route
    zsock_t* DEFAULT_ROUTE = g_fakeptr();
    will_return(__wrap_zmsg_popstr, "UNHANDLED");
    will_return(__wrap_zhashx_lookup, NULL);
    expect_value(__wrap_zsock_send, self, DEFAULT_ROUTE);
    will_return(__wrap_zsock_send, 0);

    // Test - dispatch the event
    event_t self = { identity: NULL, errmsg: NULL };
    int rc = event_dispatch(&self, NULL, DEFAULT_ROUTE);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// test the event_dispatch() method - fail to send message to default route
static void
s_test_event_dispatch_default_fail(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - prepare an unhandled message - failed to be send to the
    //         default route
    zsock_t* DEFAULT_ROUTE = g_fakeptr();
    will_return(__wrap_zmsg_popstr, "UNHANDLED");
    will_return(__wrap_zhashx_lookup, NULL);
    expect_value(__wrap_zsock_send, self, DEFAULT_ROUTE);
    will_return(__wrap_zsock_send, -1);

    // Test - try to dispatch the event
    event_t self = { identity: NULL, errmsg: NULL };
    int rc = event_dispatch(&self, NULL, DEFAULT_ROUTE);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - send fail error is set
    assert_non_null(self.errmsg);

    // Cleanup - free up error message
    zstr_free(&self.errmsg);
}

// test the event_dispatch() method for an unhandled message
static void
s_test_event_dispatch_unhandled(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - prepare an unhandled message
    will_return(__wrap_zmsg_popstr, "UNHANDLED");
    will_return(__wrap_zhashx_lookup, NULL);

    // Test -  try to dispatch the event with no default route
    event_t self = { identity:NULL, errmsg: NULL };
    int rc = event_dispatch(&self, NULL, NULL);

    // Result 1 - empty event error is set
    assert_non_null(self.errmsg);

    // Result 2 - returns successfully
    assert_int_equal(rc, 0);

    // Cleanup - free the error message
    zstr_free(&self.errmsg);
}

// test the event_dispatch() method for an empty message
static void
s_test_event_dispatch_emptymessage(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to dispatch an event with empty message
    will_return(__wrap_zmsg_popstr, NULL);
    event_t self = { identity: NULL, errmsg: NULL };
    int rc = event_dispatch(&self, NULL, NULL);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - empty event error is set
    assert_non_null(self.errmsg);

    // Cleanup - free the error message
    zstr_free(&self.errmsg);
}

// test the event_dispatch() method for missing client identity
static void
s_test_event_dispatch_noidentity(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to dispatch an event with missing client identity
    event_t self = { msg: g_fakeptr() };
    will_return(__wrap_zmsg_popstr, "$CLIENT");
    will_return(__wrap_zmsg_pop, NULL);
    int rc = event_dispatch(&self, NULL, NULL);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - empty event error is set
    assert_non_null(self.errmsg);
    
    // Cleanup - free the error message
    zstr_free(&self.errmsg);
}

// test the event_reply() method for non-ROUTER socket
static void
s_test_event_reply(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - simulate a response via REQ socket
    zsock_t* SRC = g_fakeptr();
    const char REPLY[] = "REPLY";
    will_return(__wrap_zsock_type, ZMQ_REQ);
    expect_value(__wrap_zframe_send, dest, SRC);
    expect_value(__wrap_zsock_vsend, picture, REPLY);

    // Test - send reply to the event
    event_t self = { identity: zframe_from("IDENTITY"), src: SRC };
    event_reply(&self, REPLY, NULL);

    // Result - identity is cleared
    assert_null(self.identity);
}

// test the event_reply() method for ROUTER socket
static void
s_test_event_reply_router(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - simulate a response via ROUTER socket
    zsock_t* SRC = g_fakeptr();
    const char REPLY[] = "REPLY";
    will_return(__wrap_zsock_type, ZMQ_ROUTER);
    expect_value_count(__wrap_zframe_send, dest, SRC, 2);
    expect_value(__wrap_zsock_vsend, picture, REPLY);

    // Test - send reply to the event
    event_t self = { identity: zframe_from("IDENTITY"), src: SRC };    
    event_reply(&self, REPLY, NULL);

    // Result - identity is cleared
    assert_null(self.identity);
}

// self-test function
int
event_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_forward),
        cmocka_unit_test(s_test_s_forward_fail),
        cmocka_unit_test(s_test_event_new),
        cmocka_unit_test(s_test_event_new_fail),
        cmocka_unit_test(s_test_event_new_router),
        cmocka_unit_test(s_test_event_new_router_nomessage),
        cmocka_unit_test(s_test_event_new_router_msgtruncated),
        cmocka_unit_test(s_test_event_new_router_nonemptydelimiter),
        cmocka_unit_test(s_test_event_destroy),
        cmocka_unit_test(s_test_event_router),
        cmocka_unit_test(s_test_event_reactor),
        cmocka_unit_test(s_test_event_msg),
        cmocka_unit_test(s_test_event_set_error),
        cmocka_unit_test(s_test_event_dispatch),
        cmocka_unit_test(s_test_event_dispatch_forward),
        cmocka_unit_test(s_test_event_dispatch_identity),
        cmocka_unit_test(s_test_event_dispatch_shutdown),
        cmocka_unit_test(s_test_event_dispatch_default),
        cmocka_unit_test(s_test_event_dispatch_default_fail),
        cmocka_unit_test(s_test_event_dispatch_unhandled),
        cmocka_unit_test(s_test_event_dispatch_emptymessage),
        cmocka_unit_test(s_test_event_dispatch_noidentity),
        cmocka_unit_test(s_test_event_reply),
        cmocka_unit_test(s_test_event_reply_router)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
