#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include <unistd.h>

#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"
#include "vsdk/toolkit/io/geometry/Md2Persistence.h"
#include "vsdk/toolkit/media/Image.h"

/*
C++ counterpart of Java's `Md2PersistenceTest`. C++ port notes: a read that
fails answers false and gives its problem in `getReadProblem` (Java throws
an `IOException`), and the test deletes the skins, which `Md2Mesh` does not
own.
*/
namespace {

const std::string MD2_FOLDER = VITRAL_REPOSITORY_ROOT "/etc/md2/";

/// Little endian writer of the bytes of a model (Java: `ByteBuffer`)
class ModelBytes {
  public:
    std::vector<unsigned char> data;

    ModelBytes& putInt(int value)
    {
        unsigned int bits = (unsigned int)value;
        for ( int i = 0; i < 4; i++ ) {
            data.push_back((unsigned char)((bits >> (8 * i)) & 0xff));
        }
        return *this;
    }

    ModelBytes& putShort(int value)
    {
        data.push_back((unsigned char)(value & 0xff));
        data.push_back((unsigned char)((value >> 8) & 0xff));
        return *this;
    }

    ModelBytes& putFloat(float value)
    {
        unsigned int bits;
        std::memcpy(&bits, &value, 4);
        return putInt((int)bits);
    }

    ModelBytes& putFloat(size_t offset, float value)
    {
        unsigned int bits;
        std::memcpy(&bits, &value, 4);
        for ( int i = 0; i < 4; i++ ) {
            data[offset + i] = (unsigned char)((bits >> (8 * i)) & 0xff);
        }
        return *this;
    }

    /// The text, padded with zeros to the size
    ModelBytes& putPadded(const char* text, int size)
    {
        int length = (int)std::strlen(text);
        for ( int i = 0; i < size; i++ ) {
            data.push_back(i < length ? (unsigned char)text[i] : 0);
        }
        return *this;
    }

    ModelBytes& put(std::initializer_list<int> bytes)
    {
        for ( int b : bytes ) {
            data.push_back((unsigned char)b);
        }
        return *this;
    }
};

/**
A model of one skin of 32x32, two texture coordinates, one triangle, one
frame of two vertices, a triangle strip and a fan.
*/
std::vector<unsigned char> smallModel(int numSkins)
{
    ModelBytes data;
    int skins = 68;
    int texCoords = skins + 64 * numSkins;
    int triangles = texCoords + 8;
    int frames = triangles + 12;
    int commands = frames + 48;

    data.putInt(844121161).putInt(8).putInt(32).putInt(32).putInt(48)
        .putInt(numSkins).putInt(2).putInt(2).putInt(1).putInt(9)
        .putInt(1).putInt(skins).putInt(texCoords).putInt(triangles)
        .putInt(frames).putInt(commands).putInt(256);
    for ( int i = 0; i < numSkins; i++ ) {
        data.putPadded("models/skin.pcx", 64);
    }
    data.putShort(-8).putShort(16).putShort(32).putShort(64);
    data.putShort(0).putShort(1).putShort(65535).putShort(1).putShort(0).putShort(1);
    data.putFloat(1).putFloat(2).putFloat(0.5f)
        .putFloat(10).putFloat(0).putFloat(-1)
        .putPadded("stand01", 16)
        .put({1, 2, 255, 7, 0, 0, 0, 161});
    data.putInt(2).putFloat(0.25f).putFloat(0.5f).putInt(0)
        .putFloat(0.75f).putFloat(1).putInt(1);
    data.putInt(-1).putFloat(0).putFloat(0).putInt(1);
    data.putInt(0);
    return data.data;
}

const int HEADER_SIZE = 68;
const int FRAME_SIZE = 12 + 12 + 16 + 3 * 4;

/**
An MD2 file of three vertices and one frame, without skins, texture
coordinates or triangles, whose OpenGL commands are a fan, then a strip,
then the count of zero that ends them.
*/
std::vector<unsigned char> fanThenStripModel()
{
    int glCommandsSize = 4 + 3 * 12 + 4 + 3 * 12 + 4;
    int size = HEADER_SIZE + FRAME_SIZE + glCommandsSize;
    ModelBytes data;
    int header[] = {
        844121161,
        8,
        64,
        64,
        FRAME_SIZE,
        0,
        3,
        0,
        0,
        glCommandsSize / 4,
        1,
        HEADER_SIZE,
        HEADER_SIZE,
        HEADER_SIZE,
        HEADER_SIZE,
        HEADER_SIZE + FRAME_SIZE,
        size
    };
    for ( int value : header ) {
        data.putInt(value);
    }
    data.data.resize(HEADER_SIZE + FRAME_SIZE, 0);
    for ( int k = 0; k < 3; k++ ) {
        data.putFloat(HEADER_SIZE + 4 * k, 1);
    }
    for ( int count : {-3, 3, 0} ) {
        data.putInt(count);
        for ( int i = 0; i < (count < 0 ? -count : count); i++ ) {
            data.putFloat(0).putFloat(0).putInt(i);
        }
    }
    return data.data;
}

std::string temporaryPath(const char* name)
{
    return testing::TempDir() + name + std::to_string((long)getpid()) + ".md2";
}

void writeFile(const std::string& path, const std::vector<unsigned char>& model)
{
    FILE* out = std::fopen(path.c_str(), "wb");
    ASSERT_NE(nullptr, out);
    std::fwrite(model.data(), 1, model.size(), out);
    std::fclose(out);
}

void deleteSkins(Md2Mesh& mesh)
{
    for ( long i = 0; i < mesh.skins.size(); i++ ) {
        delete mesh.skins.get(i);
    }
    mesh.skins.clear();
}

/// @return whether it was read, with the problem of the reader when it was not
bool read(const std::vector<unsigned char>& model, const char* texture, Md2Mesh& mesh,
          std::string* problem = nullptr)
{
    std::string path = temporaryPath("md2_");
    Md2Persistence reader;

    writeFile(path, model);
    bool read = reader.read(path.c_str(), texture, &mesh);
    std::remove(path.c_str());
    if ( problem != nullptr ) {
        *problem = reader.getReadProblem().c_str();
    }
    return read;
}

class EventList : public PersistenceEventSink {
  public:
    std::vector<PersistenceEvent> events;

    virtual void accept(const PersistenceEvent& event) { events.push_back(event); }
};

int verticesOf(const java::ArrayList< java::ArrayList<int> >& commands)
{
    int count = 0;
    for ( long i = 0; i < commands.size(); i++ ) {
        count += (int)commands.get(i).size();
    }
    return count;
}

template <class T>
std::vector<T> toVector(const java::ArrayList<T>& list)
{
    std::vector<T> values;
    for ( long i = 0; i < list.size(); i++ ) {
        values.push_back(list.get(i));
    }
    return values;
}

}

TEST(Md2PersistenceTest, given_sampleModel_when_reading_then_hasItsFramesAndCommands)
{
    // 1. Arrange
    Md2Mesh mesh;

    // Action
    bool read = Md2Persistence().read((MD2_FOLDER + "samourai.md2").c_str(),
                                      (MD2_FOLDER + "samourai.jpg").c_str(), &mesh, 2.0);

    // Assert
    EXPECT_TRUE(read);
    EXPECT_EQ(365, mesh.numVertices);
    EXPECT_EQ(2 * 307, mesh.texCoords.size());
    EXPECT_EQ(2 * 634, mesh.triangles.size());
    EXPECT_EQ(198, mesh.frameVertices.size());
    EXPECT_EQ(198, mesh.frameNames.size());
    EXPECT_EQ(32, mesh.glCmdVertIndexStrip.size());
    EXPECT_EQ(208, mesh.glCmdTexCoordsFan.size());
    ASSERT_EQ(1, mesh.skins.size());
    EXPECT_NE(nullptr, mesh.skins.get(0));
    deleteSkins(mesh);
}

TEST(Md2PersistenceTest, given_sampleModel_when_readingMonitored_then_reportsEachFieldOnce)
{
    // 1. Arrange
    EventList list;
    Md2Mesh mesh;
    FilePersistenceElement* file =
        FilePersistenceElement::open((MD2_FOLDER + "samourai.md2").c_str(), FilePersistenceElement::OPEN_READ);
    ASSERT_NE(nullptr, file);

    // Action
    {
        MonitoredPersistenceElement source(file, &list);
        EXPECT_TRUE(Md2Persistence().read(&source, nullptr, &mesh));
        source.close();
    }
    delete file;

    // Assert
    std::map<std::string, int> reads;
    std::map<std::string, int> labels;
    int seeks = 0;
    for ( const PersistenceEvent& e : list.events ) {
        if ( e.operation == PERSISTENCE_OP_READ ) {
            reads[PersistenceEvent::dataTypeName(e.dataType)]++;
        }
        else if ( e.operation == PERSISTENCE_OP_LABEL_START ) {
            labels[e.labelName.c_str()]++;
        }
        else if ( e.operation == PERSISTENCE_OP_SEEK ) {
            seeks++;
        }
        EXPECT_FALSE(e.hasError || e.operation == PERSISTENCE_OP_SKIP);
    }
    int commands = (int)(mesh.glCmdVertIndexStrip.size() + mesh.glCmdVertIndexFan.size());
    int commandVertices = verticesOf(mesh.glCmdVertIndexStrip) + verticesOf(mesh.glCmdVertIndexFan);
    EXPECT_EQ(3583, commands + 3 * commandVertices + 1);
    EXPECT_EQ((std::map<std::string, int>({{"INT32", 17 + commands + 1 + commandVertices},
                                           {"INT16", 2 * 307},
                                           {"UINT16", 2 * 634 * 3},
                                           {"FLOAT32", 198 * 6 + 2 * commandVertices},
                                           {"FIXED_ASCII_STRING", 198},
                                           {"UINT8", 198 * 365 * 4}})),
              reads);
    EXPECT_EQ((std::map<std::string, int>({{"header", 1}, {"skinNames", 1},
                                           {"texCoords", 1}, {"texCoord", 307},
                                           {"triangles", 1}, {"triangle", 634},
                                           {"vertexIndices", 634},
                                           {"texCoordIndices", 634},
                                           {"frames", 1}, {"frame", 198},
                                           {"scale", 198}, {"translate", 198},
                                           {"name", 198}, {"vertices", 198},
                                           {"vertex", 198 * 365}, {"glCommands", 1},
                                           {"glCommand", commands + 1}})),
              labels);
    EXPECT_EQ(6, seeks);
    ASSERT_FALSE(list.events.empty());
    const PersistenceEvent& last = list.events.back();
    EXPECT_EQ(PERSISTENCE_OP_CLOSE, last.operation);
    EXPECT_EQ(320236, last.offset);
}

TEST(Md2PersistenceTest, given_smallModel_when_readingMonitored_then_labelsNestEachPart)
{
    // 1. Arrange
    std::vector<unsigned char> model = smallModel(1);
    EventList list;
    FilePersistenceElement* bytes = FilePersistenceElement::ofBytes(model.data(), (int)model.size());
    Md2Mesh mesh;

    // Action
    {
        MonitoredPersistenceElement source(bytes, &list);
        Md2Persistence().read(&source, nullptr, &mesh);
    }
    delete bytes;

    // Assert
    std::map<int, int> depths;
    std::vector<std::string> labels;
    for ( const PersistenceEvent& e : list.events ) {
        if ( e.operation == PERSISTENCE_OP_LABEL_START ) {
            int depth = e.parentLabelId < 0 ? 0 : depths[e.parentLabelId] + 1;
            depths[e.labelId] = depth;
            labels.push_back(std::string(2 * depth, ' ') + e.labelName.c_str() + ":" + e.labelType.c_str() + "@" +
                             std::to_string(e.offset));
        }
    }
    EXPECT_EQ(std::vector<std::string>({
                  "header:vsdk.toolkit.environment.geometry.surface.Md2Mesh@0",
                  "skinNames:java.lang.String[]@68",
                  "  skinName:java.lang.String@68",
                  "texCoords:vsdk.toolkit.common.linealAlgebra.Vector2Dd[]@132",
                  "  texCoord:vsdk.toolkit.common.linealAlgebra.Vector2Dd@132",
                  "  texCoord:vsdk.toolkit.common.linealAlgebra.Vector2Dd@136",
                  "triangles:int[][]@140",
                  "  triangle:int[][]@140",
                  "    vertexIndices:int[]@140",
                  "    texCoordIndices:int[]@146",
                  "frames:Md2Frame[]@152",
                  "  frame:Md2Frame@152",
                  "    scale:vsdk.toolkit.common.linealAlgebra.Vector3Dd@152",
                  "    translate:vsdk.toolkit.common.linealAlgebra.Vector3Dd@164",
                  "    name:java.lang.String@176",
                  "    vertices:vsdk.toolkit.common.linealAlgebra.Vector3Dd[]@192",
                  "      vertex:vsdk.toolkit.common.linealAlgebra.Vector3Dd@192",
                  "      vertex:vsdk.toolkit.common.linealAlgebra.Vector3Dd@196",
                  "glCommands:Md2GlCommand[]@200",
                  "  glCommand:Md2GlCommand@200",
                  "  glCommand:Md2GlCommand@228",
                  "  glCommand:Md2GlCommand@244"}),
              labels);
}

TEST(Md2PersistenceTest, given_smallModel_when_reading_then_decodesEachPart)
{
    // 1. Arrange
    std::vector<unsigned char> model = smallModel(1);
    Md2Mesh mesh;

    // Action
    bool wasRead = read(model, "", mesh);

    // Assert
    EXPECT_TRUE(wasRead);
    ASSERT_EQ(1, mesh.skinNames.size());
    EXPECT_STREQ("models/skin.pcx", mesh.skinNames.get(0).c_str());
    EXPECT_EQ(std::vector<float>({-0.25f, 0.5f, 1, 2}), toVector(mesh.texCoords));
    ASSERT_EQ(2, mesh.triangles.size());
    EXPECT_EQ(std::vector<int>({0, 1, 65535}), toVector(mesh.triangles.get(0)));
    EXPECT_EQ(std::vector<int>({1, 0, 1}), toVector(mesh.triangles.get(1)));
    ASSERT_EQ(1, mesh.frameNames.size());
    EXPECT_STREQ("stand01", mesh.frameNames.get(0).c_str());
    EXPECT_EQ(std::vector<float>({11, 4, 126.5f, 10, 0, -1}), toVector(mesh.frameVertices.get(0)));
    EXPECT_EQ(std::vector<short>({7, 161}), toVector(mesh.frameNormalIndices.get(0)));
    EXPECT_EQ(std::vector<float>({0.25f, 0.5f, 0.75f, 1}), toVector(mesh.glCmdTexCoordsStrip.get(0)));
    EXPECT_EQ(std::vector<int>({0, 1}), toVector(mesh.glCmdVertIndexStrip.get(0)));
    EXPECT_EQ(std::vector<int>({1}), toVector(mesh.glCmdVertIndexFan.get(0)));
    ASSERT_EQ(1, mesh.skins.size());
    EXPECT_EQ(nullptr, mesh.skins.get(0));
}

TEST(Md2PersistenceTest, given_modelWithoutSkins_when_readingAMissingTexture_then_usesATestPattern)
{
    // 1. Arrange
    std::vector<unsigned char> model = smallModel(0);
    Md2Mesh mesh;

    // Action
    bool wasRead = read(model, (MD2_FOLDER + "missing.dds").c_str(), mesh);

    // Assert
    EXPECT_TRUE(wasRead);
    EXPECT_TRUE(mesh.skinNames.isEmpty());
    ASSERT_EQ(1, mesh.skins.size());
    ASSERT_NE(nullptr, mesh.skins.get(0));
    EXPECT_EQ(64, mesh.skins.get(0)->getXSize());
    deleteSkins(mesh);
}

TEST(Md2PersistenceTest, given_otherFiles_when_reading_then_answersFalse)
{
    // 1. Arrange
    std::vector<unsigned char> otherIdent = smallModel(1);
    otherIdent[0] = 'X';
    std::vector<unsigned char> otherVersion = smallModel(1);
    otherVersion[4] = 7;
    std::string path = temporaryPath("md2_other_");
    const std::vector<unsigned char>* models[] = {&otherIdent, &otherVersion};

    for ( const std::vector<unsigned char>* model : models ) {
        writeFile(path, *model);
        Md2Persistence reader;
        Md2Mesh mesh;

        // Action
        bool read = reader.read(path.c_str(), "", &mesh, 2.0);
        std::remove(path.c_str());

        // Assert
        EXPECT_FALSE(read);
        EXPECT_TRUE(reader.getReadProblem().isEmpty());
    }
}

TEST(Md2PersistenceTest, given_truncatedOrMissingFile_when_reading_then_throws)
{
    // 1. Arrange
    std::vector<unsigned char> model = smallModel(1);
    std::vector<unsigned char> truncated(model.begin(), model.end() - 6);
    Md2Mesh mesh;
    Md2Mesh other;
    Md2Persistence reader;
    std::string problem;

    // Action
    bool truncatedRead = read(truncated, "", mesh, &problem);
    bool missingRead = reader.read((MD2_FOLDER + "missing.md2").c_str(), "", &other);

    // Assert
    // C++ port note: Java throws an IOException
    EXPECT_FALSE(truncatedRead);
    EXPECT_NE(std::string::npos, problem.find("ends before its data")) << problem;
    EXPECT_FALSE(missingRead);
    EXPECT_FALSE(reader.getReadProblem().isEmpty());
}

TEST(Md2PersistenceTest, given_aFanThenAStrip_when_read_then_theOrderOfTheCommandsIsKept)
{
    // 1. Arrange
    std::vector<unsigned char> model = fanThenStripModel();
    FilePersistenceElement* bytes = FilePersistenceElement::ofBytes(model.data(), (int)model.size());
    Md2Mesh mesh;

    // Action
    bool read = Md2Persistence().read(bytes, nullptr, &mesh);
    delete bytes;

    // Assert
    EXPECT_TRUE(read);
    EXPECT_EQ(std::vector<bool>({false, true}), toVector(mesh.glCmdIsStrip));
    EXPECT_EQ(1, mesh.glCmdVertIndexFan.size());
    EXPECT_EQ(1, mesh.glCmdVertIndexStrip.size());
    EXPECT_EQ(std::vector<int>({0, 1, 2}), toVector(mesh.glCmdVertIndexStrip.get(0)));
}
