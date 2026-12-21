#ifndef __MD2_VIEWER_CORNER_LABEL__
#define __MD2_VIEWER_CORNER_LABEL__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

/**
A text of the HUD of an MD2 viewer attached to a vertex of the selection.

C++ port of Java's `vsdk.toolkit.gui.viewer.md2.Md2ViewerCornerLabel`. C++
port note: the default constructor (an empty label at the origin) is for
the containers.
*/
class Md2ViewerCornerLabel {
private:
    Vector3Dd position;
    java::String text;
    bool emphasized;

public:
    // Only used by ArrayList
    Md2ViewerCornerLabel();
    Md2ViewerCornerLabel(const Vector3Dd& position, const java::String& text,
                         bool emphasized);

    /// The vertex, in the pose being shown
    const Vector3Dd& getPosition() const;

    const java::String& getText() const;

    /// True for the corner the path names, drawn in red
    bool isEmphasized() const;
};

#endif
