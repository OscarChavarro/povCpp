//= References:                                                             =
//= [VANV1997] van Velsen, Martin. Fercoq, Robin. Szilvasy, Albert.         =
//=     "3D Studio File Format (rewritten)", internet document posted at    =
//=     alt.3d and alt.3d-studio (usenet lists), revision 0.93, january     =
//=     1997.                                                               =

#ifndef ___READER_3DS_CHUNK__
#define ___READER_3DS_CHUNK__

class PersistenceElement;

/**
A chunk of a 3DS file ([VANV1997]): a 16-bit identifier, a 32-bit length
that counts the 6 bytes of the header too, and the content, which holds data,
sub-chunks or both. The content is read from the `PersistenceElement` as the
reader walks it; `end` keeps a chunk that is skipped or read in part from
moving the reading of the next one.

The reader labels each chunk `chunk`, around its `header` and its content,
and the content of the chunks it interprets with its role (`material`,
`vertices`...), so that elements that report labels show the tree of chunks
of the file. Only the identifiers that `Reader3ds` interprets are listed;
[VANV1997] has the complete list.

C++ port of Java's `vsdk.toolkit.io.geometry._Reader3dsChunk`. C++ port
notes: the operations answer a `PersistenceStatus` (Java throws an
`IOException`), or `FORMAT_ERROR` when the data are not consistent.
*/
class _Reader3dsChunk {
public:
    static const int HEADER_SIZE = 6;

    static const int ID_MAIN = 0x4D4D;
    static const int ID_MESH = 0x3D3D;
    static const int ID_OBJECT_BLOCK = 0x4000;
    static const int ID_TRIANGLE_MESH = 0x4100;
    static const int ID_VERTEX_LIST = 0x4110;
    static const int ID_TRIANGLE_LIST = 0x4120;
    static const int ID_MATERIAL_MAPPING_TABLE = 0x4130;
    static const int ID_MAP_LIST = 0x4140;

    static const int ID_MATERIAL = 0xAFFF;
    static const int ID_MATERIAL_NAME = 0xA000;
    static const int ID_MATERIAL_AMBIENT = 0xA010;
    static const int ID_MATERIAL_DIFFUSE = 0xA020;
    static const int ID_MATERIAL_SPECULAR = 0xA030;
    static const int ID_MATERIAL_SHININESS = 0xA040;
    static const int ID_MATERIAL_TRANSPARENCY = 0xA050;
    static const int ID_MATERIAL_TWO_SIDED = 0xA081;
    static const int ID_MATERIAL_TEXTURE1 = 0xA200;
    static const int ID_MATERIAL_BUMP_MAP = 0xA230;
    static const int ID_MATERIAL_TEXTURE2 = 0xA33A;
    static const int ID_MATERIAL_MAP_FILENAME = 0xA300;

    static const int ID_COLOR_FLOAT = 0x0010;
    static const int ID_COLOR_BYTES = 0x0011;
    static const int ID_PERCENTAGE = 0x0030;

    /// A status beyond `PersistenceStatus`: the data are not a consistent 3DS file
    static const int FORMAT_ERROR = -1;

    /// The label type of the chunks, as Java names the class
    static const char* const TYPE;

    PersistenceElement* data;
    int id;
    /// The position after the chunk, within the chunk that holds it
    long end;

    _Reader3dsChunk();

    /**
    Reads the header of the chunk at the position of the data.
    @param limit the position where the chunk that holds it ends: a chunk
    longer than its holder ends with it
    */
    static int read(PersistenceElement* data, long limit,
                    _Reader3dsChunk* outChunk);

    /**
    The chunk at the start of the data, which ends with them: from the
    current position of an element that cannot seek, which then must be at
    the start.
    */
    static int readMain(PersistenceElement* data, _Reader3dsChunk* outChunk);

    /// Answers whether the rest of the content holds the header of a sub-chunk
    int hasSubChunk(bool* outHasSubChunk) const;

    /// Reads the header of the next sub-chunk
    int nextSubChunk(_Reader3dsChunk* outChunk) const;

    /// The number of bytes of the chunk that are still to be read
    int remaining(long* outRemaining) const;

    /// Skips the bytes of the chunk that are still to be read
    int skipRest() const;
};

#endif
