#ifndef __VSDK_DOOM_SKY_FACES__
#define __VSDK_DOOM_SKY_FACES__

class DoomPicture;
class RGBAImageUncompressed;
class RGBColorPalette;
class Vector3Dd;

/**
The six faces of a cube map (as CubemapBackground of VITRAL takes them:
front +y, right +x, back -y, left -x, down -z and up +z, each one seen from
the center of the cube) that show the sky texture of a map as the engine
draws it (R_DrawPlanes): around the horizon, 1024 columns of the texture
in a turn, counterclockwise from +x, repeating it as it is narrower; up and
down, the row 100 at the horizon and 160 rows for each unit of the tangent
of the angle down, as on a screen of 320 x 200 with a field of view of 90
degrees, and the first or the last row beyond the texture.
*/
class DoomSkyFaces
{
  private:
    /**
    The direction from the center of the cube to the texel (u, v) of a face, u
    to the right and v down in [0, 1], as CubemapBackground::colorInDireccion
    reads the faces
    */
    static Vector3Dd directionOf(int face, double u, double v);

    static int columnOf(const Vector3Dd &d, double pi, int width);

  public:
    static constexpr int FRONT = 0;
    static constexpr int RIGHT = 1;
    static constexpr int BACK = 2;
    static constexpr int LEFT = 3;
    static constexpr int DOWN = 4;
    static constexpr int UP = 5;
    static constexpr int FACES = 6;
    static constexpr int COLUMNS_IN_A_TURN = 1024;
    static constexpr int HORIZON_ROW = 100;
    static constexpr int FOCAL_LENGTH = 160;

  private:
    RGBAImageUncompressed *faces[FACES];

  public:
    /**
    Faces of size x size texels; an empty sky gives black faces
    */
    DoomSkyFaces(const DoomPicture &sky, const RGBColorPalette &palette, int size);
    ~DoomSkyFaces();

    RGBAImageUncompressed *getFace(int face) const;

  private:
    DoomSkyFaces(const DoomSkyFaces &other);
    DoomSkyFaces &operator=(const DoomSkyFaces &other);
};

/**
The face, owned by this object
*/
inline RGBAImageUncompressed *DoomSkyFaces::getFace(int face) const
{
    return faces[face];
}

#endif
