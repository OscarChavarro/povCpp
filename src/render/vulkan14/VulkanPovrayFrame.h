#ifndef __VULKAN_POVRAY_FRAME__
#define __VULKAN_POVRAY_FRAME__

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"

// A frame of the scene: its map to the world and the inverse one, for column
// vectors
class VulkanPovrayFrame {
  private:
    Matrix4x4d forward;
    Matrix4x4d inverse;

  public:
    VulkanPovrayFrame() :
        forward(Matrix4x4d::identityMatrix()), inverse(Matrix4x4d::identityMatrix())
    {
    }

    const Matrix4x4d &getForward() const { return forward; }
    const Matrix4x4d &getInverse() const { return inverse; }

    // The frame inside of a transformation of POV, which may be null
    VulkanPovrayFrame entered(const Matrix4x4d *transformation, const Matrix4x4d *transformationInverse) const
    {
        VulkanPovrayFrame result(*this);
        if (transformation != nullptr && transformationInverse != nullptr) {
            result.forward = forward.multiply(transformation->transpose());
            result.inverse = transformationInverse->transpose().multiply(inverse);
        }
        return result;
    }
};

#endif
