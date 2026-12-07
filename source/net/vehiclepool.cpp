#include "net/vehiclepool.h"

#include "d3dhook/IDirect3DDevice9Hook.h"
#include "game/game.h"
#include "game/object.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "main.h"
#include "net/localplayer.h"
#include "net/netgame.h"
#include "net/playerpool.h"

#include <BitStream.h>
#include <RakClientInterface.h>

#include <string.h>
// 0x000e6468
// R5 address to verify
// 0x000e6434

// R5 address to verify
int CVehiclePool::GetLargestId()
{
    return m_nLargestId;
}

// R5 address to verify
void CVehiclePool::SetUnoccupiedSyncOwner(WORD vehicle, WORD player)
{
    *(WORD*)((BYTE*)this + 0x8e34 + vehicle * 2) = player;
}

// 0x0001ef30
WORD CVehiclePool::FindInRay(float maxCameraDistance, const CVector* origin, const CVector* end, float radius)
{
    struct RayPoint
    {
        CVector point;
        float radius;
        DWORD unused;
    };
    RayPoint from, to;
    from.point.x = origin->x;
    from.point.y = origin->y;
    from.point.z = origin->z;
    from.radius = radius;
    to.point.x = end->x;
    to.point.y = end->y;
    to.point.z = end->z;
    to.radius = radius;
    float closest = 100000.0f;
    int selected = 0xffff;
    for (int i = 0; i <= m_nLargestId; ++i)
    {
        if (!m_bNotEmpty[i])
            continue;
        CVehicle* vehicle = m_pObjects[i];
        if (!vehicle || !vehicle->CEntity::DoesExist())
            continue;
        if (!(vehicle->GetDistanceToCamera() < maxCameraDistance) || vehicle->HasPlayerPed())
            continue;
        CVector centre;
        vehicle->GetBoundCentre(&centre);
        if (!GameTestEntityLineSphere(&from.point, &to.point, vehicle->m_pGameEntity, &centre, 1.0f, 1))
            continue;
        float distance = vehicle->GetDistanceToPoint(origin->x, origin->y, origin->z);
        if (distance < closest)
        {
            closest = distance;
            selected = i;
        }
    }
    return (WORD)selected;
}
// 0x0001f3c0
void CVehiclePool::Process()
{
    DWORD now = GetTickCount();
    int sent = 0;
    CLocalPlayer* local = ((CNetGame*)g_pNetGame)->pools->players->local;
    WORD id = 0;
    if (m_nLargestId < 0)
        return;
    do
    {
        if (id < 2000 && m_bNotEmpty[id] == 1)
        {
            CVehicle* vehicle = m_pObjects[id];
            if (stateBD14[id])
            {
                BYTE* state = (BYTE*)this;
                if (*(DWORD*)(state + 0xdc54 + id * 4) && (int)(now - *(DWORD*)(state + 0xfb94 + id * 4)) > 15000)
                {
                    Delete(id);
                    goto next_vehicle;
                }
                if (vehicle->DriverIsPlayerPed())
                    vehicle->SetInvulnerable(FALSE);
                else
                    vehicle->SetInvulnerable(TRUE);
                if (vehicle->GetHealth() == g_objectScaleLowerBound)
                {
                    SendDestroyNotification(id);
                    if (!*(DWORD*)(state + 0xdc54 + id * 4))
                    {
                        *(DWORD*)(state + 0xdc54 + id * 4) = 1;
                        *(DWORD*)(state + 0xfb94 + id * 4) = GetTickCount();
                    }
                    goto next_vehicle;
                }
                float distance = vehicle->GetDistanceToLocalPlayer();
                if (vehicle->GetSubtype() != 4 && distance < 200.0f && vehicle->IsSunk())
                {
                    SendDestroyNotification(id);
                    goto next_vehicle;
                }
                if (!vehicle->IsTrainPart() && (!vehicle->IsTrailer() || !vehicle->GetTractor()) && sent < 3 && (int)(now - lastTick[id]) > 100)
                {
                    if (local->ProcessUnoccupiedSync(id, vehicle))
                    {
                        lastTick[id] = GetTickCount();
                        ++sent;
                    }
                }
                BYTE* settings = *(BYTE**)((BYTE*)g_pNetGame + 0x3d5);
                if (!settings[0x2b])
                {
                    if (vehicle->GetEngineState() == 0xffffffff)
                    {
                        if (!vehicle->HasDriver())
                            vehicle->EnableEngine(FALSE);
                        else
                            vehicle->EnableEngine(TRUE);
                    }
                    else if (vehicle->GetEngineState() == 0)
                        vehicle->EnableEngine(FALSE);
                    else if (vehicle->GetEngineState() == 1)
                        vehicle->EnableEngine(TRUE);
                    if (vehicle->GetLightsState() == 0)
                        vehicle->EnableLights(0);
                    else if (vehicle->GetLightsState() == 1)
                        vehicle->EnableLights(1);
                }
                else
                {
                    if ((int)vehicle->GetEngineState() <= 0)
                        vehicle->EnableEngine(FALSE);
                    else
                        vehicle->EnableEngine(TRUE);
                    if ((int)vehicle->GetLightsState() <= 0)
                        vehicle->EnableLights(0);
                    else
                        vehicle->EnableLights(1);
                }
                if (vehicle->m_pGameVehicle != m_pGameObjects[id])
                    m_pGameObjects[id] = vehicle->m_pGameVehicle;
                vehicle->UpdateColor();
                vehicle->ProcessMarkers();
            }
        }
    next_vehicle:
        ++id;
    }
    while ((int)id <= m_nLargestId);
}
// 0x0001f080
BOOL CVehiclePool::Create(const VehiclePoolQueueEntry* entry)
{
    if (m_pObjects[entry->id])
    {
        g_pChat->AddDebugMessage("Warning: vehicle %u was not deleted", (unsigned)entry->id);
        Delete(entry->id);
    }
    m_pObjects[entry->id] = g_pGame->CreateVehicle(entry->model, entry->position.x, entry->position.y, entry->position.z, entry->rotation, entry->siren);
    if (m_pObjects[entry->id])
    {
        if (entry->primaryColor != -1 || entry->secondaryColor != -1)
            m_pObjects[entry->id]->SetColor(entry->primaryColor, entry->secondaryColor);
        m_pObjects[entry->id]->SetHealth(entry->health);
        m_pGameObjects[entry->id] = m_pObjects[entry->id]->m_pGameVehicle;
        m_bNotEmpty[entry->id] = TRUE;
        BYTE* state = (BYTE*)this;
        *(float*)(state + 0x11ad4 + entry->id * 12) = entry->position.x;
        *(float*)(state + 0x11ad8 + entry->id * 12) = entry->position.y;
        *(float*)(state + 0x11adc + entry->id * 12) = entry->position.z;
        if (entry->interior > 0 && m_bNotEmpty[entry->id])
            m_pObjects[entry->id]->ChangeInterior(entry->interior);
        if (entry->panels || entry->doors || entry->lights)
            m_pObjects[entry->id]->UpdateDamage(entry->panels, entry->doors, entry->lights);
        m_pObjects[entry->id]->SetTires(entry->tires);
        stateBD14[entry->id] = 1;
        *(DWORD*)(state + 0xdc54 + entry->id * 4) = 0;
        *(DWORD*)(state + 0xfb94 + entry->id * 4) = 0;
        UpdateLargestId();
        return TRUE;
    }
    return FALSE;
}

// 0x0001f300
void CVehiclePool::ProcessWaitingList()
{
    for (int i = 0; i < 100; ++i)
        if (queueActive[i] && g_pGame->IsModelAvailable(queue[i].model))
        {
            VehiclePoolQueueEntry* entry = queue + i;
            Create(entry);
            if (entry->model == 537)
            {
                ++entry->id;
                entry->model = 569;
                Create(entry);
                ++entry->id;
                Create(entry);
                ++entry->id;
                Create(entry);
            }
            if (entry->model == 538)
            {
                ++entry->id;
                entry->model = 570;
                Create(entry);
                ++entry->id;
                Create(entry);
                ++entry->id;
                Create(entry);
            }
            queueActive[i] = 0;
        }
}

// 0x0001f230
void CVehiclePool::SendDestroyNotification(WORD id)
{
    CNetGame* netGame = (CNetGame*)g_pNetGame;
    CPlayerPool* players = netGame->pools->players;
    CLocalPlayer* local = players->local;
    if (local->m_state.lastVehicle == id)
    {
        RakNet::BitStream stream;
        stream.Write(id);
        netGame = (CNetGame*)g_pNetGame;
        RakClientInterface* client = netGame->rakClient;
        client->RPC((int*)"\x88", &stream, HIGH_PRIORITY, RELIABLE_SEQUENCED, 0, false);
        netGame = (CNetGame*)g_pNetGame;
        local = netGame->pools->players->local;
        local->m_state.lastVehicle = 0xffff;
    }
}

// 0x0001e9b0
void CVehiclePool::UpdateLargestId()
{
    int largest = 0;
    for (int i = 0; i < 2000; i++)
        if (m_bNotEmpty[i])
            largest = i;
    m_nLargestId = largest;
}

// 0x0001ea10
CVehiclePool::CVehiclePool()
{
    DWORD(WINAPI * tick)() = GetTickCount;
    for (int i = 0; i < 2000; i++)
    {
        m_bNotEmpty[i] = FALSE;
        m_pObjects[i] = 0;
        m_pGameObjects[i] = 0;
        lastTick[i] = tick();
    }
    memset(queueActive, 0, sizeof(queueActive));
    m_nLargestId = 0;
    licensePlatesReady = 1;
}

// 0x0001ea80
BOOL CVehiclePool::Delete(WORD id)
{
    if (id >= 2000 || !m_bNotEmpty[id] || !m_pObjects[id])
        return FALSE;
    m_pObjects[id]->ShutdownLicensePlate();
    CVehicle* vehicle = m_pObjects[id];
    m_bNotEmpty[id] = FALSE;
    delete vehicle;
    m_pObjects[id] = 0;
    m_pGameObjects[id] = 0;
    UpdateLargestId();
    return TRUE;
}

// 0x0001f060
CVehiclePool::~CVehiclePool()
{
    for (WORD id = 0; id < 2000; id++)
        Delete(id);
}

// 0x0001eb00
void CVehiclePool::ChangeInterior(WORD id, int interior)
{
    if (m_bNotEmpty[id])
        m_pObjects[id]->ChangeInterior(interior);
}

// 0x0001eb30
void CVehiclePool::AssignSpecialParams(WORD id, BYTE objective, BYTE locked)
{
    if (id >= 2000 || !m_bNotEmpty[id])
        return;
    CVehicle* vehicle = m_pObjects[id];
    if (!vehicle || !stateBD14[id])
        return;
    if (objective)
    {
        vehicle->m_byteObjective = 1;
        vehicle->m_dwObjectiveMarker = 0;
    }
    vehicle->Lock(locked);
}

// 0x0001ec00
int CVehiclePool::FindNearestToLocalPlayer()
{
    float best = 10000.0f;
    WORD selected = 0xffff;
    WORD id = 0;
    if (m_nLargestId >= 0)
    {
        do
        {
            if (id < 2000 && m_bNotEmpty[id] && stateBD14[id])
            {
                float distance = m_pObjects[id]->GetDistanceToLocalPlayer();
                if (distance < best)
                {
                    best = distance;
                    selected = id;
                }
            }
        }
        while ((int)(WORD)++id <= m_nLargestId);
    }
    return selected;
}

// 0x0001ec70
int CVehiclePool::FindNearestToPoint(float x, float y, float z)
{
    float best = 20000.0f;
    WORD selected = 0xffff;
    WORD id = 0;
    if (m_nLargestId >= 0)
    {
        do
        {
            if (m_bNotEmpty[id] && stateBD14[id])
            {
                float distance = m_pObjects[id]->GetDistanceToPoint(x, y, z);
                if (distance < best)
                {
                    best = distance;
                    selected = id;
                }
            }
        }
        while ((int)(WORD)++id <= m_nLargestId);
    }
    return selected;
}
// 0x0001ed10
void CVehiclePool::Queue(const VehiclePoolQueueEntry* entry)
{
    int slot = 0;
    do
    {
        if (!queueActive[slot])
            break;
    }
    while (++slot != 100);
    if (slot == 100)
    {
        g_pChat->AddDebugMessage("All vehicle waiting slots are consumed!");
        return;
    }
    queueActive[slot] = 1;
    queue[slot] = *entry;
}

// 0x0001ebc0
DWORD CVehiclePool::GetRef(int id)
{
    return m_pGameObjects[id] ? GamePoolVehicleGetIndex(m_pGameObjects[id]) : 0xffff;
}

// 0x0001ebe0
DWORD CVehiclePool::GetRef(void* backend)
{
    return backend ? GamePoolVehicleGetIndex(backend) : 0xffff;
}

// 0x0001eb90
WORD CVehiclePool::Find(void* gameObject)
{
    for (int i = 1; i <= m_nLargestId; i++)
        if (gameObject == m_pGameObjects[i])
            return (WORD)i;
    return 0xffff;
}


// 0x0001ee20
bool CVehiclePool::TestCollisionShapes(const GameEntityCollisionShape* first, const GameEntityCollisionShape* second)
{
    for (int index = 0; index <= m_nLargestId; index++)
    {
        if (!m_bNotEmpty[index])
            continue;
        CVehicle* vehicle = m_pObjects[index];
        if (!vehicle || !vehicle->CEntity::DoesExist())
            continue;
        if (!(vehicle->GetDistanceToCamera() < g_objectStreamingNearDistance) || vehicle->IsIgnored())
            continue;
        if (vehicle->TestCollisionShapes(first, second, 1))
            return true;
    }
    return false;
}

// 0x0001ed70
void CVehiclePool::ConstructLicensePlates()
{
    BYTE* state = (BYTE*)this;
    if (!*(DWORD*)(state + 0x17894))
        return;
    if (g_devicePlateManager && !((CLicensePlate*)g_devicePlateManager)->defaultTexture)
    {
        IDirect3DTexture9* created = ((CLicensePlate*)g_devicePlateManager)->Create("XYZSR998");
        ((CLicensePlate*)g_devicePlateManager)->defaultTexture = created;
    }
    DWORD counter = 0;
    if ((int)(WORD)counter <= m_nLargestId)
    {
        do
        {
            WORD slot = (WORD)counter;
            if (*(DWORD*)(state + 0x3074 + slot * 4))
                (*(CVehicle**)(state + 0x1134 + slot * 4))->ConstructLicensePlate();
        }
        while ((int)(WORD)++counter <= m_nLargestId);
    }
}

// 0x0001ede0
void CVehiclePool::ShutdownLicensePlates()
{
    BYTE* state = (BYTE*)this;
    DWORD counter = 0;
    if ((int)(WORD)counter <= m_nLargestId)
    {
        do
        {
            WORD slot = (WORD)counter;
            if (*(DWORD*)(state + 0x3074 + slot * 4))
                (*(CVehicle**)(state + 0x1134 + slot * 4))->ShutdownLicensePlate();
        }
        while ((int)(WORD)++counter <= m_nLargestId);
    }
}

// 0x0001eeb0
WORD CVehiclePool::FindInLine(DWORD unused, const CVector* origin, const CVector* end)
{
    BYTE collision[52];
    void* entity = 0;
    GameProcessLineOfSightRaw(origin, end, collision, &entity, 0, 1, 0, 0, 0, 0, 0, 0);
    if (!entity)
        return 0xffff;
    return Find(entity);
}

// 0x00001120
CVehicle* CVehiclePool::Get(WORD id)
{
    return id < 2000 && m_bNotEmpty[id] ? m_pObjects[id] : 0;
}
