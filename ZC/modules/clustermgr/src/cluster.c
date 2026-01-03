/**
 * cluster.c    A cluster in which this node participates. Uses a
 *              Raft-like consensus algorithm[1] to elect the Leader
 *              node on which the application will run.
 *
 *              [1] http://raft.github.io
 *
 *  Created on: 23-Jan-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "cluster.h"
#include "clustermgr.h"

/****
  Constants
 */

#define CFG_APPLICATION         "application"
#define CFG_ARGS                "args"
#define CFG_SIZE                "size"

#define DEFAULT_SIZE            2

#define MAX_RANDOM_DELAY        1000


// enumeration of node states
enum _state {
    STATE_FOLLOWER,
    STATE_CANDIDATE,
    STATE_LEADER
};


/****
  Data structures
 */

// the class definition
struct _cluster {
    const char*     app;            // the name of the clustered app
    char*           site;           // the site ID
    zmsg_t*         args;           // the command-line arguments
    clustermgr_t*   mgr;            // the cluster manager
    int             size;           // the cluster size
    enum _state     state;          // state of this node within cluster
    char*           leader;         // name of the active peer node
    int             electionTimer;  // the election timer
    int             votes;          // votes received in the election
};


/****
  Helpers
 */

// forward declaration
static zloop_timer_fn s_elect;

// schedule a leadership election
static void
s_do_schedule_election(
    cluster_t* self,
    msec_t delay,
    bool silent,
    zloop_t* reactor
){
    // make sure an election isn't already scheduled
    if (self->electionTimer)
        return;

    // add a random delay, so that if multiple peers try at the same
    // time, one is likely to win before the other gets anywhere
    delay += randof(MAX_RANDOM_DELAY);

    // become a follower until the election start
    self->state = STATE_FOLLOWER;

    // clear the vote count - we are not accepting votes yet
    self->votes = 0;

    // start a timer to start the election
    if (!silent)
        zsys_info("[" MODULE_NAME "]: Scheduling election for %s "
              "in %dms", self->app, delay);
    self->electionTimer = zloop_timer(reactor, delay, 1, s_elect, self);
}

// schedule a normal leadership election
static void
s_schedule_election(
    cluster_t* self,
    msec_t delay,
    zloop_t* reactor
){
    s_do_schedule_election(self, delay, false, reactor);
}

// schedule a leadership election silently
static void
s_schedule_election_silently(
    cluster_t* self,
    msec_t delay,
    zloop_t* reactor
){
    s_do_schedule_election(self, delay, true, reactor);
}

// cancel any pending election
static void
s_cancel_election(
    cluster_t* self,
    zloop_t* reactor
){
    // if an election is running
    if (self->electionTimer) {
        // cancel it
        zloop_timer_end(reactor, self->electionTimer);
        self->electionTimer = 0;

        // clear the vote count - we are no longer accepting votes
        self->votes = 0;
    }
}

// check if we have reached a quorum
static bool
s_check_quorum(
    cluster_t* self,
    zloop_t* reactor
){
    // we need more than half the votes
    if (self->votes * 2 <= self->size)
        return false;

    // we have quorum
    zsys_info("[" MODULE_NAME "]: Quorum achieved for %s with %d votes",
          self->app, self->votes);

    // if the election timer is running, cancel it
    s_cancel_election(self, reactor);

    // launch the application
    clustermgr_send(self->mgr, "ssm", "LAUNCH", self->app, self->args);

    // silently schedule another election, with an extra-long delay,
    // just in case the application doesn't come up for any reason
    msec_t delay = clustermgr_interval(self->mgr) * 2;
    s_schedule_election_silently(self, delay, reactor);

    // we won!
    return true;
}

// count votes in an election
static int
s_count_votes(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)timer_id;

    // clear the election timer
    cluster_t* self = arg;
    self->electionTimer = 0;

    // check for quorum tie
    zsys_info("[" MODULE_NAME "]: Election for %s concluded with %d vote%s",
          self->app, self->votes, self->votes != 1? "s": "");
    if (self->votes * 2 == self->size) {
        // we need a tiebreak
        zsys_info("[" MODULE_NAME "]: Quorum tie for %s; requesting tiebreak",
              self->app);

        // trivial tiebreak algorithm - always win! In the event of a
        // tie, this will result in a race between two subclusters - we
        // are relying on this race to be one-sided, so that when one
        // subcluster starts up, its running state is received by the
        // other subcluster before that one tries to start up too. If
        // both subclusters start up simultaneously, a split-brain
        // situation will occur (although one of the nodes should soon
        // STONITH the other one). The way around this would be to use
        // a third-party quorum tiebreaker which can grant quorum to
        // one subcluster and refuse the other. I think the tiebreak
        // token would need to expire after a (shortish) time and we
        // would need to continuously re-request it for as long as we
        // don't have an absolute quorum - otherwise a node dying
        // while holding the tiebreak token would prevent the other
        // node from acquiring it. In the meantime though...
        ++self->votes;
    }

    // check whether quorum has been exceeded
    if (!s_check_quorum(self, reactor)) {
        // we lost the election
        zsys_info("[" MODULE_NAME "]: Election lost for %s", self->app);

        // schedule another election later, in case no-one else wins
        s_schedule_election(self, clustermgr_interval(self->mgr), reactor);
    }

    // return successfully
    return 0;
}

// elect a new leader
static int
s_elect(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)timer_id;

    // if we have a leader, or are no longer a follower, just clear the timer
    cluster_t* self = arg;
    if (self->leader || self->state != STATE_FOLLOWER) {
        zsys_info("[" MODULE_NAME "]: Election aborted for %s", self->app);
        self->electionTimer = 0;
        return 0;
    }

    // become a candidate
    zsys_info("[" MODULE_NAME "]: Running election for %s", self->app);
    self->state = STATE_CANDIDATE;

    // initialise number of votes to 1 (we are voting for ourselves, obvs)
    self->votes = 1;

    // ask our peers to vote for us
    clustermgr_send(self->mgr, "ssss", "SENDTO", "ALL", "CASTVOTE", self->app);

    // start a timer to count the votes at the end of the election
    msec_t duration = clustermgr_interval(self->mgr);
    self->electionTimer = zloop_timer(reactor, duration, 1,
          s_count_votes, self);

    // return successfully
    return 0;
}

// terminate the application on a peer node
static void
s_kill_peer(
    cluster_t* self
){
    // if we think someone else is leader
    if (self->leader) {
        // make sure the application is no longer running on the peer
        zsys_info("[" MODULE_NAME "]: Terminating %s on %s", self->app,
              self->leader);
        clustermgr_send(self->mgr, "ssss", "SENDTO", self->leader,
              "KILL", self->app);

        // free the old leader name
        zstr_free(&self->leader);
    }
}


/****
  Implementation
 */

// constructor
cluster_t*
cluster_new(
    config_setting_t* cfg,
    clustermgr_t* mgr
){
    // allocate space
    cluster_t* self = zmalloc(sizeof(cluster_t));
    assert(self);

    // store the reference to the cluster manager
    self->mgr = mgr;

    // set default cluster size and create container for args
    self->size = DEFAULT_SIZE;
    self->args = zmsg_new();
    assert(self->args);

    // if the configuration is a scalar
    if (config_setting_is_scalar(cfg)) {
        // the string is the application name
        self->app = config_setting_get_string(cfg);
    }
    else {
        // lookup the application name
        if (!config_setting_lookup_string(cfg, CFG_APPLICATION,
              &self->app)) {
            zsys_warning("[" MODULE_NAME "]: Application not specified");
            cluster_destroy(&self);
            return NULL;
        }

        // lookup the cluster size
        config_setting_lookup_int(cfg, CFG_SIZE, &self->size);

        // lookup the command-line arguments
        const config_setting_t* args = config_setting_lookup(cfg, CFG_ARGS);
        if (args) {
            // iterate through the arguments
            for (int i = 0; i < config_setting_length(args); ++i) {
                // add the argument to the list
                zmsg_addstr(self->args,
                      config_setting_get_string_elem(args, i));
            }
        }
    }

    // extract the site ID from the application name
    self->site = zsys_sprintf("%.4s", self->app);
    assert(self->site);

    // return the new object
    return self;
}

// destructor
void
cluster_destroy(
    cluster_t** p_self
){
    cluster_t* self = *p_self;
    if (self) {
        // destroy the command-line arguments
        zmsg_destroy(&self->args);

        // free the leader node name
        zstr_free(&self->leader);

        // free the site ID
        zstr_free(&self->site);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// access the application which runs on the cluster
const char*
cluster_app(
    cluster_t* self
){
    return self->app;
}

// access the state of the application on this node
int
cluster_state(
    cluster_t* self
){
    return self->state == STATE_LEADER? STATECODE_OK: STATECODE_FAIL;
}

// vote on whether we want another node to run this cluster
bool
cluster_vote(
    cluster_t* self,
    const char* peername
){
    // if we're not a follower, vote against
    if (self->state != STATE_FOLLOWER) {
        zsys_info("[" MODULE_NAME "]: Voting against %s for %s; "
              "not a follower", peername, self->app);
        return false;
    }

    // if we know of a different leader, vote against
    if (self->leader && !streq(self->leader, peername)) {
        zsys_info("[" MODULE_NAME "]: Voting against %s for %s; "
              "following %s", peername, self->app, self->leader);
        return false;
    }

    // we are voting in favour, so become a ("proxy") candidate - we
    // are not participating in the election, but we mustn't vote in
    // favour again, as we can only vote for one node
    zsys_info("[" MODULE_NAME "]: Voting for %s as leader for %s",
          peername, self->app);
    self->state = STATE_CANDIDATE;

    // vote in favour
    return true;
}

// process a vote from a peer
void
cluster_process_vote(
    cluster_t* self,
    const char* vote,
    zloop_t* reactor
){
    // if we are counting votes, and the vote was in favour
    if (self->votes && streq(vote, "YES")) {
        // increment votes in favour
        ++self->votes;

        // check if we now have a quorum
        s_check_quorum(self, reactor);
    }
}

// the cluster is running on this node
void
cluster_running(
    cluster_t* self,
    zloop_t* reactor
){
    // cancel any pending election
    s_cancel_election(self, reactor);

    // if we think the application is running on a peer node, kill it
    s_kill_peer(self);

    // if we didn't already realise that we were leader
    if (self->state != STATE_LEADER) {
        // we are now the leader
        self->state = STATE_LEADER;

        // generate a site OK event
        clustermgr_send(self->mgr, "sss", "LOCEVENT", self->app, STATE_OK);

        // send fault cleared
        clustermgr_send(self->mgr, "ssss8s", "FAULT_CLEARED", self->site,
              "SiteManager", "F.00", zclock_time(), "ZC");
    }
}

// the cluster is not running on this node
void
cluster_not_running(
    cluster_t* self,
    zloop_t* reactor
){
    // if we were leader
    if (self->state == STATE_LEADER) {
        // generate a site failed event
        clustermgr_send(self->mgr, "sss", "LOCEVENT", self->app, STATE_FAIL);

        // send the fault notification
        clustermgr_send(self->mgr, "ssss8s", "FAULT_DETECTED", self->site,
              "SiteManager", "F.00", zclock_time(), "ZC");

        // become a follower
        self->state = STATE_FOLLOWER;
    }

    // if we don't have a leader
    if (!self->leader && self->state != STATE_LEADER) {
        // schedule an election after a delay, to give someone else an
        // opportunity to take over
        s_schedule_election(self, clustermgr_interval(self->mgr), reactor);
    }
}

// the cluster is running on a peer node
void
cluster_running_on_peer(
    cluster_t* self,
    const char* peername,
    zloop_t* reactor
){
    // if we think the application is running on a peer
    if (self->leader) {
        // if it's the same peer, silently ignore the update
        if (streq(self->leader, peername))
            return;

        // otherwise terminate the application on the other node
        s_kill_peer(self);
    }
    else {
        // we think it's running locally, so kill it
        clustermgr_send(self->mgr, "ss", "KILL", self->app);
    }

    // cancel any pending election
    zsys_notice("[" MODULE_NAME "]: %s is running on %s", self->app, peername);
    s_cancel_election(self, reactor);

    // remember the new leader
    self->leader = strdup(peername);
    assert(self->leader);

    // become a follower
    self->state = STATE_FOLLOWER;

    // generate a site OK event
    clustermgr_send(self->mgr, "sss", "LOCEVENT", self->app, STATE_OK);

    // send fault cleared
    clustermgr_send(self->mgr, "ssss8s", "FAULT_CLEARED", self->site,
          "SiteManager", "F.00", zclock_time(), "ZC");
}

// the cluster is not running on a peer node
void
cluster_not_running_on_peer(
    cluster_t* self,
    const char* peername,
    zloop_t* reactor
){
    // if the peer was leader
    if (self->leader && streq(self->leader, peername)) {
        // the application has failed
        zsys_notice("[" MODULE_NAME "]: %s failed on %s", self->app,
              peername);

        // clear the old leader name
        zstr_free(&self->leader);

        // generate a site failed event
        clustermgr_send(self->mgr, "sss", "LOCEVENT", self->app, STATE_FAIL);

        // send the fault notification
        clustermgr_send(self->mgr, "ssss8s", "FAULT_DETECTED", self->site,
              "SiteManager", "F.00", zclock_time(), "ZC");
    }

    // if we don't have a leader
    if (!self->leader && self->state != STATE_LEADER) {
        // start an election straight away
        s_schedule_election(self, 0, reactor);
    }
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"

// declare constants
const int TIMER_ID = 1;


/****
 * Helpers
 */

// setup function to schedule an election
static void
s_setup_schedule_election(
    void
){
    // schedule the election with random delay
    expect_value(__wrap_zloop_timer, handler, s_elect);
    will_return(__wrap_zloop_timer, TIMER_ID);
}

// setup function when cluster is not running
static void
s_setup_cluster_not_running(
    void
){
    // schedule the election with random delay
    s_setup_schedule_election();

    // we'll get an event and a fault notification
    expect_value(__wrap_clustermgr_send, string, "LOCEVENT");
    expect_value(__wrap_clustermgr_send, string, "FAULT_DETECTED");
}


/****
 * Wrapper functions
 */

// wrap the clustermgr_send() function
int
__wrap_clustermgr_send(
    clustermgr_t* self,
    const char* picture,
    ...
){
    // unchecked parameters
    (void)self;
    (void)picture;

    // extract from the variable argument
    va_list argptr;
    va_start(argptr, picture);
    const char* string = va_arg(argptr, const char*);
    va_end(argptr);

    // check expected parameters
    check_expected(string);

    // return successfully
    return 0;
}

// wrap the clustermgr_interval() function
msec_t
__wrap_clustermgr_interval(
    clustermgr_t* self
){
    // unchecked parameters
    (void)self;

    // returns some constant
    return 1;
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
    (void)delay;
    (void)times;
    (void)arg;

    // checked expected parameters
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

// wrap the config_setting_is_scalar() function
int
__wrap_config_setting_is_scalar(
    const config_setting_t* setting
){
    // unchecked parameters
    (void)setting;

    // return mock result
    return mock_type(int);
}

// wrap the config_setting_get_string() function
const char*
__wrap_config_setting_get_string(
    const config_setting_t* setting
){
    // unchecked parameters
    (void)setting;

    // return mock result
    return mock_type(const char*);
}

// wrap the config_setting_get_string_elem() function
const char*
__wrap_config_setting_get_string_elem(
    const config_setting_t* setting,
    int index
){
    // unchecked parameters
    (void)setting;
    (void)index;

    // return mock result
    return mock_type(const char*);
}

// wrap the config_setting_length() function
int
__wrap_config_setting_length(
    const config_setting_t* setting
){
    // unchecked parameters
    (void)setting;

    // return mock result
    return mock_type(int);
}

// wrap the config_setting_lookup() function
config_setting_t*
__wrap_config_setting_lookup(
    const config_setting_t* setting,
    const char* path
){
    // unchecked parameters
    (void)setting;
    (void)path;

    // return mock result
    return mock_type(config_setting_t*);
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

// wrap the zmsg_addstr() function
int
__wrap_zmsg_addstr(
    zmsg_t *self,
    const char *string
){
    // unchecked parameters
    (void)self;

    // check expected parameters
    check_expected(string);

    // return successfully
    return 0;
}

// wrap the zsys_info() function
void
__wrap_zsys_info(
    const char *format,
    ...
){
    // unchecked parameters
    (void)format;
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

// test s_do_schedule_election() method
static void
s_test_s_do_schedule_election(
    void** state
){
    // unused parameter
    (void)state;

    // Test - schedule a leadership election
    cluster_t self = { .electionTimer = 0, .state = STATE_CANDIDATE };
    s_setup_schedule_election();
    s_do_schedule_election(&self, 0, false, NULL);

    // Result 1 - state changes to follower
    assert_int_equal(self.state, STATE_FOLLOWER);

    // Result 2 - election timer is assigned
    assert_int_equal(self.electionTimer, TIMER_ID);
}

// test s_do_schedule_election() method with an existing election scheduled
static void
s_test_s_do_schedule_election_prescheduled(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to schedule a leadership election that already exists
    const int TIMER = 2;
    cluster_t self = { .electionTimer = TIMER };
    s_do_schedule_election(&self, 0, false, NULL);

    // Result - election timer ID remains unchanged
    assert_int_equal(self.electionTimer, TIMER);
}

// test s_schedule_election(() method
static void
s_test_s_schedule_election(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - schedule the election with random delay
    s_setup_schedule_election();

    // Test - schedule a leadership with logging information
    cluster_t self = { .electionTimer = 0, .state = STATE_CANDIDATE };
    s_schedule_election(&self, 0, NULL);

    // Result - election timer ID is assigned
    assert_int_equal(self.electionTimer, TIMER_ID);
}

// test s_schedule_election_silently() method
static void
s_test_s_schedule_election_silently(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - schedule the election with random delay
    s_setup_schedule_election();

    // Test - schedule a leadership without logging information
    cluster_t self = { .electionTimer = 0, .state = STATE_CANDIDATE };
    s_schedule_election_silently(&self, 0, NULL);
}

// test s_cancel_election() method
static void
s_test_s_cancel_election(
    void** state
){
    // unused parameter
    (void)state;

    // Test - cancel the running election
    cluster_t self = { .electionTimer = TIMER_ID };
    expect_value(__wrap_zloop_timer_end, timer_id, TIMER_ID);
    s_cancel_election(&self, NULL);

    // Result - the timer ID is reset
    assert_int_equal(self.electionTimer, 0);
}

// test s_check_quorum() method
static void
s_test_s_check_quorum(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, cancel any pending election...
    expect_value(__wrap_zloop_timer_end, timer_id, TIMER_ID);

    // ... next, launch the application...
    expect_value(__wrap_clustermgr_send, string, "LAUNCH");

    // ... then silently schedule next election
    s_setup_schedule_election();

    // Test - check if we have reached a quorum with maximum votes
    cluster_t self = { 
        .electionTimer = TIMER_ID,
        .votes = DEFAULT_SIZE,
        .size = DEFAULT_SIZE,
    };
    bool rc = s_check_quorum(&self, NULL);

    // Result - quorum is achieved
    assert_true(rc);
}

// test s_check_quorum() method for a failed to reach a quorum
static void
s_test_s_check_quorum_failed(
    void** state
){
    // unused parameter
    (void)state;

    // Test - check if we have reached a quorum with maximum votes
    cluster_t self = { .votes = 1, .size = DEFAULT_SIZE };
    bool rc = s_check_quorum(&self, NULL);

    // Result - quorum is not achieved
    assert_false(rc);
}

// test s_count_votes() method
static void
s_test_s_count_votes(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, launch the application...
    expect_value(__wrap_clustermgr_send, string, "LAUNCH");

    // next, silently schedule next election
    s_setup_schedule_election();

    // Test - count the votes in an election
    cluster_t self = { .votes = 1, .size = DEFAULT_SIZE };
    int rc = s_count_votes(NULL, 0, &self);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - election timer ID is assigned
    assert_int_equal(self.electionTimer, TIMER_ID);
}

// test s_count_votes() method for a lost election
static void
s_test_s_count_votes_lost(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, silently schedule next election
    s_setup_schedule_election();

    // Test - count the votes in an election
    cluster_t self = { .votes = 0, .size = DEFAULT_SIZE };
    int rc = s_count_votes(NULL, 0, &self);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// test s_elect() method
static void
s_test_s_elect(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, send message to peers...
    expect_value(__wrap_clustermgr_send, string, "SENDTO");

    // ... then start timer to count votes
    expect_value(__wrap_zloop_timer, handler, s_count_votes);
    will_return(__wrap_zloop_timer, TIMER_ID);

    // Test - elect a new leader
    cluster_t self = { .leader = NULL, .state = STATE_FOLLOWER };
    int rc = s_elect(NULL, 0, &self);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - timer ID is assigned
    assert_int_equal(self.electionTimer, TIMER_ID);
}

// test s_elect() method when we already have a leader
static void
s_test_s_elect_existing_leader(
    void** state
){
    // unused parameter
    (void)state;

    // Test - elect a new leader
    cluster_t self = { .leader = strdup("LEADER") };
    int rc = s_elect(NULL, 0, &self);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - timer ID is cleared
    assert_int_equal(self.electionTimer, 0);

    // Cleanup - free the leader name
    zstr_free(&self.leader);
}

// test s_kill_peer() method
static void
s_test_s_kill_peer(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, send message to peers...
    expect_value(__wrap_clustermgr_send, string, "SENDTO");

    // Test - terminate the application on a peer node
    cluster_t self = { .leader = strdup("LEADER") };
    s_kill_peer(&self);

    // Result -  the older leader name is cleared
    assert_null(self.leader);
}

// test constructor
static void
s_test_cluster_new(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, find the application name...
    const char* NAME = "APPLICATION";
    will_return(__wrap_config_setting_is_scalar, CONFIG_FALSE);
    will_return(__wrap_config_setting_lookup_string, NAME);

    // ... next, lookup the cluster size...
    const int SIZE = 1;
    will_return(__wrap_config_setting_lookup_int, SIZE);

    // ... then lookup the command-line arguments and add it to the list
    config_setting_t* ARGS = g_fakeptr();
    const char* ARG = "ARGUMENT";
    will_return(__wrap_config_setting_lookup, ARGS);
    will_return_count(__wrap_config_setting_length, 1, 2);
    will_return(__wrap_config_setting_get_string_elem, ARG);
    expect_value(__wrap_zmsg_addstr, string, ARG);

    // Test - create a cluster_t object
    clustermgr_t* MGR = g_fakeptr();
    cluster_t* self = cluster_new(NULL, MGR);

    // Result 1 - object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_ptr_equal(self->mgr, MGR);
    assert_int_equal(self->size, SIZE);
    assert_non_null(self->args);
    assert_string_equal(self->app, NAME);

    // Cleanup - destroy the object
    cluster_destroy(&self);
}

// test constructor for a scalar configuration
static void
s_test_cluster_new_scalar(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, get the app name from scalar configuration
    const char* NAME = "APPLICATION";
    will_return(__wrap_config_setting_is_scalar, CONFIG_TRUE);
    will_return(__wrap_config_setting_get_string, NAME);

    // Test - create a cluster_t object
    clustermgr_t* MGR = g_fakeptr();
    cluster_t* self = cluster_new(NULL, MGR);

    // Result 1 - object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_int_equal(self->size, DEFAULT_SIZE);
    assert_string_equal(self->app, NAME);

    // Cleanup - destroy the object
    cluster_destroy(&self);
}

// test constructor when failed to specify application name
static void
s_test_cluster_new_fail(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - failed to find the application name
    will_return(__wrap_config_setting_is_scalar, CONFIG_FALSE);
    will_return(__wrap_config_setting_lookup_string, NULL);

    // Test - try to create a cluster_t object - expect a warning
    expect_any(__wrap_zsys_warning, format);
    cluster_t* self = cluster_new(NULL, NULL);

    // Result - object is not created
    assert_null(self);
}

// test destructor
static void
s_test_cluster_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Test - destroy the test object
    cluster_t* self = malloc(sizeof(cluster_t));
    self->args = zmsg_new();
    self->leader = strdup("ZCA");
    self->site = strdup("TEST");
    cluster_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test cluster_app() method
static void
s_test_cluster_app(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the application on the cluster
    const char* NAME = "APPLICATION";
    cluster_t self = { .app = NAME };
    assert_string_equal(cluster_app(&self), NAME);
}

// test cluster_state() method
static void
s_test_cluster_state(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the state of the application - OK state is expected
    cluster_t self = { .state = STATE_LEADER };
    assert_int_equal(cluster_state(&self), STATECODE_OK);
}

// test cluster_state() method when application isn't running
static void
s_test_cluster_state_fail(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the state when application isn't running on the
    //        cluster - failed state is expected
    cluster_t self = { .state = STATE_FOLLOWER };
    assert_int_equal(cluster_state(&self), STATECODE_FAIL);
}

// test cluster_vote() method
static void
s_test_cluster_vote(
    void** state
){
    // unused parameter
    (void)state;

    // Test - vote on whether we want peer node to run this cluster
    cluster_t self = { .state = STATE_FOLLOWER, .leader = NULL };
    bool rc = cluster_vote(&self, "PEERNAME");

    // Result 1 - votes in favour
    assert_true(rc);

    // Result 2 - state of the node changes to candidate
    assert_int_equal(self.state, STATE_CANDIDATE);
}

// test cluster_vote() method for a non follower node
static void
s_test_cluster_vote_nonfollower(
    void** state
){
    // unused parameter
    (void)state;

    // Test - vote on whether we don't want peer node to run this cluster
    cluster_t self = { .state = STATE_CANDIDATE };
    bool rc = cluster_vote(&self, "PEERNAME");

    // Result - votes against
    assert_false(rc);
}

// test cluster_vote() method for a peer non leader node
static void
s_test_cluster_vote_nonleader(
    void** state
){
    // unused parameter
    (void)state;

    // Test - vote if we want non leader peer node to run this cluster
    cluster_t self = { 
        .state = STATE_FOLLOWER,
        .leader = strdup("LEADER")
    };
    bool rc = cluster_vote(&self, "PEERNAME");

    // Result - votes against
    assert_false(rc);

    // Cleanup - clear the leader name
    zstr_free(&self.leader);
}

// test cluster_process_vote() method
static void
s_test_cluster_process_vote(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - launch the application
    expect_value(__wrap_clustermgr_send, string, "LAUNCH");

    // schedule the election with random delay
    s_setup_schedule_election();

    // Test - process a vote from a peer
    int votes = 1;
    cluster_t self = { .size = DEFAULT_SIZE, .votes = votes };
    cluster_process_vote(&self, "YES", NULL);

    // Result - quorum is reached and number of votes is reset
    assert_int_equal(self.votes, 0);
}

// test cluster_process_vote() method for no vote
static void
s_test_cluster_process_vote_novote(
    void** state
){
    // unused parameter
    (void)state;

    // Test - process a vote from peer
    int votes = 1;
    cluster_t self = { .votes = votes };
    cluster_process_vote(&self, "NO", NULL);

    // Result - number of votes is unchanged
    assert_int_equal(self.votes, votes);
}

// test cluster_running() method
static void
s_test_cluster_running(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, cancel the running election...
    expect_value(__wrap_zloop_timer_end, timer_id, TIMER_ID);

    // ... next, first, send message to peers...
    expect_value(__wrap_clustermgr_send, string, "SENDTO");

    // ... then generate a site event and fault cleared notification
    expect_value(__wrap_clustermgr_send, string, "LOCEVENT");
    expect_value(__wrap_clustermgr_send, string, "FAULT_CLEARED");

    // Test - cluster is running on this node
    cluster_t self = { 
        .state = STATE_CANDIDATE,
        .leader = strdup("LEADER"),
        .electionTimer = TIMER_ID
    };
    cluster_running(&self, NULL);

    // Result 1 - the timer ID is reset
    assert_int_equal(self.electionTimer, 0);

    // Result 2 - old leader name is cleared
    assert_null(self.leader);

    // Result 3 - state of application is changed to leader
    assert_int_equal(self.state, STATE_LEADER);
}

// test cluster_not_running() method
static void
s_test_cluster_not_running(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - prepare when cluster is not running
    s_setup_cluster_not_running();

    // Test - cluster is running on this node
    cluster_t self = { 
        .state = STATE_LEADER,
        .leader = NULL,
        .electionTimer = 0
    };
    cluster_not_running(&self, NULL);

    // Result 1 - application changes to follower
    assert_int_equal(self.state, STATE_FOLLOWER);

    // Result 2 - election timer ID is assigned
    assert_int_equal(self.electionTimer, TIMER_ID);
}

// test cluster_running_on_peer() method
static void
s_test_cluster_running_on_peer(
    void** state
){
    // unused parameter
    (void)state;

    // Test - cluster is running on peer node which is the same as leader
    const char* LEADER = "LEADER";
    cluster_t self = { .leader = strdup(LEADER) };
    cluster_running_on_peer(&self, LEADER, NULL);

    // Cleanup - clear the leader
    zstr_free(&self.leader);
}

// test cluster_running_on_peer() method where the peer isn't leader
static void
s_test_cluster_running_on_peer_newleader(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, send message to peers...
    expect_value(__wrap_clustermgr_send, string, "SENDTO");

    // ... next, generate a site event and fault cleared notification
    expect_value(__wrap_clustermgr_send, string, "LOCEVENT");
    expect_value(__wrap_clustermgr_send, string, "FAULT_CLEARED");

    // Test - cluster is running on peer node which isn't the same as leader
    const char* NEWLEADER = "NEWLEADER";
    cluster_t self = { .electionTimer = 0, .leader = strdup("LEADER") };
    cluster_running_on_peer(&self, NEWLEADER, NULL);

    // Result 1 - new leader is assigned
    assert_string_equal(self.leader, NEWLEADER);

    // Result 2 - node state changes to follower
    assert_int_equal(self.state, STATE_FOLLOWER);

    // Cleanup - clear the leader
    zstr_free(&self.leader);
}

// test cluster_running_on_peer() method when the app is running locally
static void
s_test_cluster_running_on_peer_locally(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, KILL the application...
    expect_value(__wrap_clustermgr_send, string, "KILL");

    // ... then generate a site event and a fault cleared notification
    expect_value(__wrap_clustermgr_send, string, "LOCEVENT");
    expect_value(__wrap_clustermgr_send, string, "FAULT_CLEARED");

    // Test - cluster is running on peer node
    const char* PEERNAME = "NAME";
    cluster_t self = { .electionTimer = 0, .leader = NULL };
    cluster_running_on_peer(&self, PEERNAME, NULL);

    // Result 1 - new leader is assigned
    assert_string_equal(self.leader, PEERNAME);

    // Result 2 - node state changes to follower
    assert_int_equal(self.state, STATE_FOLLOWER);

    // Cleanup - clear the leader
    zstr_free(&self.leader);
}

// test cluster_not_running_on_peer() method
static void
s_test_cluster_not_running_on_peer(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - prepare when cluster is not running
    s_setup_cluster_not_running();

    // Test - cluster is not running on peer node
    const char* PEERNAME = "NAME";
    cluster_t self = { .electionTimer = 0, .leader = strdup(PEERNAME),
          .state = STATE_FOLLOWER };
    cluster_not_running_on_peer(&self, PEERNAME, NULL);

    // Result - old leader name is cleared
    assert_null(self.leader);

    // Cleanup - clear the leader
    zstr_free(&self.leader);
}

// self-test function
int
cluster_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_do_schedule_election),
        cmocka_unit_test(s_test_s_do_schedule_election_prescheduled),
        cmocka_unit_test(s_test_s_schedule_election),
        cmocka_unit_test(s_test_s_schedule_election_silently),
        cmocka_unit_test(s_test_s_cancel_election),
        cmocka_unit_test(s_test_s_check_quorum),
        cmocka_unit_test(s_test_s_check_quorum_failed),
        cmocka_unit_test(s_test_s_count_votes_lost),
        cmocka_unit_test(s_test_s_count_votes),
        cmocka_unit_test(s_test_s_elect),
        cmocka_unit_test(s_test_s_elect_existing_leader),
        cmocka_unit_test(s_test_s_kill_peer),
        cmocka_unit_test(s_test_cluster_new),
        cmocka_unit_test(s_test_cluster_new_scalar),
        cmocka_unit_test(s_test_cluster_new_fail),
        cmocka_unit_test(s_test_cluster_destroy),
        cmocka_unit_test(s_test_cluster_app),
        cmocka_unit_test(s_test_cluster_state),
        cmocka_unit_test(s_test_cluster_state_fail),
        cmocka_unit_test(s_test_cluster_vote),
        cmocka_unit_test(s_test_cluster_vote_nonfollower),
        cmocka_unit_test(s_test_cluster_vote_nonleader),
        cmocka_unit_test(s_test_cluster_process_vote),
        cmocka_unit_test(s_test_cluster_process_vote_novote),
        cmocka_unit_test(s_test_cluster_running),
        cmocka_unit_test(s_test_cluster_not_running),
        cmocka_unit_test(s_test_cluster_running_on_peer),
        cmocka_unit_test(s_test_cluster_running_on_peer_newleader),
        cmocka_unit_test(s_test_cluster_running_on_peer_locally),
        cmocka_unit_test(s_test_cluster_not_running_on_peer)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
