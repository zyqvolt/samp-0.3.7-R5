#ifndef MODELFILE_H
#define MODELFILE_H

#include <stddef.h>
#include <stdio.h>
#include <DS_List.h>
#include <windows.h>

#include <static_assert.h>

#pragma pack(push, 1)
struct ModelVector
{
    float x, y, z;
};

struct ModelColor
{
    BYTE r, g, b, a;
};

// Geometry triangle as stored in the DFF structure chunk.
struct ModelGeometryTriangle
{
    WORD first, second, material, third;
};

// modelvector.cpp
float __cdecl ModelVectorDot(const ModelVector* first, const ModelVector* second);
void __cdecl ModelVectorCross(ModelVector* out, const ModelVector* first, const ModelVector* second);
void __cdecl ModelVectorSubtract(ModelVector* out, const ModelVector* first, const ModelVector* second);
void __cdecl ModelVectorAdd(ModelVector* out, const ModelVector* first, const ModelVector* second);
float __cdecl ModelVectorLength(const ModelVector* vector);
void __cdecl ModelVectorNormalize(ModelVector* out, const ModelVector* vector);

struct CModelFileStream
{
    // Borrowed buffer; scratch/compression fields start cleared.
    // R5 address to verify
    CModelFileStream(BYTE* buffer, DWORD size);
    // R5 address to verify
    float ReadFloat();
    // R5 address to verify
    int ReadInt();

    // 0x000b9500
    DWORD SetBuffer(BYTE* buffer, DWORD size)
    {
        data = buffer;
        length = size;
        position = 0;
        ended = 0;
        owned = 0;
        return length;
    }
    // R5 address to verify
    DWORD WriteByte(BYTE value);
    // R5 address to verify
    WORD ReadWord();
    // R5 address to verify
    BYTE* GetBuffer();
    // 0x000b8b80
    DWORD GetPosition();
    // R5 address to verify
    DWORD GetLength();
    BYTE* data;
    DWORD position, length;
    BYTE ended, owned;
    BYTE* scratch;
    DWORD scratchLength;
    BYTE compressed;
    // R5 address to verify
    CModelFileStream();
    // 0x0000bb40
    ~CModelFileStream();
    // 0x000ba850
    int Compress();
    // 0x000ba900
    int Decompress(DWORD outputLength);
    // 0x000ba660
    DWORD WriteFileChunks(FILE* file);
    // 0x000ba6c0
    DWORD SaveFile(const char* filename);
    // R5 address to verify
    DWORD SaveHandle(FILE* file);
    // 0x000ba710
    bool CopyBuffer();
    // 0x000ba750
    DWORD Write(const void* input, DWORD count);
    // 0x000ba7d0
    DWORD Read(void* output, DWORD count);
    // 0x000ba990
    DWORD LoadFile(const char* filename);
    // Equivalent native forwarding entry at RVA 0x000b9590; original duplicate identity unknown.
    // R5 address to verify
    DWORD WriteDword(DWORD value);
    // 0x000baa50
    DWORD WriteInt(int value);
    // R5 address to verify
    DWORD WriteWord(WORD value);
    // 0x000baa70
    DWORD ReadDword();
    // 0x000b3aa0
    BYTE ReadByte();
    // R5 address to verify
    BYTE* Current();
    // R5 address to verify
    DWORD Remaining();
    // 0x000b3ac0
    DWORD Skip(DWORD count);
    // R5 address to verify
    void Reset();
    // Returns the raw BYTE EOF flag.
    // R5 address to verify
    BYTE HasEnded();
};

inline CModelFileStream::CModelFileStream()
{
    data = 0;
    length = 0;
    position = 0;
    ended = 0;
    owned = 0;
    compressed = 0;
    scratchLength = 0;
    scratch = 0;
}

// R5 address to verify
inline void CModelFileStream::Reset()
{
    position = 0;
    ended = 0;
}

// 0x000b9520
inline DWORD CModelFileStream::WriteByte(BYTE value)
{
    return Write(&value, 1);
}

// R5 address to verify
inline DWORD CModelFileStream::WriteDword(DWORD value)
{
    return Write(&value, 4);
}

// 0x000baa70
inline DWORD CModelFileStream::ReadDword()
{
    DWORD value = 0;
    Read(&value, 4);
    return value;
}

// R5 address to verify
inline CModelFileStream::CModelFileStream(BYTE* buffer, DWORD size)
{
    data = buffer;
    length = size;
    position = 0;
    ended = 0;
    owned = 0;
    compressed = 0;
    scratchLength = 0;
    scratch = 0;
}

// R5 address to verify
inline float CModelFileStream::ReadFloat()
{
    float value = 0;
    Read(&value, 4);
    return value;
}

// 0x000b3aa0
inline BYTE CModelFileStream::ReadByte()
{
    BYTE value = 0;
    Read(&value, 1);
    return value;
}

// 0x000b3ac0
inline DWORD CModelFileStream::Skip(DWORD count)
{
    DWORD next = position + count;
    if (next < length)
    {
        position = next;
        return next;
    }
    position = length;
    ended = 1;
    return length;
}

// R5 address to verify
inline BYTE CModelFileStream::HasEnded()
{
    return ended;
}

inline CModelFileStream::~CModelFileStream()
{
    if (owned && data)
    {
        free(data);
        data = 0;
    }
}
struct CModelFileChunk
{
    // 0x000b9570
    CModelFileChunk();
    // 0x000b95a0
    DWORD SetBuffer(BYTE* buffer, DWORD size)
    {
        return stream.SetBuffer(buffer, size);
    }
    // R5 address to verify
    void UpdateLength();
    DWORD type, length;
    WORD build, version;
    CModelFileStream stream;
    // 0x0000bb70
    ~CModelFileChunk();
    // R5 address to verify
    DWORD GetType();
    // R5 address to verify
    DWORD GetLength();
};

// 0x000b9570
inline CModelFileChunk::CModelFileChunk()
{
    type = 0;
    length = 0;
    build = 0xffff;
    version = 0x1803;
}

inline CModelFileChunk::~CModelFileChunk()
{
    // The stream member performs the native owned-buffer cleanup.
}
struct CTxdFile
{
    DWORD error;
    CModelFileStream stream;
    DWORD fileLength;
    CModelFileChunk *root, *structure;
    WORD textureCount, parsedCount;
    // R5 address to verify
    CTxdFile();
    // 0x0000bc10
    ~CTxdFile();
    // R5 address to verify
    DWORD GetTextureCount();
    // R5 address to verify
    DWORD GetError();
    // 0x000bc330
    void SetError(DWORD value);
    // 0x000bc340
    CModelFileChunk* ReadChunk(CModelFileStream* input);
    // 0x000bc450
    DWORD ReadStructure(CModelFileChunk* chunk);
    // 0x000bc490
    DWORD ReadTexture(CModelFileChunk* chunk);
    // 0x000bc6b0
    DWORD ReadChildren(CModelFileChunk* chunk);
    // 0x000bc740
    DWORD LoadFile(const char* filename);
};
struct CModelGeometry;
struct CModelGeometryArray
{
    // inline
    CModelGeometryArray();
    // inline
    CModelGeometry* Get(DWORD index);
    // inline
    DWORD GetCount();
    // R5 address to verify
    void Clear();
    // R5 address to verify
    ~CModelGeometryArray();

    CModelGeometry** items;
    DWORD count;
    // 0x0000cac0
    bool Resize(DWORD size);
    // R5 address to verify
    DWORD Insert(CModelGeometry* geometry);
};
struct CModelMaterialArray
{
    // inline
    CModelMaterialArray();
    // inline
    void* Get(DWORD index);
    // inline
    DWORD GetCount();
    // R5 address to verify
    void Clear();
    // R5 address to verify
    ~CModelMaterialArray();

    void** items;
    DWORD count;
    // 0x0000c9e0
    bool Resize(DWORD size);
    // 0x000bb6e0
    DWORD Insert(void* material);
};
struct CModelMeshArray
{
    // inline
    CModelMeshArray();
    // inline
    BYTE* Get(DWORD index);
    // inline
    DWORD GetCount();
    // R5 address to verify
    void Clear();
    // R5 address to verify
    ~CModelMeshArray();

    BYTE** items;
    DWORD count;
    // 0x0000ca50
    bool Resize(DWORD size);
    // 0x000bb740
    DWORD Insert(BYTE* mesh);
};
struct CModelMaterialRecord
{
    DWORD values[7];
    struct Texture
    {
        DWORD flags;
        char name[32], mask[32];
    } textures[2];
};
struct CModelSkin
{
    BYTE boneCount, usedBoneCount, maxWeights, unknown3;
    void *usedBones, *indices, *weights, *matrices;
    DWORD unknown14, unknown18, unknown1c;
    void *unknown20, *unknown24, *unknown28;
};
struct CModelGeometry
{
    // 0x000bb040
    DWORD AppendChunk(CModelFileChunk* parent, const CModelFileChunk* child);
    // 0x000bb230
    CModelFileChunk* BuildStructure();
    // 0x000bb3c0
    bool RemoveExtension(DWORD type);
    // R5 address to verify
    bool CopySecondaryColors(const CModelGeometry* other);
    // 0x000bb570
    CModelFileChunk* BuildChunk();
    BYTE modified, modifiedOther;
    DWORD error, detail;
    WORD flags, textureSets;
    int triangleCount, vertexCount, morphCount;
    BYTE hasColors, hasSecondaryColors;
    void *colors, *secondaryColors, *uv, *triangles;
    float sphere[4];
    DWORD hasVertices, hasNormals;
    void *vertices, *normals;
    CModelFileChunk *material, *extension;
    int materialCount;
    CModelMaterialArray materials;
    BYTE hasBinMesh;
    DWORD binMeshFlags, binMeshCount, binMeshIndexCount;
    CModelMeshArray meshes;
    union
    {
        BYTE opaque75[44];
        CModelSkin skin;
    };
    // 0x000ba340
    CModelGeometry();
    // 0x0000dbb0
    ~CModelGeometry();
    // R5 address to verify
    bool IsModified();
    // R5 address to verify
    DWORD GetError();
    // R5 address to verify
    DWORD GetDetail();
    // R5 address to verify
    void SetError(DWORD value);
    // R5 address to verify
    void SetDetail(DWORD value);
    // R5 address to verify
    int GetVertexCount();
    // R5 address to verify
    BYTE HasVertexColors();
    // R5 address to verify
    void* GetVertexColors();
    // R5 address to verify
    // 0x000bad70 (no R5 caller)
    DWORD SetRepeatedVertexColors(const BYTE* first, const BYTE* second, const ModelVector* firstLight, const ModelVector* secondLight,
                                  float minimum, float maximum);
    // 0x000bac10
    void ComputeNormals();
    // 0x000bad20 (no R5 caller)
    DWORD GenerateNormals();
    // 0x000baf30
    CModelFileChunk* ReadChunk(CModelFileStream* input);
    // 0x000bbab0
    bool ReadMaterial(CModelFileStream* input);
    // 0x000bbf20
    bool ReadMaterials(CModelFileStream* input);
    // 0x000bb090
    bool ReadSkin(CModelFileStream* input);
    // 0x000bb7a0
    bool ReadExtensions(CModelFileStream* input);
    // 0x000bc030
    bool Read(CModelFileStream* input, WORD version);
};
struct CDffFile
{
    // 0x000ba180
    bool RebuildGeometryList();
    // 0x000b9b00
    DWORD SaveFile(const char* filename);
    // 0x000b9ce0
    DWORD SaveCompressedFile(const char* filename);
    DWORD GetError() { return error; }
    // R5 address to verify
    void SetError(DWORD value);
    // R5 address to verify
    void SetDetail(DWORD value);
    // 0x000b9e00
    DWORD AppendChunk(CModelFileChunk* parent, const CModelFileChunk* child);
    // 0x000b9e50
    DWORD AppendCollisionFile(const char* filename);
    DWORD error, detail;
    CModelFileStream stream;
    DWORD fileLength;
    BYTE hasCollision;
    CModelGeometryArray geometries;
    CModelFileChunk *root, *structure, *frames, *geometryList, *atomic, *extension;
    DWORD unknown44;
    void* frameData;
    // R5 address to verify
    CDffFile();
    // 0x0000de80
    ~CDffFile();
    // Native dereferences every indexed geometry without a null check.
    // R5 address to verify
    bool IsModified();
    // 0x000b9630
    CModelFileChunk* ReadChunk(CModelFileStream* input);
    // 0x000b9740
    DWORD StoreFrames(CModelFileChunk* chunk);
    // 0x000b9760
    DWORD StoreGeometryList(CModelFileChunk* chunk);
    // 0x000b9780
    DWORD StoreAtomic(CModelFileChunk* chunk);
    // 0x000b97a0
    DWORD StoreStructure(CModelFileChunk* chunk);
    // 0x000b97c0
    DWORD StoreExtension(CModelFileChunk* chunk);
    // 0x000b97e0
    DWORD ReadChildren(CModelFileChunk* chunk);
    // 0x000b9920
    DWORD LoadFile(const char* filename);
    // R5 address to verify
    DWORD LoadCollisionFile(const char* filename);
    // 0x000b9f60
    DWORD VerifyFrameExtension(CModelFileChunk* chunk);
    // 0x000b9ff0
    DWORD ReadFrames();
    // R5 address to verify
    DWORD ReadGeometries();
};

inline __declspec(noinline) bool CModelGeometryArray::Resize(DWORD size)
{
    if (!size)
    {
        if (items)
        {
            free(items);
            items = 0;
        }
        count = 0;
        return true;
    }
    CModelGeometry** replacement = (CModelGeometry**)realloc(items, size * 4);
    if (!replacement)
        return false;
    items = replacement;
    DWORD i = count;
    if (i < size)
    {
        do
        {
            items[i] = 0;
        }
        while (++i != size);
    }
    count = size;
    return true;
}

inline CModelMaterialArray::CModelMaterialArray()
{
    items = 0;
    count = 0;
}

inline CModelMeshArray::CModelMeshArray()
{
    items = 0;
    count = 0;
}

inline __declspec(noinline) bool CModelMaterialArray::Resize(DWORD size)
{
    if (!size)
    {
        if (items)
        {
            free(items);
            items = 0;
        }
        count = 0;
        return true;
    }
    void** replacement = (void**)realloc(items, size * 4);
    if (!replacement)
        return false;
    items = replacement;
    DWORD i = count;
    if (i < size)
    {
        do
        {
            items[i] = 0;
        }
        while (++i != size);
    }
    count = size;
    return true;
}

inline __declspec(noinline) bool CModelMeshArray::Resize(DWORD size)
{
    if (!size)
    {
        if (items)
        {
            free(items);
            items = 0;
        }
        count = 0;
        return true;
    }
    BYTE** replacement = (BYTE**)realloc(items, size * 4);
    if (!replacement)
        return false;
    items = replacement;
    DWORD i = count;
    if (i < size)
    {
        do
        {
            items[i] = 0;
        }
        while (++i != size);
    }
    count = size;
    return true;
}

inline CModelMaterialArray::~CModelMaterialArray()
{
    Resize(0);
}

inline CModelMeshArray::~CModelMeshArray()
{
    Resize(0);
}

inline CModelGeometryArray::CModelGeometryArray()
{
    items = 0;
    count = 0;
}

inline CModelGeometryArray::~CModelGeometryArray()
{
    Resize(0);
}

inline CDffFile::CDffFile()
{
    error = 0;
    detail = 0;
    fileLength = 0;
    root = 0;
    structure = 0;
    frames = 0;
    geometryList = 0;
    atomic = 0;
    extension = 0;
    hasCollision = 0;
    unknown44 = 0;
    frameData = 0;
}

inline CModelGeometry::~CModelGeometry()
{
    if (normals)
    {
        free(normals);
        normals = 0;
    }
    if (vertices)
    {
        free(vertices);
        vertices = 0;
    }
    if (triangles)
    {
        free(triangles);
        triangles = 0;
    }
    if (uv)
    {
        free(uv);
        uv = 0;
    }
    if (colors)
    {
        free(colors);
        colors = 0;
    }
    if (secondaryColors)
    {
        free(secondaryColors);
        secondaryColors = 0;
    }
    if (*(void**)(opaque75 + 4))
    {
        free(*(void**)(opaque75 + 4));
        *(void**)(opaque75 + 4) = 0;
    }
    if (*(void**)(opaque75 + 8))
    {
        free(*(void**)(opaque75 + 8));
        *(void**)(opaque75 + 8) = 0;
    }
    if (*(void**)(opaque75 + 12))
    {
        free(*(void**)(opaque75 + 12));
        *(void**)(opaque75 + 12) = 0;
    }
    if (*(void**)(opaque75 + 16))
    {
        free(*(void**)(opaque75 + 16));
        *(void**)(opaque75 + 16) = 0;
    }
    if (*(void**)(opaque75 + 32))
    {
        free(*(void**)(opaque75 + 32));
        *(void**)(opaque75 + 32) = 0;
    }
    if (*(void**)(opaque75 + 36))
    {
        free(*(void**)(opaque75 + 36));
        *(void**)(opaque75 + 36) = 0;
    }
    if (*(void**)(opaque75 + 40))
    {
        free(*(void**)(opaque75 + 40));
        *(void**)(opaque75 + 40) = 0;
    }
    DWORD materialCount = materials.count;
    for (DWORD j = 0; j != materialCount; ++j)
        if (j < materials.count && materials.items[j])
            free(materials.items[j]);
    DWORD meshCount = meshes.count;
    for (DWORD k = 0; k != meshCount; ++k)
    {
        if (k < meshes.count && meshes.items[k])
        {
            BYTE* mesh = meshes.items[k];
            void*& indices = *(void**)(mesh + 8);
            if (indices)
            {
                free(indices);
                indices = 0;
            }
            free(mesh);
        }
    }
    if (material)
    {
        delete material;
        material = 0;
    }
    if (extension)
    {
        delete extension;
        extension = 0;
    }
    // Member destructors clear meshes, then materials, matching native order.
}

inline CDffFile::~CDffFile()
{
    if (extension)
    {
        delete extension;
        extension = 0;
    }
    if (atomic)
    {
        delete atomic;
        atomic = 0;
    }
    if (geometryList)
    {
        delete geometryList;
        geometryList = 0;
    }
    if (frames)
    {
        delete frames;
        frames = 0;
    }
    if (structure)
    {
        delete structure;
        structure = 0;
    }
    if (root)
    {
        delete root;
        root = 0;
    }
    if (frameData)
    {
        ::operator delete(frameData);
        frameData = 0;
    }
    int count = (int)geometries.count;
    for (DWORD i = 0; (int)i < count; ++i)
        if (i < geometries.count && geometries.items[i])
            delete geometries.items[i];
    // Native explicit clear precedes the geometry-array member destructor.
    geometries.Resize(0);
}

inline CTxdFile::CTxdFile()
{
    error = 0;
    fileLength = 0;
    root = 0;
    structure = 0;
    textureCount = 0;
    parsedCount = 0;
}

inline CTxdFile::~CTxdFile()
{
    if (structure)
    {
        delete structure;
        structure = 0;
    }
    if (root)
    {
        delete root;
        root = 0;
    }
}
// Collision conversion records; coordinates are signed fixed-point /128.
struct ModelCollisionVertex
{
    SHORT values[3];
};
struct ModelCollisionTriangle
{
    WORD vertices[3];
    BYTE surface, lighting;
};
struct ModelCollisionBounds
{
    float minimum[3], maximum[3];
};
struct ModelCollisionFaceGroup
{
    ModelCollisionBounds bounds;
    WORD first, last;
};
struct ModelCollisionBox
{
    ModelCollisionBounds bounds;
    BYTE data[4];
};
struct ModelCollisionSphere
{
    BYTE data[20];
};
// Observed collision-file view only. Full construction/allocation/ownership is
// not established; writer/group methods do not make this a complete owning type.
class CModelCollisionFile
{
public:
    BYTE nativeState[0xa0];
    // Returns1 even if the final file save fails; secondary API results ignored.
    // 0x000b9150
    DWORD SaveFile(const char* filename, const char* modelName);
    // Reorders the existing triangle buffer and replaces the group pointer.
    // R5 address to verify
    DWORD BuildFaceGroups();
    // Pointer publication only; no copy, validation or cleanup on insert failure.
    // R5 address to verify
    DWORD AddSphere(ModelCollisionSphere* sphere);
    // R5 address to verify
    DWORD AddBox(ModelCollisionBox* box);
    // Creates one28-byte box from bounds; ignores bounds/insert failure results.
    // R5 address to verify
    DWORD BuildBoxFromGeometry(const CModelGeometry* geometry);
    // 0x000b8b90
    DWORD SetInitialHeaderSize();
    // Native entry does not consume this. Writes sentinel bounds before checking vertices.
    // 0x000b8ba0
    DWORD CalculateGeometryBounds(const CModelGeometry* geometry, float* minimum, float* maximum);
    // 0x000b8ca0
    DWORD SetGeometryBounds(const CModelGeometry* geometry);
    // 0x000b8cd0
    DWORD BuildGeometry(const CModelGeometry* geometry);
    // 0x000b8e70
    bool ContainsVertex(const ModelCollisionVertex* vertex, const ModelCollisionBounds* bounds);
    // Tests any vertex inside, not full triangle/box intersection.
    // 0x000b8f20
    bool TriangleHasVertexInBounds(const ModelCollisionTriangle* triangle, const ModelCollisionBounds* bounds);
};
// Native tail adapters establish boxes at78 and spheres at80. Original template
// identifiers and owning lifecycle remain unestablished; both arrays hold pointers.
struct CModelCollisionBoxArray
{
    void** items;
    DWORD count;
    // R5 address to verify
    void* Get(DWORD index);
    // R5 address to verify
    DWORD GetCount();
    // R5 address to verify
    bool Resize(DWORD size);
    // R5 address to verify
    DWORD Insert(void* value);
};
struct CModelCollisionSphereArray
{
    void** items;
    DWORD count;
    // R5 address to verify
    void* Get(DWORD index);
    // R5 address to verify
    DWORD GetCount();
    // R5 address to verify
    bool Resize(DWORD size);
    // R5 address to verify
    DWORD Insert(void* value);
};
// R5 address to verify
inline void* CModelCollisionBoxArray::Get(DWORD index)
{
    if (index >= count)
        return 0;
    return items[index];
}

// R5 address to verify
inline void* CModelCollisionSphereArray::Get(DWORD index)
{
    if (index >= count)
        return 0;
    return items[index];
}

// Does not use incoming ECX.
// 0x000b8f90
void __stdcall ModelCollisionMinVertex(ModelCollisionVertex* target, const ModelCollisionVertex* value);
// 0x000b8fd0
void __stdcall ModelCollisionMaxVertex(ModelCollisionVertex* target, const ModelCollisionVertex* value);
#pragma pack(pop)

STATIC_ASSERT(sizeof(ModelCollisionVertex) == 6);
STATIC_ASSERT(sizeof(ModelCollisionTriangle) == 8);
STATIC_ASSERT(sizeof(ModelCollisionBounds) == 24);
STATIC_ASSERT(sizeof(ModelCollisionFaceGroup) == 28);
STATIC_ASSERT(sizeof(ModelCollisionBox) == 28);
STATIC_ASSERT(sizeof(ModelCollisionSphere) == 20);
STATIC_ASSERT(sizeof(CModelCollisionBoxArray) == 8);
STATIC_ASSERT(sizeof(CModelCollisionSphereArray) == 8);
// R5 address to verify
// R5 address to verify
STATIC_ASSERT(sizeof(CModelFileStream) == 0x17);
STATIC_ASSERT(sizeof(CModelFileChunk) == 0x23);
STATIC_ASSERT(sizeof(CTxdFile) == 0x2b);
STATIC_ASSERT(sizeof(CDffFile) == 0x4c);
STATIC_ASSERT(sizeof(CModelGeometry) == 0xa1);
STATIC_ASSERT(sizeof(CModelMaterialRecord) == 0xa4);
STATIC_ASSERT(sizeof(CModelSkin) == 44);
STATIC_ASSERT(offsetof(CModelGeometry, materials) == 0x58);
STATIC_ASSERT(offsetof(CModelGeometry, meshes) == 0x6d);
STATIC_ASSERT(offsetof(CDffFile, frames) == 0x34);
STATIC_ASSERT(offsetof(CModelFileStream, owned) == 0xd);
// 0x000e5c6c
// 0x000e5c30
// 0x000e5ddc
// 0x000e5d98
// R5 address to verify
extern BYTE g_modelLzmaProperties[5];
// Does not use incoming ECX.
// 0x000b9a60
DWORD __stdcall ModelSaveChunk(const CModelFileChunk* chunk, const char* filename);
// Other model editing/writing paths remain under recovery.
// 0x000b6ad0
void GameParseStreamData(const void* data, DWORD length, void* destination);

#endif // MODELFILE_H
