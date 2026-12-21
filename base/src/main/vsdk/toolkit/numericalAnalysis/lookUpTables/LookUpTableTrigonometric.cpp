#include "vsdk/toolkit/numericalAnalysis/lookUpTables/LookUpTableTrigonometric.h"

// to get a global angle from cartesian coordinates, the coordinates are
// flipped until they are in the first octant of the coordinate system, then
// the y (<=x) is scaled and divided by x to get a tangent (slope) value
// which is looked up in the tantoangle[] table.  The +1 size is to handle
// the case when x==y without additional checking.

int LookUpTableTrigonometric::slopeDiv(unsigned int num, unsigned int den)
{
    unsigned ans;

    if (den < 512)
    {
        return LookUpTableTrigonometricDefs::SLOPERANGE;
    }
    else
    {
        ans = (num << 3) / (den >> 8);

        if (ans <= LookUpTableTrigonometricDefs::SLOPERANGE)
        {
            return ans;
        }
        else
        {
            return LookUpTableTrigonometricDefs::SLOPERANGE;
        }
    }
}

const fixed_t LookUpTableTrigonometric::finetangent[4096] = {
#include "vsdk/toolkit/numericalAnalysis/lookUpTables/tables/finetangent.h"
};


const fixed_t LookUpTableTrigonometric::finesine[10240] = {
#include "vsdk/toolkit/numericalAnalysis/lookUpTables/tables/finesine.h"
};

const fixed_t *const LookUpTableTrigonometric::finecosine = &finesine[LookUpTableTrigonometricDefs::FINEANGLES / 4];

const angle_t LookUpTableTrigonometric::tantoangle[2049] = {
#include "vsdk/toolkit/numericalAnalysis/lookUpTables/tables/tantoangle.h"
};

constexpr int LookUpTableTrigonometricDefs::FINEANGLES;
constexpr int LookUpTableTrigonometricDefs::FINEMASK;
constexpr int LookUpTableTrigonometricDefs::ANGLETOFINESHIFT;
constexpr int LookUpTableTrigonometricDefs::ANG45;
constexpr int LookUpTableTrigonometricDefs::ANG90;
constexpr unsigned int LookUpTableTrigonometricDefs::ANG180;
constexpr unsigned int LookUpTableTrigonometricDefs::ANG270;
constexpr unsigned int LookUpTableTrigonometricDefs::ANG_MAX;
constexpr int LookUpTableTrigonometricDefs::ANG1;
constexpr unsigned int LookUpTableTrigonometricDefs::ANG60;
constexpr int LookUpTableTrigonometricDefs::ANG1_X;
constexpr int LookUpTableTrigonometricDefs::SLOPERANGE;
constexpr int LookUpTableTrigonometricDefs::SLOPEBITS;
constexpr int LookUpTableTrigonometricDefs::DBITS;
