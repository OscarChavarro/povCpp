#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CellSolid.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidMeshConstructions.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditing.h"

CellSolid::CellSolid()
{
    int i;

    for ( i = 0; i < COUNT; i++ ) {
        cells[i] = false;
    }
}

int CellSolid::index(int x, int y, int z)
{
    return ((x + 1) * PADDED + y + 1) * PADDED + z + 1;
}

bool CellSolid::has(int x, int y, int z) const
{
    return cells[index(x, y, z)];
}

void CellSolid::set(int x0, int y0, int z0, int x1, int y1, int z1,
    bool value)
{
    int x;
    int y;
    int z;

    for ( x = x0; x < x1; x++ ) {
        for ( y = y0; y < y1; y++ ) {
            for ( z = z0; z < z1; z++ ) {
                cells[index(x, y, z)] = value;
            }
        }
    }
}

CellSolid CellSolid::ofBox(int x0, int y0, int z0, int x1, int y1, int z1)
{
    CellSolid solid;

    solid.set(x0, y0, z0, x1, y1, z1, true);
    return solid;
}

CellSolid CellSolid::withBox(int x0, int y0, int z0, int x1, int y1,
    int z1) const
{
    CellSolid solid(*this);

    solid.set(x0, y0, z0, x1, y1, z1, true);
    return solid;
}

int CellSolid::volume() const
{
    int count = 0;
    int i;

    for ( i = 0; i < COUNT; i++ ) {
        count += cells[i] ? 1 : 0;
    }
    return count;
}

CellSolid CellSolid::combine(const CellSolid& other, int op) const
{
    CellSolid result;
    int i;

    for ( i = 0; i < COUNT; i++ ) {
        bool a = cells[i];
        bool b = other.cells[i];
        result.cells[i] =
            op == PolyhedralBoundedSolidModeler::UNION ? (a || b) :
            op == PolyhedralBoundedSolidModeler::INTERSECTION ? (a && b) :
            (a && !b);
    }
    return result;
}

bool CellSolid::isManifold() const
{
    int x;
    int y;
    int z;

    for ( x = 0; x <= SIZE; x++ ) {
        for ( y = 0; y <= SIZE; y++ ) {
            for ( z = 0; z <= SIZE; z++ ) {
                int corner = cellsAround(x, y, z);
                if ( !isConnected(corner) || !isConnected(~corner & 255) ) {
                    return false;
                }
            }
        }
    }
    return true;
}

/** One bit for each of the 8 cells around a point. */
int CellSolid::cellsAround(int x, int y, int z) const
{
    int bits = 0;
    int k;

    for ( k = 0; k < 8; k++ ) {
        if ( has(x - 1 + (k & 1), y - 1 + ((k >> 1) & 1),
                 z - 1 + ((k >> 2) & 1)) ) {
            bits |= 1 << k;
        }
    }
    return bits;
}

bool CellSolid::isConnected(int bits)
{
    int reached = bits & -bits;
    int step;
    int k;

    for ( step = 0; step < 8; step++ ) {
        for ( k = 0; k < 8; k++ ) {
            if ( (reached & (1 << k)) != 0 ) {
                reached |= bits & ((1 << (k ^ 1)) | (1 << (k ^ 2)) |
                    (1 << (k ^ 4)));
            }
        }
    }
    return reached == bits;
}

PolyhedralBoundedSolid* CellSolid::toSolid(const Matrix4x4d& motion) const
{
    const int points = SIZE + 1;
    int vertexAt[(SIZE + 1) * (SIZE + 1) * (SIZE + 1)] = { 0 };
    java::ArrayList<Vector3Dd> positions;
    java::ArrayList<java::ArrayList<int> > faces;
    int x;
    int y;
    int z;
    int axis;
    int side;
    int i;

    for ( x = 0; x < SIZE; x++ ) {
        for ( y = 0; y < SIZE; y++ ) {
            for ( z = 0; z < SIZE; z++ ) {
                for ( axis = 0; has(x, y, z) && axis < 3; axis++ ) {
                    for ( side = 0; side < 2; side++ ) {
                        int step = side == 1 ? 1 : -1;
                        if ( has(x + (axis == 0 ? step : 0),
                                 y + (axis == 1 ? step : 0),
                                 z + (axis == 2 ? step : 0)) ) {
                            continue;
                        }
                        int corners[4];
                        for ( i = 0; i < 4; i++ ) {
                            int p[3] = { x, y, z };
                            p[axis] += side;
                            p[(axis + 1) % 3] += i == 1 || i == 2 ? 1 : 0;
                            p[(axis + 2) % 3] += i >= 2 ? 1 : 0;
                            int key = (p[0] * points + p[1]) * points + p[2];
                            if ( vertexAt[key] == 0 ) {
                                positions.add(motion.multiply(
                                    Vector3Dd(p[0], p[1], p[2])));
                                vertexAt[key] = (int)positions.size();
                            }
                            corners[side == 1 ? i : 3 - i] =
                                vertexAt[key] - 1;
                        }
                        java::ArrayList<int> face;
                        for ( i = 0; i < 4; i++ ) {
                            face.add(corners[i]);
                        }
                        faces.add(face);
                    }
                }
            }
        }
    }

    PolyhedralBoundedSolid* solid = PolyhedralBoundedSolidMeshConstructions
        ::createFromPolygonMesh(positions, faces);
    PolyhedralBoundedSolidTopologyEditing::maximizeFaces(solid);
    return solid;
}

CellSolidCases::CellSolidCases(int seed) : state(seed)
{
}

int CellSolidCases::next(int limit)
{
    state = (state * 25173L + 13849L) & 0xFFFFL;
    return (int)((state >> 4) % limit);
}

CellSolid CellSolidCases::solid()
{
    CellSolid solid;
    int boxes = 1 + next(3);
    int i;

    for ( i = 0; i < boxes; i++ ) {
        // The order of the calls is the one of the Java arguments
        int x = next(3);
        int y = next(3);
        int z = next(3);
        int x1 = x + 1 + next(4 - x);
        int y1 = y + 1 + next(4 - y);
        int z1 = z + 1 + next(4 - z);
        solid.set(x, y, z, x1, y1, z1, i < 2);
    }
    return solid;
}
