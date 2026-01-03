/**
 * imgpurge.c   Image purge module.
 *
 *  Created on: 17-Apr-2018
 *      Author: procters
 */

#include "zcphase2.h"

#include "imgpurge.h"
#include "modulectx.h"
#include "router.h"


/****
  Constants
 */

#define CFG_ARCHIVE         "archive"       // archive directory path
#define CFG_RETENTION       "retention"     // retention period
#define CFG_INTERVAL        "interval"      // purging interval
#define CFG_DUTY_CYCLE      "dutyCycle"     // duty cycle

#define DEFAULT_ARCHIVE     "/data/archive" // default archive directory
#define DEFAULT_RETENTION   180             // default retention, days
#define DEFAULT_INTERVAL    60              // default purging interval, sec
#define DEFAULT_DUTY_CYCLE  0.005           // default duty cycle

// archive filename format is yyyymmddHHMMSSttPPZZLLFn.jpg, where:
//   yyyymmdd is the SOV date in UTC
//   HHMMSS   is the SOV time in UTC
//   tt       is the tick number
//   PPZZ     is the toll point/toll zone, aka site ID
//   LL       is the camera lane
//   F        is F for front camera, R for rear camera
//   n        is index (to support multiple front/rear images per trip)
//
// The following defines the directory hierarchy within the archive
// directory; each entry in the array corresponds to a level of
// subdirectories whose names are formed from the given number of
// characters of the filename. For example, { 8, 2, 2 } indicates a
// top level of subdirectories whose names consist of the eight date
// characters, a second level of subdirectories named from the two hour
// characters, and a third level named from the two minute characters.
// The initial -1 corresponds to the site directory.
static const int s_dirlevels[] = { -1, 8, 2, 2, 0 };


/****
  Data structures
 */

// the class
struct _imgpurge {
    const char*         archive;        // image archive directory
    int                 retention;      // retention period, days
    int                 interval;       // purge interval, sec
    msec_t              maxPurgeTime;   // max continuous purge time
};


/****
  Helpers
 */

// perform a purge
static int
s_do_purge(
    imgpurge_t* self,
    const char* path,
    const int* level,
    const char* cutoff,
    msec_t start
){
    // open the directory
    DIR* dir = opendir(path);
    if (!dir) {
        zsys_warning("[" MODULE_NAME "]: Failed to open %s for purging: %m",
              path);
        return 0;
    }

    // iterate through the directory entries
    int rc = zsys_interrupted;
    struct dirent* entry;
    while (!rc && (entry = readdir(dir)) != NULL) {
        // skip current (.) and parent (..) directories
        if (streq(entry->d_name, ".") || streq(entry->d_name, ".."))
            continue;

        // create the full path to the entry
        char* new_path = zsys_sprintf("%s/%s", path, entry->d_name);

        // if the entry is a directory
        if (entry->d_type == DT_DIR) {
            // if we're at a non-timestamp level
            if (*level < 0) {
                // if it's a site directory
                if (strlen(entry->d_name) == 4) {
                    // just recurse into the next level
                    rc = s_do_purge(self, new_path, level + 1, cutoff, start);
                }
                else {
                    // ignore other top-level directories, so that we
                    // don't delete the legacy images)
                }
            }
            // else if we're at the final level
            else if (!*level) {
                // purge the unexpected directory
                zsys_notice("[" MODULE_NAME "]: Purging unexpected "
                      "directory %s", new_path);
                rc = s_do_purge(self, new_path, level, NULL, start);

                // delete the directory
                zsys_dir_delete(new_path);
            }
            else {
                // compare to the initial part of the cutoff
                int cmp = cutoff? strncmp(entry->d_name, cutoff, *level):
                      -1;

                // if the directory precedes the cutoff
                if (cmp < 0) {
                    // purge everything at the next level
                    zsys_debug("[" MODULE_NAME "]: Purging directory %s",
                          new_path);
                    rc = s_do_purge(self, new_path, level + 1, NULL, start);

                    // delete the directory
                    zsys_dir_delete(new_path);
                }
                // else if we are at the cutoff
                else if (cmp == 0) {
                    // purge selectively at the next level
                    const char* new_cutoff = cutoff + *level;
                    rc = s_do_purge(self, new_path, level + 1,
                          new_cutoff, start);
                }
            }
        }
        else if (entry->d_type == DT_REG || entry->d_type == DT_LNK) {
            // regular file or symlink - ensure we're at the final level
            if (*level) {
                // we're not, so delete the unexpected file
                zsys_notice("[" MODULE_NAME "]: Deleting unexpected "
                      "file %s", new_path);
                zsys_file_delete(new_path);
            }
            // else if we don't have a cutoff, or the file precedes it
            else if (!cutoff || strcmp(entry->d_name, cutoff) < 0) {
                // delete the file
                zsys_debug("[" MODULE_NAME "]: Deleting %s", new_path);
                zsys_file_delete(new_path);
            }
        }
        else {
            // unknown directory entry type; maybe the filesystem
            // doesn't support d_type? (see man readdir). If this is
            // an issue, we'll need to lstat(2) the file in order to
            // check the type.
            zsys_warning("[" MODULE_NAME "]: Unknown type %d for "
                  "directory entry %s", entry->d_type, new_path);
        }

        // free the path to the entry
        zstr_free(&new_path);

        // if we're still ok
        if (!rc) {
            // check if we've been working for more than maximum period
            msec_t elapsed = zclock_mono() - start;
            if (elapsed > self->maxPurgeTime) {
                // take a break so that we don't keep hammering the disks
                zsys_info("[" MODULE_NAME "]: Purged for %dms, "
                      "taking a break...", elapsed);
                rc = -1;
            }
        }
    }

    // close the directory
    closedir(dir);

    // return the result code
    return rc;
}

// purge old images
static int
s_purge(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)reactor;
    (void)timer_id;

    // compute the cutoff time for the purge
    imgpurge_t* self = arg;
    time_t cutoff = time(NULL) - (self->retention * 24 * 60 * 60);

    // convert the cutoff time to a string
    struct tm tm;
    char cutoff_str[16];
    gmtime_r(&cutoff, &tm);
    strftime(cutoff_str, sizeof cutoff_str, "%Y%m%d%H%M%S", &tm);

    // perform the purge
    zsys_info("[" MODULE_NAME "]: Purging images prior to "
          "%04d/%02d/%02d %02d:%02d:%02d UTC", tm.tm_year + 1900,
          tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
    msec_t start = zclock_mono();
    if (!s_do_purge(self, self->archive, s_dirlevels, cutoff_str, start)) {
        zsys_info("[" MODULE_NAME "]: Purge completed in %dms",
              zclock_mono() - start);
    }

    // return successfully
    return 0;
}


/****
  Implementation
 */

// constructor
imgpurge_t*
imgpurge_new(
    modulectx_t* ctx
){
    // allocate storage
    imgpurge_t* self = zmalloc(sizeof(imgpurge_t));
    assert(self);

    // set the module name
    modulectx_set_name(ctx, MODULE_NAME);

    // get the path to the archive directory
    const config_setting_t* cfg = modulectx_cfg(ctx);
    self->archive = DEFAULT_ARCHIVE;
    config_setting_lookup_string(cfg, CFG_ARCHIVE, &self->archive);

    // get the retention period
    self->retention = DEFAULT_RETENTION;
    config_setting_lookup_int(cfg, CFG_RETENTION, &self->retention);

    // get the purge interval
    self->interval = DEFAULT_INTERVAL;
    config_setting_lookup_int(cfg, CFG_INTERVAL, &self->interval);

    // get the duty cycle and set the maximum purge time
    double duty_cycle = DEFAULT_DUTY_CYCLE;
    config_setting_lookup_float(cfg, CFG_DUTY_CYCLE, &duty_cycle);
    self->maxPurgeTime = self->interval * 1000 * duty_cycle;

    // return the new object
    return self;
}

// destructor
void
imgpurge_destroy(
    imgpurge_t** p_self
){
    imgpurge_t* self = *p_self;
    if (self) {
        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the module
int
imgpurge_run(
    imgpurge_t* self,
    zsock_t* pipe
){
    // create the reactor
    zloop_t* reactor = zloop_new();

    // create the router
    router_t* router = router_new();

    // start receiving events from the pipe
    router_start(router, pipe, reactor);

    // start the purge timer
    zloop_timer(reactor, self->interval * 1000, 0, s_purge, self);

    // start the reactor
    zloop_start(reactor);

    // destroy the router
    router_destroy(&router);

    // destroy the reactor
    zloop_destroy(&reactor);

    // return successfully
    return 0;
}
