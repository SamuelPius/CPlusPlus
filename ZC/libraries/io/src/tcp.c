/**
 * tcp.c        TCP client.
 *
 *  Created on: 06-Oct-2016
 *      Author: procters
 */

#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>

#include "datasource.h"
#include "tcp.h"


/****
  Constants
 */

#define KEEPALIVE_TIME      10      // time between keepalive probes, sec
#define KEEPALIVE_CNT       3       // unacked probes to kill connection


/****
  Data structures
 */

/*
  Class: tcp_t
    A TCP client.
*/
struct _tcp {
    int             sock;           // the socket
    datasource_t*   src;            // the data source
};


/*

  Group: Private Functions
  ________________________

 */

/*
  Function: s_read
    Reads data from the client socket.

  Parameters:
    buf - A pointer to the buffer in which the data should be stored.
    len - The maximum amount of data to read, in bytes.
    arg - A pointer to the <tcp_t> object.

  Returns:
    The number of bytes read, or -1 if an error occurred.
*/
static ssize_t
s_read(
    char* buf,
    size_t len,
    void* arg
){
    // read data from the socket
    tcp_t* self = arg;
    ssize_t nbytes = read(self->sock, buf, len);
    if (!nbytes) {
        // end-of-file / connection closed
        return -1;
    }

    // check for a non-fatal error
    if (nbytes < 0 && (errno == EAGAIN || errno == EINTR)) {
        // nothing to read, but not an error
        return 0;
    }

    // return the number of bytes read
    return nbytes;
}


/*

  Group: Public Methods
  ________________________

 */

/*
  Constructor: tcp_new
    Constructs a new instance of the <tcp_t> class.

  Returns:
    A pointer to the newly created object.
*/
tcp_t*
tcp_new(
    void
){
    // allocate storage
    tcp_t* self = malloc(sizeof(tcp_t));
    assert(self);
    
    // create the data source
    self->src = datasource_new(s_read, self);
    
    // initialise socket
    self->sock = -1;

    // return the new object
    return self;
}

/*
  Destructor: tcp_destroy
    Destroys a <tcp_t> object and nullifies the pointer to the object.

  Parameters:
    p_self - A pointer to the object pointer.
*/
void
tcp_destroy(
    tcp_t** p_self
){
    tcp_t* self = *p_self;
    if (self) {
        // disconnect
        tcp_disconnect(self);
        
        // destroy the data source
        datasource_destroy(&self->src);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

/*
  Method: tcp_sock
    Accesses the underlying socket descriptor.

  Parameters:
    self - A pointer to the object.

  Returns:
    The underlying socket descriptor, or -1 if the client is not
    connected.
*/
int
tcp_sock(
    tcp_t* self
){
    return self->sock;
}

/*
  Method: tcp_source
    Accesses the <datasource_t> object which can be used to receive data.

  Parameters:
    self - A pointer to the object.

  Returns:
    A pointer to the <datasource_t> object.
*/
datasource_t*
tcp_source(
    tcp_t* self
){
    return self->src;
}

/*
  Method: tcp_is_connected
    Indicates whether the client is connected.

  Parameters:
    self - A pointer to the object.

  Returns:
    True if the client is connected.
*/
bool
tcp_is_connected(
    tcp_t* self
){
    return self && self->sock >= 0;
}

/*
  Method: tcp_connect
    Connects the client to a specified endpoint.

  Parameters:
    self - A pointer to the object.
    addr - A pointer to the endpoint address.
    timeo - The connection timeout, in milliseconds.

  Returns:
    Zero if the connection attempt succeeded, or -1 otherwise.
*/
int
tcp_connect(
    tcp_t* self,
    sockaddr_t* addr,
    unsigned timeo
){
    // if we're already connected, return successfully
    if (tcp_is_connected(self))
        return 0;

    // create the TCP socket
    int sock = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);
    assert(sock >= 0);

    // try to connect - if the connect succeeds, we are writable
    int writable = 1;
    if (connect(sock, (struct sockaddr*)addr, sizeof *addr) < 0) {
        // connect not successful yet - check if in progress
        if (errno != EINPROGRESS) {
            // not in progress - connection has failed
            writable = -1;
        }
        else {
            // connection in progress - generate fd set and timeout...
            fd_set fdset;
            FD_ZERO(&fdset);
            FD_SET(sock, &fdset);
            struct timeval t = { timeo / 1000, (timeo % 1000) * 1000 };

            // ... and wait until writable
            writable = select(sock + 1, NULL, &fdset, NULL, &t);
            if (writable) {
                // socket is writable - check for errors
                int err;
                socklen_t len = sizeof err;
                if (getsockopt(sock, SOL_SOCKET, SO_ERROR, &err, &len) == 0) {
                    // got the error code - check it
                    if (err) {
                        // socket still not ready
                        writable = -1;
                        errno = err;
                    }
                }
                else {
                    // getsockopt failed
                    writable = -1;
                }
            }
        }
    }

    // if the connect failed
    if (writable <= 0) {
        // save the error number
        int err = errno;
        
        // close the socket
        close(sock);

        // restore the error number and return failure code
        errno = writable < 0? err: ETIMEDOUT;
        return -1;
    }

    // enable TCP keepalive
    int keep = 1;
    setsockopt(sock, SOL_SOCKET, SO_KEEPALIVE, &keep, sizeof keep);

    // configure TCP keepalive
    int keeptime = KEEPALIVE_TIME;
    int keepcnt = KEEPALIVE_CNT;
    setsockopt(sock, SOL_TCP, TCP_KEEPIDLE, &keeptime, sizeof keeptime);
    setsockopt(sock, SOL_TCP, TCP_KEEPINTVL, &keeptime, sizeof keeptime);
    setsockopt(sock, SOL_TCP, TCP_KEEPCNT, &keepcnt, sizeof keepcnt);

    // set the timeout
    setsockopt(sock, SOL_TCP, TCP_USER_TIMEOUT, &timeo, sizeof timeo);

    // store the socket
    self->sock = sock;

    // return successfully
    return 0;
}

/*
  Method: tcp_disconnect
    Disconnects the client.

  Parameters:
    self - A pointer to the object.
*/
void
tcp_disconnect(
    tcp_t* self
){
    // if we have a connection
    if (tcp_is_connected(self)) {
        // close it
        shutdown(self->sock, SHUT_RDWR);
        
        // close the socket
        close(self->sock);
        self->sock = -1;
    }
}

/*
  Method: tcp_send
    Sends data via the client.

  Parameters:
    self - A pointer to the object.
    data - A pointer to the data.
    len - The length of the data, in bytes.

  Returns:
    Zero if the data was sent successfully, or -1 otherwise.
*/
int
tcp_send(
    tcp_t* self,
    const void* data,
    size_t len
){
    // make sure we're connected
    if (!tcp_is_connected(self))
        return -1;

    // loop while writing data
    int n;
    bool ok = true;
    const char* ptr = data;
    ssize_t remaining = len;
    while (ok && (n = write(self->sock, ptr, remaining)) != remaining) {
        // check whether we managed to write anything
        if (n > 0) {
            // skip past what we wrote
            ptr += n;
            remaining -= n;
        }
        else if (errno != EAGAIN && errno != EINTR) {
            // unrecoverable error
            ok = false;
        }
    }

    // return success indication
    return ok? 0: -1;
}

/*
  Method: tcp_sendstr
    Sends a null-terminated string via the client.

  Parameters:
    self - A pointer to the object.
    data - A pointer to the string.

  Returns:
    Zero if the string was sent successfully, or -1 otherwise.
*/
int
tcp_sendstr(
    tcp_t* self,
    const char* data
){
    return tcp_send(self, data, strlen(data));
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"

// declare global constants
static const int SOCK_VALID = 1;
static const int SOCK_INVALID = -1;


/****
 * Wrapper functions
 */

// wrap the read() function
ssize_t
__wrap_read(
    int fd, 
    void *buf, 
    size_t count
){  
    // check for a failed read
    ssize_t retval = mock_type(ssize_t);
    if (retval <= 0) {
        errno = mock_type(int);
        return retval;
    }

    // check that we received the expected parameters
    check_expected(fd);
    check_expected(count);
    
    // store the test data
    const char* data = mock_type(const char*);
    strcpy(buf, data);

    // return the mocked result
    return retval;
}

// wrap the datasource_new() function
datasource_t*
__wrap_datasource_new(
    reader_fn* fn,
    void* ctx
){
    // unused parameter
    (void)ctx;
    (void)fn;

    // return mock result
    return mock_type(datasource_t*);
}

// wrap the datasource_destroy() function
void
__wrap_datasource_destroy(
    datasource_t** p_self
){
    // check that we received the expected parameter
    check_expected(*p_self);

    // nullify the pointer
    *p_self = NULL;
}

// wrap the shutdown() function
int
__wrap_shutdown(
    int sockfd,
    int how
){
    // unused parameter
    (void)how;

    // check that we received the expected parameter
    check_expected(sockfd);

    // return successfully
    return 0;
}

// wrap the close() function
int
__wrap_close(
    int fd
){
    // check that we received the expected parameter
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

// wrap the connect() function
int
__wrap_connect(
    int sockfd, 
    const struct sockaddr *addr,
    socklen_t addrlen
){
    // check if the connection returns an error
    int retval = mock_type(int);
    if (retval < 0) {
        errno = mock_type(int);
        return retval;
    }
    // check that we received the expected parameters
    check_expected(sockfd);
    check_expected(addr);
    check_expected(addrlen);
    
    // return mock result
    return retval;
}

// wrap the select() function
int
__wrap_select(
    int nfds,
    fd_set *readfds,
    fd_set *writefds,
    fd_set *exceptfds,
    struct timeval *timeout
){
    // unchecked parameters
    (void)readfds;
    (void)writefds;
    (void)exceptfds;
    (void)timeout;

    // check that we received the expected parameter
    check_expected(nfds);

    // return mock result
    return mock_type(int);
}

// wrap the getsockopt() function
int
__wrap_getsockopt(
    int sockfd,
    int level,
    int optname,
    void *optval,
    socklen_t *optlen
){
    // unchecked parameters
    (void)level;
    (void)optname;
    (void)optlen;

    // check that we received the expected parameter
    check_expected(sockfd);

    // assign the return error code
    int err = mock_type(int);
    if (err)
        memcpy(optval, &err, sizeof(err));

    // return mock result
    return mock_type(int);
}

// wrap the write() function
ssize_t
__wrap_write(
    int fd,
    const void *buf,
    size_t count
){
    // check for a failed write
    ssize_t retval = mock_type(ssize_t);
    if (retval <= 0)
        return retval;

    // check that we received the expected parameters
    check_expected(fd);
    check_expected(buf);
    check_expected(count);

    // return mock result
    return retval;
}


/****
 * Tests
 */

// test s_read() function
static void
s_test_s_read(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, create the test object and initialise socket...
    tcp_t self = { sock: SOCK_VALID };

    // ... then simulate to read data from socket to return bytes written
    char TEST_DATA[] = "Test Data";
    const ssize_t TEST_DATA_SIZE = sizeof TEST_DATA;
    expect_value(__wrap_read, fd, SOCK_VALID);
    expect_value(__wrap_read, count, BUFSIZ);
    will_return(__wrap_read, TEST_DATA_SIZE);
    will_return(__wrap_read, TEST_DATA);

    // Test - read data
    char buf[BUFSIZ];
    ssize_t rbytes = s_read(buf, BUFSIZ, &self);

    // Result - returns successfully
    assert_int_equal(rbytes, TEST_DATA_SIZE);
}

// test s_read() function for error in reading
static void
s_test_s_read_error(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, create the test object and initialise socket...
    tcp_t self = { sock: SOCK_VALID };

    // ... then simulate to read data from socket to return 0 at end of
    // file and assign errno as 0
    will_return(__wrap_read, 0);
    will_return(__wrap_read, 0);

    // Test - read data
    char buf[BUFSIZ];
    ssize_t rbytes = s_read(buf, 0, &self);

    // Result - returns -1 for error
    assert_int_equal(rbytes, -1);
}

// test s_read() function for no data to read
static void
s_test_s_read_nodata(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, create the test object and initialise socket...
    tcp_t self = { sock: SOCK_VALID };

    // ... then simulate to read data from socket to return -1 as nothing
    // to read and assign errno as EAGAIN
    will_return(__wrap_read, -1);
    will_return(__wrap_read, EAGAIN);

    // Test - try to read data
    char buf[BUFSIZ];
    ssize_t rbytes = s_read(buf, 1, &self);

    // Result - returns 0 as nothing is read
    assert_int_equal(rbytes, 0);
}

// test the constructor
static void
s_test_tcp_new(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate the call to datasource_new() to return SOURCE
    datasource_t* SOURCE = g_fakeptr();
    will_return(__wrap_datasource_new, SOURCE);

    // Test - create the tcp_t object
    tcp_t* self = tcp_new();

    // Result 1 - object created
    assert_non_null(self);

    // Result 2 - object components assigned
    assert_ptr_equal(self->src, SOURCE);
    assert_int_equal(self->sock, SOCK_INVALID);

    // Cleanup - destroy the object - expect SOURCE as the *p_self parameter
    //           for the simulated call to datasource_destroy()
    expect_value(__wrap_datasource_destroy, *p_self, SOURCE);
    tcp_destroy(&self);
}

// test the destructor
static void
s_test_tcp_destroy(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - simulate the call to datasource_new() to return SOURCE...
    datasource_t* SOURCE = g_fakeptr();
    will_return(__wrap_datasource_new, SOURCE);
    
    // ... used in the creation of a (fake) tcp_t object
    tcp_t* self = tcp_new();
    self->sock = SOCK_VALID;

    // Setup 2 - prepare the call to tcp_disconnect() - simulate calls
    //           to shutdown() and close() functions
    expect_value(__wrap_shutdown, sockfd, SOCK_VALID);
    expect_value(__wrap_close, fd, SOCK_VALID);

    // Setup 3 - simulate the call to datasource_destroy()
    expect_value(__wrap_datasource_destroy, *p_self, SOURCE);

    // Test - destroy the object
    tcp_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test tcp_sock() function
static void
s_test_tcp_sock(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object and assign socket component
    tcp_t self = { sock: SOCK_VALID };

    // Test - access the socket component
    int rc = tcp_sock(&self);

    // Result - SOCK_VALID is returned
    assert_int_equal(rc, SOCK_VALID);
}

// test tcp_source() function
static void
s_test_tcp_source(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object and assign source component
    datasource_t* SOURCE = g_fakeptr();
    tcp_t self = { src: SOURCE };

    // Test - access the source component
    datasource_t* rc  = tcp_source(&self);

    // Result - SOURCE is returned
    assert_ptr_equal(rc, SOURCE);
}

// test tcp_connect() function
static void
s_test_tcp_connect(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, simulate the call to socket() function to return
    //         SOCK_VALID...
    will_return(__wrap_socket, SOCK_VALID);

    // ... then simulate the call to connect() function to return 0 for
    // successful connection...
    sockaddr_t* ADDR = g_fakeptr();
    expect_value(__wrap_connect, sockfd, SOCK_VALID);
    expect_value(__wrap_connect, addr, ADDR);
    expect_value(__wrap_connect, addrlen, sizeof(*ADDR));
    will_return(__wrap_connect, 0);

    // ... finally, create the test object and initialise socket
    tcp_t self = { sock: SOCK_INVALID };

    // Test - connect to an address
    int rc = tcp_connect(&self, ADDR, 0);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);
    
    // Result 2 - socket is stored
    assert_int_equal(self.sock, SOCK_VALID);
}

// test tcp_connect() function for already connected socket
static void
s_test_tcp_connect_alreadyconnected(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object and initialise socket
    tcp_t self = { sock: SOCK_VALID };

    // Test - try connect to a socket that is already connected
    int rc = tcp_connect(&self, g_fakeptr(), 0);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// test tcp_connect() function for failed connection
static void
s_test_tcp_connect_fail(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, simulate the call to socket() function to return
    //         SOCK_VALID...
    will_return(__wrap_socket, SOCK_VALID);

    // ... next, simulate the call to connect() function to return -1 for
    // failed connection...
    will_return(__wrap_connect, -1);
    will_return(__wrap_connect, EADDRINUSE);

    // ... next, simulate the call to close() function...
    expect_value(__wrap_close, fd, SOCK_VALID);

    // ... finally, create the test object and initialise socket
    tcp_t self = { sock: SOCK_INVALID };

    // Test - connect to an address
    sockaddr_t* ADDR = g_fakeptr();
    int rc = tcp_connect(&self, ADDR, 0);

    // Result 1 - returns -1 for failed connection
    assert_int_equal(rc, -1);

    // Result 2 - error code should be the same as the error due to
    // failed connection
    assert_int_equal(errno, EADDRINUSE);
}

// test tcp_connect() function for connection in progress
static void
s_test_tcp_connect_inprogress(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, simulate the call to socket() function to return
    //         SOCK_VALID...
    will_return(__wrap_socket, SOCK_VALID);

    // ... next, simulate the call to connect() function to return -1 for
    // failed connection...
    will_return(__wrap_connect, -1);
    will_return(__wrap_connect, EINPROGRESS);

    // ... next, simulate the call to select() function to return 1 for
    // the count of file descriptors...
    expect_value(__wrap_select, nfds, SOCK_VALID + 1);
    will_return(__wrap_select, 1);

    // ... next, simulate the call to getsockopt() function to return
    // EINPROGRESS as optval parameter and return 0...
    expect_value(__wrap_getsockopt, sockfd, SOCK_VALID);
    will_return(__wrap_getsockopt, EINPROGRESS);
    will_return(__wrap_getsockopt, 0);

    // ... next, simulate the call to close() function...
    expect_value(__wrap_close, fd, SOCK_VALID);

    // ... finally, create the test object and initialise socket
    tcp_t self = { sock: SOCK_INVALID };

    // Test - connect to an address
    sockaddr_t* ADDR = g_fakeptr();
    int rc = tcp_connect(&self, ADDR, 0);

    // Result 1 - returns -1 for failed connection
    assert_int_equal(rc, -1);

    // Result 2 - error code is EINPROGRESS
    assert_int_equal(errno, EINPROGRESS);
}

// test tcp_connect() function for failed getsockopt
static void
s_test_tcp_connect_inprogress_getsockopt_fail(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, simulate the call to socket() function to return
    //         SOCK_VALID...
    will_return(__wrap_socket, SOCK_VALID);

    // ... next, simulate the call to connect() function to return -1 for
    // failed connection...
    will_return(__wrap_connect, -1);
    will_return(__wrap_connect, EINPROGRESS);

    // ... next, simulate the call to select() function to return 1 for
    // the count of file descriptor
    expect_value(__wrap_select, nfds, SOCK_VALID + 1);
    will_return(__wrap_select, 1);

    // ... next, simulate the call to getsockopt() function to return -1
    // for failed to get socket options...
    expect_value(__wrap_getsockopt, sockfd, SOCK_VALID);
    will_return(__wrap_getsockopt, 0);
    will_return(__wrap_getsockopt, -1);

    // ... next, simulate the call to close() function...
    expect_value(__wrap_close, fd, SOCK_VALID);

    // ... finally create the test object and initialise socket
    tcp_t self = { sock: SOCK_INVALID };

    // Test - connect to an address
    sockaddr_t* ADDR = g_fakeptr();
    int rc = tcp_connect(&self, ADDR, 0);

    // Result - returns -1 for failed connection
    assert_int_equal(rc, -1);
}

// test tcp_disconnect() function
static void
s_test_tcp_disconnect(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, simulate the call to shutdown() function...
    expect_value(__wrap_shutdown, sockfd, SOCK_VALID);

    // ... then simulate the call to close() function...
    expect_value(__wrap_close, fd, SOCK_VALID);

    // ... finally, create the test object and initialise socket
    tcp_t* self = malloc(sizeof(tcp_t));
    self->sock = SOCK_VALID;

    // Test - disconnect the tcp socket
    tcp_disconnect(self);

    // Result - socket is disconnected
    assert_int_equal(self->sock, -1);

    // free the object pointer 
    free(self);
}

// test tcp_send() function
static void
s_test_tcp_send(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - begin with the simulation of two calls to write() function -
    //         each call to return TEST_DATA_SIZE / 2 bytes written...
    const char TEST_DATA[] = "Test Data";
    const ssize_t TEST_DATA_SIZE = sizeof TEST_DATA;
    expect_value_count(__wrap_write, fd, SOCK_VALID, 2);
    expect_value(__wrap_write, buf, TEST_DATA);
    expect_value(__wrap_write, buf, TEST_DATA + TEST_DATA_SIZE / 2);
    expect_value(__wrap_write, count, TEST_DATA_SIZE);
    expect_value(__wrap_write, count, TEST_DATA_SIZE / 2);
    will_return_count(__wrap_write, TEST_DATA_SIZE / 2, 2);

    // ... then create the test object and initialise socket
    tcp_t self = { sock: SOCK_VALID };

    // Test - send test data
    int rc = tcp_send(&self, TEST_DATA, TEST_DATA_SIZE);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// test tcp_send() function when tcp not connected
static void
s_test_tcp_send_notconnected(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object and initialise socket
    tcp_t self = { sock: SOCK_INVALID };

    // Test - try to send
    int rc = tcp_send(&self, NULL, 0);

    // Result - returns error
    assert_int_equal(rc, -1);
}

// test tcp_send() function for error in write
static void
s_test_tcp_send_writeerror(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, simulate the call to write() to return 0 bytes
    //         written due to no space...
    will_return(__wrap_write, 0);

    // ... next, simulate a no storage space by assigning a error code
    // ENOSPC...
    errno = ENOSPC;

    // ... finally, create the test object and initialise socket
    tcp_t self = { sock: SOCK_VALID };

    // Test - send test data
    int rc = tcp_send(&self, NULL, 1);

    // Result 1 - returns error
    assert_int_equal(rc, -1);

    // Result 2 - error code remains the same
    assert_int_equal(errno, ENOSPC);
}

// test tcp_sendstr() function
static void
s_test_tcp_sendstr(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - begin with simulation of the call to write() to return
    //         bytes written...
    const char TEST_DATA[] = "Test Data";
    const ssize_t TEST_DATA_SIZE = sizeof TEST_DATA;
    expect_value(__wrap_write, fd, SOCK_VALID);
    expect_value(__wrap_write, buf, TEST_DATA);
    expect_value(__wrap_write, count, TEST_DATA_SIZE - 1);
    will_return(__wrap_write, TEST_DATA_SIZE - 1);

    // ... then create the test object and initialise socket
    tcp_t self = { sock: SOCK_VALID };

    // Test - send test string
    int rc = tcp_sendstr(&self, TEST_DATA);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// self-test function
int
tcp_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_read),
        cmocka_unit_test(s_test_s_read_error),
        cmocka_unit_test(s_test_tcp_new),
        cmocka_unit_test(s_test_tcp_destroy),
        cmocka_unit_test(s_test_tcp_sock),
        cmocka_unit_test(s_test_tcp_source),
        cmocka_unit_test(s_test_tcp_connect),
        cmocka_unit_test(s_test_tcp_connect_alreadyconnected),
        cmocka_unit_test(s_test_tcp_connect_fail),
        cmocka_unit_test(s_test_tcp_connect_inprogress),
        cmocka_unit_test(s_test_tcp_connect_inprogress_getsockopt_fail),
        cmocka_unit_test(s_test_tcp_disconnect),
        cmocka_unit_test(s_test_tcp_send),
        cmocka_unit_test(s_test_tcp_send_notconnected),
        cmocka_unit_test(s_test_tcp_send_writeerror),
        cmocka_unit_test(s_test_tcp_sendstr),
        cmocka_unit_test(s_test_s_read_nodata)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
