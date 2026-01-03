/**
 * jaimgr.c     JAI camera manager module.
 *
 *  Created on: 19-Jun-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "event.h"
#include "handler.h"
#include "jaimgr.h"
#include "modulectx.h"
#include "router.h"
#include "trigid.h"


/****
  Constants
 */

#define CFG_DSTDIR          "dst"           // destination path
#define CFG_RETENTION       "retention"     // retention period, ms
#define CFG_SELF_TRIGGER    "selfTrigger"   // trigger trips from images

#define DEFAULT_DSTDIR      "/data/archive" // default destination path
#define DEFAULT_RETENTION   12000           // default retention period


/****
  Data structures
 */

// the class
struct _jaimgr {
    const char*         site;           // the site ID
    zsock_t*            pipe;           // the pipe to the application
    const char*         dstDir;         // image destination directory
    zhashx_t*           images;         // images received from cameras
    msec_t              retention;      // image retention period, ms
    bool                selfTrigger;    // trigger trips from images
};

// structure to hold an image record
struct _img_record {
    const char*         key;            // the image key
    void*               data;           // the image data
    size_t              size;           // the image size
    void*               timer;          // the image expiry timer
    jaimgr_t*           mgr;            // reference to the manager
};


/****
  Helpers
 */

// destroy an image record
static void
s_img_record_destroy(
    void** item
){
    struct _img_record* self = *item;
    if (self) {
        // free the image data
        free(self->data);

        // free the record
        free(self);
        *item = NULL;
    }
}

// create a directory in the image archive (note: writes to timestr)
static char*
s_create_dir(
    jaimgr_t* self,
    char* timestr
){
    // the following defines the directory hierarchy within the archive
    // directory; each entry in the array corresponds to a level of
    // subdirectories whose names are formed from the given number of
    // characters of the filename. For example, { 8, 2, 2 } indicates a
    // top level of subdirectories whose names consist of the 8 date
    // characters, a second level of subdirectories named from the 2 hour
    // characters, and a third level named from the 2 minute characters.
    // The sequence is terminated by the value zero.
    const int s_dirlevels[] = { 8, 2, 2, 0 };

    // build the full path to the destination 
    char* dst = zsys_sprintf("%s/%s", self->dstDir, self->site);
    char* ptr = timestr;
    for (const int* size = s_dirlevels; *size; ++size) {
        // temporarily null-terminate the section, saving the old char
        char* end = ptr + *size;
        char saved = *end;
        *end = '\0';

        // append the directory to the destination path
        char* tmp = zsys_sprintf("%s/%s", dst, ptr);
        zstr_free(&dst);
        dst = tmp;

        // reinstate the saved character and move the pointer along
        *end = saved;
        ptr = end;
    }

    // make sure the destination directory exists
    if (zsys_dir_create(dst) < 0) {
        // failed to create the directory - clear the directory path
        zsys_warning("[" MODULE_NAME "]: Failed to create archive "
              "directory %s: %m", dst);
        zstr_free(&dst);
    }

    // return the result
    return dst;
}

// save an image in the archive
static int
s_save(
    jaimgr_t* self,
    laneevt_t* capture,
    camera_type_t type,
    trxnid_t* trxnid,
    int index,
    zloop_t* reactor
){
    // make sure we have a valid capture event
    if (capture->lane == LANE_NONE || !capture->timestamp)
        return -1;

    // convert the transaction timestamp to a string
    struct tm tm;
    char timestr[16];
    gmtime_r(&trxnid->timestamp, &tm);
    strftime(timestr, sizeof timestr, "%Y%m%d%H%M%S", &tm);

    // create the target filename
    char position = type == CAMERA_TYPE_FRONT? 'F': 'R';
    char* filename = zsys_sprintf("%s%02d%04s%02d%c%d.jpg", timestr,
          trxnid->tick, self->site, capture->lane, position, index);

    // create the image ID
    trigid_t* trigid = trigid_new(capture, type);
    const char* id = trigid_str(trigid);

    // find the image record
    int rc = 0;
    struct _img_record* record = zhashx_lookup(self->images, id);
    if (!record) {
        // image not found
        zsys_warning("[" MODULE_NAME "]: Image %s not captured or "
              "already discarded", id);
        rc = -1;
    }

    // if we're still OK
    char* dir;
    if (!rc) {
        // create the destination directory
        dir = s_create_dir(self, timestr);
        if (!dir) {
            // failed to create the directory
            rc = -1;
        }
    }

    // if we're still OK
    if (!rc) {
        // append the target filename to the path
        char* path = zsys_sprintf("%s/%s", dir, filename);
        assert(path);

        // create the destination file
        int fd = open(path, O_CREAT | O_EXCL | O_WRONLY,
              S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
        if (fd < 0) {
            // failed to create destination file
            zsys_warning("[" MODULE_NAME "]: Failed to create file %s "
                  "for image %s: %m", path, id);
            rc = -1;
        }
        else {
            // save the image in the archive
            zsys_debug("[" MODULE_NAME "]: Attempting to save image %s "
                  "as %s", id, path);

            // write the image
            size_t size = record->size;
            char* ptr = record->data;
            while (!rc && size > 0) {
                // write as much data as possible
                ssize_t written = write(fd, ptr, size);
                if (written < 0) {
                    // write failed - give up
                    zsys_notice("[" MODULE_NAME "]: Failed to save "
                          "image %s as %s: %m", id, path);
                    rc = -1;
                }
                else {
                    // subtract bytes written and advance the pointer
                    size -= written;
                    ptr += written;
                }
            }

            // close the file
            close(fd);
        }

        // if the image was successfully saved
        if (!rc) {
            // log it
            zsys_info("[" MODULE_NAME "]: Saved image %s as %s", id, path);
        }

        // free the directory name and the path
        zstr_free(&dir);
        zstr_free(&path);
    }

    // publish the result of the save
    zstr_sendm(self->pipe, "STATE");
    zstr_sendfm(self->pipe, "Camera%02d%c/Image", capture->lane, position);
    zstr_sendf(self->pipe, "%s/%s", filename, !rc? "OK": "Failed");

    // if we failed to save the image
    if (rc) {
        // inform the camera module of the failure
        zstr_sendf(self->pipe, "Camera%02d%c_SAVEFAILED", capture->lane,
              position);

        // clear the capture data
        capture->lane = LANE_NONE;
        capture->timestamp = 0;
    }

    // if an image record was found
    if (record) {
        // stop the image expiry timer
        zloop_ticket_delete(reactor, record->timer);

        // delete the image record
        zhashx_delete(self->images, record->key);
    }

    // destroy the image ID and free the filename
    trigid_destroy(&trigid);
    zstr_free(&filename);

    // return the result code
    return rc;
}

// expire an image
static int
s_expire(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)reactor;
    (void)timer_id;

    // delete the expired image
    struct _img_record* record = arg;
    jaimgr_t* self = record->mgr;
    zsys_debug("[" MODULE_NAME "]: Discarding image %s", record->key);
    zhashx_delete(self->images, record->key);

    // return successfully
    return 0;
}

// handle a store front images event
static void
s_store_front(
    void* receiver,
    event_t* event
){
    // receive the transaction data
    zframe_t* frame = zmsg_pop(event_msg(event));
    if (!frame) {
        // malformed message
        event_set_error(event, "Malformed STORE_FRONT message");
        return;
    }

    // extract the transaction data
    jaimgr_t* self = receiver;
    trxn_t* trxn = (void*)zframe_data(frame);

    // save the captured front images
    int idx_a = 0;
    int idx_b = 0;
    zloop_t* reactor = event_reactor(event);
    for (int i = 0; i < MAX_FRONT_CAPTURES; ++i) {
        // save the lane A image
        if (s_save(self, &trxn->frontCapturesA[i], CAMERA_TYPE_FRONT,
              &trxn->id, idx_a, reactor) == 0)
            ++idx_a;

        // save the second image
        if (s_save(self, &trxn->frontCapturesB[i], CAMERA_TYPE_FRONT,
              &trxn->id, idx_b, reactor) == 0)
            ++idx_b;
    }

    // destroy the received data
    zframe_destroy(&frame);
}

// handle a transaction
static void
s_trxn(
    void* receiver,
    event_t* event
){
    // receive the transaction data
    zframe_t* frame = zmsg_pop(event_msg(event));
    if (!frame) {
        // malformed message
        event_set_error(event, "Malformed TRXN message");
        return;
    }

    // :NOTE: generally the images should already have arrived by now
    // (since the orchestrator waits for 1 second before sending the
    // transaction), but can we rely on that? Maybe we want to store the
    // transaction in a hashmap indexed by timestamp. Then when we get
    // a data ready: move the image, and update the lane in the stored
    // transaction to LANE_NONE; finally deleting the transaction when
    // all images have been moved? Or just wait longer, maybe 10 secs?
    jaimgr_t* self = receiver;
    trxn_t* trxn = (void*)zframe_data(frame);

    // save the rear images
    zloop_t* reactor = event_reactor(event);
    s_save(self, &trxn->rearCaptureA, CAMERA_TYPE_REAR, &trxn->id, 0, reactor);
    s_save(self, &trxn->rearCaptureB, CAMERA_TYPE_REAR, &trxn->id, 0, reactor);

    // send the trip back to our parent, with unsaved captures cleared
    zsock_send(self->pipe, "ssf", "PARENT", "TRXN", frame);

    // destroy the received data
    zframe_destroy(&frame);
}

// handle an image
static void
s_image(
    void* receiver,
    event_t* event
){
    // receive the image data
    char* id = zmsg_popstr(event_msg(event));
    zframe_t* frame = zmsg_pop(event_msg(event));
    char* size = zmsg_popstr(event_msg(event));
    if (!id || !frame || !size) {
        // malformed message
        event_set_error(event, "Malformed IMAGE message");
        return;
    }

    // create the image record
    jaimgr_t* self = receiver;
    struct _img_record* record = zmalloc(sizeof(struct _img_record));
    assert(record);
    record->data = *(void**)zframe_data(frame);
    record->size = atoi(size);
    record->mgr = self;

    // store the image record and update the key
    zhashx_insert(self->images, id, record);
    record->key = zhashx_cursor(self->images);

    // create a ticket to expire the image
    zloop_t* reactor = event_reactor(event);
    record->timer = zloop_ticket(reactor, s_expire, record);

    // if we are self-triggering
    if (self->selfTrigger) {
        // extract the UTC timestamp from the trigger ID
        struct tm tm = { 0 };
        char* msec_str = strptime(id, "%Y%m%d%H%M%S", &tm);
        time_t seconds = timegm(&tm);

        // extract the milliseconds
        *(msec_str + 3) = '\0';
        int msec = atoi(msec_str);

        // extract the lane
        int lane = atoi(msec_str + 4);

        // send SOV to the Site Manager
        msec_t timestamp = (msec_t)seconds * 1000 + msec;
        laneevt_t evt = { lane: lane, timestamp: timestamp };
        zsock_send(self->pipe, "ssb", "PARENT", "SOV", &evt, sizeof evt);

        // send EOV to the Site Manager
        dims_t dims = { 0 };
        zsock_send(self->pipe, "ssbb", "PARENT", "EOV", &evt, sizeof evt,
              &dims, sizeof dims);
    }

    // destroy the received data
    zstr_free(&id);
    zframe_destroy(&frame);
    zstr_free(&size);
}


/****
  Implementation
 */

// constructor
jaimgr_t*
jaimgr_new(
    modulectx_t* ctx
){
    // allocate storage
    jaimgr_t* self = zmalloc(sizeof(jaimgr_t));
    assert(self);

    // set the module name
    modulectx_set_name(ctx, MODULE_NAME);

    // store the site ID
    self->site = modulectx_site(ctx);

    // get the path to the destination directory
    const config_setting_t* cfg = modulectx_cfg(ctx);
    self->dstDir = DEFAULT_DSTDIR;
    config_setting_lookup_string(cfg, CFG_DSTDIR, &self->dstDir);

    // get the image retention period
    int retention = DEFAULT_RETENTION;
    config_setting_lookup_int(cfg, CFG_RETENTION, &retention);
    self->retention = retention;

    // get the self-trigger flag
    int self_trigger = 0;
    config_setting_lookup_bool(cfg, CFG_SELF_TRIGGER, &self_trigger);
    self->selfTrigger = self_trigger;

    // create the container for images
    self->images = zhashx_new();
    assert(self->images);
    zhashx_set_destructor(self->images, s_img_record_destroy);

    // register for STORE_FRONT, TRXN, and IMAGE messages
    modulectx_register(ctx, "STORE_FRONT");
    modulectx_register(ctx, "TRXN");
    modulectx_register(ctx, "IMAGE");

    // return the new object
    return self;
}

// destructor
void
jaimgr_destroy(
    jaimgr_t** p_self
){
    jaimgr_t* self = *p_self;
    if (self) {
        // destroy the images
        zhashx_destroy(&self->images);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the module
int
jaimgr_run(
    jaimgr_t* self,
    zsock_t* pipe
){
    // store the pipe to the application
    self->pipe = pipe;

    // create the reactor
    zloop_t* reactor = zloop_new();
    assert(reactor);

    // set the ticket delay for expiring old images
    zloop_set_ticket_delay(reactor, self->retention);

    // create the router
    router_t* router = router_new();
    router_add(router, "STORE_FRONT", handler_new(s_store_front, self));
    router_add(router, "TRXN", handler_new(s_trxn, self));
    router_add(router, "IMAGE", handler_new(s_image, self));

    // start receiving events from the pipe
    router_start(router, pipe, reactor);

    // start the reactor
    zloop_start(reactor);

    // destroy the router
    router_destroy(&router);

    // destroy the reactor
    zloop_destroy(&reactor);

    // return successfully
    return 0;
}
