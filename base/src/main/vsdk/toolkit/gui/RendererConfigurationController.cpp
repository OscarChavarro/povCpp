#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/RendererConfigurationController.h"

RendererConfigurationController::RendererConfigurationController()
    : qualitySelection(nullptr)
{
}

RendererConfigurationController::RendererConfigurationController(RendererConfiguration* qualitySelection)
    : qualitySelection(qualitySelection)
{
}

void RendererConfigurationController::setRendererConfiguration(RendererConfiguration* q)
{
    qualitySelection = q;
}

/**
@return the shading type after the given one: no light, flat, Gouraud,
Phong, Cook-Torrance, and no light again (also after an unknown type)
*/
static int nextShadingType(int shadingType)
{
    switch ( shadingType ) {
      case RendererConfiguration::SHADING_TYPE_NOLIGHT:
        return RendererConfiguration::SHADING_TYPE_FLAT;
      case RendererConfiguration::SHADING_TYPE_FLAT:
        return RendererConfiguration::SHADING_TYPE_GOURAUD;
      case RendererConfiguration::SHADING_TYPE_GOURAUD:
        return RendererConfiguration::SHADING_TYPE_PHONG;
      case RendererConfiguration::SHADING_TYPE_PHONG:
        return RendererConfiguration::SHADING_TYPE_COOK_TERRANCE;
      default:
        return RendererConfiguration::SHADING_TYPE_NOLIGHT;
    }
}

/**
@return true if the key changed the configuration; false for the other
keys, or without a configuration
*/
bool RendererConfigurationController::processKeyPressedEvent(const KeyEvent& keyEvent)
{
    if ( qualitySelection == nullptr ) {
        return false;
    }

    switch ( keyEvent.keycode ) {
      case KeyEvent::KEY_F1:
        qualitySelection->changePoints();
        return true;
      case KeyEvent::KEY_F2:
        qualitySelection->changeWires();
        return true;
      case KeyEvent::KEY_F3:
        qualitySelection->changeSurfaces();
        return true;
      case KeyEvent::KEY_F4:
        qualitySelection->changeBoundingVolume();
        return true;
      case KeyEvent::KEY_F5:
        qualitySelection->changeNormals();
        return true;
      case KeyEvent::KEY_F6:
        qualitySelection->changeTrianglesNormals();
        return true;
      case KeyEvent::KEY_F7:
        qualitySelection->setShadingType(
            nextShadingType(qualitySelection->getShadingType()));
        return true;
      case KeyEvent::KEY_F8:
      case KeyEvent::KEY_t:
      case KeyEvent::KEY_T:
        qualitySelection->changeTexture();
        return true;
      case KeyEvent::KEY_F9:
        qualitySelection->changeBumpMap();
        return true;
      case KeyEvent::KEY_F10:
        qualitySelection->changeWithShadows();
        return true;
      default:
        return false;
    }
}

/**
@return false: releasing a key changes nothing
*/
bool RendererConfigurationController::processKeyReleasedEvent(const KeyEvent&)
{
    return false;
}
