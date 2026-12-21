#ifndef __VSDK_PASTEL_COLORS__
#define __VSDK_PASTEL_COLORS__

class ColorRgb;

/**
Pastel colors that tell apart the elements of a list: the hue of each one is
the one of the element before turned by the golden angle, so that near
elements never look alike, however many there are.

C++ port of Java's `vsdk.toolkit.common.color.PastelColors`.
*/
class PastelColors
{
  private:
    PastelColors();

    static double channel(double p, double q, double hue);

  public:
    /**
    The color of the element in a place of a list, from 0
    @param firstHue the hue of the first one, in degrees: 0 is red
    */
    static ColorRgb colorOf(double firstHue, int order);
};

#endif
