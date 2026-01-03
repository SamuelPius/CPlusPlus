/**
 * updater.c    Application updater.
 *
 *  Created on: 08-Nov-2016
 *      Author: procters
 */

#include <libgen.h>

#include "zcphase2.h"

#include "dynlib.h"
#include "updater.h"


/****
  Constants
 */

#define CFG_TIMEOUT             "timeout"

#define DEFAULT_TIMEOUT         5

#define BACKUP_DIR              "backup"


/****
  Data structures
 */

// the class definition
struct _updater {
    const char*     remoteRepo; // the remote repository URL
    int             timeout;    // timeout for remote repository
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

// download a file
static int
s_download(
    updater_t* self,
    const char* url,
    int fd
){
    // create the CURL handle
    CURL* curl = curl_easy_init();
    if (!curl) {
        zsys_warning("Failed to create CURL handle");
        return -1;
    }

    // set CURL options
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_NETRC, CURL_NETRC_OPTIONAL);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, s_write);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &fd);
    if (self->timeout > 0)
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, self->timeout);

    // perform the download
    int rc = curl_easy_perform(curl);
    if (rc != CURLE_OK) {
        const char* error = curl_easy_strerror(rc);
        zsys_warning("Download failed: %s (%d)", error, rc);
    }

    // cleanup CURL
    curl_easy_cleanup(curl);

    // return zero if successful
    return rc == CURLE_OK? 0: -1;
}

// update the local file
static int
s_update(
    const char* local_path,
    const char* new
){
    // find the directory which the local file resides in
    char* temp1 = strdup(local_path);
    const char* dir = dirname(temp1);

    // get the basename of the local file
    char* temp2 = strdup(local_path);
    const char* base = basename(temp2);

    // create the backup file name
    char* backup = zsys_sprintf("%s/%s/%s", dir, BACKUP_DIR, base);
    zstr_free(&temp1);
    zstr_free(&temp2);

    // move the existing file to backup
    int rc = rename(local_path, backup);
    if (rc < 0 && errno != ENOENT)
        zsys_warning("Backup of %s failed: %m", local_path);
    else {
        // rename the new file as the target
        rc = rename(new, local_path);
        if (rc < 0) {
            // failed - move the backup back into its original position
            zsys_warning("Update of %s failed: %m", local_path);
            rename(backup, local_path);
        }
        else
            zsys_notice("%s updated", local_path);
    }

    // free the backup file name
    zstr_free(&backup);

    // return the result code
    return rc;
}


/****
  Implementation
 */

// constructor
updater_t*
updater_new(
    const char* remote_repo
){
    // allocate space
    updater_t* self = zmalloc(sizeof(updater_t));
    assert(self);

    // store the remote repo
    self->remoteRepo = remote_repo;

    // get the timeout
    self->timeout = DEFAULT_TIMEOUT;

    // return the new object
    return self;
}

// destructor
void
updater_destroy(
    updater_t** p_self
){
    // unload the updater
    updater_t* self = *p_self;
    if (self) {
        // free our storage
        free(self);
        *p_self = NULL;
    }
}

// update a file
int
updater_update(
    updater_t* self,
    const char* local_path,
    const char* remote_path
){
    // find the directory which the local file resides in
    char* temp = strdup(local_path);
    const char* dir = dirname(temp);

    // create a temporary filename for the updated file
    char* tmpfile = zsys_sprintf("%s/tmpXXXXXX", dir);
    zstr_free(&temp);

    // create the temporary file
    int fd = mkstemp(tmpfile);
    if (fd < 0) {
        zsys_warning("Failed to open temp file %s: %m", tmpfile);
        zstr_free(&tmpfile);
        return -1;
    }

    // create the URL for the updated file
    char* url = zsys_sprintf("%s/%s", self->remoteRepo, remote_path);

    // download the updated file to the temporary file
    zsys_notice("Downloading new file from %s", url);
    int rc = s_download(self, url, fd);

    // close the temporary file
    close(fd);

    // if the download was successful
    if (rc >= 0) {
        // update the file with the new version
        rc = s_update(local_path, tmpfile);
    }
    else {
        // delete the temporary file
        zsys_warning("Download failed");
        unlink(tmpfile);
    }

    // free the URL and temporary file name
    zstr_free(&url);
    zstr_free(&tmpfile);

    // return the result code
    return rc;
}
