/**
 * child.c      A child application which we are controlling.
 *
 *  Created on: 25-Jan-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "child.h"
#include "childmgr.h"
#include "process.h"
#include "processmgr.h"
#include "router.h"


/****
  Constants
 */

#define EXECUTABLE              "app"   // the executable name


/****
  Data structures
 */

// the class definition
struct _child {
    char*           identity;           // the child application identity
    childmgr_t*     mgr;                // the child manager
    process_t*      process;            // the child application process
    processmgr_t*   processmgr;         // the process manager
    router_t*       router;             // the event router
    zsock_t*        sock;               // the connection to the child
    msec_t          lastSeen;           // time of last msg from child
    int             timer;              // the ID of the check timer
};


/****
  Forward declarations
 */

// forward-declare the s_check function
static zloop_timer_fn s_check;


/****
  Helpers
 */

// cancel the check timer
static void
s_cancel_check(
    child_t* self,
    zloop_t* reactor
){
    // if the check timer is running
    if (self->timer >= 0) {
        // cancel it and clear the timer ID
        zloop_timer_end(reactor, self->timer);
        self->timer = -1;
    }
}

// schedule a check
static void
s_schedule_check(
    child_t* self,
    zloop_t* reactor
){
    // start the check timer
    int timeout = childmgr_timeout(self->mgr);
    self->timer = zloop_timer(reactor, timeout, 1, s_check, self);
}

// cleanup the connection and routing for the child
static void
s_cleanup(
    child_t* self,
    zloop_t* reactor
){
    // stop receiving from the socket
    if (self->sock)
        router_stop(self->router, self->sock, reactor);

    // stop the check timer
    s_cancel_check(self, reactor);

    // update the child manager with the new state
    childmgr_update(self->mgr, self->identity, STATECODE_FAIL);

    // destroy the socket
    zsock_destroy(&self->sock);
}

// check the application
static int
s_check(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)timer_id;

    // clear the timer ID
    child_t* self = arg;
    self->timer = -1;

    // if the process isn't running
    bool ok = false;
    if (!self->process || !process_running(self->process)) {
        // application has terminated - clean up the connection
        zsys_notice("[" MODULE_NAME "]: %s has terminated", self->identity);
        s_cleanup(self, reactor);
    }
    else {
        // compute time since last response
        msec_t last_seen = zclock_mono() - self->lastSeen;
        zsys_debug("[" MODULE_NAME "]: %s last seen %dms ago",
              self->identity, last_seen);

        // check if missed heartbeats exceeds the threshold
        if (last_seen > (childmgr_timeout(self->mgr) *
              childmgr_hb_threshold(self->mgr))) {
            // application is unresponsive
            zsys_warning("[" MODULE_NAME "]: %s is unresponsive, terminating",
                  self->identity);
            child_terminate(self, reactor);
        }
        else {
            // child is OK
            ok = true;

            // send a ping and schedule the next check
            zsys_debug("[" MODULE_NAME "]: Sending PING to %s", self->identity);
            zstr_send(self->sock, "PING");
            s_schedule_check(self, reactor);
        }
    }

    // return successfully if the child is OK, or we are clustered
    return (ok || childmgr_clustered(self->mgr))? 0: -1;
}

// process child seen event
static void
s_seen(
    child_t* self,
    zloop_t* reactor
){
    // update the last seen time
    zsys_debug("[" MODULE_NAME "]: %s seen", self->identity);
    self->lastSeen = zclock_mono();

    // cancel any pending check
    s_cancel_check(self, reactor);

    // schedule the next check
    s_schedule_check(self, reactor);
}

// receive an event from the child
static int
s_recv(
    zloop_t* reactor,
    zsock_t* src,
    void* arg
){
    // note that we've seen the child
    child_t* self = arg;
    s_seen(self, reactor);

    // receive and process the event
    return router_recv(self->router, src, reactor);
}


/****
  Implementation
 */

// constructor
child_t*
child_new(
    const char* identity,
    processmgr_t* processmgr,
    router_t* router,
    childmgr_t* mgr
){
    // allocate space
    child_t* self = zmalloc(sizeof(child_t));
    assert(self);

    // store the application identity, router, process and child managers
    self->identity = strdup(identity);
    self->router = router;
    self->processmgr = processmgr;
    self->mgr = mgr;

    // no check timer yet
    self->timer = -1;

    // return the new object
    return self;
}

// destructor
void
child_destroy(
    child_t** p_self
){
    child_t* self = *p_self;
    if (self) {
        // destroy the socket
        zsock_destroy(&self->sock);

        // terminate the process asynchronously
        processmgr_terminate(self->processmgr, &self->process);

        // free the application identity
        zstr_free(&self->identity);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// launch the child application
int
child_launch(
    child_t* self,
    zlistx_t* args,
    zloop_t* reactor
){
    // if we have a process
    if (self->process) {
        // if the process is already running, return silently
        if (process_running(self->process))
            return 0;

        // make sure the dead/dying process dies
        processmgr_terminate(self->processmgr, &self->process);
    }

    // bind to an endpoint to which the child application can connect
    char* endpoint = zsys_sprintf("@ipc://@/%s/parent", self->identity);
    self->sock = zsock_new_dealer(endpoint);
    if (!self->sock) {
        zsys_warning("[" MODULE_NAME "]: Failed to bind to %s: %s", endpoint,
              zmq_strerror(errno));
        zstr_free(&endpoint);
        return -1;
    }

    // free the endpoint
    zstr_free(&endpoint);

    // set send timeout on the socket
    zsock_set_sndtimeo(self->sock, childmgr_timeout(self->mgr));

    // prepend the application identity to the argument list
    zlistx_add_start(args, self->identity);

    // create the library path for the process
    char* libpath = zsys_sprintf("%s/lib", self->identity);

    // create the child application process
    self->process = processmgr_createx(self->processmgr, EXECUTABLE,
          args, libpath);

    // free the library path
    zstr_free(&libpath);

    // remove the config file from the argument list
    zlistx_detach(args, NULL);

    // make sure the process was created successfully
    if (!self->process) {
        // destroy the socket and fail
        zsock_destroy(&self->sock);
        return -1;
    }

    // we have seen the child
    s_seen(self, reactor);

    // start receiving events from the socket
    zloop_reader(reactor, self->sock, s_recv, self);

    // update the child manager
    childmgr_update(self->mgr, self->identity, STATECODE_OK);

    // return successfully
    return 0;
}

// terminate the child application
void
child_terminate(
    child_t* self,
    zloop_t* reactor
){
    // if the process is still running
    if (self->process && process_running(self->process)) {
        // update the application manager
        childmgr_update(self->mgr, self->identity, STATECODE_ERRATIC);

        // if we're connected to the application, terminate it
        if (self->sock && zstr_send(self->sock, "$TERM") >= 0) {
            // wait to allow the application to terminate cleanly
            process_wait(self->process);
        }
    }

    // clean up the connection to the child
    s_cleanup(self, reactor);

    // terminate the process
    processmgr_terminate(self->processmgr, &self->process);
}

// send a message to the child application
int
child_send(
    child_t* self,
    zmsg_t* msg
){
    // send the message
    return zsock_send(self->sock, "m", msg);
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"

// declare constants
const int TIMEOUT = 1000;
const int HB_THRESHOLD = 1;


/****
 * Helpers
 */

// setup function for testing s_cleanup()
static void
s_setup_cleanup(
    zsock_t* sock
){
    // stop receiving from the socket
    expect_value(__wrap_router_stop, sock, sock);

    // update the child manager
    expect_value(__wrap_childmgr_update, state, STATECODE_FAIL);
}

// perform a test of the child_launch() method
static void
s_do_test_child_launch(
    process_t* initial_process
){
    // Setup - first, bind to the endpoint...
    will_return(__wrap_zsock_new_dealer_checked, g_fakeptr());

    // ... next, set the send timeout on the socket...
    expect_value(__wrap_zsock_set_sndtimeo, sndtimeo, TIMEOUT);

    // ... next, create child the process...
    process_t* PROCESS = g_fakeptr();
    will_return(__wrap_processmgr_createx, PROCESS);

    // ... next, schedule a check timer...
    const int TIMER_ID = 1;
    expect_value(__wrap_zloop_timer, delay, TIMEOUT);
    will_return(__wrap_zloop_timer, TIMER_ID);

    // ... then update the child manager
    expect_value(__wrap_childmgr_update, state, STATECODE_OK);

    // Test - launch the child application
    zlistx_t* list = zlistx_new();
    child_t self = {
        .process = initial_process,
        .identity = (char*)"IDENTITY",
        .timer = -1
    };
    int rc;
    rc = child_launch(&self, list, NULL);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - the process is created
    assert_ptr_equal(self.process, PROCESS);

    // Result 3 - timer ID is assigned
    assert_int_equal(self.timer, TIMER_ID);

    // Cleanup - destroy the list
    zlistx_destroy(&list);
}

// setup function for testing child_terminate()
static void
s_setup_child_terminate(
    zsock_t* sock
){
    // the child process is initially running
    will_return(__wrap_process_running, true);

    // update the child manager
    expect_value(__wrap_childmgr_update, state, STATECODE_ERRATIC);

    // terminate application
    expect_value(__wrap_zstr_send, string, "$TERM");

    // then cleanup the connection and routing
    s_setup_cleanup(sock);
}


/****
 * Wrapper functions
 */

// wrap the childmgr_timeout() function
int
__wrap_childmgr_timeout(
    childmgr_t* self
){
    // unchecked parameters
    (void)self;

    // return constant timeout
    return TIMEOUT;
}

// wrap the childmgr_update() function
void
__wrap_childmgr_update(
    childmgr_t* self,
    const char* identity,
    int state
){
    // unchecked parameters
    (void)self;
    (void)identity;

    // check expected parameters
    check_expected(state);
}

// wrap the childmgr_hb_threshold() function
int
__wrap_childmgr_hb_threshold(
    childmgr_t* self
){
    // unchecked parameters
    (void)self;

    // return missed heartbeats threshold
    return HB_THRESHOLD;
}

// wrap the childmgr_clustered() function
bool
__wrap_childmgr_clustered(
    childmgr_t* self
){
    // unchecked parameters
    (void)self;

    // return false
    return false;
}

// wrap the process_running() function
bool
__wrap_process_running(
    process_t* self
){
    // unchecked parameters
    (void)self;

    // return mock result
    return mock_type(bool);
}

// wrap the processmgr_terminate() function
void
__wrap_processmgr_terminate(
    processmgr_t* self,
    process_t** p_process
){
    // unchecked parameters
    (void)self;

    // nullify the reference
    *p_process = NULL;
}

// wrap the process_wait() function
int
__wrap_process_wait(
    process_t* self
){
    // unchecked parameters
    (void)self;

    // return successfully
    return 0;
}

// wrap the processmgr_createx() function
process_t*
__wrap_processmgr_createx(
    processmgr_t* self,
    const char* executable,
    zlistx_t* args,
    const char* libpath
){
    // unchecked parameters
    (void)self;
    (void)executable;
    (void)args;
    (void)libpath;

    // return mock result
    return mock_type(process_t*);
}

// wrap the router_recv() function
int
__wrap_router_recv(
    router_t* self,
    zsock_t* sock,
    zloop_t* reactor
){
    // unchecked parameters
    (void)self;
    (void)sock;
    (void)reactor;

    // return successfully
    return 0;
}

// wrap the router_stop() function
void
__wrap_router_stop(
    router_t* self,
    zsock_t* sock,
    zloop_t* reactor
){
    // unchecked parameters
    (void)self;
    (void)reactor;

    // check expected parameters
    check_expected(sock);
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
    (void)times;
    (void)handler;
    (void)arg;

    // checked expected parameters
    check_expected(delay);

    // return mock result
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

    // check expected parameters
    check_expected(timer_id);

    // return successfully
    return 0;
}

// wrap the zloop_reader() function
int
__wrap_zloop_reader(
    zloop_t* self,
    zsock_t* sock,
    zloop_reader_fn handler,
    void* arg
){
    // unchecked parameters
    (void)self;
    (void)sock;
    (void)handler;
    (void)arg;

    // return successfully
    return 0;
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
    zmsg_t* msg = va_arg(argptr, zmsg_t*);
    va_end(argptr);

    // check expected parameters
    check_expected(msg);

    // return successfully
    return 0;
}

// wrap the zsock_set_sndtimeo() function
void
__wrap_zsock_set_sndtimeo(
    void* self,
    int sndtimeo
){
    // unchecked parameters
    (void)self;

    // check expected parameters
    check_expected(sndtimeo);
}

// wrap the zsys_warning() function
void
__wrap_zsys_warning(
    const char* format,
    ...
){
    // check expected parameters
    check_expected(format);
}


/****
 * Tests
 */

// test s_cancel_check() method
static void
s_test_s_cancel_check(
    void** state
){
    // unused parameter
    (void)state;

    // Test - cancel the timer
    const int TIMER_ID = 1;
    child_t self = { .timer = TIMER_ID };
    expect_value(__wrap_zloop_timer_end, timer_id, TIMER_ID);
    s_cancel_check(&self, NULL);

    // Result - timer ID is cleared
    assert_int_equal(self.timer, -1);
}

// test s_schedule_check() method
static void
s_test_s_schedule_check(
    void** state
){
    // unused parameter
    (void)state;

    // Test - start the check timer
    const int TIMER_ID = 1;
    child_t self;
    expect_value(__wrap_zloop_timer, delay, TIMEOUT);
    will_return(__wrap_zloop_timer, TIMER_ID);
    s_schedule_check(&self, NULL);

    // Result - timer ID is set
    assert_int_equal(self.timer, TIMER_ID);
}

// test s_cleanup() method
static void
s_test_s_cleanup(
    void** state
){
    // unused parameter
    (void)state;

    // Test - cleanup connection and routing for the child
    const int TIMER_ID = 1;
    zsock_t* sock = g_fakeptr();
    child_t self = { .sock = sock, .timer = TIMER_ID };
    s_setup_cleanup(sock);
    expect_value(__wrap_zloop_timer_end, timer_id, TIMER_ID);
    s_cleanup(&self, NULL);

    // Result - socket is destroyed
    assert_null(self.sock);
}

// test s_check() method
static void
s_test_s_check(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, the child process is initially running...
    will_return(__wrap_process_running, true);

    // ... next, send a ping...
    expect_value(__wrap_zstr_send, string, "PING");

    // ... next, schedule a check...
    const int TIMER_ID = 1;
    expect_value(__wrap_zloop_timer, delay, TIMEOUT);
    will_return(__wrap_zloop_timer, TIMER_ID);

    // Test - check the application
    child_t self = { .process = g_fakeptr(), .lastSeen = zclock_mono() };
    int rc = s_check(NULL, TIMER_ID, &self);

    // Result - return successfully
    assert_int_equal(rc, 0);
}

// test s_check() method when application is terminated
static void
s_test_s_check_processterminated(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, clean up the connection...
    expect_value(__wrap_childmgr_update, state, STATECODE_FAIL);

    // Test - check the application
    child_t self = { .process = NULL };
    int rc = s_check(NULL, 0, &self);

    // Result - failed to check
    assert_int_equal(rc, -1);
}

// test s_check() method when heartbeat exceeds threshold
static void
s_test_s_check_hb_threshold(
    void** state
){
    // unused parameter
    (void)state;

    // // Setup - first, the child process is initially running...
    will_return(__wrap_process_running, true);

    // ... then child application is terminated...
    zsock_t* SOCK = g_fakeptr();
    s_setup_child_terminate(SOCK);

    // Test - try to check the application - we expect a warning because
    //        the last scene has exceeded the threshold
    expect_any(__wrap_zsys_warning, format);
    child_t self = { .process = g_fakeptr(), .sock = SOCK, .lastSeen = 0};
    int rc = s_check(NULL, 0, &self);

    // Result - return error
    assert_int_equal(rc, -1);
}

// test s_seen() method
static void
s_test_s_seen(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - schedule a check timer
    const int TIMER_ID = 1;
    expect_value(__wrap_zloop_timer, delay, TIMEOUT);
    will_return(__wrap_zloop_timer, TIMER_ID);

    // Test - process the child seen event
    child_t self = { .timer = -1 };
    s_seen(&self, NULL);

    // Result - timer ID is assigned
    assert_int_equal(self.timer, TIMER_ID);
}

// test s_recv()
static void
s_test_s_recv(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - schedule the next check
    const int TIMER_ID = 1;
    expect_value(__wrap_zloop_timer, delay, TIMEOUT);
    will_return(__wrap_zloop_timer, TIMER_ID);

    // Test - receive an event from child
    child_t self = { .timer = -1 };
    int rc = s_recv(NULL, NULL, &self);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// test the constructor
static void
s_test_child_new(
    void** state
){
    // unused parameter
    (void)state;

    // Test - create a child_t object
    const char* IDENTITY = "IDENTITY";
    processmgr_t* PROCESSMGR = g_fakeptr();
    router_t* ROUTER = g_fakeptr();
    childmgr_t* MGR = g_fakeptr();
    child_t* self = child_new(IDENTITY, PROCESSMGR, ROUTER, MGR);

    // Result 1 - object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_string_equal(self->identity, IDENTITY);
    assert_ptr_equal(self->router, ROUTER);
    assert_ptr_equal(self->processmgr, PROCESSMGR);
    assert_ptr_equal(self->mgr, MGR);
    assert_int_equal(self->timer, -1);

    // Cleanup - destroy the object
    child_destroy(&self);
}

// test the destructor
static void
s_test_child_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the test object
    child_t* self = malloc(sizeof(child_t));
    self->sock = g_fakeptr();
    self->identity = strdup("");

    // Test - destroy the object
    child_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test the child_launch() method
static void
s_test_child_launch(
    void** state
){
    // unused parameter
    (void)state;

    // Test - perform the test with no pre-existing process
    s_do_test_child_launch(NULL);
}

// test the child_launch() method with a non-running pre-existing process
static void
s_test_child_launch_processexisting(
    void** state
){
    // unused parameter
    (void)state;

    // Test - perform the test with a non-running pre-existing process
    will_return(__wrap_process_running, false);
    s_do_test_child_launch(g_fakeptr());
}

// test child_launch() method for an already running child process
static void
s_test_child_launch_processrunning(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to launch the child application - expected to return
    //        immediately because it is already running
    child_t self = { .process = g_fakeptr() };
    int rc;
    will_return(__wrap_process_running, true);
    rc = child_launch(&self, NULL, NULL);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// test child_launch() method for a failed process creation
static void
s_test_child_launch_fail(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, bind to the endpoint...
    will_return(__wrap_zsock_new_dealer_checked, g_fakeptr());
    
    // ... then set the send timeout on the socket
    expect_value(__wrap_zsock_set_sndtimeo, sndtimeo, TIMEOUT);

    // Test - try to launch child application - failed to create the
    //        child the process
    zlistx_t* list = zlistx_new();
    child_t self = {
        .process = NULL,
        .identity = (char*)"IDENTITY",
        .timer = -1
    };
    int rc;
    will_return(__wrap_processmgr_createx, NULL);
    rc = child_launch(&self, list, NULL);

    // Result 1 - returns error
    assert_int_equal(rc, -1);

    // Result 2 - socket is destroyed
    assert_null(self.sock);

    // Result 3 - no timer is started
    assert_int_equal(self.timer, -1);

    // Cleanup - destroy the list
    zlistx_destroy(&list);
}

// test child_launch() method when failed to bind the socket
static void
s_test_child_launch_fail_bind(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, failed to bind to the endpoint...
    will_return(__wrap_zsock_new_dealer_checked, NULL);;

    // Test - try to launch the child application - we expect a warning
    zlistx_t* list = zlistx_new();
    child_t self = {
        .process = NULL,
        .identity = (char*)"IDENTITY",
        .timer = -1
    };
    int rc;
    expect_any(__wrap_zsys_warning, format);
    rc = child_launch(&self, list, NULL);

    // Result - returns error
    assert_int_equal(rc, -1);

    // Cleanup - destroy the list
    zlistx_destroy(&list);
}

// test child_terminate() method
static void
s_test_child_terminate(
    void** state
){
    // unused parameter
    (void)state;

    // Test - terminate the child application
    zsock_t* SOCK = g_fakeptr();
    child_t self = {
        .process = g_fakeptr(),
        .sock = SOCK,
        .timer = -1
    };
    s_setup_child_terminate(SOCK);
    child_terminate(&self, NULL);

    // Result - the socket and process are destroyed
    assert_null(self.sock);
    assert_null(self.process);
}

// test child_send()
static void
s_test_child_send(
    void** state
){
    // unused parameter
    (void)state;

    // Test - send to the child application
    child_t self;
    zmsg_t* MSG = g_fakeptr();
    expect_value(__wrap_zsock_send, msg, MSG);
    int rc = child_send(&self, MSG);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// self-test function
int
child_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_cancel_check),
        cmocka_unit_test(s_test_s_schedule_check),
        cmocka_unit_test(s_test_s_cleanup),
        cmocka_unit_test(s_test_s_check),
        cmocka_unit_test(s_test_s_check_processterminated),
        cmocka_unit_test(s_test_s_check_hb_threshold),
        cmocka_unit_test(s_test_s_seen),        
        cmocka_unit_test(s_test_s_recv),
        cmocka_unit_test(s_test_child_new),
        cmocka_unit_test(s_test_child_destroy),
        cmocka_unit_test(s_test_child_launch),
        cmocka_unit_test(s_test_child_launch_processexisting),
        cmocka_unit_test(s_test_child_launch_processrunning),
        cmocka_unit_test(s_test_child_launch_fail),
        cmocka_unit_test(s_test_child_launch_fail_bind),
        cmocka_unit_test(s_test_child_terminate),
        cmocka_unit_test(s_test_child_send)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
