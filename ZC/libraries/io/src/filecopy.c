/**
 * filecopy.c   Copy a file.
 *
 *  Created on: 17-Jul-2017
 *      Author: procters
 */

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#include "filecopy.h"


/****
  Helpers
 */
 
 // copy data
static int
s_copy_data(
    int dst,
    int src,
    off_t size
){
    // copy from source to destination
    int rc = 0;
    char buf[BUFSIZ];
    while (size > 0 && !rc) {
        // read some data from the source file
        ssize_t max = size > BUFSIZ? BUFSIZ: size;
        ssize_t chunk = read(src, buf, max);
        if (chunk < 0)
            rc = FILECOPY_ERR_READ;
        else if (chunk == 0)
            rc = FILECOPY_ERR_EOF;
        else {
            // account for the chunk which was read
            size -= chunk;

            // write the chunk to the destination file
            char* ptr = buf;
            do {
                ssize_t written = write(dst, ptr, chunk);
                if (written < 0)
                    rc = FILECOPY_ERR_WRITE;
                else {
                    ptr += written;
                    chunk -= written;
                }
            } while (chunk > 0 && !rc);
        }
    }

    // return the result code
    return rc;
}

 // allocate space for destination file
static int
s_copy(
    int dst,
    int src
){
    // get the size of the source file
    struct stat stat;
    fstat(src, &stat);
    off_t size = stat.st_size;

    // if source file is empty, return silently
    if (!size)
        return 0;

    // allocate space for the destination file
    if ((errno = posix_fallocate(dst, 0, size)) != 0)
        return FILECOPY_ERR_ALLOC;
    
    // copy data
    return s_copy_data(dst, src, size);
}


/****
  Implementation
 */

// move a file across filesystems
int
filecopy(
    const char* dst,
    const char* src
){
    // open the source file for reading
    int srcfd = open(src, O_RDONLY);
    if (srcfd < 0)
        return FILECOPY_ERR_OPENSRC;

    // create the destination file
    int rc = 0;
    int dstfd = open(dst, O_CREAT | O_EXCL | O_WRONLY,
          S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
    if (dstfd < 0)
        rc = FILECOPY_ERR_OPENDST;
    else {
        // copy from the source file to the destination
        rc = s_copy(dstfd, srcfd);

        // close the destination file
        close(dstfd);
    }

    // preserve errno, close the source file, restore errno
    int errno_ = errno;
    close(srcfd);
    errno = errno_;

    // return the result code
    return rc;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"

// constants
const int ANY_FD = 0;
const ssize_t ANY_NONZERO_SIZE = 1;

// declaring real function in place of the wrapper function
int __real_open(const char *pathname, int flags, mode_t mode);


/****
 * Wrapper functions
 */

// wrap the read() function
ssize_t
__wrap_read(
    int fd, 
    void *buf, 
    size_t count
){  
    // check for a failed read
    ssize_t retval = mock_type(ssize_t);
    if (retval <= 0)
        return retval;

    // check that we received the expected parameters
    check_expected(fd);
    check_expected(count);
    
    // store the test data
    const char* data = mock_type(const char*);
    strcpy(buf, data);

    // return the mocked result
    return retval;
}

// wrap the write() function
ssize_t
__wrap_write(
    int fd, 
    void *buf, 
    size_t count
){
    // check for a failed write
    ssize_t retval = mock_type(ssize_t);
    if (retval < 0)
        return retval;

    // check that we received the expected parameters
    check_expected(fd);
    check_expected(buf);
    check_expected(count);

    // return the mocked result
    return retval;
}

// wrap the fstat() function
int
__wrap_fstat(
    int fd, 
    struct stat *buf
){    
    // check that we received the expected parameter
    check_expected(fd);

    // copy the file size
    buf->st_size = mock_type(off_t);

    // return successfully
    return 0;
}

// wrap the open() function
int
__wrap_open(
    const char *pathname,
    int flags,
    mode_t mode
){
    // execute the real open() function outside the test
    if (!g_tests_running)
        return __real_open(pathname, flags, mode);

    // unused parameters
    (void)flags;
    (void)mode;

    // check for a failed write
    ssize_t retval = mock_type(int);
    if (retval < 0)
        return retval;

    // check that we received the expected parameters
    check_expected(pathname);

    // return mock file descriptor
    return retval;
}

// wrap the close() function
int
__wrap_close(
    int fd
){
    // check that we received the expected parameters
    check_expected(fd);

    // return successfully
    return 0;
}

// wrap the posix_fallocate() function
int
__wrap_posix_fallocate(
    int fd,
    off_t offset,
    off_t len
){
    // check for a failed allocation
    ssize_t retval = mock_type(ssize_t);
    if (retval < 0)
        return retval;

    // check that we received the expected parameters
    check_expected(fd);
    check_expected(offset);
    check_expected(len);
    
    // return mock value
    return retval;
}


/****
 * Tests
 */

// test s_copy_data() function for a failed read 
static void
s_test_s_copy_data_readfail(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate call to read() function to return -1 for failed
    //         read operation
    will_return(__wrap_read, -1);

    // Test - attempt to copy data
    int rc = s_copy_data(ANY_FD, ANY_FD, ANY_NONZERO_SIZE);

    // Result - return code indicates a read error
    assert_int_equal(rc, FILECOPY_ERR_READ);
}

// test s_copy_data() method for an empty source file
static void
s_test_s_copy_data_readempty(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate the call to read() function to return 0 for empty
    //         source file
    will_return(__wrap_read, 0);

    // Test - attempt to copy a byte from an empty source file
    int rc = s_copy_data(ANY_FD, ANY_FD, ANY_NONZERO_SIZE);

    // Result - return code indicates end-of-file
    assert_int_equal(rc, FILECOPY_ERR_EOF);
}

// test s_copy_data() method for a failed write
static void
s_test_s_copy_data_writefail(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, simulate the call to read() funtion to return
    //         TEST_DATA_SIZE as expected which is equivalent to the data
    //         size after read operation and return TEST_DATA for the buf
    //         parameter...
    const int SRC_FD = 1;
    const char TEST_DATA[] = "Test Data";
    const ssize_t TEST_DATA_SIZE = sizeof TEST_DATA;
    expect_value(__wrap_read, fd, SRC_FD);
    expect_value(__wrap_read, count, TEST_DATA_SIZE);
    will_return(__wrap_read, TEST_DATA_SIZE);
    will_return(__wrap_read, TEST_DATA);

    // ... then simulate the call to write() function to return -1 for
    // failed write
    will_return(__wrap_write, -1);

    // Test - try to copy some data
    int rc = s_copy_data(ANY_FD, SRC_FD, TEST_DATA_SIZE);

    // Result - return code indicates a write error
    assert_int_equal(rc, FILECOPY_ERR_WRITE);
}

// test s_copy() method for an empty source file
static void
s_test_s_copy_empty(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate the call to fstat() function to return 0 for the
    //         buf->st_size sub-parameter
    const int SRC_FD = 1;
    expect_value(__wrap_fstat, fd, SRC_FD);
    will_return(__wrap_fstat, 0);

    // Test - copying an empty file doesn't touch the destination file
    int rc = s_copy(ANY_FD, SRC_FD);

    // Result - the "copy" just succeeds, as there is nothing to copy
    assert_int_equal(rc, 0);
}

// test s_copy() method for failed space allocation for destination file
static void
s_test_s_copy_allocationfail(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, simulate the call to fstat() function to return
    //         FILE_SIZE for the buf->st_size sub-parameter...
    const int SRC_FD = 1;
    const int FILE_SIZE = 1;
    expect_value(__wrap_fstat, fd, SRC_FD);
    will_return(__wrap_fstat, FILE_SIZE);

    // ... then simulate the call to posix_fallocate() function to return
    // -1 for error in allocation
    will_return(__wrap_posix_fallocate, -1);

    // Test - try to copy some data
    int rc = s_copy(ANY_FD, SRC_FD);

    // Result - return code indicates an allocation error
    assert_int_equal(rc, FILECOPY_ERR_ALLOC);
}

// test filecopy() method
static void
s_test_filecopy(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - begin with simulation of open() function for two calls -
    //         returns SRC_FD and DST_FD for the first and second calls
    //         respectively...
    const char SRC_FILE[] = "SOURCE FILE";
    const char DST_FILE[] = "DESTINATION FILE";
    const int SRC_FD = 1;
    const int DST_FD = 1;
    expect_value(__wrap_open, pathname, SRC_FILE);
    expect_value(__wrap_open, pathname, DST_FILE);
    will_return(__wrap_open, SRC_FD);
    will_return(__wrap_open, DST_FD);

    // ... next, simulate the call to fstat() function to return
    // TEST_DATA_SIZE for the buf->st_size sub-parameter...
    const char TEST_DATA[] = "Test Data";
    const ssize_t TEST_DATA_SIZE = sizeof TEST_DATA;
    expect_value(__wrap_fstat, fd, SRC_FD);
    will_return(__wrap_fstat, TEST_DATA_SIZE);

    // ... next, simulate the call to posix_fallocate() to return 0 for
    // successful allocation...
    expect_value(__wrap_posix_fallocate, fd, DST_FD);
    expect_value(__wrap_posix_fallocate, offset, 0);
    expect_value(__wrap_posix_fallocate, len, TEST_DATA_SIZE);
    will_return(__wrap_posix_fallocate, 0);
    
    // ... next, simulate the call to read() to return TEST_DATA_SIZE as
    // the count parameter and return TEST_DATA for the buf parameter...
    expect_value(__wrap_read, fd, SRC_FD);
    expect_value(__wrap_read, count, TEST_DATA_SIZE);
    will_return(__wrap_read, TEST_DATA_SIZE);
    will_return(__wrap_read, TEST_DATA);

    // ... next, simulate the call to write() function to return
    // TEST_DATA_SIZE...
    expect_value(__wrap_write, fd, DST_FD);
    expect_string(__wrap_write, buf, TEST_DATA);
    expect_value(__wrap_write, count, TEST_DATA_SIZE);
    will_return(__wrap_write, TEST_DATA_SIZE);
    
    // ... finally, simulate two calls to the close() function - expects
    // DST_FD and SRC_FD for the first and second call respectively as
    // the fd parameter
    expect_value(__wrap_close, fd, DST_FD);
    expect_value(__wrap_close, fd, SRC_FD);

    // Test - copy the file
    int rc = filecopy(DST_FILE, SRC_FILE);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// test filecopy() method for failure to open source file
static void
s_test_filecopy_openfail_source(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate the call to open() function to return -1 for
    //         failed to open source file
    will_return(__wrap_open, -1);

    // Test - try to copy a non-existent source file
    int rc = filecopy(NULL, NULL);

    // Result - return code indicates an error opening the source file
    assert_int_equal(rc, FILECOPY_ERR_OPENSRC);
}

// test filecopy() method for failure to open destination file
static void
s_test_filecopy_openfail_destination(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - begin with the simulation of two calls to open() - first
    //         call returns SRC_FD and second call returns -1 for failed
    //         open operation...
    const char SRC_FILE[] = "SOURCE FILE";
    const int SRC_FD = 1;
    expect_value(__wrap_open, pathname, SRC_FILE);
    will_return(__wrap_open, SRC_FD);
    will_return(__wrap_open, -1);

    // ... at last, simulate the call to close() function
    expect_value(__wrap_close, fd, SRC_FD);

    // Test - try to copy a non-existent destination file
    int rc = filecopy(NULL, SRC_FILE);

    // Result - return code indicates an error opening the destination file
    assert_int_equal(rc, FILECOPY_ERR_OPENDST);
}

// self-test function
int
filecopy_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_copy_data_readfail),
        cmocka_unit_test(s_test_s_copy_data_readempty),
        cmocka_unit_test(s_test_s_copy_data_writefail),
        cmocka_unit_test(s_test_s_copy_empty),
        cmocka_unit_test(s_test_s_copy_allocationfail),
        cmocka_unit_test(s_test_filecopy),
        cmocka_unit_test(s_test_filecopy_openfail_source),
        cmocka_unit_test(s_test_filecopy_openfail_destination)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
