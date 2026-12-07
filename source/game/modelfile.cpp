#include "game/modelfile.h"

#include "game/custommodels.h"
#include "game/util.h"

#include <Alloc.h>
#include <LzmaEnc.h>
#include <LzmaLib.h>

#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>
// R5 address to verify
BYTE g_modelLzmaProperties[5] = {0x5d, 0, 0, 1, 0};
// 0x000e5c6c
// 0x000e5c30
// 0x000e5ddc
// 0x000e5d98
// R5 address to verify
// R5 address to verify
// 0x000e5814
extern const float g_textDrawHalf;

// R5 address to verify
int CModelGeometry::GetVertexCount()
{
    return vertexCount;
}

// R5 address to verify
BYTE CModelGeometry::HasVertexColors()
{
    return hasColors;
}

// R5 address to verify
void* CModelGeometry::GetVertexColors()
{
    return colors;
}

#pragma auto_inline(off)
// 0x000bab10
void __cdecl ModelLightVertexColor(BYTE* out, const BYTE* color, const ModelVector* normal, const ModelVector* light, float minimum, float maximum)
{
    if (light->x == 0.0f && light->y == 0.0f && light->z == 0.0f)
    {
        out[0] = color[0];
        out[1] = color[1];
        out[2] = color[2];
        return;
    }
    float intensity = ModelVectorDot(normal, light) > 0.0f ? ModelVectorDot(normal, light) : 0.0f;
    if (intensity > maximum)
        intensity = maximum;
    if (intensity < minimum)
        intensity = minimum;
    out[0] = (BYTE)(color[0] * intensity);
    out[1] = (BYTE)(color[1] * intensity);
    out[2] = (BYTE)(color[2] * intensity);
}
#pragma auto_inline(on)

// 0x000bac10
void CModelGeometry::ComputeNormals()
{
    ModelVector normal, second, first;
    for (int i = 0; i != triangleCount; ++i)
    {
        ModelVector* vertex0 = (ModelVector*)vertices + ((ModelGeometryTriangle*)triangles)[i].first;
        ModelVector* vertex1 = (ModelVector*)vertices + ((ModelGeometryTriangle*)triangles)[i].second;
        ModelVector* vertex2 = (ModelVector*)vertices + ((ModelGeometryTriangle*)triangles)[i].third;
        ModelVectorSubtract(&first, vertex0, vertex1);
        ModelVectorSubtract(&second, vertex2, vertex1);
        ModelVectorCross(&normal, &first, &second);
        ModelVectorAdd((ModelVector*)normals + ((ModelGeometryTriangle*)triangles)[i].first, (ModelVector*)normals + ((ModelGeometryTriangle*)triangles)[i].first, &normal);
        ModelVectorAdd((ModelVector*)normals + ((ModelGeometryTriangle*)triangles)[i].second, (ModelVector*)normals + ((ModelGeometryTriangle*)triangles)[i].second, &normal);
        ModelVectorAdd((ModelVector*)normals + ((ModelGeometryTriangle*)triangles)[i].third, (ModelVector*)normals + ((ModelGeometryTriangle*)triangles)[i].third, &normal);
    }
    for (int j = 0; j != vertexCount; ++j)
        ModelVectorNormalize((ModelVector*)normals + j, (ModelVector*)normals + j);
}

// 0x000bad20
DWORD CModelGeometry::GenerateNormals()
{
    if (flags & 0x10 || hasNormals || normals)
        return 0;
    flags |= 0x10;
    hasNormals = 1;
    normals = calloc(vertexCount, 12);
    ComputeNormals();
    return 1;
}

// 0x000bad70
DWORD CModelGeometry::SetRepeatedVertexColors(const BYTE* first, const BYTE* second, const ModelVector* firstLight, const ModelVector* secondLight,
                                              float minimum, float maximum)
{
    modified = 1;
    flags = (WORD)((flags & 0xffdf) | 8);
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
    hasColors = 1;
    hasSecondaryColors = 1;
    colors = calloc(vertexCount, 4);
    secondaryColors = calloc(vertexCount, 4);
    for (DWORD i = 0; i != (DWORD)vertexCount; ++i)
    {
        ((ModelColor*)colors)[i].r = first[0];
        ((ModelColor*)colors)[i].g = first[1];
        ((ModelColor*)colors)[i].b = first[2];
        ((ModelColor*)colors)[i].a = first[3];
        if (hasNormals && firstLight)
        {
            ModelVector normal;
            normal.x = ((ModelVector*)normals)[i].x;
            normal.y = ((ModelVector*)normals)[i].y;
            normal.z = ((ModelVector*)normals)[i].z;
            ModelLightVertexColor((BYTE*)&((ModelColor*)colors)[i], first, &normal, firstLight, minimum, maximum);
        }
    }
    for (DWORD j = 0; j != (DWORD)vertexCount; ++j)
    {
        ((ModelColor*)secondaryColors)[j].r = second[0];
        ((ModelColor*)secondaryColors)[j].g = second[1];
        ((ModelColor*)secondaryColors)[j].b = second[2];
        ((ModelColor*)secondaryColors)[j].a = second[3];
        if (hasNormals && secondLight)
        {
            ModelVector normal;
            normal.x = ((ModelVector*)normals)[j].x;
            normal.y = ((ModelVector*)normals)[j].y;
            normal.z = ((ModelVector*)normals)[j].z;
            ModelLightVertexColor((BYTE*)&((ModelColor*)secondaryColors)[j], second, &normal, secondLight, minimum, maximum);
        }
    }
    return 1;
}

// R5 address to verify
bool CDffFile::IsModified()
{
    DWORD count = geometries.count;
    for (DWORD i = 0; i != count; ++i)
        if (geometries.Get(i)->IsModified())
            return true;
    return false;
}

// 0x000bb040
__declspec(noinline) DWORD CModelGeometry::AppendChunk(CModelFileChunk* parent, const CModelFileChunk* child)
{
    if (!parent || !child)
        return 0;
    parent->stream.Write(child, 12);
    parent->stream.Write(child->stream.data, child->stream.length);
    parent->length += child->stream.length + 12;
    return 1;
}

// 0x000ba850
int CModelFileStream::Compress()
{
    BYTE properties[5];
    DWORD propertySize = 5;
    DWORD inputLength = length;
    scratchLength = inputLength;
    if (compressed)
        return -1;
    scratch = (BYTE*)malloc(inputLength);
    int result = LzmaCompress(scratch, (size_t*)&scratchLength, data, inputLength, properties, (size_t*)&propertySize, 1, 0x10000, 3, 0, 2, 32, 1);
    if (!result)
    {
        if (owned)
            free(data);
        data = scratch;
        owned = 1;
        length = scratchLength;
        compressed = 1;
    }
    else
    {
        free(scratch);
        compressed = 0;
    }
    return result;
}

// 0x000ba900
int CModelFileStream::Decompress(DWORD outputLength)
{
    if (!compressed)
        return -1;
    scratch = (BYTE*)malloc(outputLength);
    int result = LzmaUncompress(scratch, (size_t*)&outputLength, data, (SizeT*)&length, g_modelLzmaProperties, 5);
    if (!result)
    {
        if (owned)
            free(data);
        const DWORD decodedLength = outputLength;
        owned = 1;
        data = scratch;
        length = decodedLength;
        compressed = 0;
    }
    else
    {
        free(scratch);
        compressed = 1;
    }
    return result;
}

// 0x000ba660
DWORD CModelFileStream::WriteFileChunks(FILE* file)
{
    BYTE* buffer = data;
    DWORD offset = 0;
    while (offset < length)
    {
        DWORD next = offset + 1024;
        if (next < length)
        {
            fwrite(buffer + offset, 1, 1024, file);
            offset = next;
        }
        else
        {
            fwrite(buffer + offset, 1, length - offset, file);
            offset = length;
        }
    }
    return length;
}

// 0x000ba6c0
DWORD CModelFileStream::SaveFile(const char* filename)
{
    FILE* file = fopen(filename, "wb");
    if (!file)
        return 0;
    WriteFileChunks(file);
    fclose(file);
    return length;
}

// R5 address to verify
DWORD CModelFileStream::SaveHandle(FILE* file)
{
    return WriteFileChunks(file);
}

// 0x000ba710
bool CModelFileStream::CopyBuffer()
{
    BYTE* copy = (BYTE*)malloc(length);
    if (!copy)
        return false;
    memcpy(copy, data, length);
    data = copy;
    owned = 1;
    return true;
}

// 0x000ba750
DWORD CModelFileStream::Write(const void* input, DWORD count)
{
    if (position + count > length)
    {
        if (!owned)
            CopyBuffer();
        DWORD extra = count - length + position;
        data = (BYTE*)realloc(data, length + extra);
        length += extra;
    }
    memcpy(data + position, input, count);
    position += count;
    return count;
}

// 0x000ba7d0
DWORD CModelFileStream::Read(void* output, DWORD count)
{
    memset(output, 0, count);
    if (position + count > length)
        count = length - position;
    if (count <= 0)
        return 0;
    memcpy(output, data + position, count);
    DWORD next = position + count;
    if (next < length)
        position = next;
    else
    {
        position = length;
        ended = 1;
    }
    return count;
}

// 0x000ba990
DWORD CModelFileStream::LoadFile(const char* filename)
{
    BYTE buffer[2048];
    position = 0;
    if (owned && data)
    {
        free(data);
        data = 0;
    }
    FILE* file = fopen(filename, "rb");
    if (!file)
        return 0;
    owned = 1;
    data = (BYTE*)malloc(1);
    length = 1;
    // Native loops on the VC7 FILE EOF bit, without a separate ferror escape.
    while (!(*(BYTE*)((BYTE*)file + 0xc) & 0x10))
    {
        DWORD count = (DWORD)fread(buffer, 1, 2048, file);
        Write(buffer, count);
    }
    fclose(file);
    position = 0;
    ended = 0;
    return length;
}

// 0x000baa50
DWORD CModelFileStream::WriteInt(int value)
{
    return Write(&value, 4);
}

// Equivalent native forwarding entry at RVA 0x000b9590; original duplicate identity unknown.
// R5 address to verify
DWORD CModelFileStream::WriteWord(WORD value)
{
    return Write(&value, 2);
}

// R5 address to verify
BYTE* CModelFileStream::Current()
{
    return data + position;
}

// R5 address to verify
DWORD CModelFileStream::Remaining()
{
    return length - position;
}

// R5 address to verify
DWORD CModelFileChunk::GetType()
{
    return type;
}

// R5 address to verify
DWORD CModelFileChunk::GetLength()
{
    return length;
}

// R5 address to verify
DWORD CTxdFile::GetTextureCount()
{
    return textureCount;
}

// R5 address to verify
DWORD CTxdFile::GetError()
{
    return error;
}

// Keeps the first error code.
// 0x000bc330
void CTxdFile::SetError(DWORD value)
{
    if (!error)
        error = value;
}

// 0x000bc340
CModelFileChunk* CTxdFile::ReadChunk(CModelFileStream* input)
{
    if (!input->length)
        return 0;
    else if (input->ended)
        return 0;
    CModelFileChunk* chunk = new CModelFileChunk;
    DWORD word = 0;
    input->Read(&word, 4);
    chunk->type = word;
    word = 0;
    input->Read(&word, 4);
    chunk->length = word;
    word = 0;
    input->Read(&word, 2);
    chunk->build = (WORD)word;
    word = 0;
    input->Read(&word, 2);
    chunk->version = (WORD)word;
    chunk->SetBuffer(input->data + input->position, chunk->length);
    DWORD next = chunk->length + input->position;
    if (next < input->length)
        input->position = next;
    else
    {
        input->position = input->length;
        input->ended = 1;
    }
    return chunk;
}

// 0x000bc450
DWORD CTxdFile::ReadStructure(CModelFileChunk* chunk)
{
    if (!structure)
    {
        structure = chunk;
        DWORD count = 0;
        chunk->stream.Read(&count, 2);
        textureCount = (WORD)count;
        return 1;
    }
    return 0;
}

// 0x000bc490
DWORD CTxdFile::ReadTexture(CModelFileChunk* chunk)
{
    DWORD header[3];
    CModelFileStream* input = &chunk->stream;
    input->Read(header, 12);
    if (header[0] != 1)
        return 0;
    __declspec(align(8)) BYTE descriptor[88];
    memset(descriptor, 0, sizeof(descriptor));
    DWORD* descriptorWords = (DWORD*)descriptor;
    DWORD value = 0;
    input->Read(&value, 4);
    descriptorWords[0] = value;
    if (value != 8 && value != 9)
    {
        SetError(0xd2f6);
        return 0;
    }
    value = 0;
    input->Read(&value, 4);
    descriptorWords[1] = value;
    char name[65], mask[65];
    memset(name, 0, sizeof(name));
    memset(mask, 0, sizeof(mask));
    input->Read(name, 32);
    if (strlen(name) > 31)
    {
        SetError(0xd2f5);
        return 0;
    }
    strncpy((char*)descriptor + 8, name, 31);
    input->Read(mask, 32);
    if (strlen(mask) > 31)
    {
        SetError(0xd2f5);
        return 0;
    }
    strncpy((char*)descriptor + 40, mask, 31);
    value = 0;
    input->Read(&value, 4);
    descriptorWords[18] = value;
    value = 0;
    input->Read(&value, 4);
    descriptorWords[19] = value;
    value = 0;
    input->Read(&value, 2);
    WORD* dimensions = (WORD*)(descriptor + 80);
    dimensions[0] = (WORD)value;
    value = 0;
    input->Read(&value, 2);
    dimensions[1] = (WORD)value;
    if (*(volatile WORD*)&dimensions[0] > 2048 || (WORD)value > 2048)
    {
        SetError(0xd2f7);
        return 0;
    }
    BYTE* flags = descriptor + 84;
    flags[0] = input->ReadByte();
    flags[1] = input->ReadByte();
    flags[2] = input->ReadByte();
    input->ReadByte();
    ++parsedCount;
    return 1;
}

// 0x000bc6b0
DWORD CTxdFile::ReadChildren(CModelFileChunk* parent)
{
    CModelFileStream* input = &parent->stream;
    CModelFileChunk* chunk = ReadChunk(input);
    while (chunk)
    {
        switch (chunk->type)
        {
        case 0x15:
            if (!ReadTexture(chunk))
            {
                delete chunk;
                SetError(0xd2f2);
                return 0;
            }
            break;
        case 1:
        {
            DWORD (CTxdFile::*readStructure)(CModelFileChunk*) = &CTxdFile::ReadStructure;
            if ((this->*readStructure)(chunk))
                break;
            // Fall through to release an unretained chunk.
        }
        default:
            delete chunk;
            break;
        }
        chunk = ReadChunk(input);
    }
    return 1;
}

// 0x000bc740
DWORD CTxdFile::LoadFile(const char* filename)
{
    if (!stream.LoadFile(filename))
        return 0xffffffff;
    fileLength = stream.length;
    root = ReadChunk(&stream);
    if (root)
    {
        if (root->type == 0x16)
        {
            ReadChildren(root);
            if (textureCount != parsedCount)
            {
                SetError(0xd2f2);
                return 0;
            }
        }
        else
        {
            SetError(54000);
            return 0;
        }
    }
    return 1;
}


// 0x000b9740
DWORD CDffFile::StoreFrames(CModelFileChunk* chunk)
{
    if (!frames)
    {
        frames = chunk;
        return 1;
    }
    return 0;
}

// 0x000b9760
DWORD CDffFile::StoreGeometryList(CModelFileChunk* chunk)
{
    if (!geometryList)
    {
        geometryList = chunk;
        return 1;
    }
    return 0;
}

// 0x000b9780
DWORD CDffFile::StoreAtomic(CModelFileChunk* chunk)
{
    if (!atomic)
    {
        atomic = chunk;
        return 1;
    }
    return 0;
}

// 0x000b97a0
DWORD CDffFile::StoreStructure(CModelFileChunk* chunk)
{
    if (!structure)
    {
        structure = chunk;
        return 1;
    }
    return 0;
}

// 0x000b97c0
DWORD CDffFile::StoreExtension(CModelFileChunk* chunk)
{
    if (!extension)
    {
        extension = chunk;
        return 1;
    }
    return 0;
}

// 0x000b97e0
DWORD CDffFile::ReadChildren(CModelFileChunk* parent)
{
    CModelFileStream* input = &parent->stream;
    CModelFileChunk* chunk = ReadChunk(input);
    while (chunk)
    {
        switch (chunk->type)
        {
        case 1:
        {
            DWORD (CDffFile::*store)(CModelFileChunk*) = &CDffFile::StoreStructure;
            if (!(this->*store)(chunk))
                delete chunk;
            break;
        }
        default:
            delete chunk;
            break;
        case 14:
        {
            DWORD (CDffFile::*store)(CModelFileChunk*) = &CDffFile::StoreFrames;
            if (!(this->*store)(chunk))
            {
                delete chunk;
                SetError(0xabf0);
                return 0;
            }
            break;
        }
        case 26:
        {
            DWORD (CDffFile::*store)(CModelFileChunk*) = &CDffFile::StoreGeometryList;
            if (!(this->*store)(chunk))
            {
                delete chunk;
                SetError(0xabef);
                return 0;
            }
            break;
        }
        case 3:
        {
            DWORD (CDffFile::*store)(CModelFileChunk*) = &CDffFile::StoreExtension;
            if (!(this->*store)(chunk))
                delete chunk;
            break;
        }
        case 20:
        {
            DWORD (CDffFile::*store)(CModelFileChunk*) = &CDffFile::StoreAtomic;
            if (!(this->*store)(chunk))
            {
                delete chunk;
                SetError(0xabf1);
                return 0;
            }
            break;
        }
        }
        chunk = ReadChunk(input);
    }
    return 1;
}

// 0x000b9920
DWORD CDffFile::LoadFile(const char* filename)
{
    if (!stream.LoadFile(filename))
        return 0xffffffff;
    fileLength = stream.length;
    root = ReadChunk(&stream);
    if (root)
    {
        if (root->type == 0x2b)
        {
            delete root;
            root = 0;
            root = ReadChunk(&stream);
        }
        // Native does not recheck root after skipping the leading chunk.
        if (root->type == 0x10)
        {
            if (!ReadChildren(root))
                return 0;
            if (extension && extension->length > 0)
            {
                CModelFileChunk* chunk = ReadChunk(&extension->stream);
                if (chunk && chunk->type == 0x253f2ff)
                    hasCollision = 1;
                // The collision probe chunk is deliberately not deleted by native.
            }
        }
        else
        {
            if (!error)
                error = 44000;
            return 0;
        }
    }
    return 1;
}

// R5 address to verify
DWORD CDffFile::LoadCollisionFile(const char* filename)
{
    if (!stream.LoadFile(filename))
        return 0xffffffff;
    fileLength = stream.length;
    root = ReadChunk(&stream);
    if (root && root->type == 0x10)
    {
        ReadChildren(root);
        if (extension && extension->length > 0)
        {
            CModelFileChunk* chunk = ReadChunk(&extension->stream);
            if (chunk && chunk->type == 0x253f2ff)
                hasCollision = 1;
        }
    }
    return 1;
}

// 0x000b9f60
DWORD CDffFile::VerifyFrameExtension(CModelFileChunk* chunk)
{
    while (!chunk->stream.ended)
    {
        DWORD header[3];
        chunk->stream.Read(header, 12);
        if (header[0] == 0x11e)
            chunk->stream.Skip(header[1]);
        else if (header[0] == 0x253f2fe)
        {
            if (header[1] >= 24)
                return 0;
            chunk->stream.Skip(header[1]);
        }
        else
            chunk->stream.Skip(header[1]);
    }
    return 1;
}

// 0x000b9ff0
DWORD CDffFile::ReadFrames()
{
    if (!frames)
        return 0;
    CModelFileChunk* frameList = frames;
    frameList->stream.position = 0;
    frameList->stream.ended = 0;
    DWORD header[3];
    frames->stream.Read(header, 12);
    if (header[0] != 1)
    {
        if (!error)
            error = 0xabe7;
        detail = 1;
        return 0;
    }
    DWORD count = 0;
    frames->stream.Read(&count, 4);
    if (count >= 256)
    {
        if (!error)
            error = 0xabec;
        detail = count;
        return 0;
    }
    frameData = calloc(count, 56);
    frames->stream.Read(frameData, count * 56);
    CModelFileChunk* chunk = ReadChunk(&frames->stream);
    while (chunk)
    {
        if (chunk->type == 3 && chunk->length > 0 && !VerifyFrameExtension(chunk))
        {
            delete chunk;
            if (!error)
                error = 0xabee;
            return 0;
        }
        delete chunk;
        chunk = ReadChunk(&frames->stream);
    }
    return 1;
}

// 0x000b9630
CModelFileChunk* CDffFile::ReadChunk(CModelFileStream* input)
{
    if (!input->length)
        return 0;
    else if (input->ended)
        return 0;
    CModelFileChunk* chunk = new CModelFileChunk;
    DWORD word = 0;
    input->Read(&word, 4);
    chunk->type = word;
    word = 0;
    input->Read(&word, 4);
    chunk->length = word;
    word = 0;
    input->Read(&word, 2);
    chunk->build = (WORD)word;
    word = 0;
    input->Read(&word, 2);
    chunk->version = (WORD)word;
    chunk->SetBuffer(input->data + input->position, chunk->length);
    DWORD next = chunk->length + input->position;
    if (next < input->length)
        input->position = next;
    else
    {
        input->position = input->length;
        input->ended = 1;
    }
    return chunk;
}

// inline
CModelGeometry* CModelGeometryArray::Get(DWORD index)
{
    if (index >= count)
        return 0;
    return items[index];
}

// inline
DWORD CModelGeometryArray::GetCount()
{
    return count;
}

// inline
void* CModelMaterialArray::Get(DWORD index)
{
    if (index >= count)
        return 0;
    return items[index];
}

// inline
DWORD CModelMaterialArray::GetCount()
{
    return count;
}

// inline
BYTE* CModelMeshArray::Get(DWORD index)
{
    if (index >= count)
        return 0;
    return items[index];
}

// inline
DWORD CModelMeshArray::GetCount()
{
    return count;
}

// R5 address to verify
void CModelGeometryArray::Clear()
{
    Resize(0);
}

// R5 address to verify
void CModelMaterialArray::Clear()
{
    Resize(0);
}

// R5 address to verify
void CModelMeshArray::Clear()
{
    Resize(0);
}

// R5 address to verify
DWORD CModelGeometryArray::Insert(CModelGeometry* geometry)
{
    DWORD previous = count, index = 0;
    if (previous)
    {
        CModelGeometry** entries = items;
        CModelGeometry** slot = entries;
        do
        {
            if (!*slot)
            {
                if ((LONG)index >= 0)
                {
                    entries[index] = geometry;
                    return index;
                }
                break;
            }
            ++index;
            ++slot;
        }
        while (index != previous);
    }
    if (!Resize(previous + 1))
        return 0xffffffff;
    items[previous] = geometry;
    return previous;
}

// 0x000ba340
CModelGeometry::CModelGeometry()
{
    error = 0;
    detail = 0;
    flags = 0;
    textureSets = 0;
    triangleCount = 0;
    vertexCount = 0;
    morphCount = 0;
    hasColors = 0;
    colors = 0;
    hasSecondaryColors = 0;
    secondaryColors = 0;
    uv = 0;
    triangles = 0;
    memset((BYTE*)this + offsetof(CModelGeometry, sphere), 0, offsetof(CModelGeometry, material) - offsetof(CModelGeometry, sphere));
    materialCount = 0;
    hasBinMesh = 0;
    binMeshFlags = 0;
    binMeshCount = 0;
    binMeshIndexCount = 0;
    modified = 0;
    modifiedOther = 0;
    memset(opaque75, 0, 44);
    material = 0;
    extension = 0;
}

// R5 address to verify
bool CModelGeometry::IsModified()
{
    if (modified || modifiedOther)
        return true;
    return false;
}

// R5 address to verify
DWORD CModelGeometry::GetError()
{
    return error;
}

// R5 address to verify
DWORD CModelGeometry::GetDetail()
{
    return detail;
}

// R5 address to verify
void CModelGeometry::SetError(DWORD value)
{
    if (!error)
        error = value;
}

// R5 address to verify
void CModelGeometry::SetDetail(DWORD value)
{
    detail = value;
}

// 0x000baf30
CModelFileChunk* CModelGeometry::ReadChunk(CModelFileStream* input)
{
    if (!input->length)
        return 0;
    else if (input->ended)
        return 0;
    CModelFileChunk* chunk = new CModelFileChunk;
    DWORD word = 0;
    input->Read(&word, 4);
    chunk->type = word;
    word = 0;
    input->Read(&word, 4);
    chunk->length = word;
    word = 0;
    input->Read(&word, 2);
    chunk->build = (WORD)word;
    word = 0;
    input->Read(&word, 2);
    chunk->version = (WORD)word;
    chunk->SetBuffer(input->data + input->position, chunk->length);
    DWORD next = chunk->length + input->position;
    if (next < input->length)
        input->position = next;
    else
    {
        input->position = input->length;
        input->ended = 1;
    }
    return chunk;
}

// 0x000bb6e0
DWORD CModelMaterialArray::Insert(void* entry)
{
    DWORD previous = count, index = 0;
    if (previous)
    {
        void** entries = items;
        void** slot = entries;
        do
        {
            if (!*slot)
            {
                if ((LONG)index >= 0)
                {
                    entries[index] = entry;
                    return index;
                }
                break;
            }
            ++index;
            ++slot;
        }
        while (index != previous);
    }
    if (!Resize(previous + 1))
        return 0xffffffff;
    items[previous] = entry;
    return previous;
}

// 0x000bb740
DWORD CModelMeshArray::Insert(BYTE* entry)
{
    DWORD previous = count, index = 0;
    if (previous)
    {
        BYTE** entries = items;
        BYTE** slot = entries;
        do
        {
            if (!*slot)
            {
                if ((LONG)index >= 0)
                {
                    entries[index] = entry;
                    return index;
                }
                break;
            }
            ++index;
            ++slot;
        }
        while (index != previous);
    }
    if (!Resize(previous + 1))
        return 0xffffffff;
    items[previous] = entry;
    return previous;
}

// 0x000bbab0
bool CModelGeometry::ReadMaterial(CModelFileStream* input)
{
    CModelMaterialRecord* record = (CModelMaterialRecord*)calloc(1, 0xa4);
    struct
    {
        DWORD extension[3], string[3], plugin[3], structure[3], textureStructure[3], texture[3];
    } headers;
    input->Read(headers.structure, 12);
    if (headers.structure[0] == 1 && headers.structure[1] == 28)
    {
        record->values[0] = input->ReadDword();
        record->values[1] = input->ReadDword();
        record->values[2] = input->ReadDword();
        record->values[3] = input->ReadDword();
        *(float*)&record->values[4] = input->ReadFloat();
        *(float*)&record->values[5] = input->ReadFloat();
        *(float*)&record->values[6] = input->ReadFloat();
        if (record->values[3] > 2)
        {
            SetError(0xabe8);
            SetDetail(record->values[3]);
            free(record);
            return false;
        }
        for (DWORD i = 0; i != record->values[3]; ++i)
        {
            input->Read(headers.texture, 12);
            if (headers.texture[0] == 6)
            {
                input->Read(headers.textureStructure, 12);
                if (headers.textureStructure[0] == 1 && headers.textureStructure[1] == 4)
                {
                    record->textures[i].flags = input->ReadDword();
                    input->Read(headers.string, 12);
                    if (headers.string[0] == 2 && headers.string[1] <= 32)
                    {
                        input->Read(record->textures[i].name, headers.string[1]);
                        input->Read(headers.string, 12);
                        if (headers.string[0] == 2 && headers.string[1] <= 32)
                        {
                            input->Read(record->textures[i].mask, headers.string[1]);
                            input->Read(headers.extension, 12);
                            if (headers.extension[0] == 3)
                            {
                                if (headers.extension[1])
                                {
                                    DWORD (CModelFileStream::*skip)(DWORD) = &CModelFileStream::Skip;
                                    (input->*skip)(headers.extension[1]);
                                }
                            }
                            else if (headers.extension[1])
                            {
                                SetError(0xabe7);
                                SetDetail(7);
                                free(record);
                                return false;
                            }
                        }
                        else
                        {
                            SetError(0xabe7);
                            SetDetail(6);
                            free(record);
                            return false;
                        }
                    }
                    else
                    {
                        SetError(0xabe7);
                        SetDetail(5);
                        free(record);
                        return false;
                    }
                }
                else
                {
                    SetError(0xabe7);
                    SetDetail(4);
                    free(record);
                    return false;
                }
            }
        }
        input->Read(headers.extension, 12);
        if (headers.extension[0] == 3)
        {
            DWORD remaining = headers.extension[1];
            while (remaining)
            {
                input->Read(headers.plugin, 12);
                remaining -= 12;
                if (headers.plugin[0] == 0x253f2fc)
                {
                    input->Skip(headers.plugin[1]);
                    remaining -= headers.plugin[1];
                }
                else if (headers.plugin[0] == 0x253f2f6)
                {
                    input->Skip(headers.plugin[1]);
                    remaining -= headers.plugin[1];
                }
                else if (headers.plugin[0] == 0x120)
                {
                    input->Skip(headers.plugin[1]);
                    remaining -= headers.plugin[1];
                }
                else if (headers.plugin[0] == 0x135)
                {
                    input->Skip(headers.plugin[1]);
                    remaining -= headers.plugin[1];
                }
                else
                {
                    SetError(0xabe2);
                    SetDetail(headers.plugin[0]);
                    free(record);
                    return false;
                }
            }
            materials.Insert(record);
            return true;
        }
        else
        {
            SetError(0xabe7);
            SetDetail(8);
            free(record);
            return false;
        }
    }
    else
    {
        SetError(0xabe7);
        SetDetail(9);
        if (record) free(record);
        return false;
    }
}

// 0x000bbf20
bool CModelGeometry::ReadMaterials(CModelFileStream* input)
{
    material = ReadChunk(input);
    if (material->type == 8)
    {
        struct
        {
            DWORD structure[3];
            DWORD entry[3];
        } headers;
        material->stream.Read(headers.structure, 12);
        if (headers.structure[0] == 1)
        {
            DWORD count = 0;
            material->stream.Read(&count, 4);
            materialCount = (int)count;
            material->stream.Skip(headers.structure[1] - 4);
            if (materialCount <= 0 || materialCount >= 256)
            {
                if (!error)
                    error = 0xabe9;
                return false;
            }
            for (int i = 0; i < materialCount; ++i)
            {
                material->stream.Read(headers.entry, 12);
                if (headers.entry[0] == 7 && !ReadMaterial(&material->stream))
                {
                    if (!error)
                        error = 0xabe9;
                    return false;
                }
            }
        }
        return true;
    }
    if (!error)
        error = 0xabf3;
    return false;
}

// 0x000bb090
bool CModelGeometry::ReadSkin(CModelFileStream* input)
{
    if (vertexCount <= 0)
        return false;
    BYTE boneCount = 0;
    input->Read(&boneCount, 1);
    skin.boneCount = boneCount;
    DWORD word;
    BYTE& value = reinterpret_cast<BYTE&>(word);
    value = 0;
    input->Read(&value, 1);
    skin.usedBoneCount = value;
    value = 0;
    input->Read(&value, 1);
    skin.maxWeights = value;
    value = 0;
    input->Read(&value, 1);
    skin.unknown3 = value;
    if (skin.boneCount >= 64 || skin.usedBoneCount > skin.boneCount)
        return false;
    skin.usedBones = calloc(skin.usedBoneCount, 1);
    input->Read(skin.usedBones, skin.usedBoneCount);
    skin.indices = calloc(vertexCount, 4);
    input->Read(skin.indices, (DWORD)vertexCount * 4);
    skin.weights = calloc(vertexCount, 16);
    input->Read(skin.weights, (DWORD)vertexCount * 16);
    skin.matrices = calloc(skin.boneCount, 64);
    input->Read(skin.matrices, (DWORD)skin.boneCount * 64);
    word = 0;
    input->Read(&word, 4);
    skin.unknown14 = word;
    word = 0;
    input->Read(&word, 4);
    skin.unknown18 = word;
    word = 0;
    input->Read(&word, 4);
    skin.unknown1c = word;
    if (skin.unknown14 > 0 || skin.unknown18 > 0 || skin.unknown1c > 0)
        return false;
    return true;
}

// 0x000bb7a0
bool CModelGeometry::ReadExtensions(CModelFileStream* input)
{
    extension = ReadChunk(input);
    if (extension->type == 3)
    {
        while (extension->stream.Remaining() > 12)
        {
            DWORD header[3];
            extension->stream.Read(header, 12);
            const DWORD type = header[0];
            if (type == 0x50e)
            {
            hasBinMesh = 1;
            DWORD value = 0;
            extension->stream.Read(&value, 4);
            binMeshFlags = value;
            value = 0;
            extension->stream.Read(&value, 4);
            binMeshCount = value;
            value = 0;
            extension->stream.Read(&value, 4);
            binMeshIndexCount = value;
            if (binMeshCount >= 100000)
            {
                SetError(0xabe5);
                return false;
            }
            for (DWORD i = 0; i < binMeshCount; ++i)
            {
                BYTE* mesh = (BYTE*)calloc(1, 12);
                value = 0;
                extension->stream.Read(&value, 4);
                *(DWORD*)mesh = value;
                value = 0;
                extension->stream.Read(&value, 4);
                *(DWORD*)(mesh + 4) = value;
                void* indices = calloc(*(DWORD*)mesh, 4);
                *(void**)(mesh + 8) = indices;
                extension->stream.Read(indices, *(DWORD*)mesh * 4);
                meshes.Insert(mesh);
            }
            }
            else if (type == 0x253f2fd)
            {
                extension->stream.Skip(header[1]);
            }
            else if (type == 0x253f2f9)
            {
                if (((header[1] - 4) >> 2) == (DWORD)vertexCount)
                {
                    hasSecondaryColors = 1;
                    extension->stream.Skip(4);
                    secondaryColors = calloc(vertexCount, 4);
                    if (!secondaryColors || extension->stream.Remaining() < (DWORD)vertexCount * 4)
                    {
                        SetError(0xabe1);
                        detail = 0x253f2f9;
                        return false;
                    }
                    extension->stream.Read(secondaryColors, (DWORD)vertexCount * 4);
                }
            }
            else if (type == 0x116)
            {
            DWORD previous = extension->stream.position;
            if (!ReadSkin(&extension->stream) || header[1] != extension->stream.position - previous)
            {
                SetError(0xabe7);
                detail = 0x116;
                return false;
            }
            }
            else if (type == 0x105)
            {
                DWORD (CModelFileStream::*skip)(DWORD) = &CModelFileStream::Skip;
                (extension->stream.*skip)(header[1]);
            }
            else if (type == 0x253f2f8)
            {
                DWORD (CModelFileStream::*skip)(DWORD) = &CModelFileStream::Skip;
                (extension->stream.*skip)(header[1]);
            }
            else
            {
                SetError(0xabe2);
                detail = header[0];
                return false;
            }
        }
        return true;
    }
    SetError(0xabf2);
    detail = 0;
    return false;
}

// 0x000bc030
bool CModelGeometry::Read(CModelFileStream* input, WORD version)
{
    flags = input->ReadWord();
    textureSets = input->ReadWord();
    triangleCount = input->ReadDword();
    vertexCount = input->ReadDword();
    morphCount = input->ReadDword();
    if ((WORD)((version >> 6) + 0x300) < 0x340)
    {
        input->ReadDword();
        input->ReadDword();
        input->ReadDword();
    }
    if (input->ended)
    {
        SetError(0xabe1);
        return false;
    }
    if (triangleCount < 0 || triangleCount > 100000)
    {
        SetError(0xabe5);
        return false;
    }
    if (vertexCount < 0 || vertexCount > 200000)
    {
        SetError(0xabe4);
        return false;
    }
    if (flags & 8)
    {
        hasColors = 1;
        colors = calloc(vertexCount, 4);
        if (!colors || input->Remaining() < (DWORD)vertexCount * 4)
        {
            SetError(0xabe1);
            return false;
        }
        input->Read(colors, (DWORD)vertexCount * 4);
    }
    if (flags & 0x84)
    {
        uv = calloc(vertexCount, 8);
        if (!uv || input->Remaining() < (DWORD)vertexCount * 8)
        {
            SetError(0xabe1);
            return false;
        }
        input->Read(uv, (DWORD)vertexCount * 8);
    }
    triangles = calloc(triangleCount, 8);
    if (!triangles || input->Remaining() < (DWORD)triangleCount * 8)
    {
        SetError(0xabe1);
        return false;
    }
    input->Read(triangles, (DWORD)triangleCount * 8);
    if (input->ended)
    {
        SetError(0xabe1);
        return false;
    }
    input->Read(sphere, 16);
    hasVertices = input->ReadInt();
    hasNormals = input->ReadInt();
    if (hasVertices)
    {
        vertices = calloc(vertexCount, 12);
        if (!vertices || input->Remaining() < (DWORD)vertexCount * 12)
        {
            SetError(0xabe1);
            return false;
        }
        input->Read(vertices, (DWORD)vertexCount * 12);
    }
    if (flags & 0x10)
    {
        normals = calloc(vertexCount, 12);
        if (!normals || input->Remaining() < (DWORD)vertexCount * 12)
        {
            SetError(0xabe1);
            return false;
        }
        input->Read(normals, (DWORD)vertexCount * 12);
    }
    if (!ReadMaterials(input))
    {
        SetError(0xabea);
        return false;
    }
    if (!ReadExtensions(input))
    {
        SetError(0xabeb);
        return false;
    }
    return true;
}

// R5 address to verify
DWORD CDffFile::ReadGeometries()
{
    CModelFileChunk* list = geometryList;
    if (!list)
        return 0;
    list->stream.Reset();
    DWORD header[3];
    geometryList->stream.Read(header, 12);
    if (header[0] != 1 || header[1] != 4)
    {
        SetError(0xabe7);
        return 0;
    }
    const DWORD count = geometryList->stream.ReadDword();
    printf("[geometry:info] Geometry list contains %u geometries\n", count);
    if (count != 1)
    {
        printf("[geometry:error] Only a clump with 1 geometry is supported\n");
        SetError(0xabe6);
        return 0;
    }
    CModelFileChunk* chunk = ReadChunk(&geometryList->stream);
    if (chunk)
    {
        if (chunk->type == 15)
        {
            CModelFileStream* stream = &chunk->stream;
            stream->Read(header, 12);
            if (header[0] == 1)
            {
                CModelGeometry* geometry = new CModelGeometry;
                if (geometry->Read(stream, chunk->version))
                    geometries.Insert(geometry);
                else
                {
                    printf("[info] Read geometry failed error = %u\n", geometry->error);
                    SetError(geometry->GetError());
                    detail = geometry->GetDetail();
                    delete geometry;
                    return 0;
                }
            }
        }
        delete chunk;
    }
    return 1;
}

// R5 address to verify
WORD CModelFileStream::ReadWord()
{
    WORD value = 0;
    Read(&value, 2);
    return value;
}

// R5 address to verify
BYTE* CModelFileStream::GetBuffer()
{
    return data;
}

// R5 address to verify
DWORD CModelFileStream::GetLength()
{
    return length;
}

// R5 address to verify
void CModelFileChunk::UpdateLength()
{
    length = stream.length;
}

// R5 address to verify
void CDffFile::SetError(DWORD value)
{
    if (!error)
        error = value;
}

// R5 address to verify
void CDffFile::SetDetail(DWORD value)
{
    detail = value;
}

// 0x000b9e00
DWORD CDffFile::AppendChunk(CModelFileChunk* parent, const CModelFileChunk* child)
{
    if (!parent || !child)
        return 0;
    parent->stream.Write(child, 12);
    parent->stream.Write(child->stream.data, child->stream.length);
    parent->length += child->stream.length + 12;
    return 1;
}

// R5 address to verify
bool CModelGeometry::CopySecondaryColors(const CModelGeometry* other)
{
    if (!other->hasColors)
        return false;
    if (secondaryColors)
    {
        free(secondaryColors);
        secondaryColors = 0;
    }
    secondaryColors = calloc(vertexCount, 4);
    memcpy(secondaryColors, colors, (DWORD)vertexCount * 4);
    int count = other->vertexCount;
    if (count > vertexCount)
        count = vertexCount;
    memcpy(secondaryColors, other->colors, (DWORD)count * 4);
    hasSecondaryColors = 1;
    modified = 1;
    return true;
}

// 0x000bb230
CModelFileChunk* CModelGeometry::BuildStructure()
{
    CModelFileChunk* chunk = new CModelFileChunk;
    chunk->type = 1;
    WORD value16 = flags;
    chunk->stream.Write(&value16, sizeof(value16));
    value16 = textureSets;
    chunk->stream.Write(&value16, sizeof(value16));
    DWORD value = (DWORD)triangleCount;
    chunk->stream.Write(&value, 4);
    value = (DWORD)vertexCount;
    chunk->stream.Write(&value, 4);
    value = (DWORD)morphCount;
    chunk->stream.Write(&value, 4);
    if ((flags & 8) && hasColors)
        chunk->stream.Write(colors, (DWORD)vertexCount * 4);
    if (flags & 0x84)
        chunk->stream.Write(uv, (DWORD)vertexCount * 8);
    chunk->stream.Write(triangles, (DWORD)triangleCount * 8);
    chunk->stream.Write(sphere, 16);
    value = hasVertices;
    chunk->stream.Write(&value, 4);
    value = hasNormals;
    chunk->stream.Write(&value, 4);
    if (hasVertices && vertices)
        chunk->stream.Write(vertices, (DWORD)vertexCount * 12);
    if ((flags & 0x10) && normals)
        chunk->stream.Write(normals, (DWORD)vertexCount * 12);
    chunk->length = chunk->stream.length;
    return chunk;
}

// 0x000bb3c0
bool CModelGeometry::RemoveExtension(DWORD type)
{
    CModelFileChunk* replacement = new CModelFileChunk;
    replacement->type = 3;
    extension->stream.Reset();
    while (extension->stream.Remaining() >= 12)
    {
        DWORD header[3];
        extension->stream.Read(header, 12);
        if (header[0] != type)
        {
            replacement->stream.Write(header, 12);
            replacement->stream.Write(extension->stream.Current(), header[1]);
        }
        extension->stream.Skip(header[1]);
    }
    replacement->length = replacement->stream.length;
    if (extension)
    {
        delete extension;
        extension = 0;
    }
    extension = replacement;
    return true;
}

// 0x000bb570
CModelFileChunk* CModelGeometry::BuildChunk()
{
    CModelFileChunk* chunk = new CModelFileChunk;
    CModelFileChunk* structure = BuildStructure();
    chunk->type = 0xf;
    AppendChunk(chunk, structure);
    if (structure)
        delete structure;
    AppendChunk(chunk, material);
    if (secondaryColors)
    {
        CModelFileChunk* secondary = new CModelFileChunk;
        secondary->type = 0x253f2f9;
        DWORD marker = 0x37505050;
        secondary->stream.Write(&marker, 4);
        secondary->stream.Write(secondaryColors, (DWORD)vertexCount * 4);
        secondary->length = secondary->stream.length;
        RemoveExtension(0x253f2f9);
        AppendChunk(extension, secondary);
        delete secondary;
    }
    AppendChunk(chunk, extension);
    return chunk;
}

// 0x000ba180
bool CDffFile::RebuildGeometryList()
{
    if (geometries.count <= 0u)
        return false;
    CModelGeometry* geometry = geometries.Get(0);
    if (!geometry || !geometry->IsModified())
        return false;
    CModelFileChunk* replacement = new CModelFileChunk;
    CModelFileChunk* structure = new CModelFileChunk;
    replacement->type = 0x1a;
    structure->type = 1;
    DWORD count = 1;
    structure->stream.Write(&count, 4);
    structure->length = structure->stream.length;
    CModelFileChunk* body = geometry->BuildChunk();
    AppendChunk(replacement, structure);
    AppendChunk(replacement, body);
    delete structure;
    if (body)
        delete body;
    if (geometryList)
    {
        delete geometryList;
        geometryList = 0;
    }
    geometryList = replacement;
    return true;
}

// R5 address to verify
int CModelFileStream::ReadInt()
{
    int value = 0;
    Read(&value, 4);
    return value;
}

// 0x000b8b80
DWORD CModelFileStream::GetPosition()
{
    return position;
}

extern "C" __int64 __cdecl _ftol2();

