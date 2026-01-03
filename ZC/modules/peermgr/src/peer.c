/**
 * peer.c       A peer node in our node group.
 *
 *  Created on: 23-Jan-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "peer.h"

/*
  Enumeration: enum _state

    Disconnected - Not connected to the peer node.
    Waiting - Waiting for a response from the peer node.
    Alive - A response has been received from the peer node.
    Failing - No response was received from the peer node.
*/
enum _state {
    STATE_DISCONNECTED,
    STATE_WAITING,
    STATE_ALIVE,
    STATE_FAILING,
};


/*
  Class: peer_t
    Implements communication with a peer node. The class maintains a
    connection to a peer node via a specified endpoint and permits
    messages to be sent to the peer.

    The health of the connection is monitored using a check timer. If no
    message is received from the peer during a timer period, a ping
    message is sent to the peer. If no response is received within the
    next timer period, the peer is marked as unresponsive.
*/
struct _peer {
    char*           node;           // the peer node name
    char*           endpoint;       // the peer endpoint
    zsock_t*        sock;           // socket for peer connection
    zsock_t*        pipe;           // the pipe to the application
    msec_t          timeout;        // the peer connection timeout
    int             timer;          // the peer check timer
    enum _state     state;          // the current peer state
};


/*

  Group: Private Functions
  ________________________

 */

/*
  Function: s_disconnect
    Stops periodic checking and disconnects from the peer node.

  Parameters:
    self - A pointer to the <peer_t> object.
    reactor - The reactor for the module.
*/
static void
s_disconnect(
    peer_t* self,
    zloop_t* reactor
){
    // stop checking the peer
    if (self->timer) {
        zloop_timer_end(reactor, self->timer);
        self->timer = 0;
    }

    // if we are connected
    if (self->sock) {
        // stop receiving from the socket
        zloop_reader_end(reactor, self->sock);

        // destroy the socket
        zsock_destroy(&self->sock);
    }

    // change state to disconnected
    self->state = STATE_DISCONNECTED;
}

// forward declaration
static zloop_timer_fn s_check;

/*
  Function: s_recv
    Receives a message from the peer node and resets the check timer.

    On receipt of the first message following connection to the node,
    a PEERUP message is sent to the application.

  Parameters:
    reactor - The reactor for the module.
    src - The source socket.
    arg - A pointer to the <peer_t> object.

  Returns:
    Zero always.
*/
static int
s_recv(
    zloop_t* reactor,
    zsock_t* src,
    void* arg
){
    // if we were waiting for a first response from the peer
    peer_t* self = arg;
    if (self->state == STATE_WAITING) {
        // send a "peer up" message to the application
        zsys_notice("[" MODULE_NAME "]: %s at %s is alive",
              self->node, self->endpoint);
        zsock_send(self->pipe, "ss", "PEERUP", self->node);
    }

    // change state to alive
    self->state = STATE_ALIVE;

    // receive the response and discard it
    zmsg_t* msg = zmsg_recv(src);
    zmsg_destroy(&msg);

    // if the check timer is running
    if (self->timer) {
        // cancel it and start a new timer
        zloop_timer_end(reactor, self->timer);
        self->timer = zloop_timer(reactor, self->timeout, 1, s_check, self);
    }

    // return successfully
    return 0;
}

/*
  Function: s_connect
    Connects to the peer node.

    If the connection is successful, the peer is immediately pinged by
    scheduling a call to the <s_check> function.

  Parameters:
    self - A pointer to the <peer_t> object.
    reactor - The reactor for the module.
*/
static void
s_connect(
    peer_t* self,
    zloop_t* reactor
){
    // if we're already connected, something has gone wrong
    assert(!self->sock);

    // connect to the peer
    zsys_notice("[" MODULE_NAME "]: Detected peer %s at %s", self->node,
          self->endpoint);
    zsys_info("Connecting to %s", self->endpoint);
    self->sock = zsock_new_dealer(self->endpoint);
    if (self->sock) {
        // set the socket options
        zsock_set_sndtimeo(self->sock, self->timeout);
        zsock_set_rcvtimeo(self->sock, self->timeout);
        zsock_set_sndhwm(self->sock, 1);
        zsock_set_rcvhwm(self->sock, 1);

        // receive from the peer
        zloop_reader(reactor, self->sock, s_recv, self);

        // enter the waiting state while we wait for a response
        self->state = STATE_WAITING;

        // immediately check the status of the peer
        self->timer = zloop_timer(reactor, 0, 1, s_check, self);
    }
    else {
        // connection failed
        zsys_notice("[" MODULE_NAME "]: Failed to connect to peer at "
              "%s: %s", self->endpoint, zmq_strerror(errno));
    }
}

/*
  Function: s_check
    Checks the status of the peer node after a timeout.

    If this is the first timeout, sends a ping message to the peer and
    resets the timer. On the second timeout, a PEERDOWN message is sent
    to the application and the peer is disconnected.

  Parameters:
    reactor - The reactor for the module.
    timer_id - The timer ID (unused).
    arg - A pointer to the <peer_t> object.

  Returns:
    Zero always.
*/
static int
s_check(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)timer_id;

    // if the timer has expired while we're failing
    peer_t* self = arg;
    if (self->state == STATE_FAILING) {
        // the peer is unresponsive
        zsys_notice("[" MODULE_NAME "]: %s at %s is unresponsive",
              self->node, self->endpoint);

        // send a "peer down" message to the application
        zsock_send(self->pipe, "ss", "PEERDOWN", self->node);

        // disconnect from the peer
        s_disconnect(self, reactor);
    }
    else {
        // if we were alive, change state to failing
        if (self->state == STATE_ALIVE)
            self->state = STATE_FAILING;

        // send a ping to the peer
        zsys_debug("[" MODULE_NAME "]: Sending PING to %s at %s",
              self->node, self->endpoint);
        zstr_send(self->sock, "PING");

        // start a new timer
        self->timer = zloop_timer(reactor, self->timeout, 1, s_check, self);
    }

    // return successfully
    return 0;
}


/*

  Group: Public Methods
  ________________________

*/

/*
   Constructor: peer_new
     Constructs a new instance of the <peer_t> class.

   Parameters:
     node - The peer node name.
     endpoint - The endpoint address of the peer node.
     timeout - The timeout for the check timer.
     pipe - The pipe to the application.
     reactor - The reactor for the module.

   Returns:
     A pointer to the newly created object.
*/
peer_t*
peer_new(
    const char* node,
    const char* endpoint,
    msec_t timeout,
    zsock_t* pipe,
    zloop_t* reactor
){
    // allocate space
    peer_t* self = zmalloc(sizeof(peer_t));
    assert(self);

    // store the node name, endpoint, timeout, and pipe to the application
    self->node = strdup(node);
    self->endpoint = strdup(endpoint);
    self->timeout = timeout;
    self->pipe = pipe;

    // initialise state to disconnected
    self->state = STATE_DISCONNECTED;

    // connect to the peer
    s_connect(self, reactor);

    // return the new object
    return self;
}

/*
  Destructor: peer_destroy
    Destroys a <peer_t> object and nullifies the pointer to the object.

  Parameters:
    p_self - A pointer to the object pointer.
*/
void
peer_destroy(
    peer_t** p_self
){
    peer_t* self = *p_self;
    if (self) {
        // destroy the socket
        zsock_destroy(&self->sock);

        // free the node name
        zstr_free(&self->node);

        // free the endpoint
        zstr_free(&self->endpoint);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

/*
  Function: peer_update
    Updates the peer node endpoint address. Attempts to connect if not
    currently connected to the peer.

  Parameters:
    self - A pointer to the <peer_t> object.
    endpoint - The new endpoint address.
    reactor - The reactor for the module.
*/
void
peer_update(
    peer_t* self,
    const char* endpoint,
    zloop_t* reactor
){
    // if the endpoint has changed
    if (!streq(endpoint, self->endpoint)) {
        // disconnect
        s_disconnect(self, reactor);

        // update the endpoint
        zstr_free(&self->endpoint);
        self->endpoint = strdup(endpoint);
    }

    // if we're not connected
    if (!self->sock) {
        // try to connect
        s_connect(self, reactor);
    }
}

/*
  Function: peer_send
    Sends a message to the peer node.

  Parameters:
    self - A pointer to the <peer_t> object.
    msg - The message to send.
    source - The name of the source node.
*/
void
peer_send(
    peer_t* self,
    zmsg_t* msg,
    const char* source
){
    // if we are connected
    if (self->sock) {
        // send the message to the peer, preceded by an empty frame
        // (because we're using ROUTER-DEALER), and with our node name
        // appended, so the receiver knows where the message came from
        zsock_send(self->sock, "zms", msg, source);
    }
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
 * Helpers
 */

// setup for a successful connection
static zsock_t*
s_setup_connect(
    void
){
    // create the new socket
    zsock_t* SOCK = g_fakeptr();
    will_return(__wrap_zsock_new_dealer_checked, SOCK);

    // start reading
    expect_value(__wrap_zloop_reader, sock, SOCK);

    // and immediately check the connection
    const int TIMER = 1;
    expect_value(__wrap_zloop_timer, delay, 0);
    will_return(__wrap_zloop_timer, TIMER);

    // return the new socket
    return SOCK;
}


/****
 * Wrapper functions
 */

// wrap the zloop_timer() function
int
__wrap_zloop_timer(
    zloop_t* self,
    size_t delay,
    size_t times,
    zloop_timer_fn handler,
    void* arg
){
    // unchecked parameters
    (void)self;
    (void)times;
    (void)handler;
    (void)arg;

    // check expected delay
    check_expected(delay);

    // return the mock timer ID
    return mock_type(int);
}

// wrap the zloop_timer_end() function
int
__wrap_zloop_timer_end(
    zloop_t* self,
    int timer_id
){
    // unchecked parameters
    (void)self;

    // check the timer ID
    check_expected(timer_id);

    // return successfully
    return 0;
}

// wrap the zloop_reader() function
int
__wrap_zloop_reader(
    zloop_t *self,
    zsock_t *sock,
    zloop_reader_fn handler,
    void* arg
){
    // unchecked parameters
    (void)self;
    (void)handler;
    (void)arg;

    // check expected parameters
    check_expected(sock);

    // return successfully
    return 0;
}

// wrap the zloop_reader_end() function
void
__wrap_zloop_reader_end (
    zloop_t* self,
    zsock_t* sock
){
    // unchecked parameters
    (void)self;

    // check expected parameters
    check_expected(sock);
}

// wrap zsock_destroy_checked() defined by the macro zsock_destroy()
void
__wrap_zsock_destroy_checked(
    zsock_t** self_p
){
    // nullify the pointer
    *self_p = NULL;
}

// wrap the zsock_send() function
int64_t
__wrap_zsock_send(
    void* self,
    const char* picture,
    ...
){
    // unchecked parameters
    (void)self;

    // extract message from the variable argument
    va_list argptr;
    va_start(argptr, picture);
    void* msg = va_arg(argptr, void*);
    va_end(argptr);

    // check expected parameters
    check_expected(msg);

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

    // return some message
    return g_fakeptr();
}

// wrap the zmsg_destroy() function
void
__wrap_zmsg_destroy(
    zmsg_t** self_p
){
    // nullify the pointer
    *self_p = NULL;
}

// wrap zsock_new_dealer_checked() defined by the macro zsock_new_dealer()
zsock_t*
__wrap_zsock_new_dealer_checked(
    const char* endpoint
){
    // unchecked parameters
    (void)endpoint;

    // return mock result
    return mock_type(zsock_t*);
}

// wrap the zsock_set_sndtimeo() function
void
__wrap_zsock_set_sndtimeo(
    void* self,
    int sndtimeo
){
    // unchecked parameters
    (void)self;
    (void)sndtimeo;
}

// wrap the zsock_set_rcvtimeo() function
void
__wrap_zsock_set_rcvtimeo(
    void* self,
    int rcvtimeo
){
    // unchecked parameters
    (void)self;
    (void)rcvtimeo;
}

// wrap the zsock_set_sndhwm() function
void
__wrap_zsock_set_sndhwm(
    void* self,
    int sndhwm
){
    // unchecked parameters
    (void)self;

    // check expected parameters
    assert_int_equal(sndhwm, 1);
}

// wrap the zsock_set_rcvhwm() function
void
__wrap_zsock_set_rcvhwm(
    void* self,
    int rcvhwm
){
    // unchecked parameters
    (void)self;

    // check expected parameters
    assert_int_equal(rcvhwm, 1);
}

// wrap the zstr_send() function
int
__wrap_zstr_send(
    void* dest,
    const char* string
){
    // unchecked parameters
    (void)dest;

    // check expected parameters
    check_expected(string);

    // return successfully
    return 0;
}


/****
 * Tests
 */

 // test s_disconnect()
static void
s_test_s_disconnect(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - we'll stop receiving and cancel the timer
    zsock_t* SOCK = g_fakeptr();
    const int TIMER = 1;
    expect_value(__wrap_zloop_reader_end, sock, SOCK);
    expect_value(__wrap_zloop_timer_end, timer_id, TIMER);

    // Test - disconnect from the peer node
    peer_t self = { .sock = SOCK, .timer = TIMER };
    s_disconnect(&self, NULL);

    // Result 1 - the check timer is reset
    assert_int_equal(self.timer, 0);

    // Result 2 - the socket is destroyed
    assert_null(self.sock);

    // Result 3 - the state is changed to disconnected
    assert_int_equal(self.state, STATE_DISCONNECTED);
}

// test s_recv()
static void
s_test_s_recv(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - we'll send PEERUP and then restart the timer
    const int FIRST_TIMER = 1;
    const int SECOND_TIMER = 2;
    const msec_t TIMEOUT = 3;
    expect_value(__wrap_zsock_send, msg, "PEERUP");
    expect_value(__wrap_zloop_timer_end, timer_id, FIRST_TIMER);
    expect_value(__wrap_zloop_timer, delay, TIMEOUT);
    will_return(__wrap_zloop_timer, SECOND_TIMER);

    // Test - receive a response from the peer
    peer_t self = {
        .state = STATE_WAITING,
        .timer = FIRST_TIMER,
        .timeout = TIMEOUT,
    };
    int rc = s_recv(NULL, NULL, &self);

    // Result 1 - the function returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - the state changes to alive
    assert_int_equal(self.state, STATE_ALIVE);

    // Result 3 - the ID of the new check timer is stored
    assert_int_equal(self.timer, SECOND_TIMER);
}

// test s_connect()
static void
s_test_s_connect(
    void** state
){
    // unused parameter
    (void)state;

    // Setup for a successful connection
    const zsock_t* SOCK = s_setup_connect();

    // Test - connect to the peer node
    peer_t self = { .sock = NULL };
    s_connect(&self, NULL);

    // Result 1 - the socket is created
    assert_ptr_equal(self.sock, SOCK);

    // Result 2 - the state changes to waiting
    assert_int_equal(self.state, STATE_WAITING);
}

// test s_connect() when failed to connect
static void
s_test_s_connect_fail(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - socket creation fails
    will_return(__wrap_zsock_new_dealer_checked, NULL);

    // Test - try to connect to the peer node
    peer_t self = { .sock = NULL, .state = STATE_DISCONNECTED };
    s_connect(&self, NULL);

    // Result 1 - no socket is created
    assert_null(self.sock);

    // Result 2 - the state remains disconnected
    assert_int_equal(self.state, STATE_DISCONNECTED);
}

// test s_check()
static void
s_test_s_check(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - we'll send a ping, then start the timer
    const msec_t TIMER = 1;
    const msec_t TIMEOUT = 2;
    expect_value(__wrap_zstr_send, string, "PING");
    expect_value(__wrap_zloop_timer, delay, TIMEOUT);
    will_return(__wrap_zloop_timer, TIMER);

    // Test - connect to the peer node
    peer_t self = { .state = STATE_ALIVE, .timeout = TIMEOUT };
    int rc = s_check(NULL, 0, &self);

    // Result 1 - the function returns successfully
    assert_ptr_equal(rc, 0);

    // Result 2 - the state changes to failing
    assert_int_equal(self.state, STATE_FAILING);

    // Result 3 - the check timer is created
    assert_int_equal(self.timer, TIMER);
}

// test s_check() when the connection state is failing
static void
s_test_s_check_fail(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - we'll send a "peer down" message to the application
    expect_value(__wrap_zsock_send, msg, "PEERDOWN");

    // Test - connect to the peer node
    peer_t self = { .state = STATE_FAILING };
    int rc = s_check(NULL, 0, &self);

    // Result 1 - the function returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - the state changes to disconnected
    assert_int_equal(self.state, STATE_DISCONNECTED);
}

// test constructor
static void
s_test_peer_new(
    void** state
){
    // unused parameter
    (void)state;

    // Setup for a successful connection
    const zsock_t* SOCK = s_setup_connect();

    // Test - create a peer_t object
    const char NAME[] = "PEERNAME";
    const char ENDPOINT[] = "some.addr@port";
    const int TIMEOUT = 1;
    zsock_t* PIPE = g_fakeptr();
    peer_t* self = peer_new(NAME, ENDPOINT, TIMEOUT, PIPE, NULL);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - the components are assigned
    assert_string_equal(self->node, NAME);
    assert_string_equal(self->endpoint, ENDPOINT);
    assert_ptr_equal(self->timeout, TIMEOUT);
    assert_ptr_equal(self->pipe, PIPE);

    // Result 3 - the socket is created
    assert_ptr_equal(self->sock, SOCK);

    // Result 4 - the state changes to waiting
    assert_int_equal(self->state, STATE_WAITING);

    // Cleanup - destroy the object
    peer_destroy(&self);
}

// test destructor
static void
s_test_peer_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Test - destroy the test object
    peer_t* self = malloc(sizeof(peer_t));
    self->node = strdup("");
    self->endpoint = strdup("");
    self->sock = g_fakeptr();
    peer_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test peer_update()
static void
s_test_peer_update(
    void** state
){
    // unused parameter
    (void)state;

    // Setup for a successful connection
    const zsock_t* SOCK = s_setup_connect();

    // Test - update the peer endpoint
    peer_t self = { .endpoint = strdup("some.addr:port") };
    const char NEW_ENDPOINT[] = "another.addr:anotherport";
    peer_update(&self, NEW_ENDPOINT, NULL);

    // Result 1 - the endpoint is updated
    assert_string_equal(self.endpoint, NEW_ENDPOINT);

    // Result 2 - the new socket is created
    assert_ptr_equal(self.sock, SOCK);

    // Result 3 - the state changes to waiting
    assert_int_equal(self.state, STATE_WAITING);

    // Cleanup - free the endpoint
    zstr_free(&self.endpoint);
}

// test peer_send()
static void
s_test_peer_send(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - we expect a message to be sent
    zmsg_t* MSG = g_fakeptr();
    expect_value(__wrap_zsock_send, msg, MSG);

    // Test - send a message to the peer
    peer_t self = { .sock = g_fakeptr() };
    peer_send(&self, MSG, NULL);
}

// self-test function
int
peer_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_disconnect),
        cmocka_unit_test(s_test_s_recv),
        cmocka_unit_test(s_test_s_connect),
        cmocka_unit_test(s_test_s_connect_fail),
        cmocka_unit_test(s_test_s_check),
        cmocka_unit_test(s_test_s_check_fail),
        cmocka_unit_test(s_test_peer_new),
        cmocka_unit_test(s_test_peer_destroy),
        cmocka_unit_test(s_test_peer_update),
        cmocka_unit_test(s_test_peer_send)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
