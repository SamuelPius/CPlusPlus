/**
 * rdrclient.c  Reader driver client.
 *
 *  Created on: 14-Jul-2019
 *      Author: procters
 */

#include "zcphase2.h"

#include "cs.h"
#include "m6drv/mpi6000_client.h"

#include "params.h"
#include "rdrclient.h"
#include "reader.h"
#include "readers.h"
#include "sockaddr.h"
#include "udp.h"
#include "ztable.h"


/****
  Constants
 */

// receive buffer size
#define BUFFER_SIZE                 1024


/****
  Data structures
 */

// the class definition
struct _rdrclient {
    params_t*       params;                 // the module parameters
    readers_t*      readers;                // the readers
    char            buffer[BUFFER_SIZE];    // the receive buffer
    ztable_t*       handlers;               // the collection of handlers
    zhashx_t*       buffering;              // readers with buffered tags
    bool            polling;                // polling the client socket?
};

// message handler function signature
typedef void (dgramhandler_fn)(
    rdrclient_t* self,
    reader_t* reader,
    const void* data,
    zloop_t* reactor
);


/****
  Helpers
 */

// convert a TimeAndDate structure to time in millseconds
static msec_t
s_convert_timestamp(
    rdrclient_t* self,
    TimeAndDate td
){
    // create the broken-down time
    zsys_debug("[%s]: Received TimeAndDate value: "
          "%u %u %u %u %u %u %u", params_name(self->params),
          td.ucHour, td.ucMinute, td.ucSecond, td.ucHundredths,
          td.ucMonth, td.ucDay, td.ucYear);
    struct tm tm = {
        tm_year: td.ucYear + 100,  /* Year - 1900 */
        tm_mon: td.ucMonth - 1,    /* Month (0-11) */
        tm_mday: td.ucDay,         /* Day of the month (1-31) */
        tm_hour: td.ucHour,
        tm_min: td.ucMinute,
        tm_sec: td.ucSecond,
        tm_isdst: 0,
    };

    // convert time to seconds
    time_t ts = mktime(&tm);
    msec_t now = zclock_time();
    if (ts < 0) {
        // unable to convert time - use the current time instead
        zsys_notice("[%s]: Unable to interpret TimeAndDate value: "
              "%u %u %u %u %u %u %u", params_name(self->params),
              td.ucHour, td.ucMinute, td.ucSecond, td.ucHundredths,
              td.ucMonth, td.ucDay, td.ucYear);
        return now;
    }

    // convert to milliseconds
    msec_t timestamp = ts * 1000 + td.ucHundredths * 10;

    // sanity check to make sure the reader timestamp is believeable -
    // must be no later than the current time (but allow for rounding),
    // and no earlier than params_max_tag_age() ago
    bool override = false;
    if ((timestamp - 10) > now) {
        // tag timestamp is in the future - override it
        zsys_info("[%s]: Tag timestamp %u %u %u %u %u %u %u is "
              "in the future; ignoring", params_name(self->params),
              td.ucHour, td.ucMinute, td.ucSecond, td.ucHundredths,
              td.ucMonth, td.ucDay, td.ucYear);
        override = true;
    }
    else if (timestamp < (now - params_max_tag_age(self->params))) {
        // tag timestamp is too old - override it
        zsys_info("[%s]: Tag timestamp %u %u %u %u %u %u %u is more than "
              "%d minutes old; ignoring", params_name(self->params),
              td.ucHour, td.ucMinute, td.ucSecond, td.ucHundredths,
              td.ucMonth, td.ucDay, td.ucYear,
              params_max_tag_age(self->params) / (60 * 1000));
        override = true;
    }

    // return the tag timestamp, or the current time if overriding
    return override? now: timestamp;
}

// receive a message from a reader
static int
s_recv(
    zloop_t* reactor,
    zmq_pollitem_t* item,
    void* arg
){
    // receive the datagram
    rdrclient_t* self = arg;
    sockaddr_t src;
    socklen_t srclen = sizeof src;
    reader_t* reader = NULL;
    if (recvfrom(item->fd, self->buffer, BUFFER_SIZE, 0,
          (struct sockaddr*)&src, &srclen) < 0) {
        // log the failed read
        zsys_notice("[%s]: Read failed: %m", params_name(self->params));
    }
    else {
        // find the reader from which the message originated
        int port = sockaddr_port(&src);
        reader = readers_find_by_port(self->readers, port);
        if (!reader) {
            // reader not found
            zsys_notice("[%s]: Ignoring message from unknown port %ld",
                  params_name(self->params), port);
        }
    }

    // if we found the reader
    if (reader) {
        // get the message type and find the relevant handler
        intptr_t type = *(UWORD*)self->buffer;
        dgramhandler_fn* handler = ztable_find(self->handlers, type);
        if (handler) {
            // handle the message
            (*handler)(self, reader, self->buffer, reactor);
        }
        else {
            // log the unhandled message
            zsys_notice("[%s]: No handler for message type %ld",
                  reader_id(reader), type);
        }
    }

    // return successfully
    return 0;
}

// request the next buffered tag from a reader
static int
s_next_buffered(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)reactor;
    (void)timer_id;

    // request the next buffered tag
    reader_t* reader = arg;
    reader_next_buffered(reader);

    // return successfully
    return 0;
}

// handle SeGo streamlined read response
static void
s_response(
    rdrclient_t* self,
    reader_t* reader,
    const void* data,
    zloop_t* reactor
){
    // unused parameters
    (void)reactor;

    // process the tag
    const AviSeGoTagData_Msg* msg = data;
    tagid_t tag = be64toh(*(uint64_t*)msg->ucTagId);
    msec_t timestamp = s_convert_timestamp(self, msg->TimeStamp);
    reader_new_tag(reader, tag, timestamp);
}

// handle SeGo seen frame counter report
static void
s_frame_count(
    rdrclient_t* self,
    reader_t* reader,
    const void* data,
    zloop_t* reactor
){
    // unused parameters
    (void)self;
    (void)reactor;

    // update tag seen count for the reader
    const AviSeenFrameCounterReport_Msg* msg = data;
    reader_tag_seen(reader, msg->uwSeenCount);
}

// handle buffered transactions report
static void
s_buf_trxns(
    rdrclient_t* self,
    reader_t* reader,
    const void* data,
    zloop_t* reactor
){
    // unused parameters
    (void)reactor;

    // drain the buffered tags
    const AviBufferedTransactionsReport_Msg* msg = data;
    if (reader_drain(reader, msg->ulNumberOfTransactions,
          msg->bBufferingInProgress)) {
        // all tags drained - remove the reader from the buffering set
        zhashx_delete(self->buffering, reader_id(reader));
    }
    else {
        // make sure the reader is in the buffering set
        zhashx_insert(self->buffering, reader_id(reader), reader);
    }
}

// handle SeGo streamlined read response buffered
static void
s_response_buf(
    rdrclient_t* self,
    reader_t* reader,
    const void* data,
    zloop_t* reactor
){
    // get the buffered tag
    const char* id = reader_id(reader);
    const AviSeGoTagData_Msg* msg = data;
    tagid_t tag = be64toh(*(uint64_t*)msg->ucTagId);
    TimeAndDate timestamp = msg->TimeStamp;
    zsys_info("[%s]: Received buffered tag <%016llX>", id, tag);

    // flush the buffered tag
    reader_flush_buffered(reader, tag, s_convert_timestamp(self, timestamp));

    // receive the next buffered tag after a short delay, to ensure we
    // don't end up with more than 100 transactions within a second,
    // which would mess up tick number
    int num_buffering = zhashx_size(self->buffering);
    msec_t delay = params_buffered_tag_interval(self->params) * num_buffering;
    zsys_debug("[%s]: %d readers with buffered tags; requesting "
          "next tag in %dms", id, num_buffering, delay);
    zloop_timer(reactor, delay, 1, s_next_buffered, reader);
}

// handle command failure report
static void
s_cmd_failure(
    rdrclient_t* self,
    reader_t* reader,
    const void* data,
    zloop_t* reactor
){
    // unused parameters
    (void)self;
    (void)reactor;

    // extract the failed command message from the response
    const AviCommandFailureReport_Msg* msg = data;
    zframe_t* frame = zframe_new(msg->ucMessageBody, msg->uwMessageByteCount);
    char* cmd = zframe_strhex(frame);
    zframe_destroy(&frame);

    // process the command failure
    reader_cmd_failed(reader, cmd,  msg->uwFailedTxId,
          msg->uwFailureReason, reactor);

    // free the command string
    zstr_free(&cmd);
}

// handle device status
static void
s_device_stat(
    rdrclient_t* self,
    reader_t* reader,
    const void* data,
    zloop_t* reactor
){
    // unused parameters
    (void)self;
    (void)reactor;

    // report the reader status
    const AviDeviceStatus_Msg* msg = data;
    reader_status(reader, msg->ucStatus, msg->ucReason);
}


/****
  Implementation
 */

// constructor
rdrclient_t*
rdrclient_new(
    params_t* params,
    readers_t* readers
){
    // allocate storage
    rdrclient_t* self = zmalloc(sizeof(rdrclient_t));
    assert(self);

    // store the readers and module parameters
    self->readers = readers;
    self->params = params;

    // create the collection of handlers
    self->handlers = ztable_new();
    assert(self->handlers);
    ztable_add(self->handlers,
          AVI_SEGO_STREAMLINED_READ_RESPONSE,          s_response);
    ztable_add(self->handlers,
          AVI_SEGO_SEEN_FRAME_COUNTER_REPORT,          s_frame_count);
    ztable_add(self->handlers,
          AVI_BUFFERED_TRANSACTIONS_REPORT,            s_buf_trxns);
    ztable_add(self->handlers,
          AVI_SEGO_STREAMLINED_READ_RESPONSE_BUFFERED, s_response_buf);
    ztable_add(self->handlers,
          AVI_COMMAND_FAILURE_REPORT,                  s_cmd_failure);
    ztable_add(self->handlers,
          AVI_DEVICE_STATUS,                           s_device_stat);

    // create the container for the set of buffering readers
    self->buffering = zhashx_new();
    assert(self->buffering);

    // return the new object
    return self;
}

// destructor
void
rdrclient_destroy(
    rdrclient_t** p_self
){
    rdrclient_t* self = *p_self;
    if (self) {
        // destroy the handlers
        zhashx_destroy(&self->handlers);

        // destroy the container for the set of buffering readers
        zhashx_destroy(&self->buffering);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// start polling a socket
void
rdrclient_poll(
    rdrclient_t* self,
    zmq_pollitem_t* item,
    zloop_t* reactor
){
    // if we are not polling yet
    if (!self->polling) {
        // poll the client socket
        zloop_poller(reactor, item, s_recv, self);

        // remember that we are now polling
        self->polling = true;
    }
}
