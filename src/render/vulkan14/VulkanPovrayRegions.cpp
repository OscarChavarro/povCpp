#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"

#include "environment/intersection/SurfaceBoundingVolume.h"
#include "environment/scene/RayCastingComposite.h"
#include "environment/scene/constructiveSolidGeometry/ConstructiveSolidGeometry.h"
#include "environment/scene/constructiveSolidGeometry/CsgOperand.h"
#include "render/vulkan14/VulkanPovrayRegions.h"

// The matrices of POV are for row vectors
static VulkanPovrayBounds
transformByRows(const VulkanPovrayBounds &box, const Matrix4x4d *matrix)
{
    if (matrix == nullptr) {
        return box;
    }
    const Matrix4x4d columns = matrix->transpose();
    return box.transformed(&columns);
}

VulkanPovrayBounds
VulkanPovrayRegions::ofQuadric(
    const QuadricSurface &quadric, double sign, double tolerance, const VulkanPovrayBounds &limit)
{
    VulkanPovrayBounds result(limit);
    const Vector3Dd &mixed = quadric.mixedCoefficients();
    if (mixed.x() != 0.0 || mixed.y() != 0.0 || mixed.z() != 0.0 || limit.isEmpty()) {
        return result;
    }
    const double squares[3] = {
        sign * quadric.getSquareX(), sign * quadric.getSquareY(), sign * quadric.getSquareZ()};
    const double linears[3] = {
        sign * quadric.getLinearX(), sign * quadric.getLinearY(), sign * quadric.getLinearZ()};
    // The least value of the terms of each axis inside of the limit
    double least[3];
    for (int a = 0; a < 3; a++) {
        const double low = limit.getMinimum(a);
        const double high = limit.getMaximum(a);
        if (squares[a] == 0.0 && linears[a] == 0.0) {
            least[a] = 0.0;
        } else if (squares[a] > 0.0) {
            const double center = java::Math::max(low, java::Math::min(high, -linears[a] / (2.0 * squares[a])));
            least[a] = (squares[a] * center + linears[a]) * center;
        } else if (squares[a] == 0.0) {
            least[a] = linears[a] * (linears[a] > 0.0 ? low : high);
        } else if (low == java::Double::NEGATIVE_INFINITY || high == java::Double::POSITIVE_INFINITY) {
            least[a] = java::Double::NEGATIVE_INFINITY;
        } else {
            least[a] = java::Math::min((squares[a] * low + linears[a]) * low, (squares[a] * high + linears[a]) * high);
        }
    }
    for (int a = 0; a < 3; a++) {
        // squares x^2 + linears x <= rest
        const double rest = tolerance - sign * quadric.getConstant() - least[(a + 1) % 3] - least[(a + 2) % 3];
        if (rest == java::Double::POSITIVE_INFINITY) {
            continue;
        }
        if (squares[a] > 0.0) {
            const double center = -linears[a] / (2.0 * squares[a]);
            const double squared = rest / squares[a] + center * center;
            if (squared < 0.0) {
                return VulkanPovrayBounds::empty();
            }
            const double radius = java::Math::sqrt(squared);
            result.limitMinimum(a, center - radius);
            result.limitMaximum(a, center + radius);
        } else if (squares[a] == 0.0 && linears[a] > 0.0) {
            result.limitMaximum(a, rest / linears[a]);
        } else if (squares[a] == 0.0 && linears[a] < 0.0) {
            result.limitMinimum(a, rest / linears[a]);
        }
    }
    return result;
}

static VulkanPovrayBounds
ofHalfSpace(const PlanarHalfSpace &plane, double sign, double tolerance, const VulkanPovrayBounds &limit)
{
    VulkanPovrayBounds result(limit);
    const double normal[3] = {sign * plane.getA(), sign * plane.getB(), sign * plane.getC()};
    for (int a = 0; a < 3; a++) {
        if (normal[a] != 0.0 && normal[(a + 1) % 3] == 0.0 && normal[(a + 2) % 3] == 0.0) {
            const double value = (tolerance - sign * plane.getD()) / normal[a];
            if (normal[a] > 0.0) {
                result.limitMaximum(a, value);
            } else {
                result.limitMinimum(a, value);
            }
        }
    }
    return result;
}

VulkanPovrayBounds
VulkanPovrayRegions::ofInterior(const PovrayBody &body, const VulkanPovrayBounds &limit)
{
    VulkanPovrayBounds result(limit);
    const bool isInverted = body.isSurfaceInverted();
    switch (body.getSurfaceFamily()) {
    case SurfaceDetailFamily::Quadric:
        return ofQuadric(*static_cast<const QuadricSurface *>(body.getSurface()), 1.0, TOLERANCE, limit);
    case SurfaceDetailFamily::Plane: {
        const PlanarHalfSpace *plane = dynamic_cast<const PlanarHalfSpace *>(body.getSurface());
        return plane != nullptr ? ofHalfSpace(*plane, 1.0, TOLERANCE, limit) : limit;
    }
    case SurfaceDetailFamily::Sphere:
        if (!isInverted) {
            const double radius = static_cast<const Sphere *>(body.getSurface())->getRadius();
            const double reach = java::Math::sqrt(radius * radius + TOLERANCE);
            for (int a = 0; a < 3; a++) {
                result.limitMinimum(a, -reach);
                result.limitMaximum(a, reach);
            }
        }
        return result;
    case SurfaceDetailFamily::Box:
    case SurfaceDetailFamily::Blob:
        if (!isInverted) {
            result.intersect(ofSurface(body, VulkanPovrayBounds()).expandedBy(TOLERANCE));
        }
        return result;
    case SurfaceDetailFamily::HeightField:
        // Its test truncates the coordinates to integers
        result.intersect(ofSurface(body, VulkanPovrayBounds()).expandedBy(2.0));
        return result;
    case SurfaceDetailFamily::Polynomial:
    case SurfaceDetailFamily::Generic:
        return result;
    case SurfaceDetailFamily::Mesh:
    case SurfaceDetailFamily::BicubicPatch:
        // They contain nothing, but may be the surface of an intersection
        return ofSurface(body, limit);
    default:
        return VulkanPovrayBounds::empty();
    }
}

VulkanPovrayBounds
VulkanPovrayRegions::ofSurface(const PovrayBody &body, const VulkanPovrayBounds &limit)
{
    if (body.getSurfaceFamily() == SurfaceDetailFamily::Quadric) {
        const QuadricSurface &quadric = *static_cast<const QuadricSurface *>(body.getSurface());
        return ofQuadric(quadric, -1.0, 0.0, ofQuadric(quadric, 1.0, 0.0, limit));
    }
    if (body.getSurfaceFamily() == SurfaceDetailFamily::Plane) {
        const PlanarHalfSpace *plane = dynamic_cast<const PlanarHalfSpace *>(body.getSurface());
        return plane == nullptr ? limit : ofHalfSpace(*plane, -1.0, 0.0, ofHalfSpace(*plane, 1.0, 0.0, limit));
    }
    SurfaceIntersectionState state;
    state.setTriangleTraversal(body.getTriangleTraversal());
    BoundingVolumeHierarchy *volume =
        SurfaceBoundingVolume::create(body.getSurface(), body.getSurfaceFamily(), state);
    VulkanPovrayBounds result = VulkanPovrayBounds::of(volume->axisAlignedExtent());
    delete volume;
    result.intersect(limit);
    return result;
}

VulkanPovrayBounds
VulkanPovrayRegions::ofCsg(const ConstructiveSolidGeometry &csg, const VulkanPovrayBounds &limit)
{
    const java::ArrayList<CsgOperand *> &operands = csg.getOperands();
    if (csg.getGeometryType() == CsgOperation::UNION || operands.size() == 0) {
        VulkanPovrayBounds result = VulkanPovrayBounds::empty();
        for (long int i = 0; i < operands.size(); i++) {
            result.enclose(ofBody(*operands.get(i), limit));
        }
        return result;
    }
    // Again, because the box of an operand may depend on the other ones
    VulkanPovrayBounds result(limit);
    for (int pass = 0; pass < 2; pass++) {
        for (long int i = 0; i < operands.size(); i++) {
            result.intersect(ofBody(*operands.get(i), result));
        }
    }
    return result;
}

VulkanPovrayBounds
VulkanPovrayRegions::ofBody(const PovrayBody &body, const VulkanPovrayBounds &limit)
{
    VulkanPovrayBounds result(limit);
    for (long int i = 0; i < body.getBoundingShapes().size(); i++) {
        result = ofBody(*body.getBoundingShapes().get(i), result);
    }
    for (long int i = 0; i < body.getClippingShapes().size(); i++) {
        result = ofBody(*body.getClippingShapes().get(i), result);
    }
    const VulkanPovrayBounds local = transformByRows(result, body.getTransformationInverse());
    VulkanPovrayBounds inside = VulkanPovrayBounds::empty();
    const RayCastingComposite *composite = dynamic_cast<const RayCastingComposite *>(&body);
    if (composite != nullptr) {
        for (long int i = 0; i < composite->getSimpleBodies().size(); i++) {
            inside.enclose(ofBody(*composite->getSimpleBodies().get(i), local));
        }
    } else if (body.getCsg() != nullptr || body.getSurface() != nullptr) {
        const VulkanPovrayBounds inner = transformByRows(local, body.getGeometryTransformationInverse());
        inside = transformByRows(body.getCsg() != nullptr ? ofCsg(*body.getCsg(), inner) : ofInterior(body, inner),
            body.getGeometryTransformation());
    }
    if (inside.isEmpty()) {
        return inside;
    }
    result.intersect(transformByRows(inside, body.getTransformation()));
    return result;
}
