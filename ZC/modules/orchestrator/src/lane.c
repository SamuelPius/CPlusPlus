/**
 * lane.c       A lane in which vehicle, tag, and image events are
 *              correlated.
 *
 *  Created on: 22-Jun-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "params.h"
#include "lane.h"
#include "trxn.h"


/*
  Structure: struct _pending
    Encapsulates the handle to a <transaction: trxn_t> in the pending
    transactions list and a pointer to the <lane: lane_t> in which the
    transaction occurred.
*/
struct _pending {
    void*           handle;
    lane_t*         self;
};

/*
  Class: lane_t
    Processes vehicle and tag detection events in a lane in order to
    compile a set of data related to a <transaction: trxn_t>.

    The class maintains a record of the current transaction, updating it
    in response to each event. At end-of-vehicle, the current transaction
    is transferred to a list of <pending: struct _pending> transactions,
    so that tag detection events can still be correlated with transactions
    which have ended.
*/
struct _lane {
    orchestrator_t* orchestrator;   // the orchestrator
    params_t*       params;         // the parameters
    zsock_t*        pipe;           // the pipe to the application
    lane_id_t       id;             // the lane ID
    trxn_t          trxn;           // the current transaction
    zlistx_t*       pending;        // pending transactions
    msec_t          preSovTrigger;  // last pre-SOV trigger time
};


/*

  Group: Private Functions
  ________________________

 */

/*
  Function: s_send
    Sends a <pending: struct _pending> <transaction: trxn_t> via the
    <orchestrator: orchestrator_t> and deletes the transaction from the
    pending transactions list.

  Parameters:
    reactor - The reactor for the module.
    timer_id - The timer ID (unused).
    arg - A pointer to the <struct _pending> object.

  Returns:
    Zero always.
*/
static int
s_send(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)timer_id;

    // send the transaction
    struct _pending* pending = arg;
    lane_t* self = pending->self;
    void* handle = pending->handle;
    trxn_t* trxn = zlistx_handle_item(handle);
    orchestrator_send(self->orchestrator, trxn, reactor);

    // delete the pending transaction
    zlistx_delete(self->pending, handle);

    // free the argument
    free(arg);

    // return successfully
    return 0;
}

/*
  Function: s_speed
    Computes vehicle speed.

  Parameters:
    duration - The time taken by the vehicle to travel between two
               points, in milliseconds.
    distance - The distance between the two points, in centimetres.

  Returns:
    The computed vehicle speed, in kilometres per hour.
*/
static int
s_speed(
    msec_t duration,
    int distance
){
    return duration? (distance * 60 * 60) / duration / 100: 0;
}

/*
  Function: s_trxnid_equals
    Compares two transaction IDs.

  Parameters:
    lhs - The first <transaction ID: trxnid_t>.
    rhs - The second <transaction ID: trxnid_t>.

  Returns:
    True if the transaction IDs are identical.
*/
static bool
s_trxnid_equals(
    trxnid_t* lhs,
    trxnid_t* rhs
){
    return lhs->timestamp == rhs->timestamp && lhs->tick == rhs->tick;
}

/*
  Function: s_find_trxn
    If the specified <transaction ID: trxnid_t> matches the current
    <transaction: trxn_t>, then a pointer to the current transaction is
    returned; otherwise the pending transactions list is searched for
    a transaction with the specified ID.

  Parameters:
    self - A pointer to the <lane_t> object.
    id - A pointer to the transaction ID.

  Returns:
    A pointer to the matching transaction, or the null pointer if no
    matching transaction is found.
*/
static trxn_t*
s_find_trxn(
    lane_t* self,
    trxnid_t* id
){
    // first, check if we want the current transaction in the lane
    if (s_trxnid_equals(&self->trxn.id, id))
        return &self->trxn;

    // search through the list of pending transactions
    trxn_t* trxn = zlistx_first(self->pending);
    while (trxn && !s_trxnid_equals(&trxn->id, id))
        trxn = zlistx_next(self->pending);

    // return the matching transaction, if any
    return trxn;
}


/*

  Group: Public Methods
  ________________________

*/

/*
   Constructor: lane_new
     Constructs a new instance of the <lane_t> class.

   Parameters:
     id - The lane ID.
     orchestrator - A pointer to the parent <orchestrator: orchestrator_t>.
     params - A pointer to the module's <parameters: params_t>.
     pipe - The pipe to the application.

   Returns:
     A pointer to the newly created object.
*/
lane_t*
lane_new(
    lane_id_t id,
    orchestrator_t* orchestrator,
    params_t* params,
    zsock_t* pipe
){
    // allocate storage
    lane_t* self = zmalloc(sizeof(lane_t));
    assert(self);

    // store the lane ID, orchestrator, parameters, and pipe
    self->id = id;
    self->orchestrator = orchestrator;
    self->params = params;
    self->pipe = pipe;

    // create a container for the pending transactions
    self->pending = zlistx_new();
    zlistx_set_duplicator(self->pending, (czmq_duplicator*)trxn_dup);
    zlistx_set_destructor(self->pending, (czmq_destructor*)trxn_destroy);

    // return the new object
    return self;
}

/*
  Destructor: lane_destroy
    Destroys a <lane_t> object and nullifies the pointer to the object.

  Parameters:
    p_self - A pointer to the object pointer.
*/
void
lane_destroy(
    lane_t** p_self
){
    lane_t* self = *p_self;
    if (self) {
        // destroy the pending transactions
        zlistx_destroy(&self->pending);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

/*
  Method: lane_sov
    Processes a start-of-vehicle event, initialising the current
    <transaction: trxn_t> based on the start-of-vehicle data.

    If front image capture on start-of-vehicle is configured, the
    relevant front images are <captured: cameras_t.cameras_capture>, and
    the capture data is <stored: cameras_t.cameras_populate> in the
    current <transaction: trxn_t>.

    If front image capture on pre-SOV is configured, capture data for the
    most suitable pre-SOV images is <stored: cameras_t.cameras_populate>
    in the current <transaction: trxn_t>.

    If speed computation based on pre-SOV to start-of-vehicle time is
    configured, the vehicle speed is computed and stored in the current
    <transaction: trxn_t>.

  Parameters:
    self - A pointer to the <lane_t> object.
    timestamp - The start-of-vehicle timestamp.
    id - A pointer to the <transaction ID: trxnid_t> for the current
         <transaction: trxn_t>.
    cameras - A pointer to the <cameras_t> object.

  Returns:
    A copy of the partial transaction.
*/
trxn_t
lane_sov(
    lane_t* self,
    msec_t timestamp,
    trxnid_t* id,
    cameras_t* cameras
){
    // if there is a current transaction in the lane
    if (self->trxn.sov) {
        // warn, and clear the transaction
        zsys_warning("[Lane%02d]: Incomplete transaction", self->id);
        memset(&self->trxn, 0, sizeof self->trxn);
    }

    // store the lane ID, SOV timestamp, and transaction ID
    zsys_info("[Lane%02d]: Start of vehicle at %lld", self->id, timestamp);
    self->trxn.lane = self->id;
    self->trxn.sov = timestamp;
    self->trxn.id = *id;

    // store the last pre-SOV time for speed computation, in case it's
    // required, and reset the stored pre-SOV time for the next trip
    msec_t last_pre_sov = self->preSovTrigger;
    self->preSovTrigger = 0;

    // find the device ID for the first camera
    lane_id_t lane = self->id;
    bool straddle = LANE_IS_STRADDLE(lane);
    device_id_t camera = CAMERA_FRONT(straddle? LANE_PREV_TRAVEL(lane): lane);

    // switch on front capture mode
    front_capture_mode_t mode = params_front_capture_mode(self->params);
    switch (mode) {
        // if capturing on SOV
        case FRONT_CAPTURE_ON_SOV:
            // capture the first front image
            if (cameras_capture(cameras, camera, timestamp) == 0) {
                // capture succeeded - store it immediately
                cameras_populate(cameras, self->trxn.frontCapturesA,
                      camera, 0, 0);
            }

            // if this is a straddle
            if (straddle) {
                // capture the second front image
                camera = CAMERA_FRONT(LANE_NEXT_TRAVEL(lane));
                if (cameras_capture(cameras, camera, timestamp) == 0) {
                    // capture succeeded - store it immediately
                    cameras_populate(cameras, self->trxn.frontCapturesB,
                          camera, 0, 0);
                }
            }
            break;

        // else if capturing on pre-SOV triggers
        case FRONT_CAPTURE_PRE_SOV_FINAL:
        case FRONT_CAPTURE_PRE_SOV_ALL: {
            // compute the minimum capture time
            msec_t max_offset = params_max_pre_sov_time(self->params);
            msec_t min = max_offset? timestamp - max_offset: 0;

            // compute the maximum capture time
            msec_t min_offset = params_min_pre_sov_time(self->params);
            msec_t max = min_offset? timestamp - min_offset: 0;

            // populate the lane A captures from the pre-SOV images
            cameras_populate(cameras, self->trxn.frontCapturesA,
                  camera, min, max);

            // update the last pre-SOV time from the first correlated image
            last_pre_sov = self->trxn.frontCapturesA[0].timestamp;

            // if this is a straddle
            if (straddle) {
                // populate the lane B captures from the pre-SOV images
                camera = CAMERA_FRONT(LANE_NEXT_TRAVEL(lane));
                cameras_populate(cameras, self->trxn.frontCapturesB,
                      camera, min, max);

                // if we didn't get a pre-SOV time from the first lane
                if (!last_pre_sov) {
                    // use this one
                    last_pre_sov = self->trxn.frontCapturesB[0].timestamp;
                }
            }

            // if we only want the final pre-SOV front image capture
            if (mode == FRONT_CAPTURE_PRE_SOV_FINAL) {
                // remove the rest of the captures
                for (int i = 1; i < MAX_FRONT_CAPTURES; ++i) {
                    self->trxn.frontCapturesA[i].timestamp = 0;
                    self->trxn.frontCapturesB[i].timestamp = 0;
                }
            }

            break;
        }

        // else
        default:
            // nothing to do
            break;
    }

    // if speed mode is pre-SOV to SOV and we have a pre-SOV time
    if (params_speed_mode(self->params) == SPEED_PRE_SOV_TO_SOV &&
          last_pre_sov) {
        // compute the speed from the pre-SOV to SOV distance
        int distance = params_pre_sov_distance(self->params);
        self->trxn.speed = s_speed(timestamp - last_pre_sov, distance);
        zsys_info("[Lane%02d]: Speed %dkm/h", lane, self->trxn.speed);
    }

    // return a copy of the partial transaction
    return self->trxn;
}

/*
  Method: lane_eov
    Processes an end-of-vehicle event, updating the current <transaction:
    trxn_t> based on the end-of-vehicle data.

    If rear image capture on end-of-vehicle is configured, the
    relevant rear images are <captured: cameras_t.cameras_capture> and
    the capture data is <stored: cameras_t.cameras_populate> in the
    current <transaction: trxn_t>.

    The current transaction is stored in the pending transactions list
    and scheduled to be sent after a delay defined by the <correlation
    timeout: params_t.params_correlation_timeout> parameter. The current
    transaction is then reset in preparation for the next transaction.

  Parameters:
    self - A pointer to the <lane_t> object.
    timestamp - The end-of-vehicle timestamp.
    dims - A pointer to the <vehicle dimensions: dims_t>.
    cameras - A pointer to the <cameras_t> object.
    reactor - The reactor for the module.

  Returns:
    A copy of the transaction.
*/
trxn_t
lane_eov(
    lane_t* self,
    msec_t timestamp,
    dims_t* dims,
    cameras_t* cameras,
    zloop_t* reactor
){
    // if we have vehicle speed
    if (self->trxn.speed) {
        // compute vehicle length
        int cm_per_sec = (self->trxn.speed * 1000 * 100) / 3600;
        int msec = timestamp - self->trxn.sov;
        self->trxn.length = (cm_per_sec * msec) / 1000;
    }

    // store the EOV timestamp and vehicle dimensions
    self->trxn.eov = timestamp;
    self->trxn.dims = *dims;
    zsys_info("[Lane%02d]: End of vehicle at %lld, length %dcm, "
          "width %d, height %d, type %d", self->id, timestamp,
          self->trxn.length, dims->width, dims->height, dims->type);

    // if we are capturing rear images at EOV
    rear_capture_mode_t mode = params_rear_capture_mode(self->params);
    if (mode == REAR_CAPTURE_ON_EOV) {
        // capture the first rear image
        lane_id_t lane = self->id;
        bool straddle = LANE_IS_STRADDLE(lane);
        device_id_t camera = CAMERA_REAR(straddle?
              LANE_PREV_TRAVEL(lane): lane);
        if (cameras_capture(cameras, camera, timestamp) == 0) {
            // capture succeeded - store it immediately
            cameras_populate(cameras, &self->trxn.rearCaptureA, camera, 0, 0);
        }

        // if this is a straddle
        if (straddle) {
            // capture the second rear image
            camera = CAMERA_REAR(LANE_NEXT_TRAVEL(lane));
            if (cameras_capture(cameras, camera, timestamp) == 0) {
                // capture succeeded - store it immediately
                cameras_populate(cameras, &self->trxn.rearCaptureB,
                      camera, 0, 0);
            }
        }
    }

    // else if the rear capture mode is self-trigger
    else if (mode == REAR_CAPTURE_SELF_TRIGGER) {
        // populate the first rear capture with the trip timestamp
        self->trxn.rearCaptureA.lane = self->id;
        self->trxn.rearCaptureA.timestamp = timestamp;
    }

    // create a structure to hold pending operations
    struct _pending* pending = zmalloc(sizeof(struct _pending));
    assert(pending);
    pending->self = self;

    // store the current transaction and add a copy to the pending list
    trxn_t trxn = self->trxn;
    pending->handle = zlistx_add_end(self->pending, &trxn);

    // reset the current transaction
    memset(&self->trxn, 0, sizeof self->trxn);

    // create a ticket to process the pending transaction
    zloop_ticket(reactor, s_send, pending);

    // return a copy of the transaction
    return trxn;
}

/*
  Method: lane_pre_sov_trigger
    Processes a pre-SOV trigger event.

    If front image capture on pre-SOV is configured, the relevant
    front images are <captured: cameras_t.cameras_capture>.

  Parameters:
    self - A pointer to the <lane_t> object.
    timestamp - The pre-SOV trigger timestamp.
    cameras - A pointer to the <cameras_t> object.
*/
void
lane_pre_sov_trigger(
    lane_t* self,
    msec_t timestamp,
    cameras_t* cameras
){
    // check if we are capturing front images at pre-SOV
    front_capture_mode_t mode = params_front_capture_mode(self->params);
    bool capture = mode == FRONT_CAPTURE_PRE_SOV_FINAL ||
          mode == FRONT_CAPTURE_PRE_SOV_ALL;

    // if pre-SOV not used for front camera or speed
    if (!capture && params_speed_mode(self->params) != SPEED_PRE_SOV_TO_SOV) {
        // nothing to do
        return;
    }

    // store pre-SOV trigger time
    zsys_info("[Lane%02d]: Pre-SOV trigger at %lld", self->id, timestamp);
    self->preSovTrigger = timestamp;

    // if we are capturing front images
    if (capture) {
        // capture the first front image
        lane_id_t lane = self->id;
        bool straddle = LANE_IS_STRADDLE(lane);
        lane_id_t cam_lane = straddle? LANE_PREV_TRAVEL(lane): lane;
        cameras_capture(cameras, CAMERA_FRONT(cam_lane), timestamp);

        // if this is a straddle
        if (straddle) {
            // capture the second front image
            cam_lane = LANE_NEXT_TRAVEL(lane);
            cameras_capture(cameras, CAMERA_FRONT(cam_lane), timestamp);
        }
    }
}

/*
  Method: lane_intra_trip_trigger
    Processes an intra-trip trigger event.

    If speed computation based on start-of-vehicle to intra-trip time is
    configured, the vehicle speed is computed and stored in the current
    <transaction: trxn_t>.

  Parameters:
    self - A pointer to the object.
    timestamp - The intra-trip trigger timestamp.
*/
void
lane_intra_trip_trigger(
    lane_t* self,
    msec_t timestamp
){
    // if speed mode is SOV to intra-trip
    if (params_speed_mode(self->params) == SPEED_SOV_TO_INTRA_TRIP) {
        // if we have a current transaction
        msec_t start = self->trxn.sov;
        if (start) {
            // compute the speed from the SOV to intra-trip distance
            int distance = params_intra_trip_distance(self->params);
            self->trxn.speed = s_speed(timestamp - start, distance);
            zsys_info("[Lane%02d]: Speed %dkm/h at %lld",
                  self->id, self->trxn.speed, timestamp);
        }
    }
}

/*
  Method: lane_tag
    Processes a tag correlation event.

    Searches for the <transaction: trxn_t> with the specified <ID:
    trxnid_t> and updates it with the specified <tag ID: tagid_t>.

  Parameters:
    self - A pointer to the <lane_t> object.
    id - A pointer to the <transaction ID: trxnid_t>.
    tag - A pointer to the <tag ID: tagid_t>.
*/
void
lane_tag(
    lane_t* self,
    trxnid_t* id,
    tagid_t* tag
){
    // find the transaction
    trxn_t* trxn = s_find_trxn(self, id);
    if (trxn) {
        // store the tag ID in the transaction
        zsys_info("[Lane%02d]: Tag <%016llX> at %lld", self->id, *tag,
              trxn->sov);
        trxn->tag.id = *tag;
    }
    else
        zsys_warning("[Lane%02d]: Received correlated tag with no "
              "matching transaction", self->id);
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"

// declare constants
trxnid_t TRXN_ID = { .timestamp = 1, .tick = 1 };


/****
  Helpers
 */

// helper function to test population of front image data
static void
s_test_frontcaptures_populate(
    void
){
    // Setup - create the test object, front image data will be populated
    lane_t self = { .trxn = { .sov = 0 }, .id = LANE_12 };
    laneevt_t imgA = { .lane = LANE_01, .timestamp = zclock_time() };
    laneevt_t imgB = { .lane = LANE_02, .timestamp = zclock_time() };
    will_return(__wrap_cameras_populate, &imgA);
    will_return(__wrap_cameras_populate, &imgB);
    will_return(__wrap_params_speed_mode, SPEED_NONE);

    // Test - process a start-of-vehicle event
    lane_sov(&self, zclock_time(), &TRXN_ID, NULL);

    // Result - front image data is stored
    assert_int_equal(self.trxn.frontCapturesA[0].lane, imgA.lane);
    assert_int_equal(self.trxn.frontCapturesA[0].timestamp, imgA.timestamp);
    assert_int_equal(self.trxn.frontCapturesB[0].lane, imgB.lane);
    assert_int_equal(self.trxn.frontCapturesB[0].timestamp, imgB.timestamp);
}

// setup for end-of-vehicle
trxn_t*
s_setup_eov(
    void
){
    // the transaction will be duplicated
    trxn_t* TRXN = g_fakeptr();
    will_return(__wrap_trxn_dup, TRXN);

    // a ticket will be created to process the pending transaction
    expect_value(__wrap_zloop_ticket, trxn, TRXN);

    // and the duplicated transaction will eventually be destroyed
    expect_value(__wrap_trxn_destroy, *p_self, TRXN);

    // return the duplicated transaction
    return TRXN;
}


/****
 * Wrapper functions
 */

 // wrap the orchestrator_send() function
void
__wrap_orchestrator_send(
    orchestrator_t* self,
    trxn_t* trxn,
    zloop_t* reactor
){
    // unchecked parameters
    (void)self;
    (void)reactor;

    // check expected parameters
    check_expected(trxn);
}

// wrap the trxn_destroy() function
void
__wrap_trxn_destroy(
    trxn_t** p_self
){
    // check expected parameters
    check_expected(*p_self);
}

// wrap the trxn_dup() function
trxn_t*
__wrap_trxn_dup(
    trxn_t* self
){
    // unchecked parameters
    (void)self;

    // return mock result
    return mock_type(trxn_t*);
}

// wrap the params_front_capture_mode() function
front_capture_mode_t
__wrap_params_front_capture_mode(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return the mocked result
    return mock_type(front_capture_mode_t);
}

// wrap the params_rear_capture_mode() function
rear_capture_mode_t
__wrap_params_rear_capture_mode(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return the mocked result
    return mock_type(rear_capture_mode_t);
}

// wrap the params_max_pre_sov_time() function
msec_t
__wrap_params_max_pre_sov_time(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return a value
    return 1;
}

// wrap the params_min_pre_sov_time() function
msec_t
__wrap_params_min_pre_sov_time(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return a value
    return 1;
}

// wrap the params_correlation_timeout() function
msec_t
__wrap_params_correlation_timeout(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return fake correlation timeout
    const msec_t TIMEOUT = 1;
    return TIMEOUT;
}

// wrap the params_speed_mode() function
speed_mode_t
__wrap_params_speed_mode(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return the mock result
    return mock_type(speed_mode_t);
}

// wrap the params_pre_sov_distance() function
int
__wrap_params_pre_sov_distance(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return the mock result
    return mock_type(int);
}

// wrap the params_intra_trip_distance() function
int
__wrap_params_intra_trip_distance(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return the mock result
    return mock_type(int);
}

// wrap the cameras_capture() function
int
__wrap_cameras_capture(
    cameras_t* self,
    device_id_t camera,
    msec_t timestamp
){
    // unchecked parameters
    (void)self;
    (void)timestamp;

    // check expected parameters
    check_expected(camera);

    // return successfully
    return 0;
}

// wrap the cameras_populate() function
void
__wrap_cameras_populate(
    cameras_t* self,
    laneevt_t* dst,
    device_id_t camera,
    msec_t min,
    msec_t max
){
    // unchecked parameters
    (void)self;
    (void)camera;
    (void)min;
    (void)max;

    // store the mocked capture
    *dst = *(mock_type(laneevt_t*));
}

// wrap the zloop_set_ticket_delay() function
void
__wrap_zloop_set_ticket_delay(
    zloop_t* self,
    size_t ticket_delay
){
    // unchecked parameters
    (void)self;
    (void)ticket_delay;
}

// wrap the zloop_ticket() function
void*
__wrap_zloop_ticket(
    zloop_t* self,
    zloop_timer_fn handler,
    void* arg
){
    // unchecked parameters
    (void)self;
    (void)handler;

    // check the pending transaction
    struct _pending* pending = arg;
    trxn_t* trxn = zlistx_handle_item(pending->handle);
    check_expected(trxn);

    // free the pending transaction created in lane_eov()
    free(arg);

    // return nothing
    return NULL;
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

 // test s_send()
static void
s_test_s_send(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create a test object with a pending transaction...
    lane_t self = { .pending = zlistx_new() };
    trxn_t* TRXN = g_fakeptr();
    struct _pending* pending = malloc(sizeof(struct _pending));
    pending->self = &self;
    pending->handle = zlistx_add_start(self.pending, TRXN);

    // ... followed by sending the transaction
    expect_value(__wrap_orchestrator_send, trxn, TRXN);

    // Test - send the pending transaction
    int rc = s_send(NULL, 0, pending);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - the pending transaction list is empty
    assert_int_equal(zlistx_size(self.pending), 0);

    // Cleanup - free the pending transaction list
    zlistx_destroy(&self.pending);
}

// test s_speed()
static void
s_test_s_speed(
    void** state
){
    // unused parameter
    (void)state;

    // Test - compute the vehicle speed for 20m in 1sec
    int speed = s_speed(1000, 2000);

    // Result -  the resultant speed is 72km/h
    assert_int_equal(speed, 72);
}

// test s_trxnid_equals()
static void
s_test_s_trxnid_equals(
    void** state
){
    // unused parameter
    (void)state;

    // Test - compare two transactions
    bool rc = s_trxnid_equals(&TRXN_ID, &TRXN_ID);

    // Result - returns true
    assert_true(rc);
}

// test s_find_trxn()
static void
s_test_s_find_trxn(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create a test object with a pending transaction
    lane_t self = { .trxn = { }, .pending = zlistx_new() };
    trxn_t trxn = { .id = TRXN_ID };
    zlistx_add_start(self.pending, &trxn);

    // Test - find a pending transaction
    trxn_t* ret_trxn = s_find_trxn(&self, &TRXN_ID);

    // Result - returns the matching transaction
    assert_true(s_trxnid_equals(&ret_trxn->id, &TRXN_ID));

    // Cleanup - free the pending transaction list
    zlistx_destroy(&self.pending);
}

// test s_find_trxn() when the current transaction in the lane is found
static void
s_test_s_find_trxn_current(
    void** state
){
    // unused parameter
    (void)state;

    // Test - find a transaction that is same as the current transaction
    lane_t self = { .trxn = { .id = TRXN_ID } };
    trxn_t* trxn = s_find_trxn(&self, &TRXN_ID);

    // Result - resultant matches the current transaction
    assert_true(s_trxnid_equals(&trxn->id, &TRXN_ID));
}

// test s_find_trxn() when iterated through the pending transaction list
static void
s_test_s_find_trxn_next(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create a test object with two pending transactions
    lane_t self = { .trxn = { }, .pending = zlistx_new() };
    trxn_t trxn1 = { };
    trxn_t trxn2 = { .id = TRXN_ID };
    zlistx_add_start(self.pending, &trxn1);
    zlistx_add_end(self.pending, &trxn2);

    // Test - find a pending transaction
    trxn_t* trxn = s_find_trxn(&self, &TRXN_ID);

    // Result - returns the matching transaction
    assert_true(s_trxnid_equals(&trxn->id, &TRXN_ID));

    // Cleanup - free the pending transaction list
    zlistx_destroy(&self.pending);
}

// test the constructor
static void
s_test_lane_new(
    void** state
){
    // unused parameter
    (void)state;

    // Test - create a lane_t object
    orchestrator_t* ORCHESTRATOR = g_fakeptr();
    params_t* PARAMS = g_fakeptr();
    zsock_t* PIPE = g_fakeptr();
    lane_t* self = lane_new(LANE_LS, ORCHESTRATOR, PARAMS, PIPE);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_int_equal(self->id, LANE_LS);
    assert_ptr_equal(self->orchestrator, ORCHESTRATOR);
    assert_ptr_equal(self->params, PARAMS);
    assert_ptr_equal(self->pipe, PIPE);
    assert_non_null(self->pending);
    assert_int_equal(zlistx_size(self->pending), 0);

    // Result 3 - duplicator is set to pending list
    trxn_t* ORIGINAL = g_fakeptr();
    trxn_t* COPY = ORIGINAL;
    will_return(__wrap_trxn_dup, COPY);
    void* handle = zlistx_add_end(self->pending, ORIGINAL);
    assert_ptr_equal(zlistx_first(self->pending), COPY);

    // Result 4 - destructor is set to pending list
    expect_value(__wrap_trxn_destroy, *p_self, COPY);
    zlistx_delete(self->pending, handle);

    // Cleanup - destroy the object
    lane_destroy(&self);
}

// test the destructor
static void
s_test_lane_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Test - destroy the test object
    lane_t* self = lane_new(0, NULL, NULL, NULL);
    lane_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test the lane_sov() method
static void
s_test_lane_sov(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the test object, no front capture or speed calc
    lane_t self = { .trxn = { .sov = 0 }, .id = LANE_12, .preSovTrigger = 1 };
    will_return(__wrap_params_front_capture_mode, FRONT_CAPTURE_NONE);
    will_return(__wrap_params_speed_mode, SPEED_NONE);

    // Test - process a start-of-vehicle event
    const msec_t TIMESTAMP = zclock_time();
    lane_sov(&self, TIMESTAMP, &TRXN_ID, NULL);

    // Result 1 - the transaction elements are stored
    assert_int_equal(self.trxn.lane, LANE_12);
    assert_int_equal(self.trxn.sov, TIMESTAMP);
    assert_true(s_trxnid_equals(&self.trxn.id, &TRXN_ID));

    // Result 2 - the pre-SOV trigger time is reset
    assert_int_equal(self.preSovTrigger, 0);
}

// test the lane_sov() method for front image capture on SOV
static void
s_test_lane_sov_sovcapture(
    void** state
){
    // unused parameter
    (void)state;

    // we expect images to be captured and the image data to be stored
    will_return(__wrap_params_front_capture_mode, FRONT_CAPTURE_ON_SOV);
    expect_value(__wrap_cameras_capture, camera, CAMERA_FRONT(LANE_01));
    expect_value(__wrap_cameras_capture, camera, CAMERA_FRONT(LANE_02));
    s_test_frontcaptures_populate();
}

// test the lane_sov() method for front image capture on pre-SOV
static void
s_test_lane_sov_presovcapture(
    void** state
){
    // unused parameter
    (void)state;

    // we expect the image data to be stored
    will_return(__wrap_params_front_capture_mode,
        FRONT_CAPTURE_PRE_SOV_FINAL);
    s_test_frontcaptures_populate();
}

// test the lane_sov() method for pre-SOV to SOV speed computation
static void
s_test_lane_sov_speed(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - configure pre-SOV to SOV speed mode, 200cm pre-SOV distance
    will_return(__wrap_params_speed_mode, SPEED_PRE_SOV_TO_SOV);
    will_return(__wrap_params_pre_sov_distance, 200);
    will_return(__wrap_params_front_capture_mode, FRONT_CAPTURE_NONE);

    // Test - process a start-of-vehicle event 100ms after pre-SOV
    const msec_t TIMESTAMP = zclock_time();
    lane_t self = {
        .trxn = { .sov = 0 },
        .id = LANE_12,
        .preSovTrigger = TIMESTAMP - 100
    };
    lane_sov(&self, TIMESTAMP, &TRXN_ID, NULL);

    // Result - 200cm in 100ms gives a vehicle speed of 72km/h
    assert_int_equal(self.trxn.speed, 72);
}

// test the lane_sov() method when we have a preexisting transaction
static void
s_test_lane_sov_trxn(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the test object with a preexisting transaction
    lane_t self = { .trxn = { .sov = 1 }, .id = LANE_12, .preSovTrigger = 1 };
    will_return(__wrap_params_front_capture_mode, FRONT_CAPTURE_NONE);
    will_return(__wrap_params_speed_mode, SPEED_NONE);

    // Test - process a start-of-vehicle event - we expect a warning
    expect_any(__wrap_zsys_warning, format);
    lane_sov(&self, 0, &TRXN_ID, NULL);
}

// test the lane_eov() method
static void
s_test_lane_eov(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the test object and setup for EOV, no rear capture
    lane_t* self = lane_new(LANE_12, NULL, NULL, NULL);
    const trxn_t* TRXN = s_setup_eov();
    will_return(__wrap_params_rear_capture_mode, REAR_CAPTURE_NONE);

    // Test - process the end-of-vehicle event
    const msec_t TIMESTAMP = zclock_time();
    const int WIDTH = 100;
    const int HEIGHT = 200;
    dims_t dims = { .width = WIDTH, .height = HEIGHT, .type = VEHICLE_GENERAL };
    trxn_t trxn = lane_eov(self, TIMESTAMP, &dims, NULL, NULL);

    // Result 1 - EOV timestamp and vehicle dimensions are stored
    assert_int_equal(trxn.eov, TIMESTAMP);
    assert_int_equal(trxn.dims.width, WIDTH);
    assert_int_equal(trxn.dims.height, HEIGHT);
    assert_int_equal(trxn.dims.type, VEHICLE_GENERAL);

    // Result 2 - copy of current transaction is stored into pending list
    assert_ptr_equal(zlistx_first(self->pending), TRXN);

    // Cleanup - destroy the object
    lane_destroy(&self);
}

// test the lane_eov() method for rear capture
static void
s_test_lane_eov_capture(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the test object and setup for EOV with rear capture
    lane_t* self = lane_new(LANE_12, NULL, NULL, NULL);
    const msec_t TIMESTAMP = zclock_time();
    laneevt_t imgA = { .lane = LANE_01, .timestamp = zclock_time() };
    laneevt_t imgB = { .lane = LANE_02, .timestamp = zclock_time() };
    s_setup_eov();
    will_return(__wrap_params_rear_capture_mode, REAR_CAPTURE_ON_EOV);
    expect_value(__wrap_cameras_capture, camera, CAMERA_REAR(LANE_01));
    expect_value(__wrap_cameras_capture, camera, CAMERA_REAR(LANE_02));
    will_return(__wrap_cameras_populate, &imgA);
    will_return(__wrap_cameras_populate, &imgB);

    // Test - process the end-of-vehicle event
    dims_t dims = { 0 };
    trxn_t trxn = lane_eov(self, TIMESTAMP, &dims, NULL, NULL);

    // Result - rear image data is stored in the transaction
    assert_int_equal(trxn.rearCaptureA.lane, imgA.lane);
    assert_int_equal(trxn.rearCaptureA.timestamp, imgA.timestamp);
    assert_int_equal(trxn.rearCaptureB.lane, imgB.lane);
    assert_int_equal(trxn.rearCaptureB.timestamp, imgB.timestamp);

    // Cleanup - destroy the test object
    lane_destroy(&self);
}

// test the lane_eov() method for vehicle length computation
static void
s_test_lane_eov_length(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the test object and setup for EOV, no rear capture
    lane_t* self = lane_new(LANE_12, NULL, NULL, NULL);
    s_setup_eov();
    will_return(__wrap_params_rear_capture_mode, REAR_CAPTURE_NONE);

    // Test - process the end-of-vehicle event 200ms after SOV
    const msec_t TIMESTAMP = zclock_time();
    dims_t dims = { 0 };
    self->trxn.sov = TIMESTAMP - 200;
    self->trxn.speed = 72;
    trxn_t trxn = lane_eov(self, TIMESTAMP, &dims, NULL, NULL);

    // Result - 200ms at 72km/h gives a vehicle length of 400cm 
    assert_int_equal(trxn.length, 400);

    // Cleanup - destroy the object
    lane_destroy(&self);
}

// test the lane_pre_sov_trigger() method
static void
s_test_lane_pre_sov_trigger(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - front camera images will be captured
    will_return(__wrap_params_front_capture_mode, FRONT_CAPTURE_PRE_SOV_FINAL);
    expect_value(__wrap_cameras_capture, camera, CAMERA_FRONT(LANE_01));
    expect_value(__wrap_cameras_capture, camera, CAMERA_FRONT(LANE_02));

    // Test - process the pre-SOV trigger
    lane_t self = { .id = LANE_12 };
    const msec_t TIMESTAMP = zclock_time();
    lane_pre_sov_trigger(&self, TIMESTAMP, NULL);

    // Result - pre-SOV trigger time is stored
    assert_int_equal(self.preSovTrigger, TIMESTAMP);
}

// test lane_pre_sov_trigger() when pre-SOV trigger is not used
static void
s_test_lane_pre_sov_trigger_unused(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - front capture mode and speed mode are not selected
    will_return(__wrap_params_front_capture_mode, FRONT_CAPTURE_NONE);
    will_return(__wrap_params_speed_mode, SPEED_NONE);

    // Test - try to process a pre-SOV trigger event
    lane_t self;
    lane_pre_sov_trigger(&self, 0, NULL);
}

// test the lane_intra_trip_trigger() method
static void
s_test_lane_intra_trip_trigger(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - configure SOV to intra-trip speed mode, 100cm distance
    will_return(__wrap_params_speed_mode, SPEED_SOV_TO_INTRA_TRIP);
    will_return(__wrap_params_intra_trip_distance, 100);

    // Test - process an intra-trip trigger event 50ms after SOV
    lane_t self = { .id = LANE_12 };
    const msec_t TIMESTAMP = zclock_time();
    self.trxn.sov = TIMESTAMP - 50;
    lane_intra_trip_trigger(&self, TIMESTAMP);

    // Result - 100cm in 50ms gives a vehicle speed of 72km/h
    assert_int_equal(self.trxn.speed, 72);
}

// test the lane_tag() method
static void
s_test_lane_tag(
    void** state
){
    // unused parameter
    (void)state;

    // Test - process the tag correlation event
    lane_t self = { .trxn = { .id = TRXN_ID } };
    tagid_t TAG_ID = 0x0100DB0012345678;
    lane_tag(&self, &TRXN_ID, &TAG_ID);

    // Result - tag ID is stored in the transaction
    assert_int_equal(self.trxn.tag.id, TAG_ID);
}

// test the lane_tag() method with no matching transaction
static void
s_test_lane_tag_notransaction(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to process a tag correlation event - we expect a warning
    lane_t self = { .pending = zlistx_new() };
    expect_any(__wrap_zsys_warning, format);
    lane_tag(&self, &TRXN_ID, NULL);

    // Cleanup - free the pending transactions list
    zlistx_destroy(&self.pending);
}

// self-test function
int
lane_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_send),
        cmocka_unit_test(s_test_s_speed),
        cmocka_unit_test(s_test_s_trxnid_equals),
        cmocka_unit_test(s_test_s_find_trxn),
        cmocka_unit_test(s_test_s_find_trxn_current),
        cmocka_unit_test(s_test_s_find_trxn_next),
        cmocka_unit_test(s_test_lane_new),
        cmocka_unit_test(s_test_lane_destroy),
        cmocka_unit_test(s_test_lane_sov),
        cmocka_unit_test(s_test_lane_sov_sovcapture),
        cmocka_unit_test(s_test_lane_sov_presovcapture),
        cmocka_unit_test(s_test_lane_sov_speed),
        cmocka_unit_test(s_test_lane_sov_trxn),
        cmocka_unit_test(s_test_lane_eov),
        cmocka_unit_test(s_test_lane_eov_capture),
        cmocka_unit_test(s_test_lane_eov_length),
        cmocka_unit_test(s_test_lane_pre_sov_trigger),
        cmocka_unit_test(s_test_lane_pre_sov_trigger_unused),
        cmocka_unit_test(s_test_lane_intra_trip_trigger),
        cmocka_unit_test(s_test_lane_tag),
        cmocka_unit_test(s_test_lane_tag_notransaction)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
