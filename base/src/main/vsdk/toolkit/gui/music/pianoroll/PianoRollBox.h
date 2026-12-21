#ifndef __VSDK_PIANO_ROLL_BOX__
#define __VSDK_PIANO_ROLL_BOX__

/**
Where a part of a `PianoRoll` is: a rectangle in pixels, from its upper left
corner

C++ port of Java's `vsdk.toolkit.gui.music.pianoroll.PianoRollBox`.
*/
class PianoRollBox
{
  private:
    double x;
    double y;
    double width;
    double height;

  public:
    PianoRollBox(double inX, double inY, double inWidth, double inHeight);

    double getX() const;

    double getY() const;

    double getWidth() const;

    double getHeight() const;

    double getRight() const;

    double getBottom() const;

    bool contains(double inX, double inY) const;

    /**
    The part of this rectangle inside another one; without width or height when
    there is none
    */
    PianoRollBox clipTo(const PianoRollBox &other) const;
};

inline double PianoRollBox::getX() const
{
    return x;
}

inline double PianoRollBox::getY() const
{
    return y;
}

inline double PianoRollBox::getWidth() const
{
    return width;
}

inline double PianoRollBox::getHeight() const
{
    return height;
}

#endif
