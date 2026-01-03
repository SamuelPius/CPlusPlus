/* CSCSTR.H - Counted string support definitions. */

#define CS_COUNTSTR_STR(x)  (x)
#define CS_COUNTSTR_LEN(x)  (*((UCHAR *)((x)-1)))
#define CS_COUNTSTR_ALLOC_HANDLE(x) ((x)-1)
#define CS_COUNTSTR_ALLOC_SIZE(x)  (CS_COUNTSTR_LEN(x)+2)
#define CS_COUNTSTR_USER_HANDLE(x)  ((x)+1)
