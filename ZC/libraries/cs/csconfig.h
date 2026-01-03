#if !defined(CS_CONFIG_H_DEFINED)
#define CS_CONFIG_H_DEFINED

#if defined(WNT) || defined(WIN32) 
#include "cs__wnt.h"
#define ___CS_CONFIG_KNOWN
#endif

#if defined(VMS)
#include "cs__vms.h"
#define ___CS_CONFIG_KNOWN
#endif

#if defined(__linux__)
#include "cs__lnx.h"
#define ___CS_CONFIG_KNOWN
#endif

#if defined(__QNXNTO__)

#define __linux__
#include "cs__qnxnto.h"
#define ___CS_CONFIG_KNOWN

#endif

#if defined(__QNX4__)
#include "cs__qnx.h"
#define ___CS_CONFIG_KNOWN
#endif

#if !defined(___CS_CONFIG_KNOWN)
#error unknown configuration
#else
#undef ___CS_CONFIG_KNOWN
#endif

#endif  /* CS_CONFIG_H_DEFINED */
