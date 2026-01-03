/**
 * txrn.c       Encapsulates transaction data.
 *
 *  Created on: 16-Apr-2017
 *      Author: procters
 */

#include "zcphase2.h"


/*

  Group: Public Methods
  ________________________

*/

 /*
   Constructor: trxn_new
     Constructs a new instance of the <trxn_t> class for an uncorrelated
     tag detection.

   Parameters:
     tagevt - A pointer to the tag detection event.
     tick - The tick value.

   Returns:
     A pointer to the newly created object.
 */
trxn_t*
trxn_new(
    tagevt_t* tagevt,
    int tick
){
    // allocate space
    trxn_t* self = zmalloc(sizeof(trxn_t));
    assert(self);

    // store the data
    self->id.timestamp = tagevt->evt.timestamp / 1000;
    self->id.tick = tick;
    self->lane = tagevt->evt.lane;
    self->sov = tagevt->evt.timestamp;
    self->tag = tagevt->tag;

    // return the new object
    return self;
}

/*
  Destructor: trxn_destroy
    Destroys a <trxn_t> object and nullifies the pointer to the object.

  Parameters:
    p_self - A pointer to the object pointer.
*/
void
trxn_destroy(
    trxn_t** p_self
){
    trxn_t* self = *p_self;
    if (self) {
        // free the storage
        free(self);
        *p_self = NULL;
    }
}

/*
  Method: trxn_dup
    Creates a copy of the specified <transaction: trxn_t>.

  Parameters:
    self - A pointer to the <transaction: trxn_t>.

  Returns:
    The copy of the transaction.
*/
trxn_t*
trxn_dup(
    trxn_t* self
){
    // allocate space
    trxn_t* copy = zmalloc(sizeof(trxn_t));
    assert(copy);

    // copy the data
    memcpy(copy, self, sizeof *copy);

    // return the copy
    return copy;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
 * Tests
 */

// test constructor
static void
s_test_trxn_new(
    void** state
){
    // unused parameter
    (void)state;

    // Test - create a trxn_t object
    const time_t TIMESTAMP = time(NULL);
    const msec_t TIMESTAMP_MSEC = TIMESTAMP * 1000;
    const tagid_t ID = 0x0100DB0012345678;
    const int TICK = 1;
    tagevt_t event = {
        .evt = { .lane = LANE_01, .timestamp = TIMESTAMP_MSEC },
        .tag = { .id = ID, .flushType = FLUSH_EOV }
    };
    trxn_t* self = trxn_new(&event, TICK);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_int_equal(self->id.timestamp, TIMESTAMP);
    assert_int_equal(self->id.tick, TICK);
    assert_int_equal(self->lane, LANE_01);
    assert_int_equal(self->sov, TIMESTAMP_MSEC);
    assert_int_equal(self->tag.id, ID);
    assert_int_equal(self->tag.flushType, FLUSH_EOV);

    // Cleanup - destroy the object
    trxn_destroy(&self);
}

// test destructor
static void
s_test_trxn_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Test - destroy the test object
    trxn_t* self = malloc(sizeof(trxn_t));
    trxn_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test trxn_dup()
static void
s_test_trxn_dup(
    void** state
){
    // unused parameter
    (void)state;

    // Test - create a copy of the test object
    const msec_t TIMESTAMP = zclock_time();
    trxn_t original = { .lane = LANE_01, .sov = TIMESTAMP };
    trxn_t* copy = trxn_dup(&original);

    // Result - the copy transaction matches the original
    assert_int_equal(copy->lane, LANE_01);
    assert_int_equal(copy->sov, TIMESTAMP);

    // Cleanup - destroy the copy
    trxn_destroy(&copy);
}

// self-test function
int
trxn_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_trxn_new),
        cmocka_unit_test(s_test_trxn_destroy),
        cmocka_unit_test(s_test_trxn_dup),
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
