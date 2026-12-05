#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelection.h"

Md2ViewerSelection::Md2ViewerSelection(Md2ViewerSelectionKind kind,
                                       int index, int corner,
                                       const java::String& elementName,
                                       const java::String& type)
    : kind(kind), index(index), corner(corner), elementName(elementName),
      type(type)
{
}

Md2ViewerSelectionKind Md2ViewerSelection::getKind() const
{
    return kind;
}

int Md2ViewerSelection::getIndex() const
{
    return index;
}

int Md2ViewerSelection::getCorner() const
{
    return corner;
}

const java::String& Md2ViewerSelection::getElementName() const
{
    return elementName;
}

const java::String& Md2ViewerSelection::getType() const
{
    return type;
}
