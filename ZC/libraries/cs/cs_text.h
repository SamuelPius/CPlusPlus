/*************************************************************************
 *  #define all the language dependent text ID's
 *************************************************************************
 */
#ifndef TEXT_IDS_DEFINED
#define TEXT_IDS_DEFINED
#define TEXT_CW_MSG_BASE                7000

#define TEXT_TEXT_ID_NOT_FOUND          1


#endif

/*************************************************************************
 * Generate the language dependent text
 *
 *  { GEN_TEXT(_txtid, _txttext) },
 *
 *      _txtid      - A unique message ID that has been defined above.
 *      _txttext    - Language dependent text
 *
 *  A sample text generation is a follows:
 *
 *      { GEN_TEXT( TEXT_COLOR,
 *                  "Colour" ) } ,
 *
 *  Note: The curly braces and the ending comma is required.
 *************************************************************************
 */
#ifdef GEN_TEXT_TABLE_TEXT

{ GEN_TEXT(TEXT_TEXT_ID_NOT_FOUND,
    "<**TEXT NOT FOUND**>" ) } ,

#endif


