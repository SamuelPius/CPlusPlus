/**
 * reader.c     A reader.
 *
 *  Created on: 02-Apr-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "cs.h"
#include "m6drv/mpi6000_client.h"

#include "drivercfg.h"
#include "lookup.h"
#include "params.h"
#include "reader.h"
#include "sockaddr.h"
#include "tag.h"
#include "tagdetector.h"


/****
  Constants
 */

#define DRIVER_EXECUTABLE   "m6drv"     // driver executable name
#define DRIVER_TASK_NAME    "arcstask"  // env variable for driver task

// reader statuses
static const lookup_t s_statuses[] = {
    { AVI_DEVICE_STATUS_WARN,       "Warning",    },
    { AVI_DEVICE_STATUS_CONFIGURED, "Configured", },
    { AVI_DEVICE_STATUS_PASS,       "Pass",       },
    { AVI_DEVICE_STATUS_FAIL,       "Fail",       },
    { LOOKUP_NOT_FOUND,             "Unknown"     }
};

// command failure reasons
static const lookup_t s_failure_reasons[] = {
    { AVI_COMMAND_FAILURE_READER_NOT_READY,
            "Reader not ready"                      },
    { AVI_COMMAND_FAILURE_FEATURE_NOT_SUPPORTED,
            "Feature not supported"                 },
    { AVI_COMMAND_FAILURE_FEATURE_NOT_CONFIGURED,
            "Feature not configured"                },
    { AVI_COMMAND_FAILURE_PROTOCOL_NOT_SUPPORTED,
            "Protocol not supported"                },
    { AVI_COMMAND_FAILURE_PARAMETER_OUT_OF_RANGE,
            "Parameter out of range"                },
    { AVI_COMMAND_FAILURE_FREQUENCY_NOT_SUPPORTED,
            "Frequency not supported"               },
    { AVI_COMMAND_FAILURE_CONFIGURATION_INCOMPLETE,
            "Configuration incomplete"              },
    { AVI_COMMAND_FAILURE_UNKNOWN_COMMAND,
            "Unknown command"                       },
    { LOOKUP_NOT_FOUND,
            "Unknown"                               }
};


/****
  Data structures
 */

// the class definition
struct _reader {
    char*           id;             // the reader ID
    lane_id_t       lane;           // the reader lane ID
    params_t*       params;         // the module parameters
    drivercfg_t*    drivercfg;      // the reader driver config
    tagdetector_t*  detector;       // the tag detector
    tagid_t         lastSeen;       // last seen tag
    int             totBuffered;    // number of tags buffered at reader
    int             recvBuffered;   // buffered tags received from reader
    trxnid_t        trxnId;         // the current transaction ID
    int             timer;          // the correlation timer ID
    int             status;         // the last reported device status
    int             correlatedUnseen;   // consecutive correlated unseen tags
    int             reason;         // current fault reason
    bool            reportFaults;   // true if we are reporting faults
    int             faultTimer;     // timer to clear fault
};


/****
  Helpers
 */

// compute state code
static int
s_state_code(
    reader_t* self
){
    // check for fail status reported
    if (self->status == AVI_DEVICE_STATUS_FAIL)
        return STATECODE_FAIL;

    // check for warning status reported
    if (self->status == AVI_DEVICE_STATUS_WARN)
        return STATECODE_ERRATIC;

    // if we want to warn about consecutive correlated unseen tags
    int warn_correlated_unseen = params_warn_correlated_unseen(self->params);
    if (warn_correlated_unseen) {
        // check if we have reached the threshold
        if (self->correlatedUnseen >= warn_correlated_unseen) {
            // state is erratic
            return STATECODE_ERRATIC;
        }
    }

    // otherwise we are OK
    return STATECODE_OK;
}

// request the next buffered transaction
static int
s_request_next_buffered(
    reader_t* self
){
    // create the request buffered transaction message
    AviBufferedTransactionRequest_Msg msg = {
        uwTxId: AVI_REQUEST_BUFFERED_TRANSACTION,
        ulTransactionNumber: self->recvBuffered + 1
    };

    // send the message to the reader driver
    zsys_debug("[%s]: Requesting buffered tag %d of %d", self->id,
          self->recvBuffered + 1, self->totBuffered);
    return reader_send(self, &msg, sizeof msg);
}

// start the reader driver process
static int
s_start_driver(
    reader_t* self,
    processmgr_t* drivers
){
    // set the reader driver task name environment variable
    const char* task = drivercfg_task(self->drivercfg);
    setenv(DRIVER_TASK_NAME, task, 1);

    // start the reader driver process
    int rc = 0;
    process_t* driver = processmgr_create(drivers, DRIVER_EXECUTABLE);
    if (driver) {
        // log driver startup
        zsys_info("[%s]: Started driver <%s>, PID %d", self->id, task,
              process_id(driver));
    }
    else {
        // failed to start driver
        zsys_warning("[%s]: Failed to start driver <%s>", self->id, task);
        rc = -1;
    }

    // return the result code
    return rc;
}

// clear a command failure fault
static int
s_clear_cmd_failure(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)reactor;
    (void)timer_id;

    // clear the fault
    reader_t* self = arg;
    tagdetector_send_fault_zc(self->detector, self->id, "FAULT_CLEARED",
          "A.01");

    // reset the timer ID
    self->faultTimer = -1;

    // return successfully
    return 0;
}

// timed correlation of a tag with a vehicle
static int
s_try_correlation(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)reactor;
    (void)timer_id;

    // clear the timer ID
    reader_t* self = arg;
    zsys_debug("[%s]: Correlation timer expired", self->id);
    self->timer = -1;

    // if no trip to correlate, take no action
    if (!self->trxnId.timestamp)
        return 0;

    // try to correlate a tag
    if (tagdetector_correlate_timed(self->detector, self->lane,
          &self->trxnId)) {
        // clear the transaction ID
        self->trxnId.timestamp = 0;
    }

    // return successfully
    return 0;
}


/****
  Implementation
 */

// constructor
reader_t*
reader_new(
    lane_id_t lane,
    params_t* params,
    drivercfg_t* drivercfg,
    tagdetector_t* detector,
    processmgr_t* drivers
){
    // allocate storage
    reader_t* self = zmalloc(sizeof(reader_t));
    assert(self);

    // store the lane, parameters, driver config, and tag detector
    self->lane = lane;
    self->params = params;
    self->drivercfg = drivercfg;
    self->detector = detector;

    // generate the reader ID
    self->id = zsys_sprintf("Reader%02d", lane);
    assert(self->id);

    // initialise state to OK, no failure reason, no fault timer, don't report
    self->status = AVI_DEVICE_STATUS_PASS;
    self->reason = -1;
    self->faultTimer = -1;
    self->reportFaults = false;

    // if we are running driver processes, try to start the driver
    if (drivers && s_start_driver(self, drivers) < 0) {
        // failed to start the driver - give up
        reader_destroy(&self);
    }

    // return the new object
    return self;
}

// destructor
void
reader_destroy(
    reader_t** p_self
){
    reader_t* self = *p_self;
    if (self) {
        // shutdown the driver process
        AviGeneric_Msg msg = { uwTxId: AVI_SHUTDOWN_REQUEST };
        reader_send(self, &msg, sizeof msg);

        // free the reader ID
        zstr_free(&self->id);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// access the reader ID
const char*
reader_id(
    reader_t* self
){
    return self->id;
}

// send a message to the reader
int
reader_send(
    reader_t* self,
    const void* data,
    ssize_t len
){
    // send the message to the relevant reader driver address
    sockaddr_t* addr = drivercfg_addr(self->drivercfg);
    return tagdetector_send(self->detector, addr, data, len);
}

// start reporting faults
void
reader_start_reporting_faults(
    reader_t* self
){
    // update the flag
    self->reportFaults = true;

    // send reader state
    int state_code = s_state_code(self);
    tagdetector_event(self->detector, self->id, state_code);

    // if the reader is faulty
    if (state_code != STATECODE_OK) {
        // send the fault
        tagdetector_send_fault_code(self->detector, self->id,
              "FAULT_DETECTED", self->reason);
    }
}

// handle a new tag
void
reader_new_tag(
    reader_t* self,
    tagid_t tag,
    msec_t timestamp
){
    // inform the detector of the new tag
    tagdetector_new_tag(self->detector, tag, self->lane, timestamp);

    // update last seen tag
    self->lastSeen = tag;
}

// update tag seen count
void
reader_tag_seen(
    reader_t* self,
    int count
){
    // inform the detector of the tag
    tagdetector_tag_seen(self->detector, self->lastSeen, self->lane, count);
}

// handle start-of-vehicle
void
reader_sov(
    reader_t* self,
    trxnid_t* id,
    zloop_t* reactor
){
    // store the transaction ID
    zsys_info("[%s]: Start of vehicle", self->id);
    self->trxnId = *id;

    // if we have a correlation timeout
    msec_t correlation_timeout = params_correlation_timeout(self->params);
    if (correlation_timeout >= 0) {
        // start the correlation timer
        self->timer = zloop_timer(reactor, correlation_timeout, 1,
              s_try_correlation, self);
    }
}

// handle end-of-vehicle
void
reader_eov(
    reader_t* self,
    int speed,
    zloop_t* reactor
){
    // if no trip to correlate, take no action
    if (!self->trxnId.timestamp)
        return;

    // stop the correlation timer if it's running
    zsys_info("[%s]: End of vehicle, speed %dkm/h", self->id, speed);
    if (self->timer >= 0) {
        zloop_timer_end(reactor, self->timer);
        self->timer = -1;
    }

    // correlate a tag with the trip
    tagdetector_correlate(self->detector, self->lane, &self->trxnId, speed);

    // clear the trip timestamp
    self->trxnId.timestamp = 0;
}

// drain the reader buffer
bool
reader_drain(
    reader_t* self,
    int buffered,
    bool buffering
){
    // if the reader is still buffering
    if (buffering) {
        // create a request realtime transactions message
        AviGeneric_Msg msg = {
            uwTxId: AVI_REQUEST_REALTIME_TRANSACTIONS
        };

        // send the message to the reader driver
        reader_send(self, &msg, sizeof msg);
    }

    // if no buffered tags
    if (!buffered) {
        // report the fact and return drained flag
        zsys_info("[%s]: No buffered tags", self->id);
        return true;
    }

    // store and report the number of buffered transactions
    self->totBuffered = buffered;
    zsys_info("[%s]: Received %d of %d buffered tags", self->id,
          self->recvBuffered, buffered);

    // if we have more buffered tags to fetch
    bool drained = false;
    if (self->recvBuffered < self->totBuffered) {
        // more to come, so request the next tag
        s_request_next_buffered(self);
    }
    else {
        // we've received all the buffered transactions; reset counters
        self->totBuffered = 0;
        self->recvBuffered = 0;

        // tell the reader to delete the buffered transactions
        zsys_debug("[%s]: Deleting buffered tags", self->id);
        AviGeneric_Msg msg = { uwTxId: AVI_DELETE_BUFFERED_TRANSACTIONS };
        reader_send(self, &msg, sizeof msg);

        // set the drained flag
        drained = true;
    }

    // return true if the buffer was drained
    return drained;
}

// flush a buffered tag
void
reader_flush_buffered(
    reader_t* self,
    tagid_t tag,
    msec_t timestamp
){
    // inform the detector of the new buffered tag
    tagdetector_new_buffered(self->detector, tag, self->lane, timestamp);
}

// request the next buffered tag
void
reader_next_buffered(
    reader_t* self
){
    // increment the received buffered tag counter
    if (++self->recvBuffered < self->totBuffered) {
        // more to come, so request the next tag
        s_request_next_buffered(self);
    }
    else {
        // that should be all - request another report to verify
        zsys_debug("[%s]: Received all %d buffered tags; requesting "
              "buffered transactions report for verification",
              self->id, self->totBuffered);
        AviGeneric_Msg msg = { AVI_REQUEST_BUFFERED_TRANSACTIONS_REPORT };
        reader_send(self, &msg, sizeof msg);
    }
}

// handle reader status
void
reader_status(
     reader_t* self,
     int status,
     int reason
){
    // if we are reporting faults, and we have a preexisting fault
    if (self->reportFaults && self->reason >= 0) {
        // clear the fault
        tagdetector_send_fault_code(self->detector, self->id,
              "FAULT_CLEARED", self->reason);
        self->reason = -1;
    }

    // log the reader status
    if (status == AVI_DEVICE_STATUS_PASS) {
        // log the OK status
        zsys_notice("[%s]: %s(0x%02X)", self->id,
              lookup(s_statuses, status), status);
    }
    else {
        // log the error status
        zsys_notice("[%s]: %s(0x%02X), reason %u", self->id,
              lookup(s_statuses, status), status, reason);

        // if we are reporting faults
        if (self->reportFaults) {
            // send the fault
            tagdetector_send_fault_code(self->detector, self->id,
                  "FAULT_DETECTED", reason);
        }

        // store the fault reason
        self->reason = reason;
    }

    // store the current state code and update status
    int old_code = s_state_code(self);
    self->status = status;

    // if we are reporting faults, and the state code has changed
    int new_code = s_state_code(self);
    if (self->reportFaults && new_code != old_code) {
        // send reader state
        tagdetector_event(self->detector, self->id, new_code);
    }

    // as long as we don't have a communications failure...
    if (reason != AVI_REASON_DEVICE_COMMUNICATIONS_FAILURE) {
        // get the reader mode
        int mode = drivercfg_mode(self->drivercfg);

        // create a mode request message
        AviModeRequest_Msg mr = {
            uwTxId: AVI_MODE_REQUEST,
            uwRequestedMode: mode? mode: params_mode(self->params),
        };

        // send the message to the reader driver
        reader_send(self, &mr, sizeof mr);

        // create a request realtime transactions message
        AviGeneric_Msg rrt = {
            uwTxId: AVI_REQUEST_REALTIME_TRANSACTIONS,
        };

        // send the message to the reader driver
        reader_send(self, &rrt, sizeof rrt);
    }
}

// handle command failure
void
reader_cmd_failed(
    reader_t* self,
    const char* cmd,
    unsigned txId,
    unsigned reason,
    zloop_t* reactor
){
    // log the failure
    zsys_notice("[%s]: TxId %u failed, reason %u (%s): cmd was %s",
          self->id, txId, reason, lookup(s_failure_reasons, reason),
          cmd);

    // if we are reporting faults, and we are faulting on command failures
    msec_t clear_time = params_clear_fault(self->params);
    if (self->reportFaults && clear_time) {
        // if the fault timer is already running
        if (self->faultTimer >= 0) {
            // stop the current timer
            zloop_timer_end(reactor, self->faultTimer);
        }
        else {
            // otherwise report the fault
            tagdetector_send_fault_zc(self->detector, self->id,
                  "FAULT_DETECTED", "A.01");
        }

        // start the timer to clear the fault
        self->faultTimer = zloop_timer(reactor, clear_time, 1,
              s_clear_cmd_failure, self);
    }
}

// handle a correlated tag
void
reader_correlated(
    reader_t* self,
    int seen
){
    // store the current state code
    int old_code = s_state_code(self);

    // if we are reporting faults, and the correlated unseen warning is enabled
    int warn_threshold = params_warn_correlated_unseen(self->params);
    if (self->reportFaults && warn_threshold) {
        // if the correlated tag was not seen by this reader
        if (!seen) {
            // increment the correlated unseen count
            if (++self->correlatedUnseen == warn_threshold) {
                // the threshold has just been reached, so log a message
                zsys_info("[%s]: Reached %d consecutive unseen "
                      "correlated tags", self->id, warn_threshold);

                // and report the fault
                tagdetector_send_fault_zc(self->detector, self->id,
                      "FAULT_DETECTED", "A.02");
            }
        }
        else {
            // the tag was seen - check if the fault had been triggered
            if (self->correlatedUnseen >= warn_threshold) {
                // it had, so clear the fault
                tagdetector_send_fault_zc(self->detector, self->id,
                      "FAULT_CLEARED", "A.02");
            }

            // reset the correlated unseen count
            self->correlatedUnseen = 0;
        }
    }

    // if we are reporting faults, and the state code has changed
    int new_code = s_state_code(self);
    if (self->reportFaults && new_code != old_code) {
        // send reader state
        tagdetector_event(self->detector, self->id, new_code);
    }
}
