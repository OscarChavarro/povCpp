#ifndef __VSDK_FIXED_POINT__
#define __VSDK_FIXED_POINT__

#include "vsdk/toolkit/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.h"

/**
The arithmetic of the fixed point numbers of FixedPointDefs.h, as the Doom engine does it
*/
class FixedPoint
{
  public:
    static fixed_t fixedMul(fixed_t a, fixed_t b);

    /**
    INT_MIN or INT_MAX, with the sign of the quotient, when it does not fit
    */
    static fixed_t fixedDiv(fixed_t a, fixed_t b);
};

#endif
