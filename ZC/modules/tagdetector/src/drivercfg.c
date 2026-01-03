/**
 * drivercfg.c  Reader driver configuration.
 *
 *  Created on: 15-Jul-2019
 *      Author: procters
 */

#include "zcphase2.h"

#include "drivercfg.h"
#include "sockaddr.h"


/*
  Class: drivercfg_t
    Reader driver configuration.
*/
struct _drivercfg {
    const char*         task;       // the reader driver task name
    sockaddr_t*         addr;       // the reader driver socket address
    int                 mode;       // the reader mode
};


/*

  Group: Public Methods
  ________________________

 */

/*
  Constructor: drivercfg_new
    Constructs a new instance of the <drivercfg_t> class.

  Parameters:
    task - The reader driver task name.
    params - The driver configuration parameters.
    mode - The reader mode (zero means use the default mode).

  Returns:
    A pointer to the newly created object.
*/
drivercfg_t*
drivercfg_new(
    const char* task,
    const char* params,
    int mode
){
    // parse the driver configuration
    char ipaddr[32];
    intptr_t port;
    if (sscanf(params, "%*[^/]/%ld/%[^/]/", &port, ipaddr) != 2)
        return NULL;

    // allocate storage
    drivercfg_t* self = zmalloc(sizeof(drivercfg_t));
    assert(self);

    // store the task name and reader mode, and create the socket address
    self->task = task;
    self->mode = mode;
    self->addr = sockaddr_new(ipaddr, port);

    // return the new object
    return self;
}

/*
  Destructor: drivercfg_destroy
    Destroys a <drivercfg_t> object and nullifies the pointer to the object.

  Parameters:
    p_self - A pointer to the object pointer.
*/
void
drivercfg_destroy(
    drivercfg_t** p_self
){
    drivercfg_t* self = *p_self;
    if (self) {
        // destroy the socket address
        sockaddr_destroy(&self->addr);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

/*
  Method: drivercfg_task
    Accesses the reader driver task name.

  Parameters:
    self - A pointer to the object.

  Returns:
    The reader driver task name.
*/
const char*
drivercfg_task(
    drivercfg_t* self
){
    return self->task;
}

/*
  Method: drivercfg_addr
    Accesses the reader driver socket address.

  Parameters:
    self - A pointer to the object.

  Returns:
    The reader driver socket address.
*/
// access the reader driver socket address
sockaddr_t*
drivercfg_addr(
    drivercfg_t* self
){
    return self->addr;
}

/*
  Method: drivercfg_mode
    Accesses the reader mode.

  Parameters:
    self - A pointer to the object.

  Returns:
    The reader mode.
*/
// access the reader mode
int
drivercfg_mode(
    drivercfg_t* self
){
    return self->mode;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
 * Wrapper functions
 */

// wrap the sockaddr_new() function
sockaddr_t*
__wrap_sockaddr_new(
    const char* ipaddr,
    int port
){
    // unchecked parameters
    (void)ipaddr;
    (void)port;

    // return the mock result
    return mock_type(sockaddr_t*);
}

// wrap the sockaddr_destroy() function
void
__wrap_sockaddr_destroy(
    sockaddr_t** p_self
){
    // nullify the pointer
    *p_self = NULL;
}


/****
 * Tests
 */

// test constructor
static void
s_test_drivercfg_new(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create a socket address
    sockaddr_t* ADDR = g_fakeptr();
    will_return(__wrap_sockaddr_new, ADDR);

    // Test - create a reader driver configuration
    const char NAME[] = "NAME";
    const int MODE = 89;
    drivercfg_t* self = drivercfg_new(NAME,
          "anything/55555/127.0.0.1/", MODE);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_string_equal(self->task, NAME);
    assert_ptr_equal(self->addr, ADDR);
    assert_int_equal(self->mode, MODE);

    // Cleanup - destroy the object
    drivercfg_destroy(&self);
}

// test constructor for invalid configuration
static void
s_test_drivercfg_new_invalid(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to create an invalid reader driver configuration
    drivercfg_t* self = drivercfg_new(NULL, "INVALID_CONFIG", 0);

    // Result - the object is not created
    assert_null(self);
}

// test destructor
static void
s_test_drivercfg_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Test - destroy the test object
    drivercfg_t* self = malloc(sizeof(drivercfg_t));
    drivercfg_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test drivercfg_task()
static void
s_test_drivercfg_task(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the reader driver task name
    const char NAME[] = "NAME";
    drivercfg_t self = { .task = NAME };
    const char* task = drivercfg_task(&self);

    // Result - reader driver task is assigned
    assert_string_equal(task, NAME);
}

// test drivercfg_addr()
static void
s_test_drivercfg_addr(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the reader driver socket address
    sockaddr_t* ADDR = g_fakeptr();
    drivercfg_t self = { .addr = ADDR };
    sockaddr_t* address = drivercfg_addr(&self);

    // Result - reader driver socket address is assigned
    assert_ptr_equal(address, ADDR);
}

// self-test function
int
drivercfg_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_drivercfg_new),
        cmocka_unit_test(s_test_drivercfg_new_invalid),
        cmocka_unit_test(s_test_drivercfg_destroy),
        cmocka_unit_test(s_test_drivercfg_task),
        cmocka_unit_test(s_test_drivercfg_addr)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
