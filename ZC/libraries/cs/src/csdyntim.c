/* CSDYNTIM.C - Dynamic time string support. */

#include "cs.h"
#include "csstreqv.h"
#include <string.h>

static char *psVars[] = {
    "yy","cc","YYYY","MM","MON","MMM","D","DD","DDD","DAY","hh","mm","ss"
} ;
static char *psMonthNames[] = {
    "January", "Febuary", "March", "April",
    "May", "June", "July", "August",
    "September", "October", "November", "December"
} ;
static char *psWeekDayNames[] = {
    "Sunday", "Monday", "Tuesday", "Wednesday",
    "Thursday", "Friday", "Saturday"
} ;

#define N_VARS ((sizeof psVars)/(sizeof psVars[0]))

static void
vGetVariable(
    CS_DYNSTR_INFO *p
){
    char *sValue = p->sValue ;
    struct tm *pTime = p->pvParam ;

    switch (p->sName[0])  {
        case 'y':  {        /* 2-digit year */
            sprintf(sValue,"%02d",pTime->tm_year%100) ;
            break ;
        }
        case 'c':  {        /* 2-digit century */
            sprintf(sValue,"%02d",(pTime->tm_year/100)+19) ;
            break ;
        }
        case 'Y':  {        /* 4-digit year */
            sprintf(sValue,"%4d",pTime->tm_year+1900) ;
            break ;
        }
        case 'M':  {        /* 2-digit month */
            if (strcmp(p->sName,"MON") == 0)  { /* 3-letter month name */
                strcpy(sValue,psMonthNames[pTime->tm_mon]) ;
            }
            if (strcmp(p->sName,"MMM") == 0)  { /* 3-letter month name */
                strncpy(sValue,psMonthNames[pTime->tm_mon],3) ;
                sValue[3] = 0 ;
            }
            else  {
                sprintf(sValue,"%02d",pTime->tm_mon+1) ;
            }
            break ;
        }
        case 'D':  {
            if (strcmp(p->sName,"DAY") == 0)  { /* day of week name */
                strcpy(sValue,psWeekDayNames[pTime->tm_wday]) ;
            }
            else if (strcmp(p->sName,"DDD") == 0) { /* 3 letter day name */
                strncpy(sValue,psWeekDayNames[pTime->tm_wday],3) ;
                sValue[3] = 0 ;
            }
            else if (strcmp(p->sName,"DD") == 0) {/* two digit day of month, with leading zero */
                sprintf(sValue,"%02d",pTime->tm_mday) ; 
            }
            else { /* "D", two digit day of month, with no leading zero */
                sprintf(sValue,"%2d",pTime->tm_mday) ; 
            }
            break ;
        }
        case 'h':  {        /* hour */
            sprintf(sValue,"%02d",pTime->tm_hour) ;
            break ;
        }
        case 'm':  {        /* minute */
            sprintf(sValue,"%02d",pTime->tm_min) ;
            break ;
        }
        case 's':  {
            sprintf(sValue,"%02d",pTime->tm_sec) ;
            break ;
        }
    }
}

void
vCsDynstrTime(
    CS_STR_LIST *pList,
    struct tm *pTime
){
    unsigned i ;

    for (i=0 ; i<N_VARS ; i++)  {
        vCsAddDynamicStrEquiv(pList,psVars[i],16,vGetVariable,pTime) ;
    }
}
