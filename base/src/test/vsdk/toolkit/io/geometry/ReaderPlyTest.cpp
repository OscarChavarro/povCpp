#include <cstring>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "java/io/ByteArrayInputStream.h"
#include "java/io/File.h"
#include "java/io/IOException.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/ply/ReaderPly.h"
#include "java/io/TemporaryFile.h"

namespace {

std::vector<unsigned char> bytesOf(const std::string& text)
{
    return std::vector<unsigned char>(text.begin(), text.end());
}

std::vector<unsigned char> ascii(std::initializer_list<const char*> lines)
{
    std::string text;
    for ( const char* line : lines ) {
        text += line;
        text += "\n";
    }
    return bytesOf(text);
}

ReaderPlyResult* read(const std::vector<unsigned char>& bytes)
{
    java::ByteArrayInputStream input(bytes.data(), (int)bytes.size());
    return ReaderPly::importGeometry(input);
}

std::vector<int> triangleIndexes(TriangleMesh* mesh)
{
    std::vector<int> out;
    for ( long int i = 0; i < mesh->getTriangleIndexes().size(); i++ ) {
        out.push_back(mesh->getTriangleIndexes().get(i));
    }
    return out;
}

/** The point as the file has it: the reader turns (x, y, z) into (x, -z, y). */
void expectPoint(const Vector3Dd& point, double x, double y, double z)
{
    EXPECT_NEAR(point.x(), x, 1e-12);
    EXPECT_NEAR(point.y(), -z, 1e-12);
    EXPECT_NEAR(point.z(), y, 1e-12);
}

class Writer {
  public:
    std::vector<unsigned char> bytes;
    bool bigEndian;

    explicit Writer(bool bigEndian) : bigEndian(bigEndian) {}

    void put(const void* value, int size)
    {
        const unsigned char* raw = (const unsigned char*)value;
        for ( int i = 0; i < size; i++ ) {
            bytes.push_back(raw[bigEndian ? size - 1 - i : i]);
        }
    }

    template <class T> Writer& operator<<(T value)
    {
        put(&value, (int)sizeof(T));
        return *this;
    }
};

/**
Five vertices with a scalar of each type before x, y and z and a list to
skip, an element to skip, and three faces between two scalars.
*/
std::vector<unsigned char> binary(bool bigEndian)
{
    std::string header = std::string("ply\nformat binary_") +
        (bigEndian ? "big" : "little") + "_endian 1.0\n"
        "element vertex 5\n"
        "property char a\nproperty uchar b\nproperty short c\n"
        "property ushort d\nproperty int e\nproperty uint f\n"
        "property float x\nproperty double y\nproperty float32 z\n"
        "property list uint8 int16 skipme\n"
        "element edge 2\n"
        "property int32 v1\nproperty int32 v2\n"
        "property list ushort float64 w\n"
        "element face 3\n"
        "property int8 g\n"
        "property list uchar int32 vertex_indices\n"
        "property uint16 h\n"
        "end_header\n";
    Writer data(bigEndian);
    data.bytes = bytesOf(header);
    for ( int i = 0; i < 5; i++ ) {
        data << (signed char)-5 << (unsigned char)250 << (short)-300
             << (unsigned short)60000 << (int)-70000 << (unsigned int)4000000000U
             << (float)i << (double)(i * 0.5) << (float)(-i * 0.25)
             << (unsigned char)2 << (short)-1 << (short)2;
    }
    for ( int i = 0; i < 2; i++ ) {
        data << (int)i << (int)(i + 1) << (unsigned short)1 << (double)3.5;
    }
    const std::vector< std::vector<int> > faces = {{0, 1, 2}, {0, 2, 3, 4}, {1, 2, 7}};
    for ( const std::vector<int>& face : faces ) {
        data << (signed char)-1 << (unsigned char)face.size();
        for ( int index : face ) {
            data << index;
        }
        data << (unsigned short)65535;
    }
    return data.bytes;
}

}

TEST(ReaderPlyTest, given_polygons_when_reading_then_makesFansAndDropsOutOfRangeIndices)
{
    // 1. Arrange
    std::vector<unsigned char> source = ascii({"ply", "format ascii 1.0", "element vertex 4",
        "property float x", "property float y", "property float z",
        "element face 2", "property list uchar int vertex_indices",
        "end_header", "0 0 0", "1 0 0", "1 1 0", "0 1 0",
        "4 0 1 2 3", "3 0 1 -1"});

    // Action
    ReaderPlyResult* result = read(source);

    // Assert
    EXPECT_EQ(result->pointCloud.size(), 4);
    EXPECT_EQ(result->pointCloud.get(2).z(), 1.0);
    ASSERT_NE(result->triangleMesh, nullptr);
    EXPECT_EQ(triangleIndexes(result->triangleMesh), std::vector<int>({0, 1, 2, 0, 2, 3}));
    delete result;
}

TEST(ReaderPlyTest, given_asciiWithOtherProperties_when_reading_then_usesOnlyPositionsAndIndices)
{
    // 1. Arrange
    std::vector<unsigned char> source = bytesOf(
        "ply\r\nFORMAT ascii 1.0\r\ncomment by hand\r\n"
        "obj_info none\r\nelement vertex 4\r\nproperty float x\r\n"
        "property float y\r\nproperty float z\r\nproperty uchar red\r\n"
        "property list uchar int extra\r\nelement material 1\r\n"
        "property list uchar float data\r\nelement face 3\r\n"
        "property uchar flags\r\nproperty list uchar int vertex_index\r\n"
        "property list uchar float texcoord\r\nEND_HEADER\r\n"
        "0 0 0 255 2 7 8\r\n1 0 0 1 0\r\n1 1 0 2 1 9\r\n0 1\r\n"
        "2 0.5 0.25\r\n"
        "1 4 0 1 2 3 2 0.1 0.2\r\n7 3 0 1 9\r\n1 2 2 3\r\n");

    // Action
    ReaderPlyResult* result = read(source);

    // Assert
    EXPECT_EQ(result->pointCloud.size(), 4);
    expectPoint(result->pointCloud.get(2), 1, 1, 0);
    expectPoint(result->pointCloud.get(3), 0, 1, 0);
    TriangleMesh* mesh = result->triangleMesh;
    ASSERT_NE(mesh, nullptr);
    EXPECT_EQ(triangleIndexes(mesh), std::vector<int>({0, 1, 2, 0, 2, 3}));
    EXPECT_STREQ(mesh->getName().c_str(), "PLY mesh");
    EXPECT_EQ(mesh->getVertexNormals().size(), 12);
    ASSERT_EQ(mesh->getMaterialRanges().size(), 1);
    EXPECT_EQ(mesh->getMaterialRanges().get(0).get(0), 0);
    EXPECT_EQ(mesh->getMaterialRanges().get(0).get(1), 0);
    delete result;
}

TEST(ReaderPlyTest, given_binaryFiles_when_reading_then_decodesEachTypeInBothByteOrders)
{
    for ( bool bigEndian : {false, true} ) {
        // 1. Arrange
        std::vector<unsigned char> source = binary(bigEndian);

        // Action
        ReaderPlyResult* result = read(source);

        // Assert
        ASSERT_EQ(result->pointCloud.size(), 5) << bigEndian;
        for ( int i = 0; i < 5; i++ ) {
            expectPoint(result->pointCloud.get(i), i, i * 0.5, -i * 0.25);
        }
        ASSERT_NE(result->triangleMesh, nullptr);
        EXPECT_EQ(triangleIndexes(result->triangleMesh),
                  std::vector<int>({0, 1, 2, 0, 2, 3, 0, 3, 4}));
        delete result;
    }
}

TEST(ReaderPlyTest, given_noUsableFaces_when_reading_then_hasOnlyThePointCloud)
{
    // 1. Arrange
    std::vector<unsigned char> points = ascii({"ply", "format ascii 1.0", "element vertex 2",
        "property float x", "property float y", "property float z",
        "end_header", "1 2 3", "4 5 6"});
    std::vector<unsigned char> outOfRange = ascii({"ply", "format ascii 1.0",
        "element vertex 3", "property float x", "property float y",
        "property float z", "element face 1",
        "property list uchar int vertex_indices", "end_header",
        "0 0 0", "1 0 0", "0 1 0", "3 0 1 5"});

    // Action
    ReaderPlyResult* pointsResult = read(points);
    ReaderPlyResult* outOfRangeResult = read(outOfRange);

    // Assert
    EXPECT_EQ(pointsResult->pointCloud.size(), 2);
    expectPoint(pointsResult->pointCloud.get(1), 4, 5, 6);
    EXPECT_EQ(pointsResult->triangleMesh, nullptr);
    EXPECT_EQ(outOfRangeResult->pointCloud.size(), 3);
    EXPECT_EQ(outOfRangeResult->triangleMesh, nullptr);
    delete pointsResult;
    delete outOfRangeResult;
}

TEST(ReaderPlyTest, given_sampleFile_when_importingTheEnvironment_then_addsItsMesh)
{
    // 1. Arrange
    java::File file(VITRAL_REPOSITORY_ROOT "/etc/geometry/mug.ply");
    SimpleScene scene;

    // Action
    ReaderPly::importEnvironment(file, &scene);

    // Assert
    ASSERT_EQ(scene.getSimpleBodies().size(), 1);
    TriangleMesh* mesh = dynamic_cast<TriangleMesh*>(scene.getSimpleBodies().get(0)->getGeometry());
    ASSERT_NE(mesh, nullptr);
    EXPECT_EQ(mesh->getNumVertices(), 1725);
    EXPECT_EQ(mesh->getNumTriangles(), 3450);
    EXPECT_FALSE(scene.getSimpleBodies().get(0)->getMaterial()->isDoubleSided());
}

TEST(ReaderPlyTest, given_fileWithoutFaces_when_importingTheEnvironment_then_addsNoBody)
{
    // 1. Arrange
    TemporaryFile file;
    std::vector<unsigned char> source = ascii({"ply", "format ascii 1.0", "element vertex 1",
        "property float x", "end_header", "1"});
    file.write(source.data(), (int)source.size());
    SimpleScene scene;

    // Action
    ReaderPly::importEnvironment(java::File(file.name()), &scene);

    // Assert
    EXPECT_TRUE(scene.getSimpleBodies().isEmpty());
}

TEST(ReaderPlyTest, given_brokenStreams_when_reading_then_throws)
{
    // 1. Arrange
    std::vector<unsigned char> full = binary(false);
    std::vector< std::vector<unsigned char> > streams = {
        ascii({"solid"}),
        std::vector<unsigned char>(),
        ascii({"ply", "format utf8 1.0", "end_header"}),
        ascii({"ply", "format ascii 1.0", "element vertex 1"}),
        ascii({"ply", "format"}),
        ascii({"ply", "element vertex"}),
        ascii({"ply", "element vertex 1", "property float"}),
        ascii({"ply", "element face 1", "property list uchar vertex_indices"}),
        ascii({"ply", "format ascii 1.0", "element vertex 2", "property float x", "end_header", "1"}),
        std::vector<unsigned char>(full.begin(), full.end() - 1),
        ascii({"ply", "format binary_little_endian 1.0", "element vertex 1",
               "property half x", "end_header", "12"})
    };
    const bool illegalArgument[] = {true, true, true, false, false, false, false, false,
                                    false, false, false};
    const char* problems[] = {"not a PLY", "not a PLY", "unsupported PLY format",
        "before end_header", "malformed", "malformed", "malformed",
        "malformed", "ends before its data", "ends before its data",
        "\"half\" is not supported"};

    for ( size_t i = 0; i < streams.size(); i++ ) {
        // Action
        std::string message;
        bool isIllegalArgument = false;
        bool isIOException = false;
        try {
            delete read(streams[i]);
        }
        catch ( const java::IllegalArgumentException& e ) {
            isIllegalArgument = true;
            message = e.getMessage().c_str();
        }
        catch ( const java::IOException& e ) {
            isIOException = true;
            message = e.getMessage().c_str();
        }

        // Assert
        EXPECT_EQ(isIllegalArgument, illegalArgument[i]) << problems[i];
        EXPECT_EQ(isIOException, !illegalArgument[i]) << problems[i];
        EXPECT_NE(message.find(problems[i]), std::string::npos) << message;
    }
}
