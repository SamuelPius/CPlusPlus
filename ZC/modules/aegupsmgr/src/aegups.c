/**
 * aegups.c     An AEG UPS unit.
 *
 *  Created on: 30-Sep-2024
 *      Author: procters
 */

#include "zcphase2.h"

#include "aegups.h"
#include "ztable.h"


/****
  Constants
 */

// the UPS vendor name
#define VENDOR              "AEG"

// event which indicates that the UPS manager is restarting
#define RESTART_EVENT       2


/****
  Data structures
 */

// the class
struct _aegups {
    char*           id;                 // the ID of the unit
    uint64_t        state;              // the current UPS state
    ztable_t*       faults;             // current active faults
    zsock_t*        pipe;               // pipe to the application
};

// structure to hold information about a fault
struct _fault {
    aegups_t*       self;              // the UPS unit
    unsigned        code;              // the fault code
    void*           ticket;            // the auto-clear timer ticket
    zloop_t*        reactor;           // the reactor
};


/****
  Helpers
 */

// destroy a fault record
static void
s_fault_destroy(
    struct _fault** p_self
){
    struct _fault* self = *p_self;
    if (self) {
        // cancel the timer
        zloop_ticket_delete(self->reactor, self->ticket);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// clear a fault
static int
s_clear(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)reactor;
    (void)timer_id;

    // check if the fault has already cleared
    struct _fault* fault = arg;
    aegups_t* self = fault->self;
    unsigned code = fault->code;

    // report fault clearance
    zsys_notice("[" MODULE_NAME "]: %s: Fault " VENDOR ".%02u expired",
          self->id, code);
    zsock_send(self->pipe, "sss48s", "FAULT_CLEARED", "-",
          self->id, code, zclock_time(), VENDOR);

    // destroy the fault record
    ztable_delete(self->faults, code);

    // return successfully
    return 0;
}


/****
  Implementation
 */

// constructor
aegups_t*
aegups_new(
    const char* id,
    zsock_t* pipe
){
    // allocate storage
    aegups_t* self = zmalloc(sizeof(aegups_t));
    assert(self);

    // store the unit ID and the pipe to the application
    self->id = strdup(id);
    self->pipe = pipe;

    // create the table to store active fault records
    self->faults = ztable_new();
    assert(self->faults);
    zhashx_set_destructor(self->faults, (zhashx_destructor_fn*)s_fault_destroy);

    // return the new object
    return self;
}

// destructor
void
aegups_destroy(
    aegups_t** p_self
){
    aegups_t* self = *p_self;
    if (self) {
        // destroy the fault records
        ztable_destroy(&self->faults);

        // free the unit ID
        zstr_free(&self->id);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// process a UPS log file message
void
aegups_process(
    aegups_t* self,
    const char* msg,
    zloop_t* reactor
){
    // find the fault data - ignore if none
    const char* data = strstr(msg, VENDOR);
    if (!data)
        return;

    // find the numerical fault code and whether it's a new fault or a clear
    unsigned code;
    char type[6];
    if (sscanf(data, VENDOR ".%u %5s", &code, type) != 2) {
        // format is not as expected
        zsys_notice("[" MODULE_NAME "]: %s: Malformed fault message", self->id);
        return;
    }

    // if this is a restart event
    if (code == RESTART_EVENT) {
        // iterate through the active fault records
        struct _fault* fault = zhashx_first(self->faults);
        while (fault) {
            // clear the fault
            zsys_notice("[" MODULE_NAME "]: %s: Clearing fault " VENDOR
                  ".%02u due to manager restart", self->id, fault->code);
            zsock_send(self->pipe, "sss48s", "FAULT_CLEARED", "-",
                  self->id, fault->code, zclock_time(), VENDOR);

            // move to the next fault record
            fault = zhashx_next(self->faults);
        }

        // clear the stored fault records
        zhashx_purge(self->faults);
    }

    // if it's a fault
    if (strcasecmp(type, "fault") == 0) {
        // if we don't have a record of the fault yet
        struct _fault* fault = ztable_find(self->faults, code);
        if (!fault) {
            // report the new fault
            zsys_notice("[" MODULE_NAME "]: %s: Fault " VENDOR ".%02u "
                  "detected", self->id, code);
            zsock_send(self->pipe, "sss48s", "FAULT_DETECTED", "-",
                  self->id, code, zclock_time(), VENDOR);

            // create a ticket to clear the fault and store the fault record
            fault = zmalloc(sizeof(struct _fault));
            assert(fault);
            fault->self = self;
            fault->code = code;
            fault->ticket = zloop_ticket(reactor, s_clear, fault);
            fault->reactor = reactor;
            ztable_add(self->faults, code, fault);
        }
        else {
            // existing fault - simply reset the ticket
            zsys_info("[" MODULE_NAME "]: %s: Fault " VENDOR ".%02u "
                  "still exists", self->id, code);
            zloop_ticket_reset(reactor, fault->ticket);
        }
    }
    else if (strcasecmp(type, "clear") == 0) {
        // if we have a record of the fault
        struct _fault* fault = ztable_find(self->faults, code);
        if (fault) {
            // report fault clearance
            zsys_notice("[" MODULE_NAME "]: %s: Fault " VENDOR ".%02u "
                  "cleared", self->id, code);
            zsock_send(self->pipe, "sss48s", "FAULT_CLEARED", "-",
                  self->id, code, zclock_time(), VENDOR);

            // destroy the fault record
            ztable_delete(self->faults, code);
        }
    }
    else {
        // unexpected message type
        zsys_notice("[" MODULE_NAME "]: %s: Unexpected message type '%s'",
              self->id, type);
    }
}
