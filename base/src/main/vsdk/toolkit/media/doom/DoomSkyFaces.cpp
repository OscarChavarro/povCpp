#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/RGBPixel.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/media/doom/DoomSkyFaces.h"

constexpr int DoomSkyFaces::FRONT;
constexpr int DoomSkyFaces::RIGHT;
constexpr int DoomSkyFaces::BACK;
constexpr int DoomSkyFaces::LEFT;
constexpr int DoomSkyFaces::DOWN;
constexpr int DoomSkyFaces::UP;
constexpr int DoomSkyFaces::FACES;
constexpr int DoomSkyFaces::COLUMNS_IN_A_TURN;
constexpr int DoomSkyFaces::HORIZON_ROW;
constexpr int DoomSkyFaces::FOCAL_LENGTH;

Vector3Dd DoomSkyFaces::directionOf(int face, double u, double v)
{
    switch (face)
    {
        case DoomSkyFaces::FRONT:
            return Vector3Dd(u - 0.5, 0.5, 0.5 - v);
        case DoomSkyFaces::RIGHT:
            return Vector3Dd(0.5, 0.5 - u, 0.5 - v);
        case DoomSkyFaces::BACK:
            return Vector3Dd(0.5 - u, -0.5, 0.5 - v);
        case DoomSkyFaces::LEFT:
            return Vector3Dd(-0.5, u - 0.5, 0.5 - v);
        case DoomSkyFaces::DOWN:
            return Vector3Dd(u - 0.5, 0.5 - v, -0.5);
        default:
            return Vector3Dd(u - 0.5, v - 0.5, 0.5);
    }
}

/**
The column of the sky texture of 'width' columns seen in the direction d
*/
int DoomSkyFaces::columnOf(const Vector3Dd &d, double pi, int width)
{
    const double turn = std::atan2(d.y(), d.x()) / (2.0 * pi);
    const int column = static_cast<int>(std::floor(turn * COLUMNS_IN_A_TURN));
    return ((column % width) + width) % width;
}

/**
On the four sides, x and y of the direction of a texel depend only on its column in the face, so the column of the
sky and the horizontal length are found once for each column of the face; up and down, for each texel.
*/
DoomSkyFaces::DoomSkyFaces(const DoomPicture &sky, const RGBColorPalette &palette, int size)
    : faces()
{
    RGBImageUncompressed *image = sky.isEmpty() ? nullptr : sky.exportToRgbImage(palette);
    const double pi = std::acos(-1.0);
    for (int face = 0; face < FACES; face++)
    {
        faces[face] = new RGBAImageUncompressed();
        faces[face]->init(size, size);
        const bool side = face != DOWN && face != UP;
        java::ArrayList<int> columns;
        java::ArrayList<double> horizontals;
        if (side && image != nullptr)
        {
            for (int x = 0; x < size; x++)
            {
                const Vector3Dd d = directionOf(face, (x + 0.5) / size, 0.5);
                columns.add(columnOf(d, pi, sky.getWidth()));
                horizontals.add(std::sqrt(d.x() * d.x() + d.y() * d.y()));
            }
        }
        for (int y = 0; y < size; y++)
        {
            for (int x = 0; x < size; x++)
            {
                if (image == nullptr)
                {
                    faces[face]->putPixel(x, y, 0, 0, 0, static_cast<char>(255));
                    continue;
                }
                const Vector3Dd d = directionOf(face, (x + 0.5) / size, (y + 0.5) / size);
                const int column = side ? columns.get(x) : columnOf(d, pi, sky.getWidth());
                const double horizontal = side ? horizontals.get(x) : std::sqrt(d.x() * d.x() + d.y() * d.y());
                const double row = horizontal > 0.0 ? HORIZON_ROW - FOCAL_LENGTH * d.z() / horizontal
                                                    : (d.z() > 0.0 ? 0.0 : sky.getHeight() - 1.0);
                int r = static_cast<int>(std::floor(row));
                r = r < 0 ? 0 : (r >= sky.getHeight() ? sky.getHeight() - 1 : r);
                RGBPixel texel;
                image->getPixelRgb(column, r, &texel);
                faces[face]->putPixel(x, y, texel.r, texel.g, texel.b, static_cast<char>(255));
            }
        }
    }
    delete image;
}

DoomSkyFaces::~DoomSkyFaces()
{
    for (int face = 0; face < FACES; face++)
    {
        delete faces[face];
    }
}
