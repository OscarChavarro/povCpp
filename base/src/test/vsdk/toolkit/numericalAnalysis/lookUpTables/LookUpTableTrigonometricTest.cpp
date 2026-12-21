#include <gtest/gtest.h>

#include "vsdk/toolkit/numericalAnalysis/lookUpTables/LookUpTableTrigonometric.h"


TEST(LookUpTableTrigonometricTest, finecosineUpToFineanglesIsTheCosineInTheTable)
{
    for (unsigned int an = 0; an < LookUpTableTrigonometricDefs::FINEANGLES; an += 37)
    {
        EXPECT_EQ(LookUpTableTrigonometric::getFinecosine()[an], LookUpTableTrigonometric::finecosineUpToFineangles(an))
            << an;
    }
    EXPECT_EQ(LookUpTableTrigonometric::finesine[LookUpTableTrigonometricDefs::FINEANGLES / 4],
              LookUpTableTrigonometric::finecosineUpToFineangles(0));
}

TEST(LookUpTableTrigonometricTest, finecosineOfFineanglesIsTheZeroOfTheOriginalProgram)
{
    // The original program read the first number of tantoangle, after the sines.
    EXPECT_EQ(0, LookUpTableTrigonometric::tantoangle[0]);
    EXPECT_EQ(0, LookUpTableTrigonometric::finecosineUpToFineangles(LookUpTableTrigonometricDefs::FINEANGLES));
}
