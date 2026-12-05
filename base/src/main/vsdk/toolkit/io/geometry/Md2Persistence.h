#ifndef __MD2_PERSISTENCE__
#define __MD2_PERSISTENCE__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

class Image;
class Md2Mesh;
class PersistenceElement;

/**
Reader of the animated models of Quake II (.md2).

The file starts with a header of 17 little endian 32-bit integers: the
identifier "IDP2", the version 8, the size of the skin, the counts of its
parts and their offsets. At those offsets are the names of the skins (64
bytes each), the texture coordinates (16-bit pixel positions), the triangles
(three vertex indices and three texture coordinate indices, 16 bits each),
the frames of the animation and the OpenGL commands, which draw the model
with triangle strips and fans. A frame has a scale and a translation, a name
of 16 bytes, and for each vertex its three coordinates and the index of its
normal in `Md2Mesh::anorms`, one byte each.

The model is read from a `PersistenceElement`, so the same code reads a
local file, a memory buffer or any other source of bytes. The reader labels
each part of the file (`header`, `texCoords`, `triangles`, `frames`,
`glCommands`...) and each element of those parts, for elements that report
them, such as `MonitoredPersistenceElement`.

C++ port of Java's `vsdk.toolkit.io.geometry.Md2Persistence`. C++ port
notes:
- It does not follow Java's model of exceptions, as `PersistenceElement`
  does not: a `read` that fails answers false, and `getReadStatus` and
  `getReadProblem` tell why (Java throws an `IOException`, or an
  `EOFException` when the data end before the model). After a `read` of
  data that are not an MD2 file of version 8 (false in Java too), the
  status is `PERSISTENCE_OK` and the problem is empty.
- `Md2Mesh` does not own its skins: the image `read(fileName, texture, ...)`
  gives as the skin is owned by the caller.
- `ImagePersistence::importRGB` does not throw: an image it gives without
  pixels is one it could not read, which becomes a test pattern.
*/
class Md2Persistence {
public:
    Md2Persistence();

    /**
    Reads the model of the file into the mesh, with the image of the texture
    file as its only skin.
    @param inTexture the image file of the skin; with no name, the skin is
    null, and an image that cannot be read becomes a test pattern
    @return false when the file is not an MD2 file of version 8, or when it
    cannot be read or ends before its data (see `getReadProblem`)
    */
    bool read(const java::String& inFileName, const java::String& inTexture,
              Md2Mesh* outMd2Mesh);

    /**
    Reads the model of the source, from its start, into the mesh.
    @param skin the only skin of the mesh, or null
    @return false when the data are not an MD2 file of version 8, or when
    they end before the model (`getReadStatus` is then
    `PERSISTENCE_END_OF_STREAM`)
    */
    bool read(PersistenceElement* source, Image* skin, Md2Mesh* outMd2Mesh);

    /**
    Reads the model as `read(String, String, Md2Mesh*)` does, and corrects
    the gamma of its skin.
    */
    bool read(const java::String& inFileName, const java::String& inTexture,
              Md2Mesh* outMd2Mesh, double gammaCorrection);

    /**
    @return the `PersistenceStatus` of the failure of the last `read`, or
    `PERSISTENCE_OK`
    */
    int getReadStatus() const;

    /**
    @return why the last `read` failed (the message of the `IOException`
    Java throws), or an empty text
    */
    const java::String& getReadProblem() const;

private:
    int readStatus;
    java::String readProblem;

    void fail(int status, const java::String& problem);
    static int readHeader(PersistenceElement* data, Md2Mesh* mesh,
                          bool* outIsMd2);
    static int readHeaderFields(PersistenceElement* data, Md2Mesh* mesh,
                                bool* outIsMd2);
    static int readName(PersistenceElement* data, int size,
                        const char* label, java::String* outName);
    static int readSkinNames(PersistenceElement* data, Md2Mesh* mesh);
    static int readTexCoords(PersistenceElement* data, Md2Mesh* mesh);
    static int readTriangles(PersistenceElement* data, Md2Mesh* mesh);
    static int readIndices(PersistenceElement* data,
                           java::ArrayList<int>& indices, const char* label);
    static int readFrames(PersistenceElement* data, Md2Mesh* mesh);
    static int readVector(PersistenceElement* data, float vector[3],
                          const char* label);
    static int readFrame(PersistenceElement* data, Md2Mesh* mesh,
                         float scale[3], float translate[3]);
    static int readGlCommands(PersistenceElement* data, Md2Mesh* mesh);
    static int readGlCommand(PersistenceElement* data, Md2Mesh* mesh,
                             bool* outMore);
    static Image* loadImagefile(const java::String& imageFilename);
};

#endif
