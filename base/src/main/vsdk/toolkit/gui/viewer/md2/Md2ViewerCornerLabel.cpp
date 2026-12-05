#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerCornerLabel.h"

Md2ViewerCornerLabel::Md2ViewerCornerLabel()
    : position(), text(), emphasized(false)
{
}

Md2ViewerCornerLabel::Md2ViewerCornerLabel(const Vector3Dd& position,
                                           const java::String& text,
                                           bool emphasized)
    : position(position), text(text), emphasized(emphasized)
{
}

const Vector3Dd& Md2ViewerCornerLabel::getPosition() const
{
    return position;
}

const java::String& Md2ViewerCornerLabel::getText() const
{
    return text;
}

bool Md2ViewerCornerLabel::isEmphasized() const
{
    return emphasized;
}
