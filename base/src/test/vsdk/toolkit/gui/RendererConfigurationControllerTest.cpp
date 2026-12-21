#include <gtest/gtest.h>

#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/RendererConfigurationController.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/gui/RendererConfigurationControllerTest.java`.
The function keys that change what a renderer draws.
*/

namespace {

KeyEvent key(int keycode)
{
    KeyEvent event;
    event.keycode = keycode;
    return event;
}

} // namespace

TEST(RendererConfigurationControllerTest, given_toggleKeys_when_pressedOnceAndTwice_then_switchTheirFeaturesAndBack)
{
    // 1. Arrange
    RendererConfiguration quality;
    RendererConfigurationController controller(&quality);
    const int keys[] = {KeyEvent::KEY_F1, KeyEvent::KEY_F2, KeyEvent::KEY_F3,
        KeyEvent::KEY_F4, KeyEvent::KEY_F5, KeyEvent::KEY_F6, KeyEvent::KEY_F8,
        KeyEvent::KEY_F9, KeyEvent::KEY_F10};

    for ( int i = 0; i < 9; i++ ) {
        // Action
        bool updated = controller.processKeyPressedEvent(key(keys[i]));

        // Assert
        EXPECT_TRUE(updated);
    }
    EXPECT_TRUE(quality.isPointsSet());
    EXPECT_TRUE(quality.isWiresSet());
    EXPECT_FALSE(quality.isSurfacesSet());
    EXPECT_TRUE(quality.isBoundingVolumeSet());
    EXPECT_TRUE(quality.isNormalsSet());
    EXPECT_TRUE(quality.isTrianglesNormalsSet());
    EXPECT_FALSE(quality.isTextureSet());
    EXPECT_TRUE(quality.isBumpMapSet());
    EXPECT_TRUE(quality.isWithShadowsSet());
    EXPECT_EQ(quality.getShadingType(),
              static_cast<int>(RendererConfiguration::SHADING_TYPE_GOURAUD));

    // Action
    for ( int i = 0; i < 9; i++ ) {
        controller.processKeyPressedEvent(key(keys[i]));
    }

    // Assert
    EXPECT_STREQ(quality.toString().c_str(), RendererConfiguration().toString().c_str());
}

TEST(RendererConfigurationControllerTest, given_textureOn_when_pressingTAndThenLowercaseT_then_togglesTheTextureOffAndOn)
{
    // 1. Arrange
    RendererConfiguration quality;
    RendererConfigurationController controller(&quality);
    const bool before = quality.isTextureSet();

    // Action
    bool updated = controller.processKeyPressedEvent(key(KeyEvent::KEY_T));

    // Assert
    EXPECT_TRUE(updated);
    EXPECT_NE(quality.isTextureSet(), before);

    // Action
    updated = controller.processKeyPressedEvent(key(KeyEvent::KEY_t));

    // Assert
    EXPECT_TRUE(updated);
    EXPECT_EQ(quality.isTextureSet(), before);
    EXPECT_STREQ(quality.toString().c_str(), RendererConfiguration().toString().c_str());
}

TEST(RendererConfigurationControllerTest, given_shadingTypes_when_pressingF7_then_cyclesThemAndAnUnknownOneGoesToNoLight)
{
    // 1. Arrange
    RendererConfiguration quality;
    RendererConfigurationController controller(&quality);
    const int expected[] = {RendererConfiguration::SHADING_TYPE_PHONG,
        RendererConfiguration::SHADING_TYPE_COOK_TERRANCE,
        RendererConfiguration::SHADING_TYPE_NOLIGHT,
        RendererConfiguration::SHADING_TYPE_FLAT,
        RendererConfiguration::SHADING_TYPE_GOURAUD};

    for ( int i = 0; i < 5; i++ ) {
        // Action
        bool updated = controller.processKeyPressedEvent(key(KeyEvent::KEY_F7));

        // Assert
        EXPECT_TRUE(updated);
        EXPECT_EQ(quality.getShadingType(), expected[i]);
    }

    // Action
    quality.setShadingType(7);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_F7));

    // Assert
    EXPECT_EQ(quality.getShadingType(),
              static_cast<int>(RendererConfiguration::SHADING_TYPE_NOLIGHT));
}

TEST(RendererConfigurationControllerTest, given_otherKeysReleasesOrNoConfiguration_when_processed_then_changeNothing)
{
    // 1. Arrange
    RendererConfiguration quality;
    RendererConfigurationController controller;
    const java::String before = quality.toString();

    // Action
    bool withoutConfiguration =
        controller.processKeyPressedEvent(key(KeyEvent::KEY_F1));
    controller.setRendererConfiguration(&quality);
    bool otherKey = controller.processKeyPressedEvent(key(KeyEvent::KEY_F11));
    bool released = controller.processKeyReleasedEvent(key(KeyEvent::KEY_F1));

    // Assert
    EXPECT_FALSE(withoutConfiguration);
    EXPECT_FALSE(otherKey);
    EXPECT_FALSE(released);
    EXPECT_STREQ(quality.toString().c_str(), before.c_str());
}
