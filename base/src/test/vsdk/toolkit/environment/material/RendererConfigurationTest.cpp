#include <stdlib.h>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/RendererConfigurationController.h"

TEST(RendererConfigurationTest, CyclesEveryShadingMode) {
    // 1. Arrange
    RendererConfiguration quality;
    quality.setShadingType(RendererConfiguration::SHADING_TYPE_PHONG);
    RendererConfigurationController controller(&quality);
    KeyEvent event;
    event.keycode = KeyEvent::KEY_F7;

    // Action
    const bool keyConsumed1 = controller.processKeyPressedEvent(event);

    // Assert
    ASSERT_TRUE(keyConsumed1);
    EXPECT_EQ(static_cast<int>(RendererConfiguration::SHADING_TYPE_COOK_TERRANCE), quality.getShadingType());

    // Action
    const bool keyConsumed2 = controller.processKeyPressedEvent(event);

    // Assert
    ASSERT_TRUE(keyConsumed2);
    EXPECT_EQ(static_cast<int>(RendererConfiguration::SHADING_TYPE_NOLIGHT), quality.getShadingType());

    // Action
    const bool keyConsumed3 = controller.processKeyPressedEvent(event);

    // Assert
    ASSERT_TRUE(keyConsumed3);
    EXPECT_EQ(static_cast<int>(RendererConfiguration::SHADING_TYPE_FLAT), quality.getShadingType());

    // Action
    const bool keyConsumed4 = controller.processKeyPressedEvent(event);

    // Assert
    ASSERT_TRUE(keyConsumed4);
    EXPECT_EQ(static_cast<int>(RendererConfiguration::SHADING_TYPE_GOURAUD), quality.getShadingType());

    // Action
    const bool keyConsumed5 = controller.processKeyPressedEvent(event);

    // Assert
    ASSERT_TRUE(keyConsumed5);
    EXPECT_EQ(static_cast<int>(RendererConfiguration::SHADING_TYPE_PHONG), quality.getShadingType());
}

TEST(RendererConfigurationTest, TellsTheUseOfVertexColors) {
    // 1. Arrange
    RendererConfiguration plain;
    RendererConfiguration colored;
    colored.setUseVertexColors(true);

    // Action / Assert
    EXPECT_EQ(1, colored.compareTo(plain));
    EXPECT_EQ(-1, plain.compareTo(colored));
    EXPECT_EQ(0, plain.compareTo(plain));
}
