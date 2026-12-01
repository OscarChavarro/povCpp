#include <gtest/gtest.h>
#include "vsdk/toolkit/common/statistics/RenderRayStatistics.h"

TEST(RenderRayStatisticsTest, StartsCleared) {
    const RenderRayStatistics statistics;
    EXPECT_EQ(statistics.getRays(), 0);
    EXPECT_EQ(statistics.getShadowRays(), 0);
    EXPECT_EQ(statistics.getShadowCacheHits(), 0);
    EXPECT_EQ(statistics.getReflectedRays(), 0);
    EXPECT_EQ(statistics.getRefractedRays(), 0);
    EXPECT_EQ(statistics.getTransmittedRays(), 0);
}

TEST(RenderRayStatisticsTest, RecordsEachPurpose) {
    RenderRayStatistics statistics;
    statistics.recordRay();
    statistics.recordRay();
    statistics.recordShadowRay();
    statistics.recordShadowCacheHit();
    statistics.recordReflectedRay();
    statistics.recordRefractedRay();
    statistics.recordRefractedRay();
    statistics.recordTransmittedRay();
    EXPECT_EQ(statistics.getRays(), 2);
    EXPECT_EQ(statistics.getShadowRays(), 1);
    EXPECT_EQ(statistics.getShadowCacheHits(), 1);
    EXPECT_EQ(statistics.getReflectedRays(), 1);
    EXPECT_EQ(statistics.getRefractedRays(), 2);
    EXPECT_EQ(statistics.getTransmittedRays(), 1);

    statistics.clear();
    EXPECT_EQ(statistics.getRays(), 0);
    EXPECT_EQ(statistics.getRefractedRays(), 0);
}

TEST(RenderRayStatisticsTest, AddsPerThreadParts) {
    RenderRayStatistics total;
    RenderRayStatistics parts[3];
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
    EXPECT_EQ(total.getShadowRays(), 6);
    EXPECT_EQ(total.getRays(), 6);
    EXPECT_EQ(total.getShadowCacheHits(), 3);
    EXPECT_EQ(parts[2].getShadowRays(), 3);
}
