#include "net/labelpool.h"
#include <NetworkTypes.h>

#include "game/game.h"
#include "game/playerped.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "gui/cmdwindow.h"
#include "gui/gui.h"
#include "gui/label.h"
#include "main.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"
#include "net/vehiclepool.h"

#include <DXUTgui.h>

#include <stdlib.h>
// Native label text uses the CRT calloc/free entries.
#include <string.h>
// R5 address to verify
DWORD CLabelPool::IsActive(WORD id)
{
    if (id >= 2048)
        return 0;
    return active[id];
}

// 0x00001190
CLabelPool::CLabelPool()
{
    for (int id = 0; id < 2048; id++)
    {
        memset(&labels[id], 0, sizeof(TextLabel));
        active[id] = 0;
    }
}

// 0x000015e0
CLabelPool::~CLabelPool()
{
    for (WORD id = 0; id < 2048; id++)
        if (active[id])
            Delete(id);
}

// 0x000011d0
void CLabelPool::Create(WORD id, const char* text, DWORD color, float x, float y, float z, float drawDistance, BYTE behindWalls, WORD player, WORD vehicle)
{
    if (id >= 2048)
        return;
    if (active[id])
    {
        if (labels[id].text)
            free(labels[id].text);
        memset(&labels[id], 0, sizeof(TextLabel));
    }
    color = (color >> 8) | (color << 24);
    char* copy = (char*)calloc(1, strlen(text) + 1);
    labels[id].text = copy;
    TextLabel* entry = &labels[id];
    // Native copies after freeing the old text and does not recover from OOM.
    strcpy(labels[id].text, text);
    if (strlen(entry->text) < 400)
        ChatPrepareMessage(entry->text, 399);
    entry->color = color;
    entry->position.x = x;
    entry->position.y = y;
    entry->position.z = z;
    memcpy(&entry->drawDistance, &drawDistance, 4);
    entry->behindWalls = behindWalls;
    entry->attachedPlayer = player;
    entry->attachedVehicle = vehicle;
    active[id] = 1;
}

// 0x000012e0
BOOL CLabelPool::Delete(WORD id)
{
    if (id >= 2048)
        return FALSE;
    if (!active[id])
        return FALSE;
    if (labels[id].text)
        free(labels[id].text);
    memset(&labels[id], 0, sizeof(TextLabel));
    active[id] = 0;
    return TRUE;
}

// 0x00001350
void CLabelPool::Draw()
{
    CPed* local = g_pGame->GetPlayerPed();
    if (!local || !g_pNetGame)
        return;
    BYTE* pools = *(BYTE**)((BYTE*)g_pNetGame + 0x3de);
    CPlayerPool* players = *(CPlayerPool**)(pools + 4);
    CVehiclePool* vehicles = *(CVehiclePool**)(pools + 0x0);
    if (g_deviceLabel)
        g_deviceLabel->Begin();
    for (int id = 0; id < 2048; id++)
    {
        if (!active[id])
            continue;
        TextLabel* entry = &labels[id];
        BOOL shadow = (entry->color & 0xff000000) == 0xff000000;
        if (!entry->text || !*entry->text)
            continue;
        CVector position;
        if (entry->attachedPlayer != 0xffff)
        {
            if (entry->attachedPlayer >= 1004 || !*(DWORD*)((BYTE*)players + 0x2a + entry->attachedPlayer * 4))
                continue;
            WORD player = entry->attachedPlayer;
            if (!players->GetPlayer(player)->IsActive())
                continue;
            CPed* ped = *(CPed**)((BYTE*)players->GetPlayer(player) + 0x1dd);
            if (!ped)
                continue;
            if (!(ped->GetDistanceToLocalPlayer() <= entry->drawDistance))
                continue;
            CVector bone;
            ped->GetBonePosition(8, &bone);
            position.x = bone.x + entry->position.x;
            position.y = bone.y + entry->position.y;
            position.z = bone.z;
            position.z = ped->GetDistanceToCamera() * 0.05f + entry->position.z + position.z;
            g_deviceLabel->Draw(&position, entry->text, entry->color, shadow, entry->behindWalls);
        }
        else if (entry->attachedVehicle != 0xffff)
        {
            WORD vehicle = entry->attachedVehicle;
            if (!vehicles->DoesExist(vehicle))
                continue;
            CVehicle* object = vehicles->Get(vehicle);
            if (!object)
                continue;
            if (!(object->GetDistanceToLocalPlayer() <= entry->drawDistance))
                continue;
            CMatrix matrix;
            object->GetMatrix(&matrix);
            CVector offset;
            offset.x = entry->position.x;
            offset.y = entry->position.y;
            offset.z = entry->position.z;
            CVector transformed;
            GameTransformPoint(&transformed, &matrix, &offset);
            position = transformed;
            g_deviceLabel->Draw(&position, entry->text, entry->color, shadow, entry->behindWalls);
        }
        else
        {
            if (!(local->GetDistanceToPoint(entry->position.x, entry->position.y, entry->position.z) <= entry->drawDistance))
                continue;
            position = entry->position;
            g_deviceLabel->Draw(&position, entry->text, entry->color, shadow, entry->behindWalls);
        }
    }
    if (g_deviceLabel)
        g_deviceLabel->End();
}
