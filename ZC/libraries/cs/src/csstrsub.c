/* CSSTRSUB.C - CS STRing SUBstitution. */

#include "cs.h"
#include "csintrnl.h"
#include "csstreqv.h"
#include <string.h>

#define SUBST_INITIATOR '$'
#define MAX_SYMBOL_LENGTH 64

struct _subst_info {
    char    **psOutput ;            /* ->-> output string */
    char    *sOutput ;              /* -> output string */
    int     iOutIndex ;             /* output index */
    int     iOutSize ;              /* size of output string */
    CS_TIME_T Time ;                /* related time value */
    CS_STR_LIST *pStrList ;         /* related string list */
    BOOLEAN (*bGetValue)(char *sValue,char *sName,struct _subst_info *pInfo) ;
} ;
typedef struct _subst_info SUBST_INFO ;

BOOLEAN
bCsDoStringSubstitution(
    char    *output_string,                 /* output string */
    const char    **input_string,           /* ->-> input string */
    SUBST_INFO *pInfo
){
    const char    *in ;                     /* input pointer */
    char    *out ;                          /* output pointer */
    char    sName[MAX_SYMBOL_LENGTH+1] ;    /* symbol name buffer */
    char    ch ;                            /* a character temp */
    int     i ;
    int     iCopyLen ;
    char    *s ;
    BOOLEAN bSuccess = TRUE ;
    static char *sNameChars = {
        "}abcdefghijklmnopqrstuvwxyz"
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "0123456789_"
    } ;

    in = *input_string ;                    /* set input pointer */
    out = output_string ;                   /*  and output pointer */
    while ((ch=(*in++)) != 0)  {            /* while more input */
        if (ch == '\\' && *in == '$')  {    /* quoted $ */
            *out++ = '$' ;
            in++ ;
            continue ;
        }
        if (ch == '$' && *in != 0)  {       /* if substitution */
            /*
             * collect the symbol name.
             */
            ch = *in ;
            if (ch == '{')  {
                in++ ;
                s = sNameChars ;
            }
            else  {
                s = &sNameChars[1] ;
            }
            i = strspn(in,s) ;              /* find end of symbol */
            if (ch == '{')  {               /* if we started with { */
                if (i == 0 || in[i-1] != '}' || in[i-1] == 0)  {
                    bSuccess = FALSE ;
                    break ;
                }
                iCopyLen = min(MAX_SYMBOL_LENGTH,i-1) ;
                sName[i-1] = 0 ;            /* terminate symbol name */
            }
            else  {
                iCopyLen = min(MAX_SYMBOL_LENGTH,i) ;
                sName[i] = 0 ;              /* terminate symbol name */
            }
            strncpy(sName,in,iCopyLen) ;
            strcpy(out,sCsStrEquiv(pInfo->pStrList,sName)) ;
            out += strlen(out) ;
            in += i ;                       /* skip past symbol ref */
        }
        else  {                             /* it's really normal */
          *out++ = ch ;                     /* so put it out there */
        }
    }

    *out = 0 ;                              /* terminate output string */
    *input_string = in ;                    /* set updated in pointer */

    return(bSuccess) ;
}

BOOLEAN
bCsStringSubstitution(
    char    *sOutput,
    const char    *sInput,
    CS_STR_LIST *pStrList
){
    SUBST_INFO Info ;

    Info.pStrList = pStrList ;
    return(bCsDoStringSubstitution(sOutput,&sInput,&Info)) ;
}
