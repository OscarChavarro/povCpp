#include <gtest/gtest.h>
#include "vsdk/toolkit/common/statistics/RenderRayStatistics.h"

TEST(RenderRayStatisticsTest, StartsCleared) {
    // 1. Arrange
    const RenderRayStatistics statistics;

    // Action
    const long long rays = statistics.getRays();
    const long long shadowRays = statistics.getShadowRays();
    const long long shadowCacheHits = statistics.getShadowCacheHits();
    const long long reflectedRays = statistics.getReflectedRays();
    const long long refractedRays = statistics.getRefractedRays();
    const long long transmittedRays = statistics.getTransmittedRays();

    // Assert
    EXPECT_EQ(rays, 0);
    EXPECT_EQ(shadowRays, 0);
    EXPECT_EQ(shadowCacheHits, 0);
    EXPECT_EQ(reflectedRays, 0);
    EXPECT_EQ(refractedRays, 0);
    EXPECT_EQ(transmittedRays, 0);
}

TEST(RenderRayStatisticsTest, RecordsEachPurpose) {
    // 1. Arrange
    RenderRayStatistics statistics;

    // Action
    statistics.recordRay();
    statistics.recordRay();
    statistics.recordShadowRay();
    statistics.recordShadowCacheHit();
    statistics.recordReflectedRay();
    statistics.recordRefractedRay();
    statistics.recordRefractedRay();
    statistics.recordTransmittedRay();

    // Assert
    EXPECT_EQ(statistics.getRays(), 2);
    EXPECT_EQ(statistics.getShadowRays(), 1);
    EXPECT_EQ(statistics.getShadowCacheHits(), 1);
    EXPECT_EQ(statistics.getReflectedRays(), 1);
    EXPECT_EQ(statistics.getRefractedRays(), 2);
    EXPECT_EQ(statistics.getTransmittedRays(), 1);

    // Action
    statistics.clear();

    // Assert
    EXPECT_EQ(statistics.getRays(), 0);
    EXPECT_EQ(statistics.getRefractedRays(), 0);
}

TEST(RenderRayStatisticsTest, AddsPerThreadParts) {
    // 1. Arrange
    RenderRayStatistics total;
    RenderRayStatistics parts[3];

    // Action
    for ( int i = 0; i < 3; i++ ) {
        for ( int j = 0; j <= i; j++ ) {
            parts[i].recordShadowRay();
            parts[i].recordRay();
        }
        parts[i].recordShadowCacheHit();
    }
    for ( int i = 0; i < 3; i++ ) {
        total.add(parts[i]);
    }

    // Assert
    EXPECT_EQ(total.getShadowRays(), 6);
    EXPECT_EQ(total.getRays(), 6);
    EXPECT_EQ(total.getShadowCacheHits(), 3);
    EXPECT_EQ(parts[2].getShadowRays(), 3);
}
