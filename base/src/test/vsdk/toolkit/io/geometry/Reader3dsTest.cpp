#include <cstring>
#include <map>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "java/io/BufferedInputStream.h"
#include "java/io/ByteArrayInputStream.h"
#include "java/io/File.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"
#include "vsdk/toolkit/io/geometry/EnvironmentPersistence.h"
#include "vsdk/toolkit/io/geometry/max3ds/Reader3ds.h"
#include "vsdk/toolkit/media/Image.h"

/*
C++ counterpart of Java's `Reader3dsTest`. C++ port notes: a read that fails
answers false and gives its problem in `getReadProblem` (Java throws an
`IOException`), and the 3DS data are built in `std::vector`s (Java:
`ByteBuffer`).
*/
namespace {

const double EPSILON = 1.0e-6;
const std::string GEOMETRY_FOLDER = VITRAL_REPOSITORY_ROOT "/etc/geometry";

typedef std::vector<unsigned char> Bytes;

Bytes concat(std::initializer_list<Bytes> parts)
{
    Bytes all;
    for ( const Bytes& part : parts ) {
        all.insert(all.end(), part.begin(), part.end());
    }
    return all;
}

void putInt(Bytes& data, size_t offset, unsigned int value)
{
    for ( int i = 0; i < 4; i++ ) {
        data[offset + i] = (unsigned char)((value >> (8 * i)) & 0xff);
    }
}

Bytes chunk(int id, std::initializer_list<Bytes> parts = {})
{
    Bytes content = concat(parts);
    Bytes data(6);
    data[0] = (unsigned char)(id & 0xff);
    data[1] = (unsigned char)((id >> 8) & 0xff);
    putInt(data, 2, (unsigned int)(6 + content.size()));
    data.insert(data.end(), content.begin(), content.end());
    return data;
}

Bytes word(int value)
{
    return Bytes({(unsigned char)(value & 0xff), (unsigned char)((value >> 8) & 0xff)});
}

Bytes floats(const std::vector<double>& values)
{
    Bytes data(4 * values.size());
    for ( size_t i = 0; i < values.size(); i++ ) {
        float value = (float)values[i];
        unsigned int bits;
        std::memcpy(&bits, &value, 4);
        putInt(data, 4 * i, bits);
    }
    return data;
}

Bytes string(const char* text)
{
    Bytes data(text, text + std::strlen(text) + 1);
    return data;
}

Bytes main3ds(std::initializer_list<Bytes> chunks)
{
    return chunk(0x4D4D, chunks);
}

Bytes mesh(std::initializer_list<Bytes> chunks)
{
    return chunk(0x3D3D, chunks);
}

/// An object block with a triangle mesh made of the chunks
Bytes objectBlock(const char* name, std::initializer_list<Bytes> chunks)
{
    return chunk(0x4000, {string(name), chunk(0x4100, chunks)});
}

Bytes objectBlockOf(const char* name, const Bytes& content)
{
    return chunk(0x4000, {string(name), content});
}

/// Vertex i is at (i, 2i, 0)
Bytes vertices(int count)
{
    std::vector<double> values(3 * count, 0.0);
    for ( int i = 0; i < count; i++ ) {
        values[3 * i] = i;
        values[3 * i + 1] = 2 * i;
    }
    return chunk(0x4110, {word(count), floats(values)});
}

/// Vertex i has the coordinates (i, i + 0.5)
Bytes uvs(int count)
{
    std::vector<double> values(2 * count, 0.0);
    for ( int i = 0; i < count; i++ ) {
        values[2 * i] = i;
        values[2 * i + 1] = i + 0.5;
    }
    return chunk(0x4140, {word(count), floats(values)});
}

Bytes triangles(const std::vector<int>& indexes, std::initializer_list<Bytes> subChunks = {})
{
    Bytes faces = word((int)indexes.size() / 3);
    for ( size_t i = 0; i < indexes.size(); i += 3 ) {
        faces = concat({faces, word(indexes[i]), word(indexes[i + 1]), word(indexes[i + 2]), word(7)});
    }
    return chunk(0x4120, {faces, concat(subChunks)});
}

Bytes mapping(const char* material, const std::vector<int>& faces)
{
    Bytes content = concat({string(material), word((int)faces.size())});
    for ( int face : faces ) {
        content = concat({content, word(face)});
    }
    return chunk(0x4130, {content});
}

Bytes percentage(int id, int value)
{
    return chunk(id, {chunk(0x0030, {word(value)})});
}

/**
Ambient as bytes, diffuse as floats, specular without a color, shininess 40,
transparency over 100 %, two sided, a texture map, a bump map and a second
texture map.
*/
Bytes material(const char* name, const char* texture)
{
    return chunk(0xAFFF, {
        chunk(0xA000, {string(name)}),
        chunk(0xA010, {chunk(0x0011, {Bytes({255, 0, 0})})}),
        chunk(0xA020, {chunk(0x0010, {floats({0.5, 0.5, 0.25})})}),
        chunk(0xA030),
        percentage(0xA040, 40),
        percentage(0xA050, 150),
        chunk(0xA081),
        chunk(0xA200, {chunk(0x0030, {word(100)}), chunk(0xA300, {string(texture)})}),
        chunk(0xA230, {chunk(0xA300, {string("BUMP.JPG")})}),
        chunk(0xA33A, {chunk(0xA300, {string("SECOND.JPG")})}),
        chunk(0xA087, {floats({1})})});
}

TriangleMesh* meshOf(SimpleScene& scene, int body)
{
    return dynamic_cast<TriangleMesh*>(scene.getSimpleBodies().get(body)->getGeometry());
}

/// Reads the bytes with the texture images of the geometry folder
bool importBytes(const Bytes& file, const char* name, SimpleScene* scene, Reader3ds* reader)
{
    FilePersistenceElement* source = FilePersistenceElement::ofBytes(file.data(), (int)file.size());
    bool read = reader->importEnvironment(source, GEOMETRY_FOLDER.c_str(), name, scene);
    source->close();
    delete source;
    return read;
}

bool importBytes(const Bytes& file, const char* name, SimpleScene* scene)
{
    Reader3ds reader;
    return importBytes(file, name, scene, &reader);
}

std::vector<double> toVector(const java::ArrayList<double>& list)
{
    std::vector<double> values;
    for ( long i = 0; i < list.size(); i++ ) {
        values.push_back(list.get(i));
    }
    return values;
}

std::vector<int> toVector(const java::ArrayList<int>& list)
{
    std::vector<int> values;
    for ( long i = 0; i < list.size(); i++ ) {
        values.push_back(list.get(i));
    }
    return values;
}

std::vector< std::vector<int> > toVector(const java::ArrayList< java::ArrayList<int> >& list)
{
    std::vector< std::vector<int> > values;
    for ( long i = 0; i < list.size(); i++ ) {
        values.push_back(toVector(list.get(i)));
    }
    return values;
}

class EventList : public PersistenceEventSink {
  public:
    std::vector<PersistenceEvent> events;

    virtual void accept(const PersistenceEvent& event) { events.push_back(event); }
};

}

TEST(Reader3dsTest, given_boxFile_when_importing_then_addsOneMeshWithTwelveTriangles)
{
    // 1. Arrange
    SimpleScene scene;

    // Action
    EnvironmentPersistence::importEnvironment(java::File((GEOMETRY_FOLDER + "/box.3ds").c_str()), &scene);

    // Assert
    ASSERT_EQ(1, scene.getSimpleBodies().size());
    TriangleMesh* mesh = meshOf(scene, 0);
    ASSERT_NE(nullptr, mesh);
    EXPECT_EQ(26, mesh->getNumVertices());
    EXPECT_EQ(12, mesh->getNumTriangles());
    EXPECT_EQ(0, mesh->getMaterials().size());
    double* minMax = mesh->getMinMax();
    EXPECT_NEAR(-11.053442, minMax[0], 1.0e-5);
    EXPECT_NEAR(8.076481, minMax[5], 1.0e-5);
    delete[] minMax;
    EXPECT_EQ(1.0, mesh->getVertexUvs().get(0));
}

TEST(Reader3dsTest, given_meshWithMaterials_when_importing_then_ordersTrianglesByMaterial)
{
    // 1. Arrange
    Bytes file = main3ds({mesh({
        material("red", "TRIVIAL.JPG"),
        objectBlock("quad", {vertices(4), uvs(4),
                             triangles({0, 1, 2, 0, 2, 3}, {mapping("ghost", {0}), mapping("red", {1})})})})});
    SimpleScene scene;

    // Action
    bool read = importBytes(file, "quad.3ds", &scene);

    // Assert
    ASSERT_TRUE(read);
    TriangleMesh* mesh = meshOf(scene, 0);
    EXPECT_EQ(std::vector<int>({0, 1, 2, 0, 2, 3}), toVector(mesh->getTriangleIndexes()));
    EXPECT_EQ(std::vector<double>({0, 0.5, 1, 1.5, 2, 2.5, 3, 3.5}), toVector(mesh->getVertexUvs()));
    EXPECT_EQ((std::vector< std::vector<int> >({{1, 0}, {2, 1}})), toVector(mesh->getMaterialRanges()));
    EXPECT_EQ((std::vector< std::vector<int> >({{1, 0}, {2, 2}})), toVector(mesh->getTextureRanges()));

    SimpleMaterial* ghost = mesh->getMaterials().get(0);
    EXPECT_NEAR(0.9, ghost->getDiffuse().g(), EPSILON);

    SimpleMaterial* red = mesh->getMaterials().get(1);
    EXPECT_STREQ("red", red->getName().c_str());
    EXPECT_NEAR(1.0, red->getAmbient().r(), EPSILON);
    EXPECT_NEAR(0.0, red->getAmbient().g(), EPSILON);
    EXPECT_NEAR(0.25, red->getDiffuse().b(), EPSILON);
    EXPECT_NEAR(0.0, red->getSpecular().r(), EPSILON);
    EXPECT_EQ(40.0, red->getPhongExponent());
    EXPECT_NEAR(0.0, red->getOpacity(), EPSILON);
    EXPECT_TRUE(red->isDoubleSided());

    EXPECT_EQ(nullptr, mesh->getTextures().get(0));
    ASSERT_NE(nullptr, mesh->getTextures().get(1));
    EXPECT_GT(mesh->getTextures().get(1)->getXSize(), 0);
    EXPECT_EQ(1, scene.getImages().size());
}

TEST(Reader3dsTest, given_textureThatIsMissing_when_importing_then_usesATestPattern)
{
    // 1. Arrange
    Bytes file = main3ds({mesh({
        material("stone", "MISSING.DDS"),
        objectBlock("triangle", {vertices(3), uvs(3), triangles({0, 1, 2}, {mapping("stone", {0})})})})});
    SimpleScene scene;

    // Action
    bool read = importBytes(file, "stone.3ds", &scene);

    // Assert
    ASSERT_TRUE(read);
    Image* texture = meshOf(scene, 0)->getTextures().get(0);
    ASSERT_NE(nullptr, texture);
    EXPECT_EQ(64, texture->getXSize());
    EXPECT_EQ(64, texture->getYSize());
}

TEST(Reader3dsTest, given_twoFiles_when_theSecondHasNoUvs_then_itsUvsAreZero)
{
    // 1. Arrange
    Bytes withUvs = main3ds({mesh({objectBlock("a", {vertices(3), uvs(3), triangles({0, 1, 2})})})});
    Bytes withoutUvs = main3ds({mesh({objectBlock("b", {vertices(3), triangles({0, 1, 2})})})});
    SimpleScene scene;

    // Action
    importBytes(withUvs, "a.3ds", &scene);
    importBytes(withoutUvs, "b.3ds", &scene);

    // Assert
    EXPECT_EQ(1.0, meshOf(scene, 0)->getVertexUvs().get(2));
    EXPECT_EQ(std::vector<double>(6, 0.0), toVector(meshOf(scene, 1)->getVertexUvs()));
}

TEST(Reader3dsTest, given_chunksThatAreNotGeometry_when_importing_then_skipsThem)
{
    // 1. Arrange
    Bytes file = main3ds({
        chunk(0x0002, {word(3)}),
        mesh({chunk(0x2100, {chunk(0x0011, {Bytes({1, 2, 3})})}),
              objectBlockOf("light", chunk(0x4600, {floats({1, 2, 3})})),
              objectBlock("quad", {chunk(0x4111, {word(0)}), vertices(3),
                                   triangles({0, 1, 2}, {chunk(0x4150, {word(1)})})})}),
        chunk(0xB000, {Bytes(10, 0)})});
    SimpleScene scene;

    // Action
    bool read = importBytes(file, "other.3ds", &scene);

    // Assert
    EXPECT_TRUE(read);
    ASSERT_EQ(1, scene.getSimpleBodies().size());
    EXPECT_EQ(1, meshOf(scene, 0)->getNumTriangles());
}

TEST(Reader3dsTest, given_fileShorterThanItsLength_when_importing_then_readsWhatItHas)
{
    // 1. Arrange
    Bytes file = main3ds({mesh({objectBlock("a", {vertices(3), triangles({0, 1, 2})})})});
    putInt(file, 2, (unsigned int)file.size() + 100);
    SimpleScene scene;

    // Action
    bool read = importBytes(file, "short.3ds", &scene);

    // Assert
    EXPECT_TRUE(read);
    EXPECT_EQ(1, scene.getSimpleBodies().size());
}

TEST(Reader3dsTest, given_otherFormat_when_importing_then_fails)
{
    // 1. Arrange
    Bytes file = chunk(0x1234, {word(0)});
    SimpleScene scene;
    Reader3ds reader;

    // Action
    bool read = importBytes(file, "other.bin", &scene, &reader);

    // Assert
    EXPECT_FALSE(read);
    EXPECT_EQ(PERSISTENCE_OK, reader.getReadStatus());
    EXPECT_NE(std::string::npos, std::string(reader.getReadProblem().c_str()).find("other.bin"));
}

TEST(Reader3dsTest, given_mappingOfAMissingTriangle_when_importing_then_fails)
{
    // 1. Arrange
    Bytes file = main3ds({mesh({objectBlock("a", {vertices(3), triangles({0, 1, 2}, {mapping("red", {0, 5})})})})});
    SimpleScene scene;
    Reader3ds reader;

    // Action
    bool read = importBytes(file, "bad.3ds", &scene, &reader);

    // Assert
    EXPECT_FALSE(read);
    EXPECT_NE(std::string::npos, std::string(reader.getReadProblem().c_str()).find("triangle 5"));
    EXPECT_EQ(0, scene.getSimpleBodies().size());
}

TEST(Reader3dsTest, given_sampleFile_when_importingASequentialElement_then_matchesTheFile)
{
    // 1. Arrange
    std::string path = GEOMETRY_FOLDER + "/f17.3ds";
    SimpleScene fromFile;
    SimpleScene fromStream;
    FilePersistenceElement* file = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    ASSERT_NE(nullptr, file);
    long size = 0;
    ASSERT_EQ(PERSISTENCE_OK, file->length(&size));
    std::vector<unsigned char> bytes(size);
    ASSERT_EQ(PERSISTENCE_OK, file->readBytes(bytes.data(), 0, (int)size));
    file->close();
    delete file;

    // Action
    EnvironmentPersistence::importEnvironment(java::File(path.c_str()), &fromFile);
    java::ByteArrayInputStream input(bytes.data(), (int)size);
    java::BufferedInputStream buffered(&input);
    FilePersistenceElement sequential(&buffered);
    EXPECT_FALSE(sequential.isSeekable());
    Reader3ds reader;
    bool read = reader.importEnvironment(&sequential, GEOMETRY_FOLDER.c_str(), "f17.3ds", &fromStream);

    // Assert
    ASSERT_TRUE(read);
    EXPECT_EQ(toVector(meshOf(fromFile, 0)->getVertexPositions()),
              toVector(meshOf(fromStream, 0)->getVertexPositions()));
    EXPECT_EQ(76, meshOf(fromStream, 0)->getNumTriangles());
}

TEST(Reader3dsTest, given_sampleFile_when_readingMonitored_then_labelsEachElementAndNamesTheBodies)
{
    // 1. Arrange
    EventList list;
    SimpleScene scene;
    FilePersistenceElement* file =
        FilePersistenceElement::open((GEOMETRY_FOLDER + "/cow.3ds").c_str(), FilePersistenceElement::OPEN_READ);
    ASSERT_NE(nullptr, file);

    // Action
    bool read;
    {
        MonitoredPersistenceElement source(file, &list);
        read = Reader3ds().read(&source, "cow.3ds", Reader3ds::TextureImages(), &scene);
        source.close();
    }
    delete file;

    // Assert
    EXPECT_TRUE(read);
    std::map<std::string, int> labels;
    bool skipped = false;
    for ( const PersistenceEvent& e : list.events ) {
        if ( e.operation == PERSISTENCE_OP_LABEL_START ) {
            labels[e.labelName.c_str()]++;
        }
        skipped = skipped || e.operation == PERSISTENCE_OP_SKIP;
        EXPECT_FALSE(e.hasError);
    }
    std::vector<std::string> names;
    for ( long i = 0; i < scene.getSimpleBodies().size(); i++ ) {
        names.push_back(scene.getSimpleBodies().get(i)->getName().c_str());
    }
    EXPECT_EQ(std::vector<std::string>({"objhide", "objutter", "objhoofs", "objface", "objhorns", "objtail"}),
              names);
    EXPECT_EQ(1, labels["scene"]);
    EXPECT_EQ(1, labels["editor"]);
    EXPECT_EQ(7, labels["material"]);
    EXPECT_EQ(6, labels["object"]);
    EXPECT_EQ(6, labels["triangleMesh"]);
    EXPECT_EQ(6, labels["vertices"]);
    EXPECT_EQ(3100, labels["vertex"]);
    EXPECT_EQ(6, labels["faces"]);
    EXPECT_EQ(5804, labels["face"]);
    EXPECT_EQ(7, labels["materialMapping"]);
    EXPECT_EQ(0u, labels.count("texCoords"));
    EXPECT_TRUE(skipped);
    ASSERT_FALSE(list.events.empty());
    const PersistenceEvent& last = list.events.back();
    EXPECT_EQ(PERSISTENCE_OP_CLOSE, last.operation);
    EXPECT_EQ(121492, last.offset);
}

TEST(Reader3dsTest, given_smallFile_when_readingMonitored_then_labelsNestEachChunk)
{
    // 1. Arrange
    Bytes file = main3ds({mesh({chunk(0x2100, {word(1)}),
                                objectBlock("a", {vertices(1), triangles({0, 0, 0}, {mapping("red", {0})})})})});
    EventList list;
    FilePersistenceElement* bytes = FilePersistenceElement::ofBytes(file.data(), (int)file.size());
    SimpleScene scene;

    // Action
    {
        MonitoredPersistenceElement source(bytes, &list);
        Reader3ds().read(&source, "small.3ds", Reader3ds::TextureImages(), &scene);
    }
    delete bytes;

    // Assert
    std::vector<std::string> labels;
    std::map<int, int> depths;
    for ( const PersistenceEvent& e : list.events ) {
        if ( e.operation != PERSISTENCE_OP_LABEL_START ) {
            continue;
        }
        int depth = e.parentLabelId < 0 ? 0 : depths[e.parentLabelId] + 1;
        depths[e.labelId] = depth;
        std::string type = e.labelType.c_str();
        labels.push_back(std::string(2 * depth, ' ') + e.labelName.c_str() + ":" +
                         type.substr(type.rfind('.') + 1) + "@" + std::to_string(e.offset));
    }
    EXPECT_EQ(std::vector<std::string>({
                  "chunk:_Reader3dsChunk@0",
                  "  header:_Reader3dsChunk@0",
                  "  scene:SimpleScene@6",
                  "    chunk:_Reader3dsChunk@6",
                  "      header:_Reader3dsChunk@6",
                  "      editor:SimpleScene@12",
                  "        chunk:_Reader3dsChunk@12",
                  "          header:_Reader3dsChunk@12",
                  "        chunk:_Reader3dsChunk@20",
                  "          header:_Reader3dsChunk@20",
                  "          object:SimpleBody@26",
                  "            chunk:_Reader3dsChunk@28",
                  "              header:_Reader3dsChunk@28",
                  "              triangleMesh:TriangleMesh@34",
                  "                chunk:_Reader3dsChunk@34",
                  "                  header:_Reader3dsChunk@34",
                  "                  vertices:Vector3Dd[]@40",
                  "                    vertex:Vector3Dd@42",
                  "                chunk:_Reader3dsChunk@54",
                  "                  header:_Reader3dsChunk@54",
                  "                  faces:int[][]@60",
                  "                    face:int[]@62",
                  "                    chunk:_Reader3dsChunk@70",
                  "                      header:_Reader3dsChunk@70",
                  "                      materialMapping:_Reader3dsMaterialMapping@76"}),
              labels);
    ASSERT_EQ(1, scene.getSimpleBodies().size());
    EXPECT_STREQ("a", scene.getSimpleBodies().get(0)->getName().c_str());
}
