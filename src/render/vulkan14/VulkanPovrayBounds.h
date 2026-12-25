#ifndef __VULKAN_POVRAY_BOUNDS__
#define __VULKAN_POVRAY_BOUNDS__

class AxisAlignedBoundingBox;
class Matrix4x4d;

/**
A box whose sides may be at infinity one by one. The usual solids of POV are
an infinite quadric cut by planes: each operand bounds some axes only, and
their intersection bounds the solid.
*/
class VulkanPovrayBounds {
  private:
    double minimum[3];
    double maximum[3];

  public:
    // The whole space
    VulkanPovrayBounds();
    static VulkanPovrayBounds empty();
    static VulkanPovrayBounds of(const AxisAlignedBoundingBox &box);

    double getMinimum(int axis) const { return minimum[axis]; }
    double getMaximum(int axis) const { return maximum[axis]; }
    void limitMinimum(int axis, double value);
    void limitMaximum(int axis, double value);
    bool isEmpty() const;
    // Whether all the sides are at a distance that single precision serves
    bool isFinite() const;

    void intersect(const VulkanPovrayBounds &other);
    void enclose(const VulkanPovrayBounds &other);
    VulkanPovrayBounds expandedBy(double margin) const;
    // Room for the rounding of the shaders
    VulkanPovrayBounds expandedForSinglePrecision() const;
    // `matrix` for column vectors, or null for the same box
    VulkanPovrayBounds transformed(const Matrix4x4d *matrix) const;
};

#endif
