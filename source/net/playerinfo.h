#ifndef PLAYERINFO_H
#define PLAYERINFO_H

#include <stddef.h>
#include <string>
#include <windows.h>

#include <static_assert.h>

class CRemotePlayer;
#pragma pack(push, 1)
class CPlayerInfo
{
public:
    // R5 address to verify
    int GetScore();
    // R5 address to verify
    DWORD GetPing();
    // Native VC7 string length is at info+24; no terminator scan.
    // R5 address to verify
    DWORD GetNameLength();
    // R5 address to verify
    const char* GetName();
    // R5 address to verify
    DWORD GetNpcFlag();
    // R5 address to verify
    void SetScore(int value);
    // R5 address to verify
    void SetPing(DWORD value);

    DWORD unknown00; // R5: not touched by the constructor
    int score;       // 0x04
    DWORD npc;       // 0x08
    DWORD ping;      // 0x0c
    CRemotePlayer* remote; // 0x10
    std::string name;      // 0x14
    CRemotePlayer* GetRemotePlayer() { return remote; }
    // R5 address to verify
    void SetName(const char* text);
    // 0x000141b0
    CPlayerInfo(const char* name, DWORD npc);
    // 0x00013f60
    ~CPlayerInfo();
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(std::string) == 28);
STATIC_ASSERT(offsetof(CPlayerInfo, name) == 0x14);
STATIC_ASSERT(sizeof(CPlayerInfo) == 0x30); // R5 allocates 0x30

#endif // PLAYERINFO_H
