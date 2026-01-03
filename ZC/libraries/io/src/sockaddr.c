/**
 * sockaddr.c   IP socket address.
 *
 *  Created on: 27-Mar-2017
 *      Author: procters
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <netinet/in.h>

#include "sockaddr.h"


/****
  Implementation
 */

// constructor
sockaddr_t*
sockaddr_new(
    const char* ipaddr,
    int port
){
    // check that the IP address is valid
    in_addr_t addr = ipaddr? inet_addr(ipaddr): INADDR_ANY;
    if (addr == INADDR_NONE)
        return NULL;

    // allocate space
    sockaddr_t* self = malloc(sizeof(sockaddr_t));
    assert(self);

    // initialise the structure
    memset(self, 0, sizeof *self);

    // populate the structure
    self->sin_family = AF_INET;
    self->sin_addr.s_addr = addr;
    self->sin_port = htons(port);

    // return the new object
    return self;
}

// destructor
void
sockaddr_destroy(
    sockaddr_t** p_self
){
    sockaddr_t* self = *p_self;
    if (self) {
        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// access the port number
int
sockaddr_port(
    sockaddr_t* self
){
    return ntohs(self->sin_port);
}

// set the port number
void
sockaddr_set_port(
    sockaddr_t* self,
    int port
){
    self->sin_port = htons(port);
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"

// test constructor
static void
s_test_sockaddr_new(
    void** state
){
    // unused parameters
    (void)state;

    // Test - create a sockaddr_t object
    const int PORTNUM = 55555;
    sockaddr_t* addr = sockaddr_new("127.0.0.1", PORTNUM);

    // Result 1 - object is created
    assert_non_null(addr);

    // Result 2 - member variables are assigned
    assert_int_equal(addr->sin_family, AF_INET);
    assert_int_equal(addr->sin_addr.s_addr, 
          ((127) + (0) + (0) + (1 * 256 * 256 * 256)));
    assert_int_equal(addr->sin_port, htons(PORTNUM));

    // Cleanup - destroy the object
    sockaddr_destroy(&addr);
}

// test constructor to socket address with an invalid IP
static void
s_test_sockaddr_new_invalid(
    void** state
){
    // unused parameters
    (void)state;

    // Test - try to create the test object with an invalid IP address
    sockaddr_t* addr = sockaddr_new("", 55555);

    // Result - no object created
    assert_null(addr);
}

// test destructor
static void
s_test_sockaddr_destructor(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the (fake) test object
    sockaddr_t* addr = malloc(sizeof(sockaddr_t));

    // Test - destroy the object
    sockaddr_destroy(&addr);

    // Result - the object pointer is nullified
    assert_null(addr);
}

// test accessors
static void
s_test_sockaddr_accessors(
    void** state
){
    // unused parameters
    (void)state;

    // Test - set the port number and verify it is set correctly
    const int PORTNUM = 55555;
    sockaddr_t addr;
    sockaddr_set_port(&addr, PORTNUM);
    assert_int_equal(sockaddr_port(&addr), PORTNUM);
}

// self-test function
int
sockaddr_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_sockaddr_new),
        cmocka_unit_test(s_test_sockaddr_new_invalid),
        cmocka_unit_test(s_test_sockaddr_destructor),
        cmocka_unit_test(s_test_sockaddr_accessors)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
