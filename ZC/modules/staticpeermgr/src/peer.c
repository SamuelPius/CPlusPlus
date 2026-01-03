/**
 * peer.c       A peer node in our node group.
 *
 *  Created on: 12-Jan-2022
 *      Author: procters
 */

#include "zcphase2.h"

#include "peer.h"


/****
  Data structures
 */

// state enumeration
enum _state {
    STATE_DISCONNECTED,
    STATE_WAITING,
    STATE_ALIVE,
    STATE_FAILING,
};

// the class definition
struct _peer {
    char*           endpoint;       // the peer endpoint
    char*           identity;       // the peer identity
    zsock_t*        sock;           // socket for peer connection
    zsock_t*        pipe;           // the pipe to the application
    msec_t          timeout;        // the peer connection timeout
    int             timer;          // the peer check timer
    enum _state     state;          // the current peer state
};


/****
  Helpers
 */

// forward declaration
static zloop_timer_fn s_check;

// disconnect from the peer node
static void
s_disconnect(
    peer_t* self,
    zloop_t* reactor
){
    // stop receiving from the socket
    zloop_reader_end(reactor, self->sock);

    // destroy the socket
    zsock_destroy(&self->sock);

    // change state to disconnected
    self->state = STATE_DISCONNECTED;

    // schedule an immediate check, to attempt reconnection
    self->timer = zloop_timer(reactor, 0, 1, s_check, self);
}

// receive a response from the peer
static int
s_recv(
    zloop_t* reactor,
    zsock_t* src,
    void* arg
){
    // if we were waiting for a first response after connecting
    peer_t* self = arg;
    if (self->state == STATE_WAITING) {
        // send a "peer up" message to the application
        zsys_notice("[" MODULE_NAME "]: %s is alive", self->identity);
        zsock_send(self->pipe, "ss", "PEERUP", self->identity);
    }

    // change state to alive
    self->state = STATE_ALIVE;

    // receive the response and discard it
    zmsg_t* msg = zmsg_recv(src);
    zmsg_destroy(&msg);

    // cancel the current check timer and start a new one
    zloop_timer_end(reactor, self->timer);
    self->timer = zloop_timer(reactor, self->timeout, 1, s_check, self);

    // return successfully
    return 0;
}

// connect to the peer node
static void
s_connect(
    peer_t* self,
    zloop_t* reactor
){
    // if we're already connected, something has gone wrong
    assert(!self->sock);

    // connect to the peer
    zsys_info("[" MODULE_NAME "]: Connecting to %s at %s",
          self->identity, self->endpoint);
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

        // schedule an immediate check, to verify the connection via a ping
        self->timer = zloop_timer(reactor, 0, 1, s_check, self);
    }
    else {
        // connection failed
        zsys_notice("[" MODULE_NAME "]: Failed to connect to peer at "
              "%s: %s", self->endpoint, zmq_strerror(errno));

        // schedule the next check
        self->timer = zloop_timer(reactor, self->timeout, 1, s_check, self);
    }
}

// check the status of the peer node
static int
s_check(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)timer_id;

    // action depends on current state
    peer_t* self = arg;
    switch (self->state) {
        // if we are currently disconnected
        case STATE_DISCONNECTED:
            // try to connect to the peer
            s_connect(self, reactor);
            break;

        // else if the timer has expired while we're failing
        case STATE_FAILING:
            // send a "peer down" message to the application
            zsys_notice("[" MODULE_NAME "]: %s is unresponsive",
                  self->identity);
            zsock_send(self->pipe, "ss", "PEERDOWN", self->identity);

            // disconnect from the peer
            s_disconnect(self, reactor);
            break;

        // else if we were alive
        case STATE_ALIVE:
            // change state to failing and fall through to send a ping
            self->state = STATE_FAILING;
            // Note: fall through to send a ping
#if defined __has_attribute
#  if __has_attribute(fallthrough)
            __attribute__ ((fallthrough));
#  endif
#endif

        default:
            // send a ping to the peer
            zsys_debug("[" MODULE_NAME "]: Sending PING to %s", self->endpoint);
            zstr_send(self->sock, "PING");

            // start a new timer to time the response
            self->timer = zloop_timer(reactor, self->timeout, 1, s_check, self);
            break;
    }

    // return successfully
    return 0;
}


/****
  Implementation
 */

// constructor
peer_t*
peer_new(
    const char* endpoint,
    const char* identity,
    msec_t timeout
){
    // allocate space
    peer_t* self = zmalloc(sizeof(peer_t));
    assert(self);

    // store the peer endpoint, identity, and timeout
    self->endpoint = strdup(endpoint);
    self->identity = strdup(identity);
    self->timeout = timeout;

    // initialise state to disconnected
    self->state = STATE_DISCONNECTED;

    // return the new object
    return self;
}

// destructor
void
peer_destroy(
    peer_t** p_self
){
    peer_t* self = *p_self;
    if (self) {
        // destroy the socket
        zsock_destroy(&self->sock);

        // free the identity
        zstr_free(&self->identity);

        // free the endpoint
        zstr_free(&self->endpoint);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// start the connection to the peer
void
peer_start(
    peer_t* self,
    zsock_t* pipe,
    zloop_t* reactor
){
    // store the pipe to the application
    self->pipe = pipe;

    // schedule an immediate check, to attempt connection
    self->timer = zloop_timer(reactor, 0, 1, s_check, self);
}

// send a message to the peer
void
peer_send(
    peer_t* self,
    zmsg_t* msg,
    const char* source
){
    // try to send only if the connection is live, to avoid blocking
    if (self->state == STATE_ALIVE) {
        // send the message to the peer, preceded by an empty frame
        // (because we're using ROUTER-DEALER), and with our IP address
        // appended, so the receiver knows where the message came from
        zsock_send(self->sock, "zms", msg, source);
    }
}
