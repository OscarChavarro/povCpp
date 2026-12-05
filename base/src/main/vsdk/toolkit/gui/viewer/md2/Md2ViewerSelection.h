#ifndef __MD2_VIEWER_SELECTION__
#define __MD2_VIEWER_SELECTION__

#include "java/lang/String.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelectionKind.h"

/**
An element of an MD2 model selected in the host of an MD2 viewer: a
triangle of the triangle list, or an OpenGL command (a strip or a fan), with
an optional corner of a triangle to emphasize. It is immutable.

C++ port of Java's `vsdk.toolkit.gui.viewer.md2.Md2ViewerSelection`. C++
port note: it is a value, copied where Java shares the reference.
*/
class Md2ViewerSelection {
private:
    Md2ViewerSelectionKind kind;
    int index;
    int corner;
    java::String elementName;
    java::String type;

public:
    /**
    @param kind what the selection points at
    @param index the index of the triangle, or of the OpenGL command in the
    order of the file
    @param corner the corner of the triangle to emphasize (0 to 2), or -1
    @param elementName the path the host gave
    @param type the type the host gave
    */
    Md2ViewerSelection(Md2ViewerSelectionKind kind, int index, int corner,
                       const java::String& elementName,
                       const java::String& type);

    Md2ViewerSelectionKind getKind() const;
    int getIndex() const;
    int getCorner() const;
    const java::String& getElementName() const;
    const java::String& getType() const;
};

#endif
