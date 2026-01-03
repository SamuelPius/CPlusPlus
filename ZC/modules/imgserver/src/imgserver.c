/**
 * imgserver.c  Image server module.
 *
 *  Created on: 09-Jan-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "datasource.h"
#include "event.h"
#include "framebuffer.h"
#include "img.h"
#include "imgcfg.h"
#include "imgrequest.h"
#include "imgserver.h"
#include "modulectx.h"
#include "router.h"
#include "zframereader.h"


/****
  Constants
 */

#define CFG_PORT            "port"
#define CFG_TIMEOUT         "timeout"
#define CFG_CLUSTERED       "clustered"

#define DEFAULT_PORT        61034
#define DEFAULT_TIMEOUT     1000
#define DEFAULT_CLUSTERED   false


/****
  Data structures
 */

// the class
struct _imgserver {
    zsock_t*            pipe;           // the pipe to the application
    imgcfg_t*           cfg;            // the image archive config
    zsock_t*            sock;           // socket for image requests
    zframereader_t*     reader;         // reader for client data frames
    framebuffer_t*      buffer;         // the frame buffer
    zframe_t*           identity;       // the current client identity
    zhashx_t*           pending;        // pending requests
    msec_t              timeout;        // request timeout
    bool                clustered;      // node is clustered?
};


/****
  Helpers
 */

// receive an image from a peer
static void
s_image(
    void* receiver,
    event_t* event
){
    // retrieve the image path, image data, and source
    char* path = zmsg_popstr(event_msg(event));
    img_t* img = zmsg_pop(event_msg(event));
    char* source = zmsg_popstr(event_msg(event));
    if (!path || !img || !source) {
        event_set_error(event, "Malformed IMAGE message");
        return;
    }

    // if we received an image
    if (zframe_size(img)) {
        // log it
        zsys_info("[" MODULE_NAME "]: Received %s from %s", path, source);
    }
    else {
        // destroy the frame so that a "not found" response is returned
        // :NOTE: we can only get away with this because we know that
        //        there is only one peer node. For a general multi-node
        //        solution, we'd need to wait for "not found" responses
        //        from all peers before responding to RTDC
        zsys_info("[" MODULE_NAME "]: %s not found on peers", path);
        zframe_destroy(&img);
    }

    // look up the pending image request
    imgserver_t* self = receiver;
    imgrequest_t* request = zhashx_lookup(self->pending, path);
    if (request) {
        // respond to the request
        if (imgrequest_respond(request, img) >= 0) {
            // the image was sent
            zsys_info("[" MODULE_NAME "]: Sent image %s", path);
        }

        // if we are timing the request
        int timer = imgrequest_timer(request);
        if (timer) {
            // cancel the timer
            zloop_timer_end(event_reactor(event), timer);
        }

        // delete the request from the pending requests
        zhashx_delete(self->pending, path);
    }
    else
        zsys_notice("[" MODULE_NAME "]: No pending request found for %s", path);

    // free the received data
    zstr_free(&path);
    img_destroy(&img);
    zstr_free(&source);
}

// handle a get image request from a peer
static void
s_get_image(
    void* receiver,
    event_t* event
){
    // receive the image path and the source peer, if specified
    char* path = zmsg_popstr(event_msg(event));
    char* source = zmsg_popstr(event_msg(event));
    if (!path) {
        event_set_error(event, "Malformed GETIMAGE message");
        return;
    }

    // build the full path to the image and try to open it
    imgserver_t* self = receiver;
    char* fullpath = zsys_sprintf("%s/%s", imgcfg_root(self->cfg), path);
    img_t* img = img_new(fullpath);
    zstr_free(&fullpath);

    // if we found the image
    if (img) {
        // if the source of the request was a peer
        zsys_info("[" MODULE_NAME "]: Found %s", path);
        if (source) {
            // send the response back to the source
            zsock_send(self->pipe, "ssssf", "SENDTO", source, "IMAGE",
                  path, img);

            // update the last image time - the site ID is the first
            // four characters of the image path
            zstr_sendm(self->pipe, "STATE");
            zstr_sendfm(self->pipe, "Site/%.4s/LastImageTime", path);
            zsock_send(self->pipe, "8", zclock_time());
        }
        else {
            // must have been via the admin interface - reply normally
            event_reply(event, "f", img);
        }

        // destroy the image
        img_destroy(&img);
    }
    else {
        // if the error is the expected "not found"
        if (errno == ENOENT) {
            // log image not found
            zsys_info("[" MODULE_NAME "]: %s not found", path);
        }
        else {
            // something went wrong
            zsys_notice("[" MODULE_NAME "]: Error retrieving image %s: %s",
                  path, zmq_strerror(errno));
        }

        // if the source of the request was a peer
        if (source) {
            // send an empty response back to the source
            zsock_send(self->pipe, "ssssz", "SENDTO", source, "IMAGE",
                  path);
        }
        else {
            // must have been via the admin interface - reply normally
            event_reply(event, "z");
        }
    }

    // free the received data
    zstr_free(&path);
    zstr_free(&source);
}

// expire a pending request
static int
s_expire_request(
    zloop_t* reactor,
    int timer_id,
    void *arg
){
    // unused parameters
    (void)reactor;

    // find the request via the timer ID
    imgserver_t* self = arg;
    imgrequest_t* request = zhashx_first(self->pending);
    while (request) {
        // if the timer ID matches
        if (imgrequest_timer(request) == timer_id) {
            // send a "not found" response
            const char* path = imgrequest_path(request);
            zsys_debug("[" MODULE_NAME "]: No response received from "
                  "peers for %s", path);
            imgrequest_respond(request, NULL);

            // destroy the request and exit the loop
            zhashx_delete(self->pending, path);
            request = NULL;
        }
        else {
            // move to the next request
            request = zhashx_next(self->pending);
        }
    }

    // return successfully
    return 0;
}

// process a message from a client
static int
s_process(
    void* receiver,
    const char* msg,
    void* arg
){
    // create the image request
    zsys_debug("[" MODULE_NAME "]: Received message: %s", msg);
    imgserver_t* self = receiver;
    imgrequest_t* request = imgrequest_new(msg, self->sock,
          self->identity, imgcfg_ext(self->cfg));
    if (!request)
        return -1;

    // find the image
    const char* path = imgrequest_path(request);
    char* fullpath = zsys_sprintf("%s/%s", imgcfg_root(self->cfg), path);
    zsys_info("[" MODULE_NAME "]: Received request for %s", path);
    img_t* img = img_new(fullpath);
    free(fullpath);
    if (img) {
        // image found - respond to the request
        if (imgrequest_respond(request, img) >= 0) {
            // the image was sent
            zsys_info("[" MODULE_NAME "]: Sent image %s", path);
        }

        // destroy the image
        img_destroy(&img);

        // update the last image time - the site ID is the first four
        // characters of the path
        zstr_sendm(self->pipe, "STATE");
        zstr_sendfm(self->pipe, "Site/%.4s/LastImageTime", path);
        zsock_send(self->pipe, "8", zclock_time());
    }
    else {
        // if the error is anything other than the expected "not found"
        if (errno != ENOENT) {
            // something went wrong
            zsys_notice("[" MODULE_NAME "]: Error retrieving image %s: %s",
                  path, zmq_strerror(errno));
        }

        // image not found - check if we are clustered
        if (self->clustered) {
            // if so, pend the request
            zhashx_insert(self->pending, path, request);

            // ... and poll our peers for the image
            zsys_info("[" MODULE_NAME "]: %s not found, polling peers", path);
            zsock_send(self->pipe, "ssss", "SENDTO", "ALL", "GETIMAGE", path);

            // start a timer to expire the request after a while
            zloop_t* reactor = arg;
            int timer = zloop_timer(reactor, self->timeout, 1,
                  s_expire_request, self);

            // store the timer ID with the request
            imgrequest_set_timer(request, timer);

            // nullify the pointer so that we don't destroy the request
            request = NULL;
        }
        else {
            // otherwise just return a "not found" response
            zsys_info("[" MODULE_NAME "]: %s not found", path);
            imgrequest_respond(request, NULL);
        }
    }

    // destroy the image request
    imgrequest_destroy(&request);

    // return successfully
    return 0;
}

// receive data from a client
static int
s_recv(
    zloop_t* reactor,
    zsock_t* sock,
    void* arg
){
    // receive the client identity and make sure there's more to come
    imgserver_t* self = arg;
    self->identity = zframe_recv(sock);
    if (!self->identity || !zsock_rcvmore(sock))
        return -1;

    // receive the data frame
    zframe_t* data = zframe_recv(sock);
    if (!data)
        return -1;

    // consume the data
    zframereader_consume(self->reader, data, reactor);

    // destroy the received data
    zframe_destroy(&self->identity);
    zframe_destroy(&data);

    // return successfully
    return 0;
}


/****
  Implementation
 */

// constructor
imgserver_t*
imgserver_new(
    modulectx_t* ctx
){
    // allocate storage
    imgserver_t* self = zmalloc(sizeof(imgserver_t));
    assert(self);

    // set the module name
    modulectx_set_name(ctx, MODULE_NAME);

    // create the image archive configuration
    const config_setting_t* cfg = modulectx_cfg(ctx);
    self->cfg = imgcfg_new(cfg);
    assert(self->cfg);

    // get the port number
    int port = DEFAULT_PORT;
    config_setting_lookup_int(cfg, CFG_PORT, &port);

    // get the timeout
    int timeout = DEFAULT_TIMEOUT;
    config_setting_lookup_int(cfg, CFG_TIMEOUT, &timeout);
    self->timeout = timeout;

    // create the image server socket
    char* endpoint = zsys_sprintf("@tcp://*:%d", port);
    self->sock = zsock_new_stream(endpoint);
    if (!self->sock) {
        zsys_warning("[" MODULE_NAME "]: Failed to bind socket %s: %m",
              endpoint);
        zstr_free(&endpoint);
        imgserver_destroy(&self);
        return NULL;
    }

    // set the send timeout on the socket
    zsock_set_sndtimeo(self->sock, self->timeout);

    // free the endpoint
    zsys_notice("[" MODULE_NAME "]: Listening %s", endpoint);
    zstr_free(&endpoint);

    // get the clustered flag
    int clustered;
    if (config_setting_lookup_bool(cfg, CFG_CLUSTERED, &clustered))
        self->clustered = (clustered != 0);
    else
        self->clustered = DEFAULT_CLUSTERED;

    // create the container for pending requests
    self->pending = zhashx_new();
    zhashx_set_destructor(self->pending,
          (zhashx_destructor_fn*)&imgrequest_destroy);

    // register for IMAGE and GETIMAGE messages
    modulectx_register(ctx, "IMAGE");
    modulectx_register(ctx, "GETIMAGE");

    // return the new object
    return self;
}

// destructor
void
imgserver_destroy(
    imgserver_t** p_self
){
    imgserver_t* self = *p_self;
    if (self) {
        // destroy the pending requests
        zhashx_destroy(&self->pending);

        // destroy the frame buffer
        framebuffer_destroy(&self->buffer);

        // destroy the client data reader
        zframereader_destroy(&self->reader);

        // destroy the socket
        zsock_destroy(&self->sock);

        // destroy the image archive configuration
        imgcfg_destroy(&self->cfg);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the image server
int
imgserver_run(
    imgserver_t* self,
    zsock_t* pipe
){
    // store the pipe to the application
    self->pipe = pipe;

    // create the reactor
    zloop_t* reactor = zloop_new();
    assert(reactor);

    // create the router for control messages
    router_t* router = router_new();
    router_add(router, "IMAGE", handler_new(s_image, self));
    router_add(router, "GETIMAGE", handler_new(s_get_image, self));

    // start receiving events from the pipe
    router_start(router, pipe, reactor);

    // create the frame buffer feeding the message handler
    self->buffer = framebuffer_new(msghandler_new(s_process, self));
    assert(self->buffer);
    framebuffer_set_delimiters(self->buffer, SOM, EOM);

    // create a reader to read client requests into the buffer
    self->reader = zframereader_new(self->buffer);
    assert(self->reader);

    // register to receive requests on the image request socket
    zloop_reader(reactor, self->sock, s_recv, self);

    // start the reactor loop
    zloop_start(reactor);

    // destroy the reader
    zframereader_destroy(&self->reader);

    // destroy the router
    router_destroy(&router);

    // destroy the reactor
    zloop_destroy(&reactor);

    // return successfully
    return 0;
}
