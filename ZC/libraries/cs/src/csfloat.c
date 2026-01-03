#include "cs.h"

#define FLOAT_SCALE ((double)100000000.0)
#define FLOAT_ROUND (0.5*(1.0/FLOAT_SCALE))

void
vCsDoubleToFloatNumber(
    double Double,
    CS_FLOAT_NUMBER *pFloatNumber
){
    double dFrac ;

    pFloatNumber->lInteger = (LONGWORD)(Double) ;
    dFrac = (Double-((double)pFloatNumber->lInteger))+FLOAT_ROUND ;
    pFloatNumber->lFrac = (LONGWORD)(dFrac*FLOAT_SCALE*10.0) ;
    pFloatNumber->lFrac /= 10 ;
}

double
dCsFloatNumberToDouble(
    CS_FLOAT_NUMBER *pFloatNumber
){
    return(((double)pFloatNumber->lInteger)+
        (((double)pFloatNumber->lFrac)/FLOAT_SCALE)) ;
}
    
