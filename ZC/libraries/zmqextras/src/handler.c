/**
 * handler.c    Event handler.
 *
 *  Created on: 19-Dec-2016
 *      Author: procters
 */

#include <czmq.h>

#include "event.h"
#include "handler.h"


/****
  Data structures
 */

// the class definition
struct _handler {
    handler_fn* fn;         // the handler function
    void*       receiver;   // the event receiver
    char*       prefix;     // the prefix, for forwarded events
};


/****
  Implementation
 */

// constructor
handler_t*
handler_new(
    handler_fn* fn,
    void* receiver
){
    // allocate storage
    handler_t* self = zmalloc(sizeof(handler_t));
    assert(self);

    // populate the structure
    self->fn = fn;
    self->receiver = receiver;

    // return the new object
    return self;
}

// constructor for forwarding handler
handler_t*
handler_new_fwd(
    zsock_t* dst,
    const char* prefix
){
    // for a forwarding handler, the "receiver" is a list of sockets
    zlistx_t* dsts = zlistx_new();
    assert(dsts);
    zlistx_add_end(dsts, dst);

    // create the handler with no handler function
    handler_t* self = handler_new(NULL, dsts);

    // if we have a prefix, store it
    if (prefix)
        self->prefix = strdup(prefix);

    // return the new object
    return self;
}

// constructor for null handler
handler_t*
handler_new_null(
    void
){
    return handler_new(NULL, NULL);
}

// destructor
void
handler_destroy(
    handler_t** p_self
){
    handler_t* self = *p_self;
    if (self) {
        // if this is a forwarding handler
        if (handler_is_fwd(self)) {
            // destroy the list of destinations
            zlistx_destroy((zlistx_t**)&self->receiver);
        }

        // free the prefix string
        zstr_free(&self->prefix);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// is this a forwarding handler?
bool
handler_is_fwd(
    handler_t* self
){
    // if receiver but no handler function, this is a forwarding handler
    return self->receiver && !self->fn;
}

// add a destination to a forwarding handler
void
handler_add_dst(
    handler_t* self,
    zsock_t* dst
){
    assert(!self->fn);
    zlistx_t* dsts = self->receiver;
    zlistx_add_end(dsts, dst);
}

// forward a message
int
handler_forward(
    handler_t* self,
    zmsg_t* msg,
    zframe_t** identity
){
    // if we have a prefix, prepend it to the message
    if (self->prefix)
        zmsg_pushstr(msg, self->prefix);

    // find the first destination
    zsock_t* dst = zlistx_first(self->receiver);

    // if we have an originating client identity
    if (*identity) {
        // if we are forwarding back to the client via the ROUTER socket
        if (zsock_type(dst) == ZMQ_ROUTER) {
            // the ROUTER socket must be the only destination
            assert(zlistx_size(self->receiver) == 1);

            // prepend the client identity and delimiter frames
            zframe_t* delimiter = zframe_new_empty();
            zmsg_prepend(msg, &delimiter);
            zmsg_prepend(msg, identity);
        }
        else {
            // prepend the originating client identity to the message
            zmsg_prepend(msg, identity);
            zmsg_pushstr(msg, "$CLIENT");
        }
    }

    // send the message to each destination
    int rc = 0;
    while (dst) {
        // send the message to the destination
        if (zsock_send(dst, "m", msg) < 0) {
            // the send failed
            rc = -1;
        }

        // move to the next destination
        dst = zlistx_next(self->receiver);
    }

    // return the result code
    return rc;
}

// handle an event
void
handler_handle(
    handler_t* self,
    event_t* event
){
    // call the handler function
    if (self->fn)
        (*self->fn)(self->receiver, event);
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
 * Helpers
 */

// test function that handler can handle
static void
s_handler_function(
    void* receiver,
    event_t* event
){
    // check expected parameters
    check_expected(receiver);
    check_expected(event);
}

// push messages
zmsg_t*
s_create_msg(
    const char* str
){
    // create a message and push given string
    zmsg_t* msg = zmsg_new();
    assert(msg);
    zmsg_addstr(msg, str);

    // return message
    return msg;
}

// setup to test handler_forward() method with client identity
zmsg_t*
s_setup_handler_forward(
    handler_t* self,
    int send_retval
){
    // add a (fake) destination to the handler
    zlistx_add_end(self->receiver, g_fakeptr());

    // create a forward message with identity
    zmsg_t* msg = s_create_msg("FORWARD MESSAGE");

    // prepare the call of __wrap_zsock_send() function
    will_return(__wrap_zsock_send, send_retval);

    // return message
    return msg;
}


/****
 * Wrapper functions
 */

// wrap the zmsg_prepend() function
int
__wrap_zmsg_prepend(
    zmsg_t* self,
    zframe_t** frame_p
){
    // unchecked parameter
    (void)self;

    // destroy the frame
    zframe_destroy(frame_p);

    // return successfully
    return 0;
}

// wrap the zmsg_pushstr() function
int
__wrap_zmsg_pushstr(
    zmsg_t* self,
    const char *string
){
    // unchecked parameter
    (void)self;

    // check expected parameter
    check_expected(string);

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
    (void)self;
    (void)picture;

    // return mock result
    return mock_type(int);
}


/****
 * Tests
 */

// test the constructor
static void
s_test_handler_new(
    void** state
){
    // unused parameter
    (void)state;

    // Test - create a function handler using a fake handler function and
    //        a fake receiver
    handler_fn* FUNCTION = g_fakeptr();
    void* RECEIVER = g_fakeptr();
    handler_t* self = handler_new(FUNCTION, RECEIVER);

    // Result 1 - object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_ptr_equal(self->fn, FUNCTION);
    assert_ptr_equal(self->receiver, RECEIVER);

    // Cleanup - free the test object
    handler_destroy(&self);
}

// test handler_new_fwd() method
static void
s_test_handler_new_fwd(
    void** state
){
    // unused parameter
    (void)state;

    // Test - create a forwarding handler using a fake destination socket
    //        and a prefix
    zsock_t* DST = g_fakeptr();
    const char* PREFIX = "PREFIX";
    handler_t* self = handler_new_fwd(DST, PREFIX);

    // Result 1 - object created
    assert_non_null(self);

    // Result 2 - no function is stored but prefix is assigned
    assert_ptr_equal(self->fn, NULL);
    assert_string_equal(self->prefix, PREFIX);

    // Result 3 - the destination socket is added to the handler
    zsock_t* dst = zlistx_first(self->receiver);
    assert_ptr_equal(dst,DST);

    // Cleanup - destroy the object pointer
    handler_destroy(&self);
}

// test handler_new_null() method
static void
s_test_handler_new_null(
    void** state
){
    // unused parameter
    (void)state;

    // Test - create a null handler
    handler_t* self = handler_new_null();

    // Result 1 - object is created
    assert_non_null(self);

    // Result 2 - the components are unassigned
    assert_null(self->fn);
    assert_null(self->receiver);

    // Cleanup - free the object pointer
    handler_destroy(&self);
}

// test the destructor
static void
s_test_handler_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the test object
    handler_t* self = malloc(sizeof(handler_t));
    self->prefix = strdup("PREFIX");
    self->receiver = zlistx_new();
    self->fn = NULL;

    // Test - destroy the object
    handler_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test handler_is_fwd() function
static void
s_test_handler_is_fwd(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the test object, create a fake receiver and assign
    //         nothing to handler funtion for it is a forwarding handler
    handler_t self = { receiver: g_fakeptr(), fn: NULL };

    // Test - check if the handler is a forwarding handler
    assert_true(handler_is_fwd(&self));
}

// test handler_is_fwd() function for non forwarding handler
static void
s_test_handler_is_fwd_false(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the test object, create a fake receiver and assign
    //         a (fake) handler funtion for it isn't a forwarding handler
    handler_t self = { receiver: g_fakeptr(), fn: g_fakeptr() };

    // Test - check if the handler is not a forwarding handler
    assert_false(handler_is_fwd(&self));
}

// test handler_add_dst() method
static void
s_test_handler_add_dst(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create a forwarding handler
    zlistx_t* dsts = zlistx_new();
    handler_t self = { fn: NULL, receiver: dsts };

    // Test - add a (fake) destination to it
    zsock_t* DST = g_fakeptr();
    handler_add_dst(&self, DST);

    // Result - the destination is added to the handler
    zsock_t* dst = zlistx_first(self.receiver);
    assert_ptr_equal(dst,DST);

    // Cleanup - free the destination-list
    zlistx_destroy(&dsts);
}

// test handler_forward() method
static void
s_test_handler_forward(
    void** state
){
    // unused parameter
    (void)state;

    // Setup 1 - prepend a prefix message to the handler
    const char* PREFIX = "PREFIX";
    handler_t self = {
        receiver: zlistx_new(),
        prefix: (char*)PREFIX
    };
    expect_value(__wrap_zmsg_pushstr, string, PREFIX);

    // Setup 2 - prepare setup for testing the handler_forward() function
    //           where sending succeeds
    zmsg_t* msg = s_setup_handler_forward(&self, 0);

    // Test - forward the message
    zframe_t *identity = NULL;
    int rc = handler_forward(&self, msg, &identity);

    // Result - message send successfully
    assert_int_equal(rc, 0);

    // Cleanup - free the message and receiver
    zmsg_destroy(&msg);
    zlistx_destroy((zlistx_t**)&self.receiver);
}

// test handler_forward() method for a failed send
static void
s_test_handler_forward_fail(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - prepare the setup to handler_forward() where sending fails
    handler_t self = {
        receiver: zlistx_new(),
        prefix: NULL
    };
    zmsg_t* msg = s_setup_handler_forward(&self, -1);

    // Test - try to forward the message
    zframe_t *identity = NULL;
    int rc = handler_forward(&self, msg, &identity);

    // Result - message sending failed
    assert_int_equal(rc, -1);

    // Cleanup - free the message and the receiver
    zmsg_destroy(&msg);
    zlistx_destroy((zlistx_t**)&self.receiver);
}

// test handler_forward() method with client identity for a ROUTER socket
static void
s_test_handler_forward_router(
    void** state
){
    // unused parameter
    (void)state;

    // Setup 1 - create a handler to be forwarded to a ROUTER socket
    handler_t self = {
        receiver: zlistx_new(),
        prefix: NULL
    };
    will_return(__wrap_zsock_type, ZMQ_ROUTER);

    // Setup 2 - prepare the setup for testing handler_forward() function where
    //           sending succeeds
    zmsg_t* msg = s_setup_handler_forward(&self, 0);

    // Test - forward the message
    zframe_t* identity = zframe_from("IDENTITY");
    int rc = handler_forward(&self, msg, &identity);

    // Result - message send successfully
    assert_int_equal(rc, 0);

    // Cleanup - free the message and receiver
    zmsg_destroy(&msg);
    zlistx_destroy((zlistx_t**)&self.receiver);
}

// test handler_forward() method for a REQ socket
static void
s_test_handler_forward_other(
    void** state
){
    // unused parameter
    (void)state;

    // Setup 1 - create a handler to forward the message to a REQ socket
    handler_t self = {
        receiver: zlistx_new(),
        prefix: NULL
    };
    will_return(__wrap_zsock_type, ZMQ_REQ);
    expect_value(__wrap_zmsg_pushstr, string, "$CLIENT");

    // Setup 2 - prepare the setup for testing handler_forward() function
    //           where sending succeeds
    zmsg_t* msg = s_setup_handler_forward(&self, 0);

    // Test - forward the message
    zframe_t* identity = zframe_from("IDENTITY");
    int rc = handler_forward(&self, msg, &identity);

    // Result - message is sent successfully
    assert_int_equal(rc, 0);

    // Cleanup - destroy the message and receiver
    zmsg_destroy(&msg);
    zlistx_destroy((zlistx_t**)&self.receiver);
}

// test handler_handle() method 
static void
s_test_handler_handle(
    void** state
){
    // unused parameter
    (void)state;

    // Setup 1 - create the test object using fake receiver and event
    void* RECEIVER = g_fakeptr();
    event_t* EVENT = g_fakeptr();
    handler_t self = { 
        fn: s_handler_function,
        receiver: RECEIVER
    };

    // Setup 2 - check the values of receiver and event in the handler function
    expect_value(s_handler_function, receiver, RECEIVER);
    expect_value(s_handler_function, event, EVENT);

    // Test - handle the event - result is checked in the handler function
    handler_handle(&self, EVENT);
}

// self-test function
int
handler_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_handler_new),
        cmocka_unit_test(s_test_handler_new_fwd),
        cmocka_unit_test(s_test_handler_new_null),
        cmocka_unit_test(s_test_handler_destroy),
        cmocka_unit_test(s_test_handler_is_fwd),
        cmocka_unit_test(s_test_handler_is_fwd_false),
        cmocka_unit_test(s_test_handler_add_dst),
        cmocka_unit_test(s_test_handler_forward),
        cmocka_unit_test(s_test_handler_forward_fail),
        cmocka_unit_test(s_test_handler_forward_router),
        cmocka_unit_test(s_test_handler_forward_other),
        cmocka_unit_test(s_test_handler_handle)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
