/**
 * jairecv.c    Receive data from a JAI EN camera.
 *
 *  Created on: 19-Jun-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "datasource.h"
#include "jaimsg.h"
#include "jairecv.h"
#include "tcp.h"


/****
  Data structures
 */

// the class definition
struct _jairecv {
    jaiconn_t*      conn;               // the parent connection
    const char*     name;               // the camera name
    tcp_t*          sock;               // the TCP socket
    jai_msg_t       msg;                // the current message
    byte*           img;                // the current image data
    size_t          pos;                // current position in message
};


/****
  Helpers
 */

// get the image data length for a message
static size_t
s_idl(
    jai_msg_t* msg
){
    return ntohl(msg->hdr.imglen);
}

// get the message data length for a message
static size_t
s_mdl(
    jai_msg_t* msg
){
    return ntohs(msg->hdr.msglen);
}

// get the size of a message (excluding image data)
static size_t
s_msg_size(
    jai_msg_t* msg
){
    return sizeof(jai_hdr_t) + s_mdl(msg);
}

// get the total size of a message (including image data)
static size_t
s_total_size(
    jai_msg_t* msg
){
    return s_msg_size(msg) + s_idl(msg);
}

// receive data from the camera
static int
s_recv(
    zloop_t* reactor,
    zmq_pollitem_t* item,
    void* arg
){
    // unused parameters
    (void)item;

    // get a pointer to the current read position
    jairecv_t* self = arg;
    char* ptr = (char*)&self->msg + self->pos;

    // if we don't yet have a complete header
    size_t size;
    if (self->pos < sizeof(jai_hdr_t)) {
        // we want to read the remainder of the header
        size = sizeof(jai_hdr_t) - self->pos;
        zsys_debug("[%s]: Have %u bytes of message header; attempting to "
              "read the remaining %u bytes", self->name, self->pos, size);
    }
    else {
        // we have the full header - check if more message data
        size_t msg_size = s_msg_size(&self->msg);
        if (self->pos < msg_size) {
            // we want to read the remaining message data
            size = msg_size - self->pos;
            zsys_debug("[%s]: Have %u bytes of message of type 0x%02X%02X, "
                  "size %u; attempting to read the remaining %u bytes",
                  self->name, self->pos, self->msg.hdr.source,
                  self->msg.hdr.command, msg_size, size);
        }
        else {
            // we are reading an image message - compute the total size
            size_t total_size = s_total_size(&self->msg);

            // sanity check - we can't have read the whole message yet,
            // otherwise we would have processed it and reset
            assert(self->pos < total_size);

            // we want to read the remaining image data
            size = total_size - self->pos;
            zsys_debug("[%s]: Have %u bytes of image message of size "
                  "%u; attempting to read the remaining %u bytes",
                  self->name, self->pos, total_size, size);

            // if we don't yet have storage for the image
            if (!self->img) {
                // allocate storage
                zsys_debug("[%s]: Allocating %u bytes for image data",
                      self->name, s_idl(&self->msg));
                self->img = (byte*)malloc(s_idl(&self->msg));
                assert(self->img);
            }

            // set the pointer within the image storage
            ptr = (char*)self->img + self->pos - msg_size;
        }
    }

    // perform the read
    bool reset = false;
    datasource_t* src = tcp_source(self->sock);
    ssize_t bytes_read = datasource_read(src, ptr, size);
    if (bytes_read > 0) {
        // adjust the read position
        self->pos += bytes_read;
        zsys_debug("[%s]: Read %d bytes, now have %u bytes",
              self->name, bytes_read, self->pos);

        // check if we have the whole message (note: we need to verify
        // that we have read the whole header here, before comparing to
        // total size, so that we know we have the msg/img data length)
        if (self->pos >= sizeof(jai_hdr_t) &&
              self->pos >= s_total_size(&self->msg)) {
            // process the message
            zsys_debug("[%s]: Processing message of type 0x%02X%02X",
                  self->name, self->msg.hdr.source, self->msg.hdr.command);
            jaiconn_process(self->conn, &self->msg, self->img);

            // reset for the next message
            reset = true;
        }
    }
    else {
        // the read failed - free any partial image and reset
        free(self->img);
        reset = true;

        // if a fatal error occurred
        if (bytes_read < 0) {
            // stop receiving and reconnect
            zsys_notice("[%s]: Read failed: %m", self->name);
            jairecv_stop(self, reactor);
            jaiconn_reconnect(self->conn);
        }
    }

    // if we need to reset
    if (reset) {
        // clear our pointer to the image data and reset the read position
        self->img = NULL;
        self->pos = 0;
    }

    // return successfully
    return 0;
}


/****
  Implementation
 */

// constructor
jairecv_t*
jairecv_new(
    jaiconn_t* conn,
    const char* name
){
    // allocate space
    jairecv_t* self = malloc(sizeof(jairecv_t));
    assert(self);

    // store the parent connection and camera name
    self->conn = conn;
    self->name = name;

    // initialise the rest of the structure
    self->sock = NULL;
    self->pos = 0;

    // return the new object
    return self;
}

// destructor
void
jairecv_destroy(
    jairecv_t** p_self
){
    jairecv_t* self = *p_self;
    if (self) {
        // free the image storage
        free(self->img);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// start receiving from a socket
void
jairecv_start(
    jairecv_t* self,
    tcp_t* sock,
    zloop_t* reactor
){
    // make sure we haven't already been started
    if (!self->sock) {
        // store the socket
        self->sock = sock;

        // register to receive data from the camera
        zmq_pollitem_t item;
        item.socket = NULL;
        item.fd = tcp_sock(sock);
        item.events = ZMQ_POLLIN;
        zloop_poller(reactor, &item, s_recv, self);
    }
}

// stop receiving from a socket
void
jairecv_stop(
    jairecv_t* self,
    zloop_t* reactor
){
    if (self->sock) {
        // stop reacting to socket events
        zmq_pollitem_t item;
        item.socket = NULL;
        item.fd = tcp_sock(self->sock);
        item.events = ZMQ_POLLIN;
        zloop_poller_end(reactor, &item);

        // clear the socket reference
        self->sock = NULL;
    }
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"

// declare constants
const int FD = 1;
const size_t SIZE = 0x1;


/****
 * Wrapper functions
 */

// wrap the tcp_source() function
datasource_t*
__wrap_tcp_source(
    tcp_t* self
){
    // unchecked parameters
    (void)self;

    // return nothing
    return NULL;
}

// wrap the tcp_sock() function
int
__wrap_tcp_sock(
    tcp_t* self
){
    // unchecked parameters
    (void)self;

    // return fake fd
    return FD;
}

// wrap the datasource_read() function
ssize_t
__wrap_datasource_read(
    datasource_t* self,
    char* buf,
    size_t len
){
    // unchecked parameters
    (void)self;
    (void)len;

    // check for a failed read
    ssize_t retval = mock_type(ssize_t);
    if (retval <= 0)
        return retval;

    // store the test data
    char* data = mock_type(char*);
    strcpy(buf, data);

    // return mock result
    return retval;
}

// wrap the jaiconn_process() function
int
__wrap_jaiconn_process(
    jaiconn_t* self,
    const jai_msg_t* msg,
    const byte* img
){
    // unchecked parameters
    (void)self;
    (void)msg;

    // check expected parameters
    check_expected(img);

    // free the image
    if (img)
        free((byte*)img);

    // return successfully
    return 0;
}

// wrap the jaiconn_reconnect() function
void
__wrap_jaiconn_reconnect(
    jaiconn_t* self
){
    // unchecked parameters
    (void)self;
}

// wrap the zloop_poller() function
void
__wrap_zloop_poller(
    zloop_t *self,
    zmq_pollitem_t *item,
    zloop_fn handler,
    void *arg
){
    // unchecked parameters
    (void)self;
    (void)arg;

    // check the item components
    assert_null(item->socket);
    assert_int_equal(item->fd, FD);
    assert_int_equal(item->events, ZMQ_POLLIN);
    assert_ptr_equal(handler, s_recv);
}

// wrap the zloop_poller_end() function
void
__wrap_zloop_poller_end(
    zloop_t *self,
    zmq_pollitem_t *item
){
    // unchecked parameter
    (void)self;

    // check the item components
    assert_null(item->socket);
    assert_int_equal(item->fd, FD);
    assert_int_equal(item->events, ZMQ_POLLIN);
}


/****
 * Tests
 */

// test s_idl() method
static void
s_test_s_idl(
    void** state
){
    // unused parameter
    (void)state;

    // Test - get the image data length for a message
    jai_msg_t msg = { .hdr = { .imglen = htonl(SIZE) } };
    size_t result = s_idl(&msg);

    // Result - the length is as expected
    assert_int_equal(result, SIZE);
}

// test s_mdl() method
static void
s_test_s_mdl(
    void** state
){
    // unused parameter
    (void)state;

    // Test - get the message data length for a message
    jai_msg_t msg = { .hdr = { .msglen = htons(SIZE) } };
    size_t result = s_mdl(&msg);

    // Result - the length is as expected
    assert_int_equal(result, SIZE);
}

// test s_msg_size() method
static void
s_test_s_msg_size(
    void** state
){
    // unused parameter
    (void)state;

    // Test - get the size of a message data
    jai_msg_t msg = { .hdr = { .msglen = htons(SIZE) } };
    size_t result = s_msg_size(&msg);

    // Result - the size is as expected
    assert_int_equal(result, sizeof(jai_hdr_t) + SIZE);
}

// test s_total_size() method
static void
s_test_s_total_size(
    void** state
){
    // unused parameter
    (void)state;

    // Test - get the size of a message with image data
    jai_msg_t msg = { 
        .hdr = { .imglen = htonl(SIZE), .msglen = htons(SIZE) }
    };
    size_t result = s_total_size(&msg);

    // Result - the size is as expected
    assert_int_equal(result, sizeof(jai_hdr_t) + SIZE + SIZE);
}

// test s_recv() method to read the header
static void
s_test_s_recv_header(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - read the header...
    jai_hdr_t hdr = {
        .imglen = 0, .msglen = htons(0), .command = 0, .source = 0
    };
    will_return(__wrap_datasource_read, sizeof(jai_hdr_t));
    will_return(__wrap_datasource_read, &hdr);

    // ... then process the message
    expect_value(__wrap_jaiconn_process, img, NULL);

    // Test - receive data from the camera
    jairecv_t self = { .name = NULL, .pos = 0 };
    int rc = s_recv(NULL, NULL, &self);

    // Result 1 - return successfully
    assert_int_equal(rc, 0);

    // Result 2 - header is stored
    assert_memory_equal(&self.msg, &hdr, sizeof(jai_hdr_t));
}

// test s_recv() method to read the message
static void
s_test_s_recv_message(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - begin to read the message...
    const char msg[] = "MESSAGE";
    will_return(__wrap_datasource_read, sizeof msg);
    will_return(__wrap_datasource_read, msg);

    // ... then process the message
    expect_value(__wrap_jaiconn_process, img, NULL);

    // Test - receive message from the camera
    jairecv_t self = {
        .name = NULL,
        .msg = {
            .hdr = {
                .imglen = 0,
                .msglen = htons(sizeof msg),
                .command = 0,
                .source = 0 
            },
            .data = { 0 }
        },
        .pos = sizeof(jai_hdr_t)
    };
    int rc = s_recv(NULL, NULL, &self);

    // Result 1 - return successfully
    assert_int_equal(rc, 0);

    // Result 2 - message is stored
    assert_string_equal((const char*)self.msg.data, msg);

    // Result 3 - read position is reset
    assert_int_equal(self.pos, 0);
}

// test s_recv() method to read the image
static void
s_test_s_recv_image(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - begin to read the image...
    const char img[] = "IMAGE";
    will_return(__wrap_datasource_read, sizeof img);
    will_return(__wrap_datasource_read, img);

    // ... then process the image
    expect_string(__wrap_jaiconn_process, img, img);

    // Test - receive data from the camera
    jairecv_t self = {
        .name = NULL,
        .msg = {
            .hdr = {
                .imglen = htonl(sizeof img),
                .msglen = 0,
                .command = 0,
                .source = 0
            }
        },
        .img = NULL,
        .pos = sizeof(jai_hdr_t)
    };
    int rc = s_recv(NULL, NULL, &self);

    // Result 1 - return successfully
    assert_int_equal(rc, 0);

    // Result 2 - image and position are reset
    assert_null(self.img);
    assert_int_equal(self.pos, 0);
}

// test s_recv() method when failed to read
static void
s_test_s_recv_failed(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - failed to read the header...
    will_return(__wrap_datasource_read, -1);

    // Test - try to receive data from the camera
    jairecv_t self = {
        .name = NULL,
        .sock = g_fakeptr(),
        .img = NULL,
        .pos = 0
    };
    int rc = s_recv(NULL, NULL, &self);

    // Result 1 - return successfully
    assert_int_equal(rc, 0);

    // Result 2 - socket reference is cleared
    assert_null(self.sock);
}

// test constructor
static void
s_test_jairecv_new(
    void** state
){
    // unused parameter
    (void)state;

    // Test - create a jairecv_t object
    jaiconn_t* CONN = g_fakeptr();
    const char* NAME = "NAME";
    jairecv_t* self = jairecv_new(CONN, NAME);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_ptr_equal(self->conn, CONN);
    assert_string_equal(self->name, NAME);
    assert_null(self->sock);
    assert_int_equal(self->pos, 0);

    // Cleanup - destroy the object
    free(self);
}

// test destructor
static void
s_test_jairecv_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Test - destroy the test object
    jairecv_t* self = malloc(sizeof(jairecv_t));
    self->img = malloc(1);
    jairecv_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test jairecv_start() method
static void
s_test_jairecv_start(
    void** state
){
    // unused parameter
    (void)state;

    // Test - start receiving from a socket
    jairecv_t self = { .sock = NULL };
    tcp_t* SOCK = g_fakeptr();
    jairecv_start(&self, SOCK, NULL);

    // Result - socket is stored
    assert_ptr_equal(self.sock, SOCK);
}

// test jairecv_stop() method
static void
s_test_jairecv_stop(
    void** state
){
    // unused parameter
    (void)state;

    // Test - stop receiving from a socket
    jairecv_t self = { .sock = g_fakeptr() };
    jairecv_stop(&self, NULL);

    // Result - socket reference is cleared
    assert_null(self.sock);
}

// self-test function
int
jairecv_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_idl),
        cmocka_unit_test(s_test_s_mdl),
        cmocka_unit_test(s_test_s_msg_size),
        cmocka_unit_test(s_test_s_total_size),
        cmocka_unit_test(s_test_s_recv_header),
        cmocka_unit_test(s_test_s_recv_message),
        cmocka_unit_test(s_test_s_recv_image),
        cmocka_unit_test(s_test_s_recv_failed),
        cmocka_unit_test(s_test_jairecv_new),
        cmocka_unit_test(s_test_jairecv_destroy),
        cmocka_unit_test(s_test_jairecv_start),
        cmocka_unit_test(s_test_jairecv_stop)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME

