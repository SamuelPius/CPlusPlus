#include "cs.h"
#include "csintrnl.h"

#define GEN_MESSAGE_TEXT

ARCS_MSG const ArcsMsgTab[] = {
#include "cs_msgs.h"
#include "mh_msgs.h"
{ 0,0,0,NULL }   /* make sure last comma in last decl in last file is ok */
} ;

UWORD uwNumArcsMsgs = (((sizeof ArcsMsgTab)/(sizeof ArcsMsgTab[0]))-1) ;

void
vCsMsgs(
    void
){
}
