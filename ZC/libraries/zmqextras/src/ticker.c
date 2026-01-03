/**
 * ticker.h     Ticker - generates ticks which can be combined with a
 *              timestamp in order to produce a unique ID.
 *
 *  Created on: 03-Jul-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "ticker.h"


/****
  Constants
 */

#define MAX_TICK        99      // maximum tick value
#define GRANULARITY     (24 * 60 * 60)
                                // maintain a separate tick value for
                                // different timestamps - required
                                // because the temporal ordering of
                                // timestamps is not guaranteed (e.g.
                                // TXNs in different lanes, EVTs, etc).
                                // Here we choose to cover a whole 24-
                                // hour period, since we may receive
                                // buffered tags up to 24 hours old.

/****
  Data structures
 */

// structure to hold a tick value and a timestamp (1-second precision)
struct _tick {
    int             value;      // the last tick value
    time_t          timestamp;  // the last timestamp
};

// the class definition
struct _ticker {
    struct _tick    ticks[GRANULARITY];
};


/****
  Implementation
 */

// constructor
ticker_t*
ticker_new(
    void
){
    // allocate space
    ticker_t* self = zmalloc(sizeof(ticker_t));
    assert(self);

    // return the new object
    return self;
}

// destructor
void
ticker_destroy(
    ticker_t** p_self
){
    ticker_t* self = *p_self;
    if (self) {
        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// get the next tick
int
ticker_tick(
    ticker_t* self,
    time_t timestamp
){
    // access the relevant tick
    struct _tick* tick = &self->ticks[timestamp % GRANULARITY];

    // if the timestamp is unchanged
    if (timestamp == tick->timestamp) {
        // make sure we're not hitting the maximum tick value
        if (tick->value < MAX_TICK) {
            // increment the tick value
            ++tick->value;
        }
        else {
            // warn - this will lead to a duplicate transaction ID
            zsys_warning("Maximum tick value reached; resetting to zero");
            tick->value = 0;
        }
    }
    else {
        // otherwise, store the new timestamp and reset the tick value
        tick->timestamp = timestamp;
        tick->value = 0;
    }

    // return the tick value
    return tick->value;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


// test the constructor
static void
s_test_ticker_new(
    void** state
){
    // unused parameter
    (void)state;

    // Test - create the test object
    ticker_t* self = ticker_new();

    // Result - the object is created
    assert_non_null(self);

    // Cleanup - destroy the object
    ticker_destroy(&self);
}

// test the destructor
static void
s_test_ticker_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the test object
    ticker_t* self = ticker_new();

    // Test - destroy the object
    ticker_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test the ticker_tick() method
static void
s_test_ticker_tick(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the test object and initialize timestamp
    ticker_t self = { ticks: { [1] = { timestamp: 0 } } };

    // Test - get the tick value for a new timestamp
    const time_t TIMESTAMP = 1;
    int rc = ticker_tick(&self, TIMESTAMP);

    // Result 1 - new timestamp is stored
    assert_int_equal(self.ticks[TIMESTAMP].timestamp, TIMESTAMP);

    // Result 2 - tick value is resetted
    assert_int_equal(rc, 0);
}

// test the ticker_tick() method for the same timestamp
static void
s_test_ticker_tick_unchanged(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the test object using test value and timestamp
    const int VALUE = 1;
    const time_t TIMESTAMP = 1;
    ticker_t self = { ticks: { [1] = { VALUE, TIMESTAMP } } };

    // Test - get the next tick value
    int rc = ticker_tick(&self, TIMESTAMP);

    // Result - tick value is incremented by 1
    assert_int_equal(rc, VALUE + 1);
}

// test the ticker_tick() method for the tick value exceeds the max value
static void
s_test_ticker_tick_max(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the test object using test max value and max value
    const time_t TIMESTAMP = 1;
    ticker_t self = { ticks: { [1] = { MAX_TICK, TIMESTAMP } } };

    // Test - get the next tick value
    int rc = ticker_tick(&self, TIMESTAMP);

    // Result - the tick value is resetted
    assert_int_equal(rc, 0);
}

// self-test function
int
ticker_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_ticker_new),
        cmocka_unit_test(s_test_ticker_destroy),
        cmocka_unit_test(s_test_ticker_tick),
        cmocka_unit_test(s_test_ticker_tick_max),
        cmocka_unit_test(s_test_ticker_tick_unchanged)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
