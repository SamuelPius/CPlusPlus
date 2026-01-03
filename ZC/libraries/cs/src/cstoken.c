#ifdef FILE_PROLOG
**************************************************************************
*- File:  cstoken.c - Configuration token processing
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved.
*
*-  Description:
*       This file contains functions related to configuration file token
*   input and integrity checking.
*
*+  Contents:
*       EXTERNAL rCsTokenVoteSetup - Setup for token input and vote
*       EXTERNAL rCsTokenToWORDData - Convert token to INT16 data type
*       EXTERNAL rCsTokenToBOOLEANData - Convert token to BOOLEAN data type
*       EXTERNAL rCsTokenToSTRINGData - Convert token to a STRING data type
*       PRIVATE  vCsTokenVoteIni - Initialize for token vote
*
*+  Revision History:
**************************************************************************
#endif

#include <string.h>

#include "cs.h"

static const COMP_ID CompId = CS ;

MODULE_ID ;

static void
vCsTokenVoteIni(
    CS_TOKEN_VOTE *pTokens,     /* I  Pointer to token vote data */
    PARSED_STRING *pParString   /* I  Pointer to parsed token strings */
)  ;


#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name: rCsTokenVoteSetup - Setup for token input and vote
**************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*
*   #include "cs.h"
*+
*   RETCODE
*   rCsTokenVoteSetup( 
*       CS_TOKEN_VOTE *pTokens,      /* I  -> token vote */
*       PARSED_STRING *pParString,       /* I  -> tokens */
*       const char *sKeyword,        /* I  -> keyword string */
*       const INT16 wMaxTokensExpected,   /* I  Maximum tokens expected */
*       const BOOLEAN *pbRequiredToken   /* I  -> requirement indicators */
*       ) ;
*
*-  Description:
*   This function takes the information from a BOOLEAN array
*   pointed at by argument pbRequiredToken for wMaxTokensExpected 
*   elements and transfers the boolean data into an internal array. This
*   function then calls vCsTokenVoteIni which sets up the sToken
*   array in the PARSED_STRING structure by pointing the elements
*   at either a token_take_default_symbol or a token_required_value_symbol.
*   Which symbol is pointed to is determined by the boolean value
*   in the array. If the boolean array element is TRUE then the 
*   token pointer will be set to point to the token_required_value_symbol,
*   otherwise the token pointer will be set to point to the 
*   token_take_default_symbol.
*
*   The required_token_votes (total and successful) will be initialized
*   to zero by calling vCsTokenVoteIni.
*
*   After initialization, this function will call rCsConfigFindKey
*   to get the tokens from the configuration data.
*
*   This function will then do error checking on the result from
*   rCsConfigFindKey.
*
*-  Algorithm:
*   CALL CS_ENTER.
*
*   SET return_code to status_success, reason_success.
*
*   SET the internal_max_tokens_expected to the argument 
*       max_tokens_expected.
*
*   SET current_boolean_pointer to first element of boolean array.
*
*   FOR max_expected_tokens LOOP
*
*       SET internal boolean array element, token_is_a_required_value, 
*       to the current_required_token boolean.
*
*       Increment current_boolean_pointer by one element.
*
*   ENDFOR.
*
*   CALL rCsConfigFindKey to get the configuration tokens.
*
*   IF number_tokens_read is ZERO THEN
*
*       SET return_code to error_status with a reason 
*       did_not_find_keyword.
*
*       CALL CS_EXIT.
*
*       Return return_code.
*
*   ENDIF.
*
*   IF number_tokens_read is GREATER THAN max_tokens_expected THEN
*
*       SET return_code to error_status with a reason 
*       excess_tokens_found.
*
*       CALL CS_EXIT.
*
*       Return return_code.
*
*   ENDIF.
*
*   CALL vCsTokenVoteIni to setup the token_string_pointers and
*       initialize the vote counts.
*
*   CALL CS_EXIT.
*
*   Return return_code.
*
*
*-  Implicit Inputs:
*   pbRequiredToken - Pointer an array of BOOLEAN values. If an array
*             element is true, this indicates that the 
*             corresponding configuration token is a 
*             required value. If the element is false, the
*             token value can be defaulted.
*             
*
*-  Implicit Outputs:
*   pTokens->wTotalRequiredTokenVoters
*   pTokens->wSuccessfulRequiredTokenVoters
*   pTokens->wMaxTokensExpected
*   pTokens->bTokenIsaRequiredValue
*
*-  Return Values:
*   Return codes: status, reason:
*       CS_STATUS_SUCCESS, CS_M_TOKEN_SUCCESS
*       CS_STATUS_SEVERE, CS_M_TOKEN_KEYWORD_NOT_FOUND
*       CS_STATUS_ERROR, CS_M_TOKEN_EXCESS_TOKENS
*
*-  Messages Generated:
*   None
*
*+  External Calls Referenced:
*   CS_ENTER
*   CS_EXIT
*   RETURN_CODE
*   vCsTokenVoteIni
*   rCsConfigFindKey
*   
*-  Screens Displayed:
*   None
*
*-  Database Tables Accessed:
*   None
*
*-  System Dependencies:
*   None
*
*-  Notes
**************************************************************************
#endif

RETCODE
rCsTokenVoteSetup(
    CS_TOKEN_VOTE *pTokens,     /* I  -> token vote             */
    PARSED_STRING *pParString,      /* I  -> tokens                 */
    const char *sKeyword,       /* I  -> keyword string         */
    const INT16 wMaxTokensExpected, /* I  Maximum tokens expected   */
    const BOOLEAN *pbRequiredToken  /* I  -> requirement indicators */
)  {
    CS_DEF_FUNCNAME("rCsTokenVoteSetup") ;
    INT16 i ;
    BOOLEAN *pbCurrentRequirement ;
    RETCODE rResult ;

    CS_ENTER( sFuncName ) ;

    pTokens->wMaxTokensExpected = wMaxTokensExpected ; /* Capture max tokens*/

    /* 
     * Point to first element 
     */
    pbCurrentRequirement = (BOOLEAN *)pbRequiredToken ;  

    /*
     *  Capture whether the token is a required value or not.
     */
    for ( i=0 ; i < wMaxTokensExpected ; i++ )  {
    
    pTokens->bTokenIsaRequiredValue[i] = *( pbCurrentRequirement ) ;

    pbCurrentRequirement ++ ;  /* Go to next element */

    }

    /* 
     *  Get the actual tokens.
     */
    rResult = rCsConfigFindKey( (char *) sKeyword, pParString ) ;

    if ( ! CS_SUCCESS( rResult ) )  {  /* Config error */
 
        rResult = RETURN_CODE( CS_STATUS_SEVERE, 
        CS_M_TOKEN_CONFIG_FILE_ERROR ) ;

        CS_EXIT( sFuncName, rResult ) ; 

    return rResult ;

    }


    if ( pParString->wNumTokens == CS_ZERO_TOKENS ) {  /* Missed keyword */
 
        rResult = RETURN_CODE( CS_STATUS_SEVERE, 
        CS_M_TOKEN_KEYWORD_NOT_FOUND ) ;

        CS_EXIT( sFuncName, rResult ) ; 

    return rResult ;

    }

    if ( (pParString->wNumTokens) > wMaxTokensExpected )  {  /* Excess tokens */
 
        rResult = RETURN_CODE( CS_STATUS_ERROR, 
        CS_M_TOKEN_EXCESS_TOKENS ) ;

        CS_EXIT( sFuncName, rResult ) ; 

        return rResult ;
    }

    vCsTokenVoteIni( pTokens,       /* Ini the token pointers and counts */
             pParString) ;

    CS_EXIT( sFuncName, rResult ) ; 

    return RETURN_CODE( CS_STATUS_SUCCESS, CS_M_TOKEN_SUCCESS) ;

}





#ifdef PRIVATE_PROLOG
***************************************************************************
*-  Name: vCsTokenVoteIni - Initialize for token vote
**************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*
*   #include "cs.h"
*+
*   static void
*   vCsTokenVoteIni( 
*       CS_TOKEN_VOTE *pTokens,     /* I  Pointer to token vote data */
*       PARSED_STRING *pParString   /* I  Pointer to parsed token strings */
*       ) ;
*
*-  Description:
*   This function sets up the token string array to point to either
*   a token_take_default_symbol or a token_required_value_symbol.
*   Which symbol is pointed to is determined by the boolean value
*   in the bTokenIsaRequiredValue array pointed to by argument pTokens.
*   If the boolean array element is TRUE then the token pointer will be
*   set to point to the token_required_value_symbol, otherwise
*   the token pointer will be set to point to the token_take_default_symbol.
*
*   The token pointers are only set for those tokens that exceed
*   the number of tokens found and that are less than max tokens
*   expected.
*
*-  Return Values:
*   None
**************************************************************************
#endif
static void
vCsTokenVoteIni(
    CS_TOKEN_VOTE *pTokens,     /* I  Pointer to token vote data */
    PARSED_STRING *pParString   /* I  Pointer to parsed token strings */
)  {
    CS_DEF_FUNCNAME("vCsTokenVoteIni") ;
    static char sDefault[] = { CS_TOKEN_TAKE_DEFAULT } ;
    static char sRequired[] = { CS_TOKEN_REQUIRED_VALUE } ;
    int i ;

    CS_ENTER( sFuncName ) ;

    for ( i=pParString->wNumTokens ; i < pTokens->wMaxTokensExpected ; i++ )  {

    if ( pTokens->bTokenIsaRequiredValue[i] )  {

        pParString->sToken[i] = sRequired ;  /* A requird value */

    }
    else  {

        pParString->sToken[i] = sDefault ;  /* A defaultable value */

    }
    }

    pTokens->sDefault = sDefault ;
    pTokens->sRequired = sRequired ;
    pTokens->wTotalRequiredTokenVoters = 0 ;
    pTokens->wSuccessfulRequiredTokenVoters = 0 ;

    CS_EXIT( sFuncName, 
    RETURN_CODE( CS_STATUS_SUCCESS, CS_M_TOKEN_SUCCESS ) ) ; 

}



#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name: rCsTokenToWORDData - Convert token to INT16 data type
**************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*
*   #include "cs.h"
*+
*   RETCODE
*   rCsTokenToWORDData( 
*       const INT16 wTokenIndex,    /* I  External data token index */
*       CS_TOKEN_VOTE *pTokens, /* I  Pointer to token string data */
*       PARSED_STRING *pParString,  /* I  Pointer to parsed string */
*       INT16  *pwTokenValueTaker,  /* I  Pointer to value receiver */
*       const INT16 wDefaultValue,  /* I  Default value */
*       const INT16 wRangeLow,  /* I  Range lower limit */
*       const INT16 wRangeHigh, /* I  Range high limit */
*       const BOOLEAN bAllowZero    /* I  If true, allow zero token value */
*       ) ;
*
*-  Description:
*   This function converts a token to a INT16 data type and places the 
*   result in the storage pointed to by pwTokenValueTaker argument.
*   This function does a range check and a zero check.
*
*   If the token value is outside the range allowed, its value will
*   be forced back in bounds. If the value is zero and bAllowZero is
*   false, a return code error will be returned. 
*
*   If the token is a required value (cannot be defaulted) then it
*   will be registered as a voter in the required_token_vote. If
*   the token successfully passes the checks, a vote will be added
*   to the successful required token vote. If a required token
*   fails to pass, then no success vote will be made.
*
*-  Algorithm:
*   SET return_code to success.
*
*   IF the token is a required value (It cannot be defaulted but must
*   be supplied from the configuration file.) THEN
*
*       Add one to the total_required_voters_count to register this
*       token as a required value.
*
*       IF the token is equal to the token_required_value_symbol THEN
*       
*       SET the return_code to error_status with a reason that
*           a required value is missing.
*
*       CALL CS_EXIT.
*
*       Return the return_code without voting success.
*
*       ENDIF.
*
*       IF the token is equal to the token_take_default_symbol THEN
*       
*       SET the return_code to error_status with a reason that
*           a required value is missing since this is a 
*           required value.
*
*       CALL CS_EXIT.
*
*       Return the return_code without voting success.
*
*       ENDIF.
*
*   ELSE
*
*       IF the token is equal to the token_required_value_symbol THEN
*
*           Add one to the total_required_voters_count to cause a vote
*           difference between the total voters and the successful
*           voters.
*
*       SET the return_code to error_status with a reason that
*           an illegal token value, token_required_value_symbol,
*           has been found for a non-required value.
*
*       CALL CS_EXIT.
*
*       Return the return_code without voting success.
*
*       ENDIF.
*
*   ENDIF.
*
*   IF the token is equal to the token_take_default_symbol THEN
*
*       SET the token_value_taker to the default_value.
*
*   ELSE
*
*       CALL library function atoi to convert the token to an integer
*       data value and cast that value to a INT16 value which is
*       placed in token_value_taker.
*
*       IF the token_value_taker is equal to ZERO THEN
*
*       IF the token_value_taker is NOT allowed to be ZERO THEN
*
*               Add one to the total_required_voters_count to cause a vote
*               difference between the total voters and the successful
*               voters.
*
*           SET the return_code to error_status with a reason that
*               an illegal zero value token value
*               has been found.
*
*           CALL CS_EXIT.
*
*           Return the return_code without voting success.
*           
*       ENDIF.
*
*       ELSE
*
*       IF the token_value_taker is below the range_low THEN
*
*           SET token_value_taker to range_low.
*
*           SET the return_code to error_status with a reason that
*               the token value is below bounds and that it has
*           been adjusted to the lower bound.
*
*           CALL CS_EXIT.
*
*           Return the return_code without voting success.
*           
*       ENDIF.
*
*       IF the token_value_taker is above the range_high THEN
*
*           SET token_value_taker to range_high.
*
*           SET the return_code to error_status with a reason that
*               the token value is above bounds and that it has
*           been adjusted to the upper bound.
*           
*           CALL CS_EXIT.
*
*           Return the return_code without voting success.
*
*       ENDIF.
*
*       ENDIF.
*
*   ENDIF.
*
*   IF the token is a required value THEN
*
*       ADD one to the successful_voters_count to register that a
*       required token value has been found and it has passed
*       the bounds and zero check.
*
*   ENDIF.
*
*   CALL CS_EXIT.
*
*   Return the return_code.
*
*-  Implicit Inputs:
*   wTokenIndex     - This index points to the element in the
*                 sToken array that is part of the 
*                 PARSED_STRING structure pointed to by
*                 argument pParString. That element points
*                 to the token string that is to be
*                 converted to a INT16 data value.
*
*   pParString->sToken[wTokenIndex] - Token string pointer
*
*   pTokens         - This argument points to the structure
*                 where the votes and required value
*                 indicators are kept.
*
*   pTokens->bTokenIsaRequiredValue[wTokenIndex] - Requirement indicator
*
*
*-  Implicit Outputs:
*   pTokens->wTotalRequiredTokenVoters
*   pTokens->wSuccessfulRequiredTokenVoters
*
*-  Return Values:
*   Return codes: status, reason:
*       CS_STATUS_SUCCESS, CS_M_TOKEN_SUCCESS
*       CS_STATUS_ERROR, CS_M_TOKEN_REQ_VALUE_MISSING
*       CS_STATUS_ERROR, CS_M_TOKEN_ILLEGAL_TOKEN
*       CS_STATUS_ERROR, CS_M_TOKEN_ILLEGAL_ZERO_VALUE
*       CS_STATUS_ERROR, CS_M_TOKEN_BELOW_BOUNDS_MOD
*       CS_STATUS_ERROR, CS_M_TOKEN_ABOVE_BOUNDS_MOD
*
*-  Messages Generated:
*   None
*
*+  External Calls Referenced:
*   CS_ENTER
*   CS_EXIT
*   RETURN_CODE
*   strcmp
*   atoi
*   
*-  Screens Displayed:
*   None
*
*-  Database Tables Accessed:
*   None
*
*-  System Dependencies:
*   None
*
*-  Notes
**************************************************************************
#endif

RETCODE
rCsTokenToWORDData(
    const INT16 wTokenIndex,    /* I  External data token index */
    CS_TOKEN_VOTE *pTokens, /* I  Pointer to token string data */
    PARSED_STRING *pParString,  /* I  Pointer to parsed string */
    INT16  *pwTokenValueTaker,  /* I  Pointer to value receiver */
    const INT16 wDefaultValue,  /* I  Default value */
    const INT16 wRangeLow,  /* I  Range lower limit */
    const INT16 wRangeHigh, /* I  Range high limit */
    const BOOLEAN bAllowZero    /* I  If true, allow zero token value */
)  {
    CS_DEF_FUNCNAME("rCsTokenToWORDData") ;
    RETCODE rResult ;

    CS_ENTER( sFuncName ) ;

    rResult = RETURN_CODE( CS_STATUS_SUCCESS, CS_M_TOKEN_SUCCESS ) ; 

    /*
     *  Test for a required token value.
     */
    if (pTokens->bTokenIsaRequiredValue[wTokenIndex] )  {

    /*
         *  Register as a voter by adding one to
     *  'Required Total Voters Count' because this is
     *  a required value.
     */
    (pTokens->wTotalRequiredTokenVoters)++ ;

        if ( strcmp(pParString->sToken[wTokenIndex], 
        CS_TOKEN_REQUIRED_VALUE ) == CS_TOKENS_MATCH )  {

        rResult = RETURN_CODE( CS_STATUS_ERROR, 
        CS_M_TOKEN_REQ_VALUE_MISSING ) ; 

            CS_EXIT( sFuncName, rResult  ) ; 

        return rResult ;

    }

        if ( strcmp(pParString->sToken[wTokenIndex], 
        CS_TOKEN_TAKE_DEFAULT ) == CS_TOKENS_MATCH )  {

        rResult = RETURN_CODE( CS_STATUS_ERROR, 
        CS_M_TOKEN_REQ_VALUE_MISSING ) ; 

            CS_EXIT( sFuncName, rResult  ) ; 

        return rResult ;

    }

    }
    else  {

        if ( strcmp(pParString->sToken[wTokenIndex], 
        CS_TOKEN_REQUIRED_VALUE ) == CS_TOKENS_MATCH ) {

        /*
             *  Register as a voter by adding one to
         *  'Required Total Voters Count' which will cause
         *  mismatch between the total voters and the
         *  successful voters.
         */
        (pTokens->wTotalRequiredTokenVoters)++ ;

        rResult = RETURN_CODE( CS_STATUS_ERROR, 
        CS_M_TOKEN_ILLEGAL_TOKEN ) ; 

            CS_EXIT( sFuncName, rResult ) ; 

        return rResult ;

    }

    }

    if ( strcmp(pParString->sToken[wTokenIndex],
    CS_TOKEN_TAKE_DEFAULT ) == CS_TOKENS_MATCH ) {

    *pwTokenValueTaker = wDefaultValue ; /* Take the default value */

    }
    else  {

    /*
     *  Call library function atoi to convert the token into a
     *  INT16 integer.
     */
    *pwTokenValueTaker = (INT16) atoi( pParString->sToken[wTokenIndex] ) ; 

    /*
     *  If value is zero, check for zero not allowed. If zero, consider 
     *      the value to be invalid and force to the default. Exit
     *      without voting success.
     */
    if ( *pwTokenValueTaker == 0 )  {

        if ( ! ( bAllowZero ) )   {

            *pwTokenValueTaker = wDefaultValue ; /* Take the default */

            /*
                 *  Register as a voter by adding one to
             *  'Required Total Voters Count' which will cause
             *  mismatch between the total voters and the
             *  successful voters.
             */
            (pTokens->wTotalRequiredTokenVoters)++ ;

            rResult = RETURN_CODE( CS_STATUS_ERROR, 
            CS_M_TOKEN_ILLEGAL_ZERO_VALUE ) ; 

            CS_EXIT( sFuncName, rResult ) ; 

        /*
         *  Return without voting success.
         */

        return rResult ;

        }

        }
    else  {

        if ( *pwTokenValueTaker < wRangeLow )  {

        *pwTokenValueTaker =  wRangeLow ;  /* Force up to lower limit */

            rResult = RETURN_CODE( CS_STATUS_ERROR, 
            CS_M_TOKEN_BELOW_BOUNDS_MOD ) ; 

            CS_EXIT( sFuncName, rResult ) ; 

        /*
         *  Return without voting success.
         */

        return rResult ;

        }

        if ( *pwTokenValueTaker > wRangeHigh )  {

        *pwTokenValueTaker =  wRangeHigh ;  /* Force to upper. limit */

            rResult = RETURN_CODE( CS_STATUS_ERROR, 
            CS_M_TOKEN_ABOVE_BOUNDS_MOD ) ; 

            CS_EXIT( sFuncName, rResult ) ; 

        /*
         *  Return without voting success.
         */

        return rResult ;

        }

    }

    }

    if ( pTokens->bTokenIsaRequiredValue[wTokenIndex] )  {

    ( pTokens->wSuccessfulRequiredTokenVoters)++ ;  /* Vote Success */

    }

    CS_EXIT( sFuncName, rResult ) ; 

    return rResult ;

}





#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name: rCsTokenToBOOLEANData - Convert token to BOOLEAN data type
**************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*
*   #include "cs.h"
*+
*   RETCODE
*   rCsTokenToBOOLEANData( 
*       const INT16 wTokenIndex,       /* I  External data token index */
*       CS_TOKEN_VOTE *pTokens,    /* I  Pointer to token string data */
*       PARSED_STRING *pParString,     /* I  Pointer to parsed string */
*       BOOLEAN *pbTokenValueTaker,    /* I  Pointer to value receiver */
*       const BOOLEAN bDefaultValue    /* I  Default value */
*       ) ;
*
*-  Description:
*   This function converts a token to a BOOLEAN data type and places the 
*   result in the storage pointed to by pbTokenValueTaker argument.
*
*   If the token is a required value (cannot be defaulted) then it
*   will be registered as a voter in the required_token_vote. If
*   the token successfully passes the checks, a vote will be added
*   to the successful required token vote. If a required token
*   fails to pass, then no success vote will be made.
*
*-  Algorithm:
*   SET return_code to success.
*
*   IF the token is a required value (It cannot be defaulted but must
*   be supplied from the configuration file.) THEN
*
*       Add one to the total_required_voters_count to register this
*       token as a required value.
*
*       IF the token is equal to the token_required_value_symbol THEN
*       
*       SET the return_code to error_status with a reason that
*           a required value is missing.
*
*       CALL CS_EXIT.
*
*       Return the return_code without voting success.
*
*       ENDIF.
*
*       IF the token is equal to the token_take_default_symbol THEN
*       
*       SET the return_code to error_status with a reason that
*           a required value is missing since this is a 
*           required value.
*
*       CALL CS_EXIT.
*
*       Return the return_code without voting success.
*
*       ENDIF.
*
*   ELSE
*
*       IF the token is equal to the token_required_value_symbol THEN
*
*           Add one to the total_required_voters_count to cause a vote
*           difference between the total voters and the successful
*           voters.
*
*       SET the return_code to error_status with a reason that
*           an illegal token value, token_required_value_symbol,
*           has been found for a non-required value.
*
*       CALL CS_EXIT.
*
*       Return the return_code without voting success.
*
*       ENDIF.
*
*   ENDIF.
*
*   IF the token is equal to the token_take_default_symbol THEN
*
*       SET the token_value_taker to the default_value.
*
*   ELSE
*
*       IF the token is equal to a "T" THEN
*
*       SET token_value_taker to TRUE.
*
*       ELSE IF the token is equal to a "TRUE" THEN
*
*       SET token_value_taker to TRUE.
*
*       ELSE IF the token is equal to a "F" THEN
*
*       SET token_value_taker to FALSE.
*
*       ELSE IF the token is equal to a "FALSE" THEN
*
*       SET token_value_taker to FALSE.
*
*       ELSE
*
*           Add one to the total_required_voters_count to cause a vote
*       difference between the total voters and the successful
*       voters.
*
*       SET the return_code to error_status with a reason that
*       an unrecognized boolean value token value has been found.
*
*       CALL CS_EXIT.
*
*       Return the return_code without voting success.
*
*       ENDIF.
*
*   ENDIF.
*
*   IF the token is a required value THEN
*
*       ADD one to the successful_voters_count to register that a
*       required token value has been found.
*
*   ENDIF.
*
*   CALL CS_EXIT.
*
*   Return the return_code.
*
*-  Implicit Inputs:
*   wTokenIndex     - This index points to the element in the
*                 sToken array that is part of the 
*                 PARSED_STRING structure pointed to by
*                 argument pParString. That element points
*                 to the token string that is to be
*                 converted to a BOOLEAN data value.
*
*   pParString->sToken[wTokenIndex] - Token string pointer
*
*   pTokens         - This argument points to the structure
*                 where the votes and required value
*                 indicators are kept.
*
*   pTokens->bTokenIsaRequiredValue[wTokenIndex] - Requirement indicator
*
*-  Implicit Outputs:
*   pTokens->wTotalRequiredTokenVoters
*   pTokens->wSuccessfulRequiredTokenVoters
*
*-  Return Values:
*   Return codes: status, reason:
*       CS_STATUS_SUCCESS, CS_M_TOKEN_SUCCESS
*       CS_STATUS_ERROR, CS_M_TOKEN_REQ_VALUE_MISSING
*       CS_STATUS_ERROR, CS_M_TOKEN_ILLEGAL_TOKEN
*       CS_STATUS_ERROR, CS_M_TOKEN_UNREC_BOOLEAN_VALUE
*
*-  Messages Generated:
*   None
*
*+  External Calls Referenced:
*   CS_ENTER
*   CS_EXIT
*   RETURN_CODE
*   strcmp
*   
*   
*-  Screens Displayed:
*   None
*
*-  Database Tables Accessed:
*   None
*
*-  System Dependencies:
*   None
*
*-  Notes
**************************************************************************
#endif

RETCODE
rCsTokenToBOOLEANData(
    const INT16 wTokenIndex,       /* I  External data token index */
    CS_TOKEN_VOTE *pTokens,    /* I  Pointer to token string data */
    PARSED_STRING *pParString,     /* I  Pointer to parsed string */
    BOOLEAN *pbTokenValueTaker,    /* I  Pointer to value receiver */
    const BOOLEAN bDefaultValue    /* I  Default value */
)  {
    CS_DEF_FUNCNAME("rCsTokenToBOOLEANData") ;
    RETCODE rResult ;

    CS_ENTER( sFuncName ) ;

    rResult = RETURN_CODE( CS_STATUS_SUCCESS, CS_M_TOKEN_SUCCESS ) ; 

    /*
     *  Test for a required token value.
     */
    if ( pTokens->bTokenIsaRequiredValue[wTokenIndex] )  {

    /*
         *  Register as a voter by adding one to
     *  'Required Total Voters Count'.
     */
    (pTokens->wTotalRequiredTokenVoters)++ ;

        if ( strcmp(pParString->sToken[wTokenIndex], 
        CS_TOKEN_REQUIRED_VALUE ) == CS_TOKENS_MATCH ) {

        rResult = RETURN_CODE( CS_STATUS_ERROR, 
        CS_M_TOKEN_REQ_VALUE_MISSING ) ; 

            CS_EXIT( sFuncName, rResult ) ; 

        return rResult ;

    }

        if ( strcmp(pParString->sToken[wTokenIndex], 
        CS_TOKEN_TAKE_DEFAULT ) == CS_TOKENS_MATCH ) {

        rResult = RETURN_CODE( CS_STATUS_ERROR, 
        CS_M_TOKEN_REQ_VALUE_MISSING ) ; 

            CS_EXIT( sFuncName, rResult ) ; 

        return rResult ;

    }

    }
    else  {

        if ( strcmp(pParString->sToken[wTokenIndex],
        CS_TOKEN_REQUIRED_VALUE ) == CS_TOKENS_MATCH   ) {

        /*
             *  Register as a voter by adding one to
         *  'Required Total Voters Count' which will cause
         *  a mismatch between the total voters and the
         *  successful voters.
         */
        (pTokens->wTotalRequiredTokenVoters)++ ;

        rResult = RETURN_CODE( CS_STATUS_ERROR, 
        CS_M_TOKEN_ILLEGAL_TOKEN ) ; 

            CS_EXIT( sFuncName, rResult ) ; 

        return rResult ;

    }

    }

    if ( strcmp(pParString->sToken[wTokenIndex],
    CS_TOKEN_TAKE_DEFAULT ) == CS_TOKENS_MATCH   )  {

    *pbTokenValueTaker = bDefaultValue ; /* Take the default value */

    }
    else  {

        if ( strcmp(pParString->sToken[wTokenIndex], "T") == 
        CS_TOKENS_MATCH  )  {

        *pbTokenValueTaker = TRUE ; 

    }
    else if ( strcmp(pParString->sToken[wTokenIndex], "TRUE") == 
        CS_TOKENS_MATCH  )  {

        *pbTokenValueTaker = TRUE ; 

    }
    else if ( strcmp(pParString->sToken[wTokenIndex], "F") == 
        CS_TOKENS_MATCH  )  {

        *pbTokenValueTaker = FALSE ; 

    }
    else if ( strcmp(pParString->sToken[wTokenIndex], "FALSE") == 
        CS_TOKENS_MATCH  )  {

        *pbTokenValueTaker = FALSE ; 

    }
    else  {

        *pbTokenValueTaker = bDefaultValue ; /* Take the default value */

        rResult = RETURN_CODE( CS_STATUS_ERROR, 
            CS_M_TOKEN_UNREC_BOOLEAN_VALUE ) ; 

            CS_EXIT( sFuncName, rResult ) ; 

        return rResult ;

    }

    }

    if ( pTokens->bTokenIsaRequiredValue[wTokenIndex] )  {

    (pTokens->wSuccessfulRequiredTokenVoters)++ ;

    }

    CS_EXIT( sFuncName, rResult ) ; 

    return rResult ;

}


#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name: rCsTokenToSTRINGData - Convert token to a STRING data type
**************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*
*   #include "cs.h"
*+
*   RETCODE
*   rCsTokenToSTRINGData( 
*       const INT16 wTokenIndex,       /* I  External data token index */
*       CS_TOKEN_VOTE *pTokens,    /* I  Pointer to token string data */
*       PARSED_STRING *pParString,     /* I  Pointer to parsed string */
*       char *sTokenValueTaker,    /* I  Pointer to value receiver */
*       const char *sDefaultValue,     /* I  Default value */
*       const INT16 wMaxStringLength       /* I  Max string length allowed */
*       ) ;
*
*-  Description:
*   This function converts a token to a STRING data type and places the 
*   result in the storage pointed to by sTokenValueTaker argument.
*
*   If the token is a required value (cannot be defaulted) then it
*   will be registered as a voter in the required_token_vote. If
*   the token successfully passes the checks, a vote will be added
*   to the successful required token vote. If a required token
*   fails to pass, then no success vote will be made.
*
*-  Algorithm:
*   SET return_code to success.
*
*   IF the token is a required value (It cannot be defaulted but must
*   be supplied from the configuration file.) THEN
*
*       Add one to the total_required_voters_count to register this
*       token as a required value.
*
*       IF the token is equal to the token_required_value_symbol THEN
*       
*       SET the return_code to error_status with a reason that
*           a required value is missing.
*
*       CALL CS_EXIT.
*
*       Return the return_code without voting success.
*
*       ENDIF.
*
*       IF the token is equal to the token_take_default_symbol THEN
*       
*       SET the return_code to error_status with a reason that
*           a required value is missing since this is a 
*           required value.
*
*       CALL CS_EXIT.
*
*       Return the return_code without voting success.
*
*       ENDIF.
*
*   ELSE
*
*       IF the token is equal to the token_required_value_symbol THEN
*
*           Add one to the total_required_voters_count to cause a vote
*           difference between the total voters and the successful
*           voters.
*
*       SET the return_code to error_status with a reason that
*           an illegal token value, token_required_value_symbol,
*           has been found for a non-required value.
*
*       CALL CS_EXIT.
*
*       Return the return_code without voting success.
*
*       ENDIF.
*
*   ENDIF.
*
*   IF the length of the token is greater than the 
*       maximum_allowed_string_length THEN
*
*       COPY the token into the token_value_taker up to
*       (maximum_allowed_string_length plus 1).
*   
*       SET the last char in the token_value_taker to NULL.
*       
*       SET the return_code to error_status with a reason that
*           the token is too long.
*
*       CALL CS_EXIT.
*
*       Return the return_code without voting success.
*
*   ENDIF.
*
*   IF the token is equal to the token_take_default_symbol THEN
*
*       Copy the default_string to the token_value_taker_string for
*       up to (maximum_allowed_string_length + 1) characters.
*
*   ELSE
*
*       Copy the token_string to the token_value_taker_string for
*       up to (maximum_allowed_string_length + 1) characters.
*
*   ENDIF.
*
*   IF the token is a required value THEN
*
*       ADD one to the successful_voters_count to register that a
*       required token value has been found.
*
*   ENDIF.
*
*   CALL CS_EXIT.
*
*   Return the return_code.
*
*-  Implicit Inputs:
*   wTokenIndex     - This index points to the element in the
*                 sToken array that is part of the 
*                 PARSED_STRING structure pointed to by
*                 argument pParString. That element points
*                 to the token string that is to be
*                 converted to a STRING data value.
*
*   pParString->sToken[wTokenIndex] - Token string pointer
*
*   pTokens         - This argument points to the structure
*                 where the votes and required value
*                 indicators are kept.
*
*   pTokens->bTokenIsaRequiredValue[wTokenIndex] - Requirement indicator
*
*-  Implicit Outputs:
*   pTokens->wTotalRequiredTokenVoters
*   pTokens->wSuccessfulRequiredTokenVoters
*
*-  Return Values:
*   Return codes: status, reason:
*       CS_STATUS_SUCCESS, CS_M_TOKEN_SUCCESS
*       CS_STATUS_ERROR, CS_M_TOKEN_REQ_VALUE_MISSING
*       CS_STATUS_ERROR, CS_M_TOKEN_ILLEGAL_TOKEN
*       CS_STATUS_ERROR, CS_M_TOKEN_TOO_LONG_TRUNCATED
*
*-  Messages Generated:
*   None
*
*+  External Calls Referenced:
*   CS_ENTER
*   CS_EXIT
*   strcmp
*   sCsStrnCpy
*   
*-  Screens Displayed:
*   None
*
*-  Database Tables Accessed:
*   None
*
*-  System Dependencies:
*   None
*
*-  Notes
**************************************************************************
#endif

RETCODE
rCsTokenToSTRINGData(
    const INT16 wTokenIndex,       /* I  External data token index */
    CS_TOKEN_VOTE *pTokens,    /* I  Pointer to token string data */
    PARSED_STRING *pParString,     /* I  Pointer to parsed string */
    char *sTokenValueTaker,    /* I  Pointer to value receiver */
    const char *sDefaultValue,     /* I  Default value */
    const INT16 wMaxStringLength       /* I  Max string length allowed */
)  {
    CS_DEF_FUNCNAME("rCsTokenToSTRINGData") ;
    RETCODE rResult ;
    char *sStrPtr ;

    CS_ENTER( sFuncName ) ;

    rResult = RETURN_CODE( CS_STATUS_SUCCESS, CS_M_TOKEN_SUCCESS ) ; 

    /*
     *  Test for a required token value.
     */
    if ( pTokens->bTokenIsaRequiredValue[wTokenIndex] )  {

    /*
         *  Register as a voter by adding one to
     *  'Required Total Voters Count'.
     */
    (pTokens->wTotalRequiredTokenVoters)++ ;

        if ( strcmp(pParString->sToken[wTokenIndex], 
        CS_TOKEN_REQUIRED_VALUE ) == CS_TOKENS_MATCH ) {

        rResult = RETURN_CODE( CS_STATUS_ERROR, 
        CS_M_TOKEN_REQ_VALUE_MISSING ) ; 

            CS_EXIT( sFuncName, rResult ) ; 

        return rResult ;    /* Missing required value */

    }

        if ( strcmp(pParString->sToken[wTokenIndex], 
        CS_TOKEN_TAKE_DEFAULT) == CS_TOKENS_MATCH ) {

        rResult = RETURN_CODE( CS_STATUS_ERROR, 
        CS_M_TOKEN_REQ_VALUE_MISSING ) ; 

            CS_EXIT( sFuncName, rResult ) ; 

        return rResult ;    /* Missing required value */

    }

    }
    else  {

        if ( strcmp(pParString->sToken[wTokenIndex],
        CS_TOKEN_REQUIRED_VALUE ) == CS_TOKENS_MATCH  ) {

        rResult = RETURN_CODE( CS_STATUS_ERROR, 
        CS_M_TOKEN_ILLEGAL_TOKEN ) ; 

            CS_EXIT( sFuncName, rResult ) ; 

        return rResult ;

    }

    }

    if ( strlen( pParString->sToken[wTokenIndex]) >
        (unsigned)wMaxStringLength )  {

    sCsStrnCpy( sTokenValueTaker, pParString->sToken[wTokenIndex], 
         (INT16)(wMaxStringLength + 1) ) ;

    rResult = RETURN_CODE( CS_STATUS_ERROR, 
        CS_M_TOKEN_TOO_LONG_TRUNCATED ) ; 

    sStrPtr = pParString->sToken[wTokenIndex] ;

    sStrPtr[wMaxStringLength] = NULL_CHAR ; /* Insure str. terminates */

        CS_EXIT( sFuncName, rResult ) ; 

    return rResult ;

    }

    if ( strcmp( pParString->sToken[wTokenIndex],
    CS_TOKEN_TAKE_DEFAULT ) == CS_TOKENS_MATCH )  {

    sCsStrnCpy( sTokenValueTaker, sDefaultValue, 
         (INT16)( wMaxStringLength + 1 ) ) ;

    }
    else  {

    sCsStrnCpy( sTokenValueTaker, pParString->sToken[wTokenIndex], 
         (INT16)( wMaxStringLength + 1 ) ) ;

    }

    if ( pTokens->bTokenIsaRequiredValue[wTokenIndex] )  {

    (pTokens->wSuccessfulRequiredTokenVoters)++ ;

    }

    CS_EXIT( sFuncName, rResult ) ; 

    return rResult ;

}


