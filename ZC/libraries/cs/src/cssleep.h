/* CSSLEEP.H - Sleep definitions. */

#if !defined(_CSSLEEP_H_DEFINED)

#if defined(__MSDOS__)
#include    <dos.h>
#endif

#ifdef VMS
#include    <signal.h>
#endif

#if defined(WNT)
int sleep(int iSecs) ;
#endif  /* defined(WNT) */

#if defined(__linux__)
#include <unistd.h>
#endif

#endif  /* !defined(_CSSLEEP_H_DEFINED) */
