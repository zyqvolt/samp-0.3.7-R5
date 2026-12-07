#include "game/animation.h"
#include <NetworkTypes.h>

#include "runutil.h"

#include <stdio.h>
#include <string.h>
// 0x001039e8
char g_animationNames[1812][36] = {
#include "game/animation_names.inc"
};
// 0x00149318
DWORD g_animationKeys[1812];
// 0x0009cdf0
WORD GameFindAnimation(const char* library, const char* name)
{
    int index = 0;
    if (!library || !name)
        return 0xffff;
    if (strlen(library) + strlen(name) > 36)
        return 0xffff;
    char combined[40];
    sprintf(combined, "%s:%s", library, name);
    Util_strupr(combined);
    for (char (*entry)[36] = g_animationNames; entry != g_animationNames + 1812; ++entry, ++index)
        if (!strcmp(combined, *entry))
            return (WORD)(index + 1);
    return 0xffff;
}

// 0x0009ced0
char* GameGetAnimationName(short index)
{
    if (index > 1812 || index < 1)
        return 0;
    return g_animationNames[index - 1];
}

// 0x000b4480
__declspec(noinline) DWORD __stdcall GameAnimationKey(const char* name)
{
    DWORD key = 0;
    // clang-format off
    __asm {
        push name
        mov edx,0x53cf30
        call edx
        mov key,eax
        pop edx
    }
    // clang-format on
    return key;
}

// 0x0009cf00
void GameInitializeAnimationKeys()
{
    for (int i = 0; i != 1812; i++)
    {
        char library[32], name[32];
        memset(library, 0, sizeof(library));
        memset(name, 0, sizeof(name));
        char* separator = strchr(g_animationNames[i], ':');
        if (separator)
        {
            strncpy(library, g_animationNames[i], separator - g_animationNames[i]);
            const char* from = separator + 1;
            char* to = name;
            while ((*to++ = *from++) != 0)
            {
            }
            g_animationKeys[i] = GameAnimationKey(name);
        }
    }
}

// 0x0009cfd0
WORD GameFindAnimationByKey(DWORD key)
{
    for (int i = 0; i != 1812; i++)
        if (g_animationKeys[i] == key)
            return (WORD)(i + 1);
    return 0xffff;
}

// 0x000b4430
DWORD __stdcall GameGetAnimationGroupKey(int group, int animation)
{
    // GTA SA virtual address: 0x004d3a60, cdecl.
    BYTE* entry = 0;
    DWORD result = 0;
    // clang-format off
    _asm push animation
    _asm push group
    _asm mov edx, 0x4d3a60
    _asm call edx
    _asm mov entry, eax
    _asm pop edx
    _asm pop edx
    // clang-format on
    if (entry)
    {
        // clang-format off
        _asm mov edx, [eax+0x10]
        _asm mov eax, [edx]
        _asm mov result, eax
        // clang-format on
    }
    return result;
}
