#ifndef __VULKAN_POVRAY_REGIONS__
#define __VULKAN_POVRAY_REGIONS__

#include "render/vulkan14/VulkanPovrayBounds.h"

class ConstructiveSolidGeometry;
class PovrayBody;
class QuadricSurface;

/**
Boxes of the parts of a scene, for the hierarchy of the device. Each function
takes the `limit` where the part matters, and gives a box inside of it: a cone
has no box, but the part of a cone between two planes has one.
*/
class VulkanPovrayRegions {
  private:
    // Part of `limit` where the quadric multiplied by `sign` is at most `tolerance`
    static VulkanPovrayBounds ofQuadric(
        const QuadricSurface &quadric, double sign, double tolerance, const VulkanPovrayBounds &limit);
    static VulkanPovrayBounds ofInterior(const PovrayBody &body, const VulkanPovrayBounds &limit);

  public:
    // Tolerance of the containment tests of POV
    static constexpr double TOLERANCE = 0.001;

    // Where a body is, its interior and its surface, in the frame around it
    static VulkanPovrayBounds ofBody(const PovrayBody &body, const VulkanPovrayBounds &limit);
    static VulkanPovrayBounds ofCsg(
        const ConstructiveSolidGeometry &csg, const VulkanPovrayBounds &limit);
    // Where the surface of a body is, in the frame of its geometry
    static VulkanPovrayBounds ofSurface(const PovrayBody &body, const VulkanPovrayBounds &limit);
};

#endif
