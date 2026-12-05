#include <cstdio>
#include <stdlib.h>
#include <unistd.h>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/material/MicroFacetedMaterial.h"

TEST(MicroFacetedMaterialTest, ParsesNumericFieldsBeforeTemporaryStringsExpire) {
    // 1. Arrange
    char filename[] = "/tmp/vitral-microfacet-XXXXXX";
    const int fd = mkstemp(filename);
    ASSERT_GE(fd, 0);
    FILE* out = fdopen(fd, "w");
    ASSERT_NE(nullptr, out);
    fprintf(out, "material_name,roughness,alpha,kd,ks,f0_r,f0_g,f0_b,eta_r,eta_g,eta_b,kappa_r,kappa_g,kappa_b,fresnel_model,ndf_model,geometry_model\n");
    fprintf(out, "Copper, 0.25 ,0.0625,0.125,0.875,0.926255,0.719206,0.503129,0.27,0.68,1.32,3.61,2.62,2.29,1,1,1\n");
    fprintf(out, "Aluminium,0.4,0.16,0.2,0.7,0.9,0.8,0.7,1.35,0.97,0.62,7.47,6.4,5.3,0,0,0\n");
    fclose(out);
    MicroFacetedMaterial material(filename, "Copper");
    MicroFacetedMaterial aluminium(filename, "Aluminium");

    // Action
    unlink(filename);

    // Assert
    EXPECT_DOUBLE_EQ(0.25, material.getRoughness());
    EXPECT_DOUBLE_EQ(0.0625, material.getAlpha());
    EXPECT_DOUBLE_EQ(0.125, material.getKd());
    EXPECT_DOUBLE_EQ(0.875, material.getKs());
    EXPECT_DOUBLE_EQ(0.926255, material.getFresnelF0().r());
    EXPECT_DOUBLE_EQ(0.719206, material.getFresnelF0().g());
    EXPECT_DOUBLE_EQ(0.503129, material.getFresnelF0().b());
    EXPECT_DOUBLE_EQ(0.27, material.getEta().r());
    EXPECT_DOUBLE_EQ(2.62, material.getKappa().g());
    EXPECT_EQ(1, material.getFresnelModel());
    EXPECT_EQ(1, material.getNdfModel());
    EXPECT_EQ(1, material.getGeometryModel());
    EXPECT_DOUBLE_EQ(0.4, aluminium.getRoughness());
    EXPECT_DOUBLE_EQ(0.16, aluminium.getAlpha());
    EXPECT_DOUBLE_EQ(1.35, aluminium.getEta().r());
    EXPECT_DOUBLE_EQ(7.47, aluminium.getKappa().r());
    EXPECT_EQ(0, aluminium.getFresnelModel());
}

TEST(MicroFacetedMaterialTest, CopyKeepsTheMicrofacetParameters) {
    // 1. Arrange
    char filename[] = "/tmp/vitral-microfacet-XXXXXX";
    const int fd = mkstemp(filename);
    ASSERT_GE(fd, 0);
    FILE* out = fdopen(fd, "w");
    ASSERT_NE(nullptr, out);
    fprintf(out, "material_name,roughness,alpha,kd,ks,f0_g,eta_b,kappa_r,fresnel_model,ndf_model,geometry_model\n");
    fprintf(out, "Gold,0.25,0.5,0.125,0.875,0.7,1.3,3.6,1,1,1\n");
    fclose(out);
    const MicroFacetedMaterial material(filename, "Gold");
    unlink(filename);

    // Action
    Material *copied = material.copy();
    const MicroFacetedMaterial *copy = dynamic_cast<const MicroFacetedMaterial *>(copied);
    ASSERT_NE(nullptr, copy);

    // Assert
    EXPECT_STREQ("Gold", copy->getName().c_str());
    EXPECT_DOUBLE_EQ(0.25, copy->getRoughness());
    EXPECT_DOUBLE_EQ(0.5, copy->getAlpha());
    EXPECT_DOUBLE_EQ(0.125, copy->getKd());
    EXPECT_DOUBLE_EQ(0.875, copy->getKs());
    EXPECT_DOUBLE_EQ(0.7, copy->getFresnelF0().g());
    EXPECT_DOUBLE_EQ(1.3, copy->getEta().b());
    EXPECT_DOUBLE_EQ(3.6, copy->getKappa().r());
    EXPECT_EQ(1, copy->getFresnelModel());
    EXPECT_EQ(1, copy->getNdfModel());
    EXPECT_EQ(1, copy->getGeometryModel());
    delete copied;
}

// The last line has no new line character either
TEST(MicroFacetedMaterialTest, AlphaIsTheSquareOfTheRoughnessWhenItIsMissing) {
    // 1. Arrange
    char filename[] = "/tmp/vitral-microfacet-XXXXXX";
    const int fd = mkstemp(filename);
    ASSERT_GE(fd, 0);
    FILE* out = fdopen(fd, "w");
    ASSERT_NE(nullptr, out);
    fprintf(out, "material_name,roughness\nGold,0.75\nSilver,0.5");
    fclose(out);

    // Action
    const MicroFacetedMaterial material(filename, "Silver");
    unlink(filename);

    // Assert
    EXPECT_DOUBLE_EQ(0.5, material.getRoughness());
    EXPECT_DOUBLE_EQ(0.25, material.getAlpha());
}
