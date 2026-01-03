/**
 * io.c         I/O for LMS-511 scanners.
 *
 *  Created on: 06-Oct-2016
 *      Author: procters
 */

#include "zcphase2.h"

#include "commands.h"
#include "datasource.h"
#include "event.h"
#include "framebuffer.h"
#include "io.h"
#include "msghandler.h"
#include "router.h"
#include "scancfg.h"
#include "sockaddr.h"
#include "tcp.h"


/****
  Constants
 */

#define DEFAULT_CHECK_INTERVAL  1000        // default check interval, ms
#define DEFAULT_CONNECT_TIMEOUT 1000        // default connect timeout, ms

#define CMD_LOGIN_SERVICE       STX "sMN SetAccessMode 04 81BE23AA" ETX
#define CMD_REBOOT              STX "sMN mSCreboot" ETX


/****
  Data structures
 */

// enumeration of scanner interface states
enum _state {
    STATE_DISCONNECTED,
    STATE_INITIALISING,
    STATE_SENT_LOGIN,
    STATE_SENT_START_MEASUREMENT,
    STATE_SENT_SET_FREQUENCY,
    STATE_SENT_SET_CONFIGURATION,
    STATE_SENT_RUN,
    STATE_SENT_STATUS_QUERY,
    STATE_ACTIVE,
    STATE_SCANNING
};

// the class
struct _io {
    const char*         name;           // the scanner name
    sockaddr_t*         addr;           // the scanner socket address
    tcp_t*              sock;           // the scanner socket connection
    commands_t*         cmds;           // initialisation commands
    char*               startCmd;       // start command
    zsock_t*            pipe;           // pipe to control thread
    msghandler_t*       telegram;       // telegram handler
    enum _state         state;          // current interface state
    framebuffer_t*      buffer;         // the receive buffer
    bool                receiving;      // received data since last check?
    int                 timer;          // the check timer
    int                 checkInterval;  // scanner check interval, ms
};


/****
  Helpers
 */

// send a scanner connection/disconnection event
static void
s_event(
    io_t* self,
    enum _state state
){
    // get state code and state text
    const char* code = NULL;
    const char* text = "OK";
    switch (state) {
        // disconnected
        case STATE_DISCONNECTED:
            // send failure event code if we were previously scanning
            text = "Disconnected";
            if (self->state == STATE_SCANNING)
                code = STATE_FAIL;
            break;

        // waiting for data
        case STATE_ACTIVE:
            // send failure event code if we were previously scanning
            text = "Waiting for data";
            if (self->state == STATE_SCANNING)
                code = STATE_FAIL;
            break;

        // scanning
        case STATE_SCANNING:
            // send OK event code if we weren't previously scanning
            text = "OK";
            if (self->state != STATE_SCANNING)
                code = STATE_OK;
            break;

        // otherwise must be one of the initialisation states
        default:
            // send failure event code if we were previously scanning
            text = "Initialising";
            if (self->state == STATE_SCANNING)
                code = STATE_FAIL;
            break;
    }

    // update the state
    self->state = state;

    // log and publish the state
    msec_t timestamp = zclock_time();
    zsys_notice("[%s]: %s", self->name, text);
    zstr_sendm(self->pipe, "STATE");
    zstr_sendm(self->pipe, self->name);
    zstr_sendf(self->pipe, "%s/%ld", text, timestamp);

    // if we have an event code update
    if (code) {
        // inform our parent of the scanner state
        zsock_send(self->pipe, "ss8ss", "PARENT", "EVENT", timestamp,
              self->name, code);

        // report the fault
        zsock_send(self->pipe, "ssss8s", "PARENT",
              code[0] != STATE_OK[0]? "FAULT_DETECTED": "FAULT_CLEARED",
              self->name, "S.00", timestamp, "ZC");
    }
}

// disconnect from the scanner
static void
s_disconnect(
    io_t* self,
    zloop_t* reactor
){
    // if we have a connected socket
    if (self->sock && tcp_is_connected(self->sock)) {
        // remove the scanner data handler from the I/O reactor
        zmq_pollitem_t scanner;
        scanner.socket = NULL;
        scanner.fd = tcp_sock(self->sock);
        scanner.events = ZMQ_POLLIN;
        zloop_poller_end(reactor, &scanner);

        // close the connection
        tcp_disconnect(self->sock);
        s_event(self, STATE_DISCONNECTED);

        // destroy the frame buffer to clear any bad data
        framebuffer_destroy(&self->buffer);
    }
}

// send a command
static int
s_send(
    io_t* self,
    command_id_t id
){
    return tcp_sendstr(self->sock, commands_get(self->cmds, id));
}

// send a configuration command
static int
s_configure(
    io_t* self
){
    // operation depends on state
    int rc = 0;
    switch (self->state) {
        // if we're initialising
        case STATE_INITIALISING:
            // send the login command
            rc = s_send(self, CMD_LOGIN);
            if (rc == 0) {
                // move to login sent
                zsys_debug("[%s]: Sent login command", self->name);
                self->state = STATE_SENT_LOGIN;
            }
            break;

        // if we've just sent the login command
        case STATE_SENT_LOGIN:
            // send the start measurement command
            rc = s_send(self, CMD_START_MEASUREMENT);
            if (rc == 0) {
                // move to start measurement sent
                zsys_debug("[%s]: Sent start measurement command", self->name);
                self->state = STATE_SENT_START_MEASUREMENT;
            }
            break;

        // if we've just sent the start measurement command
        case STATE_SENT_START_MEASUREMENT:
            // send the set frequency command
            rc = s_send(self, CMD_SET_FREQUENCY);
            if (rc == 0) {
                // move to set frequency sent
                zsys_debug("[%s]: Sent set frequency command", self->name);
                self->state = STATE_SENT_SET_FREQUENCY;
            }
            break;

        // if we've just sent the set frequency command
        case STATE_SENT_SET_FREQUENCY:
            // send the set configuration command
            rc = s_send(self, CMD_SET_CONFIGURATION);
            if (rc == 0) {
                // move to set configuration sent
                zsys_debug("[%s]: Sent set configuration command", self->name);
                self->state = STATE_SENT_SET_CONFIGURATION;
            }
            break;

        // if we've just sent the set configuration command
        case STATE_SENT_SET_CONFIGURATION:
            // send the run command
            rc = s_send(self, CMD_RUN);
            if (rc == 0) {
                // move to run sent
                zsys_debug("[%s]: Sent run command", self->name);
                self->state = STATE_SENT_RUN;
            }
            break;

        // if we've just sent the run command, or a status query
        case STATE_SENT_RUN:
        case STATE_SENT_STATUS_QUERY:
            // send the status query (possibly again - keep sending until
            // we receive a response, detected in s_preprocess_telegram)
            rc = s_send(self, CMD_STATUS_QUERY);
            if (rc == 0) {
                // move to status query sent
                zsys_debug("[%s]: Sent status query", self->name);
                self->state = STATE_SENT_STATUS_QUERY;
            }
            break;

        // if we've received an "active" response
        case STATE_ACTIVE:
            // tell the scanner to start sending data
            rc = tcp_sendstr(self->sock, self->startCmd);
            if (rc == 0) {
                // log the send
                zsys_debug("[%s]: Sent start command", self->name);
            }
            break;

        // anything else is unexpected
        default:
            zsys_warning("[%s]: Unexpected state: %d", self->name, self->state);
            break;
    }

    // return the result code
    return rc;
}

// check if data begins with a specified prefix
static bool
s_begins_with(
    const char* data,
    const char* prefix
){
    return (strncmp(data, prefix, strlen(prefix)) == 0);
}

// preprocess a telegram
static int
s_preprocess_telegram(
    void* receiver,
    const char* data,
    void* arg
){
    // unused parameters
    (void)arg;

    // record the fact that we have received some data
    io_t* self = receiver;
    self->receiving = true;

    // operation depends on state
    switch (self->state) {
        // if we've just sent a status query
        case STATE_SENT_STATUS_QUERY:
            // check for "I'm active" response
            if (s_begins_with(data, "sRA STlms 7")) {
                // move to active state
                zsys_info("[%s]: Measurement active", self->name);
                self->state = STATE_ACTIVE;
            }
            break;

        // if the scanner is active
        case STATE_ACTIVE:
            // check for measurements
            if (s_begins_with(data, "sSN LMDscandata")) {
                // move to scanning mode
                zsys_info("[%s]: Scanning", self->name);

                // send OK state
                s_event(self, STATE_SCANNING);
            }
            break;

        // if we're scanning
        case STATE_SCANNING:
            // handle the telegram
            msghandler_handle(self->telegram, data, NULL);
            break;

        // no action necessary for other states
        default:
            break;
    }

    // return successfully
    return 0;
}


/****
  Event handlers
 */

// receive data from a scanner
static int
s_recv(
    zloop_t* reactor,
    zmq_pollitem_t* item,
    void* arg
){
    // unused parameters
    (void)item;

    // receive data
    io_t* self = arg;

    // consume some data from the source
    datasource_t* src = tcp_source(self->sock);
    if (framebuffer_process(self->buffer, src, reactor) < 0) {
        // disconnect from the scanner
        zsys_notice("[%s]: Read failed: %m", self->name);
        s_disconnect(self, reactor);
    }

    // return successfully
    return 0;
}

// connect to the scanner
static int
s_connect(
    io_t* self,
    zloop_t* reactor
){
    // if we're already connected, return silently
    if (tcp_is_connected(self->sock))
        return 0;

    // connect to the scanner
    zsys_debug("[%s]: Connecting", self->name);
    if (tcp_connect(self->sock, self->addr, DEFAULT_CONNECT_TIMEOUT) < 0) {
        // connection failed
        zsys_warning("[%s]: Connection failed: %m", self->name);
        return -1;
    }

    // create the reader
    zsys_notice("[%s]: Connected", self->name);

    // create a preprocessing handler for scanner telegrams
    msghandler_t* handler = msghandler_new(s_preprocess_telegram, self);
    assert(handler);

    // create the frame buffer
    self->buffer = framebuffer_new(handler);
    assert(self->buffer);

    // register the scanner data handler with the I/O reactor
    zmq_pollitem_t scanner;
    scanner.socket = NULL;
    scanner.fd = tcp_sock(self->sock);
    scanner.events = ZMQ_POLLIN;
    zloop_poller(reactor, &scanner, s_recv, self);

    // return successfully
    return 0;
}

// handle a check timer event
static int
s_handle_check(
    zloop_t* reactor,
    int timer_id,
    void* arg)
{
    // unused parameters
    (void)timer_id;

    // check if we're connecting
    io_t* self = arg;
    if (self->state == STATE_DISCONNECTED) {
        // connect to the scanner
        if (s_connect(self, reactor) == 0) {
            // check if we have initialisation commands
            if (self->cmds) {
                // move state to initialising
                s_event(self, STATE_INITIALISING);
            }
            else {
                // no initialisation - go straight to Active state
                s_event(self, STATE_ACTIVE);
            }
        }
    }
    else if (self->state == STATE_SCANNING) {
        // if no packets received since last check, go back to Active state
        if (!self->receiving) {
            s_event(self, STATE_ACTIVE);
        }

        // reset the receiving flag
        self->receiving = false;
    }
    else {
        // still initialising, so send the next command
        if (s_configure(self) < 0) {
            // failed to send command
            zsys_warning("[%s]: Failed to send command to scanner",
                  self->name);

            // disconnect from the scanner
            s_disconnect(self, reactor);
        }
    }

    // return successfully
    return 0;
}


/****
  Implementation
 */

// constructor
io_t*
io_new(
    const char* name,
    sockaddr_t* addr,
    const char* start,
    msghandler_t* telegram,
    scancfg_t* scancfg
){
    // allocate storage
    io_t* self = zmalloc(sizeof(io_t));
    assert(self);

    // store the name, address, start command, and telegram handler
    self->name = name;
    self->addr = addr;
    self->startCmd = zsys_sprintf(STX "%s" ETX, start);
    self->telegram = telegram;

    // create the socket
    self->sock = tcp_new();
    assert(self->sock);

    // set the check interval
    self->checkInterval = DEFAULT_CHECK_INTERVAL;

    // if we have scanner config, create the initialisation commands
    if (scancfg)
        self->cmds = commands_new(scancfg);

    // return the new object
    return self;
}

// destructor
void
io_destroy(
    io_t** p_self
){
    io_t* self = *p_self;
    if (self) {
        // destroy the socket connection
        tcp_destroy(&self->sock);

        // destroy the socket address
        sockaddr_destroy(&self->addr);

        // destroy the commands
        commands_destroy(&self->cmds);

        // destroy the frame buffer
        framebuffer_destroy(&self->buffer);

        // destroy the telegram handler
        msghandler_destroy(&self->telegram);

        // free the start command
        zstr_free(&self->startCmd);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// set the check interval
void
io_set_check_interval(
    io_t* self,
    int interval
){
    self->checkInterval = interval;
}

// start the I/O
void
io_start(
    io_t* self,
    zsock_t* pipe,
    zloop_t* reactor
){
    // initialise
    self->pipe = pipe;
    self->receiving = false;

    // connect to the scanner
    if (s_connect(self, reactor) < 0) {
        // initial connection attempt failed - send an event
        s_event(self, STATE_DISCONNECTED);
    }
    else {
        // connected, waiting for data
        s_event(self, STATE_ACTIVE);
    }

    // check the connection periodically
    self->timer = zloop_timer(reactor, self->checkInterval, 0,
          s_handle_check, self);
}

// stop the I/O
void
io_stop(
    io_t* self,
    zloop_t* reactor
){
    // stop the check timer
    zloop_timer_end(reactor, self->timer);

    // disconnect from the scanner
    s_disconnect(self, reactor);
}

// reboot the scanner
int
io_reboot(
    io_t* self
){
    // make sure we're connected to the scanner
    if (!tcp_is_connected(self->sock))
        return -1;

    // log in to Service mode
    int rc = tcp_sendstr(self->sock, CMD_LOGIN_SERVICE);
    if (rc) {
        // send failed
        zsys_warning("[%s]: Failed to send login command", self->name);
        return -1;
    }

    // send reboot command
    rc = tcp_sendstr(self->sock, CMD_REBOOT);
    if (rc) {
        // send failed
        zsys_warning("[%s]: Failed to send reboot command", self->name);
        return -1;
    }

    // return the result code
    return rc;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"

// global symbols to represent empty and full buffers
static framebuffer_t* BUFFER_EMPTY;
static framebuffer_t* BUFFER_FULL;


/****
 * Wrappers
 */

// wrap the commands_get() function
const char*
__wrap_commands_get(
    commands_t* self,
    command_id_t id
){
    // check that we received the expected parameters
    check_expected(self);
    check_expected(id);

    // return the mocked result
    return mock_type(const char*);
}

// wrap the commands_new() function
commands_t*
__wrap_commands_new(
    scancfg_t* cfg
){
    // unchecked parameter
    (void)cfg;

    // return the mocked result
    return mock_type(commands_t*);
}

// wrap the commands_destroy() function
void
__wrap_commands_destroy(
    commands_t** p_self
){
    // check that we received the expected parameter
    check_expected(*p_self);

    // nullify the pointer
    *p_self = NULL;
}

// wrap the zstr_sendm() function
int
__wrap_zstr_sendm(
    void* dest,
    const char* string
){
    // unchecked parameter
    (void)dest;

    // check that we received the expected string
    check_expected(string);

    // return successfully
    return 0;
}

// wrap the zstr_sendf() function
int
__wrap_zstr_sendf(
    void* dest,
    const char* format,
    ...
){
    // unchecked parameters
    (void)dest;
    (void)format;

    // return successfully
    return 0;
}

// wrap the zsock_send() function
int
__wrap_zsock_send(
    void* self,
    const char* picture,
    ...
){
    // unchecked parameter
    (void)self;

    // extract arguments from varargs
    va_list args;
    va_start(args, picture);
    va_arg(args, const char*);    // skip unchecked arg 'PARENT'
    const char* type = va_arg(args, const char*);
    va_end(args);

    // check that we received the expected message type
    check_expected(type);

    // return successfully
    return 0;
}

// wrap the tcp_new() function
tcp_t*
__wrap_tcp_new(
    void
){
    // return an arbitrary pointer
    return g_fakeptr();
}

// wrap the tcp_destroy() function
void
__wrap_tcp_destroy(
    tcp_t** p_self
){
    // check that we received the expected parameter
    check_expected(*p_self);

    // nullify the pointer
    *p_self = NULL;
}

// wrap the tcp_is_connected() function
bool
__wrap_tcp_is_connected(
    tcp_t* self
){
    // check that we received the expected parameters
    check_expected(self);

    // return the mocked result
    return mock_type(bool);
}

// wrap the tcp_sock() function
int
__wrap_tcp_sock(
    tcp_t* self
){
    // check that we received the expected parameter
    check_expected(self);

    // return the mocked result
    return mock_type(int);
}

// wrap the tcp_source() function
datasource_t*
__wrap_tcp_source(
    tcp_t* self
){
    // unchecked parameter
    (void)self;

    // return anything - the return value is not checked
    return NULL;
}

// wrap the tcp_connect() function
int
__wrap_tcp_connect(
    tcp_t* self,
    sockaddr_t* addr,
    unsigned timeo
){
    // unchecked parameter
    (void)timeo;

    // check that we received the expected parameters
    check_expected(self);
    check_expected(addr);

    // return the mocked result
    return mock_type(int);
}

// wrap tcp_sendstr() function
int
__wrap_tcp_sendstr(
    tcp_t* self,
    const char* data
){
    // check that we received the expected parameters
    check_expected(self);
    check_expected(data);

    // return the mocked result
    return mock_type(int);
}

// wrap the tcp_disconnect() function
void
__wrap_tcp_disconnect(
    tcp_t* self
){
    // check that we received the expected parameter
    check_expected(self);
}

// wrap the sockaddr_destroy() function
void
__wrap_sockaddr_destroy(
    sockaddr_t** p_self
){
    // check that we received the expected parameter
    check_expected(*p_self);

    // nullify the pointer
    *p_self = NULL;
}

// wrap the zloop_poller() function
void
__wrap_zloop_poller(
    zloop_t* self,
    zmq_pollitem_t* item,
    zloop_fn handler,
    void* arg
){
    // unchecked parameters
    (void)self;
    (void)handler;
    (void)arg;

    // check that we received the expected socket descriptor
    check_expected(item->fd);
}

// wrap the zloop_poller_end() function
void
__wrap_zloop_poller_end(
    zloop_t* self,
    zmq_pollitem_t* item
){
    // unchecked parameter
    (void)self;

    // check that we received the expected socket descriptor
    check_expected(item->fd);
}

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
    (void)delay;
    (void)times;
    (void)handler;
    (void)arg;

    // return the mocked timer ID
    return mock_type(int);
}

// wrap the zloop_timer_end() function
int
__wrap_zloop_timer_end(
    zloop_t* self,
    int timer_id
){
    // unchecked parameter
    (void)self;

    // check that we received the expected timer ID
    check_expected(timer_id);

    // return successfully
    return 0;
}

// wrap the framebuffer_new() function
framebuffer_t*
__wrap_framebuffer_new(
    msghandler_t* handler
){
    // check that we received the expected parameter
    check_expected(handler);

    // return an empty buffer
    return BUFFER_EMPTY;
}

// wrap the framebuffer_process() function
ssize_t
__wrap_framebuffer_process(
    framebuffer_t* self,
    datasource_t* src,
    void* arg
){
    // unchecked parameters
    (void)src;
    (void)arg;

    // fail if the buffer is full, otherwise return successfully
    return self == BUFFER_FULL? -1: 0;
}

// wrap the framebuffer_destroy() function
void
__wrap_framebuffer_destroy(
    framebuffer_t** p_self
){
    // check that we received the expected parameter
    check_expected(*p_self);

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
    (void)fn;
    (void)receiver;

    // return the mocked result
    return mock_type(msghandler_t*);
}

// wrap the msghandler_handle() function
int
__wrap_msghandler_handle(
    msghandler_t* self,
    const char* msg,
    void* arg
){
    // unused parameters
    (void)self;
    (void)arg;

    // check that we received the expected message
    check_expected(msg);

    // return successfully
    return 0;
}

// wrap the msghandler_destroy() function
void
__wrap_msghandler_destroy(
    msghandler_t** p_self
){
    // check that we received the expected parameter
    check_expected(*p_self);

    // nullify the pointer
    *p_self = NULL;
}


/****
 * Helpers
 */

// publish scanner state
static void
s_publish_state(
    void
){
    // publish the scanner state
    expect_string(__wrap_zstr_sendm, string, "STATE");
    expect_any(__wrap_zstr_sendm, string);
}

// setup to test s_event() function
static void
s_setup_s_event(
    const char* state
){
    // publish the scanner state
    s_publish_state();

    // send the event
    expect_string(__wrap_zsock_send, type, "EVENT");

    // send fault notification
    expect_string(__wrap_zsock_send, type, state[0] != STATE_OK[0]
          ? "FAULT_DETECTED"
          : "FAULT_CLEARED");
}

// setup to test s_disconnect() function
static void
s_setup_disconnect(
    tcp_t* sock,
    framebuffer_t* buffer
){
    // first, simulate a check if we have connected socket,...
    expect_value(__wrap_tcp_is_connected, self, sock);
    will_return(__wrap_tcp_is_connected, true);

    // ... next, simulate for storing the socket,...
    const int SOCK_FD = 1;
    expect_value(__wrap_tcp_sock, self, sock);
    will_return(__wrap_tcp_sock, SOCK_FD);

    // ... next, simulate removal of scanner data from reactor,...
    expect_value(__wrap_zloop_poller_end, item->fd, SOCK_FD);

    // ... then, simulate closing of connection...
    expect_value(__wrap_tcp_disconnect, self, sock);

    // ... finally, simulate destroying of buffer
    expect_value(__wrap_framebuffer_destroy, *p_self, buffer);
}

// setup for a call to the s_connect() function
static void
s_setup_connect(
    tcp_t* sock,
    sockaddr_t* addr
){
    // first, simulate a check if the socket is not connected,...
    expect_value(__wrap_tcp_is_connected, self, sock);
    will_return(__wrap_tcp_is_connected, false);

    // ... then, simulate a connection to it
    expect_value(__wrap_tcp_connect, self, sock);
    expect_value(__wrap_tcp_connect, addr, addr);
    will_return(__wrap_tcp_connect, 0);

    // second, simulate the creation of a handler,...
    msghandler_t* HANDLER = g_fakeptr();
    will_return(__wrap_msghandler_new, HANDLER);

    // ... then, creation of the framebuffer from the handler
    expect_value(__wrap_framebuffer_new, handler, HANDLER);

    // third, store the socket...
    const int SOCK_FD = 1;
    expect_value(__wrap_tcp_sock, self, sock);
    will_return(__wrap_tcp_sock, SOCK_FD);

    // ... register the scanner data handler with reactor
    expect_value(__wrap_zloop_poller, item->fd, SOCK_FD);
}

// test s_configure function for sending command string
static void
s_test_s_configure(
    io_t* self,
    enum _state initialstate,
    const char* cmdstring,
    enum _state finalstate
){
    // Setup 1 - initialise components of the test object
    tcp_t* SOCK = g_fakeptr();
    self->name = "Scanner00E";
    self->state = initialstate;
    self->sock = SOCK;
    self->startCmd = (char*)cmdstring;

    // Setup 2 - simulate successful sending of the command string
    expect_value(__wrap_tcp_sendstr, self, SOCK);
    expect_string(__wrap_tcp_sendstr, data, cmdstring);
    will_return(__wrap_tcp_sendstr, 0);

    // Test - send configuration command
    int rc = s_configure(self);

    // Result 1 - the command is succesfully send
    assert_int_equal(rc, 0);

    // Result 2 - configured to final state
    assert_int_equal(self->state, finalstate);
}

// test s_configure function for different states
static void
s_test_s_configure_cmd(
    enum _state initialstate,
    command_id_t id,
    enum _state finalstate
){
    // first, create a commands_t object and a fake command string,...
    commands_t* CMDS = g_fakeptr();
    const char* COMMAND = "COMMAND";

    // ... then, create io_t object and assign components
    io_t self = { cmds: CMDS };

    // second, get the command string...
    expect_value(__wrap_commands_get, self, CMDS);
    expect_value(__wrap_commands_get, id, id);
    will_return(__wrap_commands_get, COMMAND);

    // ... finally, test configuration step at initial state
    s_test_s_configure(&self,initialstate, COMMAND, finalstate);
}


/****
 * Tests
 */

// test s_event() for disconnected state
static void
s_test_s_event_disconnected(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - create the test object and initialise state
    io_t self = { state: STATE_SCANNING };

    // Setup 2 - the scanner state will transition to failed
    s_setup_s_event(STATE_FAIL);

    // Test - send a scanner disconnected event
    s_event(&self, STATE_DISCONNECTED);

    // Result - state changes to disconnected
    assert_int_equal(self.state, STATE_DISCONNECTED);
}

// test s_event() for active state
static void
s_test_s_event_active(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - create the test object and initialise state
    io_t self = { state: STATE_SCANNING };

    // Setup 2 - the scanner state will transition to failed (i.e. we
    // we were working, but now we're merely active)
    s_setup_s_event(STATE_FAIL);

    // Test - send a scanner active event
    s_event(&self, STATE_ACTIVE);

    // Result - state remains unchanged
    assert_int_equal(self.state, STATE_ACTIVE);
}

// test s_event() for scanning state
static void
s_test_s_event_scanning(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - create the test object and initialise state
    io_t self = { state: STATE_INITIALISING };

    // Setup 2 - the scanner state will transition to OK
    s_setup_s_event(STATE_OK);

    // Test - send a scanner scanning event
    s_event(&self, STATE_SCANNING);

    // Result - state changes to scanning
    assert_int_equal(self.state, STATE_SCANNING);
}

// test s_event() for scanning state
static void
s_test_s_event_other(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - create a io_t object and initialise state
    io_t self = { state: STATE_SCANNING };

    // Setup 2 - the scanner state will transition to failed
    s_setup_s_event(STATE_FAIL);

    // Test - send a scanner initialising event
    s_event(&self, STATE_INITIALISING);

    // Result - state remains unchanged
    assert_int_equal(self.state, STATE_INITIALISING);
}

// test s_disconnect() function
static void
s_test_s_disconnect(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - create the test object and initialise components
    tcp_t* SOCK = g_fakeptr();
    framebuffer_t* BUFFER = g_fakeptr();
    io_t self = {
        sock: SOCK,
        state: STATE_SCANNING,
        buffer: BUFFER,
    };

    // Setup 2 - simulate the call to s_disconnect()
    s_setup_disconnect(SOCK, BUFFER);

    // Setup 3 - the scanner state will transition to failed
    s_setup_s_event(STATE_FAIL);

    // Test - disconnect from the scanner
    s_disconnect(&self, NULL);

    // Result 1 - the state changes to disconnected
    assert_int_equal(self.state, STATE_DISCONNECTED);

    // Result 2 - the buffer pointer is nullified
    assert_null(self.buffer);
}

// test s_send() function
static void
s_test_s_send(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, create io object and initialise its components,...
    tcp_t* SOCK = g_fakeptr();
    commands_t* CMDS = g_fakeptr();
    io_t self = { sock: SOCK, cmds: CMDS };

    // ... next, simulate to get a command string,...
    const command_id_t ID = 1;
    const char* COMMAND = "COMMAND";
    expect_value(__wrap_commands_get, self, CMDS);
    expect_value(__wrap_commands_get, id, ID);
    will_return(__wrap_commands_get, COMMAND);

    // ... then simulate to send the command
    expect_value(__wrap_tcp_sendstr, self, SOCK);
    expect_string(__wrap_tcp_sendstr, data, COMMAND);
    will_return(__wrap_tcp_sendstr, 0);

    // Test - send a command
    int rc = s_send(&self, ID);

    // Result - the command is succesfully send
    assert_int_equal(rc, 0);
}

// test s_configure() function at initialising state
static void
s_test_s_configure_initialising(
    void** state
){
    // unused parameters
    (void)state;

    // Test - configuration step at "initialising" state
    s_test_s_configure_cmd(STATE_INITIALISING, CMD_LOGIN, STATE_SENT_LOGIN);
}

// test s_configure() function at sent login state
static void
s_test_s_configure_sentlogin(
    void** state
){
    // unused parameters
    (void)state;

    // Test - configuration step at "sent login" state
    s_test_s_configure_cmd(STATE_SENT_LOGIN, CMD_START_MEASUREMENT,
          STATE_SENT_START_MEASUREMENT);
}

// test s_configure() function at sent start measurement state
static void
s_test_s_configure_sentstartmeasurement(
    void** state
){
    // unused parameters
    (void)state;

    // Test - configuration step at "sent start measurement" state
    s_test_s_configure_cmd(STATE_SENT_START_MEASUREMENT, CMD_SET_FREQUENCY,
          STATE_SENT_SET_FREQUENCY);
}

// test s_configure() function at sent set frequency state
static void
s_test_s_configure_sentsetfrequency(
    void** state
){
    // unused parameters
    (void)state;

    // Test - configuration step at "sent set frequency" state
    s_test_s_configure_cmd(STATE_SENT_SET_FREQUENCY, CMD_SET_CONFIGURATION,
          STATE_SENT_SET_CONFIGURATION);
}

// test s_configure() function at sent set configuration state
static void
s_test_s_configure_sentsetconfiguration(
    void** state
){
    // unused parameters
    (void)state;

    // Test - configuration step at "sent set configuration" state
    s_test_s_configure_cmd(STATE_SENT_SET_CONFIGURATION, CMD_RUN,
          STATE_SENT_RUN);
}

// test s_configure() function at sent run state
static void
s_test_s_configure_sentrun(
    void** state
){
    // unused parameters
    (void)state;

    // Test - configuration step at "sent run" state
    s_test_s_configure_cmd(STATE_SENT_RUN, CMD_STATUS_QUERY,
          STATE_SENT_STATUS_QUERY);
}

// test s_configure() function at active state
static void
s_test_s_configure_active(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create io_t object and initialise cmds component
    commands_t* CMDS = g_fakeptr();
    io_t self = { cmds: CMDS };

    // Test - configuration step at "active" state
    const char* STARTCMD = "COMMAND";
    s_test_s_configure(&self, STATE_ACTIVE, STARTCMD, STATE_ACTIVE);
}

// test s_configure() function at other state
static void
s_test_s_configure_other(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object with the state set to "disconnected"
    //       - we don’t expect s_configure() to be called while we're disconnected
    io_t self = { state: STATE_DISCONNECTED };

    // Test - call s_configure() while in the "disconnected" state
    int rc = s_configure(&self);

    // Result 1 - return successfully anyways
    assert_int_equal(rc, 0);

    // Result 2 - the state remains unchanged
    assert_int_equal(self.state, STATE_DISCONNECTED);
}

// test the s_preprocess_telegram() function
static void
s_test_s_preprocess_telegram(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object
    io_t self = {
        state: STATE_INITIALISING,
        receiving: false
    };

    // Test - call the s_preprocess_telegram() function
    int rc = s_preprocess_telegram(&self, NULL, NULL);

    // Result 1 - the function returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - the state remains unchanged
    assert_int_equal(self.state, STATE_INITIALISING);

    // Result 3 - the receiving flag is set to true
    assert_true(self.receiving);
}

// test s_preprocess_telegram() function at sent status query state
static void
s_test_s_preprocess_telegram_sentstatusquery(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object
    io_t self = { state: STATE_SENT_STATUS_QUERY };

    // Test - preprocess a status telegram at "sent status query" state
    const char* STATUS = "sRA STlms 7";
    int rc = s_preprocess_telegram(&self, STATUS, NULL);

    // Result 1 - the function returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - the state changes to active
    assert_int_equal(self.state, STATE_ACTIVE);
}

// test s_preprocess_telegram() function while waiting for data
static void
s_test_s_preprocess_telegram_waiting(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - the scanner state will transition to OK
    s_setup_s_event(STATE_OK);

    // Test - preprocess a scan data telegram while waiting for data
    io_t self = { state: STATE_ACTIVE };
    const char* SCAN_DATA = "sSN LMDscandata";
    int rc = s_preprocess_telegram(&self, SCAN_DATA, NULL);

    // Result 1 - the function returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - the state changes to "scanning"
    assert_int_equal(self.state, STATE_SCANNING);
}

// test s_preprocess_telegram() function while scanning
static void
s_test_s_preprocess_telegram_scanning(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, create the test object,...
    io_t self = { state: STATE_SCANNING };

    // ... next, simulate the handling of a telgram message
    const char* TELEGRAM = "DATA";
    expect_string(__wrap_msghandler_handle, msg, TELEGRAM);

    // Test - preprocess the telegram at "scanning" state
    int rc = s_preprocess_telegram(&self, TELEGRAM, NULL);

    // Result 1 - the function returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - the state remains unchanged
    assert_int_equal(self.state, STATE_SCANNING);
}

// test s_recv() function when framebuffer_process() fails
static void
s_test_s_recv(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - create the test object with a full buffer, so that the
    //           call to framebuffer_process() fails
    tcp_t* SOCK = g_fakeptr();
    io_t self = {
        sock: SOCK,
        state: STATE_SCANNING,
        buffer: BUFFER_FULL,
    };

    // Setup 2 - prepare to test s_disconnect() function
    s_setup_disconnect(SOCK, BUFFER_FULL);

    // Setup 3 - the scanner state will transition to failed
    s_setup_s_event(STATE_FAIL);

    // Test - try to receive data from scanner
    s_recv(NULL, NULL, &self);

    // Result 1 - the state changes to disconnected
    assert_int_equal(self.state, STATE_DISCONNECTED);

    // Result 2 - the buffer pointer is nullified
    assert_null(self.buffer);
}

// test s_connect() function
static void
s_test_s_connect(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - create the test object
    tcp_t* SOCK = g_fakeptr();
    sockaddr_t* ADDR = g_fakeptr();
    io_t self = {
        name: "Scanner00E",
        state: STATE_SCANNING,
        sock: SOCK,
        addr: ADDR,
    };

    // Setup 2 - prepare to test s_connect()
    s_setup_connect(SOCK, ADDR);

    // Test - connect to the scanner
    int rc = s_connect(&self, NULL);

    // Result 1 - the function returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - self.buffer is a fresh, empty buffer
    assert_ptr_equal(self.buffer, BUFFER_EMPTY);
}

// test s_connect() function when already connected
static void
s_test_s_connect_alreadyconnected(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - create the test object
    tcp_t* SOCK = g_fakeptr();
    io_t self = {
        sock: SOCK
    };

    // Setup 2 - simulate the check of socket is connected
    expect_value(__wrap_tcp_is_connected, self, SOCK);
    will_return(__wrap_tcp_is_connected, true);

    // Test - try connecting to the scanner
    int rc = s_connect(&self, NULL);

    // Result - the function returns succesfully
    assert_int_equal(rc, 0);
}

// test s_connect() function when the connection fails
static void
s_test_s_connect_failed(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, create the test object,...
    tcp_t* SOCK = g_fakeptr();
    sockaddr_t* ADDR = g_fakeptr();
    io_t self = {
        name: "Scanner00E",
        sock: SOCK,
        addr: ADDR
   };

    // ... next simulate to check the socket is not connected...
    expect_value(__wrap_tcp_is_connected, self, SOCK);
    will_return(__wrap_tcp_is_connected, false);

    // ... then simulate a connection - where the connection fails
    expect_value(__wrap_tcp_connect, self, SOCK);
    expect_value(__wrap_tcp_connect, addr, ADDR);
    will_return(__wrap_tcp_connect, -1);

    // Test - try connecting to the scanner
    int rc = s_connect(&self, NULL);

    // Result - the function returns a failure code
    assert_int_equal(rc, -1);
}

// test s_handle_check() function at disconnected state, with
// initialisation commands
static void
s_test_s_handle_check_disconnected_initialising(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, create the test object,...
    tcp_t* SOCK = g_fakeptr();
    commands_t* CMDS = g_fakeptr();
    io_t self = {
        state: STATE_DISCONNECTED,
        sock: SOCK,
        cmds: CMDS
   };

    // ... next, simulate a check if the socket socket is connected...
    expect_value(__wrap_tcp_is_connected, self, SOCK);
    will_return(__wrap_tcp_is_connected, true);

    // the scanner state will be published
    s_publish_state();

    // Test - call s_handle_check() while disconnected
    int rc = s_handle_check(NULL, 0, &self);

    // Result 1 - the function returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - state changes to initialising
    assert_int_equal(self.state, STATE_INITIALISING);
}

// test s_handle_check() function at disconnected state with no
// initialisation command
static void
s_test_s_handle_check_disconnected_active(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, create the test object,...
    tcp_t* SOCK = g_fakeptr();
    io_t self = {
        state: STATE_DISCONNECTED,
        sock: SOCK,
        cmds: NULL
   };

    // ... next, simulate to check if the socket is connected...
    expect_value(__wrap_tcp_is_connected, self, SOCK);
    will_return(__wrap_tcp_is_connected, true);

    // the scanner state will be published
    s_publish_state();

    // Test - call s_handle_check() function while in disconnected state
    int rc = s_handle_check(NULL, 0, &self);

    // Result 1 - the function returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - the state changes to active
    assert_int_equal(self.state, STATE_ACTIVE);
}

// test s_handle_check() function at scanning state when we're not receiving
static void
s_test_s_handle_check_scanning(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - begin with creation of the test object...
    tcp_t* SOCK = g_fakeptr();
    io_t self = {
        sock: SOCK,
        state: STATE_SCANNING,
        receiving: false,
    };

    // the scanner state will transition to failed
    s_setup_s_event(STATE_FAIL);

    // Test - call s_handle_check() while in scanning state but not
    //        receiving
    int rc = s_handle_check(NULL, 0, &self);

    // Result 1 - the function returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - state becomes "active", i.e. waiting for data
    assert_int_equal(self.state, STATE_ACTIVE);
}

// test s_handle_check() function at initialising state, when we fail
// to send the initialisation command
static void
s_test_s_handle_check_initialising(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - first, create the test object,...
    tcp_t* SOCK = g_fakeptr();
    commands_t* CMDS = g_fakeptr();
    framebuffer_t* BUFFER = g_fakeptr();
    io_t self = {
        name: "Scanner00E",
        sock: SOCK,
        cmds: CMDS,
        state: STATE_INITIALISING,
        buffer: BUFFER,
    };

    // ... next, simulate to get an initialisation command,...
    const char* COMMAND = "COMMAND";
    expect_value(__wrap_commands_get, self, CMDS);
    expect_value(__wrap_commands_get, id, CMD_LOGIN);
    will_return(__wrap_commands_get, COMMAND);

    // ... then, simulate to send the command - this should fail
    expect_value(__wrap_tcp_sendstr, self, SOCK);
    expect_string(__wrap_tcp_sendstr, data, COMMAND);
    will_return(__wrap_tcp_sendstr, -1);

    // Setup 2 - prepare the call to s_disconnect()
    s_setup_disconnect(SOCK, BUFFER);

    // Setup 3 - the scanner state will be published
    s_publish_state();

    // Test - call the s_handle_check() function
    int rc = s_handle_check(NULL, 0, &self);

    // Result 1 - the function returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - the state changes to disconnected
    assert_int_equal(self.state, STATE_DISCONNECTED);
}

// test constructor
static void
s_test_io_new(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate the creation of a command_t object
    commands_t* CMDS = g_fakeptr();
    will_return(__wrap_commands_new, CMDS);

    // Test - create an io_t object
    const char* NAME = "Scanner00E";
    sockaddr_t* ADDR = g_fakeptr();
    scancfg_t* SCANCFG = g_fakeptr();
    io_t* self = io_new(NAME, ADDR, "START", NULL, SCANCFG);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - the components are assigned correctly
    assert_string_equal(self->name, NAME);
    assert_ptr_equal(self->addr, ADDR);
    assert_string_equal(self->startCmd, STX "START" ETX);
    assert_ptr_equal(self->cmds, CMDS);

    // Cleanup - free start command string and the object
    zstr_free(&self->startCmd);
    free(self);
}

// test destructor
static void
s_test_io_destructor(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - create the test object and assign components
    io_t* self = malloc(sizeof(io_t));
    tcp_t* SOCK = g_fakeptr();
    sockaddr_t* ADDR = g_fakeptr();;
    framebuffer_t* BUFFER = g_fakeptr();
    msghandler_t* HANDLER = g_fakeptr();
    commands_t* CMDS = g_fakeptr();
    self->startCmd = strdup("COMMAND");
    self->sock = SOCK;
    self->addr = ADDR;
    self->buffer = BUFFER;
    self->telegram = HANDLER;
    self->cmds = CMDS;

    // Setup 2 - prepare wrapper functions for each of the destructors
    expect_value(__wrap_tcp_destroy, *p_self, SOCK);
    expect_value(__wrap_sockaddr_destroy, *p_self, ADDR);
    expect_value(__wrap_commands_destroy, *p_self, CMDS);
    expect_value(__wrap_framebuffer_destroy, *p_self, BUFFER);
    expect_value(__wrap_msghandler_destroy, *p_self, HANDLER);

    // Test - destroy the object
    io_destroy(&self);

    // Result - the pointer has been nullified
    assert_null(self);
}

// test io_set_check_interval() function
static void
s_test_io_set_check_interval(
    void** state
){
    // unused parameters
    (void)state;

    // Test - set the check interval
    io_t self;
    const int INTERVAL = 1;
    io_set_check_interval(&self, INTERVAL);

    // Result - check interval component is assigned correctly
    assert_int_equal(self.checkInterval, INTERVAL);
}

// test io_start() function for successful connection
static void
s_test_io_start(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - begin with creation of the test object,...
    tcp_t* SOCK = g_fakeptr();
    io_t self = {
        state: STATE_DISCONNECTED,
        sock: SOCK,
    };

    // ... then, simulate a check if the socket is connected
    expect_value(__wrap_tcp_is_connected, self, SOCK);
    will_return(__wrap_tcp_is_connected, true);

    // Setup 2 - the scanner state will be published
    s_publish_state();

    // Setup 3 - get a fake timer ID
    const int TIMER_ID = 1;
    will_return(__wrap_zloop_timer, TIMER_ID);

    // Test -  start the I/O
    zsock_t* PIPE = g_fakeptr();
    io_start(&self, PIPE, NULL);

    // Result 1 - the pipe component is assigned correctly
    assert_ptr_equal(self.pipe, PIPE);

    // Result 2 - the receiving flag is reset
    assert_false(self.receiving);

    // Result 3 - the state changes to active
    assert_int_equal(self.state, STATE_ACTIVE);

    // Result 4 - the timer ID is assigned correctly
    assert_int_equal(self.timer, TIMER_ID);
}

// test io_start() function for failed connection
static void
s_test_io_start_fail(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - first, create the test object,...
    tcp_t* SOCK = g_fakeptr();
    sockaddr_t* ADDR = g_fakeptr();
    io_t self = {
        state: STATE_DISCONNECTED,
        sock: SOCK,
        addr: ADDR,
    };

    // ... next, simulate a check if the socket is not connected,...
    expect_value(__wrap_tcp_is_connected, self, SOCK);
    will_return(__wrap_tcp_is_connected, false);

    // ... then simulating a connection failure
    expect_value(__wrap_tcp_connect, self, SOCK);
    expect_value(__wrap_tcp_connect, addr, ADDR);
    will_return(__wrap_tcp_connect, -1);

    // Setup 2 - the scanner state will be published
    s_publish_state();

    // Setup 3 - prepare __wrap_zloop_timer() to return a timer ID
    const int TIMER_ID = 1;
    will_return(__wrap_zloop_timer, TIMER_ID);

    // Test -  try to start the I/O
    zsock_t* PIPE = g_fakeptr();
    io_start(&self, PIPE, NULL);

    // Result 1 - pipe component is assigned
    assert_ptr_equal(self.pipe, PIPE);

    // Result 2 - receiving flag is reset
    assert_false(self.receiving);

    // Result 3 - state changes to disconnected state
    assert_int_equal(self.state, STATE_DISCONNECTED);

    // Result 4 - the timer ID is assigned correctly
    assert_int_equal(self.timer, TIMER_ID);
}

// test io_stop() function
static void
s_test_io_stop(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - begin with the creation of the test object,...
    tcp_t* SOCK = g_fakeptr();
    framebuffer_t* BUFFER = g_fakeptr();
    const int TIMER_ID = 1;
    io_t self = {
        sock: SOCK,
        state: STATE_SCANNING,
        buffer: BUFFER,
        timer: TIMER_ID
    };

    // ... then pass the timer ID __wrap_zloop_timer_end()
    expect_value(__wrap_zloop_timer_end, timer_id, TIMER_ID);

    // Setup 2 - prepare for the call to s_disconnect()
    s_setup_disconnect(SOCK, BUFFER);

    // Setup 3 - the scanner state will transition to failed
    s_setup_s_event(STATE_FAIL);

    // Test - stop the I/O
    io_stop(&self, NULL);

    // Result 1 - the state changes to disconnected
    assert_int_equal(self.state, STATE_DISCONNECTED);

    // Result 2 - the buffer pointer is nullified
    assert_null(self.buffer);
}

// test io_reboot() function
static void
s_test_io_reboot(
    void** state
){
    // unused parameters
    (void)state;

    // Setup  - first, create the test object,...
    tcp_t* SOCK = g_fakeptr();
    io_t self = {
        name: "Scanner00E",
        state: STATE_SCANNING,
        sock: SOCK
    };

    // ... next, simulate a check if the socket is connected,...
    expect_value(__wrap_tcp_is_connected, self, SOCK);
    will_return(__wrap_tcp_is_connected, true);

    // ... then, simulate sending of login sevice and reboot command
    expect_value_count(__wrap_tcp_sendstr, self, SOCK, 2);
    expect_string(__wrap_tcp_sendstr, data, CMD_LOGIN_SERVICE);
    expect_string(__wrap_tcp_sendstr, data, CMD_REBOOT);
    will_return_count(__wrap_tcp_sendstr, 0, 2);

    // Test -  reboot the I/O
    int rc = io_reboot(&self);

    // Result - reboot succeeded and returned 0
    assert_int_equal(rc, 0);
}

// test io_reboot() function for failed connection
static void
s_test_io_reboot_fail_connection(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, create of test object and initialise its components,...
    tcp_t* SOCK = g_fakeptr();
    io_t self = {
        name: "Scanner00E",
        state: STATE_SCANNING,
        sock: SOCK
    };

    // ... then simulate a check if the socket is not connected
    expect_value(__wrap_tcp_is_connected, self, SOCK);
    will_return(__wrap_tcp_is_connected, false);

    // Test -  reboot the I/O
    int rc = io_reboot(&self);

    // Result - reboot fails and returns error
    assert_int_equal(rc, -1);
}

// test io_reboot() function for failed to send login to service mode command
static void
s_test_io_reboot_fail_send_login(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, create io object and initialise its components
    tcp_t* SOCK = g_fakeptr();
    io_t self = {
        name: "Scanner00E",
        state: STATE_SCANNING,
        sock: SOCK
    };

    // ... next, simulate a check if the socket is connected,...
    expect_value(__wrap_tcp_is_connected, self, SOCK);
    will_return(__wrap_tcp_is_connected, true);

    // ... then simulate sending of login command - sending should fail
    expect_value(__wrap_tcp_sendstr, self, SOCK);
    expect_string(__wrap_tcp_sendstr, data, CMD_LOGIN_SERVICE);
    will_return(__wrap_tcp_sendstr, -1);

    // Test - reboot the I/O
    int rc = io_reboot(&self);

    // Result - reboot fails and return error
    assert_int_equal(rc, -1);
}

// test io_reboot() function for failed to send reboot command
static void
s_test_io_reboot_fail_send_reboot(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create io object and initialise its components
    tcp_t* SOCK = g_fakeptr();
    io_t self = {
        name: "Scanner00E",
        state: STATE_SCANNING,
        sock: SOCK
    };

    // ... next, simulate a check if the socket is connected,...
    expect_value(__wrap_tcp_is_connected, self, SOCK);
    will_return(__wrap_tcp_is_connected, true);

    // ... then simulate sending of login service and reboot commands -
    // former should succeed and latter should fail
    expect_value_count(__wrap_tcp_sendstr, self, SOCK, 2);
    expect_string(__wrap_tcp_sendstr, data, CMD_LOGIN_SERVICE);
    expect_string(__wrap_tcp_sendstr, data, CMD_REBOOT);
    will_return(__wrap_tcp_sendstr, 0);    
    will_return(__wrap_tcp_sendstr, -1);

    // Test -  reboot the I/O
    int rc = io_reboot(&self);

    // Result - reboot fails and returns error
    assert_int_equal(rc, -1);
}

// test case for DXBZC-56 - ensure scanner buffer is cleared on disconnect
static void
s_test_dxbzc_56(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - create the test object with a full buffer
    sockaddr_t* ADDR = g_fakeptr();
    tcp_t* SOCK = g_fakeptr();
    io_t self = {
        name: "Scanner00E",
        addr: ADDR,
        sock: SOCK,
        state: STATE_SCANNING,
        buffer: BUFFER_FULL,
    };

    // Setup 2 - simulate the disconnection caused by the full buffer
    s_setup_disconnect(SOCK, BUFFER_FULL);

    // Setup 3 - the scanner state will transition to failed
    s_setup_s_event(STATE_FAIL);

    // Setup 4 - simulate the subsequent reconnection
    s_setup_connect(SOCK, ADDR);


    /**
     * Test
     */

    // Step 1 - try to receive - this will cause a disconnection due
    //          to the full buffer
    s_recv(NULL, NULL, &self);

    // Step 2 - reconnect - in reality this would be called from
    //          s_handle_check(), but we might as well call it direct
    int rc = s_connect(&self, NULL);

    // Result 1 - the reconnection succeeds
    assert_int_equal(rc, 0);

    // Result 2 - the buffer is now empty
    assert_ptr_equal(self.buffer, BUFFER_EMPTY);
}

// setup function
int
io_test_setup(
    void** state
){
    // unused parameter
    (void)state;

    // initialise the symbols which represent empty and full buffers
    BUFFER_EMPTY = g_fakeptr();
    BUFFER_FULL = g_fakeptr();

    // return successfully
    return 0;
}

// self-test function
int
io_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_event_disconnected),
        cmocka_unit_test(s_test_s_event_active),
        cmocka_unit_test(s_test_s_event_scanning),
        cmocka_unit_test(s_test_s_event_other),
        cmocka_unit_test(s_test_s_disconnect),
        cmocka_unit_test(s_test_s_send),
        cmocka_unit_test(s_test_s_configure_initialising),
        cmocka_unit_test(s_test_s_configure_sentlogin),
        cmocka_unit_test(s_test_s_configure_sentstartmeasurement),
        cmocka_unit_test(s_test_s_configure_sentsetfrequency),
        cmocka_unit_test(s_test_s_configure_sentsetconfiguration),
        cmocka_unit_test(s_test_s_configure_sentrun),
        cmocka_unit_test(s_test_s_configure_active),
        cmocka_unit_test(s_test_s_configure_other),
        cmocka_unit_test(s_test_s_preprocess_telegram),
        cmocka_unit_test(s_test_s_preprocess_telegram_sentstatusquery),
        cmocka_unit_test(s_test_s_preprocess_telegram_waiting),
        cmocka_unit_test(s_test_s_preprocess_telegram_scanning),
        cmocka_unit_test(s_test_s_recv),
        cmocka_unit_test(s_test_s_connect),
        cmocka_unit_test(s_test_s_connect_alreadyconnected),
        cmocka_unit_test(s_test_s_connect_failed),
        cmocka_unit_test(s_test_s_handle_check_disconnected_initialising),
        cmocka_unit_test(s_test_s_handle_check_disconnected_active),
        cmocka_unit_test(s_test_s_handle_check_scanning),
        cmocka_unit_test(s_test_s_handle_check_initialising),
        cmocka_unit_test(s_test_io_new),
        cmocka_unit_test(s_test_io_destructor),
        cmocka_unit_test(s_test_io_set_check_interval),
        cmocka_unit_test(s_test_io_start),
        cmocka_unit_test(s_test_io_start_fail),
        cmocka_unit_test(s_test_io_stop),
        cmocka_unit_test(s_test_io_reboot),
        cmocka_unit_test(s_test_io_reboot_fail_connection),
        cmocka_unit_test(s_test_io_reboot_fail_send_login),
        cmocka_unit_test(s_test_io_reboot_fail_send_reboot),
        cmocka_unit_test(s_test_dxbzc_56)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
