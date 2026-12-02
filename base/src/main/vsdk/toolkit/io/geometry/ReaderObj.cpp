#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/Image.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/io/geometry/ReaderObj.h"
struct ReaderObjVertex {
    int vertexPositionIndex;
    int vertexNormalIndex;
    int vertexTextureCoordinateIndex;

    ReaderObjVertex() : vertexPositionIndex(-1), vertexNormalIndex(-1), vertexTextureCoordinateIndex(-1) {}
    ReaderObjVertex(const ReaderObjVertex& o) = default;

    bool operator<(const ReaderObjVertex& o) const
    {
        if (vertexPositionIndex != o.vertexPositionIndex) return vertexPositionIndex < o.vertexPositionIndex;
        if (vertexNormalIndex != o.vertexNormalIndex) return vertexNormalIndex < o.vertexNormalIndex;
        return vertexTextureCoordinateIndex < o.vertexTextureCoordinateIndex;
    }

    bool operator==(const ReaderObjVertex& o) const
    {
        return vertexPositionIndex == o.vertexPositionIndex &&
               vertexNormalIndex == o.vertexNormalIndex &&
               vertexTextureCoordinateIndex == o.vertexTextureCoordinateIndex;
    }
};

static java::String dirnameOf(const java::String& path)
{
    int p = path.lastIndexOf('/');
    if (path.lastIndexOf('\\') > p) p = path.lastIndexOf('\\');
    if (p == -1) return java::String(".");
    return path.substring(0, p);
}

static java::String joinPath(const java::String& a, const java::String& b)
{
    if (a.isEmpty() || a.equals(".")) return b;
    return a + "/" + b;
}

static int readIndexInteger(const java::String& token)
{
    return std::atoi(token.c_str());
}

static int resolveObjIndex(int rawIndex, int count)
{
    if (rawIndex > 0) {
        return rawIndex - 1;
    }
    if (rawIndex < 0) {
        return count + rawIndex;
    }
    return -1;
}

static ReaderObjVertex readFaceVertex(const java::String& text)
{
    ReaderObjVertex r;
    java::ArrayList<java::String> parts;
    // Split by '/', preserving empty tokens
    int prev = 0;
    for (int i = 0; i <= (int)text.length(); i++) {
        if (i == (int)text.length() || text.charAt(i) == '/') {
            parts.add(text.substring(prev, prev + (i - prev)));
            prev = i + 1;
        }
    }

    if (parts.size() >= 1 && !parts.get(0).isEmpty()) r.vertexPositionIndex = readIndexInteger(parts.get(0));
    if (parts.size() >= 2 && !parts.get(1).isEmpty()) r.vertexTextureCoordinateIndex = readIndexInteger(parts.get(1));
    if (parts.size() >= 3 && !parts.get(2).isEmpty()) r.vertexNormalIndex = readIndexInteger(parts.get(2));
    if (parts.size() == 2 && text.length() > 0 && text.charAt(text.length() - 1) != '/') {
        r.vertexNormalIndex = r.vertexTextureCoordinateIndex;
        r.vertexTextureCoordinateIndex = -1;
    }
    return r;
}

static java::ArrayList< java::ArrayList<ReaderObjVertex> > readPolygonAsTriangleFan(const java::String& line)
{
    java::ArrayList< java::ArrayList<ReaderObjVertex> > ret;

    // Skip the 'f' tag and get the rest of the line
    const char* lineStr = line.c_str();
    int offset = 0;
    while (offset < (int)line.length() && !std::isspace((unsigned char)lineStr[offset])) offset++;
    while (offset < (int)line.length() && std::isspace((unsigned char)lineStr[offset])) offset++;

    java::ArrayList<ReaderObjVertex> poly;
    // Parse remaining tokens (space-separated vertex specs)
    while (offset < (int)line.length()) {
        // Skip leading spaces
        while (offset < (int)line.length() && std::isspace((unsigned char)lineStr[offset])) offset++;
        if (offset >= (int)line.length()) break;

        // Find end of token
        int tokenStart = offset;
        while (offset < (int)line.length() && !std::isspace((unsigned char)lineStr[offset])) offset++;

        // Add vertex
        java::String token = line.substring(tokenStart, tokenStart + (offset - tokenStart));
        poly.add(readFaceVertex(token));
    }

    if (poly.size() < 3) return ret;

    for (size_t i = 2; i < static_cast<size_t>(poly.size()); i++) {
        java::ArrayList<ReaderObjVertex> tri;
        tri.add(poly.get(0));
        tri.add(poly.get((long int)i - 1));
        tri.add(poly.get((long int)i));
        ret.add(tri);
    }
    return ret;
}

static Vector3Dd readVertex(const java::String& line)
{
    double x = 0, y = 0, z = 0;
    sscanf(line.c_str(), "%*s %lf %lf %lf", &x, &y, &z);
    return Vector3Dd(x, y, z);
}

static Vector3Dd readVertexTexture(const java::String& line)
{
    double x = 0, y = 0, z = 0;
    int readCount = sscanf(line.c_str(), "%*s %lf %lf %lf", &x, &y, &z);
    if (readCount < 2) {
        sscanf(line.c_str(), "%*s %lf %lf", &x, &y);
        z = 0;
    }
    return Vector3Dd(x, y, z);
}

static SimpleMaterial defaultMaterial()
{
    SimpleMaterial m;
    m = m.withAmbient(ColorRgb(0.2, 0.2, 0.2));
    m = m.withDiffuse(ColorRgb(0.5, 0.9, 0.5));
    m = m.withSpecular(ColorRgb(1, 1, 1));
    m = m.withDoubleSided(false);
    return m;
}

static void readMaterials(
    const java::String& mtllibLine,
    const java::String& objFile,
    java::ArrayList<java::String>& materialNames,
    java::ArrayList<SimpleMaterial>& materialValues)
{
    materialNames.clear();
    materialValues.clear();
    char tagStr[256] = {0}, mtlFileStr[256] = {0};
    sscanf(mtllibLine.c_str(), "%255s %255s", tagStr, mtlFileStr);
    java::String mtlFile(mtlFileStr);
    if (mtlFile.isEmpty()) return;

    java::String mtlPath = joinPath(dirnameOf(objFile), mtlFile);
    FILE* in = fopen(mtlPath.c_str(), "r");
    if (!in) return;

    SimpleMaterial active;
    active = active.withDoubleSided(false).withName("default");
    bool hasRealMaterial = false;

    char line[1024];
    while (fgets(line, sizeof(line), in)) {
        char cmdStr[256] = {0};
        sscanf(line, "%255s", cmdStr);
        java::String cmd(cmdStr);
        if (cmd.equals("Ns")) {
            double v;
            if (sscanf(line, "%*s %lf", &v) == 1) active = active.withPhongExponent(v);
        }
        else if (cmd.equals("d")) {
            double v;
            if (sscanf(line, "%*s %lf", &v) == 1) active = active.withOpacity(v);
        }
        else if (cmd.equals("Tr")) {
            double tr;
            if (sscanf(line, "%*s %lf", &tr) == 1) active = active.withOpacity(1.0 - tr);
        }
        else if (cmd.equals("Kd")) {
            double r, g, b;
            if (sscanf(line, "%*s %lf %lf %lf", &r, &g, &b) == 3) active = active.withDiffuse(ColorRgb(r, g, b));
        }
        else if (cmd.equals("Ka")) {
            double r, g, b;
            if (sscanf(line, "%*s %lf %lf %lf", &r, &g, &b) == 3) active = active.withAmbient(ColorRgb(r, g, b));
        }
        else if (cmd.equals("Ks")) {
            double r, g, b;
            if (sscanf(line, "%*s %lf %lf %lf", &r, &g, &b) == 3) active = active.withSpecular(ColorRgb(r, g, b));
        }
        else if (cmd.equals("Ke")) {
            double r, g, b;
            if (sscanf(line, "%*s %lf %lf %lf", &r, &g, &b) == 3) active = active.withEmission(ColorRgb(r, g, b));
        }
        else if (cmd.equals("Kt") || cmd.equals("Tf")) {
            double r, g, b;
            if (sscanf(line, "%*s %lf %lf %lf", &r, &g, &b) == 3) active = active.withTransmittance(ColorRgb(r, g, b));
        }
        else if (cmd.equals("Ni")) {
            double ior;
            if (sscanf(line, "%*s %lf", &ior) == 1) active = active.withIndexOfRefraction(ior);
        }
        else if (cmd.equals("illum")) {
            // Ignored by Vitral material model.
        }
        else if (cmd.equals("newmtl")) {
            char nameStr[256] = {0};
            sscanf(line, "%*s %255s", nameStr);
            java::String name(nameStr);
            if (hasRealMaterial) {
                materialNames.add(active.getName());
                materialValues.add(active);
            }
            active = SimpleMaterial().withDoubleSided(false).withName(name);
            hasRealMaterial = true;
        }
    }
    fclose(in);
    if (hasRealMaterial) {
        materialNames.add(active.getName());
        materialValues.add(active);
    }
}

static void addMeshToGroup(
    java::ArrayList<TriangleMesh>& meshGroup,
    const java::String& nextGeometricObjectName,
    const java::ArrayList<Vector3Dd>& vertexPositionsArray,
    const java::ArrayList<Vector3Dd>& vertexNormalsArray,
    const java::ArrayList<Vector3Dd>& vertexTextureCoordinatesArray,
    java::ArrayList< java::ArrayList<ReaderObjVertex> >& triangleDatasetsArray,
    const java::ArrayList<Image*>& nextTexturesArray,
    java::ArrayList< java::ArrayList< java::ArrayList<int> > >& textureSpanTriangleRangeTable,
    java::ArrayList<SimpleMaterial*>& nextMaterialsArray,
    java::ArrayList< java::ArrayList<int> >& materialTriangleRangeTable)
{
    TriangleMesh mesh;

    if (nextMaterialsArray.size() == 0) {
        SimpleMaterial defaultMat;
        defaultMat = defaultMat.withName("default obj material").withDoubleSided(false);
        nextMaterialsArray.add(new SimpleMaterial(defaultMat));
    }

    java::ArrayList<ReaderObjVertex> finalVertexes;

    for (size_t i = 0; i < static_cast<size_t>(triangleDatasetsArray.size()); i++) {
        for (int k = 0; k < 3; k++) {
            ReaderObjVertex p = triangleDatasetsArray.get(i).get(k);
            int vertexIdx = -1;
            for (long int vi = 0; vi < finalVertexes.size(); vi++) {
                if (finalVertexes.get(vi) == p) {
                    vertexIdx = (int)vi;
                    break;
                }
            }
            if (vertexIdx < 0) {
                vertexIdx = (int)finalVertexes.size();
                finalVertexes.add(p);
            }
            triangleDatasetsArray.get(i).get(k).vertexPositionIndex = vertexIdx;
        }
    }

    java::ArrayList<Vertex> newVertexArray;
    newVertexArray.ensureCapacity((long int)finalVertexes.size());
    const double pi = std::acos(-1.0);
    Matrix4x4d R;
    R = R.axisRotation(90.0 * pi / 180.0, Vector3Dd(1, 0, 0));

    for (size_t i = 0; i < static_cast<size_t>(finalVertexes.size()); i++) {
        int srcPos = resolveObjIndex(
            finalVertexes.get(i).vertexPositionIndex, (int)vertexPositionsArray.size());
        if (srcPos < 0 || srcPos >= (int)vertexPositionsArray.size()) srcPos = 0;
        Vertex vtx(R.multiply(vertexPositionsArray.get((long int)srcPos)));

        int ti = resolveObjIndex(finalVertexes.get(i).vertexTextureCoordinateIndex,
            (int)vertexTextureCoordinatesArray.size());
        if (ti >= 0 && ti < (int)vertexTextureCoordinatesArray.size()) {
            vtx.u = vertexTextureCoordinatesArray.get((long int)ti).x();
            vtx.v = vertexTextureCoordinatesArray.get((long int)ti).y();
        }

        int ni =
            resolveObjIndex(finalVertexes.get(i).vertexNormalIndex, (int)vertexNormalsArray.size());
        if (ni >= 0 && ni < (int)vertexNormalsArray.size()) {
            vtx.normal = R.multiply(vertexNormalsArray.get((long int)ni));
        }
        else {
            vtx.normal = Vector3Dd(0, 0, 0);
        }
        newVertexArray.add(vtx);
    }

    java::ArrayList<Triangle> newTriangleArray;
    newTriangleArray.ensureCapacity((long int)triangleDatasetsArray.size());
    for (size_t i = 0; i < static_cast<size_t>(triangleDatasetsArray.size()); i++) newTriangleArray.add(Triangle());
    for (size_t i = 0; i < static_cast<size_t>(triangleDatasetsArray.size()); i++) {
        newTriangleArray.get((long int)i).setPoint0(triangleDatasetsArray.get(i).get(0).vertexPositionIndex);
        newTriangleArray.get((long int)i).setPoint1(triangleDatasetsArray.get(i).get(1).vertexPositionIndex);
        newTriangleArray.get((long int)i).setPoint2(triangleDatasetsArray.get(i).get(2).vertexPositionIndex);
    }

    mesh.setVertexes(newVertexArray, true, false, false, true);
    mesh.setTriangles(newTriangleArray);

    mesh.setMaterials(nextMaterialsArray);

    java::ArrayList<int> auxMaterialRange;
    auxMaterialRange.add((int)triangleDatasetsArray.size());
    auxMaterialRange.add((int)nextMaterialsArray.size() - 1);
    materialTriangleRangeTable.add(auxMaterialRange);

    java::ArrayList< java::ArrayList<int> > materialRanges;
    for (size_t i = 0; i < static_cast<size_t>(materialTriangleRangeTable.size()); i++) {
        java::ArrayList<int> row;
        row.add(0); row.add(0);
        materialRanges.add(row);
    }
    for (size_t i = 1; i < static_cast<size_t>(materialTriangleRangeTable.size()); i++) {
        materialRanges.get((long int)i).get(0) = materialTriangleRangeTable.get(i).get(0);
        materialRanges.get((long int)i).get(1) = materialTriangleRangeTable.get(i - 1).get(1);
    }
    mesh.setMaterialRanges(materialRanges);

    mesh.setTextures(nextTexturesArray);

    int numTextureSpans = 0;
    for (size_t textureIndex = 0; textureIndex < static_cast<size_t>(textureSpanTriangleRangeTable.size()); textureIndex++) {
        numTextureSpans += (int)textureSpanTriangleRangeTable.get(textureIndex).size();
    }

    java::ArrayList< java::ArrayList<int> > textureRangesTmp;
    for (size_t textureIndex = 0; textureIndex < static_cast<size_t>(textureSpanTriangleRangeTable.size()); textureIndex++) {
        for (size_t j = 0; j < static_cast<size_t>(textureSpanTriangleRangeTable.get(textureIndex).size()); j++) {
            java::ArrayList<int> row;
            row.add(textureSpanTriangleRangeTable.get(textureIndex).get(j).get(1));
            row.add((int)textureIndex);
            textureRangesTmp.add(row);
        }
    }
    for (long int i = 1; i < textureRangesTmp.size(); i++) {
        java::ArrayList<int> key = textureRangesTmp.get(i);
        long int j = i - 1;
        while (j >= 0 && textureRangesTmp.get(j).get(0) > key.get(0)) {
            textureRangesTmp.get(j + 1) = textureRangesTmp.get(j);
            j--;
        }
        textureRangesTmp.get(j + 1) = key;
    }
    java::ArrayList< java::ArrayList<int> > textureRanges;
    for (size_t i = 0; i < static_cast<size_t>(textureRangesTmp.size()); i++) {
        java::ArrayList<int> row;
        row.add(textureRangesTmp.get(i).get(0));
        row.add(textureRangesTmp.get(i).get(1));
        textureRanges.add(row);
    }
    mesh.setTextureRanges(textureRanges);

    mesh.setName(nextGeometricObjectName);
    meshGroup.add(mesh);
}

static TriangleMeshGroup* readObj(const java::File& sceneFile)
{
    const java::String fileName = sceneFile.getPath().c_str();
    FILE* in = fopen(fileName.c_str(), "r");
    if (!in) return new TriangleMeshGroup();

    java::ArrayList<Vector3Dd> vertexPositionsArray;
    java::ArrayList<Vector3Dd> vertexNormalsArray;
    java::ArrayList<Vector3Dd> vertexTextureCoordinatesArray;
    java::ArrayList< java::ArrayList<ReaderObjVertex> > triangleDatasetsArray;

    java::String nextGeometricObjectName = "OBJ_default_material";
    java::ArrayList<Image*> nextTexturesArray;
    java::ArrayList<SimpleMaterial*> nextMaterialsArray;

    java::ArrayList<TriangleMesh> meshGroup;
    java::ArrayList< java::ArrayList< java::ArrayList<int> > > textureSpanTriangleRangeTable;
    java::ArrayList< java::ArrayList<int> > initialTextureSpans;
    java::ArrayList<int> initialTextureRange;
    initialTextureRange.add(0);
    initialTextureRange.add(0);
    initialTextureSpans.add(initialTextureRange);
    textureSpanTriangleRangeTable.add(initialTextureSpans);
    java::ArrayList< java::ArrayList<int> > materialTriangleRangeTable;

    java::HashMap<java::String, Image*> texturesHashMap;
    java::ArrayList<java::String> materialNames;
    java::ArrayList<SimpleMaterial> materialValues;
    int textureIndex = 0;
    auto ensureMaterialSelection = [&]() {
        if (nextMaterialsArray.size() > 0 || materialValues.size() == 0) {
            return;
        }
        // Fallback for OBJ files that declare mtllib but omit explicit usemtl:
        // use the first material from the MTL table for the whole mesh.
        nextMaterialsArray.add(new SimpleMaterial(materialValues.get(0)));
        java::ArrayList<int> r;
        r.add(0);
        r.add(0);
        materialTriangleRangeTable.add(r);
    };

    char lineBuf[1024];
    while (fgets(lineBuf, sizeof(lineBuf), in)) {
        java::String javaLine(lineBuf);
        if (javaLine.lastIndexOf("mtllib ", 0) == 0) {
            readMaterials(javaLine, fileName, materialNames, materialValues);
        }
        if (javaLine.lastIndexOf("usemtl ", 0) == 0) {
            char tStr[256] = {0}, matNameStr[256] = {0};
            sscanf(lineBuf, "%255s %255s", tStr, matNameStr);
            java::String matName(matNameStr);
            bool found = false;
            for (long int mi = 0; mi < materialNames.size(); mi++) {
                if (materialNames.get(mi).equals(matName)) {
                    nextMaterialsArray.add(new SimpleMaterial(materialValues.get(mi)));
                    found = true;
                    break;
                }
            }
            if (!found) nextMaterialsArray.add(new SimpleMaterial());
            java::ArrayList<int> r;
            r.add((int)triangleDatasetsArray.size());
            r.add((int)nextMaterialsArray.size() - 1);
            materialTriangleRangeTable.add(r);
        }
        if (javaLine.lastIndexOf("v ", 0) == 0) vertexPositionsArray.add(readVertex(javaLine));
        if (javaLine.lastIndexOf("vn ", 0) == 0) vertexNormalsArray.add(readVertex(javaLine));
        if (javaLine.lastIndexOf("vt ", 0) == 0) vertexTextureCoordinatesArray.add(readVertexTexture(javaLine));
        if (javaLine.lastIndexOf("f ", 0) == 0) {
            java::ArrayList< java::ArrayList<ReaderObjVertex> > fan = readPolygonAsTriangleFan(javaLine);
            for (size_t i = 0; i < static_cast<size_t>(fan.size()); i++) triangleDatasetsArray.add(fan.get(i));
        }
        if (javaLine.lastIndexOf("usemap ", 0) == 0) {
            char tStr[256] = {0}, texNameStr[256] = {0};
            sscanf(lineBuf, "%255s %255s", tStr, texNameStr);
            java::String texName(texNameStr);

            Image* texValue = nullptr;
            if (!texturesHashMap.containsKey(texName)) {
                Image* tex = 0;
                if (!texName.equals("(null)")) {
                    java::String texPath = joinPath(dirnameOf(fileName), texName);
                    tex = ImagePersistence::importRGBA(java::File(texPath.c_str()));
                }
                texturesHashMap.put(texName, tex);
                if (tex != 0) {
                    nextTexturesArray.add(tex);
                    textureSpanTriangleRangeTable.add(java::ArrayList< java::ArrayList<int> >());
                    textureIndex = (int)nextTexturesArray.size();
                }
                else {
                    textureIndex = 0;
                }
            }
            else {
                texValue = *texturesHashMap.get(texName);
                Image* tex = texValue;
                if (tex == 0) {
                    textureIndex = 0;
                }
                else {
                    textureIndex = 0;
                    for (long int i = 0; i < nextTexturesArray.size(); i++) {
                        if (nextTexturesArray.get(i) == tex) { textureIndex = (int)i + 1; break; }
                    }
                    if (textureIndex == 0) {
                        nextTexturesArray.add(tex);
                        textureSpanTriangleRangeTable.add(java::ArrayList< java::ArrayList<int> >());
                        textureIndex = (int)nextTexturesArray.size();
                    }
                }
            }

            while ((size_t)textureIndex >= static_cast<size_t>(textureSpanTriangleRangeTable.size())) {
                textureSpanTriangleRangeTable.add(java::ArrayList< java::ArrayList<int> >());
            }
            java::ArrayList<int> newRange;
            newRange.add((int)triangleDatasetsArray.size());
            newRange.add(0);
            textureSpanTriangleRangeTable.get((size_t)textureIndex).add(newRange);
        }
        if (javaLine.lastIndexOf("o ", 0) == 0 || javaLine.lastIndexOf("g ", 0) == 0) {
            if (vertexPositionsArray.size() > 0) {
                ensureMaterialSelection();
                addMeshToGroup(meshGroup, nextGeometricObjectName,
                               vertexPositionsArray, vertexNormalsArray, vertexTextureCoordinatesArray,
                               triangleDatasetsArray, nextTexturesArray, textureSpanTriangleRangeTable,
                               nextMaterialsArray, materialTriangleRangeTable);
            }

            char tStr[256] = {0}, nameStr[256] = {0};
            sscanf(lineBuf, "%255s %255s", tStr, nameStr);
            nextGeometricObjectName = java::String(nameStr);

            if (vertexPositionsArray.size() > 0) {
                nextTexturesArray.clear();
                nextMaterialsArray.clear();
                triangleDatasetsArray.clear();
                materialTriangleRangeTable.clear();
                textureSpanTriangleRangeTable.clear();
                java::ArrayList< java::ArrayList<int> > defaultTextureSpans;
                java::ArrayList<int> defaultTextureRange;
                defaultTextureRange.add(0);
                defaultTextureRange.add(0);
                defaultTextureSpans.add(defaultTextureRange);
                textureSpanTriangleRangeTable.add(defaultTextureSpans);
                textureIndex = 0;
            }
        }
    }

    if (vertexPositionsArray.size() > 0) {
        ensureMaterialSelection();
        addMeshToGroup(meshGroup, nextGeometricObjectName,
                       vertexPositionsArray, vertexNormalsArray, vertexTextureCoordinatesArray,
                       triangleDatasetsArray, nextTexturesArray, textureSpanTriangleRangeTable,
                       nextMaterialsArray, materialTriangleRangeTable);
    }

    fclose(in);

    TriangleMeshGroup* finalGroup = new TriangleMeshGroup();
    for (long int i = 0; i < meshGroup.size(); i++) {
        if (meshGroup.get(i).getNumVertices() > 0) finalGroup->addMesh(meshGroup.get(i));
    }

    nextMaterialsArray.clear();
    return finalGroup;
}

static void addThing(TriangleMeshGroup* g, java::ArrayList<SimpleBody*>& bodies)
{
    if (g == 0) return;
    SimpleBody* thing = new SimpleBody();
    thing->setGeometry(g);
    thing->setPosition(Vector3Dd());
    thing->setRotation(Matrix4x4d());
    thing->setRotationInverse(Matrix4x4d());
    thing->setMaterial(new SimpleMaterial(defaultMaterial()));
    bodies.add(thing);
}

void ReaderObj::importEnvironment(const java::File& sceneFile, SimpleScene* scene)
{
    if (scene == 0) return;
    TriangleMeshGroup* mg = readObj(sceneFile);
    addThing(mg, scene->getSimpleBodies());
}
