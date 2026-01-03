/**
 * udp.c        UDP socket.
 *
 *  Created on: 27-Mar-2017
 *      Author: procters
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include "udp.h"


/****
  Implementation
 */

// constructor
udp_t*
udp_new(
    int port
){
    // create the nonblocking UDP socket
    int fd = socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK, IPPROTO_UDP);
    assert(fd >= 0);

    // bind to the specified port
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);
    if (bind(fd, (struct sockaddr*)&addr, sizeof addr) < 0) {
        close(fd);
        return NULL;
    }

    // allocate storage
    udp_t* self = malloc(sizeof(udp_t));
    assert(self);

    // store the file descriptor
    *self = fd;

    // return the new object
    return self;
}

// destructor
void
udp_destroy(
    udp_t** p_self
){
    udp_t* self = *p_self;
    if (self) {
        // close the file descriptor
        close(*self);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"

// create a fake socket
static const int SOCK_VALID = 1;


/****
 * Wrapper functions
 */

// wrap the close() function
int
__wrap_close(
    int fd
){
    // check that we received the expected parameters
    check_expected(fd);

    // return successfully
    return 0;
}

// wrap the socket() function
int
__wrap_socket(
    int domain,
    int type,
    int protocol
){
    // unchecked parameter
    (void)protocol;
    (void)domain;
    (void)type;

    // return mock result
    return mock_type(int);
}

// wrap the bind() function
int
__wrap_bind(
    int sockfd,
    const struct sockaddr *addr,
    socklen_t addrlen
){
    // unchecked parameter  
    (void)addr;
    (void)addrlen;

    // check that we received the expected parameters
    check_expected(sockfd);

    // return mock result
    return mock_type(int);
}


/****
 * Tests
 */

// test constructor
static void
s_test_udp_new(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - begin with the simulation of socket() function to return
    //         SOCK_VALID...
    will_return(__wrap_socket, SOCK_VALID);
    
    // ... then simulate the call to bind() function to return 0 for
    // successful binding
    expect_value(__wrap_bind, sockfd, SOCK_VALID);
    will_return(__wrap_bind, 0);

    // Test - create a udp session
    udp_t* self = udp_new(55555);
    
    // Result - the udp pointer is a valid socket
    assert_int_equal(*self, SOCK_VALID);

    // Cleanup - free the test object pointer - simulate the call to
    //           close() function within destructor
    expect_value(__wrap_close, fd, SOCK_VALID);
    udp_destroy(&self);
}

// test constructor for a used port
static void
s_test_udp_new_usedport(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - begin with the simulation of the call to socket() function
    //         to return SOCK_VALID....
    will_return(__wrap_socket, SOCK_VALID);
    
    // ... next, simulate the call to bind() function to return -1 for
    // error in binding due to used port...
    expect_value(__wrap_bind, sockfd, SOCK_VALID);
    will_return(__wrap_bind, -1);

    // ... finally, simulate the call to close() function
    expect_value(__wrap_close, fd, SOCK_VALID);

    // Test - create udp session with used port
    udp_t* self = udp_new(55555);
    
    // Result - udp object points to NULL
    assert_null(self);
}

// test destructor
static void
s_test_udp_destroy(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, create a udp session...
    udp_t* self = malloc(sizeof(udp_t));
    *self = SOCK_VALID;

    // ... then simulate the call to close() function
    expect_value(__wrap_close, fd, SOCK_VALID);

    // Test - destroy udp pointer
    udp_destroy(&self);
    
    // Result - udp points to NULL
    assert_null(self);
}

// self-test function
int
udp_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_udp_new),
        cmocka_unit_test(s_test_udp_new_usedport),
        cmocka_unit_test(s_test_udp_destroy)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
