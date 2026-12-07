#include "net/localplayer.h"

#include "cmdprocs.h"
#include "game/actor.h"
#include "game/aimstuff.h"
#include "game/camera.h"
#include "game/custommodels.h"
#include "game/game.h"
#include "game/keystuff.h"
#include "game/playerped.h"
#include "game/quaternion.h"
#include "game/textdraw.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "gui/cmdwindow.h"
#include "gui/gui.h"
#include "gui/objectedit.h"
#include "main.h"
#include "net/actorpool.h"
#include "net/objectpool.h"
#include "net/playerinfo.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"
#include "net/vehiclepool.h"

#include <BitStream.h>
#include <RakClientInterface.h>

#include <stdio.h>
#include <string.h>

#include <static_assert.h>

// R5 address to verify
// 0x000e58dc
// 0x000e58e0
// R5 address to verify
// 0x000e5810
// R5 address to verify
DWORD g_localSkipInitialState = 1;
// 0x000e580c
// 0x000e58e4
// 0x000e58e8
// 0x000e58ec
// 0x000e58f0
// 0x000e58f4
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
const Scripting::OpcodeInfo g_localTrainCameraCommand = {0x158, "iii"};
// R5 address to verify
DWORD g_localTrainCameraTick = 0xffffffff;

// R5 0x10118888..0x10118990
CVector g_localSurfPedTurnSpeed = {0};
static DWORD g_localSurfPad1 = 0;
CMatrix g_localSurfPedMatrix = {0};
CVector g_localSurfEntitySpeed = {0};
static DWORD g_localSurfPad2 = 0;
CMatrix g_localSurfInverseMatrix = {0};
CVector g_localSurfPedSpeed = {0};
static DWORD g_localSurfPad3 = 0;
CMatrix g_localSurfEntityMatrix = {0};
static DWORD g_localSurfPad4[3] = {0};
CVector g_localSurfEntityTurnSpeed = {0};
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// 0x000fe0a8
DWORD g_localOnFootSendRate = 30;
// 0x000fe0ac
DWORD g_localInCarSendRate = 30;
// 0x000e5818
// 0x000e58f8
// 0x000e590c
// R5 address to verify
const Scripting::OpcodeInfo g_localPedCameraCommand = {0x159, "iii"};
// R5 address to verify
// R5 address to verify
// 0x000e58b0
// 0x000e588c
// 0x000e5868
// 0x000e5844
// 0x000fe0b0
DWORD g_localAimSendRate = 30;
// 0x000fe0b4
DWORD g_rpcInitValue13C0B4 = 2;
// 0x000e5910

// 0x000e58d4

// VC7 runtime helper.
extern "C" __int64 __cdecl _ftol2();
// The selected RakNet dependency uses SA-MP's shifted reliability enumeration.
STATIC_ASSERT(HIGH_PRIORITY == 1 && RELIABLE_ORDERED == 9 && RELIABLE_SEQUENCED == 10);
// 0x00006540
#pragma pack(push, 1)
struct SpectatorSyncData
{
    WORD leftRight;
    WORD upDown;
    WORD keys;
    CVector position;
};
#pragma pack(pop)

// 0x00002d70
CPed* CLocalPlayer::GetPed()
{
    return m_state.ped;
}

// R5 address to verify
DWORD CLocalPlayer::GetSpawnPermission()
{
    return m_state.spawnPermission;
}

// 0x00002e90
void CLocalPlayer::ResetData()
{
    m_state.hasSpawnInfo = 0;
    m_state.wantsAnotherClass = 0;
    m_state.waitingForSpawnReply = 0;
    *(DWORD*)&m_state.selectedClass = 0;
    m_state.interior = 0;
    m_state.lastVehicle = 0xffff;
    m_state.rcMode = 0;
    m_state.damageVehicle = 0xffff;
    m_state.cameraTargets[0] = 0xffff;
    m_state.cameraTargets[1] = 0xffff;
    m_state.cameraTargets[2] = 0xffff;
    memset(&m_state.headDirection, 0, 12);
    memset(&m_state.aim, 0, 31);
    memset(&m_state.trailer, 0, 54);
    memset(&m_state.onfoot, 0, 68);
    memset(&m_state.incar, 0, 63);
    DWORD(WINAPI * tick)() = GetTickCount;
    memset(&m_state.passenger, 0, 24);
    m_state.animation = 0;
    m_state.animationSent = 0;
    m_state.aimedPlayer = 0xffff;
    m_state.aimedActor = 0xffff;
    m_state.weaponsUpdateTick = tick();
    m_state.currentWeapon = 0;
    DWORD last = tick();
    m_state.surfingEntity = 0;
    m_state.surfingLocked = 0;
    m_state.cameraTargetTick = last;
}

// 0x00002fa0
void CLocalPlayer::ProcessHead()
{
    CPed* ped = m_state.ped;
    if (!ped)
        return;
    if (g_pGame && !*(DWORD*)((BYTE*)g_pGame + 0x59))
        return;
    if (ped->GetHeldObjectType())
        return;
    if (g_deviceObjectEdit && ((CObjectEdit*)g_deviceObjectEdit)->IsEnabled())
        return;
    CMatrix matrix;
    m_state.ped->GetMatrix(&matrix);
    DWORD now = GetTickCount();
    if (now - m_state.headUpdateTick > 1000)
    {
        CameraAim* aim = AimStuff::GetInternalAim();
        CVector lookAt;
        lookAt.x = aim->front.x * 20.0f + matrix.position.x;
        lookAt.y = aim->front.y * 20.0f + matrix.position.y;
        lookAt.z = aim->front.z * 20.0f + matrix.position.z;
        m_state.headUpdateTick = now;
        m_state.headDirection.x = lookAt.x - matrix.position.x;
        m_state.headDirection.y = lookAt.y - matrix.position.y;
        m_state.headDirection.z = lookAt.z - matrix.position.z;
    }
    if (now - m_state.headTaskTick > 200)
    {
        CVector target;
        target.x = matrix.position.x + m_state.headDirection.x;
        target.y = matrix.position.y + m_state.headDirection.y;
        target.z = matrix.position.z + m_state.headDirection.z;
        ped = m_state.ped;
        ped->ApplyCommandTask("FollowPedSA", 0, 2000, -1, &target, 0, 0.1f, 500, 3, 0);
        m_state.headTaskTick = now;
    }
}

// 0x000030f0
void CLocalPlayer::SetSpecialAction(BYTE action)
{
    switch (action)
    {
        case 0:
            if (GetPed()->DoesDancing())
                GetPed()->StopDancing();
            if (GetPed()->UsingCellphone())
                GetPed()->EnableCellphone(FALSE);
            if (GetPed()->DoesUrinating())
                GetPed()->StopUrinating();
            if (GetPed()->GetHeldObjectType())
                GetPed()->DropStuff();
            if (GetPed()->HasJetpack())
                GetPed()->DisableJetpack();
            if (GetPed()->HasDanceState())
                GetPed()->SetDancePoseState(0);
            if (GetPed()->HasDanceStyle())
                GetPed()->SetSecondaryPoseState(0);
            break;
        case 2:
            if (!GetPed()->HasJetpack())
                GetPed()->EnableJetpack();
            break;
        case 5:
            GetPed()->StartDancing(0);
            break;
        case 6:
            GetPed()->StartDancing(1);
            break;
        case 7:
            GetPed()->StartDancing(2);
            break;
        case 8:
            GetPed()->StartDancing(3);
            break;
        case 10:
            GetPed()->HandsUp();
            break;
        case 11:
            if (!GetPed()->IsInVehicle())
                GetPed()->EnableCellphone(TRUE);
            break;
        case 13:
            if (GetPed()->UsingCellphone())
                GetPed()->EnableCellphone(FALSE);
            break;
        case 68:
            if (!GetPed()->IsInVehicle())
                GetPed()->StartUrinating();
            break;
        case 20:
            if (!GetPed()->IsInVehicle())
                GetPed()->GiveStuff(1);
            break;
        case 22:
            if (!GetPed()->IsInVehicle())
                GetPed()->GiveStuff(2);
            break;
        case 23:
            if (!GetPed()->IsInVehicle())
                GetPed()->GiveStuff(3);
            break;
        case 21:
            if (!GetPed()->IsInVehicle())
                GetPed()->GiveStuff(4);
            break;
        case 24:
            if (!GetPed()->HasDanceState())
                GetPed()->SetDancePoseState(1);
            break;
        case 25:
            if (!GetPed()->HasDanceStyle())
                GetPed()->SetSecondaryPoseState(1);
            break;
    }
}

// 0x00003410
BYTE CLocalPlayer::GetSpecialAction()
{
    if (GetPed()->HasJetpack())
        return 2;
    if (GetPed()->DoesDancing())
    {
        switch (*(DWORD*)((BYTE*)GetPed() + 0x2d6))
        {
        case 0:
            return 5;
        case 1:
            return 6;
        case 2:
            return 7;
        case 3:
            return 8;
        }
    }
    if (GetPed()->DoesHandsUp())
        return 10;
    if (GetPed()->UsingCellphone())
        return 11;
    if (GetPed()->DoesUrinating())
        return 68;
    if (GetPed()->IsDucking())
        return 1;
    if (GetPed()->GetVehicleTransitionTaskState())
        return 3;
    if (GetPed()->HasLeaveCarTask())
        return 4;
    if (GetPed()->GetHeldObjectType())
    {
        if (GetPed()->GetHeldObjectType() == 1)
            return 20;
        if (GetPed()->GetHeldObjectType() == 2)
            return 22;
        if (GetPed()->GetHeldObjectType() == 3)
            return 23;
        if (GetPed()->GetHeldObjectType() == 4)
            return 21;
    }
    if (GetPed()->HasDanceState())
        return 24;
    return (BYTE)(GetPed()->HasDanceStyle() ? -1 : 0) & 25;
}

// Shared native surfing work buffers; matrix.position aliases are not new globals.

// 0x00003570
void CLocalPlayer::ApplySurfingPhysics()
{
    if (!m_state.surfingEntity)
        return;
    m_state.surfingEntity->GetMatrix(&g_localSurfEntityMatrix);
    m_state.ped->GetMatrix(&g_localSurfPedMatrix);
    m_state.surfingEntity->GetSpeed(&g_localSurfEntitySpeed);
    m_state.surfingEntity->GetTurnSpeed(&g_localSurfEntityTurnSpeed);
    WORD leftRight, upDown;
    m_state.ped->GetKeys(&leftRight, &upDown);
    KeyStuff::GetInternalKeys();
    if (m_state.surfingLocked && !leftRight && !upDown && !m_state.ped->HasJumpTask())
    {
        GameTransformPoint(&g_localSurfPedMatrix.position, &g_localSurfEntityMatrix, &m_state.surfingOffset);
        m_state.ped->ApplyMatrix(g_localSurfPedMatrix);
        m_state.ped->GetSpeed(&g_localSurfPedSpeed);
        memcpy(&g_localSurfPedSpeed.x, &g_localSurfEntitySpeed.x, 8);
        m_state.ped->SetSpeed(g_localSurfPedSpeed);
        m_state.ped->GetTurnSpeed(&g_localSurfPedTurnSpeed);
        g_localSurfPedTurnSpeed.z = g_localSurfEntityTurnSpeed.z;
        m_state.ped->SetTurnSpeed(g_localSurfPedTurnSpeed);
    }
    else
    {
        GameInvertRwMatrix(&g_localSurfInverseMatrix, &g_localSurfEntityMatrix);
        GameTransformPoint(&m_state.surfingOffset, &g_localSurfInverseMatrix, &g_localSurfPedMatrix.position);
    }
}

#pragma auto_inline(off)
// 0x00003710
void CLocalPlayer::SetSurfingEntity(CEntity* entity, DWORD locked)
{
    m_state.surfingEntity = entity;
    m_state.surfingLocked = locked;
}
#pragma auto_inline(on)

// 0x00003730
void CLocalPlayer::ProcessSurfing()
{
    void* floor = m_state.ped->GetFloor();
    WORD vehicleId = 0xffff, objectId = 0xffff;
    DWORD mode = 0;
    BYTE* pools = *(BYTE**)((BYTE*)g_pNetGame + 0x3de);
    CVehiclePool* vehicles = *(CVehiclePool**)(pools + 0x0);
    CObjectPool* objects = *(CObjectPool**)(pools + 0xc);
    if (floor)
    {
        vehicleId = vehicles->Find(floor);
        if (vehicleId && vehicleId != 0xffff)
        {
            if (vehicleId < 2000 && vehicles->m_bNotEmpty[vehicleId])
            {
                CVehicle* vehicle = vehicles->m_pObjects[vehicleId];
                if (vehicle && (vehicle->HasDriver() || vehicle->GetModelIndex() == 569 || vehicle->GetModelIndex() == 570))
                {
                    if (vehicle->GetDistanceToLocalPlayer() < 30.0f)
                        mode = 1;
                }
            }
        }
        else
        {
            objectId = objects->GetId(floor);
            if (objectId && objectId != 0xffff)
            {
                CObject* object = (CObject*)objects->Get(objectId);
                if (object && object->IsMoving())
                    mode = 2;
            }
        }
    }
    if (m_state.ped->HasFallAndGetUpTask() || m_state.ped->HasLeaveCarTask() || m_state.ped->GetVehicleTransitionTaskState())
    {
        m_state.surfingContactState = 0;
        m_state.surfingEntity = 0;
        m_state.surfingLocked = 0;
        return;
    }
    if (!mode)
    {
        if (!m_state.surfingMode)
        {
            m_state.surfingContactState = 0;
            m_state.surfingEntity = 0;
            m_state.surfingLocked = 0;
            return;
        }
        if (m_state.surfingMode == 1 && GetTickCount() - m_state.surfingTick >= 2000)
        {
            m_state.surfingMode = 0;
            m_state.surfingOffset.x = 0.0f;
            m_state.surfingOffset.y = 0.0f;
            m_state.surfingOffset.z = 0.0f;
            m_state.surfingId = 0xffff;
            m_state.surfingEntity = 0;
            m_state.surfingLocked = 0;
            m_state.surfingContactState = 0;
        }
        if (m_state.surfingMode == 1 && GetTickCount() - m_state.surfingTick < 2000)
        {
            WORD id = m_state.surfingId;
            CEntity* entity;
            if (id < 2000)
                entity = vehicles->Get(id);
            else
                entity = objects->Get((WORD)(id - 2000));
            if (entity)
            {
                m_state.surfingEntity = entity;
                m_state.surfingLocked = 1;
            }
            m_state.surfingContactState = 1;
            return;
        }
    }
    if (mode)
    {
        if (mode == 1)
        {
            m_state.surfingId = vehicleId;
            m_state.surfingTick = GetTickCount();
            CEntity* entity = vehicles->Get(m_state.surfingId);
            if (!m_state.surfingMode)
            {
                m_state.surfingEntity = entity;
                m_state.surfingLocked = 0;
                ApplySurfingPhysics();
            }
            m_state.surfingEntity = entity;
            m_state.surfingMode = 1;
            m_state.surfingLocked = 1;
        }
        else if (mode == 2)
        {
            m_state.surfingId = (WORD)(objectId + 2000);
            m_state.surfingTick = GetTickCount();
            CEntity* entity = objects->Get((WORD)(m_state.surfingId - 2000));
            if (entity)
            {
                if (!m_state.surfingMode)
                {
                    m_state.surfingEntity = entity;
                    m_state.surfingLocked = 0;
                    ApplySurfingPhysics();
                }
                m_state.surfingEntity = entity;
                m_state.surfingMode = 1;
                m_state.surfingLocked = 1;
            }
        }
        m_state.surfingContactState = 2;
        return;
    }
    m_state.surfingContactState = 0xffffffff;
}

// 0x00003a60
DWORD CLocalPlayer::HasDataChanged(const void* previous, const void* current, DWORD length)
{
    if (GetTickCount() - m_state.lastChangedDataTick > 500)
    {
        m_state.lastChangedDataTick = GetTickCount();
        return 1;
    }
    if (memcmp(previous, current, length))
    {
        m_state.lastChangedDataTick = GetTickCount();
        return 1;
    }
    return 0;
}

// 0x00003ab0
DWORD CLocalPlayer::GetInCarSendRate()
{
    if (m_state.ped)
    {
        if (((CNetGame*)g_pNetGame)->lanMode)
            return 15;
        return g_pGame->CountUsedPlayerSlots() + g_localInCarSendRate;
    }
    return 1000;
}

// 0x00003af0
DWORD CLocalPlayer::GetOnFootSendRate()
{
    if (m_state.ped)
    {
        if (((CNetGame*)g_pNetGame)->lanMode)
            return 15;
        return g_pGame->CountUsedPlayerSlots() + g_localOnFootSendRate;
    }
    return 1000;
}

// 0x00003b30
DWORD CLocalPlayer::GetSendRate()
{
    CPed* ped = m_state.ped;
    if (ped)
    {
        if (ped->IsInVehicle())
            return GetInCarSendRate();
        return GetOnFootSendRate();
    }
    return 1000;
}

// R5 address to verify
void CLocalPlayer::SendSpawnRequest()
{
    RakNet::BitStream stream;
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)"\x81", &stream, HIGH_PRIORITY, RELIABLE, 0, false);
}

// 0x00003be0
void CLocalPlayer::SetSpawnInfo(const void* info)
{
    const LocalSpawnInfo* spawn = (const LocalSpawnInfo*)info;
    // R5 rejects spawn info outside the world bounds.
    if (GameIsCameraPointValid(&spawn->position))
    {
        m_state.spawnInfo = *spawn;
        m_state.hasSpawnInfo = 1;
    }
}

// 0x00003c20
BOOL CLocalPlayer::Spawn()
{
    if (!m_state.hasSpawnInfo)
        return FALSE;
    if (m_state.classSelectionActive == 1)
    {
        m_state.classSelectionActive = 0;
        if (g_renderSecondDialog)
            *((BYTE*)g_renderSecondDialog + 0x13) = 0;
        g_pGame->SetCursorMode(0, FALSE);
    }
    CCamera* camera = g_pGame->m_pCamera;
    camera->Detach();
    camera->Restore();
    g_pGame->EnableHUD(TRUE);
    m_state.ped->SetControllable(TRUE);
    if (!g_localSkipInitialState)
        m_state.ped->SetInitialState();
    else
        g_localSkipInitialState = 0;
    g_pGame->RefreshRenderer(m_state.spawnInfo.position.x, m_state.spawnInfo.position.y);
    if (m_state.ped->HasDanceState())
        m_state.ped->SetDancePoseState(0);
    m_state.ped->SetSpawnInfo(&m_state.spawnInfo.position, m_state.spawnInfo.rotation);
    m_state.ped->SetModelIndex(m_state.spawnInfo.model);
    m_state.ped->ClearWeapons();
    m_state.ped->ResetDamageEntity();
    SetSpecialAction(0);
    int weapon = m_state.spawnInfo.weapons[2];
    m_state.surfingMode = 0;
    *(DWORD*)&m_state.surfingOffset = 0;
    *(DWORD*)&m_state.surfingOffset.y = 0;
    *(DWORD*)&m_state.surfingOffset.z = 0;
    m_state.surfingId = 0xffff;
    m_state.surfingEntity = 0;
    m_state.surfingLocked = 0;
    if (weapon != -1)
        m_state.ped->GiveWeapon(weapon, m_state.spawnInfo.ammo[2]);
    weapon = m_state.spawnInfo.weapons[1];
    if (weapon != -1)
        m_state.ped->GiveWeapon(weapon, m_state.spawnInfo.ammo[1]);
    weapon = m_state.spawnInfo.weapons[0];
    if (weapon != -1)
        m_state.ped->GiveWeapon(weapon, m_state.spawnInfo.ammo[0]);
    g_pGame->DisableTrainTraffic();
    UnFuck((void*)0x50ac20, 3);
    // GTA SA virtual addresses: native three-byte permanent RET8 patch.
    *(BYTE*)0x50ac20 = 0xc2;
    *(BYTE*)0x50ac21 = 8;
    *(BYTE*)0x50ac22 = 0;
    m_state.ped->Teleport(m_state.spawnInfo.position.x, m_state.spawnInfo.position.y, m_state.spawnInfo.position.z + 0.5f);
    m_state.ped->SetRotation(m_state.spawnInfo.rotation);
    m_state.wasted = 0;
    m_state.active = 1;
    m_state.waitingForSpawnReply = 0;
    RakNet::BitStream stream;
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)"4", &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
    m_state.zoneDisplayTick = GetTickCount() + 1000;
    return TRUE;
}

// 0x00003ed0
void CLocalPlayer::SetColor(DWORD color)
{
    CPlayerPool* pool = *(CPlayerPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 4);
    PlayerColors::Set(pool->localId, color);
}

// 0x00003f00
DWORD CLocalPlayer::GetColorAsRGBA()
{
    WORD id = ((CNetGame*)g_pNetGame)->pools->players->localId;
    return PlayerColors::Get(id);
}

// 0x00003f20
DWORD CLocalPlayer::GetColorAsARGB()
{
    CPlayerPool* players = *(CPlayerPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 4);
    WORD player = players->localId;
    DWORD color = PlayerColors::Get(player);
    return (color >> 8) | 0xff000000;
}

// 0x00003f50
void CLocalPlayer::ProcessWorldBoundaries()
{
    if (g_pGame->GetCurrentInterior())
        return;
    CNetGameSettings* settings = ((CNetGame*)g_pNetGame)->settings;
    if (m_state.ped->EnforceWorldBoundries(settings->worldBounds[0], settings->worldBounds[1], settings->worldBounds[2], settings->worldBounds[3]))
    {
        m_state.ped->SetArmedWeapon(0, 0);
        g_pGame->DisplayGameText("Stay within the ~r~world boundries", 1000, 5);
    }
}

// 0x00003fc0
void CLocalPlayer::ProcessVehicleWorldBoundaries()
{
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->pools->vehicles;
    WORD id = vehicles->Find(m_state.ped->GetVehicle());
    if (g_pGame->GetCurrentInterior() || id == 0xffff || id >= 2000 || !vehicles->m_bNotEmpty[id])
        return;
    CVehicle* vehicle = vehicles->m_pObjects[id];
    if (!vehicle)
        return;
    CNetGameSettings* settings = ((CNetGame*)g_pNetGame)->settings;
    if (vehicle->EnforceWorldBoundries(settings->worldBounds[0], settings->worldBounds[1], settings->worldBounds[2], settings->worldBounds[3]))
        g_pGame->DisplayGameText("Stay within the ~r~world boundries", 1000, 5);
}

// 0x00004060
void CLocalPlayer::RequestSpawn()
{
    if (m_state.classSelectionActive)
    {
        SendSpawnRequest();
        m_state.waitingForSpawnReply = 1;
    }
}

// 0x00004080
void CLocalPlayer::PrepareForClassSelection()
{
    CPed* ped = m_state.ped;
    m_state.spawnPermission = 0;
    if (ped)
    {
        ped->SetInitialState();
        m_state.ped->SetHealth(100.0f);
        m_state.ped->SetControllable(FALSE);
    }
    DWORD(WINAPI * tick)() = GetTickCount;
    m_state.initialSelectionTick = tick();
    m_state.classSelectionTick = tick();
}

// 0x000040e0
void CLocalPlayer::PrepareForClassSelection_Outcome(BOOL outcome)
{
    if (outcome)
    {
        CPed* ped = m_state.ped;
        if (ped)
        {
            ped->ClearWeapons();
            m_state.ped->SetModelIndex(m_state.spawnInfo.model);
        }
        m_state.spawnPermission = 1;
    }
}

// 0x000041c0
void CLocalPlayer::ToggleSpectating(BOOL enabled)
{
    if (m_state.spectating && !m_state.wantsAnotherClass && !enabled)
        Spawn();
    else if (m_state.wantsAnotherClass && !enabled)
    {
        m_state.active = 0;
        m_state.hasSpawnInfo = 0;
    }
    m_state.spectating = enabled;
    m_state.spectateType = 0;
    m_state.spectateProcessed = 0;
    m_state.spectateId = 0xffffffff;
}

// 0x00004230
void CLocalPlayer::SpectateVehicle(WORD id)
{
    CVehiclePool* pool = *(CVehiclePool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x0);
    if (pool && id < 2000 && pool->m_bNotEmpty[id])
    {
        m_state.spectateType = 2;
        m_state.spectateId = id;
        m_state.spectateProcessed = 0;
    }
}

// 0x00004280
void CLocalPlayer::SpectatePlayer(WORD id)
{
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    if (!pool || id >= 1004 || !pool->connected[id])
        return;
    CPlayerInfo* info = pool->players[id];
    CRemotePlayer* remote = info ? info->remote : 0;
    BYTE state = remote->m_state.playerState;
    if (state && (info ? info->remote : 0)->m_state.playerState != 32)
    {
        m_state.spectateType = 1;
        m_state.spectateId = id;
        m_state.spectateProcessed = 0;
    }
}

// 0x00004300
DWORD CLocalPlayer::NeedsToSendOnfootData(WORD keys, WORD upDown, WORD leftRight)
{
    return keys != m_state.onfoot.keys || upDown != m_state.onfoot.upDown || leftRight != m_state.onfoot.leftRight ? 1 : 0;
}

// 0x00004340
DWORD CLocalPlayer::NeedsToSendIncarData(WORD keys, WORD upDown, WORD leftRight)
{
    return keys != m_state.incar.keys || upDown != m_state.incar.upDown || leftRight != m_state.incar.leftRight ? 1 : 0;
}

// R5 address to verify
BYTE CLocalPlayer::GetAimTargetOffset(WORD* id, CVector* offset)
{
    CVector hit;
    void* entity = m_state.ped->GetCameraAimHit(&hit);
    BYTE kind = 0;
    WORD selected = 0xffff;
    if (!entity)
        return 0;
    CNetGamePools* pools = ((CNetGame*)g_pNetGame)->pools;
    CObjectPool* objects = pools->objects;
    CPlayerPool* players = pools->players;
    CVehiclePool* vehicles = pools->vehicles;
    WORD playerId = players->Find(entity);
    if (playerId != 0xffff)
    {
        kind = 1;
        selected = playerId;
    }
    else
    {
        WORD vehicleId = vehicles->Find(entity);
        if (vehicleId != 0xffff)
        {
            kind = 2;
            selected = vehicleId;
        }
        else
        {
            WORD objectId = objects->GetId(entity);
            if (objectId != 0xffff)
            {
                kind = 3;
                selected = objectId;
            }
        }
    }
    if (!selected)
        return 0;
    offset->x = hit.x - (*(CMatrix**)((BYTE*)entity + 0x14))->position.x;
    offset->y = hit.y - (*(CMatrix**)((BYTE*)entity + 0x14))->position.y;
    offset->z = hit.z - (*(CMatrix**)((BYTE*)entity + 0x14))->position.z;
    *id = selected;
    return kind;
}

// 0x00004440
bool CLocalPlayer::GetCameraTarget(WORD* targets)
{
    CameraAim* aim = AimStuff::GetInternalAim();
    void* entity = 0;
    CVector end, origin;
    BYTE collision[0x34];

    origin.x = aim->front.x + aim->source.x;
    origin.y = aim->front.y + aim->source.y;
    origin.z = aim->front.z + aim->source.z;
    end.x = aim->front.x * 70.0f + origin.x;
    end.y = aim->front.y * 70.0f + origin.y;
    end.z = aim->front.z * 70.0f + origin.z;
    targets[0] = 0xffff;
    targets[1] = 0xffff;
    targets[2] = 0xffff;
    targets[3] = 0xffff;

    end.x = aim->front.x * 70.0f + aim->source.x;
    end.y = aim->front.y * 70.0f + aim->source.y;
    end.z = aim->front.z * 70.0f + aim->source.z;
    GameProcessLineOfSightRaw(&origin, &end, collision, &entity, 1, 0, 0, 0, 0, 0, 0, 0);
    if (entity)
        memcpy(&end, collision, 12);
    CObjectPool* objects = ((CNetGame*)g_pNetGame)->pools->objects;
    WORD id = objects->FindInRay(40.0f, &origin, &end);
    if (id != 0xffff)
        targets[0] = id;

    float fx = aim->front.x * 70.0f;
    end.x = fx + aim->source.x;
    float fy = aim->front.y * 70.0f;
    end.y = fy + aim->source.y;
    float fz = aim->front.z * 70.0f;
    end.z = fz + aim->source.z;
    GameProcessLineOfSightRaw(&origin, &end, collision, &entity, 1, 0, 0, 1, 0, 0, 0, 0);
    if (entity)
        memcpy(&end, collision, 12);
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->pools->vehicles;
    id = vehicles->FindInRay(40.0f, &origin, &end, 1.0f);
    if (id != 0xffff)
        targets[1] = id;

    fx = aim->front.x * 70.0f;
    end.x = fx + aim->source.x;
    fy = aim->front.y * 70.0f;
    end.y = fy + aim->source.y;
    fz = aim->front.z * 70.0f;
    end.z = fz + aim->source.z;
    GameProcessLineOfSightRaw(&origin, &end, collision, &entity, 1, 1, 0, 1, 0, 0, 0, 0);
    if (entity)
        memcpy(&end, collision, 12);
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->pools->players;
    id = players->FindInRay(20.0f, &origin, &end, 0.75f);
    if (id != 0xffff)
        targets[2] = id;
    CActorPool* actors = ((CNetGame*)g_pNetGame)->pools->actors;
    id = actors->FindInRay(20.0f, &origin, &end, 0.75f);
    if (id != 0xffff)
        targets[3] = id;
    return true;
}

// 0x00004700
void CLocalPlayer::UpdateCameraTarget()
{
    if (!((CNetGame*)g_pNetGame)->updateCameraTarget)
    {
        m_state.cameraTargets[0] = 0xffff;
        m_state.cameraTargets[1] = 0xffff;
        m_state.cameraTargets[2] = 0xffff;
        m_state.cameraTargets[3] = 0xffff;
        return;
    }
    DWORD(WINAPI * tick)() = GetTickCount;
    if (tick() - m_state.cameraTargetTick <= 100)
        return;
    WORD targets[4];
    GetCameraTarget(targets);
    if (targets[0] != m_state.cameraTargets[0] || targets[1] != m_state.cameraTargets[1] || targets[2] != m_state.cameraTargets[2] || targets[3] != m_state.cameraTargets[3])
    {
        RakNet::BitStream stream;
        stream.Write((const char*)targets, 8);
        ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)"\xa8", &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
        memcpy(m_state.cameraTargets, targets, 8);
    }
    m_state.cameraTargetTick = tick();
}

// 0x00004850
void CLocalPlayer::DrawCameraTargetLabels()
{
    if (!g_commandCameraTargetLabels)
        return;
    char text[257];
    memset(text, 0, sizeof(text));
    g_deviceLabel->Begin();
    CMatrix matrix;
    CVector position;
    if (m_state.cameraTargets[0] != 0xffff)
    {
        sprintf(text, "CAMERA_TARGET_TYPE_OBJECT: ID(%u)", (unsigned)m_state.cameraTargets[0]);
        CObjectPool* objects = ((CNetGame*)g_pNetGame)->pools->objects;
        CEntity* entity = objects->Get(m_state.cameraTargets[0]);
        if (entity)
        {
            entity->GetMatrix(&matrix);
            if (g_deviceObjectEdit)
                ((CObjectEdit*)g_deviceObjectEdit)->RenderAxes(&matrix, 1.0f);
            position = matrix.position;
            g_deviceLabel->Draw(&position, text, 0xffd47b75, TRUE, FALSE);
        }
    }
    if (m_state.cameraTargets[1] != 0xffff)
    {
        sprintf(text, "CAMERA_TARGET_TYPE_VEHICLE: ID(%u)", (unsigned)m_state.cameraTargets[1]);
        CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->pools->vehicles;
        WORD id = m_state.cameraTargets[1];
        CEntity* entity = id < 2000 && vehicles->m_bNotEmpty[id] ? vehicles->m_pObjects[id] : 0;
        if (entity)
        {
            entity->GetMatrix(&matrix);
            if (g_deviceObjectEdit)
                ((CObjectEdit*)g_deviceObjectEdit)->RenderAxes(&matrix, 1.0f);
            position = matrix.position;
            g_deviceLabel->Draw(&position, text, 0xffd47b75, TRUE, FALSE);
        }
    }
    if (m_state.cameraTargets[2] != 0xffff)
    {
        sprintf(text, "CAMERA_TARGET_TYPE_PLAYER: ID(%u)", (unsigned)m_state.cameraTargets[2]);
        CPlayerPool* players = ((CNetGame*)g_pNetGame)->pools->players;
        WORD id = m_state.cameraTargets[2];
        CRemotePlayer* remote = id <= 1004 && players->players[id] ? players->players[id]->remote : 0;
        CEntity* entity = remote ? remote->m_state.ped : 0;
        if (entity)
        {
            entity->GetMatrix(&matrix);
            if (g_deviceObjectEdit)
                ((CObjectEdit*)g_deviceObjectEdit)->RenderAxes(&matrix, 1.0f);
            position = matrix.position;
            g_deviceLabel->Draw(&position, text, 0xffd47b75, TRUE, FALSE);
        }
    }
    if (m_state.cameraTargets[3] != 0xffff)
    {
        sprintf(text, "CAMERA_TARGET_TYPE_ACTOR: ID(%u)", (unsigned)m_state.cameraTargets[3]);
        CActorPool* actors = ((CNetGame*)g_pNetGame)->pools->actors;
        CEntity* entity = actors->Get(m_state.cameraTargets[3]);
        if (entity)
        {
            entity->GetMatrix(&matrix);
            if (g_deviceObjectEdit)
                ((CObjectEdit*)g_deviceObjectEdit)->RenderAxes(&matrix, 1.0f);
            position = matrix.position;
            g_deviceLabel->Draw(&position, text, 0xffd47b75, TRUE, FALSE);
        }
    }
    g_deviceLabel->End();
}

// R5 address to verify
inline WORD CLocalPlayer::GetAimedPlayer()
{
    CPed* ped = m_state.ped;
    if (!ped)
        return 0xffff;
    void* target = ped->GetAimedPed();
    if (!target)
        return 0xffff;
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    if (!pool)
        return 0xffff;
    return (WORD)pool->Find(target);
}

// R5 address to verify
inline WORD CLocalPlayer::GetAimedActor()
{
    CPed* ped = m_state.ped;
    if (!ped)
        return 0xffff;
    void* target = ped->GetAimedPed();
    if (!target)
        return 0xffff;
    CActorPool* pool = ((CNetGame*)g_pNetGame)->pools->actors;
    if (!pool)
        return 0xffff;
    return (WORD)pool->Find(target);
}

// 0x00004c50
CLocalPlayer::CLocalPlayer()
{
    DWORD(WINAPI * tick)() = GetTickCount;
    m_state.classSelectionTick = tick();
    m_state.headUpdateTick = tick();
    m_state.headTaskTick = tick();
    m_state.rcMode = 0;
    m_state.surfingMode = 0;
    m_state.surfingTick = tick();
    m_state.surfingContactState = 0;
    m_state.ped = g_pGame->GetPlayerPed();
    m_state.active = 0;
    m_state.wasted = 0;
    m_state.unknown131 = 0;
    m_state.zoneDisplayTick = 0;
    m_state.lastSendTick = tick();
    m_state.lastSpectatorSendTick = tick();
    m_state.lastChangedDataTick = tick();
    m_state.lastAimSendTick = m_state.lastSendTick;
    m_state.lastStatsSendTick = m_state.lastSendTick;
    m_state.spectating = 0;
    m_state.spectateType = 0;
    m_state.spectateId = 0xffffffff;
    m_state.classSelectionActive = 0;
    ResetData();
    BYTE* weapon = m_state.lastWeapons;
    DWORD* ammo = m_state.lastAmmo;
    unsigned slots = 13;
    do
    {
        *weapon++ = 0;
        *ammo++ = 0;
    }
    while (--slots);
    m_state.team = 0xff;
}

// 0x00004d30
void CLocalPlayer::SendUnoccupiedData(WORD id, BYTE seat)
{
    CNetGamePools* pools = ((CNetGame*)g_pNetGame)->pools;
    CPlayerPool* players = pools->players;
    CVehiclePool* vehicles = pools->vehicles;
    if (id >= 2000 || !vehicles->m_bNotEmpty[id])
        return;
    CVehicle* vehicle = vehicles->m_pObjects[id];
    RakNet::BitStream stream;
    CMatrix matrix;
    CVector speed, turnSpeed;
    vehicle->GetMatrix(&matrix);
    vehicle->GetSpeed(&speed);
    vehicle->GetTurnSpeed(&turnSpeed);
    UnoccupiedSyncData data;
    data.right = matrix.right;
    data.up = matrix.up;
    data.position = matrix.position;
    data.speed = speed;
    data.vehicle = id;
    data.turnSpeed = turnSpeed;
    data.seat = seat;
    data.health = vehicle->GetHealth();
    stream.Write((BYTE)209);
    stream.Write((char*)&data, 67);
    ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 1);
    const WORD localId = players->localId;
    *(WORD*)((BYTE*)vehicles + 0x8e34 + id * 2) = localId;
    vehicle->m_dwLocalUnoccupiedSync = 1;
}

// 0x00004f00
void CLocalPlayer::SendOnfootData()
{
    RakNet::BitStream stream;
    WORD leftRight, upDown;
    WORD keys = m_state.ped->GetKeys(&leftRight, &upDown);
    BYTE aim = m_state.ped->GetAim();
    CMatrix matrix;
    CVector speed;
    m_state.ped->GetMatrix(&matrix);
    m_state.ped->GetSpeed(&speed);
    LocalOnfootSyncData data;
    data.leftRight = leftRight;
    data.upDown = upDown;
    data.keys = keys;
    data.additionalKey = aim;
    data.position = matrix.position;
    GameQuaternionFromMatrixComponents4DA0(&matrix, &data.rotation);
    GameQuaternionNormalize(&data.rotation);
    if (FloatOffset(data.rotation.w, m_state.onfoot.rotation.w) < 0.00001f &&
        FloatOffset(data.rotation.x, m_state.onfoot.rotation.x) < 0.00001f &&
        FloatOffset(data.rotation.y, m_state.onfoot.rotation.y) < 0.00001f &&
        FloatOffset(data.rotation.z, m_state.onfoot.rotation.z) < 0.00001f)
        data.rotation = m_state.onfoot.rotation;
    data.health = (BYTE)(LONG)m_state.ped->GetHealth();
    data.armour = (BYTE)(LONG)m_state.ped->GetArmour();
    data.weapon = m_state.ped->GetCurrentWeapon();
    data.specialAction = GetSpecialAction();
    data.speed = speed;
    if (m_state.surfingMode)
    {
        data.surfingOffset.x = m_state.surfingOffset.x;
        data.surfingOffset.y = m_state.surfingOffset.y;
        data.surfingOffset.z = m_state.surfingOffset.z;
        data.surfingVehicle = m_state.surfingId;
    }
    else
    {
        data.surfingOffset.x = 0;
        data.surfingOffset.y = 0;
        data.surfingOffset.z = 0;
        data.surfingVehicle = 0;
    }
    data.animation = m_state.animation;
    m_state.animationSent = 1;
    if (GetTickCount() - m_state.lastChangedDataTick > 500 || memcmp(&m_state.onfoot, &data, 68))
    {
        m_state.lastChangedDataTick = GetTickCount();
        stream.Write((BYTE)207);
        stream.Write((char*)&data, 68);
        ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 1);
        memcpy(&m_state.onfoot, &data, 68);
    }
}

// 0x00005210
void CLocalPlayer::SendAimData()
{
    RakNet::BitStream stream;
    CameraAim* aim = GetPed()->GetCameraAim();
    LocalAimSyncData data;
    CPed* aimPed = GetPed();
    if (!aimPed->m_nPlayerNumber)
        data.cameraMode = AimStuff::GetCameraMode();
    else
        data.cameraMode = AimStuff::GetPlayerCameraMode(aimPed->m_nPlayerNumber);
    memcpy(data.vectors, aim, 24);
    data.aimZ = GetPed()->GetAimZ();
    volatile float zoom = AimStuff::GetCameraExtZoom();
    data.aspect = (BYTE)(int)(AimStuff::GetAspectRatio() * 255.0f);
    data.zoom = (int)(zoom * 63.0f);
    DWORD* slot = (DWORD*)GetPed()->GetCurrentWeaponSlot();
    if (slot[1] == 2)
        data.weaponState = 3;
    else
        data.weaponState = (slot[2] > 1) ? 2 : slot[2];
    if (HasDataChanged(&m_state.aim, &data, 31))
    {
        stream.Write((BYTE)203);
        stream.Write((char*)&data, 31);
        ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 1);
        memcpy(&m_state.aim, &data, 31);
    }
}

// 0x000053d0
void CLocalPlayer::SendTrailerData(WORD id)
{
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->pools->vehicles;
    if (id >= 2000 || !vehicles->m_bNotEmpty[id])
        return;
    CVehicle* vehicle = vehicles->m_pObjects[id];
    if (!vehicle)
        return;
    CMatrix matrix;
    GameQuaternion rotation;
    vehicle->GetMatrix(&matrix);
    GameQuaternionFromMatrixComponents4DA0(&matrix, &rotation);
    GameQuaternionNormalize(&rotation);
    LocalTrailerSyncData data;
    data.rotation = rotation;
    data.vehicle = id;
    data.position = matrix.position;
    vehicle->GetSpeed(&data.speed);
    vehicle->GetTurnSpeed(&data.turnSpeed);
    if (GetTickCount() - m_state.lastChangedDataTick > 500 || memcmp(&m_state.trailer, &data, sizeof(data)) != 0)
    {
        m_state.lastChangedDataTick = GetTickCount();
        RakNet::BitStream stream;
        stream.Write((BYTE)210);
        stream.Write((char*)&data, sizeof(data));
        ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 1);
        m_state.trailer = data;
    }
}

// 0x00005590
void CLocalPlayer::SendPassengerData()
{
    RakNet::BitStream stream;
    WORD leftRight, upDown;
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->pools->vehicles;
    WORD keys = m_state.ped->GetKeys(&leftRight, &upDown);
    BYTE aim = m_state.ped->GetAim();
    LocalPassengerSyncData data;
    memset(&data, 0, sizeof(data));
    data.vehicle = vehicles->Find(m_state.ped->GetVehicle());
    if (data.vehicle == 0xffff)
        return;
    data.leftRight = leftRight;
    data.upDown = upDown;
    data.keys = keys;
    data.additionalKey = aim;
    data.health = (BYTE)(LONG)m_state.ped->GetHealth();
    data.armour = (BYTE)(LONG)m_state.ped->GetArmour();
    data.seat = m_state.ped->GetVehicleSeatIndex();
    if (m_state.ped->HasDanceState())
        data.cuffed = 1;
    else
        data.cuffed = 0;
    data.driveBy = m_state.passengerDriveby;
    data.weapon = m_state.ped->GetCurrentWeapon();
    CMatrix matrix;
    m_state.ped->GetMatrix(&matrix);
    data.position = matrix.position;
    if (HasDataChanged(&m_state.passenger, &data, 24))
    {
        stream.Write((BYTE)211);
        stream.Write((char*)&data, 24);
        ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 1);
        memcpy(&m_state.passenger, &data, 24);
    }
    DWORD delay = 1000;
    if (m_state.passengerDriveby)
        delay = 100;
    if (GetTickCount() - m_state.lastAimSendTick > delay)
    {
        m_state.lastAimSendTick = GetTickCount();
        SendAimData();
    }
}

// 0x00005810
void CLocalPlayer::WastedNotification()
{
    RakNet::BitStream stream;
    WORD killer;
    BYTE reason = GetPed()->GetDeathInfo(&killer);
    stream.Write(reason);
    stream.Write(killer);
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)"5", &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// 0x000058d0
void CLocalPlayer::RequestClass(int selection)
{
    RakNet::BitStream stream;
    stream.Write(selection);
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)"\x80", &stream, HIGH_PRIORITY, RELIABLE, 0, false);
}

// 0x00005970
void CLocalPlayer::SendInteriorChange(BYTE interior)
{
    m_state.interior = interior;
    RakNet::BitStream stream;
    stream.Write(interior);
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)"v", &stream, HIGH_PRIORITY, RELIABLE, 0, false);
}

// 0x00005a10
void CLocalPlayer::Chat(char* text)
{
    BYTE length = (BYTE)strlen(text);
    RakNet::BitStream stream;
    stream.Write(length);
    stream.Write(text, length);
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)"e", &stream, HIGH_PRIORITY, RELIABLE, 0, false);
}

// 0x00005ad0
void CLocalPlayer::EnterVehicle(WORD vehicle, BOOL passenger)
{
    RakNet::BitStream stream;
    BYTE flag = 0;
    if (passenger)
        flag = 1;
    stream.Write(vehicle);
    stream.Write(flag);
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)"\x1a", &stream, HIGH_PRIORITY, RELIABLE_SEQUENCED, 0, false);
    // Native looks up the vehicle only after sending, even for invalid IDs.
    CVehiclePool* vehicles = *(CVehiclePool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x0);
    if (vehicle < 2000 && vehicles->m_bNotEmpty[vehicle])
    {
        CVehicle* object = vehicles->m_pObjects[vehicle];
        if (object && object->IsTrainPart())
        {
            const DWORD handle = object->m_nHandle;
            Scripting::ProcessCommand(&g_localTrainCameraCommand, handle, 3, 2);
            g_localTrainCameraTick = GetTickCount();
        }
    }
}

// 0x00005bf0
void CLocalPlayer::ExitVehicle(int vehicle)
{
    RakNet::BitStream stream;
    CVehiclePool* vehicles = *(CVehiclePool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x0);
    WORD id = (WORD)vehicle;
    if (id < 2000 && vehicles->m_bNotEmpty[id])
    {
        CVehicle* object = vehicles->m_pObjects[id];
        if (object)
        {
            if (!GetPed()->IsPassenger())
                m_state.lastVehicle = id;
            if (object->IsTrainPart())
                g_pGame->m_pCamera->Restore();
            if (!object->IsRC())
            {
                stream.Write(id);
                ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)"\x9a", &stream, HIGH_PRIORITY, RELIABLE_SEQUENCED, 0, false);
            }
        }
    }
}

// 0x00005d00
void CLocalPlayer::SendStats()
{
    RakNet::BitStream stream;
    int money = g_pGame->GetPlayerMoney();
    DWORD drunk = GetPed()->GetDrunkLevel();
    stream.Write((BYTE)205);
    stream.Write(money);
    stream.Write(drunk);
    ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE, 0);
}

// 0x00005de0
void CLocalPlayer::ProcessVehicleDamage(WORD id)
{
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->pools->vehicles;
    if (id >= 2000 || !vehicles->m_bNotEmpty[id])
        return;
    CVehicle* vehicle = vehicles->m_pObjects[id];
    if (!vehicle)
        return;
    if (id != m_state.damageVehicle)
    {
        m_state.panelsDamage = vehicle->GetPanelsDamage();
        m_state.doorsDamage = vehicle->GetDoorsDamage();
        m_state.lightsDamage = vehicle->GetLightsDamage();
        m_state.tiresDamage = vehicle->GetTires();
        m_state.damageVehicle = id;
        return;
    }
    if (m_state.panelsDamage == vehicle->GetPanelsDamage() && m_state.doorsDamage == vehicle->GetDoorsDamage() && m_state.lightsDamage == vehicle->GetLightsDamage() &&
        m_state.tiresDamage == vehicle->GetTires())
        return;
    m_state.panelsDamage = vehicle->GetPanelsDamage();
    m_state.doorsDamage = vehicle->GetDoorsDamage();
    m_state.lightsDamage = vehicle->GetLightsDamage();
    m_state.tiresDamage = vehicle->GetTires();
    RakNet::BitStream stream;
    WORD sentId = m_state.damageVehicle;
    stream.Write(sentId);
    DWORD panels = m_state.panelsDamage;
    stream.Write(panels);
    DWORD doors = m_state.doorsDamage;
    stream.Write(doors);
    BYTE lights = m_state.lightsDamage;
    stream.Write(lights);
    BYTE tires = m_state.tiresDamage;
    stream.Write(tires);
    STATIC_ASSERT(HIGH_PRIORITY == 1 && RELIABLE == 8);
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)"j", &stream, HIGH_PRIORITY, RELIABLE, 0, false);
}

// 0x00005ff0
void CLocalPlayer::NextClass()
{
    if (!m_state.classSelectionActive)
        return;
    m_state.spawnPermission = 0;
    CMatrix matrix;
    m_state.ped->GetMatrix(&matrix);
    CNetGameSettings* settings = ((CNetGame*)g_pNetGame)->settings;
    DWORD selection = *(DWORD*)&m_state.selectedClass;
    if (selection == settings->spawnsAvailable - 1)
        m_state.selectedClass = 0;
    else
        m_state.selectedClass++;
    g_pGame->m_pAudio->Play(1052, matrix.position.x, matrix.position.y, matrix.position.z);
    RequestClass(m_state.selectedClass);
}

// 0x00006080
void CLocalPlayer::PrevClass()
{
    if (!m_state.classSelectionActive)
        return;
    m_state.spawnPermission = 0;
    CMatrix matrix;
    m_state.ped->GetMatrix(&matrix);
    if (!m_state.selectedClass)
        m_state.selectedClass = ((CNetGame*)g_pNetGame)->settings->spawnsAvailable - 1;
    else
        --m_state.selectedClass;
    g_pGame->m_pAudio->Play(1053, matrix.position.x, matrix.position.y, matrix.position.z);
    RequestClass(m_state.selectedClass);
}

// 0x00006100
void CLocalPlayer::ProcessClassSelection()
{
    if (!g_pGame->IsMenuVisible())
    {
        g_pGame->EnableHUD(FALSE);
        g_pGame->SetCursorMode(2, FALSE);
    }
    if (g_renderDialog && g_renderDialog->active)
        return;
    if (!m_state.classSelectionActive)
    {
        *((BYTE*)g_renderSecondDialog + 0x13) = 1;
        RECT rectangle;
        GetClientRect((*(HWND*)0x00c97c1c), &rectangle);
        BYTE* dialog = (BYTE*)g_renderSecondDialog;
        g_renderSecondDialog->SetLocation(rectangle.right / 2 - *(int*)(dialog + 0x11e) / 2, rectangle.bottom - *(int*)(dialog + 0x122) - 50);
        m_state.classSelectionActive = 1;
        RequestClass(m_state.selectedClass);
        return;
    }
    if (GetTickCount() - m_state.initialSelectionTick < 2000)
        return;
    if (!m_state.waitingForSpawnReply)
    {
        if (!m_state.spawnPermission)
            return;
        if ((GetAsyncKeyState(VK_SHIFT) & 0x8000) && !g_pInput->m_bEnabled)
        {
            RequestSpawn();
            return;
        }
    }
    if (!m_state.spawnPermission)
        return;
    DWORD elapsed = GetTickCount() - m_state.classSelectionTick;
    if ((GetAsyncKeyState(VK_LEFT) & 0x8000) && elapsed > 250)
    {
        m_state.classSelectionTick = GetTickCount();
        PrevClass();
        return;
    }
    if ((GetAsyncKeyState(VK_RIGHT) & 0x8000) && elapsed > 250)
    {
        m_state.classSelectionTick = GetTickCount();
        NextClass();
    }
}

// 0x00006290
void CLocalPlayer::UpdateWeapons()
{
    BYTE weapon = (BYTE)m_state.ped->GetCurrentWeapon();
    bool changed = false;
    WORD player = GetAimedPlayer();
    WORD actor = GetAimedActor();
    if (player != m_state.aimedPlayer || actor != m_state.aimedActor)
    {
        m_state.aimedPlayer = player;
        m_state.aimedActor = actor;
        changed = true;
    }
    else if (weapon == m_state.currentWeapon && GetTickCount() - m_state.weaponsUpdateTick < 100)
        return;
    if (weapon != m_state.currentWeapon)
        m_state.currentWeapon = weapon;
    RakNet::BitStream stream;
    BYTE packet = 204;
    stream.Write(packet);
    stream.Write(m_state.aimedPlayer);
    stream.Write(m_state.aimedActor);
    BYTE index;
    DWORD offset;
    for (index = 0, offset = 0; index < 13; offset += 0x1c, ++index)
    {
        BYTE* slot = (BYTE*)m_state.ped->m_pGamePed + offset;
        if ((DWORD)m_state.lastWeapons[index] != *(DWORD*)(slot + 0x5a0) || m_state.lastAmmo[index] != *(DWORD*)(slot + 0x5ac))
        {
            m_state.lastWeapons[index] = *(BYTE*)(slot + 0x5a0);
            m_state.lastAmmo[index] = *(DWORD*)((BYTE*)m_state.ped->m_pGamePed + offset + 0x5ac);
            stream.Write(index);
            stream.Write(m_state.lastWeapons[index]);
            stream.Write((WORD)m_state.lastAmmo[index]);
            changed = true;
        }
    }
    if (changed)
    {
        m_state.weaponsUpdateTick = GetTickCount();
        ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE, 0);
    }
}

void CLocalPlayer::ProcessSpectating()
{
    RakNet::BitStream stream;
    WORD leftRight, upDown;
    WORD keys = m_state.ped->GetKeys(&leftRight, &upDown);
    CMatrix matrix;
    CCamera* camera = g_pGame->m_pCamera;
    camera->GetMatrix(&matrix);
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->pools->players;
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->pools->vehicles;
    if (!players || !vehicles)
        return;
    SpectatorSyncData data;
    data.position = matrix.position;
    data.leftRight = leftRight;
    data.upDown = upDown;
    data.keys = keys;
    if (GetTickCount() - m_state.lastSpectatorSendTick > GetOnFootSendRate())
    {
        m_state.lastSpectatorSendTick = GetTickCount();
        BYTE packet = 212;
        stream.Write(packet);
        stream.Write((const char*)&data, sizeof(data));
        ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE, 1);
        if (GetTickCount() - m_state.lastAimSendTick > GetOnFootSendRate() * 2)
        {
            m_state.lastAimSendTick = GetTickCount();
            SendAimData();
        }
    }
    g_pGame->EnableHUD(FALSE);
    GetPed()->SetHealth(100.0f);
    GetPed()->Teleport(data.position.x, data.position.y, data.position.z + 20.0f);
    if (m_state.spectateType == 1 && !((*(WORD*)&m_state.spectateId >= 1004) ? 0 : players->connected[*(WORD*)&m_state.spectateId]))
    {
        m_state.spectateType = 0;
        m_state.spectateProcessed = 0;
    }
    if (m_state.spectateType == 1)
    {
        WORD id = *(WORD*)&m_state.spectateId;
        if ((id >= 1004) ? 0 : players->connected[id])
        {
            if (!players->GetPlayer(id)->IsActive() || players->GetPlayer(id)->m_state.playerState == 32)
            {
                m_state.spectateType = 0;
                m_state.spectateProcessed = 0;
            }
        }
    }
    if (m_state.spectateProcessed)
        return;
    if (!m_state.spectateType)
    {
        GetPed()->WarpFromVehicle(0.0f, 0.0f, 10.0f);
        g_pGame->m_pCamera->Set(50.0f, 50.0f, 50.0f, 0.0f, 0.0f, 0.0f);
        g_pGame->m_pCamera->PointAt(60.0f, 60.0f, 50.0f, 2);
        m_state.spectateProcessed = 1;
    }
    else if (m_state.spectateType == 1)
    {
        WORD id = *(WORD*)&m_state.spectateId;
        if (!players->IsConnected(id))
            return;
        CPed* ped = players->GetPlayer(id)->m_state.ped;
        if (!ped)
            return;
        Scripting::ProcessCommand(&g_localPedCameraCommand, ped->m_nHandle, (DWORD)m_state.spectateCameraMode, 2);
        m_state.spectateProcessed = 1;
    }
    else if (m_state.spectateType == 2)
    {
        WORD id = *(WORD*)&m_state.spectateId;
        if (!vehicles->DoesExist(id))
            return;
        CVehicle* vehicle = vehicles->Get(id);
        if (!vehicle)
            return;
        const DWORD handle = vehicle->m_nHandle;
        Scripting::ProcessCommand(&g_localTrainCameraCommand, handle, (DWORD)m_state.spectateCameraMode, 2);
        m_state.spectateProcessed = 1;
    }
}

// 0x000068a0
void CLocalPlayer::SendTakeDamage(WORD player, float damage, DWORD weapon, DWORD bodyPart)
{
    // Native scales and stores the float before constructing the stream.
    damage *= 0.33f;
    RakNet::BitStream stream;
    stream.Write1();
    stream.Write(player);
    stream.Write(damage);
    stream.Write(weapon);
    stream.Write(bodyPart);
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)"s", &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// 0x000069b0
void CLocalPlayer::SendGiveDamage(WORD player, float damage, DWORD weapon, DWORD bodyPart)
{
    damage *= 0.33f;
    RakNet::BitStream stream;
    stream.Write0();
    stream.Write(player);
    stream.Write(damage);
    stream.Write(weapon);
    stream.Write(bodyPart);
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)"s", &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// R5 address to verify
void CLocalPlayer::SendActorDamage(WORD actor, float damage, DWORD weapon, DWORD bodyPart)
{
    RakNet::BitStream stream;
    stream.Write0();
    stream.Write(actor);
    stream.Write(damage);
    stream.Write(weapon);
    stream.Write(bodyPart);
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)"\xb1", &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// R5 address to verify
void CLocalPlayer::SendBullet(PedBulletData* data)
{
    CPed* ped = m_state.ped;
    if (!ped)
        return;
    BYTE type = 0;
    WORD id = 0xffff;
    BulletSyncData payload;
    memset(&payload, 0, sizeof(payload));
    if ((BYTE)ped->GetCurrentWeapon() == 34 && !data->entity)
        return;
    if (data->entity)
    {
        CNetGamePools* pools = ((CNetGame*)g_pNetGame)->pools;
        CPlayerPool* players = pools->players;
        CVehiclePool* vehicles = pools->vehicles;
        CObjectPool* objects = pools->objects;
        // Native requires player and vehicle pools, but does not check objects.
        if (players && vehicles)
        {
            WORD playerId = players->Find(data->entity);
            if (playerId != 0xffff)
            {
                type = 1;
                id = playerId;
            }
            else
            {
                WORD vehicleId = vehicles->Find(data->entity);
                if (vehicleId != 0xffff)
                {
                    type = 2;
                    id = vehicleId;
                }
                else
                {
                    WORD objectId = objects->GetId(data->entity);
                    if (objectId != 0xffff)
                    {
                        type = 3;
                        id = objectId;
                    }
                    else
                    {
                        BYTE* backend = (BYTE*)data->entity;
                        CVector world;
                        world.x = 0;
                        world.y = 0;
                        world.z = 0;
                        CMatrix* matrix = *(CMatrix**)(backend + 0x14);
                        if (matrix)
                        {
                            GameTransformPoint(&world, matrix, &data->offset);
                            data->offset.x = world.x;
                            data->offset.y = world.y;
                            data->offset.z = world.z;
                        }
                        else
                        {
                            data->offset.x = *(float*)(backend + 4) + data->offset.x;
                            data->offset.y = *(float*)(backend + 8) + data->offset.y;
                            data->offset.z = *(float*)(backend + 0xc) + data->offset.z;
                        }
                    }
                }
            }
        }
    }
    payload.type = type;
    payload.targetId = id;
    payload.origin.x = data->origin.x;
    payload.origin.y = data->origin.y;
    payload.origin.z = data->origin.z;
    payload.target.x = data->target.x;
    payload.target.y = data->target.y;
    payload.target.z = data->target.z;
    payload.offset.x = data->offset.x;
    payload.offset.y = data->offset.y;
    payload.offset.z = data->offset.z;
    payload.weapon = (BYTE)m_state.ped->GetCurrentWeapon();
    RakNet::BitStream stream;
    BYTE packet = 206;
    stream.Write(packet);
    stream.Write((const char*)&payload, 40);
    STATIC_ASSERT(HIGH_PRIORITY == 1 && UNRELIABLE_SEQUENCED == 7);
    ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 0);

}

// 0x00006e00
bool CLocalPlayer::ProcessUnoccupiedSync(WORD id, CVehicle* vehicle)
{
    GetTickCount();
    BYTE* backend = (BYTE*)vehicle->m_pGameVehicle;
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->pools->players;
    if (!backend || !m_state.ped || vehicle->IsTrainPart())
        return false;
    BYTE* driver = *(BYTE**)(backend + 0x460);
    if (driver && (*(DWORD*)(driver + 0x46c) & 0x100))
    {
        vehicle->m_dwLocalUnoccupiedSync = 0;
        vehicle->m_dwRemoteUnoccupiedSync = 0;
        return false;
    }
    if (vehicle->GetDistanceToLocalPlayer() > 90.0f ||
        vehicle->IsStationary() ||
        vehicle->GetTractor() != 0)
    {
        vehicle->m_dwLocalUnoccupiedSync = 0;
        vehicle->m_dwRemoteUnoccupiedSync = 0;
        return false;
    }
    for (int seat = 0; seat <= 7; ++seat)
    {
        BYTE* passenger = *(BYTE**)(backend + 0x464 + seat * 4);
        if (passenger && !*(DWORD*)(passenger + 0x598))
        {
            if (passenger == *(BYTE**)((BYTE*)m_state.ped + 0x2a4))
            {
                SendUnoccupiedData(id, (BYTE)(seat + 1));
                return true;
            }
            return false;
        }
    }
    int closest = 0;
    float best = 100000.0f;
    int largest = players->largestId;
    if (largest < players->localId)
        largest = players->localId;
    for (int index = 0; index <= largest; ++index)
    {
        CPed* ped;
        if (index == players->localId)
            ped = m_state.ped;
        else
        {
            WORD player = (WORD)index;
            if (player > 1004 || !players->players[player] || !players->players[player]->remote)
                continue;
            ped = players->players[player]->remote->m_state.ped;
        }
        if (!ped || !ped->DoesExist())
            continue;
        float distance = ped->GetDistanceToEntity(vehicle);
        if (index != 0)
        {
            if (distance < best)
            {
                best = distance;
                closest = index;
            }
        }
        else
            best = distance;
    }
    if (closest == players->localId && best <= 90.0f)
    {
        SendUnoccupiedData(id, 0);
        return true;
    }
    return false;
}

// 0x00006fe0
void CLocalPlayer::ProcessPassengerEntry()
{
    BYTE* keys = (BYTE*)KeyStuff::GetInternalKeys();
    WORD enter = *(WORD*)(keys + 0x10);
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->pools->vehicles;
    if (!enter || *(WORD*)(keys + 0x40))
        return;
    WORD id = vehicles->FindNearestToLocalPlayer();
    if (id >= 2000 || !vehicles->m_bNotEmpty[id])
        return;
    CVehicle* vehicle = vehicles->Get(id);
    if (!(vehicle->GetDistanceToLocalPlayer() < 8.0f))
        return;
    if ((BYTE)m_state.ped->GetCurrentWeapon() == 46)
        m_state.ped->SetArmedWeapon(0, 0);
    m_state.ped->EnterVehicle(vehicle->m_nHandle, TRUE);
    EnterVehicle(id, TRUE);
}

// 0x00007080
void CLocalPlayer::SendIncarData()
{
    RakNet::BitStream stream;
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->pools->vehicles;
    WORD leftRight, upDown;
    WORD keys = m_state.ped->GetKeys(&leftRight, &upDown);
    BYTE aim = m_state.ped->GetAim();
    LocalIncarSyncData data;
    memset(&data, 0, sizeof(data));
    if (!m_state.ped)
        return;
    data.vehicle = vehicles->Find(m_state.ped->GetVehicle());
    if (data.vehicle == 0xffff)
        return;
    data.leftRight = leftRight;
    data.upDown = upDown;
    data.keys = keys;
    data.additionalKey = aim;
    if (!vehicles->DoesExist(data.vehicle))
        return;
    CVehicle* vehicle = vehicles->m_pObjects[data.vehicle];
    if (!vehicle)
        return;
    CMatrix matrix;
    CVector speed;
    GameQuaternion rotation;
    vehicle->GetMatrix(&matrix);
    vehicle->GetSpeed(&speed);
    GameQuaternionFromMatrixComponents4DA0(&matrix, &rotation);
    GameQuaternionNormalize(&rotation);
    data.rotation = rotation;
    if (FloatOffset(data.rotation.w, m_state.incar.rotation.w) < 0.00001f &&
        FloatOffset(data.rotation.x, m_state.incar.rotation.x) < 0.00001f &&
        FloatOffset(data.rotation.y, m_state.incar.rotation.y) < 0.00001f &&
        FloatOffset(data.rotation.z, m_state.incar.rotation.z) < 0.00001f)
        data.rotation = m_state.incar.rotation;
    data.position = matrix.position;
    data.speed = speed;
    data.health = vehicle->GetHealth();
    data.pedHealth = (BYTE)(LONG)m_state.ped->GetHealth();
    data.armour = (BYTE)(LONG)m_state.ped->GetArmour();
    data.weapon = m_state.ped->GetCurrentWeapon();
    data.trailer = 0;
    CVehicle* trailer = vehicle->GetTrailer();
    if (trailer && trailer->m_pGameVehicle && trailer->GetTractor() == vehicle)
    {
        vehicle->SetTrailer(trailer);
        data.trailer = vehicles->Find(trailer->m_pGameVehicle);
    }
    else
        vehicle->SetTrailer(0);
    if (vehicle->GetModelIndex() == 520)
        data.modelData = vehicle->GetHydraThrusters();
    else if (vehicle->GetModelIndex() == 538 || vehicle->GetModelIndex() == 537 || vehicle->GetModelIndex() == 449)
        *(float*)&data.modelData = vehicle->GetTrainSpeed();
    else if (vehicle->GetSubtype() == 2 || vehicle->GetSubtype() == 6)
        *(float*)&data.modelData = vehicle->GetBikeLeanAngle();
    else
        data.modelData = 0;
    data.siren = vehicle->SirenEnabled() != 0;
    data.landingGear = vehicle->GetLandingGearState() != 0;
    if (HasDataChanged(&m_state.incar, &data, 63))
    {
        stream.Write((BYTE)200);
        stream.Write((char*)&data, 63);
        ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 1);
        memcpy(&m_state.incar, &data, 63);
    }
    if (data.trailer && data.trailer < 2000)
        SendTrailerData(data.trailer);
    if (vehicle->HasTurret() || GetTickCount() - m_state.lastAimSendTick > 1000)
    {
        m_state.lastAimSendTick = GetTickCount();
        SendAimData();
    }
}

// 0x000074c0
BOOL CLocalPlayer::Process()
{
    if (m_state.active && m_state.ped)
    {
        g_deviceSpawnScreen->SetText(0);
        if ((!m_state.wasted && m_state.ped->GetState() == 54) || m_state.ped->IsDead())
        {
            DWORD classSelection = m_state.wantsAnotherClass;
            if (m_state.spectating && !classSelection)
                Spawn();
            else if (classSelection)
            {
                m_state.active = 0;
                m_state.hasSpawnInfo = 0;
            }
            m_state.spectating = 0;
            m_state.spectateType = 0;
            m_state.spectateId = 0xffffffff;
            m_state.spectateProcessed = 0;
            if (m_state.ped->DoesDancing())
                m_state.ped->StopDancing();
            if (m_state.ped->UsingCellphone())
                m_state.ped->EnableCellphone(FALSE);
            if (m_state.ped->DoesUrinating())
                m_state.ped->StopUrinating();
            if (m_state.ped->GetHeldObjectType())
                m_state.ped->DropStuff();
            m_state.ped->SetDrunkLevel(0);
            m_state.ped->SetControllable(TRUE);
            if (m_state.rcMode)
            {
                m_state.rcMode = 0;
                m_state.ped->Add();
            }
            if (m_state.ped->IsInVehicle() && !m_state.ped->IsPassenger())
            {
                SendIncarData();
                CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->pools->vehicles;
                m_state.lastVehicle = vehicles->Find(m_state.ped->GetVehicle());
            }
            m_state.ped->ExtinguishPedAndVehicleFire();
            WastedNotification();
            m_state.active = 0;
            m_state.wasted = 1;
            g_pGame->EnableZoneDisplaying(0);
            return TRUE;
        }
        WORD leftRight, upDown;
        WORD keys = m_state.ped->GetKeys(&leftRight, &upDown);
        DrawCameraTargetLabels();
        if (m_state.ped->DoesDancing())
        {
            g_pGame->EnableHUD(FALSE);
            m_state.ped->ProcessDancing();
            if (*(WORD*)((BYTE*)KeyStuff::GetInternalKeys() + 0x1e))
                m_state.ped->StopDancing();
        }
        if (m_state.ped->HasDanceState())
            m_state.ped->ProcessDancePoseWeapon();
        if (m_state.ped->HasDanceStyle())
            m_state.ped->ProcessSecondaryPoseWeapon();
        if (m_state.ped->DoesHandsUp() && *(WORD*)((BYTE*)KeyStuff::GetInternalKeys() + 0x1e))
            m_state.ped->SetControllable(TRUE);
        if ((m_state.ped->DoesUrinating() && *(WORD*)((BYTE*)KeyStuff::GetInternalKeys() + 0x1e)) || (m_state.ped->DoesUrinating() && m_state.ped->IsInVehicle()))
            m_state.ped->StopUrinating();
        if (m_state.ped->GetHeldObjectType())
        {
            if (!*(WORD*)((BYTE*)KeyStuff::GetInternalKeys() + 0x1e) && !m_state.ped->IsInVehicle())
                m_state.ped->ApplyStuff();
            else
                m_state.ped->DropStuff();
        }
        m_state.ped->ProcessDrunk();
        if (m_state.ped->IsInVehicle() && m_state.ped->DoesDancing())
            m_state.ped->StopDancing();
        m_state.ped->ResetLocalControlWord();
        DWORD animation = m_state.ped->GetPackedAnimation();
        if (!animation)
        {
            if (m_state.animation && m_state.animationSent)
                m_state.animation = 0;
        }
        else
        {
            m_state.animation = animation;
            m_state.animationSent = 0;
        }
        DWORD(WINAPI * const tick)() = GetTickCount;
        DWORD now = tick();
        if (g_localTrainCameraTick != 0xffffffff && now - g_localTrainCameraTick > 5000 && !m_state.ped->IsInVehicle())
        {
            g_pGame->m_pCamera->Restore();
            g_localTrainCameraTick = 0xffffffff;
        }
        if ((int)now >= *(int*)&m_state.zoneDisplayTick)
            g_pGame->EnableZoneDisplaying(((CNetGame*)g_pNetGame)->settings->zoneNames);
        g_pGame->ProcessCheckpoints();
        if (now - m_state.lastStatsSendTick > 1000)
        {
            SendStats();
            m_state.lastStatsSendTick = now;
        }
        UpdateWeapons();
        BYTE interior = g_pGame->GetCurrentInterior();
        if (interior != m_state.interior)
            SendInteriorChange(interior);
        UpdateCameraTarget();
        if (m_state.spectating)
        {
            ProcessSpectating();
            m_state.passengerDriveby = 0;
        }
        else if (m_state.ped->GetState() == 50 && !m_state.ped->IsPassenger())
        {
            m_state.ped->RemoveWeaponWhenEnteringVehicle();
            ProcessHead();
            ProcessVehicleWorldBoundaries();
            if (now - m_state.lastAimSendTick > 1000)
            {
                m_state.lastAimSendTick = now;
                SendAimData();
            }
            CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->pools->vehicles;
            if (vehicles)
                m_state.currentVehicle = vehicles->Find(m_state.ped->GetVehicle());
            WORD id = m_state.currentVehicle;
            CVehicle* vehicle = vehicles->Get(id);
            ProcessVehicleDamage(id);
            if (vehicle && !m_state.rcMode && vehicle->IsRC())
            {
                m_state.ped->Remove();
                m_state.rcMode = 1;
            }
            if (m_state.rcMode)
            {
                if (!vehicle)
                {
                    m_state.ped->SetHealth(0.0f);
                    m_state.ped->Kill();
                }
                if (m_state.rcMode && vehicle && vehicle->GetHealth() == 0.0f)
                {
                    m_state.ped->SetHealth(0.0f);
                    m_state.ped->Kill();
                }
            }
            DWORD rate = GetInCarSendRate();
            if (now - m_state.lastSendTick > rate)
            {
                m_state.lastSendTick = tick();
                SendIncarData();
            }
            m_state.passengerDriveby = 0;
        }
        else if (m_state.ped->GetState() == 1 || m_state.ped->GetState() == 12)
        {
            ProcessSurfing();
            ProcessHead();
            if (m_state.rcMode)
            {
                m_state.rcMode = 0;
                m_state.ped->Add();
            }
            ProcessPassengerEntry();
            ProcessWorldBoundaries();
            if (m_state.currentVehicle != 0xffff)
            {
                m_state.lastVehicle = m_state.currentVehicle;
                m_state.currentVehicle = 0xffff;
            }
            if (NeedsToSendOnfootData(keys, upDown, leftRight) || now - m_state.lastSendTick > GetOnFootSendRate())
            {
                m_state.lastSendTick = tick();
                SendOnfootData();
            }
            BOOL sendAim = FALSE;
            if (!(keys & 0x84))
            {
                if (now - m_state.lastAimSendTick > 1000)
                    sendAim = TRUE;
            }
            else if (g_netStatsShotCompMode == 2)
            {
                if (now - m_state.lastAimSendTick > g_localAimSendRate)
                    sendAim = TRUE;
            }
            else if (now - m_state.lastAimSendTick > 100)
                sendAim = TRUE;
            if (sendAim)
            {
                m_state.lastAimSendTick = now;
                SendAimData();
            }
            m_state.passengerDriveby = 0;
        }
        else if (m_state.ped->GetState() == 50 && m_state.ped->IsPassenger())
        {
            ProcessHead();
            if (m_state.rcMode)
            {
                m_state.rcMode = 0;
                m_state.ped->Add();
            }
            BYTE* pad = (BYTE*)KeyStuff::GetInternalKeys();
            m_state.ped->GetCurrentWeapon();
            if (!m_state.passengerDriveby)
            {
                if (*(WORD*)(pad + 0x24) && m_state.ped->EnablePassengerDrivebyMode())
                    m_state.passengerDriveby = 1;
            }
            else if ((BYTE)m_state.ped->GetCurrentWeapon() == 0 || !m_state.ped->CurrentWeaponHasAmmo())
            {
                if (m_state.passengerDriveby)
                {
                    m_state.ped->StopGangDrivebyTask();
                    m_state.passengerDriveby = 0;
                }
            }
            DWORD rate = GetInCarSendRate();
            if (now - m_state.lastSendTick > rate)
            {
                m_state.lastSendTick = tick();
                SendPassengerData();
            }
        }
    }
    if (!m_state.active && m_state.ped && (int)m_state.ped->GetDrunkLevel() > 0)
    {
        m_state.ped->SetDrunkLevel(0);
        m_state.ped->ProcessDrunk();
    }
    if (m_state.spectating && !m_state.active)
    {
        if (m_state.classSelectionActive == 1)
        {
            m_state.classSelectionActive = 0;
            if (g_renderSecondDialog)
                *((BYTE*)g_renderSecondDialog + 0x13) = 0;
            g_pGame->SetCursorMode(0, FALSE);
        }
        ProcessSpectating();
        return TRUE;
    }
    if (!m_state.wantsAnotherClass && GetAsyncKeyState(VK_F4) != 0)
    {
        m_state.wantsAnotherClass = 1;
        g_pChat->AddInfoMessage("Returning to class selection after next death");
    }
    if (m_state.wasted && m_state.ped->GetState() != 55 && m_state.ped->GetState() != 54)
    {
        if (m_state.ped->HasAccessory())
            m_state.ped->DeleteAllAccessories();
        if (m_state.ped->HasDanceState())
            m_state.ped->SetDancePoseState(0);
        if (m_state.spawnPermission && !m_state.wantsAnotherClass && ((CNetGame*)g_pNetGame)->gameState == CNetGame::StateConnected)
        {
            if (m_state.ped->GetHealth() > g_objectScaleLowerBound)
                Spawn();
            return TRUE;
        }
        m_state.wasted = 0;
        PrepareForClassSelection();
        m_state.wantsAnotherClass = 0;
        return TRUE;
    }
    if (m_state.ped->GetState() != 55 && m_state.ped->GetState() != 54 && ((CNetGame*)g_pNetGame)->gameState == CNetGame::StateConnected && !m_state.active && !m_state.spectating)
        ProcessClassSelection();
    return TRUE;
}

// R5 address to verify
DWORD CLocalPlayer::GetActiveState()
{
    return m_state.active;
}

// 0x00002e80
BOOL CLocalPlayer::IsReady()
{
    return TRUE;
}

// R5 address to verify
CEntity* CLocalPlayer::GetSurfingEntity()
{
    return m_state.surfingEntity;
}

// 0x0000e420
void CLocalPlayer::ClearSurfingState()
{
    m_state.surfingMode = 0;
    SetSurfingEntity(0, 0);
}

// R5 address to verify
DWORD CLocalPlayer::IsSpectating()
{
    return m_state.spectating;
}

// R5 address to verify
void CLocalPlayer::ClearSurfingEntityAndMode()
{
    m_state.surfingEntity = 0;
    m_state.surfingMode = 0;
}

// 0x00017c60
void CLocalPlayer::ReturnToClassSelection()
{
    m_state.wantsAnotherClass = 1;
}

// R5 address to verify
void CLocalPlayer::SetTeam(BYTE team)
{
    m_state.team = team;
}

// R5 address to verify
DWORD CLocalPlayer::GetRCModeState()
{
    return m_state.rcMode;
}

// R5 address to verify
BYTE CLocalPlayer::GetTeam()
{
    return m_state.team;
}
