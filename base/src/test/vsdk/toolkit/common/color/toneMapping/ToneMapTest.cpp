#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"
#include "vsdk/toolkit/common/color/toneMapping/WardToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/RevisedTumblinRushmeierToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/FerwerdaToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/LightnessToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/TumblinRushmeierToneMap.h"

TEST(ToneMapTest, LightnessMapsReferenceWhiteAndKeepsChannelRatios) {
    ToneMappingContext context(1e-6);
    context.referenceLuminance = context.getColorSpace().getEfficacyInLumensPerWatt();
    LightnessToneMap toneMap;
    toneMap.init(context);
    for (const ColorRgb& input : {ColorRgb(1, 0.5, 0.25), ColorRgb(0.25, 1, 0.5),
                                  ColorRgb(0.5, 0.25, 1)}) {
        ColorRgb result = toneMap.scaleForDisplay(input);
        EXPECT_NEAR(input.r(), result.r(), 1e-12);
        EXPECT_NEAR(input.g(), result.g(), 1e-12);
        EXPECT_NEAR(input.b(), result.b(), 1e-12);
    }
}

TEST(ToneMapTest, LightnessUsesLinearToeAndReadsUpdatedReferenceLuminance) {
    ToneMappingContext context(1e-6);
    const double efficacy = context.getColorSpace().getEfficacyInLumensPerWatt();
    context.referenceLuminance = efficacy;
    LightnessToneMap toneMap;
    toneMap.init(context);
    ColorRgb dim = toneMap.scaleForDisplay(ColorRgb(0.001, 0.0005, 0));
    EXPECT_NEAR(0.009033, dim.r(), 1e-12);
    EXPECT_NEAR(0.0045165, dim.g(), 1e-12);
    context.referenceLuminance = 2 * efficacy;
    EXPECT_NEAR(0.0045165, toneMap.scaleForDisplay(ColorRgb(0.001, 0, 0)).r(), 1e-12);
    context.referenceLuminance = 0;
    EXPECT_DOUBLE_EQ(0.001, toneMap.scaleForDisplay(ColorRgb(0.001, 0, 0)).r());
    EXPECT_DOUBLE_EQ(0, toneMap.scaleForDisplay(ColorRgb()).r());
}

TEST(ToneMapTest, TumblinRushmeierIsIdentityForEqualObserverAdaptation) {
    ToneMappingContext context(1e-6);
    context.maximumDisplayLuminance = 100;
    context.maximumDisplayContrast = 100;
    context.realWorldAdaptionLuminance = 10; // Lmax / sqrt(contrast).
    TumblinRushmeierToneMap toneMap;
    toneMap.init(context);
    const ColorRgb input(0.1, 0.2, 0.4);
    ColorRgb result = toneMap.scaleForComputations(input);
    EXPECT_NEAR(input.r(), result.r(), 1e-12);
    EXPECT_NEAR(input.g(), result.g(), 1e-12);
    EXPECT_NEAR(input.b(), result.b(), 1e-12);
    result = toneMap.scaleForDisplay(input);
    ASSERT_GT(result.r(), 0);
    EXPECT_NEAR(2, result.g() / result.r(), 1e-12);
    EXPECT_NEAR(4, result.b() / result.r(), 1e-12);
}

TEST(ToneMapTest, TumblinRushmeierClampsBlackAndBelowDisplayThreshold) {
    ToneMappingContext context(1e-6);
    TumblinRushmeierToneMap toneMap;
    toneMap.init(context);
    for (double value : {0.0, -0.1}) {
        ColorRgb result = toneMap.scaleForComputations(ColorRgb(value, value, value));
        EXPECT_DOUBLE_EQ(0, result.r()); EXPECT_DOUBLE_EQ(0, result.g()); EXPECT_DOUBLE_EQ(0, result.b());
        result = toneMap.scaleForDisplay(ColorRgb(value, value, value));
        EXPECT_DOUBLE_EQ(0, result.r()); EXPECT_DOUBLE_EQ(0, result.g()); EXPECT_DOUBLE_EQ(0, result.b());
    }
    ColorRgb result = toneMap.scaleForDisplay(ColorRgb(1e-30, 1e-30, 1e-30));
    EXPECT_DOUBLE_EQ(0, result.r()); EXPECT_DOUBLE_EQ(0, result.g()); EXPECT_DOUBLE_EQ(0, result.b());
}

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
    const double expected = 0.01 * context.getColorSpace().getEfficacyInLumensPerWatt() * sf;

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
