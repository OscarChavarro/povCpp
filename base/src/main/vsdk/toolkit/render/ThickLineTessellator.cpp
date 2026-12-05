#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/HomogeneousClipper.h"
#include "vsdk/toolkit/render/ThickLineTessellator.h"

namespace {
const double MINIMUM_LENGTH_IN_PIXELS = 1.0e-9;
}

ThickLineTessellator::ThickLineTessellator(
    const Matrix4x4d& modelViewProjection,
    const java::ArrayList<float>& inPositions,
    const java::ArrayList<float>& inColors, double lineWidth,
    double viewportWidth, double viewportHeight)
{
    double width = viewportWidth > 1.0 ? viewportWidth : 1.0;
    double height = viewportHeight > 1.0 ? viewportHeight : 1.0;
    double halfWidth = lineWidth / 2.0;

    positions.ensureCapacity((inPositions.size() / 6) * 18);
    colors.ensureCapacity((inPositions.size() / 6) * 18);
    for ( long i = 0; i + 5 < inPositions.size(); i += 6 ) {
        Vector4Dd clip0 = modelViewProjection.multiply(Vector4Dd(
            inPositions.get(i), inPositions.get(i + 1), inPositions.get(i + 2),
            1.0));
        Vector4Dd clip1 = modelViewProjection.multiply(Vector4Dd(
            inPositions.get(i + 3), inPositions.get(i + 4),
            inPositions.get(i + 5), 1.0));
        Vector4Dd clipped0;
        Vector4Dd clipped1;
        if ( !HomogeneousClipper::clipSegment(clip0, clip1, clipped0,
                                              clipped1) ) {
            continue;
        }

        Vector4Dd ndc0 = clipped0.dividedByW();
        Vector4Dd ndc1 = clipped1.dividedByW();
        double dxPixels = (ndc1.x() - ndc0.x()) * width / 2.0;
        double dyPixels = (ndc1.y() - ndc0.y()) * height / 2.0;
        double lengthPixels = std::hypot(dxPixels, dyPixels);
        if ( lengthPixels <= MINIMUM_LENGTH_IN_PIXELS ) {
            continue;
        }

        double offsetX = -dyPixels / lengthPixels * halfWidth * 2.0 / width;
        double offsetY = dxPixels / lengthPixels * halfWidth * 2.0 / height;

        // Two triangles: 0+, 0-, 1+ and 1+, 0-, 1-
        addVertex(ndc0, offsetX, offsetY, inColors, i);
        addVertex(ndc0, -offsetX, -offsetY, inColors, i);
        addVertex(ndc1, offsetX, offsetY, inColors, i + 3);
        addVertex(ndc1, offsetX, offsetY, inColors, i + 3);
        addVertex(ndc0, -offsetX, -offsetY, inColors, i);
        addVertex(ndc1, -offsetX, -offsetY, inColors, i + 3);
    }
}

void ThickLineTessellator::addVertex(const Vector4Dd& ndc, double offsetX,
    double offsetY, const java::ArrayList<float>& inColors, long colorIndex)
{
    positions.add((float)(ndc.x() + offsetX));
    positions.add((float)(ndc.y() + offsetY));
    positions.add((float)ndc.z());
    colors.add(inColors.get(colorIndex));
    colors.add(inColors.get(colorIndex + 1));
    colors.add(inColors.get(colorIndex + 2));
}

const java::ArrayList<float>& ThickLineTessellator::getPositions() const
{
    return positions;
}

const java::ArrayList<float>& ThickLineTessellator::getColors() const
{
    return colors;
}
