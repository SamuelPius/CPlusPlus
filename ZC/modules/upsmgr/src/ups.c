/**
 * ups.c        A UPS unit.
 *
 *  Created on: 25-Oct-2022
 *      Author: procters
 */

#include "zcphase2.h"

#include "ups.h"


/****
  Constants
 */

// structure to hold information about fault codes
struct _codes {
    const char*     present;            // error code for fault present
    const char*     cleared;            // error code for fault cleared
};

// fault codes which we're interested in
static const struct _codes UPS_FAULTS[] = {
    { "0x0107",  "0x0108" },            // battery power too low
    { "0x0109",  "0x010A" },            // on battery power
    { "0x010F",  "0x0110" },            // battery power low
    { "0x0114",  "0x0115" },            // output power off
    { "0x012A",  "0x012B" },            // battery charger fault
    { "0x0165",  "0x0166" },            // inverter fault
    { "0x0201",  "0x0202" },            // power module fault
    { "0x020F",  "0x0210" },            // input problem prevents bypass
    { "0x0215",  "0x0216" },            // bypass due to hardware fault
    { "0x0217",  "0x0218" },            // bypass due to overload
    { "0x0A11",  "0x0A12" },            // parallel bus comm fault 1
    { "0x0A13",  "0x0A14" },            // parallel bus comm fault 2
    { "0x0A21",  "0x0A22" },            // parallel config fault
};

// number of interesting fault codes
#define NUM_UPS_FAULTS   (sizeof(UPS_FAULTS) / sizeof(struct _codes))


/****
  Data structures
 */

// the class
struct _ups {
    const char*     id;                 // the ID of the unit
    uint64_t        state;              // the current UPS state
    void*           clearTickets[NUM_UPS_FAULTS];
                                        // if fault active, the ticket
                                        //   which will autoclear it
    zsock_t*        pipe;               // pipe to the application
};

// structure to hold information about a fault
struct _fault {
    unsigned        idx;               // the fault index
    ups_t*          self;              // this UPS unit
};


/****
  Helpers
 */

// update fault state
static void
s_update(
    ups_t* self,
    uint64_t old_state,
    const char* fault_code
){
    // log the change
    zsys_info("[" MODULE_NAME "]: %s: State changed from 0x%04X to "
          "0x%04X", self->id, old_state, self->state);

    // report the fault - don't send the "0x" at the start of the code
    zsock_send(self->pipe, "ssss8s",
          self->state > old_state? "FAULT_DETECTED": "FAULT_CLEARED",
          "-", self->id, fault_code + 2, zclock_time(), "APC");

    // if we are changing to or from a normal state
    if (!old_state || !self->state) {
        // send a LOCEVENT message to the application
        zsock_send(self->pipe, "sss", "LOCEVENT", self->id,
              self->state? STATE_FAIL: STATE_OK);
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
    (void)timer_id;
    (void)reactor;

    // check if the fault has already cleared
    struct _fault* fault = arg;
    ups_t* self = fault->self;
    unsigned idx = fault->idx;
    uint64_t bit = (uint64_t)1 << idx;
    if (self->state & bit) {
        // we need to clear the fault - remember the old state
        uint64_t old_state = self->state;

        // clear the fault
        zsys_info("[" MODULE_NAME "]: %s: Fault %s expired, clearing "
              "bit 0x%04X", self->id, UPS_FAULTS[idx].present, bit);
        self->state &= ~bit;

        // if there was a change in state
        if (self->state != old_state) {
            // update the fault state
            s_update(self, old_state, UPS_FAULTS[idx].present);
        }
    }

    // free the fault data
    free(fault);

    // remove the record of this ticket
    self->clearTickets[idx] = NULL;

    // return successfully
    return 0;
}


/****
  Implementation
 */

// constructor
ups_t*
ups_new(
    const char* id
){
    // allocate storage
    ups_t* self = zmalloc(sizeof(ups_t));
    assert(self);

    // store the unit ID
    self->id = id;

    // return the new object
    return self;
}

// destructor
void
ups_destroy(
    ups_t** p_self
){
    ups_t* self = *p_self;
    if (self) {
        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// access the UPS unit ID
const char*
ups_id(
    ups_t* self
){
    return self->id;
}

// set the pipe to the application
void
ups_set_pipe(
    ups_t* self,
    zsock_t* pipe
){
    self->pipe = pipe;
}

// process UPS log file data
void
ups_process(
    ups_t* self,
    const char* data,
    zloop_t* reactor
){
    // remember the current state
    uint64_t old_state = self->state;

    // check for known messages
    bool found = false;
    unsigned idx = 0;
    while (idx < NUM_UPS_FAULTS && !found) {
        // check for a fault present message
        const char* p = strstr(data, UPS_FAULTS[idx].present);
        if (p) {
            // log the fault message and record the fault
            uint64_t bit = (uint64_t)1 << idx;
            zsys_notice("[" MODULE_NAME "]: %s: %.*s", self->id,
                  p - data - 2, data);
            self->state |= bit;

            // if we already have a ticket to clear this fault
            void* ticket = self->clearTickets[idx];
            if (ticket) {
                // simply reset the ticket
                zloop_ticket_reset(reactor, ticket);
            }
            else {
                // create a ticket to clear the fault
                struct _fault* fault = zmalloc(sizeof(struct _fault));
                assert(fault);
                fault->idx = idx;
                fault->self = self;
                self->clearTickets[idx] = zloop_ticket(reactor, s_clear, fault);
            }

            // break out of the loop
            found = true;
        }

        // else if no fault message
        else {
            // check for a clear message
            p = strstr(data, UPS_FAULTS[idx].cleared);
            if (p) {
                // log the clear message and clear the fault
                zsys_notice("[" MODULE_NAME "]: %s: %.*s", self->id,
                      p - data - 2, data);
                self->state &= ~((uint64_t)1 << idx);

                // break out of the loop
                found = true;
            }
        }

        // if not found yet, move to the next fault
        if (!found)
            ++idx;
    }

    // if there was a change in state
    if (self->state != old_state) {
        // update the fault state
        s_update(self, old_state, UPS_FAULTS[idx].present);
    }
}
