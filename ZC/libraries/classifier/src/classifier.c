/**
 * classifier.c         Vehicle classifier.
 *
 *  Created on: 18-Oct-2016
 *      Author: procters
 */

#include "zcphase2.h"

#include "classifier.h"


/****
  Constants
 */

// log calculations, for debugging
// #define DBG_LOG_CALCULATIONS 1

#define CFG_MIN_HEIGHT                  "minVehicleHeight"
#define CFG_MIN_MEASUREMENT             "minMeasurement"
#define CFG_CONSECUTIVE_HEIGHTS         "consecutiveHeights"
#define CFG_HEIGHT_TOLERANCE            "heightTolerance"
#define CFG_MAX_MOTORCYCLE_WIDTH        "maxMotorcycleWidth"
#define CFG_MAX_MOTORCYCLE_HEIGHT       "maxMotorcycleHeight"
#define CFG_MIN_GAP_HEIGHT              "minGapHeight"
#define CFG_MAX_GAP_HEIGHT              "maxGapHeight"
#define CFG_GAP_HEIGHT_DELTA            "gapHeightDelta"
#define CFG_MIN_TRACTOR_CAB_HEIGHT      "minTractorCabHeight"
#define CFG_CONSECUTIVE_TRAILER_SCANS   "consecutiveTrailerScans"

#define DEFAULT_MIN_HEIGHT              30  // min veh height, cm
#define DEFAULT_MIN_MEASUREMENT         40  // min measurement to use
#define DEFAULT_CONSECUTIVE_HEIGHTS     3   // reqd consec. heights
#define DEFAULT_HEIGHT_TOLERANCE        60  // height tolerance, cm
#define DEFAULT_MAX_MOTORCYCLE_WIDTH    137 // max motorcycle width, cm
#define DEFAULT_MAX_MOTORCYCLE_HEIGHT   243 // max motorcycle height, cm
#define DEFAULT_MIN_GAP_HEIGHT          61  // min artic gap height, cm
#define DEFAULT_MAX_GAP_HEIGHT          183 // max artic gap height, cm
#define DEFAULT_GAP_HEIGHT_DELTA        61  // artic gap height delta, cm
#define DEFAULT_MIN_TRACTOR_CAB_HEIGHT  243 // min tractor cab height, cm
#define DEFAULT_CONSEC_TRAILER_SCANS    3   // consecutive trailer scans


/****
  Data structures
 */

// structure to hold details of a measurement
struct _measurement {
    double      maxDistance;                // distance to lane edge
    double      x;                          // horizontal distance
    double      y;                          // vertical distance
    bool        valid;                      // valid measurement?
};

// structure to hold classifier configuration
struct _classifier_cfg {
    int         minVehicleHeight;           // min vehicle height
    int         minMeasurement;             // min measurement to use
    int         consecutiveHeights;         // reqd consec. heights
    int         heightTolerance;            // max height difference
    int         maxMotorcycleWidth;         // max motorcycle width
    int         maxMotorcycleHeight;        // max motorcycle height
    int         minGapHeight;               // min gap height
    int         maxGapHeight;               // max gap height
    int         gapHeightDelta;             // gap height delta
    int         minTractorCabHeight;        // min tractor cab height
    int         consecutiveTrailerScans;    // consecutive trailer scans
};

// the class
struct _classifier {
    scancfg_t*              scancfg;            // scanner config
    struct _classifier_cfg  cfg;                // classifier config
    struct _measurement*    measurements;       // measurements
    bool                    active;             // classifier is active
    double*                 heights;            // used to find height
    double                  width;              // vehicle width
    double                  height;             // vehicle height
    bool                    possibleTrailer;    // possible trailer
    int                     gapScans;           // number of gap scans
    double                  gapHeight;          // current gap height
    int                     trailerScans;       // number of gap scans
#if DBG_LOG_CALCULATIONS
    FILE*                   dbg;                // handle for dbg file
#endif // DBG_LOG_CALCULATIONS
};

// structure to hold indices of first and last vehicle steps
struct _extent {
    int first;
    int last;
};

/****
  Helpers
 */

// comparison function for sorting a list of doubles
static int
s_cmp_double(
    const void* pa,
    const void* pb
){
    double a = *(double*)pa, b = *(double*)pb;
    return (a < b)? -1: (a > b);
}

// preprocess the distances and find the extent of the vehicle
struct _extent
s_preprocess(
    classifier_t* self,
    int* distances
){
    // initialise current and best extent
    const struct _extent none = { 0, 0 };
    struct _extent curr = none;
    struct _extent best = none;
    bool within_extent  = false;

#if DBG_LOG_CALCULATIONS
    // write separator for scan data to debug log file
    fprintf(self->dbg, "----\n");
    fprintf(self->dbg, "Scan\n");
    fprintf(self->dbg, "\n");
#endif // DBG_LOG_CALCULATIONS

    // iterate through distancescans
    double angle = self->scancfg->startAngle;
    struct _measurement* measurement = self->measurements;
    for (int i = 0; i < self->scancfg->steps; ++i, ++measurement) {
        // ignore distances smaller than the min measurement/outside lane
        if (distances[i] < self->cfg.minMeasurement ||
              distances[i] > measurement->maxDistance) {
            measurement->valid = false;
        }
        else {
            // compute coordinates of point
            measurement->valid = true;
            measurement->x = distances[i] * cos(angle);
            measurement->y = self->scancfg->height - distances[i] * sin(angle);
            if (measurement->y > self->cfg.minVehicleHeight) {
                // a vehicle is present
                if (!within_extent ) {
                    // it's a new vehicle
                    curr.first = i;
                    within_extent  = true;
                }

                // the current vehicle gets a bit wider
                curr.last = i;
            }
            else {
                // no vehicle - check if the current extent is better
                if ((curr.last - curr.first) > (best.last - best.first)) {
                    // it's better - save the extent
                    best = curr;
                }

               // clear the current extent
               curr = none;
               within_extent = false;
            }
        }

#if DBG_LOG_CALCULATIONS
        // write measurement data to debug log file
        fprintf(self->dbg, "%2d%6.1f%6d%4d%8.2f%8.2f\n", i, angle,
              distances[i], measurement->valid, measurement->x,
              measurement->y);
#endif // DBG_LOG_CALCULATIONS

        // increase angle by angle interval
        angle += self->scancfg->angleInterval;
    }

    // check current extent, in case we stopped scanning in a vehicle
    if ((curr.last - curr.first) > (best.last - best.first)) {
        // it's better - save the extent
        best = curr;
    }

#if DBG_LOG_CALCULATIONS
    // write scan preprocessing result to debug log file
    fprintf(self->dbg, "\n");
    fprintf(self->dbg, "Best extent is from %d to %d\n", best.first,
          best.last);
#endif // DBG_LOG_CALCULATIONS

    // return the best candidate
    return best;
}

// find vehicle height
static double
s_find_height(
    classifier_t* self,
    struct _extent extent
){
    // loop to slide window through the measurements
    double height = 0.0;
    int size = self->cfg.consecutiveHeights;
    for (int i = extent.first; i <= extent.last - size + 1; ++i) {
#if DBG_LOG_CALCULATIONS
        // log progress to debug log file
        fprintf(self->dbg, "\nChecking sequence from %d to %d...\n", i,
              i + size - 1);
#endif // DBG_LOG_CALCULATIONS

        // copy the window into the heights buffer
        bool skip = false;
        for (int j = 0; !skip && j < size; ++j) {
            // check if we have an invalid measurement in the window
            if (!self->measurements[i+j].valid) {
                // if so, skip this window
                skip = true;

#if DBG_LOG_CALCULATIONS
                // log progress to debug log file
                fprintf(self->dbg, "    invalid measurement - "
                      "abandoning sequence\n");
#endif // DBG_LOG_CALCULATIONS
            }
            else {
                // otherwise store the height at this point
                self->heights[j] = self->measurements[i + j].y;

#if DBG_LOG_CALCULATIONS
                // log progress to debug log file
                fprintf(self->dbg, "    height = %.2f\n", self->heights[j]);
#endif // DBG_LOG_CALCULATIONS
            }
        }

        // if not skipping
        if (!skip) {
            // sort the measurements
            qsort(self->heights, size, sizeof(double), s_cmp_double);

            // get minimum and maximum values in the window
            double min = self->heights[0];
            double max = self->heights[size - 1];

#if DBG_LOG_CALCULATIONS
            // log progress to debug log file
            fprintf(self->dbg, "    min = %.2f, max = %.2f\n", min, max);
#endif // DBG_LOG_CALCULATIONS

            // if difference is within tolerance
            if ((max - min) <= self->cfg.heightTolerance) {
                // update height
                if (max > height) {
                    height = max;

#if DBG_LOG_CALCULATIONS
                    // log progress to debug log file
                    fprintf(self->dbg, "    updating height = %.2f\n",
                          height);
#endif // DBG_LOG_CALCULATIONS
                }
            }
        }
    }

#if DBG_LOG_CALCULATIONS
    // log progress to debug log file
    fprintf(self->dbg, "\nScan height: %.2f\n", height);
#endif // DBG_LOG_CALCULATIONS

    // return the height
    return height;
}

// find vehicle width
static double
s_find_width(
    classifier_t* self,
    struct _extent extent
){
    // width is horizontal distance between first and last points
    double x_max = self->measurements[extent.first].x;
    double x_min = self->measurements[extent.last].x;
    
    return x_max - x_min;
}


/****
  Implementation
 */

// constructor
classifier_t*
classifier_new(
    const config_setting_t* cfg,
    scancfg_t* scancfg
){
    // allocate storage
    classifier_t* self = zmalloc(sizeof(classifier_t));
    assert(self);

    // get minimum vehicle height
    self->cfg.minVehicleHeight = DEFAULT_MIN_HEIGHT;
    config_setting_lookup_int(cfg, CFG_MIN_HEIGHT,
          &self->cfg.minVehicleHeight);

    // get minimum valid measurement
    self->cfg.minMeasurement = DEFAULT_MIN_MEASUREMENT;
    config_setting_lookup_int(cfg, CFG_MIN_MEASUREMENT,
          &self->cfg.minMeasurement);

    // get consecutive heights
    self->cfg.consecutiveHeights = DEFAULT_CONSECUTIVE_HEIGHTS;
    config_setting_lookup_int(cfg, CFG_CONSECUTIVE_HEIGHTS,
          &self->cfg.consecutiveHeights);

    // get height tolerance
    self->cfg.heightTolerance = DEFAULT_HEIGHT_TOLERANCE;
    config_setting_lookup_int(cfg, CFG_HEIGHT_TOLERANCE,
          &self->cfg.heightTolerance);

    // get min motorcycle width
    self->cfg.maxMotorcycleWidth = DEFAULT_MAX_MOTORCYCLE_WIDTH;
    config_setting_lookup_int(cfg, CFG_MAX_MOTORCYCLE_WIDTH,
          &self->cfg.maxMotorcycleWidth);

    // get max motorcycle height
    self->cfg.maxMotorcycleHeight = DEFAULT_MAX_MOTORCYCLE_HEIGHT;
    config_setting_lookup_int(cfg, CFG_MAX_MOTORCYCLE_HEIGHT,
          &self->cfg.maxMotorcycleHeight);

    // get min gap height
    self->cfg.minGapHeight = DEFAULT_MIN_GAP_HEIGHT;
    config_setting_lookup_int(cfg, CFG_MIN_GAP_HEIGHT,
          &self->cfg.minGapHeight);

    // get max gap height
    self->cfg.maxGapHeight = DEFAULT_MAX_GAP_HEIGHT;
    config_setting_lookup_int(cfg, CFG_MAX_GAP_HEIGHT,
          &self->cfg.maxGapHeight);

    // get gap height delta
    self->cfg.gapHeightDelta = DEFAULT_GAP_HEIGHT_DELTA;
    config_setting_lookup_int(cfg, CFG_GAP_HEIGHT_DELTA,
          &self->cfg.gapHeightDelta);

    // get min tractor cab height
    self->cfg.minTractorCabHeight = DEFAULT_MIN_TRACTOR_CAB_HEIGHT;
    config_setting_lookup_int(cfg, CFG_MIN_TRACTOR_CAB_HEIGHT,
          &self->cfg.minTractorCabHeight);

    // get consecutive trailer scans
    self->cfg.consecutiveTrailerScans = DEFAULT_CONSEC_TRAILER_SCANS;
    config_setting_lookup_int(cfg, CFG_CONSECUTIVE_TRAILER_SCANS,
          &self->cfg.consecutiveTrailerScans);

    // store the scanner configuration
    self->scancfg = scancfg;

    // allocate space for preprocessed measurements
    self->measurements = malloc(scancfg->steps * sizeof(struct _measurement));
    assert(self->measurements);

    // allocate space for height array
    self->heights = malloc(self->cfg.consecutiveHeights * sizeof(double));

    // precompute lane edge distances for each step
    double angle = scancfg->startAngle;
    for (int i = 0; i < scancfg->steps; ++i) {
        // compute cosine of scan angle
        double divisor = fabs(cos(angle));
        if (divisor > 0.01) {
            // compute distance to lane edge at this angle
            self->measurements[i].maxDistance =
                  scancfg->laneWidth / 2.0 / divisor;
        }
        else {
            // almost perpendicular to pavement - just use height
            self->measurements[i].maxDistance = scancfg->height;
        }

        // increase angle by angle interval
        angle += scancfg->angleInterval;
    }

    // start as inactive
    self->active = false;

    // return the new object
    return self;
}

// destructor
void
classifier_destroy(
    classifier_t** p_self
){
    classifier_t* self = *p_self;
    if (self) {
        // free measurements
        free(self->measurements);

        // free height array
        free(self->heights);

        // free storage
        free(self);
        *p_self = NULL;
    }
}

// process start of vehicle
void
classifier_start(
    classifier_t* self
){
    // reset data
    self->width = 0.0;
    self->height = 0.0;
    self->possibleTrailer = false;
    self->gapScans = 0;
    self->gapHeight = 0.0;
    self->trailerScans = 0;

    // mark as active
    self->active = true;

#if DBG_LOG_CALCULATIONS
    // build the debug log filename
    struct timespec now;
    clock_gettime(CLOCK_REALTIME, &now);
    char* fn = zsys_sprintf("meas%d.%09d.txt", now.tv_sec, now.tv_nsec);

    // open the debug log file
    self->dbg = fopen(fn, "w");

    // free the debug log filename
    zstr_free(&fn);
#endif // DBG_LOG_CALCULATIONS
}

// process end of vehicle
dims_t
classifier_end(
    classifier_t* self
){
    // mark as inactive
    self->active = false;

    // create dimensions and set width and height
    dims_t dims = { width: self->width, height: self->height };

    // default vehicle type is light vehicle - classify if we measured it
    dims.type = VEHICLE_GENERAL;
    if (self->width && self->height) {
        // if within width/height limits, it's a motorcycle
        if (self->width <= self->cfg.maxMotorcycleWidth &&
              self->height <= self->cfg.maxMotorcycleHeight) {
            dims.type = VEHICLE_MOTORCYCLE;
        }

        // else check for a large vehicle
        else if (self->height >= self->cfg.minTractorCabHeight) {
            // tractor-trailer if we detected a trailer
            if (self->trailerScans >= self->cfg.consecutiveTrailerScans)
                dims.type = VEHICLE_TRACTOR_TRAILER;
            else
                dims.type = VEHICLE_OVERHEIGHT;
        }
    }

#if DBG_LOG_CALCULATIONS
    // log the calculated vehicle height
    fprintf(self->dbg, "\n");
    fprintf(self->dbg, "====\n");
    fprintf(self->dbg, "Final height: %.2f\n", self->height);
    fprintf(self->dbg, "====\n");

    // close debug log file
    fclose(self->dbg);
#endif // DBG_LOG_CALCULATIONS

    // return the dimensions
    return dims;
}

// is the classifier active?
bool
classifier_is_active(
    classifier_t* self
){
    return self->active;
}

// process scanner distance measurements
void
classifier_process(
    classifier_t* self,
    int* distances
){
    // preprocess the distances and find the vehicle extent
    struct _extent extent = s_preprocess(self, distances);

    // if we have a vehicle
    if ((extent.last - extent.first) > 0) {
        // find the scanned height
        double height = s_find_height(self, extent);
        if (height > self->height) {
            // update vehicle height
            self->height = height;
        }

        // find the scanned width
        double width = s_find_width(self, extent);
        
        if (width > self->width) {
            // update vehicle width
            self->width = width;
        }

        // check for tractor-trailer articulation gap: current height
        // must be within gap height range, and max height so far must
        // exceed min tractor cab height
        if (height >= self->cfg.minGapHeight &&
              height <= self->cfg.maxGapHeight &&
              self->height >= self->cfg.minTractorCabHeight) {
            // we might have a trailer
            self->possibleTrailer = true;

            // update gap height
            if (height > self->gapHeight)
                self->gapHeight = height;
        }

        // check for trailer
        if (self->possibleTrailer &&
              self->trailerScans < self->cfg.consecutiveTrailerScans) {
            // increment gap scan count
            ++self->gapScans;

            // if this looks like the trailer
            if (height > (self->gapHeight + self->cfg.gapHeightDelta)) {
                // increment trailer scans
                if (++self->trailerScans >= self->cfg.consecutiveTrailerScans) {
                    // adjust the gap scan count
                    self->gapScans -= self->cfg.consecutiveTrailerScans;
                }
            }
            else {
                // no longer in trailer - reset count
                self->trailerScans = 0;
            }
        }
    }
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"

#define M_PI                        3.14159265358979323846
#define DEG_PER_RAD                 (180.0 / M_PI)


/****
 * Wrapper functions
 */

// wrap the config_setting_lookup_int() function
int
__wrap_config_setting_lookup_int(
    const config_setting_t* setting, 
    const char* name, 
    int* value
){
    //unused parameter
    (void)value;
    (void)setting;
    
    // check that we received the expected parameter
    check_expected(name);

    // we are not setting the parameter value, so return CONFIG_FALSE
    return CONFIG_FALSE;
}


/****
 * Helpers
 */

// initialise dependencies for classifier_t object
static void
s_init(
    classifier_t* self
){
    // create a classifier config 
    struct _classifier_cfg cfg = { 
        minMeasurement: DEFAULT_MIN_MEASUREMENT, 
        minVehicleHeight: DEFAULT_MIN_HEIGHT,
        consecutiveHeights: DEFAULT_CONSECUTIVE_HEIGHTS,
        heightTolerance: DEFAULT_HEIGHT_TOLERANCE,
        minGapHeight: DEFAULT_MIN_GAP_HEIGHT,
        maxGapHeight: DEFAULT_MAX_GAP_HEIGHT,
        minTractorCabHeight: DEFAULT_MIN_TRACTOR_CAB_HEIGHT,
        consecutiveTrailerScans: DEFAULT_CONSEC_TRAILER_SCANS
    };
    
    // create measurements and assign maxDistance for each
    const int COUNT = 7;
    struct _measurement* measurements = 
          malloc(COUNT * sizeof(struct _measurement));
    for (int i = 0; i < COUNT; i++) {
        measurements[i].maxDistance = 900.0;
    }
    
    // create an extent, from the 0th to the 6th measurement
    struct _extent extent = { first: 0, last : 6 };

    // assign y-cordinates and valid state for each measurement
    measurements[extent.first].y = 0.0;
    measurements[extent.first + 1].y = 50.0;
    measurements[extent.first + 2].y = 160.0;
    measurements[extent.first + 3].y = 160.0;
    measurements[extent.first + 4].y = 200.0;
    measurements[extent.first + 5].y = 200.0;
    measurements[extent.last].y = 200.0;
    
    measurements[extent.first].valid = false;
    measurements[extent.first + 1].valid = true;
    measurements[extent.first + 2].valid = true;
    measurements[extent.first + 3].valid = true;
    measurements[extent.first + 4].valid = true;
    measurements[extent.first + 5].valid = true;
    measurements[extent.last].valid = true;
    
    // initialise heights
    double* heights = malloc(COUNT * sizeof(double));
    for(int i = 0; i < COUNT; ++i) {
        heights[i] = 0.0;
    }
    
    // initialise scancfg
    scancfg_t* scancfg = malloc(sizeof(scancfg_t));
    scancfg->steps = COUNT;
    scancfg->startAngle = 30 / DEG_PER_RAD;
    scancfg->height = 650;
    scancfg->angleInterval = 15 / DEG_PER_RAD;
    
    // initialise classifier object
    self->scancfg = scancfg;
    self->cfg = cfg;
    self->measurements = measurements;
    self->heights = heights;
    self->width = 0.0;
    self->height = 0.0;
    self->possibleTrailer = false;
    self->gapScans = 0;
    self->gapHeight = 0.0;
    self->trailerScans = 0;
}

// destroy dependencies for classifier_t object
static void
s_destroy(
    classifier_t* self
){
    // free the measurements allocated
    free(self->measurements);
    
    // free the scancfg allocated
    free(self->scancfg);
    
    // free the heights allocated
    free(self->heights);
}


/****
 * Tests
 */

// test s_preprocess() function for validation of measurements
static void
s_test_s_preprocess_validation(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - begin with creation of the test object and initialise its
    //         dependencies...
    classifier_t self;
    s_init(&self);
    
    // ... followed by the creation of sample distances
    int distances[] = {
        [0] = DEFAULT_MIN_MEASUREMENT / 2,              // too small
        [1] = self.measurements[1].maxDistance + 10,    // too large
        [2 ... 6] = 500                                 // ok
    };
    
    // Test - invalid distances - first smaller than the minimum and
    //        second greater than maximum
    struct _extent extent = s_preprocess(&self, distances);
    
    // Result 1 - the measurements are marked invalid
    assert_false(self.measurements[0].valid);
    assert_false(self.measurements[1].valid);
    
    // Result 2 - corresponding measurements are excluded in the extent
    assert_int_equal(extent.first, 2);
    assert_int_equal(extent.last, 6);

    // Cleanup - destroy the classifer object
    s_destroy(&self);
}

// test s_preprocess() function for a single extent
static void
s_test_s_preprocess_singleextent(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object and initialise dependencies...
    classifier_t self;
    s_init(&self);

    // ... followed by, the creation of sample distances
    int distances[] = { [0 ... 6] = 500 };

    // Test - preprocess valid distances
    struct _extent extent = s_preprocess(&self, distances);

    // Result 1 - at step 2, the distance is 500cm and the scan angle is 60 deg,
    //            so the x-coordinate is 500 x cos(60) = 250cm
    assert_float_equal(self.measurements[2].x, 250, 1e-6);

    // Result 2 - at step 0, the distance is 500cm and the scan angle is 30 deg,
    //            so the y-coordinate is 650 - 500 * sin(30) = 400cm
    assert_float_equal(self.measurements[0].y, 400, 1e-6);

    // Result 3 - all distances are valid and all y-coordinates are greater
    //            than the minimum height for a vehicle, so all measurements 
    //            are included in the vehicle extent
    assert_int_equal(extent.first, 0);
    assert_int_equal(extent.last, 6);

    // Cleanup - destroy the object
    s_destroy(&self);
}

// test s_preprocess() function for two extents
static void
s_test_s_preprocess_twoextents(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object and initialise dependencies...
    classifier_t self;
    s_init(&self);
    
    // ... followed by the creation of sample distances
    int distances[] = { [0 ... 6] = 500 };

    // Test - larger extent with a previously smaller extent
    distances[2] = 720; 
    struct _extent extent = s_preprocess(&self, distances);
    
    // Result - this is will introduce a second extent
    //          from the next distance
    assert_int_equal(extent.first, 3);

    // Cleanup - destroy the object
    s_destroy(&self);
}

// test s_find_height() function
static void
s_test_s_find_height(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - begin with the creation of the test object and
    //         initlialise its components...
    classifier_t self;
    s_init(&self);

    // ... followed by the creation of an extent, from the 0th to the 6th measurement
    struct _extent extent = { first: 0, last : 6 };

    // Test - find the height for above configuration
    double result = s_find_height(&self, extent);

    // Result - expected result is 200
    assert_float_equal(result, 200.0, 1e-6);

    // Cleanup - destroy the object
    s_destroy(&self);
}

// test s_find_width() function
static void
s_test_s_find_width(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - begin with the creation of an extent, from the 0th to the
    //         1st measurement...
    struct _extent extent = { first: 0, last : 1 };

    // ... next, creation of two measurements...
    struct _measurement measurements[2];
    measurements[extent.first].x = 303.0;
    measurements[extent.last].x = 202.0;

    // ... finally, create the test object, pointing to the measurements
    classifier_t self = { measurements: measurements };

    // Test - compute the width
    double result = s_find_width(&self, extent);

    // Result - result width is the difference between the two x-coords
    assert_float_equal(result, 101.0, 1e-6);
}

// test constructor
static void
s_test_classifier_new(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - begin with the initialisation of scancfg_t object...
    scancfg_t scancfg = {
        steps: 69,
        startAngle: 56.0 / DEG_PER_RAD,
        laneWidth: 366,
        height: 650,
        angleInterval: 1.0 / DEG_PER_RAD
    };

    // ... then simulate the call to config_setting_lookup_int() for
    // eleven times - expect field name as mentioned below for each
    // consecutive calls to config_setting_lookup_int()
    const char* configurations[] = { 
        CFG_MIN_HEIGHT,
        CFG_MIN_MEASUREMENT,
        CFG_CONSECUTIVE_HEIGHTS,
        CFG_HEIGHT_TOLERANCE,
        CFG_MAX_MOTORCYCLE_WIDTH,
        CFG_MAX_MOTORCYCLE_HEIGHT,
        CFG_MIN_GAP_HEIGHT,
        CFG_MAX_GAP_HEIGHT,
        CFG_GAP_HEIGHT_DELTA,
        CFG_MIN_TRACTOR_CAB_HEIGHT,
        CFG_CONSECUTIVE_TRAILER_SCANS,
    };
    for(int i = 0; i < 11; i++) {
        // expected strings
        expect_string(__wrap_config_setting_lookup_int, name, configurations[i]);
    }
    
    // Test - create a classifier object
    classifier_t* self = classifier_new(g_fakeptr(), &scancfg);

    // Result 1 - object is created
    assert_non_null(self);

    // Result 2 - components of classifier are initialized with default values
    assert_int_equal(self->cfg.minVehicleHeight, DEFAULT_MIN_HEIGHT);
    assert_int_equal(self->cfg.minMeasurement, DEFAULT_MIN_MEASUREMENT);
    assert_int_equal(self->cfg.consecutiveHeights, DEFAULT_CONSECUTIVE_HEIGHTS);
    assert_int_equal(self->cfg.heightTolerance, DEFAULT_HEIGHT_TOLERANCE);
    assert_int_equal(self->cfg.maxMotorcycleWidth, DEFAULT_MAX_MOTORCYCLE_WIDTH);
    assert_int_equal(self->cfg.maxMotorcycleHeight, 
          DEFAULT_MAX_MOTORCYCLE_HEIGHT);
    assert_int_equal(self->cfg.minGapHeight, DEFAULT_MIN_GAP_HEIGHT);
    assert_int_equal(self->cfg.maxGapHeight, DEFAULT_MAX_GAP_HEIGHT);
    assert_int_equal(self->cfg.gapHeightDelta, DEFAULT_GAP_HEIGHT_DELTA);
    assert_int_equal(self->cfg.minTractorCabHeight, 
          DEFAULT_MIN_TRACTOR_CAB_HEIGHT);
    assert_int_equal(self->cfg.consecutiveTrailerScans, 
          DEFAULT_CONSEC_TRAILER_SCANS);
    assert_false(self->active);

    // Cleanup - destroy the object
    classifier_destroy(&self);
}

// test destructor
static void
s_test_classifier_destroy(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object and assign comoponents
    classifier_t* self = malloc(sizeof(classifier_t));
    self->measurements = malloc(sizeof(struct _measurement));
    self->heights = malloc(sizeof(double));

    // Test - free the classifier object
    classifier_destroy(&self);

    // Result - the pointer has been nullified 
    assert_null(self);
}

// test classifier_start() function
static void
s_test_classifier_start(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object
    classifier_t self;

    // Test - start the classifier
    classifier_start(&self);

    // Result 1 - all the classifier components are initialised
    assert_float_equal(self.width, 0.0, 1e-6);
    assert_float_equal(self.height, 0.0, 1e-6);
    assert_false(self.possibleTrailer);
    assert_int_equal(self.gapScans, 0);
    assert_float_equal(self.gapHeight, 0.0, 1e-6);
    assert_int_equal(self.trailerScans, 0);

    // Result 2 - the classifier is active
    assert_true(self.active);
}

// test classifier_process() function
static void
s_test_classifier_process(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - begin with the creation of sample distances...
    int distances[] = { [0 ... 6] = 500 };

    // ... then create the test object and initialise components
    classifier_t self;
    s_init(&self);
    self.scancfg->startAngle = 60.0 / DEG_PER_RAD;
    self.scancfg->angleInterval = 5.0 / DEG_PER_RAD;

    // Test - check for an assured height & width -
    //        reduce first height value by increasing the first distance and
    //        reduce the last distance to increase the corresponding height
    //        set a lower value to default classifier height
    distances[0] += 30;
    distances[6] = 450;
    self.height = 100;
    classifier_process(&self, distances);

    // Result 1 - height = 650 - 450 * sin(90) = 200
    assert_float_equal(self.height, 200, 1e-6);

    // Result 2 - width = 530 * cos(60) = 250
    assert_float_equal(self.width, 265, 1e-6);

    // Result 3 - no trailers detected
    assert_int_equal(self.trailerScans, 0);

    // Cleanup - destroy the object
    s_destroy(&self);
}

// test classifier_process() function for tractor-trailer
static void
s_test_classifier_process_trailer(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, create sample distances...
    const int COUNT = 7;
    int distances[COUNT];
    for(int i = 0; i < COUNT; i++)
    {
        distances[i] = 600 - (i * 20);
    }

    // ... then create the test object and initialise components
    classifier_t self;
    s_init(&self);
    self.scancfg->startAngle = 60.0 / DEG_PER_RAD;
    self.scancfg->angleInterval = 5.0 / DEG_PER_RAD;

    // Test - check for tractor-trailer & assured gapHeight
    self.height = 250;
    self.gapHeight = DEFAULT_MIN_GAP_HEIGHT;
    classifier_process(&self, distances);

    // Result 1 - trailer is detected
    assert_true(self.possibleTrailer);

    // Result 2 - gap height is 170
    assert_int_equal(self.gapHeight, 170);

    // Result 3 - gap scan should have value 1 
    assert_int_equal(self.gapScans, 1);

    // Cleanup - destroy the object
    s_destroy(&self);
}

// test classifier_process() function for assured trailerScans
static void
s_test_classifier_process_trailerscans(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, create sample distances...
    int distances[] = { [0 ... 6] = 500 };

    // ... then create the test object and initialise components
    classifier_t self;
    s_init(&self);
    self.scancfg->startAngle = 60.0 / DEG_PER_RAD;
    self.scancfg->angleInterval = 5.0 / DEG_PER_RAD;

    // Test - check for an assured trailerScans value - set a higher height,
    //        assign gap height to default, assume possible trailer to be
    //        true and set the trailerScans value to 2 for resetting the
    //        gap scan count
    self.height = 250;
    self.gapHeight = DEFAULT_MIN_GAP_HEIGHT;
    self.possibleTrailer = true;
    self.trailerScans = 2;
    classifier_process(&self, distances);

    // Result - trailer scans should be 3
    assert_int_equal(self.trailerScans, 3);

    // Cleanup - destroy the object
    s_destroy(&self);
}

// test classifier_end() function
static void
s_test_classifier_end(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create and initialise the test object
    classifier_t self = { 
        width: 140, 
        height: 200, 
        cfg: { 
            maxMotorcycleWidth: DEFAULT_MAX_MOTORCYCLE_WIDTH,
            maxMotorcycleHeight: DEFAULT_MAX_MOTORCYCLE_HEIGHT,
            minTractorCabHeight: DEFAULT_MIN_TRACTOR_CAB_HEIGHT
        },
    };

    // Test - end classifier for a general vehicle
    dims_t dims = classifier_end(&self);

    // Result - general vehicle type
    assert_int_equal(dims.type, VEHICLE_GENERAL);
}

// test classifier_end() function for motorcycle
static void
s_test_classifier_end_motorcycle(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - initialise classifier with lower width
    classifier_t self = {
        width: 101,
        height: 200,
        cfg: {
            maxMotorcycleWidth: DEFAULT_MAX_MOTORCYCLE_WIDTH,
            maxMotorcycleHeight: DEFAULT_MAX_MOTORCYCLE_HEIGHT
        },
    };

    // Test - end classifier motorcycle vehicle
    dims_t dims = classifier_end(&self);

    // Result - motorcycle type
    assert_int_equal(dims.type, VEHICLE_MOTORCYCLE);
}

// test classifier_end() function for tractor-trailer
static void
s_test_classifier_end_trailer(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - initialise classifier with large height
    classifier_t self = { 
        width: 140, 
        height: 255, 
        cfg: { 
            minTractorCabHeight: DEFAULT_MIN_TRACTOR_CAB_HEIGHT,
            consecutiveTrailerScans: DEFAULT_CONSEC_TRAILER_SCANS
        }, 
        trailerScans: 4
    };

    // Test - end classifer tractor/trailer vehicle
    dims_t dims = classifier_end(&self);

    // Result - tractor type
    assert_int_equal(dims.type, VEHICLE_TRACTOR_TRAILER);
}

// test classifier_end() function for overheight vehicle 
static void
s_test_classifier_end_overheight(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - initialise classifier with 2 trailer scans
    classifier_t self = { 
        width: 140, 
        height: 255,
        cfg: {
            minTractorCabHeight: DEFAULT_MIN_TRACTOR_CAB_HEIGHT,
            consecutiveTrailerScans: DEFAULT_CONSEC_TRAILER_SCANS
        }, 
        trailerScans: 2
    };

    // Test - end classifier for overheight vehicle
    dims_t dims = classifier_end(&self);

    // Result - overheight vehicle type
    assert_int_equal(dims.type, VEHICLE_OVERHEIGHT);
}

// test classifier_is_active() function
static void
s_test_classifier_is_active(
    void** state
){
    // unused parameters
    (void)state;

    // Test - set classifier as active
    classifier_t self = { active: true };

    // Result - classifier is active
    assert_true(classifier_is_active(&self));
}

// self-test function
int
classifier_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_preprocess_validation),
        cmocka_unit_test(s_test_s_preprocess_singleextent),
        cmocka_unit_test(s_test_s_preprocess_twoextents),
        cmocka_unit_test(s_test_s_find_height),
        cmocka_unit_test(s_test_s_find_width),
        cmocka_unit_test(s_test_classifier_new),
        cmocka_unit_test(s_test_classifier_destroy),
        cmocka_unit_test(s_test_classifier_process),
        cmocka_unit_test(s_test_classifier_process_trailer),
        cmocka_unit_test(s_test_classifier_process_trailerscans),
        cmocka_unit_test(s_test_classifier_start),
        cmocka_unit_test(s_test_classifier_end),
        cmocka_unit_test(s_test_classifier_end_motorcycle),
        cmocka_unit_test(s_test_classifier_end_trailer),
        cmocka_unit_test(s_test_classifier_end_overheight),
        cmocka_unit_test(s_test_classifier_is_active),
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
