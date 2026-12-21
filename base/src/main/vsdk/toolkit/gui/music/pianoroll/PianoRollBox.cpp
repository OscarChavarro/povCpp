#include "java/lang/Math.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"

PianoRollBox::PianoRollBox(double inX, double inY, double inWidth, double inHeight)
    : x(inX), y(inY), width(inWidth), height(inHeight)
{
}

double PianoRollBox::getRight() const
{
    return x + width;
}

double PianoRollBox::getBottom() const
{
    return y + height;
}

bool PianoRollBox::contains(double inX, double inY) const
{
    return inX >= x && inX < x + width && inY >= y && inY < y + height;
}

PianoRollBox PianoRollBox::clipTo(const PianoRollBox &other) const
{
    const double left = java::Math::max(x, other.x);
    const double top = java::Math::max(y, other.y);
    return PianoRollBox(left, top, java::Math::max(0.0, java::Math::min(getRight(), other.getRight()) - left),
                        java::Math::max(0.0, java::Math::min(getBottom(), other.getBottom()) - top));
}
