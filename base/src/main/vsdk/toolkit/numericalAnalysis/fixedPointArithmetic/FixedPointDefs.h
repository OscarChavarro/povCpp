#ifndef __VSDK_FIXED_POINT_DEFS__
#define __VSDK_FIXED_POINT_DEFS__

/**
Fixed point numbers of 32 bits, as 16.16 (16 bits of integer part and 16 of
fraction), as the Doom engine uses them
*/
class FixedPointDefs
{
  public:
    static constexpr int FRACBITS = 16;
    static constexpr int FRACUNIT = (1 << FRACBITS);
};

typedef int fixed_t;

#endif
