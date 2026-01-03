/**
 * msghandler.c Message handler.
 *
 *  Created on: 30-Mar-2017
 *      Author: procters
 */

#include <assert.h>
#include <stdlib.h>
#include <stdio.h>

#include "msghandler.h"


/****
  Data structures
 */

// the class definition
struct _msghandler {
    msghandler_fn*  fn;         // the message handler function
    void*           receiver;   // the message receiver
};


/****
  Implementation
 */

// constructor
msghandler_t*
msghandler_new(
    msghandler_fn* fn,
    void* receiver
){
    // allocate storage
    msghandler_t* self = malloc(sizeof(msghandler_t));
    assert(self);

    // populate the structure
    self->fn = fn;
    self->receiver = receiver;

    // return the new object
    return self;
}

// destructor
void
msghandler_destroy(
    msghandler_t** p_self
){
    msghandler_t* self = *p_self;
    if (self) {
        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// handle a message
int
msghandler_handle(
    msghandler_t* self,
    const char* msg,
    void* arg
){
    // call the handler function
    return (*self->fn)(self->receiver, msg, arg);
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"

static int
s_handle(
    void* receiver,
    const char* msg,
    void* arg
){
    // check that we received the expected parameters
    check_expected(receiver);
    check_expected(msg);
    check_expected(arg);

    // return mock value
    return mock_type(int);
}

// test the constructor
static void
s_test_msghandler_new(
    void** state
){
    // unused parameters
    (void)state;

    // Test - create a msghandler_t object
    msghandler_fn* HANDLER_FN = g_fakeptr();
    void* RECEIVER = g_fakeptr();
    msghandler_t* self = msghandler_new(HANDLER_FN, RECEIVER);

    // Result 1 - object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_ptr_equal(self->fn, HANDLER_FN);
    assert_ptr_equal(self->receiver, RECEIVER);

    // Cleanup - destroy the object
    msghandler_destroy(&self);
}

// test the destructor
static void
s_test_msghandler_destroy(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create a (fake) msghandler_t object
    msghandler_t* self = malloc(sizeof(msghandler_t));

    // Test - destroy the object
    msghandler_destroy(&self);

    // Result - the object pointer is nullified
    assert_null(self);
}

// test the msghandler_handle function
static void
s_test_msghandler_handle(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - begin with the creation of the test object...
    void* RECEIVER = g_fakeptr();
    msghandler_t* self = msghandler_new(s_handle, RECEIVER);

    // ... then prepare s_handle() function to return RETURN_VALUE
    char MESSAGE[] = "Test Data";
    void* ARG = g_fakeptr();
    const int RETURN_VALUE = 123;
    expect_value(s_handle, receiver, RECEIVER);
    expect_value(s_handle, msg, MESSAGE);
    expect_value(s_handle, arg, ARG);
    will_return(s_handle, RETURN_VALUE);

    // Test - handle the message - the receiver, message and arg are
    //        verified in the s_handle() function
    int rc = msghandler_handle(self, MESSAGE, ARG);

    // Result - handler returns RETURN_VALUE
    assert_int_equal(rc, RETURN_VALUE);

    // Cleanup - destroy the object
    msghandler_destroy(&self);
}

// self-test function
int
msghandler_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_msghandler_new),
        cmocka_unit_test(s_test_msghandler_destroy),
        cmocka_unit_test(s_test_msghandler_handle)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
