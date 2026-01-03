/**
 * rtdcconn.c   A connection to RTDC. Queues messages up in persistent
 *              storage if unable to connect.
 *
 *  Created on: 13-Jun-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "builder.h"
#include "datasource.h"
#include "framebuffer.h"
#include "rtdcconn.h"
#include "msghandler.h"
#include "queue.h"
#include "sockaddr.h"
#include "tcp.h"


/****
  Constants
 */

#define CFG_QUEUE_PATH          "queue"
#define CFG_ADDR                "address"
#define CFG_PORT                "port"
#define CFG_TIMEOUT             "timeout"
#define CFG_HB_INTERVAL         "heartbeats"

#define DEFAULT_QUEUE_PATH      "host.que"
#define DEFAULT_RTDC_IP         "10.10.75.50"
#define DEFAULT_RTDC_PORT       61012
#define DEFAULT_ACK_TIMEOUT     30000               // 30 seconds
#define DEFAULT_COMMS_TIMEOUT   1000                // 1 second

#define SOM                     '['     // start-of-message character
#define EOM                     ']'     // end-of-message character

// enumeration of connection states
enum _state {
    STATE_DISCONNECTED,
    STATE_CONNECTING,
    STATE_IDLE,
    STATE_ACTIVE
};


/****
  Data structures
 */

// the class definition
struct _rtdcconn {
    zsock_t*            pipe;           // the pipe to the application
    sockaddr_t*         endpoint;       // the RTDC endpoint
    tcp_t*              conn;           // the socket to RTDC
    framebuffer_t*      buffer;         // the frame buffer
    int                 timeout;        // the send timeout
    builder_t*          builder;        // the message builder
    char                seq;            // the sequence number
    queue_t*            queue;          // the persistent message queue
    enum _state         state;          // the connection state
    int                 timer;          // the timer for the next action
    int                 hbInterval;     // the heartbeat interval
};


/****
  Forward declarations
 */

// send a message
static zloop_timer_fn s_send;


/****
  Helpers
 */

// send the current queue length
static void
s_send_queuelen(
    rtdcconn_t* self
){
    // send the current length of the queue
    int len = queue_length(self->queue);
    zsock_send(self->pipe, "ssi", "STATE", "QueueLength", len);
}

// cancel any pending timer
static void
s_cancel_timer(
    rtdcconn_t* self,
    zloop_t* reactor
){
    // if a timer is running
    if (self->timer) {
        // stop the timer
        zloop_timer_end(reactor, self->timer);

        // clear the timer ID
        self->timer = 0;
    }
}

// disconnect
static void
s_disconnect(
    rtdcconn_t* self,
    zloop_t* reactor
){
    // if we are connected
    if (tcp_is_connected(self->conn)) {
        // remove the data handler from the reactor
        zmq_pollitem_t rtdc;
        rtdc.socket = NULL;
        rtdc.fd = tcp_sock(self->conn);
        rtdc.events = ZMQ_POLLIN;
        zloop_poller_end(reactor, &rtdc);

        // close the connection
        tcp_disconnect(self->conn);
    }

    // set state to disconnected
    self->state = STATE_DISCONNECTED;
}

// receive data
static int
s_recv(
    zloop_t* reactor,
    zmq_pollitem_t* item,
    void* arg
){
    // unused parameters
    (void)item;

    // if we are disconnected by a function called by a timer, we may
    // still get one more call to s_recv, as zloop has not yet rebuilt
    // the pollset. Therefore we need to check here that the tcp connection
    // still exists before attempting to access it
    rtdcconn_t* self = arg;
    if (self->conn) {
        // consume some data from the source
        datasource_t* src = tcp_source(self->conn);
        if (framebuffer_process(self->buffer, src, reactor) < 0) {
            // disconnect
            zsys_notice("[" MODULE_NAME "]: Read failed: %m");
            s_disconnect(self, reactor);
        }
    }

    // return successfully
    return 0;
}

// connect to RTDC
static int
s_connect(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // sanity check
    rtdcconn_t* self = arg;
    assert(timer_id == self->timer);

    // timer has expired, so clear the timer ID
    self->timer = 0;

    // if we're already connected, return silently
    if (tcp_is_connected(self->conn))
        return 0;

    // try to connect
    zsys_info("[" MODULE_NAME "]: Connecting");
    if (tcp_connect(self->conn, self->endpoint, DEFAULT_COMMS_TIMEOUT) < 0) {
        // log the error
        zsys_warning("[" MODULE_NAME "]: Failed to connect: %m");

        // if we have messages, or are heartbeating
        if (!queue_empty(self->queue) || self->hbInterval) {
            // schedule the next attempt
            self->timer = zloop_timer(reactor, self->timeout, 1,
                  s_connect, self);
        }
        else {
            // otherwise, just enter the disconnected state
            self->state = STATE_DISCONNECTED;
        }
    }
    else {
        // the connection attempt succeeded
        zsys_info("[" MODULE_NAME "]: Connected");

        // register the data handler with the reactor
        zmq_pollitem_t rtdc;
        rtdc.socket = NULL;
        rtdc.fd = tcp_sock(self->conn);
        rtdc.events = ZMQ_POLLIN;
        zloop_poller(reactor, &rtdc, s_recv, self);

        // check if we have messages
        if (!queue_empty(self->queue)) {
            // set state to active and start sending
            self->state = STATE_ACTIVE;
            self->timer = zloop_timer(reactor, 0, 1, s_send, self);
        }
        else {
            // set state to idle
            self->state = STATE_IDLE;

            // if we are heartbeating
            if (self->hbInterval) {
                // schedule a heartbeat message
                self->timer = zloop_timer(reactor, self->hbInterval, 1,
                      s_send, self);
            }
        }
    }

    // return successfully
    return 0;
}

// disconnect and schedule a reconnection attempt
static void
s_reconnect(
    rtdcconn_t* self,
    msec_t delay,
    zloop_t* reactor
){
    // sanity check - there should not be any timer running here
    assert(!self->timer);

   // disconnect the socket
    zsys_info("[" MODULE_NAME "]: Disconnecting");
    s_disconnect(self, reactor);

    // set state to connecting and schedule a reconnection attempt
    self->state = STATE_CONNECTING;
    self->timer = zloop_timer(reactor, delay, 1, s_connect, self);
}

// handle no response from RTDC
static int
s_no_response(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // sanity check
    rtdcconn_t* self = arg;
    assert(timer_id == self->timer);

    // timer has expired, so clear the timer ID
    self->timer = 0;

    // disconnect and immediately attempt to reconnect
    zsys_info("[" MODULE_NAME "]: No response received");
    s_reconnect(self, 0, reactor);

    // return successfully
    return 0;
}

// prepare a message for sending
static int
s_prepare(
    rtdcconn_t* self,
    char* msg
){
    // position of sequence number in message
    const size_t seq_pos = 9;

    // sanity check the message length
    size_t len = strlen(msg);
    if (len <= seq_pos)
        return -1;

    // set the sequence number
    msg[seq_pos] = self->seq;

    // compute the checksum, omitting SOM, checksum, and EOM
    const char* p = msg + 1;
    unsigned char cksum = 0;
    while (*(p + 3))
        cksum += *p++;

    // print the checksum into the string, plus EOM (which would
    // otherwise be overwritten by the null terminator)
    sprintf(msg + len - 3, "%02hhX%c", cksum, EOM);

    // return successfully
    return 0;
}

// send a message
static int
s_send(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // sanity check
    rtdcconn_t* self = arg;
    assert(timer_id == self->timer);

    // timer has expired, so clear the timer ID
    self->timer = 0;

    // if active, get the next message, otherwise generate a heartbeat
    char* msg = self->state == STATE_ACTIVE? queue_top(self->queue):
          builder_hbmsg(self->builder);

    // if we failed to get a message
    if (!msg) {
        // retry after the timeout interval
        self->timer = zloop_timer(reactor, self->timeout, 1, s_send, self);
    }
    // else prepare the message for sending
    else if (s_prepare(self, msg) < 0) {
        // malformed - log the message
        zsys_warning("[" MODULE_NAME "]: Deleting malformed message %s", msg);

        // if it was a queued message
        if (self->state == STATE_ACTIVE) {
            // delete the message from the queue and send the new length
            queue_delete(self->queue);
            s_send_queuelen(self);

            // schedule another send immediately
            self->timer = zloop_timer(reactor, 0, 1, s_send, self);
        }

        // else if heartbeating
        else if (self->hbInterval) {
            // schedule another send after the heartbeat interval
            self->timer = zloop_timer(reactor, self->hbInterval, 1,
                  s_send, self);
        }
    }
    else {
        // send the message
        zsys_debug("[" MODULE_NAME "]: Sending %s", msg);
        if (tcp_sendstr(self->conn, msg) < 0) {
            // send failed - disconnect and reconnect after a timeout
            zsys_warning("[" MODULE_NAME "]: Send failed: %s",
                  zmq_strerror(errno));
            s_reconnect(self, self->timeout, reactor);
        }
        else {
            // message sent - start the timer for receiving a response
            zsys_info("[" MODULE_NAME "]: Sent %s", msg);
            self->timer = zloop_timer(reactor, self->timeout, 1,
                  s_no_response, self);
        }
    }

    // free the message
    zstr_free(&msg);

    // return successfully
    return 0;
}

// send the next message after a specified delay
static void
s_send_next(
    rtdcconn_t* self,
    int delay,
    zloop_t* reactor
){
    // should be a response timer running - cancel it
    s_cancel_timer(self, reactor);

    // if queue is empty
    if (queue_empty(self->queue)) {
        // set state to idle
        self->state = STATE_IDLE;

        // if not heartbeating, nothing more to do
        if (!self->hbInterval)
            return;

        // set the send delay to the heartbeat interval
        delay = self->hbInterval;
    }

    // schedule the send
    self->timer = zloop_timer(reactor, delay, 1, s_send, self);
}

// process an acknowledgement from a client
static void
s_ack(
    rtdcconn_t* self,
    zloop_t* reactor
){
    // send the "last successful message send" time
    zsock_send(self->pipe, "ss8", "STATE", "LastMessageTime", zclock_time());

    // increment the sequence number
    self->seq = self->seq < '7'? self->seq + 1: '0';

    // if we're actively sending
    if (self->state == STATE_ACTIVE) {
        // delete the sent message from the queue and send the new length
        zsys_debug("[" MODULE_NAME "]: Deleting message from queue");
        queue_delete(self->queue);
        s_send_queuelen(self);
    }

    // send the next message
    s_send_next(self, 0, reactor);
}

// process a negative acknowledgement from a client
static void
s_nack(
    rtdcconn_t* self,
    zloop_t* reactor
){
    // resend after a delay
    s_send_next(self, self->timeout, reactor);
}

// process a message from a client
static int
s_on_msg(
    void* receiver,
    const char* msg,
    void* arg
){
    // extract the sequence number and message text
    char seq = msg[0];
    const char* text = msg + 1;

    // check for an acknowledgement
    rtdcconn_t* self = receiver;
    zloop_t* reactor = arg;
    if (streq(text, "ACK")) {
        // ensure the sequence number matches
        if (seq == self->seq) {
            // process the acknowledgement
            zsys_debug("[" MODULE_NAME "]: Received ACK, sequence "
                  "number %c", seq);
            s_ack(self, reactor);
        }
        else {
            // out of sequence
            zsys_notice("[" MODULE_NAME "]: Out of sequence ACK; "
                  "expected %c, got %c", self->seq, seq);
        }
    }
    else if (streq(text, "NAK")) {
        // handle the negative acknowledgement
        zsys_notice("[" MODULE_NAME "]: Received NAK, sequence number %c",
              seq);
        s_nack(self, reactor);
    }
    // make sure it's long enough to be a data message
    else if (strlen(msg) < 3) {
        // malformed message
        zsys_warning("[" MODULE_NAME "]: Received malformed message %s", msg);
    }
    else {
        // must be a data message - extract the embedded checksum
        unsigned char cksum_theirs;
        sscanf(msg + strlen(msg) - 2, "%2hhX", &cksum_theirs);

        // verify the checksum
        const char* p = msg;
        unsigned char cksum_mine = 0;
        while (*(p + 2))
            cksum_mine += *p++;

        // send an acknowledgement
        const char* type = cksum_mine == cksum_theirs? "ACK": "NAK";
        char* response = zsys_sprintf("%c%c%s%c", SOM, seq, type, EOM);
        zsys_info("[" MODULE_NAME "]: Received data message - sending %s",
              type);
        zsys_debug("[" MODULE_NAME "]: Message was %s", msg);
        tcp_sendstr(self->conn, response);
        zstr_free(&response);
    }

    // return successfully
    return 0;
}


/****
  Implementation
 */

// constructor
rtdcconn_t*
rtdcconn_new(
    const config_setting_t* cfg,
    builder_t* builder
){
    // create the queue file
    const char* path = DEFAULT_QUEUE_PATH;
    config_setting_lookup_string(cfg, CFG_QUEUE_PATH, &path);
    queue_t* queue = queue_new(path);

    // if we failed to create or open the queue file, give up
    if (!queue)
        return NULL;

    // allocate storage
    rtdcconn_t* self = zmalloc(sizeof(rtdcconn_t));
    assert(self);

    // store the queue and message builder
    self->queue = queue;
    self->builder = builder;

    // get the ack timeout/connection attempt interval
    self->timeout = DEFAULT_ACK_TIMEOUT;
    config_setting_lookup_int(cfg, CFG_TIMEOUT, &self->timeout);

    // if a heartbeat interval is specified
    int param;
    if (config_setting_lookup_int(cfg, CFG_HB_INTERVAL, &param)) {
        // convert to milliseconds and store
        self->hbInterval = param * 1000;
    }

    // get the IP address
    const char* addr = DEFAULT_RTDC_IP;
    config_setting_lookup_string(cfg, CFG_ADDR, &addr);

    // get the port
    int port = DEFAULT_RTDC_PORT;
    config_setting_lookup_int(cfg, CFG_PORT, &port);

    // create the socket address
    self->endpoint = sockaddr_new(addr, port);
    if (!self->endpoint) {
        zsys_warning("[" MODULE_NAME "]: Invalid IP address %s", addr);
        rtdcconn_destroy(&self);
        return NULL;
    }

    // create the frame buffer for inbound data
    self->buffer = framebuffer_new(msghandler_new(s_on_msg, self));
    framebuffer_set_delimiters(self->buffer, SOM, EOM);

    // create the socket
    self->conn = tcp_new();
    assert(self->conn);

    // first message sent should have sequence number 8
    self->seq = '8';

    // return the new object
    return self;
}

// destructor
void
rtdcconn_destroy(
    rtdcconn_t** p_self
){
    rtdcconn_t* self = *p_self;
    if (self) {
        // destroy the socket
        tcp_destroy(&self->conn);

        // destroy the socket address
        sockaddr_destroy(&self->endpoint);

        // destroy the frame buffer
        framebuffer_destroy(&self->buffer);

        // destroy the queue
        queue_destroy(&self->queue);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// start the RTDC connection
void
rtdcconn_start(
    rtdcconn_t* self,
    zsock_t* pipe,
    zloop_t* reactor
){
    // store the pipe to the application
    self->pipe = pipe;

    // send the current queue length
    s_send_queuelen(self);

    // schedule the initial connection attempt
    self->state = STATE_CONNECTING;
    self->timer = zloop_timer(reactor, 0, 1, s_connect, self);
}

// enqueue a message
void
rtdcconn_enqueue(
    rtdcconn_t* self,
    const char* msg,
    zloop_t* reactor
){
    // store the message in the queue
    zsys_debug("[" MODULE_NAME "]: Storing %s", msg);
    if (queue_put(self->queue, msg) < 0) {
        // failed to store - log the message
        zsys_warning("[" MODULE_NAME "]: Failed to store %s", msg);
    }
    else {
        // send the new queue length
        s_send_queuelen(self);

        // if we were idle
        if (self->state == STATE_IDLE) {
            // cancel the heartbeat timer
            s_cancel_timer(self, reactor);

            // schedule a send straight away
            self->state = STATE_ACTIVE;
            self->timer = zloop_timer(reactor, 0, 1, s_send, self);
        }

        // else if we were disconnected
        else if (self->state == STATE_DISCONNECTED) {
            // if the timer is not already running
            if (!self->timer) {
                // attempt to connect
                self->state = STATE_CONNECTING;
                self->timer = zloop_timer(reactor, 0, 1, s_connect, self);
            }
        }
    }
}

// discard the first message in the queue
char*
rtdcconn_discard(
    rtdcconn_t* self,
    zloop_t* reactor
){
    // get the next message
    char* msg = queue_top(self->queue);
    if (msg) {
        // delete the message and send the new queue length
        zsys_notice("[" MODULE_NAME "]: Discarding %s", msg);
        queue_delete(self->queue);
        s_send_queuelen(self);

        // send the next message
        s_send_next(self, 0, reactor);
    }

    // return the discarded message
    return msg;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
  Helpers
 */

// setup function for testing s_disconnect()
void
s_setup_disconnect(
    void
){
    // check if the socket is connected
    will_return(__wrap_tcp_is_connected, true);

    // get the fd from socket
    const int FD = 1;
    will_return(__wrap_tcp_sock, FD);

    // cancel the handler
    expect_value(__wrap_zloop_poller_end, item->fd, FD);
}

// setup function for testing s_connect()
static void
s_setup_connect(
    int retval,
    bool flag
){
    // check if socket is not connected
    will_return(__wrap_tcp_is_connected, false);

    // connect the socket
    will_return(__wrap_tcp_connect, retval);

    // check if queue is empty
    will_return(__wrap_queue_empty, flag);
}

// setup function for connection and scheduling a send
static void
s_setup_connect_timer(
    bool flag,
    int delay,
    int timer_id
){
    // connect the socket successfully
    s_setup_connect(0, flag);

    // get the fd from socket
    const int FD = 1;
    will_return(__wrap_tcp_sock, FD);

    // register data handler to the reactor
    expect_value(__wrap_zloop_poller, item->fd, FD);
    expect_value(__wrap_zloop_poller, handler, s_recv);

    // schedule a message
    expect_value(__wrap_zloop_timer, delay, delay);
    expect_value(__wrap_zloop_timer, handler, s_send);
    will_return(__wrap_zloop_timer, timer_id);
}

// setup function for testing s_reconnect()
static void
s_setup_reconnect(
    int delay,
    int timer_id
){
    // disconnect the socket
    s_setup_disconnect();

    // schedule a reconnection
    expect_value(__wrap_zloop_timer, delay, delay);
    expect_value(__wrap_zloop_timer, handler, s_connect);
    will_return(__wrap_zloop_timer, timer_id);
}

// setup function for testing s_send()
static void
s_setup_send(
    const char* string,
    int retval,
    int timeout,
    void* timer_fn,
    int timer_id
){
    // get message from queue
    char* msg = malloc(BUFSIZ);
    sprintf(msg, "%c%s", SOM, string);
    will_return(__wrap_queue_top, msg);

    // check for invalid message length
    if (strlen(string) > 9) {        
        // attempt to send the message
        expect_string(__wrap_tcp_sendstr, data, msg);
        will_return(__wrap_tcp_sendstr, retval);
    }

    // schedule handler function
    expect_value(__wrap_zloop_timer, delay, timeout);
    expect_value(__wrap_zloop_timer, handler, timer_fn);
    will_return(__wrap_zloop_timer, timer_id);
}

// setup function for testing s_send_next()
static void
s_setup_send_next(
    bool flag,
    int delay,
    int timer_id
){
    // check if queue is not empty
    will_return(__wrap_queue_empty, flag);

    // schedule next send after a delay
    expect_value(__wrap_zloop_timer, delay, delay);
    expect_value(__wrap_zloop_timer, handler, s_send);
    will_return(__wrap_zloop_timer, timer_id);
}

// setup function for testing rtdcconn_new()
static void
s_setup_rtdcconn_new(
    queue_t* queue,
    const int hbinterval,
    sockaddr_t* sockaddr
){
    // Setup - first, create a queue...
    will_return(__wrap_config_setting_lookup_string, DEFAULT_QUEUE_PATH);
    will_return(__wrap_queue_new, queue);

    // ... next, failed to lookup for ack timeout/connection attempt interval
    will_return(__wrap_config_setting_lookup_int, -1);

    // ... next, lookup for heartbeat interval...
    will_return(__wrap_config_setting_lookup_int, hbinterval);

    // ... next, lookup for the IP address...
    will_return(__wrap_config_setting_lookup_string, DEFAULT_RTDC_IP);

    // ... next, lookup for the port...
    will_return(__wrap_config_setting_lookup_int, DEFAULT_RTDC_PORT);

    // ... next, create the socket address...
    expect_string(__wrap_sockaddr_new, ipaddr, DEFAULT_RTDC_IP);
    expect_value(__wrap_sockaddr_new, port, DEFAULT_RTDC_PORT);
    will_return(__wrap_sockaddr_new, sockaddr);
}

// setup function for testing rtdcconn_enqueue()
const char*
s_setup_rtdcconn_enqueue(
    int retval
){
    // store a message in the queue
    const char* msg = "TESTMESSAGE";
    expect_value(__wrap_queue_put, msg, msg);
    will_return(__wrap_queue_put, retval);

    if (retval >= 0) {
        // send the queue length
        const int LEN = 1;
        will_return(__wrap_queue_length, LEN);
        expect_value(__wrap_zsock_send, arg, LEN);
    }

    // return the message
    return msg;
}

// setup function for enqueue and schedule
const char*
s_setup_rtdcconn_enqueue_schedule(
    void* timer_fn,
    int timer_id
){
    // store a message in the queue
    const char* msg = s_setup_rtdcconn_enqueue(0);

    // schedule a handler
    expect_value(__wrap_zloop_timer, delay, 0);
    expect_value(__wrap_zloop_timer, handler, timer_fn);
    will_return(__wrap_zloop_timer, timer_id);

    // return message
    return msg;
}


/****
 * Wrapper functions
 */

// wrap the tcp_new() function
tcp_t*
__wrap_tcp_new(
    void
){
    // return mock result
    return mock_type(tcp_t*);
}

// wrap the tcp_destroy() function
void
__wrap_tcp_destroy(
    tcp_t** p_self
){
    // nullify the pointer
    *p_self = NULL;
}

// wrap the tcp_connect() function
int
__wrap_tcp_connect(
    tcp_t* self,
    sockaddr_t* addr,
    unsigned timeo
){
    // unchecked parameters
    (void)self;
    (void)addr;
    (void)timeo;

    // return mock result
    return mock_type(int);
}

// wrap the tcp_is_connected() function
bool
__wrap_tcp_is_connected(
    tcp_t* self
){
    // unchecked parameters
    (void)self;

    // return mock result
    return mock_type(bool);
}

// wrap the tcp_sock() function
int
__wrap_tcp_sock(
    tcp_t* self
){
    // unchecked parameters
    (void)self;

    // return mock result
    return mock_type(int);
}

// wrap the tcp_disconnect() function
void
__wrap_tcp_disconnect(
    tcp_t* self
){
    // unchecked parameters
    (void)self;
}

// wrap the tcp_source() function
datasource_t*
__wrap_tcp_source(
    tcp_t* self
){
    // unchecked parameters
    (void)self;

    // return anything
    return NULL;
}

// wrap the tcp_sendstr() function
int
__wrap_tcp_sendstr(
    tcp_t* self,
    const char* data
){
    // unchecked parameters
    (void)self;

    // check expected parameter
    check_expected(data);

    // return mock result
    return mock_type(int);
}

// wrap the framebuffer_new() function
framebuffer_t*
__wrap_framebuffer_new(
    msghandler_t* handler
){
    // check expected parameters
    check_expected(handler);

    // return mock result
    return mock_type(framebuffer_t*);
}

// wrap the framebuffer_destroy() function
void
__wrap_framebuffer_destroy(
    framebuffer_t** p_self
){
    // nullify the pointer
    *p_self = NULL;
}

// wrap the framebuffer_set_delimiters() function
void
__wrap_framebuffer_set_delimiters(
    framebuffer_t* self,
    char stx,
    char etx
){
    // check expected parameters
    check_expected(self);
    check_expected(stx);
    check_expected(etx);
}

// wrap the framebuffer_process() function
ssize_t
__wrap_framebuffer_process(
    framebuffer_t* self,
    datasource_t* src,
    void* arg
){
    // unchecked parameters
    (void)self;
    (void)arg;
    (void)src;

    // return mock result
    return mock_type(ssize_t);
}

// wrap the queue_new() function
queue_t*
__wrap_queue_new(
    const char* path
){
    // unchecked parameters
    (void)path;

    // return mock result
    return mock_type(queue_t*);
}

// wrap the queue_destroy() function
void
__wrap_queue_destroy(
    queue_t** p_self
){
    // nullify the pointer
    *p_self = NULL;
}

// wrap the queue_empty() function
bool
__wrap_queue_empty(
    queue_t* self
){
    // unchecked parameters
    (void)self;

    // return mock result
    return mock_type(bool);
}

// wrap the queue_length() function
int
__wrap_queue_length(
    queue_t* self
){
    // unchecked parameters
    (void)self;

    // return mock result
    return mock_type(int);
}

// wrap the queue_put() function
int
__wrap_queue_put(
    queue_t* self,
    const char* msg
){
    // unchecked parameters
    (void)self;

    // check expected parameters
    check_expected(msg);

    // return mock result
    return mock_type(int);
}

// wrap the queue_top() function
char*
__wrap_queue_top(
    queue_t* self
){
    // unchecked parameters
    (void)self;

    // return mock result
    return mock_type(char*);
}

// wrap the queue_delete() function
void
__wrap_queue_delete(
    queue_t* self
){
    // unchecked parameters
    (void)self;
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

    // extract from the variable argument
    va_list argptr;
    va_start(argptr, picture);
    va_arg(argptr, const char*);
    va_arg(argptr, const char*);
    int64_t arg = va_arg(argptr, int64_t);
    va_end(argptr);

    // check expected parameters
    check_expected(arg);

    // return successfully
    return 0;
}

// wrap the zclock_time() function
int64_t
__wrap_zclock_time(
    void
){
    // return mock result
    return mock_type(int64_t);
}

// wrap the builder_hbmsg() function
char*
__wrap_builder_hbmsg(
    builder_t* self
){
    // unchecked parameters
    (void)self;

    // return mock result
    return mock_type(char*);
}

// wrap the sockaddr_new() function
sockaddr_t*
__wrap_sockaddr_new(
    const char* ipaddr,
    int port
){
    // check expected parameters
    check_expected(ipaddr);
    check_expected(port);

    // return mock result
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

// wrap the msghandler_new() function
msghandler_t*
__wrap_msghandler_new(
    msghandler_fn* fn,
    void* receiver
){
    // unchecked parameters
    (void)receiver;

    // check expected parameters
    check_expected(fn);

    // return mock result
    return mock_type(msghandler_t*);
}

// wrap the zloop_poller() function
int
__wrap_zloop_poller(
    zloop_t* self,
    zmq_pollitem_t* item,
    zloop_fn handler,
    void* arg
){
    // unchecked parameters
    (void)self;
    (void)item;
    (void)arg;

    // check expected parameters
    check_expected(item->fd);
    check_expected(handler);

    // returns successfully
    return 0;
}

// wrap the zloop_poller_end() function
int
__wrap_zloop_poller_end(
    zloop_t *self,
    zmq_pollitem_t *item
){
    // unchecked parameters
    (void)self;

    // check expected parameters
    check_expected(item->fd);

    // return successfully
    return 0;
}

// wrap the zloop_timer() function
int
__wrap_zloop_timer(
    zloop_t *self,
    size_t delay,
    size_t times,
    zloop_timer_fn handler,
    void *arg
){
    // unchecked parameters
    (void)self;
    (void)times;
    (void)arg;

    // checked expected parameters
    check_expected(delay);
    check_expected(handler);

    // return mock result
    return mock_type(int);
}

// wrap the zloop_timer_end() function
int
__wrap_zloop_timer_end(
    zloop_t *self,
    int timer_id
){
    // unchecked parameters
    (void)self;

    // check expected parameters
    check_expected(timer_id);

    // return successfully
    return 0;
}

// wrap the config_setting_lookup_string() function
int
__wrap_config_setting_lookup_string(
    const config_setting_t* setting,
    const char* name,
    const char** value
){
    // unchecked parameters
    (void)setting;
    (void)name;

    // access the mocked value - if none, just return not found
    const char* found = mock_type(const char*);
    if (!found)
        return CONFIG_FALSE;

    // store the found value
    *value = found;

    // give back return code
    return CONFIG_TRUE;
}

// wrap the config_setting_lookup_int() function
int
__wrap_config_setting_lookup_int(
    const config_setting_t* setting,
    const char* name,
    int* value
){
    // unchecked parameters
    (void)setting;
    (void)name;

    // access the mocked value - if none, just return not found
    int found = mock_type(int);
    if (found < 0)
        return CONFIG_FALSE;

    // store the found value
    *value = found;

    // give back return code
    return CONFIG_TRUE;
}

// wrap the zsys_warning() function
void
__wrap_zsys_warning(
    const char *format,
    ...
){
    // check expected parameters
    check_expected(format);
}


/****
 * Tests
 */

// test s_send_queuelen() method
static void
s_test_s_send_queuelen(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - get the queue length
    const int LEN = 1;
    will_return(__wrap_queue_length, LEN);

    // Test - send the current queue length
    rtdcconn_t self;
    expect_value(__wrap_zsock_send, arg, LEN);
    s_send_queuelen(&self);
}

// test s_cancel_timer() method
static void
s_test_s_cancel_timer(
    void** state
){
    // unused parameters
    (void)state;

    // Test - cancel any pending timer
    const int TIMER_ID = 1;
    rtdcconn_t self = { .timer = TIMER_ID };
    expect_value(__wrap_zloop_timer_end, timer_id, TIMER_ID);
    s_cancel_timer(&self, NULL);

    // Result - timer ID is cleared
    assert_int_equal(self.timer, 0);
}

// test s_disconnect() method
static void
s_test_s_disconnect(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - prepare to test disconnect
    s_setup_disconnect();

    // Test - disconnect the socket
    rtdcconn_t self = { .state = STATE_IDLE };
    s_disconnect(&self, NULL);

    // Result - state is changed to disconnected
    assert_int_equal(self.state, STATE_DISCONNECTED);
}

// test s_recv() method
static void
s_test_s_recv(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - process data successfully
    will_return(__wrap_framebuffer_process, 0);

    // Test - receive data
    rtdcconn_t self = { .conn = g_fakeptr() };
    int rc = s_recv(NULL, NULL, &self);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// test s_recv() method for a failed data process
static void
s_test_s_recv_fail(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, failed to process data...
    will_return(__wrap_framebuffer_process, -1);

    // ... then disconnect the socket
    s_setup_disconnect();

    // Test - try to receive data
    rtdcconn_t self = { .conn = g_fakeptr(), .state = STATE_IDLE };
    int rc = s_recv(NULL, NULL, &self);

    // Result - returns successfully
    assert_int_equal(rc, 0);

    // Result - state is changed to disconnected
    assert_int_equal(self.state, STATE_DISCONNECTED);
}

// test s_connect() method
static void
s_test_s_connect(
    void** state
){
    // unused parameters
    (void)state;

    // // Setup - connect and send message immediately
    const int TIMER_ID = 1;
    s_setup_connect_timer(false, 0, TIMER_ID);

    // Test - try to connect the socket
    rtdcconn_t self = {
        .state = STATE_IDLE,
        .timer = TIMER_ID
    };
    int rc = s_connect(NULL, TIMER_ID, &self);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - connection state is changed to active
    assert_int_equal(self.state, STATE_ACTIVE);

    // Result 3 - timer ID is assigned
    assert_int_equal(self.timer, TIMER_ID);
}

// test s_connect() method with no messages in the queue
static void
s_test_s_connect_qempty(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - connect and schedule to send the heartbeat message
    const int HBINTERVAL = 1;
    const int TIMER_ID = 1;
    s_setup_connect_timer(true, HBINTERVAL, TIMER_ID);

    // Test - try to connect with no messages and heartbeating
    rtdcconn_t self = {
        .state = STATE_DISCONNECTED,
        .timer = TIMER_ID,
        .hbInterval = HBINTERVAL 
    };
    int rc = s_connect(NULL, TIMER_ID, &self);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - connection state change to idle
    assert_int_equal(self.state, STATE_IDLE);

    // Result 3 - timer ID is assigned
    assert_int_equal(self.timer, TIMER_ID);
}

// test s_connect() method for already existing connection
static void
s_test_s_connect_existing(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - check if socket is already connected
    will_return(__wrap_tcp_is_connected, true);

    // Test - try to connect the socket
    const int TIMER_ID = 1;
    rtdcconn_t self = { .timer = TIMER_ID };
    int rc = s_connect(NULL, TIMER_ID, &self);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - timer ID is cleared
    assert_int_equal(self.timer, 0);
}

// test s_connect() method for a failed connection
static void
s_test_s_connect_fail(
    void** state
){
    // unused parameters
    (void)state;

    // // Setup - failed to connect with no messages
    s_setup_connect(-1, true);

    // Test - try to connect the socket - we expect a warning
    expect_any(__wrap_zsys_warning, format);
    const int TIMER_ID = 1;
    rtdcconn_t self = {
        .state = STATE_IDLE,
        .timer = TIMER_ID,
        .hbInterval = 0
    };
    int rc = s_connect(NULL, TIMER_ID, &self);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - connection state is changed to disconnected
    assert_int_equal(self.state, STATE_DISCONNECTED);

    // Result 3 - timer ID is cleared
    assert_int_equal(self.timer, 0);
}

// test s_connect() method when connection failed with messages
static void
s_test_s_connect_fail_messages(
    void** state
){
    // unused parameters
    (void)state;

    // // Setup - first, failed to connect...
    s_setup_connect(-1, false);

    // ... then start sending
    const int TIMEOUT = 1;
    const int TIMER_ID = 1;
    expect_value(__wrap_zloop_timer, delay, TIMEOUT);
    expect_value(__wrap_zloop_timer, handler, s_connect);
    will_return(__wrap_zloop_timer, TIMER_ID);

    // Test - try to connect the socket - we expect a warning
    expect_any(__wrap_zsys_warning, format);
    rtdcconn_t self = {
        .timeout = TIMEOUT,
        .state = STATE_IDLE,
        .timer = TIMER_ID
    };
    int rc = s_connect(NULL, TIMER_ID, &self);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - connection state change to idle
    assert_int_equal(self.state, STATE_IDLE);

    // Result 3 - timer ID is assigned
    assert_int_equal(self.timer, TIMER_ID);
}

// test s_reconnect() method
static void
s_test_s_reconnect(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - prepare for reconnection
    const int DELAY = 1;
    const int TIMER_ID = 1;
    s_setup_reconnect(DELAY, TIMER_ID);

    // Test - disconnect and schedule a reconnection
    rtdcconn_t self = { .state = STATE_IDLE, .timer = 0 };
    s_reconnect(&self, DELAY, NULL);

    // Result 1 - state changes to connecting
    assert_int_equal(self.state, STATE_CONNECTING);

    // Result 2 - timer ID is assigned
    assert_int_equal(self.timer, TIMER_ID);
}

// test s_no_response() method
static void
s_test_s_no_response(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - prepare for reconnection
    const int TIMER_ID = 1;
    s_setup_reconnect(0, TIMER_ID);
    
    // Test - handle a no-response
    rtdcconn_t self = { .state = STATE_IDLE, .timer = TIMER_ID };
    s_no_response(NULL, TIMER_ID, &self);

    // Result 1 - state is changed to connecting
    assert_int_equal(self.state, STATE_CONNECTING);

    // Result 2 - timer ID is assigned at reconnection
    assert_int_equal(self.timer, TIMER_ID);
}

// test s_prepare() method
static void
s_test_s_prepare(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - initialize a message
    char msg[BUFSIZ];
    int rc;
    sprintf(msg, "%c%s", SOM, "THETESTMESSAGE");

    // Test - prepare the message for sending
    const char SEQ = '1';
    rtdcconn_t self = { .seq = SEQ };
    rc = s_prepare(&self, msg);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - sequence number is stored
    assert_int_equal(self.seq, SEQ);

    // Result 3 - checksum is added to the message
    assert_non_null(msg[strlen(msg) - 3]);
    
    // Result 4 - EOM is added to the message
    assert_int_equal(msg[strlen(msg) - 1], EOM);
}

// test s_prepare() method for an invalid message
static void
s_test_s_prepare_invalid(
    void** state
){
    // unused parameters
    (void)state;

    // Test - prepare a invalid short message for sending
    rtdcconn_t self;
    int rc = s_prepare(&self, (char*)"SMALL");

    // Result - returns error
    assert_int_equal(rc, -1);
}

// test s_send() method
static void
s_test_s_send(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - send and schedule for response
    const int TIMEOUT = 1;
    const int TIMER_ID = 1;
    s_setup_send("MESSAGE TO SEND", 0, TIMEOUT, s_no_response, TIMER_ID);

    // Test - send a message
    const int SEQ = 1;
    rtdcconn_t self = {
        .timeout = TIMEOUT,
        .seq = SEQ,
        .state = STATE_ACTIVE,
        .timer = TIMER_ID
    };
    int rc = s_send(NULL, TIMER_ID, &self);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - timer ID is set
    assert_int_equal(self.timer, TIMER_ID);
}

// test s_send() method for failed to send
static void
s_test_s_send_fail(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, failed to send message and schedule a connection...
    const int DELAY = 1;
    const int TIMER_ID = 1;
    s_setup_send("MESSAGE TO SEND", -1, DELAY, s_connect, TIMER_ID);

    // ... then, disconnect the socket
    s_setup_disconnect();

    // Test - try to send - we expect a warning to be generated
    const int SEQ = 1;
    rtdcconn_t self = {
        .timeout = DELAY,
        .seq = SEQ,
        .state = STATE_ACTIVE,
        .timer = TIMER_ID
    };
    int rc;
    expect_any(__wrap_zsys_warning, format);
    rc = s_send(NULL, TIMER_ID, &self);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - timer ID is set
    assert_int_equal(self.timer, TIMER_ID);
}

// test s_send() method for failed to prepare a message
static void
s_test_s_send_fail_prepare(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, schedule another send for a short message...
    const int TIMER_ID = 1;
    s_setup_send("SMALL", 0, 0, s_send, TIMER_ID);

    // ... then send the queue length
    const int LEN = 1;
    will_return(__wrap_queue_length, LEN);
    expect_value(__wrap_zsock_send, arg, LEN);

    // Test - try to send a message - we expect a warning to be generated
    const int TIMEOUT = 1;
    const int SEQ = 1;
    rtdcconn_t self = {
        .timeout = TIMEOUT,
        .seq = SEQ,
        .state = STATE_ACTIVE,
        .timer = TIMER_ID
    };
    int rc;
    expect_any(__wrap_zsys_warning, format);
    rc = s_send(NULL, TIMER_ID, &self);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - timer ID is set
    assert_int_equal(self.timer, TIMER_ID);
}

// test s_send() method for failed to prepare a message when heartbeating
static void
s_test_s_send_fail_prepare_heartbeating(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, get the message from queue...
    char* msg = malloc(BUFSIZ);
    sprintf(msg, "%s", "HEARTBEAT");
    will_return(__wrap_builder_hbmsg, msg);

    // ... next, schedule another send...
    const int TIMER_ID = 1;
    const int DELAY = 1;
    expect_value(__wrap_zloop_timer, delay, DELAY);
    expect_value(__wrap_zloop_timer, handler, s_send);
    will_return(__wrap_zloop_timer, TIMER_ID);

    // Test - try to send a message - we expect a warning to be generated
    const int SEQ = 1;
    rtdcconn_t self = {
        .seq = SEQ,
        .state = STATE_IDLE,
        .timer = TIMER_ID,
        .hbInterval = DELAY
    };
    int rc;
    expect_any(__wrap_zsys_warning, format);
    rc = s_send(NULL, TIMER_ID, &self);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - timer ID is set
    assert_int_equal(self.timer, TIMER_ID);
}

// test s_send() method for failed to get a message
static void
s_test_s_send_fail_message(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, fail to get the message from queue...
    will_return(__wrap_queue_top, NULL);

    // ... next, schedule another send...
    const int TIMEOUT = 1;
    const int TIMER_ID = 1;
    expect_value(__wrap_zloop_timer, delay, TIMEOUT);
    expect_value(__wrap_zloop_timer, handler, s_send);
    will_return(__wrap_zloop_timer, TIMER_ID);

    // Test - try to send a message
    const int SEQ = 1;
    rtdcconn_t self = {
        .timeout = TIMEOUT,
        .seq = SEQ,
        .state = STATE_ACTIVE,
        .timer = TIMER_ID
    };
    int rc = s_send(NULL, TIMER_ID, &self);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - timer ID is set
    assert_int_equal(self.timer, TIMER_ID);
}

// test s_send_next() method
static void
s_test_s_send_next(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - schedule next send after a delay
    const int DELAY = 1;
    const int TIMER_ID = 1;
    s_setup_send_next(false, DELAY, TIMER_ID);

    // Test - send the next message after a delay - confirmed in the
    //        simulation to zloop_timer()
    rtdcconn_t self = { .state = STATE_DISCONNECTED, .timer = 0 };
    s_send_next(&self, DELAY, NULL);

    // Result 1 - state remains unchanged
    assert_int_equal(self.state, STATE_DISCONNECTED);

    // Result 2 - timer ID is set
    assert_int_equal(self.timer, TIMER_ID);
}

// test s_send_next() method when heartbeating
static void
s_test_s_send_next_heartbeating(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - schedule next send after when heartbeating with no messages
    const int HBINTERVAL = 1;
    const int TIMER_ID = 1;
    s_setup_send_next(true, HBINTERVAL, TIMER_ID);

    // Test - send the next message after the heartbeating interval -
    //        this is verified in the simulation to zloop_timer()
    rtdcconn_t self = {
        .state = STATE_DISCONNECTED,
        .timer = 0,
        .hbInterval = HBINTERVAL
    };
    s_send_next(&self, 0, NULL);

    // Result 1 - state changes to idle
    assert_int_equal(self.state, STATE_IDLE);

    // Result 2 - timer ID is set
    assert_int_equal(self.timer, TIMER_ID);
}

// test s_send_next() method when no messages and not heartbeating
static void
s_test_s_send_next_nomessages(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - check if queue is empty
    will_return(__wrap_queue_empty, true);

    // Test - try to send the next message - when not heartbeating
    rtdcconn_t self = {
        .timeout = 1,
        .state = STATE_DISCONNECTED,
        .timer = 0,
        .hbInterval = 0
    };
    s_send_next(&self, 0, NULL);

    // Result 1 - timer ID is cleared
    assert_int_equal(self.timer, 0);

    // Result 2 - state changes to idle
    assert_int_equal(self.state, STATE_IDLE);
}

// test s_ack() method
static void
s_test_s_ack(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, send the "last message send" time...
    int64_t TIME = 1;
    will_return(__wrap_zclock_time, TIME);
    expect_value(__wrap_zsock_send, arg, TIME);

    // ... next, send the queue length...
    const int LEN = 0;
    will_return(__wrap_queue_length, LEN);
    expect_value(__wrap_zsock_send, arg, LEN);

    // ... then schedule next send immediately
    const int TIMER_ID = 1;
    s_setup_send_next(false, 0, TIMER_ID);

    // Test - process an acknowledgement from client
    char SEQ = '6';
    rtdcconn_t self = {
        .seq = SEQ,
        .state = STATE_ACTIVE,
        .timer = 0
    };
    s_ack(&self, NULL);

    // Result - sequence number incremented
    assert_int_equal(self.seq, SEQ + 1);
}

// test s_nack() method
static void
s_test_s_nack(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - schedule next send after the timeout
    const int TIMEOUT = 1;
    const int TIMER_ID = 1;
    s_setup_send_next(false, TIMEOUT, TIMER_ID);

    // Test - process a negative acknowledgement from a client
    rtdcconn_t self = {
        .timeout = TIMEOUT,
        .timer = 0
    };
    s_nack(&self, NULL);

    // Result - timer ID is assigned
    assert_int_equal(self.timer, TIMER_ID);
}

// test s_on_msg() method
static void
s_test_s_on_msg(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, extract the embedded checksum...
    const char SEQ = 1;
    const char* MSG = "THETESTMESSAGE";
    char msg[BUFSIZ];
    sprintf(msg, "%c%s%2hhX", SEQ, MSG, 39);

    // then, send acknowledgement
    char response[BUFSIZ];
    sprintf(response, "%c%c%s%c", SOM, SEQ, "ACK", EOM);
    expect_string(__wrap_tcp_sendstr, data, response);
    will_return(__wrap_tcp_sendstr, 0);

    // Test - process a message from a client
    rtdcconn_t self;
    int rc = s_on_msg(&self, msg, NULL);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// test s_on_msg() method to process ACK from client
static void
s_test_s_on_msg_ack(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, extract the embedded checksum...
    const char SEQ = '1';
    const char* MSG = "ACK";
    char msg[BUFSIZ];
    sprintf(msg, "%c%s", SEQ, MSG);

    // ... next, send the last message send time...
    int64_t TIME = 1;
    will_return(__wrap_zclock_time, TIME);
    expect_value(__wrap_zsock_send, arg, TIME);

    // ... next, send the queue length
    const int LEN = 0;
    will_return(__wrap_queue_length, LEN);
    expect_value(__wrap_zsock_send, arg, LEN);

    // next, check if queue is empty
    will_return(__wrap_queue_empty, true);

    // Test - process a message from a client
    rtdcconn_t self = {
        .seq = SEQ,
        .state = STATE_ACTIVE,
        .timer = 0,
        .hbInterval = 0
    };
    int rc = s_on_msg(&self, msg, NULL);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - sequence number incremented
    assert_int_equal(self.seq, SEQ + 1);
}

// test s_on_msg() method to process ACK which is out of sequence
static void
s_test_s_on_msg_ack_outofsequence(
    void** state
){
    // unused parameters
    (void)state;

    // Test - process a message from a client
    rtdcconn_t self = {
        .seq = '1',
        .state = STATE_ACTIVE,
        .timer = 0,
        .hbInterval = 0
    };
    int rc = s_on_msg(&self, "0ACK", NULL);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// test s_on_msg() method to handle NAK from the client
static void
s_test_s_on_msg_nack(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - check if queue is empty
    will_return(__wrap_queue_empty, true);

    // Test - process a message from a client
    rtdcconn_t self = { .timer = 0, .hbInterval = 0 };
    int rc = s_on_msg(&self, "1NAK", NULL);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - timer ID is cleared
    assert_int_equal(self.timer, 0);

    // Result 3 - state changes to idle
    assert_int_equal(self.state, STATE_IDLE);
}

// test s_on_msg() method to handle an invalid message
static void
s_test_s_on_msg_invalid(
    void** state
){
    // unused parameters
    (void)state;

    // Test - process an invalid message - we expect a warning
    rtdcconn_t self;
    expect_any(__wrap_zsys_warning, format);
    int rc = s_on_msg(&self, "0", NULL);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// test the constructor
static void
s_test_rtdcconn_new(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, prepare the configuration...
    queue_t* QUEUE = g_fakeptr();
    const int HBINTERVAL = 1;
    sockaddr_t* SOCKADDR = g_fakeptr();
    s_setup_rtdcconn_new(QUEUE, HBINTERVAL, SOCKADDR);

    // ... next, create framebuffer for inbound data...
    msghandler_t* MSGHANDLER = g_fakeptr();
    framebuffer_t* BUFFER = g_fakeptr();
    expect_value(__wrap_msghandler_new, fn, s_on_msg);
    will_return(__wrap_msghandler_new, MSGHANDLER);
    expect_value(__wrap_framebuffer_new, handler, MSGHANDLER);
    will_return(__wrap_framebuffer_new, BUFFER);
    expect_value(__wrap_framebuffer_set_delimiters, self, BUFFER);
    expect_value(__wrap_framebuffer_set_delimiters, stx, SOM);
    expect_value(__wrap_framebuffer_set_delimiters, etx, EOM);

    // ... then create the socket connection
    tcp_t* SOCK = g_fakeptr();
    will_return(__wrap_tcp_new, SOCK);

    // Test - create a rtdcconn_t object
    builder_t* BUILDER = g_fakeptr();
    rtdcconn_t* self = rtdcconn_new(NULL, BUILDER);

    // Result 1 - object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_ptr_equal(self->queue, QUEUE);
    assert_ptr_equal(self->builder, BUILDER);
    assert_int_equal(self->timeout, DEFAULT_ACK_TIMEOUT);
    assert_int_equal(self->hbInterval, HBINTERVAL * 1000);
    assert_ptr_equal(self->endpoint, SOCKADDR);
    assert_ptr_equal(self->buffer, BUFFER);
    assert_ptr_equal(self->conn, SOCK);
    assert_int_equal(self->seq, '8');

    // Cleanup - destroy the object
    rtdcconn_destroy(&self);
}

// test the constructor when failed to create or open queue
static void
s_test_rtdcconn_new_fail_queue(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - failed to create a queue
    will_return(__wrap_config_setting_lookup_string, NULL);
    will_return(__wrap_queue_new, NULL);

    // Test - create a rtdcconn_t object
    rtdcconn_t* self = rtdcconn_new(NULL, NULL);

    // Result - object is failed to be created
    assert_null(self);
}

// test the constructor when failed to create a socket address
static void
s_test_rtdcconn_new_fail_endpoint(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - prepare the configuration
    s_setup_rtdcconn_new(g_fakeptr(), 1, NULL);

    // Test - create a rtdcconn_t object - we expect a warning
    expect_any(__wrap_zsys_warning, format);
    rtdcconn_t* self = rtdcconn_new(NULL, NULL);

    // Result - object is failed to be created
    assert_null(self);
}

// test rtdcconn_destroy() method
static void
s_test_rtdcconn_destroy(
    void** state
){
    // unused parameters
    (void)state;

    // Test - destroy the object
    rtdcconn_t* self = malloc(sizeof(rtdcconn_t));
    rtdcconn_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test rtdcconn_start() method
static void
s_test_rtdcconn_start(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, send the queue length...
    const int LEN = 1;
    will_return(__wrap_queue_length, LEN);
    expect_value(__wrap_zsock_send, arg, LEN);

    // ... then, schedule connection attempt
    const int TIMER_ID = 1;
    expect_value(__wrap_zloop_timer, delay, 0);
    expect_value(__wrap_zloop_timer, handler, s_connect);
    will_return(__wrap_zloop_timer, TIMER_ID);
    
    // Test - start RTDC connection
    zsock_t* PIPE = g_fakeptr();
    rtdcconn_t self = { .state = STATE_DISCONNECTED, .timer = TIMER_ID };
    rtdcconn_start(&self, PIPE, NULL);

    // Result 1 - pipe is stored
    assert_int_equal(self.pipe, PIPE);

    // Result 2 - state is changed to connecting
    assert_int_equal(self.state, STATE_CONNECTING);

    // Result 3 - timer ID is set
    assert_int_equal(self.timer, TIMER_ID);
}

// test rtdcconn_enqueue() method
static void
s_test_rtdcconn_enqueue(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, store a message in the queue successfully...
    const char* MSG = "TESTMESSAGE";
    expect_value(__wrap_queue_put, msg, MSG);
    will_return(__wrap_queue_put, 0);

    // ... then, send the queue length
    const int LEN = 1;
    will_return(__wrap_queue_length, LEN);
    expect_value(__wrap_zsock_send, arg, LEN);

    // Test - enqueue the message
    rtdcconn_t self = { .state = STATE_ACTIVE };
    rtdcconn_enqueue(&self, MSG, NULL);
}

// test rtdcconn_enqueue() method in idle state
static void
s_test_rtdcconn_enqueue_idle(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - store a message and schedule send
    const int TIMER_ID = 1;
    const char* msg = s_setup_rtdcconn_enqueue_schedule(s_send,
          TIMER_ID);

    // Test - enqueue the message while idle state
    rtdcconn_t self = { .state = STATE_IDLE, .timer = 0 };
    rtdcconn_enqueue(&self, msg, NULL);

    // Result 1 - state is changed to connecting
    assert_int_equal(self.state, STATE_ACTIVE);

    // Result 2 - timer ID is set
    assert_int_equal(self.timer, TIMER_ID);
}

// test rtdcconn_enqueue() method in disconnected state
static void
s_test_rtdcconn_enqueue_disconnected(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - store a message and connect the socket
    const int TIMER_ID = 1;
    const char* msg = s_setup_rtdcconn_enqueue_schedule(s_connect,
          TIMER_ID);

    // Test - enqueue the message while disconnected state
    rtdcconn_t self = { .state = STATE_DISCONNECTED, .timer = 0 };
    rtdcconn_enqueue(&self, msg, NULL);

    // Result 1 - state is changed to connecting
    assert_int_equal(self.state, STATE_CONNECTING);

    // Result 2 - timer ID is set
    assert_int_equal(self.timer, TIMER_ID);
}

// test rtdcconn_enqueue() method for a failed enqueue
static void
s_test_rtdcconn_enqueue_fail(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - failed to store a message in the queue
    const char* msg = s_setup_rtdcconn_enqueue(-1);

    // Test - try to enqueue the message - we expect a warning
    rtdcconn_t self;
    expect_any(__wrap_zsys_warning, format);
    rtdcconn_enqueue(&self, msg, NULL);
}

// test rtdcconn_discard() method
static void
s_test_rtdcconn_discard(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, get the next message...
    const char* MSG = "TESTMESSAGE";
    will_return(__wrap_queue_top, MSG);

    // ... next, schedule next send after a delay...
    const int TIMER_ID = 1;
    s_setup_send_next(false, 0, TIMER_ID);

    // ... then, send the queue length
    const int LEN = 1;
    will_return(__wrap_queue_length, LEN);
    expect_value(__wrap_zsock_send, arg, LEN);

    // Test - discard the first message in the queue
    rtdcconn_t self = { .state = STATE_DISCONNECTED };
    char* msg = rtdcconn_discard(&self, NULL);

    // Result - discarded message
    assert_string_equal(msg, MSG);
}

// self-test function
int
rtdcconn_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_send_queuelen),
        cmocka_unit_test(s_test_s_cancel_timer),
        cmocka_unit_test(s_test_s_disconnect),
        cmocka_unit_test(s_test_s_recv),
        cmocka_unit_test(s_test_s_recv_fail),
        cmocka_unit_test(s_test_s_connect),
        cmocka_unit_test(s_test_s_connect_qempty),
        cmocka_unit_test(s_test_s_connect_existing),
        cmocka_unit_test(s_test_s_connect_fail),
        cmocka_unit_test(s_test_s_connect_fail_messages),
        cmocka_unit_test(s_test_s_reconnect),
        cmocka_unit_test(s_test_s_no_response),
        cmocka_unit_test(s_test_s_prepare),
        cmocka_unit_test(s_test_s_prepare_invalid),
        cmocka_unit_test(s_test_s_send),
        cmocka_unit_test(s_test_s_send_fail),
        cmocka_unit_test(s_test_s_send_fail_prepare),
        cmocka_unit_test(s_test_s_send_fail_prepare_heartbeating),
        cmocka_unit_test(s_test_s_send_fail_message),
        cmocka_unit_test(s_test_s_send_next),
        cmocka_unit_test(s_test_s_send_next_heartbeating),
        cmocka_unit_test(s_test_s_send_next_nomessages),
        cmocka_unit_test(s_test_s_ack),
        cmocka_unit_test(s_test_s_nack),
        cmocka_unit_test(s_test_s_on_msg),
        cmocka_unit_test(s_test_s_on_msg_ack),
        cmocka_unit_test(s_test_s_on_msg_ack_outofsequence),
        cmocka_unit_test(s_test_s_on_msg_nack),
        cmocka_unit_test(s_test_s_on_msg_invalid),
        cmocka_unit_test(s_test_rtdcconn_new),
        cmocka_unit_test(s_test_rtdcconn_new_fail_queue),
        cmocka_unit_test(s_test_rtdcconn_new_fail_endpoint),
        cmocka_unit_test(s_test_rtdcconn_destroy),
        cmocka_unit_test(s_test_rtdcconn_start),
        cmocka_unit_test(s_test_rtdcconn_enqueue),
        cmocka_unit_test(s_test_rtdcconn_enqueue_idle),
        cmocka_unit_test(s_test_rtdcconn_enqueue_disconnected),
        cmocka_unit_test(s_test_rtdcconn_enqueue_fail),
        cmocka_unit_test(s_test_rtdcconn_discard)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
