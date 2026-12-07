#include "game/custommodels.h"
#include <NetworkTypes.h>

#include "game/game.h"
#include "game/textdraw.h"
#include "game/util.h"
#include "main.h"

#include <stdio.h>
#include <string.h>

// 0x000b2b90
BOOL GameLoadTextureDictionary(const char* name, const char* filename, BYTE fromSamp)
{
    char directory[65], path[129];
    if (fromSamp)
        strcpy(directory, "SAMP\\");
    else
        strcpy(directory, "models\\txd");
    int index = GameTxdFind(name);
    if (index != -1)
        return TRUE;
    index = GameTxdAdd(name);
    sprintf(path, "%s\\%s.txd", directory, filename);
    if (ClientPathExists(path))
    {
        GameTxdLoad(index, path);
        GameTxdAddRef(index);
        return TRUE;
    }
    return FALSE;
}

// 0x000b38a0
int GameTxdAdd(const char* name)
{
    int result;
    // clang-format off
    __asm {
        push name
        mov edx,0x731c80
        call edx
        pop edx
        mov result,eax
    }
    // clang-format on
    return result;
}

// 0x000b38c0
DWORD GameTxdLoad(int index, const char* path)
{
    BYTE result = 0;
    // Native supplies EAX=0 and takes only the backend AL result.
    // clang-format off
    __asm {
        xor eax,eax
        push path
        push index
        mov edx,0x7320b0
        call edx
        mov result,al
        pop edx
        pop edx
    }
    // clang-format on
    return result;
}

