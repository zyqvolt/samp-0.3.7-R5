#include "gui/netstats.h"

#include "game/debug.h"
#include "game/util.h"
#include "game/playerped.h"
#include "gui/gui.h"
#include "main.h"
#include "net/localplayer.h"
#include "net/netgame.h"
#include "net/playerpool.h"
#include "net/objectpool.h"
#include "net/vehiclepool.h"
#include "render/fontrender.h"

#include <RakClientInterface.h>
#include <RakNetStatistics.h>

#include <psapi.h>
#include <stdio.h>
#include <string.h>

#include <static_assert.h>

// R5 0x10125a60..0x1012de60
char g_netStatsLine[1024] = {0};
char g_netStatsScratch[16384] = {0};
char g_netStatsDisplay[16384] = {0};

// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// 0x000e98ac
// 0x000e9820 (inlined in CNetStats::Draw)
// 0x000e9804
// 0x000e97ec
// 0x000e97bc
// 0x000e9794
// 0x000e977c

// 0x00060d40
CNetStats::CNetStats(IDirect3DDevice9* value)
{
    lastUpdateTick = GetTickCount();
    lastTotalReceived = 0;
    lastTotalSent = 0;
    downloadRate = 0;
    uploadRate = 0;
    device = value;
}

// 0x00060d70
void CNetStats::Draw()
{
    if (!g_pNetGame)
        return;
    RakClientInterface* client = *(RakClientInterface**)g_pNetGame;
    if (!client || !client->IsConnected())
        return;
    RakNetStatisticsStruct* stats = (*(RakClientInterface**)g_pNetGame)->GetStatistics();
    if (GetTickCount() - lastUpdateTick > 1000)
    {
        lastUpdateTick = GetTickCount();
        downloadRate = (DWORD)(stats->bitsReceived >> 3) - lastTotalReceived;
        lastTotalReceived = (DWORD)(stats->bitsReceived >> 3);
        uploadRate = (DWORD)(stats->totalBitsSent >> 3) - lastTotalSent;
        lastTotalSent = (DWORD)(stats->totalBitsSent >> 3);
    }
    double down = downloadRate ? downloadRate * 0.0009765625f : 0.0f;
    double up = uploadRate ? uploadRate * 0.0009765625f : 0.0f;
    CNetGamePools* pools = ((CNetGame*)g_pNetGame)->pools;
    CLocalPlayer* local = pools->players->local;
    CPed* ped = local->m_state.ped;
    sprintf(g_netStatsDisplay, "Download Rate: %.2f KB/s\nUpload Rate: %.2f KB/s\n", down, up);
    BYTE modelCounts[212];
    memset(modelCounts, 0, sizeof(modelCounts));
    pools = ((CNetGame*)g_pNetGame)->pools;
    CVehiclePool* vehicles = pools->vehicles;
    CObjectPool* objects = pools->objects;
    DWORD vehicleCount = 0, uniqueModels = 0, objectCount = 0;
    if (objects)
        objectCount = objects->GetCount();
    if (vehicles)
    {
        int loadedModels = g_pGame->CountBackendVehicleModelRecords();
        for (int id = 0; id != 2000; id++)
        {
            if (vehicles->DoesExist(id))
            {
                ++vehicleCount;
                CVehicle* v1 = ((WORD)id < 2000 && vehicles->m_bNotEmpty[(WORD)id]) ? vehicles->m_pObjects[(WORD)id] : 0;
                if (v1->m_pGameVehicle)
                {
                    CVehicle* v2 = ((WORD)id < 2000 && vehicles->m_bNotEmpty[(WORD)id]) ? vehicles->m_pObjects[(WORD)id] : 0;
                    int model = *(WORD*)((BYTE*)v2->m_pGameVehicle + 0x22);
                    ++modelCounts[model - 400];
                }
            }
        }
        for (int model = 0; model != 212; model++)
            if (modelCounts[model])
                ++uniqueModels;
        char text[256];
        sprintf(text,
            "Vehicles: %u\nVehicle Models: %u\nVehicle Models Loaded: %u\nRWObjects: %u\nPedSlotsUsed: %u\nObjectSlotsUsed: %u\nShotCompMode: %u\nFreeIDEs: %u\n",
            vehicleCount,
            uniqueModels,
            loadedModels,
            g_pGame->GetRenderedBuildingCount(),
            g_pGame->CountUsedPlayerSlots(),
            objectCount,
            g_netStatsShotCompMode,
            GameCountEmptyBackendModelSlots());
        strcat(g_netStatsDisplay, text);
    }
    if (ped)
    {
        if (!ped->IsInVehicle())
            sprintf(g_netStatsScratch, "OnFoot Send Rate: %u\n", local->GetOnFootSendRate());
        else
            sprintf(g_netStatsScratch, "InCar Send Rate: %u\n", local->GetInCarSendRate());
        strcat(g_netStatsDisplay, g_netStatsScratch);
    }
    if (g_pGame)
    {
        DWORD used = g_pGame->GetUsedMemory();
        DWORD total = g_pGame->GetStreamingMemory();
        if (used && total)
            sprintf(g_netStatsScratch, "Streaming Mem: %uMB Total: %uMB System: %uMB\n", used >> 20, total >> 20, g_gamePhysicalMegabytes);
        // Native appends the previous scratch contents when either value is0.
        strcat(g_netStatsDisplay, g_netStatsScratch);
    }
    PROCESS_MEMORY_COUNTERS memory;
    memset(&memory, 0, sizeof(memory));
    if (GetProcessMemoryInfo(GetCurrentProcess(), &memory, sizeof(memory)))
    {
        sprintf(g_netStatsScratch, "Process Mem: %uKB Working Set: %uKB\n", memory.PagefileUsage >> 10, memory.WorkingSetSize >> 10);
        strcat(g_netStatsDisplay, g_netStatsScratch);
    }
    StatisticsToString(stats, g_netStatsScratch, 4);
    strcat(g_netStatsDisplay, g_netStatsScratch);
    FontSize fullSize = g_deviceFonts->GetTextScreenSize(g_netStatsDisplay, 0);
    FontSize probe = g_deviceFonts->GetTextScreenSize("Y", 0);
    RECT rect;
    rect.top = 10;
    rect.left = 10;
    rect.right = *(DWORD*)0xc17044 - 150;
    rect.bottom = rect.top + probe.cy;
    char* text = g_netStatsDisplay;
    int used = 0;
    g_deviceFonts->DrawText(0, "Client Network Stats", rect, 0xff8888ee, TRUE);
    rect.top += probe.cy;
    rect.bottom += probe.cy;
    while (*text)
    {
        g_netStatsLine[used] = *text;
        if (*text == '\n')
        {
            g_netStatsLine[used] = 0;
            g_deviceFonts->DrawText(0, g_netStatsLine, rect, 0xffffffff, TRUE);
            rect.top += probe.cy;
            rect.bottom += probe.cy;
            used = 0;
        }
        else
            ++used;
        ++text;
    }
    // Original draws only newline-terminated lines; no final-tail flush.
}
