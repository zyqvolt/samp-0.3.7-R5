#ifndef NETSTATS_H
#define NETSTATS_H

#include <stddef.h>
#include <windows.h>

#include <static_assert.h>

struct IDirect3DDevice9;
class CNetStats
{
public:
    DWORD lastTotalSent, lastTotalReceived, lastUpdateTick, uploadRate, downloadRate;
    IDirect3DDevice9* device;
    // 0x00060d40
    CNetStats(IDirect3DDevice9* device);
    // 0x00060d70
    void Draw();
};
STATIC_ASSERT(sizeof(CNetStats) == 24);
STATIC_ASSERT(offsetof(CNetStats, lastUpdateTick) == 8);
// Native buffers have unsafe writes/concatenations; overflow adjacency is unproven.
// R5 address to verify
extern char g_netStatsLine[1024];
// R5 address to verify
extern char g_netStatsScratch[16384];
// R5 address to verify
extern char g_netStatsDisplay[16384];
// R5 address to verify
extern DWORD g_netStatsShotCompMode;
// 0x000e98ac
// 0x000e9820
extern const char g_netStatsModelsFormat[140];
// 0x000e9804
// 0x000e97ec
// 0x000e97bc
// 0x000e9794
// 0x000e977c

#endif // NETSTATS_H
