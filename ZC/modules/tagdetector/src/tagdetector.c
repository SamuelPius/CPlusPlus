/**
 * tagdetector.c        Tag detector module.
 *
 *  Created on: 27-Mar-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "cs.h"
#include "m6drv/mpi6000_client.h"

#include "checker.h"
#include "event.h"
#include "handler.h"
#include "modulectx.h"
#include "params.h"
#include "rdrclient.h"
#include "reader.h"
#include "readers.h"
#include "router.h"
#include "tag.h"
#include "tagdetector.h"
#include "udp.h"
#include "zset.h"


/****
  Data structures
 */

// the class definition
struct _tagdetector {
    params_t*       params;     // the module parameters
    udp_t*          sock;       // the reader client socket
    zsock_t*        pipe;       // the pipe to the application
    readers_t*      readers;    // the readers
    rdrclient_t*    client;     // the reader driver client
    ztable_t*       tags;       // the recently seen tags
    zset_t*         blacklist;  // the blacklist
    checker_t*      checker;    // the tag number checker
};


/****
  Helpers
 */

// deactivate a tag
static void
s_deactivate_tag(
    tagdetector_t* self,
    tagid_t id
){
    // store the tag as inactive, replacing the active tag if present
    ztable_update(self->tags, id, tag_inactive(id));
}

// check and attempt to correct a tag number
static bool
s_check_and_correct(
    tagdetector_t* self,
    tagid_t* tag,
    lane_id_t lane
){
    // check the initial tag number and try to fix if invalid
    const tagid_t PREFIX_MASK = 0xFFFFFFFF00000000;
    const tagid_t SALIK_PREFIX = 0x0100DB0000000000;
    tagid_t corrected = *tag;
    bool valid = checker_check_and_fix(self->checker, &corrected);
    if (!valid || ((corrected & PREFIX_MASK) != SALIK_PREFIX)) {
        // the tag number is not correctable - check the original prefix
        if ((*tag & PREFIX_MASK) == SALIK_PREFIX) {
            // prefix was already correct - nothing we can do
            valid = false;
        }
        else {
            // prefix is incorrect - fix it
            corrected = (*tag & ~PREFIX_MASK) | SALIK_PREFIX;
            zsys_debug("[Reader%02d]: Correcting tag prefix, from "
                  "<%016llX> to <%016llX>", lane, *tag, corrected);

            // check the new tag number
            valid = checker_check(self->checker, corrected);
        }
    }

    // if the number is still invalid
    if (!valid) {
        // give up
        zsys_info("[Reader%02d]: Tag <%016llX> invalid and uncorrectable",
              lane, *tag);
    }

    // else if the number was corrected
    else if (corrected != *tag) {
        // log the correction and update the tag number
        zsys_info("[Reader%02d]: Corrected invalid tag <%016llX> to "
              "<%016llX>", lane, *tag, corrected);
        *tag = corrected;
    }

    // return the result
    return valid;
}

// verify a tag number
static bool
s_verify_tag(
    tagdetector_t* self,
    tagid_t* tag,
    lane_id_t lane
){
    // if error correction is enabled, check and correct the tag number
    if (params_error_correction(self->params))
        return s_check_and_correct(self, tag, lane);

    // error correction is disabled, so just check the tag number
    const tagid_t PREFIX_MASK = 0xFFFFFFFF00000000;
    const tagid_t SALIK_PREFIX = 0x0100DB0000000000;
    return ((*tag & PREFIX_MASK) == SALIK_PREFIX) &&
          checker_check(self->checker, *tag);
}

// get the seen count of a tag in a specified lane
static int
s_seen_count(
    tagdetector_t* self,
    tagid_t id,
    lane_id_t lane
){
    // find the tag - return zero if not found or inactive
    tag_t* tag = ztable_find(self->tags, id);
    if (!tag || !tag_active(tag))
        return 0;

    // find the reader position
    int position = readers_position(self->readers, lane);

    // return the seen count at the reader position
    return tag_seen_count(tag, position);
}

// find active tags within a specified max distance of a reader
static zlistx_t*
s_find(
    tagdetector_t* self,
    lane_id_t lane,
    double max_distance
){
    // create a container for the tags
    zlistx_t* tags = zlistx_new();
    assert(tags);

    // get the position of the reader
    int position = readers_position(self->readers, lane);
    zsys_debug("[" MODULE_NAME "]: ---- tagdetector_find ----");
    zsys_debug("[" MODULE_NAME "]: Searching %d tags, within %.1f of "
          "lane %d", zhashx_size(self->tags), max_distance, lane);

    // iterate through the tags
    tag_t* tag = zhashx_first(self->tags);
    while (tag) {
        // if the tag is active
        if (tag_active(tag)) {
            // check distance of tag's CoG from reader position
            double distance = fabs(tag_cog(tag) - position) / 2.0;
            zsys_debug("[" MODULE_NAME "]:   Tag <%016llX> CoG is "
                  "%.2f, distance is %.2f", tag_id(tag),
                  tag_cog(tag) / 2.0, distance);
            if (distance <= max_distance) {
                // within the range, so add the tag to the list
                zlistx_add_end(tags, tag);
            }
        }
        else {
            zsys_debug("[" MODULE_NAME "]:   Tag <%016llX> is inactive",
                  tag_id(tag));
        }

        // move to the next tag
        tag = zhashx_next(self->tags);
    }

    // return the list of proximal tags
    zsys_debug("[" MODULE_NAME "]: ---- end of tagdetector_find ----");
    return tags;
}

// find the oldest tag in a list
static tag_t*
s_oldest(
    zlistx_t* tags
){
    // find the oldest tag
    tag_t* oldest = NULL;
    msec_t oldest_age;
    tag_t* tag = zlistx_first(tags);
    while (tag) {
        // if the tag is older than the oldest so far
        msec_t age = zclock_time() - tag_first_seen(tag);
        if (!oldest || age > oldest_age) {
            // this is the oldest so far
            oldest = tag;
            oldest_age = age;
        }

        // move to the next tag
        tag = zlistx_next(tags);
    }

    // return the oldest tag
    return oldest;
}

// correlate a tag with a vehicle
static void
s_correlate(
    tagdetector_t* self,
    lane_id_t lane,
    trxnid_t* trxn_id,
    tagid_t tag
){
    // send out the correlation result
    if (zsock_send(self->pipe, "ssib8", "PARENT", "CORRELATION", lane,
          trxn_id, sizeof *trxn_id, tag) < 0) {
        zsys_warning("[" MODULE_NAME "]: Failed to send correlation result");
    }

    // if we correlated a tag
    if (tag) {
        // deactivate it
        s_deactivate_tag(self, tag);
    }
}

// flush a tag
static void
s_flush(
    tagdetector_t* self,
    tagid_t tag,
    lane_id_t lane,
    msec_t timestamp,
    flushtype_t type
){
    // create the tag flush event
    tagevt_t evt = {
        evt: { lane: lane, timestamp: timestamp, },
        tag: { id: tag, flushType: type, },
    };

    // send the tag flush event to the parent application
    zsock_send(self->pipe, "ssb", "PARENT", "FLUSHTAG", &evt, sizeof evt);

    // deactivate the tag
    s_deactivate_tag(self, tag);
}

// flush an active tag
static void
s_flush_active(
    tagdetector_t* self,
    tag_t* tag,
    flushtype_t type
){
    // find the best lane for the tag, and flush it
    lane_id_t lane = readers_nearest_lane(self->readers, tag_cog(tag));
    s_flush(self, tag_id(tag), lane, tag_detected(tag), type);
}

// flush old tags at EOV
static void
s_flush_eov(
    tagdetector_t* self,
    zlistx_t* tags,
    int speed
){
    // compute flush time
    int flush_time = (params_flush_distance(self->params) * 3600) / speed;

    // ensure flush time is no lower than the minimum
    if (flush_time < params_min_flush_age(self->params))
        flush_time = params_min_flush_age(self->params);

    // iterate through the tags
    tag_t* tag = zlistx_first(tags);
    while (tag) {
        // if we haven't seen the tag for so long that it can't be a match
        msec_t since = zclock_time() - tag_last_seen(tag);
        if (since > flush_time) {
            // flush the tag
            zsys_info("[" MODULE_NAME "]: Flushing tag <%016llX> "
                  "at EOV, not seen for %.2fs, CoG %.2f", tag_id(tag),
                  since / 1000.0, tag_cog(tag) / 2.0);
            s_flush_active(self, tag, FLUSH_EOV);

            // remove the tag from the list
            zlistx_detach_cur(tags);
        }

        // move to the next tag
        tag = zlistx_next(tags);
    }
}

// check for an existing tag
static tag_t*
s_existing_tag(
    tagdetector_t* self,
    tagid_t id,
    lane_id_t lane
){
    // check if we already know about the tag
    tag_t* tag = ztable_find(self->tags, id);
    if (tag) {
        // we know about the tag - check if it's active
        if (tag_active(tag)) {
            // tag is active, so update the seen count in the new lane
            int position = readers_position(self->readers, lane);
            tag_seen(tag, position, 1);
        }
        else {
            // inactive tag - ignore it
            zsys_debug("[Reader%02d]: Tag <%016llX> recently seen - "
                  "ignoring", lane, id);
        }
    }

    // return the tag
    return tag;
}

// check for a usable tag number
static bool
s_usable_tag(
    tagdetector_t* self,
    tagid_t* id,
    lane_id_t lane,
    msec_t timestamp
){
    // check for an invalid tag number
    if (!s_verify_tag(self, id, lane)) {
        // invalid - flush it
        zsys_info("[Reader%02d]: Flushing invalid tag <%016llX>", lane, *id);
        s_flush(self, *id, lane, timestamp, FLUSH_INVALID);
        return false;
    }

    // check for a blacklisted tag number
    if (self->blacklist && zset_contains(self->blacklist, *id)) {
        // blacklisted - flush it
        zsys_info("[Reader%02d]: Flushing blacklisted tag <%016llX>",
              lane, *id);
        s_flush(self, *id, lane, timestamp, FLUSH_BLACKLISTED);
        return false;
    }

    // the tag is usable
    return true;
}

// start of vehicle
static void
s_sov(
    void* arg,
    event_t* event
){
    // receive the transaction ID and lane
    char* lane_str = zmsg_popstr(event_msg(event));
    zframe_t* id_frame = zmsg_pop(event_msg(event));
    if (!lane_str || !id_frame) {
        // malformed message
        event_set_error(event, "Malformed SOV message");
        return;
    }

    // find the reader
    tagdetector_t* self = arg;
    lane_id_t lane = atoi(lane_str);
    reader_t* reader = readers_find(self->readers, lane);
    if (reader) {
        // inform the reader of the start-of-vehicle
        trxnid_t* id = (void*)zframe_data(id_frame);
        reader_sov(reader, id, event_reactor(event));
    }
    else {
        // invalid lane ID
        zsys_warning("[" MODULE_NAME "]: No reader for SOV in lane %d", lane);
        event_set_error(event, "Invalid lane ID");
    }

    // destroy the received data
    zstr_free(&lane_str);
    zframe_destroy(&id_frame);
}

// end of vehicle
static void
s_eov(
    void* arg,
    event_t* event
){
    // receive the trip data
    zframe_t* frame = zmsg_pop(event_msg(event));
    if (!frame) {
        // malformed message
        event_set_error(event, "Malformed EOV message");
        return;
    }

    // find the reader
    tagdetector_t* self = arg;
    trxn_t* trxn = (void*)zframe_data(frame);
    lane_id_t lane = trxn->lane;
    reader_t* reader = readers_find(self->readers, lane);
    if (reader) {
        // inform the reader of the end-of-vehicle
        reader_eov(reader, trxn->speed, event_reactor(event));
    }
    else {
        // invalid lane ID
        zsys_warning("[" MODULE_NAME "]: No reader for EOV in lane %d", lane);
        event_set_error(event, "Invalid lane ID");
    }

    // destroy the received data
    zframe_destroy(&frame);
}

// handle a blacklist message
static void
s_blacklist(
    void* receiver,
    event_t* event
){
    // receive the blacklist
    tagdetector_t* self = receiver;
    zframe_t* frame = zmsg_pop(event_msg(event));
    if (!frame) {
        event_set_error(event, "Malformed BLACKLIST message");
        return;
    }

    // unpack the new blacklist
    zset_t* blacklist = zset_unpack(frame);
    if (blacklist) {
        // replace the blacklist
        zsys_info("[" MODULE_NAME "]: Received the blacklist");
        zset_destroy(&self->blacklist);
        self->blacklist = blacklist;
    }
    else {
        // report failure to unpack blacklist
        zsys_notice("[" MODULE_NAME "]: Failed to unpack blacklist");
    }

    // destroy the received data
    zframe_destroy(&frame);
}

// handle a reset request
static void
s_reset(
    void* receiver,
    event_t* event
){
    // receive the lane ID
    tagdetector_t* self = receiver;
    reader_t* reader = NULL;
    char* lane_str = zmsg_popstr(event_msg(event));
    if (!lane_str) {
        // malformed message
        event_set_error(event, "Malformed RESET message");
    }
    else {
        // find the reader
        lane_id_t lane = atoi(lane_str);
        reader = readers_find(self->readers, lane);
        if (reader) {
            // reset the reader
            zsys_info("[Reader%02d]: Rebooting...", lane);
            AviGeneric_Msg msg = { uwTxId: AVI_RESET_READER };
            reader_send(reader, &msg, sizeof msg);
        }
        else {
            // invalid lane ID
            zsys_warning("[" MODULE_NAME "]: No reader to reset in "
                  "lane %d", lane);
            event_set_error(event, "Invalid lane ID");
        }
    }

    // destroy the received data
    zstr_free(&lane_str);
}

// purge tags
static int
s_purge(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)reactor;
    (void)timer_id;

    // iterate through the tags
    tagdetector_t* self = arg;
    tag_t* tag = zhashx_first(self->tags);
    while (tag) {
        // if we haven't seen the tag for a long time
        msec_t since = zclock_time() - tag_last_seen(tag);
        if (since > params_purge_period(self->params)) {
            // if the tag is still active
            if (tag_active(tag)) {
                // flush the tag
                zsys_info("[" MODULE_NAME "]: Flushing old tag "
                      "<%016llX>, not seen for %.2fs, CoG %.2f",
                      tag_id(tag), since / 1000.0, tag_cog(tag) / 2.0);
                s_flush_active(self, tag, FLUSH_MAXAGE);
            }
            else {
                // delete the inactive tag
                ztable_delete(self->tags, tag_id(tag));
            }
        }

        // move to the next tag
        tag = zhashx_next(self->tags);
    }

    // return successfully
    return 0;
}

// start reporting faults
static int
s_start_reporting_faults(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)reactor;
    (void)timer_id;

    // start reporting reader faults
    tagdetector_t* self = arg;
    zsys_notice("[" MODULE_NAME "]: Reporting faults");
    readers_start_reporting_faults(self->readers);

    // return successfully
    return 0;
}


/****
  Implementation
 */

// constructor
tagdetector_t*
tagdetector_new(
    modulectx_t* ctx
){
    // set the module name
    modulectx_set_name(ctx, MODULE_NAME);

    // read the parameters
    params_t* params = params_new(ctx);
    if (!params)
        return NULL;

    // create the client socket
    int port = params_client_port(params);
    udp_t* sock = udp_new(port);
    if (!sock) {
        zsys_warning("[" MODULE_NAME "]: Bind to UDP port %d failed: %m",
              port);
        return NULL;
    }

    // allocate storage
    tagdetector_t* self = zmalloc(sizeof(tagdetector_t));
    assert(self);

    // store the parameters and the client socket
    self->params = params;
    self->sock = sock;

    // create the readers
    self->readers = readers_new(self, params);
    if (!self->readers) {
        // reader creation failed - give up
        tagdetector_destroy(&self);
        return NULL;
    }

    // make a container for the tags
    self->tags = ztable_new();
    assert(self->tags);
    zhashx_set_destructor(self->tags, (zhashx_destructor_fn*)tag_destroy);

    // create the tag number checker
    self->checker = checker_new();
    assert(self->checker);

    // register for SOV, EOV, and RESET messages
    modulectx_register(ctx, "SOV");
    modulectx_register(ctx, "EOV");
    modulectx_register(ctx, "BLACKLIST");
    modulectx_register(ctx, "RESET");

    // return the new object
    return self;
}

// destructor
void
tagdetector_destroy(
    tagdetector_t** p_self
){
    tagdetector_t* self = *p_self;
    if (self) {
        // destroy the readers first, so we can shutdown via the client
        readers_destroy(&self->readers);

        // destroy the reader client
        rdrclient_destroy(&self->client);

        // destroy the tags
        ztable_destroy(&self->tags);

        // destroy the client socket
        udp_destroy(&self->sock);

        // destroy the tag number checker
        checker_destroy(&self->checker);

        // destroy the parameters
        params_destroy(&self->params);

        // destroy the blacklist
        zset_destroy(&self->blacklist);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the tag detector
int
tagdetector_run(
    tagdetector_t* self,
    zsock_t* pipe
){
    // store the pipe to the application
    self->pipe = pipe;

    // request the blacklist
    zsock_send(self->pipe, "s", "GETBLACKLIST");

    // create the reactor
    zloop_t* reactor = zloop_new();
    assert(reactor);

    // create the reader client
    self->client = rdrclient_new(self->params, self->readers);
    assert(self->client);

    // start polling the reader client socket
    zmq_pollitem_t item;
    item.socket = NULL;
    item.fd = *self->sock;
    item.events = ZMQ_POLLIN;
    rdrclient_poll(self->client, &item, reactor);

    // create the event router
    router_t* router = router_new();
    router_add(router, "SOV", handler_new(s_sov, self));
    router_add(router, "EOV", handler_new(s_eov, self));
    router_add(router, "BLACKLIST", handler_new(s_blacklist, self));
    router_add(router, "RESET", handler_new(s_reset, self));

    // if we have a valid, nonzero purge period
    int timer = -1;
    msec_t purge_period = params_purge_period(self->params);
    if (purge_period > 0) {
        // register a timer to purge old tags
        timer = zloop_timer(reactor, purge_period, 0, s_purge, self);
    }

    // create a timer to start reporting reader faults
    msec_t fault_timer = params_fault_timer(self->params);
    zloop_timer(reactor, fault_timer, 1, s_start_reporting_faults, self);

    // start receiving events from the pipe
    router_start(router, pipe, reactor);

    // start the reactor loop
    zloop_start(reactor);

    // stop the purge timer
    if (timer >= 0)
        zloop_timer_end(reactor, timer);

    // destroy the event router
    router_destroy(&router);

    // stop polling the client socket
    zloop_poller_end(reactor, &item);

    // destroy the reactor
    zloop_destroy(&reactor);

    // return successfully
    return 0;
}

// send a message to a reader driver
int
tagdetector_send(
    tagdetector_t* self,
    sockaddr_t* dst,
    const void* data,
    ssize_t len
){
    // loop while sending data
    int n;
    int rc = 0;
    const char* p = data;
    while (!rc && (n = sendto(*self->sock, p, len, 0,
          (const struct sockaddr*)dst, sizeof *dst)) != len) {
        // check whether we managed to write anything
        if (n > 0) {
            // skip past what we wrote
            p += n;
            len -= n;
        }
        else if (errno != EAGAIN && errno != EINTR) {
            // unrecoverable error
            rc = -1;
        }
    }

    // return the result code
    return rc;
}

// handle a new tag
void
tagdetector_new_tag(
    tagdetector_t* self,
    tagid_t id,
    lane_id_t lane,
    msec_t timestamp
){
    // check if we already know about the tag
    tag_t* tag = s_existing_tag(self, id, lane);
    if (tag && !tag_active(tag)) {
        // recently seen and already processed - ignore
        return;
    }

    // if this is a new but unusable tag
    if (!tag && !s_usable_tag(self, &id, lane, timestamp)) {
        // flushed unusable tag - we're done
        return;
    }

    // the tag is usable - report it
    zsys_info("[Reader%02d]: New tag <%016llX>", lane, id);
    zstr_sendm(self->pipe, "STATE");
    zstr_sendfm(self->pipe, "Reader%02d/Tag", lane);
    zstr_sendf(self->pipe, "%016lX/%ld", id, timestamp);

    // if it's a new tag
    if (!tag) {
        // create and store the tag
        int position = readers_position(self->readers, lane);
        ztable_add(self->tags, id, tag_new(id, position, timestamp));
    }
}

// handle a new buffered tag
void
tagdetector_new_buffered(
    tagdetector_t* self,
    tagid_t id,
    lane_id_t lane,
    msec_t timestamp
){
    // check if we already know about the tag
    if (!s_existing_tag(self, id, lane)) {
        // it's a new tag - check if it's usable
        if (s_usable_tag(self, &id, lane, timestamp)) {
            // this is a new, usable buffered tag - flush it
            zsys_info("[Reader%02d]: Flushing buffered tag <%016llX>",
                  lane, id);
            s_flush(self, id, lane, timestamp, FLUSH_BUFFERED);
        }
    }
}

// handle a seen tag
void
tagdetector_tag_seen(
    tagdetector_t* self,
    tagid_t id,
    lane_id_t lane,
    int count
){
    // find the tag
    tag_t* tag = ztable_find(self->tags, id);
    if (!tag) {
        // tag not found
        zsys_debug("[Reader%02d]: Tag <%016llX> not found", lane, id);
    }
    else if (!tag_active(tag)) {
        // recently seen but no longer active - ignore
        zsys_debug("[Reader%02d]: Tag <%016llX> recently seen - "
              "ignoring", lane, id);
    }
    else {
        // update the tag seen count in the relevant position
        int position = readers_position(self->readers, lane);
        count = tag_seen(tag, position, count);

        // report the updated seen count
        zsys_info("[Reader%02d]: Tag <%016llX> seen, count is %d",
              lane, id, count);
    }
}

// attempt timed correlation
bool
tagdetector_correlate_timed(
    tagdetector_t* self,
    lane_id_t lane,
    trxnid_t* trxn_id
){
    // find active tags close to the reader lane
    double max_distance = params_correlation_distance_timed(self->params);
    zlistx_t* tags = s_find(self, lane, max_distance);

    // find the oldest matching tag
    tag_t* tag = s_oldest(tags);
    if (tag) {
        // log the correlation information
        tagid_t id = tag_id(tag);
        int seen = s_seen_count(self, id, lane);
        zsys_info("[Reader%02d]: Correlated tag <%016llX>, seen count "
              "%d, CoG %.2f (timed correlation)", lane, id, seen,
              tag_cog(tag) / 2.0);

        // inform the reader of the seen count of the correlated tag
        reader_t* reader = readers_find(self->readers, lane);
        reader_correlated(reader, seen);

        // correlate the tag
        s_correlate(self, lane, trxn_id, id);
    }

    // destroy the list of tags
    zlistx_destroy(&tags);

    // return true if a tag was correlated
    return tag != NULL;
}

// correlate a tag at EOV
void
tagdetector_correlate(
    tagdetector_t* self,
    lane_id_t lane,
    trxnid_t* trxn_id,
    int speed
){
    // find active tags close to the reader lane
    double max_distance = params_correlation_distance(self->params);
    zlistx_t* tags = s_find(self, lane, max_distance);

    // flush any tags which are too old
    if (zlistx_size(tags) && speed >= params_min_flush_speed(self->params))
        s_flush_eov(self, tags, speed);

    // find the oldest remaining tag
    tag_t* tag = s_oldest(tags);

    // if we have a correlated tag
    tagid_t id = 0;
    if (tag) {
        // log the correlation information
        id = tag_id(tag);
        int seen = s_seen_count(self, id, lane);
        zsys_info("[Reader%02d]: Correlated tag <%016llX>, seen count "
              "%d, CoG %.2f", lane, id, seen, tag_cog(tag) / 2.0);

        // inform the reader of the seen count of the correlated tag
        reader_t* reader = readers_find(self->readers, lane);
        reader_correlated(reader, seen);
    }
    else {
        // else report the failed correlation
        zsys_info("[Reader%02d]: No matching tag", lane);
    }

    // send the correlation result
    s_correlate(self, lane, trxn_id, id);

    // destroy the list of tags
    zlistx_destroy(&tags);
}

// generate an event
void
tagdetector_event(
    tagdetector_t* self,
    const char* id,
    int state
){
    // send the event
    msec_t now = zclock_time();
    zsock_send(self->pipe, "ss8ss", "PARENT", "EVENT", now, id,
          state == STATECODE_OK? STATE_OK:
          state == STATECODE_ERRATIC? STATE_ERRATIC: STATE_FAIL);

    // send a state update
    const char* text = state == STATECODE_OK? "OK":
          state == STATECODE_ERRATIC? "Erratic": "Failed";
    zsys_notice("[%s]: %s", id, text);
    zstr_sendm(self->pipe, "STATE");
    zstr_sendm(self->pipe, id);
    zstr_sendf(self->pipe, "%s/%ld", text, now);
}

// send a numerical fault code
void
tagdetector_send_fault_code(
    tagdetector_t* self,
    const char* id,
    const char* type,
    int code
){
    // send the numerical fault code
    zsock_send(self->pipe, "sssi8s", "PARENT", type, id, code,
          zclock_time(), "AMTECH");
}

// send a ZC-defined fault
void
tagdetector_send_fault_zc(
    tagdetector_t* self,
    const char* id,
    const char* type,
    const char* fault
){
    // send it
    zsock_send(self->pipe, "ssss8s", "PARENT", type, id, fault,
          zclock_time(), "ZC");
}
