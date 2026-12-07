#include "game/custommodels.h"
#include <NetworkTypes.h>

#include "game/game.h"
#include "game/util.h"
#include "main.h"

// 0x00117384
CVector g_rwPreviewAxes[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};

// 0x000b1dc0
void* GameRwStreamOpen(int streamType, int access, const void* data)
{
    DWORD target;
    void* result = 0;
    target = g_gameVersion == 1 ? 0x7ecef0 : 0x7ecf30;
    // clang-format off
    __asm {
        push data
        push access
        push streamType
        mov eax,target
        call eax
        mov result,eax
        pop eax
        pop eax
        pop eax
    }
    // clang-format on
    return result;
}

// 0x000b1e00
BOOL GameRwStreamClose(void* stream, void* data)
{
    DWORD target;
    BOOL result = 0;
    target = g_gameVersion == 1 ? 0x7ece20 : 0x7ece60;
    // clang-format off
    __asm {
        push data
        push stream
        mov eax,target
        call eax
        mov result,eax
        pop eax
        pop eax
    }
    // clang-format on
    return result;
}

// 0x000b1e80
BOOL GameRwFindChunk(void* stream, DWORD chunkType, DWORD* chunkLength, DWORD* version)
{
    DWORD target;
    BOOL result = 0;
    target = g_gameVersion == 1 ? 0x7ed2d0 : 0x7ed310;
    // clang-format off
    __asm {
        push version
        push chunkLength
        push chunkType
        push stream
        mov eax,target
        call eax
        mov result,eax
        pop eax
        pop eax
        pop eax
        pop eax
    }
    // clang-format on
    return result;
}

// 0x000b1ed0
void* GameRwReadClump(void* stream)
{
    DWORD target;
    void* result = 0;
    target = g_gameVersion == 1 ? 0x74b420 : 0x74b470;
    // clang-format off
    __asm {
        push stream
        mov eax,target
        call eax
        mov result,eax
        pop eax
    }
    // clang-format on
    return result;
}

// 0x000b1f10
void* GameLoadPedDff(const char* path)
{
    void* stream = GameRwStreamOpen(2, 1, path);
    if (stream)
    {
        // GTA SA virtual address, restored to the native fixed byte.
        UnFuck((void*)0x41b1d0, 1);
        *(BYTE*)0x41b1d0 = 0xc3;
        g_gameCustomStreamRead = true;
        if (GameRwFindChunk(stream, 0x10, 0, 0))
        {
            void* clump = GameRwReadClump(stream);
            GameRwStreamClose(stream, 0);
            *(BYTE*)0x41b1d0 = 0x64;
            g_gameCustomStreamRead = false;
            return clump;
        }
        GameRwStreamClose(stream, 0);
        *(BYTE*)0x41b1d0 = 0x64;
        g_gameCustomStreamRead = false;
    }
    return 0;
}

// 0x000b1fa0
DWORD GameLoadAtomicStream(void* stream, int model)
{
    DWORD result;
    // clang-format off
    __asm {
        push model
        push stream
        mov edx,0x5371f0
        call edx
        movzx edx,al
        mov result,edx
        pop edx
        pop edx
    }
    // clang-format on
    return result;
}

// 0x000b1fc0
BOOL GameLoadObjectDff(const char* path, int model)
{
    void* stream = GameRwStreamOpen(2, 1, path);
    if (!stream)
        return FALSE;
    UnFuck((void*)0x41b1d0, 1);
    *(BYTE*)0x41b1d0 = 0xc3;
    g_gameCustomStreamRead = true;
    DWORD loaded = GameLoadAtomicStream(stream, model);
    if (!loaded)
    {
        // Native failure leaves the stream open.
        *(BYTE*)0x41b1d0 = 0x64;
        *(BYTE*)&g_gameCustomStreamRead = (BYTE)loaded;
        return loaded;
    }
    GameRwStreamClose(stream, 0);
    GameSetModelField8(model, 0);
    *(BYTE*)0x41b1d0 = 0x64;
    g_gameCustomStreamRead = false;
    return TRUE;
}

