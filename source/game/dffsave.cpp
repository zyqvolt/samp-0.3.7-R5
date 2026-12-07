#include "game/modelfile.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 0x000b9150
DWORD CModelCollisionFile::SaveFile(const char* filename, const char* modelName)
{
    CModelFileStream output;
    BYTE* state = nativeState;
    strncpy((char*)state + 8, modelName, 20);
    SetInitialHeaderSize();
    output.Write(state, 0x78);
    DWORD total = *(DWORD*)(state + 0x84);
    if (total)
    {
        DWORD offset = output.position - 4;
        *(WORD*)(state + 0x48) = (WORD)total;
        for (DWORD i = 0; i != total; ++i)
            if (((CModelCollisionSphereArray*)(state + 0x80))->Get(i))
                output.Write(((CModelCollisionSphereArray*)(state + 0x80))->Get(i), 20);
        *(DWORD*)(state + 4) += output.position - offset - 4;
        *(DWORD*)(state + 0x54) = offset;
    }
    total = *(DWORD*)(state + 0x7c);
    if (total)
    {
        DWORD offset = output.position - 4;
        *(WORD*)(state + 0x4a) = (WORD)total;
        for (DWORD i = 0; i != total; ++i)
            if (((CModelCollisionBoxArray*)(state + 0x78))->Get(i))
                output.Write(((CModelCollisionBoxArray*)(state + 0x78))->Get(i), 28);
        *(DWORD*)(state + 4) += output.position - offset - 4;
        *(DWORD*)(state + 0x58) = offset;
    }
    if (*(DWORD*)(state + 0x9c))
    {
        DWORD offset = output.position;
        *(DWORD*)(state + 0x50) |= 8;
        output.Write(*(void**)(state + 0x98), *(DWORD*)(state + 0x9c) * 28);
        *(DWORD*)(state + 4) += output.position - offset;
        DWORD count = *(DWORD*)(state + 0x9c);
        output.Write(&count, 4);
        *(DWORD*)(state + 4) += 4;
    }
    if (*(DWORD*)(state + 0x8c))
    {
        DWORD offset = output.position - 4;
        *(WORD*)(state + 0x4c) = (WORD)*(DWORD*)(state + 0x8c);
        output.Write(*(void**)(state + 0x88), *(DWORD*)(state + 0x8c) * 8);
        *(DWORD*)(state + 4) += output.position - offset - 4;
        *(DWORD*)(state + 0x64) = offset;
    }
    if (*(DWORD*)(state + 0x94))
    {
        DWORD offset = output.position - 4;
        output.Write(*(void**)(state + 0x90), *(DWORD*)(state + 0x94) * 6);
        *(DWORD*)(state + 4) += output.position - offset - 4;
        *(DWORD*)(state + 0x60) = offset;
    }
    output.position = 0;
    output.ended = 0;
    output.Write(state, 0x78);
    output.SaveFile(filename);
    return 1;
}

// 0x000b9a60
DWORD __stdcall ModelSaveChunk(const CModelFileChunk* chunk, const char* filename)
{
    CModelFileStream output;
    output.Write(chunk, 12);
    output.Write(chunk->stream.data, chunk->stream.length);
    return output.SaveFile(filename);
}

// 0x000b9b00
DWORD CDffFile::SaveFile(const char* filename)
{
    CModelFileStream output;
    if (!root)
        return 0;
    DWORD length = geometryList->length + extension->length + frames->length + structure->length;
    root->length = length + atomic->length + 60;
    output.Write(root, 12);
    structure->length = 12;
    output.Write(structure, 12);
    structure->stream.Reset();
    {
        DWORD value = structure->stream.ReadDword();
        output.WriteDword(value);
    }
    output.WriteDword(0);
    output.WriteDword(0);
    output.Write(frames, 12);
    output.Write(frames->stream.data, frames->stream.length);
    output.Write(geometryList, 12);
    output.Write(geometryList->stream.data, geometryList->stream.length);
    output.Write(atomic, 12);
    output.Write(atomic->stream.data, atomic->stream.length);
    output.Write(extension, 12);
    output.Write(extension->stream.data, extension->stream.length);
    return output.SaveFile(filename);
}

// 0x000b9ce0
DWORD CDffFile::SaveCompressedFile(const char* filename)
{
    CModelFileStream output;
    if (!root)
        return 0;
    DWORD value = 0x504d4153;
    output.Write(&value, 4);
    output.WriteByte(1);
    value = root->stream.length;
    output.Write(&value, 4);
    root->stream.Compress();
    value = root->stream.length;
    output.Write(&value, 4);
    output.Write(root->stream.data, root->stream.length);
    return output.SaveFile(filename);
}

// 0x000b9e50
DWORD CDffFile::AppendCollisionFile(const char* filename)
{
    CModelFileChunk chunk;
    if (!root || !extension)
        return (DWORD)-1;
    if (!chunk.stream.LoadFile(filename))
        return (DWORD)-2;
    chunk.length = chunk.stream.length;
    chunk.type = 0x253f2ff;
    return AppendChunk(extension, &chunk);
}
