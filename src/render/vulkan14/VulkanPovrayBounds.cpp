#include "java/lang/Double.h"
#include "java/lang/Math.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"

#include "render/vulkan14/VulkanPovrayBounds.h"

static const double UNLIMITED = java::Double::POSITIVE_INFINITY;
static const double GREATEST_COORDINATE = 1.0e7;

VulkanPovrayBounds::VulkanPovrayBounds()
{
    for (int a = 0; a < 3; a++) {
        minimum[a] = -UNLIMITED;
        maximum[a] = UNLIMITED;
    }
}

VulkanPovrayBounds
VulkanPovrayBounds::empty()
{
    VulkanPovrayBounds result;
    result.minimum[0] = UNLIMITED;
    result.maximum[0] = -UNLIMITED;
    return result;
}

VulkanPovrayBounds
VulkanPovrayBounds::of(const AxisAlignedBoundingBox &box)
{
    VulkanPovrayBounds result;
    if (!box.isUnbounded()) {
        const Vector3Dd &low = box.getMin();
        const Vector3Dd &high = box.getMax();
        const double lows[3] = {low.x(), low.y(), low.z()};
        const double highs[3] = {high.x(), high.y(), high.z()};
        for (int a = 0; a < 3; a++) {
            result.limitMinimum(a, lows[a]);
            result.limitMaximum(a, highs[a]);
        }
    }
    return result;
}

void
VulkanPovrayBounds::limitMinimum(int axis, double value)
{
    minimum[axis] = java::Math::max(minimum[axis], value);
}

void
VulkanPovrayBounds::limitMaximum(int axis, double value)
{
    maximum[axis] = java::Math::min(maximum[axis], value);
}

bool
VulkanPovrayBounds::isEmpty() const
{
    return minimum[0] > maximum[0] || minimum[1] > maximum[1] || minimum[2] > maximum[2];
}

bool
VulkanPovrayBounds::isFinite() const
{
    for (int a = 0; a < 3; a++) {
        if (!(minimum[a] > -GREATEST_COORDINATE && maximum[a] < GREATEST_COORDINATE)) {
            return false;
        }
    }
    return true;
}

void
VulkanPovrayBounds::intersect(const VulkanPovrayBounds &other)
{
    for (int a = 0; a < 3; a++) {
        limitMinimum(a, other.minimum[a]);
        limitMaximum(a, other.maximum[a]);
    }
}

void
VulkanPovrayBounds::enclose(const VulkanPovrayBounds &other)
{
    if (other.isEmpty()) {
        return;
    }
    if (isEmpty()) {
        *this = other;
        return;
    }
    for (int a = 0; a < 3; a++) {
        minimum[a] = java::Math::min(minimum[a], other.minimum[a]);
        maximum[a] = java::Math::max(maximum[a], other.maximum[a]);
    }
}

VulkanPovrayBounds
VulkanPovrayBounds::expandedBy(double margin) const
{
    VulkanPovrayBounds result(*this);
    for (int a = 0; a < 3; a++) {
        result.minimum[a] -= margin;
        result.maximum[a] += margin;
    }
    return result;
}

VulkanPovrayBounds
VulkanPovrayBounds::expandedForSinglePrecision() const
{
    double greatest = 0.0;
    for (int a = 0; a < 3; a++) {
        greatest = java::Math::max(greatest,
            java::Math::max(java::Math::abs(minimum[a]), java::Math::abs(maximum[a])));
    }
    return expandedBy(1.0e-6 + 1.0e-6 * greatest);
}

VulkanPovrayBounds
VulkanPovrayBounds::transformed(const Matrix4x4d *matrix) const
{
    if (matrix == nullptr || isEmpty()) {
        return *this;
    }
    VulkanPovrayBounds result;
    for (int row = 0; row < 3; row++) {
        double low = matrix->get(row, 3);
        double high = low;
        double greatest = 0.0;
        for (int column = 0; column < 3; column++) {
            greatest = java::Math::max(greatest, java::Math::abs(matrix->get(row, column)));
        }
        for (int column = 0; column < 3; column++) {
            const double factor = matrix->get(row, column);
            // The rotations of POV leave a residue in the place of a zero,
            // that would carry the infinity of an axis to the other ones
            const bool isResidue = java::Math::abs(factor) <= 1.0e-12 * greatest;
            if (factor == 0.0 || (isResidue && minimum[column] == -UNLIMITED) ||
                (isResidue && maximum[column] == UNLIMITED)) {
                continue;
            }
            low += factor * (factor > 0.0 ? minimum[column] : maximum[column]);
            high += factor * (factor > 0.0 ? maximum[column] : minimum[column]);
        }
        result.minimum[row] = low;
        result.maximum[row] = high;
    }
    return result;
}
