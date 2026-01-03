/**
 * correlator.c         Correlator for vehicle, tag, and image events.
 *
 *  Created on: 22-Jun-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "cameras.h"
#include "correlator.h"
#include "orchestrator.h"
#include "lane.h"
#include "trxn.h"


/*
  Class: correlator_t
    Processes vehicle and tag detection events.

    The correlator is used by the <orchestrator_t> class and encapsulates
    a set of <lanes: lane_t>, along with front and rear <cameras: camera_t>.
    Processing of each event is delegated to the relevant <lane: lane_t>.
*/
struct _correlator {
    orchestrator_t* orchestrator;   // the orchestrator
    params_t*       params;         // the parameters
    zsock_t*        pipe;           // the pipe to the application
    lane_t*         lanes[100];     // the lanes
    cameras_t*      frontCams;      // the front license plate cameras
    cameras_t*      rearCams;       // the rear license plate cameras
};


/*

  Group: Private Functions
  ________________________

 */

/*
  Function: s_lane
    Finds the <lane: lane_t> for a specified lane ID. The <lane: lane_t>
    is created if it has not previously been accessed.

  Parameters:
    self - A pointer to the <correlator_t> object.
    id - The lane ID.

  Returns:
    A pointer to the <lane: lane_t>.
*/
static lane_t*
s_lane(
    correlator_t* self,
    lane_id_t id
){
    // make sure the lane exists
    lane_t** lane = &self->lanes[id];
    if (!*lane) {
        // create the lane
        *lane = lane_new(id, self->orchestrator, self->params, self->pipe);
    }

    // return the lane
    return *lane;
}


/*

  Group: Public Methods
  ________________________

 */

/*
  Constructor: correlator_new
    Constructs a new instance of the <correlator_t> class.
  
  Parameters:
    orchestrator - A pointer to the parent <orchestrator: orchestrator_t>.
    params - A pointer to the module's <parameters: params_t>.
    pipe - The pipe to the application.

  Returns:
    A pointer to the newly created object.
*/
correlator_t*
correlator_new(
    orchestrator_t* orchestrator,
    params_t* params,
    zsock_t* pipe
){
    // allocate storage
    correlator_t* self = zmalloc(sizeof(correlator_t));
    assert(self);

    // store the orchestrator, parameters, and pipe
    self->orchestrator = orchestrator;
    self->params = params;
    self->pipe = pipe;

    // if capturing front images on SOV, max front captures is 1
    int max_front_captures =
          params_front_capture_mode(params) == FRONT_CAPTURE_ON_SOV? 
          1: MAX_FRONT_CAPTURES;

    // create the license plate cameras
    self->frontCams = cameras_new(max_front_captures, params, pipe);
    self->rearCams = cameras_new(1, params, pipe);

    // return the new object
    return self;
}

/*
  Destructor: correlator_destroy
    Destroys a <correlator_t> object and nullifies the pointer to the
    object.

  Parameters:
    p_self - A pointer to the object pointer.
*/
void
correlator_destroy(
    correlator_t** p_self
){
    correlator_t* self = *p_self;
    if (self) {
        // pause to allow any pending sends to complete
        zclock_sleep(params_correlation_timeout(self->params));

        // destroy the lane data
        for (unsigned i = 0; i < sizeof self->lanes / sizeof(lane_t*); ++i)
            lane_destroy(&self->lanes[i]);

        // destroy the license plate cameras
        cameras_destroy(&self->frontCams);
        cameras_destroy(&self->rearCams);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

/*
  Method: correlator_sov
    Processes a start-of-vehicle event.

  Parameters:
    self - A pointer to the <correlator_t> object.
    evt - A pointer to the start-of-vehicle event.
    id - A pointer to the <transaction ID: trxnid_t>.

  Returns:
    A copy of the partial <transaction: trxn_t> generated as a result of
    the start-of-vehicle event.
*/
trxn_t
correlator_sov(
    correlator_t* self,
    laneevt_t* evt,
    trxnid_t* id
){
    // pass the start-of-vehicle to the appropriate lane
    return lane_sov(s_lane(self, evt->lane), evt->timestamp, id,
          self->frontCams);
}

/*
  Method: correlator_eov
    Processes an end-of-vehicle event.

  Parameters:
    self - A pointer to the <correlator_t> object.
    evt - A pointer to the end-of-vehicle event.
    dims - A pointer to the <vehicle dimensions: dims_t>.
    reactor - The reactor for the module.

  Returns:
    A copy of the <transaction: trxn_t> generated as a result of the
    end-of-vehicle event.
*/
trxn_t
correlator_eov(
    correlator_t* self,
    laneevt_t* evt,
    dims_t* dims,
    zloop_t* reactor
){
    // pass the end-of-vehicle to the appropriate lane
    return lane_eov(s_lane(self, evt->lane), evt->timestamp, dims,
          self->rearCams, reactor);
}

/*
  Method: correlator_pre_sov_trigger
    Processes a pre-SOV trigger event.

  Parameters:
    self - A pointer to the <correlator_t> object.
    evt - A pointer to the pre-SOV trigger event.
*/
void
correlator_pre_sov_trigger(
    correlator_t* self,
    laneevt_t* evt
){
    // pass the pre-SOV trigger to the appropriate lane
    lane_pre_sov_trigger(s_lane(self, evt->lane), evt->timestamp,
          self->frontCams);
}

/*
  Method: correlator_intra_trip_trigger
    Processes an intra-trip trigger event.

  Parameters:
    self - A pointer to the <correlator_t> object.
    evt - A pointer to the intra-trip trigger event.
*/
void
correlator_intra_trip_trigger(
    correlator_t* self,
    laneevt_t* evt
){
    // pass the intra-trip trigger to the appropriate lane
    lane_intra_trip_trigger(s_lane(self, evt->lane), evt->timestamp);
}

/*
  Method: correlator_tag
    Processes a tag correlation event.

  Parameters:
    self - A pointer to the <correlator_t> object.
    lane - The ID of the lane in which the tag was detected.
    id - A pointer to the <transaction ID: trxnid_t>.
    tag - A pointer to the <tag number: tagid_t>.
*/
void
correlator_tag(
    correlator_t* self,
    lane_id_t lane,
    trxnid_t* id,
    tagid_t* tag
){
    // pass the tag to the appropriate lane
    lane_tag(s_lane(self, lane), id, tag);
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
 * Wrapper functions
 */

// wrap the lane_new() function
lane_t*
__wrap_lane_new(
    lane_id_t id,
    orchestrator_t* orchestrator,
    params_t* params,
    zsock_t* pipe
){
    // unchecked parameters
    (void)orchestrator;
    (void)params;
    (void)pipe;

    // check expected parameters
    check_expected(id);

    // return the mock result
    return mock_type(lane_t*);
}

// wrap the lane_destroy() function
void
__wrap_lane_destroy(
    lane_t** p_self
){
    // nullify the pointer
    *p_self = NULL;
}

// wrap the lane_sov() function
trxn_t
__wrap_lane_sov(
    lane_t* self,
    msec_t timestamp,
    trxnid_t* id,
    cameras_t* cameras
){
    // unchecked parameters
    (void)timestamp;
    (void)id;
    (void)cameras;

    // check expected parameters
    check_expected(self);

    // return the mocked transaction
    trxn_t* trxn = mock_type(trxn_t*);
    return *trxn;
}

// wrap the lane_eov() function
trxn_t
__wrap_lane_eov(
    lane_t* self,
    msec_t timestamp,
    dims_t* dims,
    cameras_t* cameras,
    zloop_t* reactor
){
    // unchecked parameters
    (void)timestamp;
    (void)dims;
    (void)cameras;
    (void)reactor;

    // check expected parameters
    check_expected(self);

    // return the mocked transaction
    trxn_t* trxn = mock_type(trxn_t*);
    return *trxn;
}

// wrap the lane_pre_sov_trigger() function
void
__wrap_lane_pre_sov_trigger(
    lane_t* self,
    msec_t timestamp,
    cameras_t* cameras
){
    // unchecked parameters
    (void)timestamp;
    (void)cameras;

    // check expected parameters
    check_expected(self);
}

// wrap the lane_intra_trip_trigger() function
void
__wrap_lane_intra_trip_trigger(
    lane_t* self,
    msec_t timestamp
){
    // unchecked parameters
    (void)timestamp;

    // check expected parameters
    check_expected(self);
}

// wrap the lane_tag() function
void
__wrap_lane_tag(
    lane_t* self,
    trxnid_t* id,
    tagid_t* tag
){
    // unchecked parameters
    (void)id;
    (void)tag;

    // check expected parameters
    check_expected(self);
}

// wrap the zclock_sleep() function
void
__wrap_zclock_sleep(
    int msecs
){
    // unchecked parameters
    (void)msecs;
}

// wrap the cameras_new() function
cameras_t*
__wrap_cameras_new(
    int max_captures,
    params_t* params,
    zsock_t* pipe
){
    // unchecked parameters
    (void)params;
    (void)pipe;

    // check expected parameters
    check_expected(max_captures);

    // return the mock result
    return mock_type(cameras_t*);
}

// wrap the cameras_destroy() function
void
__wrap_cameras_destroy(
    cameras_t** p_self
){
    // nullify the pointer
    *p_self = NULL;
}

// wrap the params_front_capture_mode() function
front_capture_mode_t
__wrap_params_front_capture_mode(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return the mock result
    return mock_type(front_capture_mode_t);
}

// wrap the params_correlation_timeout() function
msec_t
__wrap_params_correlation_timeout(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return the mock result
    return mock_type(msec_t);
}


/****
 * Tests
 */

// test s_lane()
static void
s_test_s_lane(
    void** state
){
    // unused parameter
    (void)state;

    // Test - find an existing lane
    lane_t* LANE = g_fakeptr();
    correlator_t self = { .lanes[LANE_LS] = LANE };
    lane_t* rc = s_lane(&self, LANE_LS);

    // Result - the lane is found
    assert_ptr_equal(rc, LANE);
}

// test s_lane() when the lane is not initialised
static void
s_test_s_lane_empty(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create a lane
    lane_t* LANE = g_fakeptr();
    expect_value(__wrap_lane_new, id, LANE_LS);
    will_return(__wrap_lane_new, LANE);

    // Test - find the lane
    correlator_t self = { .lanes[LANE_LS] = NULL };
    lane_t* rc = s_lane(&self, LANE_LS);

    // Result - the lane is found
    assert_ptr_equal(rc, LANE);
}

// test constructor
static void
s_test_correlator_new(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the front license plate cameras...
    cameras_t* FRONTCAMS = g_fakeptr();
    will_return(__wrap_params_front_capture_mode, FRONT_CAPTURE_NONE);
    expect_value(__wrap_cameras_new, max_captures, MAX_FRONT_CAPTURES);
    will_return(__wrap_cameras_new, FRONTCAMS);

    // ... and the rear license plate cameras
    cameras_t* REARCAMS = g_fakeptr();
    expect_value(__wrap_cameras_new, max_captures, 1);
    will_return(__wrap_cameras_new, REARCAMS);

    // Test - create a correlator_t object
    orchestrator_t* ORCHESTRATOR = g_fakeptr();
    params_t* PARAMS = g_fakeptr();
    zsock_t* PIPE = g_fakeptr();
    correlator_t* self = correlator_new(ORCHESTRATOR, PARAMS, PIPE);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_int_equal(self->orchestrator, ORCHESTRATOR);
    assert_ptr_equal(self->params, PARAMS);
    assert_ptr_equal(self->pipe, PIPE);
    assert_ptr_equal(self->frontCams, FRONTCAMS);
    assert_ptr_equal(self->rearCams, REARCAMS);

    // Cleanup - destroy the object
    free(self);
}

// test destructor
static void
s_test_correlator_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - pause for correlation timeout period
    const int TIMEOUT = 1;
    will_return(__wrap_params_correlation_timeout, TIMEOUT);

    // Test - destroy the test object
    correlator_t* self = malloc(sizeof(correlator_t));
    correlator_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test correlator_sov()
static void
s_test_correlator_sov(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - fake the lane parameter...
    lane_t* LANE = g_fakeptr();
    expect_value(__wrap_lane_sov, self, LANE);

    // ... and the return value
    const time_t TIME = time(NULL);
    const tagid_t ID = 0x0100DB0012345678;
    const trxn_t TRXN = { .id = { .timestamp = TIME }, .tag = { .id = ID } };
    will_return(__wrap_lane_sov, &TRXN);

    // Test - process a start-of-vehicle event
    correlator_t self = { .lanes[LANE_LS] = LANE };
    laneevt_t sov = { .lane = LANE_LS };
    trxn_t trxn = correlator_sov(&self, &sov, NULL);

    // Result - transaction is returned with expected details
    assert_int_equal(trxn.id.timestamp, TIME);
    assert_int_equal(trxn.tag.id, ID);
}

// test correlator_eov()
static void
s_test_correlator_eov(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - handle the end-of-vehicle event
    lane_t* LANE = g_fakeptr();
    const time_t TIME = time(NULL);
    const tagid_t ID = 0x0100DB0012345678;
    trxn_t trxn = { .id = { .timestamp = TIME }, .tag = { .id = ID } };
    expect_value(__wrap_lane_eov, self, LANE);
    will_return(__wrap_lane_eov, &trxn);

    // Test - process the end-of-vehicle event
    correlator_t self = { .lanes[LANE_LS] = LANE };
    laneevt_t eov = { .lane = LANE_LS };
    trxn_t rc = correlator_eov(&self, &eov, NULL, NULL);

    // Result - transaction is returned - avoid direct checking of
    //          structures with variable sized components
    assert_int_equal(rc.id.timestamp, TIME);
    assert_ptr_equal(rc.tag.id, ID);
}

// test correlator_pre_sov_trigger()
static void
s_test_correlator_pre_sov_trigger(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - handle the pre-SOV trigger event
    lane_t* LANE = g_fakeptr();
    expect_value(__wrap_lane_pre_sov_trigger, self, LANE);

    // Test - process the pre-SOV trigger event
    correlator_t self = { .lanes[LANE_LS] = LANE };
    laneevt_t pre_sov = { .lane = LANE_LS };
    correlator_pre_sov_trigger(&self, &pre_sov);
}

// test correlator_intra_trip_trigger()
static void
s_test_correlator_intra_trip_trigger(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - handle the intra-trip trigger event
    lane_t* LANE = g_fakeptr();
    expect_value(__wrap_lane_intra_trip_trigger, self, LANE);

    // Test - process the intra-trip trigger event
    correlator_t self = { .lanes[LANE_LS] = LANE };
    laneevt_t intratrip = { .lane = LANE_LS };
    correlator_intra_trip_trigger(&self, &intratrip);
}

// test correlator_tag() method
static void
s_test_correlator_tag(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - handle a tag correlation event
    lane_t* LANE = g_fakeptr();
    expect_value(__wrap_lane_tag, self, LANE);

    // Test - process the tag correlation event
    correlator_t self = { .lanes[LANE_LS] = LANE };
    correlator_tag(&self, LANE_LS, NULL, NULL);
}

// self-test function
int
correlator_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_lane),
        cmocka_unit_test(s_test_s_lane_empty),
        cmocka_unit_test(s_test_correlator_new),
        cmocka_unit_test(s_test_correlator_destroy),
        cmocka_unit_test(s_test_correlator_sov),
        cmocka_unit_test(s_test_correlator_eov),
        cmocka_unit_test(s_test_correlator_pre_sov_trigger),
        cmocka_unit_test(s_test_correlator_intra_trip_trigger),
        cmocka_unit_test(s_test_correlator_tag)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
