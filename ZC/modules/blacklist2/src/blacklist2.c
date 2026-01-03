/**
 * blacklist2.c Tag blacklist.
 *
 *  Created on: 17-Oct-2024
 *      Author: procters
 */

#include <libgen.h>

#include "zcphase2.h"

#include "blacklist2.h"
#include "event.h"
#include "handler.h"
#include "modulectx.h"
#include "router.h"
#include "zset.h"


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

#define CHECKSUM_SIZE           4
#define FILE_LENGTH_SIZE        10
#define FILE_LINES_SIZE         10
#define TAG_SIZE                16
#define EOL_SIZE                2
#define HEADER_SIZE             (CHECKSUM_SIZE + FILE_LENGTH_SIZE + \
                                 FILE_LINES_SIZE + 3 * EOL_SIZE)


/****
  Data structures
 */

// the class definition
struct _blacklist2 {
    zsock_t*            pipe;           // the pipe to the application
    zframe_t*           blacklist;      // the blacklist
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
    blacklist2_t* self
){
    // make a temporary directory in the blacklist directory
    zsys_info("[" MODULE_NAME "]: Downloading blacklist from %s", self->url);
    char* tmp = strdup(self->localPath);
    char* tmpdir = zsys_sprintf("%s/tmpXXXXXX", dirname(tmp));
    zstr_free(&tmp);
    if (!mkdtemp(tmpdir)) {
        // failed to create temporary directory - free the directory
        // name to prevent further processing
        zsys_notice("[" MODULE_NAME "]: Failed to create temp directory "
              "%s: %m", tmpdir);
        zstr_free(&tmpdir);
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
            zsys_notice("[" MODULE_NAME "]: Failed to open temp file %s: %m",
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
        int rc = -1;
        if (curl) {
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
            rc = curl_easy_perform(curl);

            // cleanup the CURL handle
            curl_easy_cleanup(curl);
        }
        else
            zsys_notice("[" MODULE_NAME "]: Failed to create CURL handle");

        // close the temporary file
        close(fd);

        // if we succeeded
        if (!rc) {
            // log the successful download
            zsys_notice("[" MODULE_NAME "]: Blacklist downloaded");
        }
        else {
            // delete the temporary file and directory
            zsys_notice("[" MODULE_NAME "]: Blacklist download "
                  "failed(%d): %s", rc, curl_easy_strerror(rc));
            unlink(tmpfile);
            rmdir(dirname(tmpfile));

            // free the temporary file name
            zstr_free(&tmpfile);
        }
    }

    // return the temporary file name
    return tmpfile;
}

// validate the blacklist file checksum
static int
s_validate_cksum(
    char* data,
    unsigned length,
    unsigned checksum
){
    // skip past the checksum itself
    data += CHECKSUM_SIZE + EOL_SIZE;
    length -= (CHECKSUM_SIZE + EOL_SIZE);

    // compute the checksum
    byte sum[2] = { 0xFF, 0xFF };
    while (length-- > 0)
        sum[1] += (sum[0] += *data++);

    // validate the checksum
    if (sum[0] != checksum / 256 || sum[1] != checksum % 256) {
        zsys_notice("[" MODULE_NAME "]: Checksum error; received %.4X, "
              "computed %.2X%.2X", checksum, sum[0], sum[1]);
        return -1;
    }

    // return successfully
    return 0;
}

// open a blacklist file
static char*
s_open(
    const char* filename,
    int* nrecords
){
    // open the file for reading
    FILE* fp = fopen(filename, "r");
    if (!fp) {
        zsys_warning("[" MODULE_NAME "]: Failed to open file %s: %m", filename);
        return NULL;
    }

    // read the header
    char header[HEADER_SIZE + 1];
    if (fread(header, 1, HEADER_SIZE, fp) < HEADER_SIZE) {
        zsys_warning("[" MODULE_NAME "]: Failed to load header from %s: %m",
              filename);
        fclose(fp);
        return NULL;
    }

    // read the checksum, file length, and number of tag records
    unsigned checksum;
    ssize_t length;
    header[HEADER_SIZE] = '\0';
    if (sscanf(header, "%X %ld %d", &checksum, &length, nrecords) < 3) {
        zsys_warning("[" MODULE_NAME "]: Malformed header in %s", filename);
        fclose(fp);
        return NULL;
    }

    // get the actual file size
    struct stat stats;
    if (fstat(fileno(fp), &stats) < 0) {
        // failed to get file size
        zsys_warning("[" MODULE_NAME "]: Failed to get file size: %m");
        fclose(fp);
        return NULL;
    }

    // validate the file size
    if (length != stats.st_size) {
        // wrong size
        zsys_warning("[" MODULE_NAME "]: File size mismatch; claimed %lu, "
              "actual %lu", length, stats.st_size);
        fclose(fp);
        return NULL;
    }

    // allocate storage for the data
    char* data = malloc(length);
    assert(data);

    // copy the header
    memcpy(data, header, HEADER_SIZE);

    // read the remainder of the data
    size_t remainder = length - HEADER_SIZE;
    if (fread(data + HEADER_SIZE, 1, remainder, fp) < remainder) {
        zsys_warning("[" MODULE_NAME "]: Failed to read data from %s: %m",
              filename);
        freen(data);
    }
    else if (s_validate_cksum(data, length, checksum) < 0) {
        // checksum validation failed
        freen(data);
    }

    // close the file
    fclose(fp);

    // return the data
    return data;
}

// load the blacklist
static zset_t*
s_load(
    const char* filename
){
    // open the file
    int nrecords;
    char* data = s_open(filename, &nrecords);

    // give up if file open failed
    if (!data) {
        zsys_notice("[" MODULE_NAME "]: PROBLEM: Failed to load blacklist");
        return NULL;
    }

    // create the container for blacklisted tags
    zset_t* tags = zset_new();
    assert(tags);

    // skip past the header
    char* p = data + HEADER_SIZE;

    // read the tags and add them to the set
    while (nrecords-- > 0) {
        zset_add(tags, strtoull(p, NULL, 16));
        p += TAG_SIZE + EOL_SIZE;
    }

    // free the data
    freen(data);

    // return the set of blacklisted tags
    return tags;
}

// update the blacklist
static int
s_do_update(
    blacklist2_t* self
){
    // download a new copy of the blacklist to a temporary file
    char* filename = s_download(self);
    if (!filename) {
        zsys_notice("[" MODULE_NAME "]: PROBLEM: Failed to download blacklist");
        return -1;
    }

    // load the blacklisted tags from the temporary file
    zset_t* tags = s_load(filename);
    if (!tags) {
        zsys_notice("[" MODULE_NAME "]: PROBLEM: Failed to load blacklist");
        return -1;
    }

    // replace the existing blacklist with the new one
    zframe_destroy(&self->blacklist);
    self->blacklist = zset_pack(tags);

    // send the new blacklist
    zsys_info("[" MODULE_NAME "]: Blacklist built successfully");
    zsock_send(self->pipe, "sf", "BLACKLIST", self->blacklist);

    // destroy the tag data
    zset_destroy(&tags);

    // move and rename the new blacklist file
    if (rename(filename, self->localPath) < 0) {
        // rename failed - just throw away the temporary file
        zsys_notice("[" MODULE_NAME "]: Failed to rename %s to %s: %m",
              filename, self->localPath);
        unlink(filename);
    }

    // remove the temporary directory which contained the new file
    rmdir(dirname(filename));

    // free the filename
    zstr_free(&filename);

    // return successfully
    return 0;
}

// handle a blacklist request message
static void
s_get(
    void* receiver,
    event_t* event
){
    // unused parameters
    (void)event;

    // reply with the blacklist
    blacklist2_t* self = receiver;
    zsock_send(self->pipe, "sf", "BLACKLIST", self->blacklist);
}

// forward declaration
static zloop_timer_fn s_update;

// schedule a blacklist update
static void
s_schedule_update(
    blacklist2_t* self,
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
    blacklist2_t* self = arg;
    s_do_update(self);

    // schedule the next update
    s_schedule_update(self, reactor);

    // return successfully
    return 0;
}


/****
  Implementation
 */

// constructor
blacklist2_t*
blacklist2_new(
    modulectx_t* ctx
){
    // allocate storage
    blacklist2_t* self = zmalloc(sizeof(blacklist2_t));
    assert(self);

    // set the module name
    modulectx_set_name(ctx, MODULE_NAME);

    // register for blacklist request messages
    modulectx_register(ctx, "GETBLACKLIST");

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
blacklist2_destroy(
    blacklist2_t** p_self
){
    blacklist2_t* self = *p_self;
    if (self) {
        // free the blacklist
        zframe_destroy(&self->blacklist);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the blacklist
int
blacklist2_run(
    blacklist2_t* self,
    zsock_t* pipe
){
    // store the pipe to the application
    self->pipe = pipe;

    // update the blacklist
    if (s_do_update(self) < 0) {
        zsys_warning("[" MODULE_NAME "]: Unable to obtain blacklist");
        return -1;
    }

    // create the reactor
    zloop_t* reactor = zloop_new();
    assert(reactor);

    // create the router for application messages
    router_t* router = router_new();
    router_add(router, "GETBLACKLIST", handler_new(s_get, self));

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
