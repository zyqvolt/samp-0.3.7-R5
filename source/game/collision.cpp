#include "game/custommodels.h"

// 0x000b6850
void* __cdecl GameCreateCollisionModel()
{
    void* collision = 0;
    // clang-format off
    __asm {
        push 0x30
        mov edx,0x40fc30
        call edx
        mov collision,eax
        pop edx
        mov ecx,eax
        mov edx,0x40fb60
        call edx
    }
    // clang-format on
    return collision;
}

// 0x000b6880
BOOL __cdecl GameLoadCollisionData(const void* data, DWORD byteCount, void* collision)
{
    DWORD encoded = *((const DWORD*)data + 1);
    if (encoded > byteCount)
        return FALSE;
    encoded -= 0x18;
    data = (const BYTE*)data + 0x20;
    // clang-format off
    __asm {
        push 0
        push collision
        push encoded
        push data
        mov edx,0x537ce0
        call edx
        pop edx
        pop edx
        pop edx
        pop edx
    }
    // clang-format on
    return TRUE;
}
