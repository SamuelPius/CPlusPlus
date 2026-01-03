/**
 * filecopy.h   Copy a file.
 *
 *  Created on: 17-Jul-2017
 *      Author: procters
 */

#ifndef FILECOPY_H_
#define FILECOPY_H_


/****
  Constants
 */

// error result codes
#define FILECOPY_ERR_OPENSRC    1       // src file open failed
#define FILECOPY_ERR_OPENDST    2       // dst file open failed
#define FILECOPY_ERR_ALLOC      3       // allocate space for dst failed
#define FILECOPY_ERR_READ       4       // read from src file failed
#define FILECOPY_ERR_EOF        5       // end-of-file on src file
#define FILECOPY_ERR_WRITE      6       // write to dst file failed


/****
  Interface
 */

// copy a file
int
filecopy(
    const char* dst,
    const char* src
);

#endif // FILECOPY_H_
