#include <string>

#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/Cie.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReader.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReaderTestSupport.h"

namespace {

void
copyColor(const ColorRgb &color, double *out) {
    out[0] = color.getR();
    out[1] = color.getG();
    out[2] = color.getB();
}

} // namespace

MgfMaterialRecord::MgfMaterialRecord():
    name(),
    mgf(),
    hasEmission(false),
    hasReflection(false),
    hasTransmission(false),
    emissionDiffuse(),
    reflectionDiffuse(),
    reflectionSpecular(),
    reflectionExponent(0.0),
    transmissionDiffuse(),
    transmissionSpecular(),
    transmissionExponent(0.0),
    refractionIndexReal(1.0),
    refractionIndexImaginary(0.0),
    sided(false)
{
}

MgfFaceRecord::MgfFaceRecord():
    points(),
    normals(),
    hasNormal(),
    reversed(false),
    withBackFace(false),
    material(-1)
{
}

MgfSceneRecord::MgfSceneRecord():
    converter(),
    selectedMaterial(-1),
    facesInSurface(0),
    currentLevel(),
    openLevels(),
    handlePoints(),
    handleNormals(),
    handleHasNormal(),
    materials(),
    faces(),
    addedVertices(0),
    keptSurfaces(0),
    openedObjects(0),
    closedObjects(0)
{
}

int
MgfSceneRecord::defineMaterial(const MgfMaterialDefinition *definition, MgfWarningReporter *warnings) {
    MgfMaterialRecord record;
    record.name = definition->getName().c_str();
    record.mgf = definition->getMaterial();
    const PhongMaterial *material = converter.convert(definition, nullptr);
    if ( material->getEmission() != nullptr ) {
        record.hasEmission = true;
        copyColor(material->getEmission()->getDiffuse(), record.emissionDiffuse);
    }
    if ( material->getReflection() != nullptr ) {
        record.hasReflection = true;
        copyColor(material->getReflection()->getDiffuse(), record.reflectionDiffuse);
        copyColor(material->getReflection()->getNonDiffuse(), record.reflectionSpecular);
        record.reflectionExponent = material->getReflection()->getExponent();
    }
    if ( material->getTransmission() != nullptr ) {
        record.hasTransmission = true;
        copyColor(material->getTransmission()->getDiffuse(), record.transmissionDiffuse);
        copyColor(material->getTransmission()->getNonDiffuse(), record.transmissionSpecular);
        record.transmissionExponent = material->getTransmission()->getExponent();
    }
    record.refractionIndexReal = material->getStoredRefractionIndexReal();
    record.refractionIndexImaginary = material->getStoredRefractionIndexImaginary();
    record.sided = definition->isSided();
    delete material;
    materials.push_back(record);
    return static_cast<int>(materials.size()) - 1;
}

void
MgfSceneRecord::selectMaterial(int materialHandle) {
    selectedMaterial = materialHandle;
}

void
MgfSceneRecord::beginSurface() {
    facesInSurface = 0;
}

bool
MgfSceneRecord::endSurface(const java::String &objectName) {
    currentLevel.hasList = true;
    const bool kept = facesInSurface > 0;
    facesInSurface = 0;
    if ( kept ) {
        currentLevel.geometries++;
        keptSurfaces++;
        keptSurfaceNames.push_back(std::string(objectName.c_str()));
    }
    return kept;
}

bool
MgfSceneRecord::beginObject() {
    openedObjects++;
    if ( static_cast<int>(openLevels.size()) >= MAXIMUM_OBJECT_DEPTH ) {
        return false;
    }
    openLevels.push_back(currentLevel);
    currentLevel = Level();
    return true;
}

int
MgfSceneRecord::endObject() {
    closedObjects++;
    const bool withGeometry = currentLevel.hasList && currentLevel.geometries > 0;
    if ( openLevels.empty() ) {
        currentLevel = Level();
        return OBJECT_STACK_UNDERFLOW;
    }
    currentLevel = openLevels.back();
    openLevels.pop_back();
    if ( withGeometry && currentLevel.hasList ) {
        currentLevel.geometries++;
        return OBJECT_CLOSED_WITH_GEOMETRY;
    }
    return OBJECT_CLOSED_EMPTY;
}

void
MgfSceneRecord::beginScene() {
    currentLevel = Level();
    currentLevel.hasList = true;
    openLevels.clear();
}

void
MgfSceneRecord::endScene() {
}

int
MgfSceneRecord::addVertex(const Vector3Dd &point, const Vector3Dd *normal) {
    addedVertices++;
    handlePoints.push_back(point);
    handleNormals.push_back(normal != nullptr ? *normal : Vector3Dd(0.0, 0.0, 0.0));
    handleHasNormal.push_back(normal != nullptr);
    return static_cast<int>(handlePoints.size()) - 1;
}

void
MgfSceneRecord::addBackVertex(int /*vertexHandle*/) {
}

void
MgfSceneRecord::addFace(int numberOfVertices, const int *vertexHandles, bool reversed, bool withBackFace) {
    MgfFaceRecord face;
    for ( int i = 0; i < numberOfVertices; i++ ) {
        face.points.push_back(handlePoints[vertexHandles[i]]);
        face.normals.push_back(handleNormals[vertexHandles[i]]);
        face.hasNormal.push_back(handleHasNormal[vertexHandles[i]]);
    }
    face.reversed = reversed;
    face.withBackFace = withBackFace;
    face.material = selectedMaterial;
    faces.push_back(face);
    facesInSurface++;
}

std::vector<Vector3Dd>
MgfSceneRecord::facePoints(const MgfFaceRecord &face) const {
    // A mirrored face is built with its orientation reversed
    std::vector<Vector3Dd> out(face.points);
    if ( face.reversed ) {
        std::vector<Vector3Dd> reversedPoints(out.rbegin(), out.rend());
        return reversedPoints;
    }
    return out;
}

Vector3Dd
MgfSceneRecord::faceNormal(const MgfFaceRecord &face) const {
    const std::vector<Vector3Dd> p = facePoints(face);
    Vector3Dd sum(0.0, 0.0, 0.0);
    for ( size_t i = 1; i + 1 < p.size(); i++ ) {
        sum = sum.add(p[i].subtract(p[0]).crossProduct(p[i + 1].subtract(p[0])));
    }
    return sum.multiply(1.0 / sum.length());
}

double
MgfSceneRecord::faceArea(const MgfFaceRecord &face) const {
    const std::vector<Vector3Dd> p = facePoints(face);
    Vector3Dd sum(0.0, 0.0, 0.0);
    for ( size_t i = 1; i + 1 < p.size(); i++ ) {
        sum = sum.add(p[i].subtract(p[0]).crossProduct(p[i + 1].subtract(p[0])));
    }
    return 0.5 * sum.length();
}

double
MgfSceneRecord::totalArea() const {
    double area = 0.0;
    for ( size_t i = 0; i < faces.size(); i++ ) {
        area += faceArea(faces[i]);
    }
    return area;
}

namespace {

/**
The files of a test, in memory: an "i" entity of one of them reads another
*/
class MemoryIncludeResolver final : public MgfIncludeResolver {
  private:
    const std::vector<std::pair<std::string, std::string> > &files;

  public:
    explicit MemoryIncludeResolver(const std::vector<std::pair<std::string, std::string> > &inFiles):
        files(inFiles)
    {
    }

    PersistenceElement *open(const java::String &name) override {
        for ( size_t i = 0; i < files.size(); i++ ) {
            if ( name.equals(java::String(files[i].first.c_str())) ) {
                const std::string &text = files[i].second;
                return FilePersistenceElement::ofBytes(reinterpret_cast<const unsigned char *>(text.data()), static_cast<int>(text.size()));
            }
        }
        return nullptr;
    }
};

} // namespace

MgfSceneRecord *
MgfReaderTestSupport::read(const std::vector<std::pair<std::string, std::string> > &files) {
    // The reader's defaults: 4 quarter circle divisions, two-sided surfaces allowed
    return read(files, MgfReaderConfiguration());
}

MgfSceneRecord *
MgfReaderTestSupport::read(const std::vector<std::pair<std::string, std::string> > &files, const MgfReaderConfiguration &configuration) {
    MemoryIncludeResolver resolver(files);
    PersistenceElement *scene = resolver.open(java::String(files[0].first.c_str()));
    MgfSceneRecord *record = new MgfSceneRecord();
    MgfReader::read(scene, java::String(files[0].first.c_str()), &resolver, configuration, record);
    delete scene;
    return record;
}

MgfSceneRecord *
MgfReaderTestSupport::read(const std::string &text) {
    return read(text, MgfReaderConfiguration());
}

MgfSceneRecord *
MgfReaderTestSupport::read(const std::string &text, const MgfReaderConfiguration &configuration) {
    std::vector<std::pair<std::string, std::string> > files;
    files.push_back(std::make_pair(std::string("scene.mgf"), text));
    return read(files, configuration);
}

double
MgfReaderTestSupport::gray(const double rgb[3]) {
    // Luminance weights of the reader's RGB space, as photometric
    // reflectances are measured
    const Cie colorSpace;
    return colorSpace.spectrumGray(rgb[0], rgb[1], rgb[2]);
}
