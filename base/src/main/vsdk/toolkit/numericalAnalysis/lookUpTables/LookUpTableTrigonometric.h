#ifndef __VSDK_LOOK_UP_TABLE_TRIGONOMETRIC__
#define __VSDK_LOOK_UP_TABLE_TRIGONOMETRIC__

#include "vsdk/toolkit/numericalAnalysis/lookUpTables/LookUpTableTrigonometricDefs.h"

/**
The trigonometric functions of the binary angles of LookUpTableTrigonometricDefs.h,
in fixed point, as lookup tables (those of the Doom engine), in the order of appearance:
 finesine[10240]   - Sine lookup; serves as cosine too (finecosine
                     is a PI/2 phase shift into the same data).
 finetangent[4096] - Tangent LUT; works with BAM (12 of 16 bits,
                     effectively, by shifting).
 tantoangle[2049]  - ArcTan LUT, maps tan(angle) to angle fast.
*/
class LookUpTableTrigonometric
{
  private:
    // Re-use data, is just PI/2 phase shift.
    static const fixed_t *const finecosine;

  public:
    // Effective size is 10240.
    static const fixed_t finesine[5 * LookUpTableTrigonometricDefs::FINEANGLES / 4];

    // Effective size is 4096.
    static const fixed_t finetangent[LookUpTableTrigonometricDefs::FINEANGLES / 2];


    // Effective size is 2049;
    // The +1 size is to handle the case when x==y
    //  without additional checking.
    static const angle_t tantoangle[LookUpTableTrigonometricDefs::SLOPERANGE + 1];

    /**
    Utility function,
     called by R_PointToAngle.
    */
    static int slopeDiv(unsigned int num, unsigned int den);

    static const fixed_t *getFinecosine();

    static fixed_t finecosineUpToFineangles(unsigned int an);
};

inline const fixed_t *LookUpTableTrigonometric::getFinecosine()
{
    return finecosine;
}

/**
The cosine of a fine angle from 0 to FINEANGLES, this one included:
Strife makes FINEANGLES from a random number of 255, and the original
program then read past the table of the sines the first number of
tantoangle, 0.  Reading past the table would give what the linker puts
there.
*/
inline fixed_t LookUpTableTrigonometric::finecosineUpToFineangles(unsigned int an)
{
    return an < LookUpTableTrigonometricDefs::FINEANGLES ? finecosine[an] : 0;
}

#endif
