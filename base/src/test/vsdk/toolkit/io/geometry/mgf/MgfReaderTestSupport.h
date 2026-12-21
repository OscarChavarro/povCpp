#ifndef __MGF_READER_TEST_SUPPORT__
#define __MGF_READER_TEST_SUPPORT__

#include <string>
#include <utility>
#include <vector>

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfMaterialConverter.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReaderConfiguration.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfSceneBuilder.h"

/**
A material as the reader defined it: the MGF material of its
MgfMaterialDefinition, and the lobes the default MgfMaterialConverter makes
of it
*/
class MgfMaterialRecord {
  public:
    std::string name;
    MgfMaterial mgf;
    bool hasEmission;
    bool hasReflection;
    bool hasTransmission;
    // Diffuse and non diffuse RGB of each lobe, and its exponent
    double emissionDiffuse[3];
    double reflectionDiffuse[3];
    double reflectionSpecular[3];
    double reflectionExponent;
    double transmissionDiffuse[3];
    double transmissionSpecular[3];
    double transmissionExponent;
    double refractionIndexReal;
    double refractionIndexImaginary;
    bool sided;

    MgfMaterialRecord();
};

/**
A face as the reader gave it: its vertex positions and normals (resolved from
the handles when the face was given), the mirroring flag, whether it has a
back face twin, and the material handle selected when it was given
*/
class MgfFaceRecord {
  public:
    std::vector<Vector3Dd> points;
    std::vector<Vector3Dd> normals;
    std::vector<bool> hasNormal;
    bool reversed;
    bool withBackFace;
    int material;

    MgfFaceRecord();
};

/**
What the reader gave a scene builder while reading one scene: every call is
recorded. Its answers are those of RenderPark's builder, where the reader
comes from: vertex and material handles in creation order, a surface kept
when it has faces, objects nested at most MAXIMUM_OBJECT_DEPTH deep, and an
object closed with geometry when it kept a surface or an object and the
enclosing level has held one surface already (RenderPark creates the list of
a level at its first surface end).
*/
class MgfSceneRecord final : public MgfSceneBuilder {
  private:
    static constexpr int MAXIMUM_OBJECT_DEPTH = 100;

    // One open level: the scene or an object
    class Level {
      public:
        bool hasList;
        int geometries;

        Level(): hasList(false), geometries(0) {}
    };

    MgfMaterialConverter converter;
    int selectedMaterial;
    int facesInSurface;
    Level currentLevel;
    std::vector<Level> openLevels;

    // Vertex of each handle given
    std::vector<Vector3Dd> handlePoints;
    std::vector<Vector3Dd> handleNormals;
    std::vector<bool> handleHasNormal;

  public:
    std::vector<MgfMaterialRecord> materials;
    std::vector<MgfFaceRecord> faces;
    int addedVertices;
    int keptSurfaces;
    // Object name given with each kept surface
    std::vector<std::string> keptSurfaceNames;
    int openedObjects;
    int closedObjects;

    MgfSceneRecord();

    int defineMaterial(const MgfMaterialDefinition *definition, MgfWarningReporter *warnings) override;
    void selectMaterial(int materialHandle) override;
    void beginSurface() override;
    bool endSurface(const java::String &objectName) override;
    bool beginObject() override;
    int endObject() override;
    void beginScene() override;
    void endScene() override;
    int addVertex(const Vector3Dd &point, const Vector3Dd *normal) override;
    void addBackVertex(int vertexHandle) override;
    void addFace(int numberOfVertices, const int *vertexHandles, bool reversed, bool withBackFace) override;

    /// Vertex positions of a face, in the order of its orientation
    std::vector<Vector3Dd> facePoints(const MgfFaceRecord &face) const;
    /// Unit normal of a face by the right hand rule over its oriented points
    Vector3Dd faceNormal(const MgfFaceRecord &face) const;
    double faceArea(const MgfFaceRecord &face) const;
    double totalArea() const;
};

/**
Reads MGF text, held in memory, with the reader's default configuration (or
the one given) into an MgfSceneRecord. The first file is read; the others are there for
its includes. Returns the record of the builder calls.
*/
class MgfReaderTestSupport {
  public:
    static MgfSceneRecord *read(const std::vector<std::pair<std::string, std::string> > &files);
    static MgfSceneRecord *read(const std::vector<std::pair<std::string, std::string> > &files, const MgfReaderConfiguration &configuration);
    static MgfSceneRecord *read(const std::string &text);
    static MgfSceneRecord *read(const std::string &text, const MgfReaderConfiguration &configuration);
    static double gray(const double rgb[3]);
};

#endif
