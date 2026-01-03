/**
 * bldownload.c Blacklist downloader module.
 *
 *  Created on: 19-Jul-2017
 *      Author: procters
 */

#include <libgen.h>

#include <curl/curl.h>

#include "zcphase2.h"

#include "bldownload.h"
#include "event.h"
#include "handler.h"
#include "modulectx.h"
#include "router.h"


/****
  Constants
 */

#define CFG_LOCALPATH           "localPath"
#define CFG_HOUR                "hour"
#define CFG_MINUTE              "minute"
#define CFG_URL                 "url"
#define CFG_USERNAME            "username"
#define CFG_PASSWORD            "password"
#define CFG_TIMEOUT             "timeout"

#define DEFAULT_LOCALPATH       "blacklist.dat"
#define DEFAULT_HOUR            3
#define DEFAULT_MINUTE          0
#define DEFAULT_URL             "ftp://blhost/sats/lane/blacklist.dat"
#define DEFAULT_TIMEOUT         60


/****
  Data structures
 */

// the class definition
struct _bldownload {
    zsock_t*            pipe;           // the pipe to the application
    const char*         localPath;      // the blacklist file local path
    int                 hour;           // hour component of update time
    int                 minute;         // min component of update time
    const char*         url;            // the URL to the blacklist file
    const char*         username;       // the username
    const char*         password;       // the password
    int                 timeout;        // the FTP timeout
};


/****
  Helpers
 */

// write data to a file
static size_t
s_write(
    char* ptr,
    size_t size,
    size_t nmemb,
    void* arg
){
    int* fd = arg;
    return write(*fd, ptr, size * nmemb);
}

// download the blacklist
static char*
s_download(
    bldownload_t* self
){
    // make a temporary directory in the blacklist directory
    zsys_notice("[" MODULE_NAME "]: Downloading blacklist from %s", self->url);
    char* tmp = strdup(self->localPath);
    char* tmpdir = zsys_sprintf("%s/tmpXXXXXX", dirname(tmp));
    zstr_free(&tmp);
    if (!mkdtemp(tmpdir)) {
        zsys_warning("[" MODULE_NAME "]: Failed to create temp directory: %m");
    }

    // if we created the temporary directory
    char* tmpfile = NULL;
    int fd = -1;
    if (tmpdir) {
        // open a file for writing
        mode_t perms = S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH;
        tmpfile = zsys_sprintf("%s/file", tmpdir);
        fd = open(tmpfile, O_CREAT | O_EXCL | O_WRONLY, perms);
        if (fd < 0) {
            // free the temporary file name
            zsys_warning("[" MODULE_NAME "]: Failed to open temp file %s: %m",
                  tmpfile);
            zstr_free(&tmpfile);
        }
    }

    // free the temporary directory name
    zstr_free(&tmpdir);

    // if we opened the temporary file
    if (fd >= 0) {
        // create the CURL handle
        CURL* curl = curl_easy_init();
        if (!curl)
            zsys_warning("[" MODULE_NAME "]: Failed to create CURL handle");
        else {
            // configure the download
            curl_easy_setopt(curl, CURLOPT_URL, self->url);
            curl_easy_setopt(curl, CURLOPT_NETRC, CURL_NETRC_OPTIONAL);
            curl_easy_setopt(curl, CURLOPT_TIMEOUT, self->timeout);
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, &fd);
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, s_write);

            // set username and password, if specified
            if (self->username)
                curl_easy_setopt(curl, CURLOPT_USERNAME, self->username);
            if (self->password)
                curl_easy_setopt(curl, CURLOPT_PASSWORD, self->password);

            // perform the download
            int rc = curl_easy_perform(curl);

            // if we succeeded
            if (!rc) {
                // log the successful download
                zsys_notice("[" MODULE_NAME "]: Blacklist downloaded");
            }
            else {
                // delete the temporary file and directory
                zsys_warning("[" MODULE_NAME "]: Blacklist download "
                      "failed(%d): %s", rc, curl_easy_strerror(rc));
                unlink(tmpfile);
                rmdir(dirname(tmpfile));

                // free the temporary file name
                zstr_free(&tmpfile);
            }

            // cleanup the CURL handle
            curl_easy_cleanup(curl);
        }

        // close the temporary file
        close(fd);
    }

    // return the temporary file name
    return tmpfile;
}

// update the blacklist
static int
s_do_update(
    bldownload_t* self
){
    // download a new copy of the blacklist to a temporary file
    char* filename = s_download(self);
    if (!filename)
        return -1;

    // move and rename the new blacklist file
    int rc = 0;
    if (rename(filename, self->localPath) < 0) {
        // rename failed - just throw away the temporary file
        zsys_warning("[" MODULE_NAME "]: Failed to rename %s to %s: %m",
              filename, self->localPath);
        unlink(filename);
        rc = -1;
    }

    // remove the temporary directory which contained the new file
    rmdir(dirname(filename));

    // free the filename
    zstr_free(&filename);

    // return the result code
    return rc;
}

// handle a blacklist filename request message
static void
s_get(
    void* receiver,
    event_t* event
){
    // reply with the blacklist filename
    bldownload_t* self = receiver;
    event_reply(event, "ss", "BLACKLISTFILE", self->localPath);
}

// forward declaration
static zloop_timer_fn s_update;

// schedule a blacklist update
static void
s_schedule_update(
    bldownload_t* self,
    zloop_t* reactor
){
    // get current time
    time_t now = time(NULL);

    // find the time to wait until today's scheduled time
    struct tm scheduled;
    localtime_r(&now, &scheduled);
    scheduled.tm_hour = self->hour;
    scheduled.tm_min = self->minute;
    scheduled.tm_sec = 0;
    time_t delay = mktime(&scheduled) - now;

    // negative delay means we've missed today's update, so add a day
    if (delay <= 0)
        delay += 24 * 60 * 60;

    // schedule the update
    zloop_timer(reactor, delay * 1000, 1, s_update, self);
}

// handler for blacklist update timer
static int
s_update(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)timer_id;

    // update the blacklist
    bldownload_t* self = arg;
    if (s_do_update(self) >= 0) {
        // update succeeded, so publish the filename for the new blacklist
        zsock_send(self->pipe, "ss", "BLACKLISTFILE", self->localPath);
    }

    // schedule the next update
    s_schedule_update(self, reactor);

    // return successfully
    return 0;
}


/****
  Implementation
 */

// constructor
bldownload_t*
bldownload_new(
    modulectx_t* ctx
){
    // allocate storage
    bldownload_t* self = zmalloc(sizeof(bldownload_t));
    assert(self);

    // set the module name
    modulectx_set_name(ctx, MODULE_NAME);

    // register for blacklist filename request messages
    modulectx_register(ctx, "GETBLACKLISTFILE");

    // get the local path
    const config_setting_t* cfg = modulectx_cfg(ctx);
    self->localPath = DEFAULT_LOCALPATH;
    config_setting_lookup_string(cfg, CFG_LOCALPATH, &self->localPath);

    // get the update hour
    self->hour = DEFAULT_HOUR;
    config_setting_lookup_int(cfg, CFG_HOUR, &self->hour);

    // get the update minute
    self->minute = DEFAULT_MINUTE;
    config_setting_lookup_int(cfg, CFG_MINUTE, &self->minute);

    // get the blacklist file URL
    self->url = DEFAULT_URL;
    config_setting_lookup_string(cfg, CFG_URL, &self->url);

    // get the username
    config_setting_lookup_string(cfg, CFG_USERNAME, &self->username);

    // get the password
    config_setting_lookup_string(cfg, CFG_PASSWORD, &self->password);

    // get the timeout
    self->timeout = DEFAULT_TIMEOUT;
    config_setting_lookup_int(cfg, CFG_TIMEOUT, &self->timeout);

    // return the new object
    return self;
}

// destructor
void
bldownload_destroy(
    bldownload_t** p_self
){
    bldownload_t* self = *p_self;
    if (self) {
        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the blacklist downloader
int
bldownload_run(
    bldownload_t* self,
    zsock_t* pipe
){
    // update the blacklist
    if (s_do_update(self) < 0) {
        zsys_warning("[" MODULE_NAME "]: Unable to obtain blacklist");
        return -1;
    }

    // store the pipe to the application
    self->pipe = pipe;

    // create the reactor
    zloop_t* reactor = zloop_new();

    // create the router for application messages
    router_t* router = router_new();
    router_add(router, "GETBLACKLISTFILE", handler_new(s_get, self));

    // start receiving events from the pipe
    router_start(router, pipe, reactor);

    // schedule the next blacklist update
    s_schedule_update(self, reactor);

    // start the reactor loop
    zloop_start(reactor);

    // destroy the router
    router_destroy(&router);

    // destroy the reactor
    zloop_destroy(&reactor);

    // return successfully
    return 0;
}
