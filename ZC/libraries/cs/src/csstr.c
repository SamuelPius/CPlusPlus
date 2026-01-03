#ifdef FILE_PROLOG
**************************************************************************
*-  File: csstr.c - string manipulation functions
**************************************************************************
*   Copyright (c) 1991 - 2002 TransCore.  All rights reserved.
*
*-  Description:
*       This file contains functions that perform various string operations.
*
*+  Contents:
*       EXTERNAL pvCsAllocateOrDie - allocate memory or exit with error
*       EXTERNAL pvCsReAllocateOrDie - reallocate memory or exit with error
*       EXTERNAL sCsCloneStringOrDie - allocate memory for string or exit with error
*
*       EXTERNAL sCsBlankStrip  - strip blanks from a string
*       EXTERNAL sCsBlankPad    - pad a string with blanks
*       EXTERNAL bCsStrIsWhite  - checks string for whiteness
*       EXTERNAL vCsStringParse - parses a string into tokens
*       EXTERNAL sCsStrToLower  - convert a string to lower case
*       EXTERNAL sCsStrToUpper  - convert a string to upper case
*       EXTERNAL bCsStrMatch    - case insensitive string compare
*       EXTERNAL sCsStrnCpy     - copy characters of one string to another
*       EXTERNAL sCsStrClone    - copy one string to a newly allocated string
*
*       EXTERNAL sCsScanQuotedToken - scan quoted token from string
*       EXTERNAL vCsExtendedStringParse - scan string into tokens
*
*       EXTERNAL vCsPrintQuotedTokenBinary - generate printable copy of binary string
*
*+  Revision History:
*       16-Mar-2000     M. Monaco,
*                       S. Freyder      - implement string equivalence functions
*       18-Sep-2002     M. Monaco       - implement:
*                                           vCsDestroyStrList()
*                                           ulCsStrListCount()
*                                           pCsCloneStrList()
*                                           bCsCompareStrList()
*                                           vCsPrintQuotedTokenBinary()
*       31-Dec-2002     M. Monaco       - create CS_SAFE_ENTER/EXIT macros so
*                                         string functions can be used before
*                                         rCsInit() has been called.
*
***********************************************************************
#endif

#include <string.h>
#include <ctype.h>

#include "cs.h"                         /* common services header       */
#include "csintrnl.h"                   /* common services internal hdr */

extern CS_CVT *pCsCvt;                  /* pointer to cs cvt            */
static const COMP_ID CompId = CS;       /* component ID                 */


/*----------------------------------------------------------------------
 *  Source file name, compile date and time stamp
 *----------------------------------------------------------------------
 */
MODULE_ID;

#define __CSI_DONE       ((pCsCvt != NULL) && (pCsCvt->csflags1.uCsInit == TRUE))
#define CS_SAFE_ENTER(x) static CHAR sFuncName[] = { x } ; if (__CSI_DONE) CS_ENTER(sFuncName)
#define CS_SAFE_EXIT     if (__CSI_DONE) CS_EXIT(sFuncName,CS_RETCODE_SUCCESS)


#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: pvCsAllocateOrDie - allocate memory or exit with error
***********************************************************************
*-  Description:
*
*       This function allocates ''size'' bytes of dynamic storage, zeros
*   it and returns a pointer to the allocated memory.  If an error
*   occurs, the program exits with status 98.
*
*   This function serves as a light-weight replacement for pvCsMemAlloc().
*
*-  Returns:
*       Pointer to allocated memory
*
*+  Revision History:
*       16-Mar-2000     S. Freyder      - original code
*   
***********************************************************************
#endif

void *
pvCsAllocateOrDie(
    size_t size
){
    void *p = calloc(1,size) ;

    if (p == NULL)  {
        CS_LPRINTF("Out of memory!\n") ;
        exit(98) ;
    }
    return(p) ;
}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: pvCsReAllocateOrDie - reallocate memory or exit with error
***********************************************************************
*-  Description:
*
*       This function re-allocates ''size'' bytes of dynamic storage, zeros
*   it and returns a pointer to the allocated memory.  If an error
*   occurs, the program exits with status 98.
*
*-  Returns:
*       Pointer to reallocated memory
*
*+  Revision History:
*       16-Mar-2000     S. Freyder      - original code
*   
***********************************************************************
#endif

void *
pvCsReAllocateOrDie(
    size_t size,
    void * pOld 
){
    void *p = realloc(pOld, size) ;

    if (p == NULL)  {
        CS_LPRINTF("Out of memory!\n") ;
        exit(98) ;
    }
    return(p) ;
}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: sCsCloneStringOrDie - allocate memory for string or exit with error
***********************************************************************
*-  Description:
*
*       This function allocates sufficient space for the specified
*   string and copies it to the newly allocated memory. If an error
*   occurs, the program exits with status 98.
*
*-  Returns:
*       Pointer to reallocated memory
*
*+  Revision History:
*       16-Mar-2000     S. Freyder      - original code
*   
***********************************************************************
#endif

char *
sCsCloneStringOrDie(
    const char    *sStr
){
    char    *s ;

    if (sStr == NULL)  {
        return(NULL) ;
    }
    s = pvCsAllocateOrDie(strlen(sStr)+1) ;
    strcpy(s,sStr) ;
    return(s) ;
}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  NAME: sCsBlankStrip - strip blanks from a string.
***********************************************************************
*-  Description:
*
*       This function strips blanks from the left, right, or both sides
*       of a character string.
*
*       sCsBlankStrip("  Jack ",
*                       STRIP_LEFT + STRIP_RIGHT); // result is "Jack"
*       sCsBlankStrip("  Jack ", STRIP_LEFT);    // result is "Jack "
*       sCsBlankStrip("  Jack ", STRIP_RIGHT);   // result is "  Jack"
*       sCsBlankStrip("       ",
*                       STRIP_LEFT + STRIP_RIGHT;  // result is ""
*
*-  Algorithm:
*       IF wWhichBlanks STRIP_LEFT flag is set THEN
*           strip blanks from the left side of the string.
*       ENDIF.
*
*       IF wWhichBlanks STRIP_RIGHT flag is set THEN
*           strip blanks from the right side of the string.
*       ENDIF.
*
*-  Return Values:
*       The blank stripped string, to allow nesting of string functions
*       as in:
*
*       char c[5] = " Jack";
*       x = strlen(sCsBlankStrip(c, LEFT)); // x = 4
*
**********************************************************************
#endif

CHAR 
*sCsBlankStrip(
    CHAR *cString,                      /* string to strip blanks from  */
    INT16 wWhichBlanks                   /* which side to strip blanks   */
){
    CS_SAFE_ENTER( "sCsBlankStrip" ) ;

    if (wWhichBlanks & STRIP_LEFT) {
        CHAR *cLeftStripped;
 
        /*******************************/
        /* Strip blanks from left side */
        /*******************************/
        for (cLeftStripped = cString;
             (*cLeftStripped != NULL_CHAR && *cLeftStripped == BLANK);
             cLeftStripped++);

        memmove(cString, cLeftStripped,
                                 1 + strlen(cLeftStripped));
    }
 
    if (wWhichBlanks & STRIP_RIGHT) {
        CHAR *pcStringEnd;
 
        /********************************/
        /* Strip blanks from right side */
        /********************************/
        for (pcStringEnd = cString + strlen(cString) - 1;
             pcStringEnd >= cString && *pcStringEnd == BLANK;
             pcStringEnd--) {
            *pcStringEnd = NULL_CHAR;
        }
    }
    CS_SAFE_EXIT ;
    return( cString ) ;
}

#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name: sCsBlankPad
**************************************************************************
*-  Description:
*       This function pads a string with blanks.
*
*       char cString[7] = "Jack";
*       sCsBlankPad(cString, 6);  // cString == "Jack  "
*       sCsBlankPad(cString, 1);  // cString == "Jack"
*       sCsBlankPad(cString, 7);  // error: overwrites string
*       sCsBlankPad(cString, sizeof(cString) - 1);  // safe
*
*-  Algorithm:
*
*       WHILE cString string length < iLength
*           append a blank to the end of cString.
*       END.
*
*-  Return Values:
*      The padded string, which is useful for nested string ops
*
**********************************************************************
#endif

CHAR 
*sCsBlankPad(
    CHAR *cString,                    /* IO string to add blanks to   */
    int iLength                       /* new length of string         */
){
    int i;

    CS_SAFE_ENTER( "sCsBlankPad" ) ;

    /**************************************/
    /* Pad with blanks to specified limit */
    /**************************************/
    for (i = strlen(cString); i < iLength; i++) {
        cString[i] = BLANK;
    }
 
    cString[i] = NULL_CHAR;        /* Add string termination */
 
    CS_SAFE_EXIT ;
    return( cString ) ;
}

#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name: bCsStrIsWhite - test for empty string
**************************************************************************
*-  Description:
*       Function to determine if a string is NULL or all white (empty)
*
*-  Algorithm:
*       IF string is NULL or composed entirely of white space THEN
*           RETURN TRUE
*       ELSE
*           RETURN FALSE
*
*-  Return Values:
*       Flag, set to TRUE if string is white.
*
**********************************************************************
#endif

BOOLEAN bCsStrIsWhite(
    CHAR *cStr                          /* I  String to test            */
){
    BOOLEAN bRetCode = TRUE;

    CS_SAFE_ENTER( "bCsStrIsWhite" ) ;

    if ( cStr ) {
        while ( *cStr ) {
            if ( ! isspace( *cStr ) ) {
                bRetCode = FALSE;
                break;
            }
            cStr++;
        }
    } 
    CS_SAFE_EXIT ;
    return( bRetCode ) ;
}

#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name: sCsStrnCpy - copy characters of one string to another
**************************************************************************
*-  Description:
*       This function copies wTargetLen characters from the source to
*       the target.  The copy will be terminated if cSource is less than
*       wTargetLen.  cTarget will be terminated with a ''\0''.
*
*-  Algorithm:
*       Copy at most wTargetLen characters from cSource to cTarget.
*       append a terminator to the end of cTarget.
*
*-  Return Values:
*       None
*
**********************************************************************
#endif

CHAR *
sCsStrnCpy(
    CHAR *cTarget,                      /* O  Target string             */
    const CHAR *cSource,                /* I  Source string             */
    INT16         wSize                  /* I  Max characters to copy    */
){
    CHAR *cReturn ;

    CS_SAFE_ENTER( "sCsStrnCpy" ) ;

    if ( wSize == 0 ) {
        cReturn = NULL;
    }
    else {
        cReturn = cTarget;
        if ( cSource != NULL ) {
            while ( --wSize && *cSource) {
               *cTarget++ = *cSource++;
            }            
        }
        *cTarget = '\0';
    } 
    CS_SAFE_EXIT ;
    return( cReturn ) ;
}

#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name: vCsStringParse - parse a string into tokens
**************************************************************************
*-  Description:
*
*       Parse a string into white space delimited tokens.  A
*       PARSED_STRING structure is returned to the caller, with
*       pointers to the individual tokes in the string.
*
************************************************************************
#endif

void 
vCsStringParse(
    PARSED_STRING *pParsedString,     /* O  Parsed string structure   */
    const CHAR *cString,              /* I  String to tokenize        */
    const CHAR *cWhiteChars           /* I  Characters considered white*/
){
    INT16 wNumTokens = 0;
    CHAR *cToken;
    CHAR *cParsedString = pParsedString->cParsedString;

    CS_SAFE_ENTER( "sCsStringParse" ) ;

    strcpy(pParsedString->cParsedString, cString);
 
    do {
        cToken = strtok(cParsedString, cWhiteChars);
        if (cToken != NULL) {
            pParsedString->sToken[wNumTokens++] = cToken;
        }
        cParsedString = NULL;
    } while (cToken != NULL && wNumTokens < PARSED_STRING_MAX_TOKENS) ;
 
    pParsedString->sToken[wNumTokens] = NULL;
    pParsedString->wNumTokens = wNumTokens;
 
    CS_SAFE_EXIT ;
    return ;
}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: sCsStrToUpper - convert a string to uppercase
***********************************************************************
*-  Description:
*
*       Converts a string to uppercase.
*
***********************************************************************
#endif

CHAR
*sCsStrToUpper(
    CHAR *cString
){
    CHAR *pc = cString ;

    CS_SAFE_ENTER("sCsStrToUpper");

    while (*pc != NULL_CHAR) {
        *pc = (char) toupper(*pc);
        pc++;
    }
    CS_SAFE_EXIT ;
    return( cString ) ;
}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: sCsStrToLower - convert a string to lower case
***********************************************************************
*-  Description:
*
*       Converts a string to lower case.
*
***********************************************************************
#endif

CHAR 
*sCsStrToLower(
    CHAR *cString                     /*IO String to convert to LC    */
){
    CHAR *pc = cString ;

    CS_SAFE_ENTER( "sCsStrToLower" ) ;

    while (*pc != NULL_CHAR) {
        *pc = (char) tolower(*pc);
        pc++;
    }
    CS_SAFE_EXIT ;
    return( cString ) ;
}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: bCsStrMatch - case insensitive string compare
***********************************************************************
*-  Description:
*       Compare two strings, case insensitive
*
*-  Returns:
*       TRUE if strings caselessly compare, FALSE otherwise
*
***********************************************************************
#endif

BOOLEAN 
bCsStrMatch(
    CHAR *cStr1,                      /*I  1st string of compare      */
    CHAR *cStr2                       /*I  2nd string of comapre      */
){
    BOOLEAN bMatch = TRUE ;

    CS_SAFE_ENTER( "bCsStrMatch" ) ;

    while (bMatch && (*cStr1 || *cStr2)) {
        bMatch = (toupper(*cStr1) == toupper(*cStr2));
        cStr1++;
        cStr2++;
    }
    CS_SAFE_EXIT ;
    return( bMatch ) ;
}

BOOLEAN 
bCsStrNMatch(
    CHAR *cStr1,                      /*I  1st string of compare      */
    CHAR *cStr2,                      /*I  2nd string of comapre      */
    int   iLen
){
    BOOLEAN bMatch = TRUE ;

    CS_SAFE_ENTER( "bCsStrNMatch" ) ;

    while ((iLen > 0) && bMatch && (*cStr1 || *cStr2)) {
        iLen-- ;
        bMatch = (toupper(*cStr1) == toupper(*cStr2));
        cStr1++;
        cStr2++;
    }
    CS_SAFE_EXIT ;
    return( bMatch ) ;
}

int
iCsStrCompare(
    CHAR *s1,
    CHAR *s2
) {
    /* See stricmp macro in cs.h */ 
    return( stricmp( s1, s2 ) ) ;
}


#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: sCsStrClone - Copies one string to a newly allocated string.
***********************************************************************
*-  Description:

*       Allocates new storage, copies the source string into the 
*       new storage and returns a pointer to the newly copied string.
*
*   Algorithm:
*       Allocate storage for string copy.
*       IF allocation failed THEN
*           RETURN NULL.
*       ENDIF.
*       Copy the source string to the newly allocated memory.
*       RETURN a pointer to the newly copied string.
*
***********************************************************************
#endif

char *
sCsStrClone(
    char    **psStr1,                           /* O  ->-> copied string */
    char    *sStr2                              /* I  -> source string */
){

    *psStr1 = CS_MALLOC(strlen(sStr2)+sizeof (char)) ;  /* allocate storage */
    if (*psStr1 != NULL)  {                     /* if we allocated one */
        strcpy(*psStr1, sStr2) ;                /* copy the string */
    }
    return(*psStr1) ;                           /* return pointer or NULL */
}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: sCsScanToken - scan quoted token from string
***********************************************************************
*-  Description:
*
*       This function is sort of like strcpy() except that it also performs the same
*   actions that the C compiler does when it compiles a string.  Note that
*   the token is terminated by either a null, or by a double-quote character, or by
*   any character in the sDelimiters string.
*
*-  Returns:
*       sOut
*
*+  Revision History:
*       16-Mar-2000     S. Freyder      - original code
*
***********************************************************************
#endif

char *
sCsScanToken(
    CHAR  **psOut,          /* O ->-> destination to copy token to */
    const CHAR *in,         /* I -> string to scan */
    const CHAR **ppNewIn,   /* O -> pointer to delimiting character */
    const CHAR *sDelimiters,/* I -> set of characters that delimit token */
    const CHAR *sStringDelimiter
){
    int base ;                                  /* base for converson */
    char        ch ;                            /* a character */
    char        *o ;                            /* -> output */
    BOOLEAN     bInQuotes ;  
    char        *sOut = *psOut ;                /* remember start of output */

    o = *psOut ;                                /* -> start of output */

    ch = *in++ ;
    if (ch == *sStringDelimiter)  {
        bInQuotes = TRUE ;
    }
    else  {
        in-- ;
        bInQuotes = FALSE ;
    }
    for (;;)  {
        if ((ch=(*in++)) == 0)  {               /* found EOS */
            in-- ;
            break ;                             /* make sure in is valid */
        }
        if (ch == *sStringDelimiter && bInQuotes)  {
            bInQuotes = FALSE ;
        }
        else if ( ( strchr( sDelimiters, ch ) != NULL ) && !bInQuotes )  {
            break ;
        }
        else if (ch != '\\')  {                 /* if not backslash */
            *o++ = ch ;                         /* just copy it */
        }
        else  {                                 /* backslash - do specials */
            switch (ch=(*in++))  {              /* dispatch on character */
                case 'n':  {                    /* newline */
                    *o++ = '\n' ;               /* stick in a newline */
                    break ;
                }
                case 't':  {                    /* backslash t */
                    *o++ = '\t' ;               /* put in a tab */
                    break ;
                }
                case 'r':  {                    /* backslash r */
                    *o++ = '\r' ;               /* put in a carriage return */
                    break ;
                }
                case 'f':  {                    /* backslash f */
                    *o++ = '\f' ;               /* put in a form-feed */
                    break ;
                }
                case '\\':  {                   /* backslash-backslash */
                    *o++ = '\\' ;               /* put in backslash */
                    break ;                     /* bail out */
                }
                case 'x':  {                    /* hex */
                    base = 16 ;
                    goto convert ;
                }
                case 0:  {                      /* unexpected EOS */
                    in-- ;
                    break ;                     /* catch it up top */
                }
                default:  {                     /* unrecognized */
                    if (isdigit(ch))  {         /* if it's a digit */
                        if (ch == '0')  {       /* if octal */
                            base = 8 ;          /* do so */
                        }
                        else  {                 /* must be decimal */
                            base = 10 ;         /* do so */
                        }
convert: ;
                        *o++ = (char)strtoul(in,(char **)&in,base) ;
                    }
                    else  {                     /* something else bogus */
                        *o++ = ch ;             /* just stick in character */
                    }
                }
            }
        }
    }

    *o = 0 ;                                    /* terminate output string */
    *ppNewIn = in ;
    *psOut = o ;                                /* point to trailing NUL */

    return( sOut ) ;                            /* yield pointer to output */
}


#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: sCsScanQuotedTokenBinary - scan quoted token from string
***********************************************************************
*-  Description:
*
*       This function is sort of like strcpy() except that it also performs the same
*   actions that the C compiler does when it compiles a string.  Note that
*   the token is terminated by either a null, or by a double-quote character, or by
*   any character in the sDelimiters string.
*
*-  Returns:
*       sOut
*
*+  Revision History:
*       16-Mar-2000     S. Freyder      - original code
*
***********************************************************************
#endif

char *
sCsScanQuotedTokenBinary(
    CHAR  **psOut,          /* O ->-> destination to copy token to */
    const CHAR *in,         /* I -> string to scan */
    const CHAR **ppNewIn,   /* O -> pointer to delimiting character */
    const CHAR *sDelimiters /* I -> set of characters that delimit token */
){
    return( sCsScanToken( psOut, in, ppNewIn, sDelimiters, "\"" ) ) ;
}

char *
sCsScanQuotedToken(
    CHAR  *sOut,            /* O -> destination to copy token to */
    const CHAR *in,         /* I -> string to scan */
    const CHAR **ppNewIn,   /* O -> pointer to delimiting character */
    const CHAR *sDelimiters /* I -> set of characters that delimit token */
){
    char *sOutput = sOut ;

    return(sCsScanQuotedTokenBinary(&sOutput,in,ppNewIn,sDelimiters)) ;
}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: vCsExtendedParse - scan string into tokens
***********************************************************************
*-  Description:
*
*       This scans a string into tokens separated by arbitrary numbers of
*   user specified delimiting characters.  The output tokens are stored
*   in a PARSED_STRING structure.
*
*+  Revision History:
*       16-Mar-2000     M. Monaco       - original code
*       21-Oct-2000     S. Freyder      - add counted string support
*   
***********************************************************************
#endif

void
vCsExtendedParse(
    PARSED_STRING *pParStr,
    const CHAR *sConfigLine,
    const CHAR *sDelimiters,
    const CHAR *sStringDelimiter
) {  
    const CHAR *sIn = sConfigLine ;
    CHAR *sOut = pParStr->cParsedString ;
    const CHAR *sRemaining ;
    CHAR *sOut1 ;

    /*
     * copy tokens to ParsedString structure
     */
    pParStr->wNumTokens = 0 ;
    while ( ( *sIn != '\0' ) && ( pParStr->wNumTokens < PARSED_STRING_MAX_TOKENS ) ) {
        /*
         * skip leading delimiters
         */
        while ( (*sIn != 0) && (strchr(sDelimiters,*sIn) != NULL) ) {
            sIn++ ;
        }    
        if ( *sIn == '\0' ) {
            break ;
        }
        /*
         * copy next token from sConfigLine to cParsedString
         */
        sOut1 = sOut ;          /* remember where count will go */
        sOut++ ;                /* leave room */
        /*
         * save pointer to first character of token in ParsedString structure
         */
        pParStr->sToken[pParStr->wNumTokens++] = sOut ;
        sCsScanToken( &sOut, sIn, &sRemaining, sDelimiters, sStringDelimiter ) ;
        *sOut1 = sOut-sOut1-1 ;
        sOut++ ;
        /*
         * on next iteration start scanning where we left off
         */
        sIn = sRemaining ;
    }
}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: vCsExtendedStringParse - scan string into tokens
***********************************************************************
*-  Description:
*
*       This scans a string into tokens separated by arbitrary numbers of
*   user specified delimiting characters.  The output tokens are stored
*   in a PARSED_STRING structure.
*
*+  Revision History:
*       16-Mar-2000     M. Monaco       - original code
*       21-Oct-2000     S. Freyder      - add counted string support
*   
***********************************************************************
#endif

void
vCsExtendedStringParse(
    PARSED_STRING *pParStr,
    const CHAR *sConfigLine,
    const CHAR *sDelimiters
) {  
    const CHAR *sIn = sConfigLine ;
    CHAR *sOut = pParStr->cParsedString ;
    const CHAR *sRemaining ;
    CHAR *sOut1 ;

    /*
     * copy tokens to ParsedString structure
     */
    pParStr->wNumTokens = 0 ;
    while ( ( *sIn != '\0' ) && ( pParStr->wNumTokens < PARSED_STRING_MAX_TOKENS ) ) {
        /*
         * skip leading delimiters
         */
        while ( (*sIn != 0) && (strchr(sDelimiters,*sIn) != NULL) ) {
            sIn++ ;
        }    
        if ( *sIn == '\0' ) {
            break ;
        }
        /*
         * copy next token from sConfigLine to cParsedString
         */
        sOut1 = sOut ;          /* remember where count will go */
        sOut++ ;                /* leave room */
        /*
         * save pointer to first character of token in ParsedString structure
         */
        pParStr->sToken[pParStr->wNumTokens++] = sOut ;
        sCsScanQuotedTokenBinary( &sOut, sIn, &sRemaining, sDelimiters ) ;
        *sOut1 = sOut-sOut1-1 ;
        sOut++ ;
        /*
         * on next iteration start scanning where we left off
         */
        sIn = sRemaining ;
    }
}

static void
vAppendChars(
    CHAR        *sIn,
    CHAR        *sOut,
    ULONGWORD   *pulCurrentLen,
    ULONGWORD   ulMaxChars
) {
    ULONGWORD   i ;
    ULONGWORD   ulLen = strlen( sIn ) ;

    if ( ulLen == 0 ) {
        ulLen = 1 ;
    }
    for ( i = 0 ; i < ulLen ; i++ ) {
        if ( *pulCurrentLen < ulMaxChars ) {
            sOut[*pulCurrentLen] = sIn[i] ;
            (*pulCurrentLen)++ ;
        }
    }
}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: vCsPrintQuotedTokenBinary - generate printable copy of binary string
***********************************************************************
*-  Description:
*
*       This function is sort of like strcpy() except that it also
*   converts non-printable (control) characters to a printable form using
*   the same format recognized by the C compiler.
*
*-  Returns:
*       sOut
*
*+  Revision History:
*       19-Sep-2002     M. Monaco       - original code
*
***********************************************************************
#endif

void
vCsPrintQuotedTokenBinary( 
    CHAR        *sOut,          /* O -> destination to copy printable output */
    const CHAR  *sIn,           /* I -> data source */
    ULONGWORD   ulInSize,       /* I -> number of bytes to print */
    ULONGWORD   ulMaxChars      /* I size of output buffer in characters */
) {
    CHAR        ch ;
    ULONGWORD   ulLen = 0 ;
    ULONGWORD   ulMax = ulMaxChars - 1 ; /* Room for the null */
    CHAR        s[20] ;
    ULONGWORD   i ;

    for ( i = 0 ; i < ulInSize ; i++ ) {
        ch = sIn[i] ;    
        switch ( ch ) {
            case '\n' : {
                vAppendChars( "\\n", sOut, &ulLen, ulMax ) ;
                break ;
            }
            case '\t' : {
                vAppendChars( "\\t", sOut, &ulLen, ulMax ) ;
                break ;
            }
            case '\r' : {
                vAppendChars( "\\r", sOut, &ulLen, ulMax ) ;
                break ;
            }
            case '\f' : {
                vAppendChars( "\\f", sOut, &ulLen, ulMax ) ;
                break ;
            }
            case '\\' : {
                vAppendChars( "\\\\", sOut, &ulLen, ulMax ) ;
                break ;
            }
            case '\"' : {
                vAppendChars( "\\\"", sOut, &ulLen, ulMax ) ;
                break ;
            }
            default : {
                if ( ( ch >= ' ' ) && ( ch < 127 ) ) {
                    s[0] = ch ;
                    s[1] = '\0' ;
                    vAppendChars( s, sOut, &ulLen, ulMax ) ;
                }
                else {
                    sprintf( s, "\\x%02x", ch ) ;
                    vAppendChars( s, sOut, &ulLen, ulMax ) ;
                }
                break ;
            }
        }
    }
    vAppendChars( "", sOut, &ulLen, ulMax+1 ) ;     /* terminate output string */
}
