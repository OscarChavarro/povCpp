#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"
#include "vsdk/toolkit/common/color/toneMapping/WardToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/RevisedTumblinRushmeierToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/FerwerdaToneMap.h"

namespace {

ColorRgb
displayValueOf(ToneMap &toneMap, double worldAdaptationLuminance, const ColorRgb &radiance) {
    ToneMappingContext context(1.0e-6);
    context.realWorldAdaptionLuminance = worldAdaptationLuminance;
    toneMap.init(context);
    return toneMap.scaleForDisplay(radiance);
}

}

TEST(ToneMapTest, WardMatchesTheGemScalefactor) {
    // 1. Arrange
    // [WARD1994] p. 418: sf = (1 / L_dmax) [(1.219 + (L_dmax / 2)^0.4) / (1.219 + L_wa^0.4)]^2.5
    ToneMappingContext context(1.0e-6);
    WardToneMap ward;
    ward.init(context);
    const double ldMax = context.maximumDisplayLuminance;
    const double lwa = context.realWorldAdaptionLuminance;
    const double sf = java::Math::pow((1.219 + java::Math::pow(ldMax / 2.0, 0.4)) /
                                      (1.219 + java::Math::pow(lwa, 0.4)), 2.5) / ldMax;
    const double expected = 0.01 * context.getColorSpace().getLuminousEfficacy() * sf;

    // Action
    const ColorRgb display = ward.scaleForDisplay(ColorRgb(0.01, 0.01, 0.01));

    // Assert
    EXPECT_NEAR(display.getR(), expected, 1.0e-12);
    EXPECT_NEAR(display.getG(), expected, 1.0e-12);
    EXPECT_NEAR(display.getB(), expected, 1.0e-12);
}

TEST(ToneMapTest, RevisedTumblinRushmeierDependsOnWorldAdaptation) {
    // 1. Arrange
    RevisedTumblinRushmeierToneMap toneMap;
    const ColorRgb radiance(0.05, 0.05, 0.05);

    // Action
    const ColorRgb dim = displayValueOf(toneMap, 1.0, radiance);
    const ColorRgb bright = displayValueOf(toneMap, 1000.0, radiance);

    // Assert
    EXPECT_GT(dim.getG(), 0.0);
    EXPECT_GT(dim.getG(), bright.getG());
}

TEST(ToneMapTest, FerwerdaIsNotBlack) {
    // 1. Arrange
    FerwerdaToneMap toneMap;

    // Action
    const ColorRgb display = displayValueOf(toneMap, 10.0, ColorRgb(0.01, 0.02, 0.03));

    // Assert
    EXPECT_GT(display.getR(), 0.0);
    EXPECT_GT(display.getG(), 0.0);
    EXPECT_GT(display.getB(), 0.0);
}

TEST(ToneMapTest, FerwerdaScotopicShiftIsAchromatic) {
    // 1. Arrange
    // [FERW1996] Equation (6): above the mesopic range k = 0 and only the
    // photopic colour remains; below it the scotopic part is added to every
    // channel alike
    FerwerdaToneMap toneMap;
    const ColorRgb red(0.01, 0.0, 0.0);

    // Action
    const ColorRgb photopic = displayValueOf(toneMap, 1000.0, red);
    const ColorRgb scotopic = displayValueOf(toneMap, 0.001, red);

    // Assert
    EXPECT_GT(photopic.getR(), 0.0);
    EXPECT_EQ(photopic.getG(), 0.0);
    EXPECT_EQ(photopic.getB(), 0.0);
    EXPECT_GT(scotopic.getG(), 0.0);
    EXPECT_EQ(scotopic.getG(), scotopic.getB());
    EXPECT_GT(scotopic.getR(), scotopic.getG());
}
