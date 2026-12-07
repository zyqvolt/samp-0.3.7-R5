#include "net/remoteplayer.h"
#include <NetworkTypes.h>

#include "game/aimstuff.h"
#include "game/camera.h"
#include "game/custommodels.h"
#include "game/game.h"
#include "game/playerped.h"
#include "game/quaternion.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "main.h"
#include "net/localplayer.h"
#include "net/netgame.h"
#include "net/objectpool.h"
#include "net/playerpool.h"
#include "net/vehiclepool.h"

#include <math.h>
#include <string.h>
// R5 0x100e6124, 0x100e6128, 0x100e6170 (pooled float literals 360.0f, 57.295776f, 300.0f)
#pragma comment(linker, "/alternatename:?g_anglePeriod@@3MB=__real@43b40000")
#pragma comment(linker, "/alternatename:?g_entityRadiansToDegrees@@3MB=__real@42652ee0")
#pragma comment(linker, "/alternatename:?g_objectStreamingNearDistance@@3MB=__real@43960000")
// R5 address to verify
// 0x000e6140
// R5 address to verify
// R5 address to verify
// 0x000e6170

// 0x000e6188
// 0x000e6194
// 0x000e6174
// 0x000e6180
// 0x000e5804
// 0x000e57f8
// R5 address to verify
float g_remoteOnfootCorrection = 0.1f;
// R5 address to verify
float g_remoteIncarCorrection = 0.06f;
// 0x000e590c
// R5 address to verify
DWORD g_remoteClampTurnSpeed = 1;
// R5 address to verify
// R5 address to verify
// 0x000e613c
// R5 address to verify
// 0x000e6158

// R5 address to verify
void CRemotePlayer::ShowNameTag(BYTE show)
{
    m_state.showNameTag = show != 0;
}

// R5 address to verify
void CRemotePlayer::SetTeam(BYTE team)
{
    m_state.team = team;
}

// R5 address to verify
BYTE CRemotePlayer::GetTeam()
{
    return m_state.team;
}

// R5 address to verify
void CRemotePlayer::SetState(BYTE state)
{
    if (state != m_state.playerState)
    {
        ChangeState(state, m_state.playerState);
        m_state.playerState = state;
    }
}

// 0x000143a0
void CRemotePlayer::ProcessHead()
{
    if (!m_state.ped || !m_state.ped->DoesExist() || m_state.isNpc)
        return;
    if (g_pGame && !*(DWORD*)((BYTE*)g_pGame + 0x59))
        return;
    if (m_state.ped->GetHeldObjectType())
        return;
    CMatrix matrix;
    m_state.ped->GetMatrix(&matrix);
    DWORD now = GetTickCount();
    CVector target;
    if (now - m_state.lastHeadUpdateTick > 1000)
    {
        CameraAim* aim = AimStuff::GetPlayerAim(*((BYTE*)m_state.ped + 0x2b0));
        float x = aim->front.x * 20.0f + matrix.position.x;
        float y = aim->front.y * 20.0f + matrix.position.y;
        *(volatile float*)&target.z = aim->front.z * 20.0f + matrix.position.z;
        m_state.lastHeadUpdateTick = now;
        m_state.headDirection.x = x - matrix.position.x;
        m_state.headDirection.y = y - matrix.position.y;
        m_state.headDirection.z = target.z - matrix.position.z;
    }
    if (now - m_state.lastHeadTaskTick > 200)
    {
        target.x = matrix.position.x + m_state.headDirection.x;
        target.y = matrix.position.y + m_state.headDirection.y;
        target.z = matrix.position.z + m_state.headDirection.z;
        m_state.ped->ApplyCommandTask("FollowPedSA", 0, 1000, -1, &target, 0, 0.1f, 500, 3, 0);
        m_state.lastHeadTaskTick = now;
    }
}

// 0x00014500
void CRemotePlayer::SetMarkerState(BOOL enabled)
{
    if (!enabled)
    {
        DWORD marker = m_state.marker;
        if (marker)
        {
            g_pGame->DeleteMarker(marker);
            m_state.marker = 0;
        }
    }
    m_state.markerEnabled = enabled;
}

// 0x00014540
void CRemotePlayer::SetMarkerPosition(short x, short y, short z)
{
    m_state.markerEnabled = 1;
    DWORD marker = m_state.marker;
    if (marker)
    {
        g_pGame->DeleteMarker(marker);
        m_state.marker = 0;
    }
    if (m_state.ped)
        return;
    marker = g_pGame->CreateMarker(0, (float)x, (float)y, (float)z, m_state.id, 0);
    m_state.markerZ = z;
    m_state.markerX = x;
    m_state.markerY = y;
    m_state.marker = marker;
}

// 0x000145f0
BOOL CRemotePlayer::HasSurfingTarget()
{
    if (m_state.playerState != 17)
        return FALSE;
    WORD id = m_state.onfoot.surfingVehicle;
    return id && id != 0xffff && id < 3000 ? TRUE : FALSE;
}

// 0x00014620
BOOL CRemotePlayer::SurfingOnObject()
{
    if (m_state.playerState != 17)
        return FALSE;
    WORD id = m_state.onfoot.surfingVehicle;
    return id && id != 0xffff && id >= 2000 && id < 3000 ? TRUE : FALSE;
}

// 0x00014650
void CRemotePlayer::ApplySurfingMatrix()
{
    if (m_state.playerState != 17)
        return;
    WORD id = m_state.onfoot.surfingVehicle;
    if (!id || id == 0xffff || id >= 3000)
        return;
    CNetGamePools* pools = ((CNetGame*)g_pNetGame)->pools;
    CVehiclePool* vehicles = pools->vehicles;
    CObjectPool* objects = *(CObjectPool* volatile*)&pools->objects;
    CEntity* entity;
    if (id < 2000)
    {
        if (!vehicles->m_bNotEmpty[id])
            return;
        entity = vehicles->m_pObjects[id];
    }
    else
    {
        WORD index = id - 2000;
        BYTE* slots = (BYTE*)objects;
        if (index > 1000 || !*(DWORD*)(slots + 4 + index * 4))
            return;
        entity = *(CObject**)(slots + 0xfa4 + index * 4);
    }
    if (!entity)
        return;
    if (m_state.onfoot.surfingOffset.x > 100.0f || m_state.onfoot.surfingOffset.x < (-100.0f) ||
        m_state.onfoot.surfingOffset.y > 100.0f || m_state.onfoot.surfingOffset.y < (-100.0f) ||
        m_state.onfoot.surfingOffset.z > 100.0f || m_state.onfoot.surfingOffset.z < (-100.0f))
        return;
    CMatrix entityMatrix, pedMatrix;
    CVector speed, turnSpeed, position;
    entity->GetMatrix(&entityMatrix);
    entity->GetSpeed(&speed);
    entity->GetTurnSpeed(&turnSpeed);
    m_state.ped->GetMatrix(&pedMatrix);
    GameTransformPoint(&position, &entityMatrix, &m_state.onfoot.surfingOffset);
    memcpy(&pedMatrix.position, &position, 12);
    m_state.ped->ApplyMatrix(pedMatrix);
}

// 0x00014950
void CRemotePlayer::ProcessSpecialAction()
{
    CPed* ped = m_state.ped;
    if (!ped || !ped->DoesExist())
        return;
    if (m_state.specialAction == 1 && !m_state.ped->IsDucking())
    {
        m_state.ped->ClearTasksIfOnFoot();
        return;
    }
    if (m_state.specialAction != 1 && m_state.ped->IsDucking())
        m_state.ped->ClearDuckingFlag();
    if (m_state.specialAction == 11 && !m_state.ped->UsingCellphone())
    {
        m_state.ped->EnableCellphone(TRUE);
        return;
    }
    if (m_state.specialAction != 11 && m_state.ped->UsingCellphone())
    {
        m_state.ped->EnableCellphone(FALSE);
        return;
    }
    if (m_state.specialAction == 2 && !m_state.ped->HasJetpack())
    {
        m_state.jetpackState = 1;
        m_state.ped->EnableJetpack();
        return;
    }
    if (m_state.specialAction != 2 && m_state.ped->HasJetpack())
    {
        m_state.jetpackState = 0;
        m_state.ped->DisableJetpack();
        return;
    }
    if (m_state.specialAction == 10 && !m_state.ped->DoesHandsUp())
        m_state.ped->HandsUp();
    if (m_state.specialAction != 10 && m_state.ped->DoesHandsUp())
        m_state.ped->StopDancing();
    if (!m_state.ped->DoesUrinating() && m_state.specialAction == 68)
        m_state.ped->StartUrinating();
    if (m_state.ped->DoesUrinating() && m_state.specialAction != 68)
        m_state.ped->StopUrinating();
    if (m_state.specialAction == 20 && m_state.ped->GetHeldObjectType() != 1)
        m_state.ped->GiveStuff(1);
    if (m_state.specialAction == 22 && m_state.ped->GetHeldObjectType() != 2)
        m_state.ped->GiveStuff(2);
    if (m_state.specialAction == 23 && m_state.ped->GetHeldObjectType() != 3)
        m_state.ped->GiveStuff(3);
    if (m_state.specialAction == 21 && m_state.ped->GetHeldObjectType() != 4)
        m_state.ped->GiveStuff(4);
    if (m_state.ped->GetHeldObjectType())
    {
        BYTE action = m_state.specialAction;
        if (action == 20 || action == 22 || action == 23 || action == 21)
            m_state.ped->ApplyStuff();
        else
            m_state.ped->DropStuff();
    }
    if (!m_state.ped->HasDanceState() && m_state.specialAction == 24)
        m_state.ped->SetDancePoseState(1);
    if (m_state.ped->HasDanceState() && m_state.specialAction != 24 && m_state.specialAction != 3 && m_state.specialAction != 4)
        m_state.ped->SetDancePoseState(0);
    if (!m_state.ped->HasDanceStyle() && m_state.specialAction == 25)
        m_state.ped->SetSecondaryPoseState(1);
    if (m_state.ped->HasDanceStyle() && m_state.specialAction != 25 && m_state.specialAction != 3 && m_state.specialAction != 4)
        m_state.ped->SetSecondaryPoseState(0);
    m_state.ped->CheckParachuteWeapon();
}

// 0x00014c40
void CRemotePlayer::UpdateOnfootSpeedAndPosition()
{
    if (!m_state.ped)
        return;

    CMatrix matrix;
    CVector speed;
    m_state.ped->GetMatrix(&matrix);
    if (!m_state.ped->CEntity::DoesExist())
    {
        matrix.position.x = m_state.onfootTargetPosition.x;
        matrix.position.y = m_state.onfootTargetPosition.y;
        matrix.position.z = m_state.onfootTargetPosition.z;
        m_state.ped->SetMatrix(matrix);
        return;
    }

    m_state.positionInaccuracy.x = FloatOffset(m_state.onfootTargetPosition.x, matrix.position.x);
    m_state.positionInaccuracy.y = FloatOffset(m_state.onfootTargetPosition.y, matrix.position.y);
    m_state.positionInaccuracy.z = FloatOffset(m_state.onfootTargetPosition.z, matrix.position.z);

    if (m_state.positionInaccuracy.x <= 0.00001f &&
        m_state.positionInaccuracy.y <= 0.00001f &&
        m_state.positionInaccuracy.z <= 0.00001f)
        return;

    if (m_state.positionInaccuracy.x > 2.0f ||
        m_state.positionInaccuracy.y > 2.0f ||
        m_state.positionInaccuracy.z > 1.0f)
    {
        matrix.position.x = m_state.onfootTargetPosition.x;
        matrix.position.y = m_state.onfootTargetPosition.y;
        matrix.position.z = m_state.onfootTargetPosition.z;
        m_state.ped->SetMatrix(matrix);
        return;
    }

    m_state.ped->GetSpeed(&speed);
    const float correction = g_remoteOnfootCorrection;
    if (m_state.positionInaccuracy.x > 0.00001f)
        speed.x = (m_state.onfootTargetPosition.x - matrix.position.x) * correction + speed.x;
    if (m_state.positionInaccuracy.y > 0.00001f)
        speed.y = (m_state.onfootTargetPosition.y - matrix.position.y) * correction + speed.y;
    if (m_state.positionInaccuracy.z > 0.00001f)
        speed.z = (m_state.onfootTargetPosition.z - matrix.position.z) * correction + speed.z;
    m_state.ped->SetSpeed(speed);
}

// R5 address to verify
void CRemotePlayer::UpdateOnfootXYSpeedAndPosition()
{
    if (!m_state.ped)
        return;
    CMatrix matrix;
    m_state.ped->GetMatrix(&matrix);
    if (!m_state.ped->CEntity::DoesExist())
    {
        matrix.position.x = m_state.onfootTargetPosition.x;
        matrix.position.y = m_state.onfootTargetPosition.y;
        m_state.ped->SetMatrix(matrix);
        return;
    }
    m_state.positionInaccuracy.x = FloatOffset(m_state.onfootTargetPosition.x, matrix.position.x);
    float errorY = FloatOffset(m_state.onfootTargetPosition.y, matrix.position.y);
    m_state.positionInaccuracy.y = errorY;
    if (m_state.positionInaccuracy.x <= 0.01f && errorY <= 0.01f)
        return;
    if (m_state.positionInaccuracy.x > g_quaternionMatrixTwo || errorY > g_quaternionMatrixTwo)
    {
        matrix.position.x = m_state.onfootTargetPosition.x;
        matrix.position.y = m_state.onfootTargetPosition.y;
        m_state.ped->SetMatrix(matrix);
        return;
    }
    CVector speed;
    m_state.ped->GetSpeed(&speed);
    if (m_state.positionInaccuracy.x > 0.001f)
        speed.x += (m_state.onfootTargetPosition.x - matrix.position.x) * 0.1f;
    if (m_state.positionInaccuracy.y > 0.001f)
        speed.y += (m_state.onfootTargetPosition.y - matrix.position.y) * 0.1f;
    m_state.ped->SetSpeed(speed);
}

// 0x00015140
void CRemotePlayer::UpdateIncarSpeedAndPosition()
{
    CVector speed = {0, 0, 0};
    if (!m_state.vehicle)
        return;
    CMatrix matrix;
    m_state.vehicle->GetMatrix(&matrix);
    if (!m_state.vehicle->CEntity::DoesExist())
    {
        matrix.position.x = m_state.incarTargetPosition.x;
        matrix.position.y = m_state.incarTargetPosition.y;
        matrix.position.z = m_state.incarTargetPosition.z;
        m_state.vehicle->SetMatrix(matrix);
        return;
    }
    m_state.positionInaccuracy.x = FloatOffset(m_state.incarTargetPosition.x, matrix.position.x);
    m_state.positionInaccuracy.y = FloatOffset(m_state.incarTargetPosition.y, matrix.position.y);
    float errorZ = FloatOffset(m_state.incarTargetPosition.z, matrix.position.z);
    m_state.positionInaccuracy.z = errorZ;
    if (m_state.positionInaccuracy.x <= 0.05f &&
        m_state.positionInaccuracy.y <= 0.05f && errorZ <= 0.05f)
        return;

    float zLimit = 0.5f;
    if (m_state.vehicle->GetSubtype() == 4 || m_state.vehicle->GetSubtype() == 5 || m_state.vehicle->GetSubtype() == 3)
        zLimit = 2.0f;
    if (m_state.positionInaccuracy.x > 8.0f ||
        m_state.positionInaccuracy.y > 8.0f || m_state.positionInaccuracy.z > zLimit)
    {
        matrix.position.x = m_state.incarTargetPosition.x;
        matrix.position.y = m_state.incarTargetPosition.y;
        matrix.position.z = m_state.incarTargetPosition.z;
        m_state.vehicle->SetMatrix(matrix);
        m_state.vehicle->SetSpeed(m_state.incarTargetSpeed);
        return;
    }
    m_state.vehicle->GetSpeed(&speed);
    if (m_state.positionInaccuracy.x > 0.05f)
        speed.x += (m_state.incarTargetPosition.x - matrix.position.x) * g_remoteIncarCorrection;
    if (m_state.positionInaccuracy.y > 0.05f)
        speed.y += (m_state.incarTargetPosition.y - matrix.position.y) * g_remoteIncarCorrection;
    if (m_state.positionInaccuracy.z > 0.05f)
        speed.z += (m_state.incarTargetPosition.z - matrix.position.z) * g_remoteIncarCorrection;
    if (FloatOffset(speed.x, 0) > 0.01f || FloatOffset(speed.y, 0) > 0.01f ||
        FloatOffset(speed.z, 0) > 0.01f)
        m_state.vehicle->SetSpeed(speed);
}

// 0x00014ff0
void CRemotePlayer::UpdateOnfootRotation()
{
    CPed* ped = m_state.ped;
    if (!ped)
        return;
    CMatrix matrix;
    GameQuaternion current, result;
    ped->GetMatrix(&matrix);
    GameQuaternionFromMatrixComponents4DA0(&matrix, &current);
    GameQuaternionSlerp(&result, &m_state.onfoot.rotation, &current, 0.75f);
    GameQuaternionToMatrixComponents(&result, &matrix);
    m_state.ped->SetMatrix(matrix);
    float angle = (float)(atan2(-matrix.up.x, matrix.up.y) * 57.2957763671875f);
    if (angle < g_objectScaleLowerBound)
        angle += 360.0f;
    else if (angle >= 360.0f)
        angle -= 360.0f;
    m_state.ped->ForceRotation(angle);
}

// 0x00015460
void CRemotePlayer::UpdateIncarRotation()
{
    CVector turnSpeed = {0, 0, 0};
    CVehicle* vehicle = m_state.vehicle;
    if (!vehicle)
        return;
    if (g_remoteClampTurnSpeed)
    {
        vehicle->GetTurnSpeed(&turnSpeed);
        float* values = (float*)&turnSpeed;
        for (int i = 0; i < 3; ++i)
        {
            if (values[i] > 0.02f)
                values[i] = 0.02f;
            else if (values[i] < (-0.02f))
                values[i] = -0.02f;
        }
        m_state.vehicle->SetTurnSpeed(turnSpeed);
    }
    CMatrix matrix;
    GameQuaternion current, result;
    m_state.vehicle->GetMatrix(&matrix);
    GameQuaternionFromMatrix(&matrix, &current);
    GameQuaternionSlerp(&result, &m_state.incarTargetRotation, &current, 0.75f);
    GameQuaternionNormalize(&result);
    GameQuaternionToMatrix(&result, &matrix);
    m_state.vehicle->SetMatrix(matrix);
}

// 0x00015650
void CRemotePlayer::UpdateTrain(const CMatrix* target, const CVector* targetSpeed, float trainSpeed)
{
    BOOL teleport = FALSE;
    if (!m_state.ped || !m_state.vehicle)
        return;
    CMatrix current;
    m_state.vehicle->GetMatrix(&current);
    float x = target->position.x >= current.position.x
        ? target->position.x - current.position.x
        : current.position.x - target->position.x;
    if (x > 10.0f)
        teleport = TRUE;
    float y = target->position.y >= current.position.y
        ? target->position.y - current.position.y
        : current.position.y - target->position.y;
    if (y > 10.0f || teleport)
        m_state.vehicle->Teleport(target->position.x, target->position.y, target->position.z);
    CVector speed;
    m_state.vehicle->GetSpeed(&speed);
    speed.x = targetSpeed->x;
    speed.y = targetSpeed->y;
    speed.z = targetSpeed->z;
    m_state.vehicle->SetSpeed(speed);
    m_state.vehicle->SetTrainSpeed(trainSpeed);
}

// 0x000150d0
void CRemotePlayer::SetOnfootTarget(const CVector* position, const CVector* speed)
{
    memcpy(&m_state.onfootTargetPosition.x, &position->x, sizeof(float));
    memcpy(&m_state.onfootTargetPosition.y, &position->y, sizeof(float));
    memcpy(&m_state.onfootTargetPosition.z, &position->z, sizeof(float));
    memcpy(&m_state.onfootTargetSpeed.x, &speed->x, sizeof(float));
    memcpy(&m_state.onfootTargetSpeed.y, &speed->y, sizeof(float));
    memcpy(&m_state.onfootTargetSpeed.z, &speed->z, sizeof(float));
    m_state.ped->SetSpeed(m_state.onfootTargetSpeed);
}

// 0x000155e0
void CRemotePlayer::SetIncarTarget(const CMatrix* matrix, const CVector* position, const CVector* speed)
{
    GameQuaternionFromMatrix(matrix, &m_state.incarTargetRotation);
    m_state.incarTargetPosition = *position;
    m_state.incarTargetSpeed = *speed;
    m_state.vehicle->SetSpeed(*speed);
}

// 0x00017130
BOOL CRemotePlayer::Spawn(BYTE team, int model, int customModel, const CVector* position, float rotation, DWORD color, BYTE fightingStyle)
{
    (void)team;
    (void)customModel;
    if (!g_pGame->IsStarted())
        return FALSE;
    CPed* ped = m_state.ped;
    if (ped)
    {
        g_pGame->RemovePed(ped);
        m_state.ped = 0;
    }
    ped = g_pGame->CreatePed(model, position->x, position->y, position->z, rotation, 1, (BOOL)m_state.isNpc);
    if (ped)
    {
        if (color)
            PlayerColors::Set(m_state.id, color);
        DWORD marker = m_state.marker;
        if (marker)
        {
            g_pGame->DeleteMarker(marker);
            m_state.marker = 0;
        }
        if (*(DWORD*)(*(BYTE**)((BYTE*)g_pNetGame + 0x3d5) + 0x30))
            ped->CreateArrow(m_state.id);
        m_state.ped = ped;
        m_state.reportedHealth = 100.0f;
        ped->SetKeys(0, 0, 0);
        if (fightingStyle != 4)
            ped->SetFightingStyle(fightingStyle);
        if (m_state.playerState != 33)
            m_state.playerState = 33;
        return TRUE;
    }
    if (m_state.playerState)
        m_state.playerState = 0;
    return FALSE;
}

// 0x00014800
void CRemotePlayer::OnEnterVehicle()
{
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->pools->vehicles;
    CPed* ped = m_state.ped;
    if (!ped || ped->IsInVehicle())
        return;
    WORD id = m_state.vehicleId;
    if (id >= 2000 || !vehicles->m_bNotEmpty[id] || !vehicles->m_pObjects[id])
        return;
    BYTE weapon = (m_state.seat ? m_state.passenger.weaponAim : m_state.incar.weaponAim) & 0x3f;
    if ((BYTE)m_state.ped->GetCurrentWeapon() != weapon)
    {
        m_state.ped->SetArmedWeapon(weapon, 0);
        if ((BYTE)m_state.ped->GetCurrentWeapon() != weapon)
        {
            m_state.ped->GiveWeapon(weapon, 9999);
            m_state.ped->SetArmedWeapon(weapon, 0);
        }
    }
    DWORD ref = vehicles->GetRef((int)m_state.vehicleId);
    BYTE seat = m_state.seat;
    m_state.ped->PutIntoVehicle(ref, seat);
}

// 0x00017260
void CRemotePlayer::UpdateOnfoot(const void* data, DWORD timestamp)
{
    const BYTE* input = (const BYTE*)data;
    const LocalOnfootSyncData* sync = (const LocalOnfootSyncData*)data;
    m_state.vehicle = 0;
    if (timestamp && (int)(timestamp - m_state.lastNetworkTimestamp) < 0)
        return;
    m_state.lastNetworkTimestamp = timestamp;
    memcpy(&m_state.onfoot, input, 68);
    m_state.reportedHealth = (float)sync->health;
    m_state.reportedArmour = (float)sync->armour;
    m_state.updateType = 16;
    m_state.lastUpdateTick = GetTickCount();
    m_state.specialAction = sync->specialAction;
    if (*(DWORD*)&m_state.onfoot.animation & 0x80000000u)
        m_state.onfoot.animation = 0;
    CPed* ped = m_state.ped;
    if (ped && ped->IsInVehicle() && m_state.specialAction != 3 && m_state.specialAction != 4 && !m_state.ped->HasLeaveCarTask())
        OnExitVehicle();
    if (m_state.playerState != 17)
        m_state.playerState = 17;
}

// 0x00017340
void CRemotePlayer::UpdateIncar(const void* data, DWORD timestamp)
{
    const LocalIncarSyncData* sync = (const LocalIncarSyncData*)data;
    if (timestamp && (int)(timestamp - m_state.lastNetworkTimestamp) < 0)
        return;
    m_state.lastNetworkTimestamp = timestamp;
    memcpy(&m_state.incar, sync, sizeof(m_state.incar));
    WORD vehicleId = sync->vehicle;
    m_state.vehicleId = vehicleId;
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->pools->vehicles;
    m_state.vehicle = vehicleId < 2000 && vehicles->m_bNotEmpty[vehicleId] ? vehicles->m_pObjects[vehicleId] : 0;
    m_state.seat = 0;
    m_state.reportedHealth = (float)sync->pedHealth;
    m_state.reportedArmour = (float)sync->armour;
    m_state.updateType = 17;
    m_state.lastUpdateTick = GetTickCount();
    m_state.specialAction = 0;
    CPed* ped = m_state.ped;
    if (ped && !ped->IsInVehicle())
        OnEnterVehicle();
    if (m_state.playerState != 19)
    {
        ChangeState(19, m_state.playerState);
        m_state.playerState = 19;
    }
}

// 0x00017440
void CRemotePlayer::UpdatePassenger(const void* data)
{
    const LocalPassengerSyncData* sync = (const LocalPassengerSyncData*)data;
    memcpy(&m_state.passenger, sync, sizeof(m_state.passenger));
    m_state.vehicleId = sync->vehicle;
    m_state.seat = sync->seatFlags & 0x3f;
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->pools->vehicles;
    WORD vehicleId = m_state.vehicleId;
    m_state.vehicle = vehicleId < 2000 && vehicles->m_bNotEmpty[vehicleId] ? vehicles->m_pObjects[vehicleId] : 0;
    m_state.reportedHealth = (float)sync->health;
    m_state.reportedArmour = (float)sync->armour;
    m_state.updateType = 18;
    m_state.lastUpdateTick = GetTickCount();
    m_state.specialAction = 0;
    CPed* ped = m_state.ped;
    if (ped && !ped->IsInVehicle())
        OnEnterVehicle();
    if (m_state.playerState != 18)
        m_state.playerState = 18;
}

// 0x00015760
void CRemotePlayer::UpdateAim(const void* data)
{
    const LocalAimSyncData* sync = (const LocalAimSyncData*)data;
    CPed* ped = m_state.ped;
    if (!ped)
        return;
    AimStuff::SetPlayerCameraMode(sync->cameraMode, *((BYTE*)ped + 0x2b0));
    CameraAim aim;
    CVector direction;
    CVector up = {0, 0, 0};
    const CVector* vectors = (const CVector*)sync->vectors;
    aim.front.x = vectors[0].x;
    aim.front.y = vectors[0].y;
    aim.front.z = vectors[0].z;
    direction.x = vectors[0].x;
    direction.y = vectors[0].y;
    direction.z = vectors[0].z;
    GameBuildAimUpVector(&direction, &up);
    aim.up.x = up.x;
    aim.up.y = up.y;
    aim.up.z = up.z;
    aim.source.x = vectors[1].x;
    aim.source.y = vectors[1].y;
    aim.source.z = vectors[1].z;
    aim.sourceBeforeLookBehind.x = vectors[1].x;
    aim.sourceBeforeLookBehind.y = vectors[1].y;
    aim.sourceBeforeLookBehind.z = vectors[1].z;
    m_state.ped->SetAim(&aim);
    m_state.ped->SetAimZ(sync->aimZ);
    int aspect = sync->aspect, zoom = sync->zoomWeapon & 0x3f;
    ped = m_state.ped;
    AimStuff::SetPlayerCamera(*((BYTE*)ped + 0x2b0), zoom * 0.01587301678955555f, aspect * 0.003921568859368563f);
    DWORD* slot = (DWORD*)m_state.ped->GetCurrentWeaponSlot();
    BYTE zoomWeapon = sync->zoomWeapon;
    BYTE weapon = zoomWeapon >> 6;
    if (weapon == 3)
    {
        slot[1] = 2;
        return;
    }
    if (weapon != 2)
    {
        slot[2] = (unsigned)zoomWeapon >> 6;
        return;
    }
    if (slot[2] < 2)
        slot[2] = 2;
}

// 0x000158d0
void CRemotePlayer::UpdateUnoccupied(const void* data)
{
    const UnoccupiedSyncData* sync = (const UnoccupiedSyncData*)data;
    WORD id = sync->vehicle;
    if (!id || id == 0xffff)
        return;
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->pools->vehicles;
    if (!vehicles)
        return;
    CVehicle* vehicle;
    if (id < 2000 && vehicles->m_bNotEmpty[id])
        vehicle = vehicles->m_pObjects[id];
    else
        vehicle = 0;
    // Native publishes the owner even for an invalid/nonexistent vehicle index.
    *(WORD*)((BYTE*)vehicles + 0x8e34 + id * 2) = m_state.id;
    if (!vehicle || vehicle->HasDriver() || vehicle->GetTractor())
        return;
    if (!GameIsVectorWithinUnitBounds(&sync->up) || !GameIsVectorWithinUnitBounds(&sync->right) ||
        !GameIsCameraPointValid(&sync->position) || !GameIsVectorWithinSpeedBounds(&sync->speed) ||
        !GameIsVectorWithinSpeedBounds(&sync->turnSpeed))
        return;
    CMatrix matrix;
    vehicle->GetMatrix(&matrix);
    matrix.up.x = sync->up.x;
    matrix.up.y = sync->up.y;
    matrix.up.z = sync->up.z;
    matrix.right.x = sync->right.x;
    matrix.right.y = sync->right.y;
    matrix.right.z = sync->right.z;
    if (FloatOffset(sync->position.x, matrix.position.x) <= 0.1f &&
        FloatOffset(sync->position.y, matrix.position.y) <= 0.1f &&
        FloatOffset(sync->position.z, matrix.position.z) <= 0.1f)
        return;
    if (FloatOffset(sync->position.x, matrix.position.x) > 6.0f ||
        FloatOffset(sync->position.y, matrix.position.y) > 6.0f ||
        FloatOffset(sync->position.z, matrix.position.z) > 3.0f)
    {
        matrix.position.x = sync->position.x;
        matrix.position.y = sync->position.y;
        matrix.position.z = sync->position.z;
        vehicle->SetMatrix(matrix);
        vehicle->SetSpeed(sync->speed);
        vehicle->SetTurnSpeed(sync->turnSpeed);
        return;
    }
    vehicle->SetMatrix(matrix);
    vehicle->SetSpeed(sync->speed);
    vehicle->SetTurnSpeed(sync->turnSpeed);
    CVector speed = {0, 0, 0};
    vehicle->GetSpeed(&speed);
    if (FloatOffset(sync->position.x, matrix.position.x) > 0.05)
        speed.x = (sync->position.x - matrix.position.x) * g_remoteIncarCorrection + speed.x;
    if (FloatOffset(sync->position.y, matrix.position.y) > 0.05)
        speed.y = (sync->position.y - matrix.position.y) * g_remoteIncarCorrection + speed.y;
    if (FloatOffset(sync->position.z, matrix.position.z) > 0.05)
        speed.z = (sync->position.z - matrix.position.z) * g_remoteIncarCorrection + speed.z;
    vehicle->SetSpeed(speed);
    vehicle->m_dwRemoteUnoccupiedSync = 1;
}

// 0x00015c90
void CRemotePlayer::UpdateTrailer(const void* data)
{
    const LocalTrailerSyncData* sync = (const LocalTrailerSyncData*)data;
    WORD id = sync->vehicle;
    if (!id || id == 0xffff)
        return;
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->pools->vehicles;
    CVehicle* trailer = id < 2000 && vehicles->m_bNotEmpty[id] ? vehicles->m_pObjects[id] : 0;
    CVehicle* tractor = m_state.vehicle;
    if (!tractor || !trailer)
        return;
    if (!trailer->IsTrailer() && !tractor->IsTowtruck())
        return;
    if (tractor->GetTrailer() != trailer)
    {
        tractor->SetTrailer(trailer);
        tractor->AttachTrailer();
    }
    CMatrix matrix;
    trailer->GetMatrix(&matrix);
    GameQuaternionToMatrixComponents(&sync->rotation, &matrix);
    const CVector* target = &sync->position;
    if (FloatOffset(target->x, matrix.position.x) <= g_textDrawHalf &&
        FloatOffset(target->y, matrix.position.y) <= g_textDrawHalf &&
        FloatOffset(target->z, matrix.position.z) <= g_textDrawHalf)
        return;

    if (!(FloatOffset(target->x, matrix.position.x) > 6.0f ||
          FloatOffset(target->y, matrix.position.y) > 6.0f ||
          FloatOffset(target->z, matrix.position.z) > 3.0f))
    {
        trailer->SetMatrix(matrix);
        trailer->SetTurnSpeed(sync->turnSpeed);
        CVector speed = {0, 0, 0};
        trailer->GetSpeed(&speed);
        if (FloatOffset(target->x, matrix.position.x) > 0.05f)
            speed.x += (target->x - matrix.position.x) * 0.025f;
        if (FloatOffset(target->y, matrix.position.y) > 0.05f)
            speed.y += (target->y - matrix.position.y) * 0.025f;
        if (FloatOffset(target->z, matrix.position.z) > 0.05f)
            speed.z += (target->z - matrix.position.z) * 0.025f;
        trailer->SetSpeed(speed);
        return;
    }
    matrix.position.x = target->x;
    matrix.position.y = target->y;
    matrix.position.z = target->z;
    trailer->SetMatrix(matrix);
    trailer->SetSpeed(sync->speed);
    trailer->SetTurnSpeed(sync->turnSpeed);
}

// 0x000148f0
void CRemotePlayer::OnExitVehicle()
{
    CPed* ped = m_state.ped;
    if (ped && ped->IsInVehicle())
    {
        CMatrix matrix;
        m_state.ped->GetMatrix(&matrix);
        m_state.ped->WarpFromVehicle(matrix.position.x, matrix.position.y, matrix.position.z);
        m_state.vehicle = 0;
    }
}

// 0x000165e0
CRemotePlayer::CRemotePlayer()
{
    DWORD(WINAPI * tick)() = GetTickCount;
    m_state.vehicleId = 0;
    m_state.playerState = 0;
    m_state.id = 0xffff;
    m_state.ped = 0;
    m_state.updateType = 0;
    m_state.team = 0xff;
    m_state.showNameTag = 1;
    m_state.unknown0c = 0;
    m_state.jetpackState = 0;
    m_state.marker = 0;
    m_state.specialAction = 0;
    m_state.isNpc = 0;
    m_state.scriptedAnimation = 0;
    m_state.lastHeadUpdateTick = tick();
    m_state.lastHeadTaskTick = tick();
    m_state.lastUpdateTick = tick();
    ResetData();
}

// 0x00016660
CRemotePlayer::~CRemotePlayer()
{
    DWORD marker = m_state.marker;
    if (marker)
    {
        g_pGame->DeleteMarker(marker);
        m_state.marker = 0;
    }
    CPed* ped = m_state.ped;
    m_state.markerEnabled = 0;
    if (ped)
    {
        g_pGame->RemovePed(ped);
        m_state.ped = 0;
    }
}

// 0x00015fa0
void CRemotePlayer::ResetData()
{
    m_state.vehicleId = 0;
    *(DWORD*)&m_state.reportedHealth = 0;
    *(DWORD*)&m_state.reportedArmour = 0;
    m_state.vehicle = 0;
    m_state.seat = 0;
    m_state.passengerDriveby = 0;
    m_state.markerX = 0;
    m_state.markerY = 0;
    m_state.markerZ = 0;
    m_state.specialAction = 0;
    m_state.appliedAnimation = 0;
    m_state.status = 2;
    memset(&m_state.onfoot, 0, 68);
    memset(&m_state.incar, 0, 63);
    memset(&m_state.passenger, 0, 24);
    memset(m_state.unknownf5, 0, 31);
    memset(&m_state.headDirection, 0, 12);
    DWORD marker = m_state.marker;
    if (marker)
    {
        g_pGame->DeleteMarker(marker);
        m_state.marker = 0;
    }
    m_state.markerEnabled = 0;
    if (g_pNetGame)
        m_state.lastNetworkTimestamp = (DWORD)((CNetGame*)g_pNetGame)->GetCounter();
}

// 0x00017530
void CRemotePlayer::Remove()
{
    if (m_state.ped)
    {
        ResetData();
        g_pGame->RemovePed(m_state.ped);
        m_state.ped = 0;
    }
    m_state.playerState = 0;
    m_state.showNameTag = 1;
}

// 0x00017570
void CRemotePlayer::Kill()
{
    if (m_state.ped)
    {
        m_state.ped->SetKeys(0, 0, 0);
        m_state.ped->Kill();
    }
    if (m_state.playerState != 32)
        m_state.playerState = 32;
    ResetData();
}

// 0x00016150
void CRemotePlayer::SetColor(DWORD color)
{
    PlayerColors::Set(m_state.id, color);
}

// 0x00016170
DWORD CRemotePlayer::GetColorAsRGBA()
{
    return PlayerColors::Get(m_state.id);
}

// 0x000160a0
float CRemotePlayer::GetDistanceToPlayer(CRemotePlayer* other)
{
    CPed* ped = m_state.ped;
    if (!ped)
        return 10000.0f;
    CMatrix current, target;
    ped->GetMatrix(&current);
    other->m_state.ped->GetMatrix(&target);
    const float z = current.position.z - target.position.z;
    const float y = current.position.y - target.position.y;
    const float x = current.position.x - target.position.x;
    return sqrtf(x * x + y * y + z * z);
}

// 0x00016120
float CRemotePlayer::GetDistanceToLocalPlayer()
{
    CEntity* entity = m_state.ped;
    if (!entity)
        return 10000.0f;
    if (m_state.playerState == 19 && m_state.vehicle)
        entity = m_state.vehicle;
    return entity->GetDistanceToLocalPlayer();
}

// 0x000161a0
void CRemotePlayer::EnterVehicle(WORD id, BOOL passenger)
{
    BYTE* pools = *(BYTE**)((BYTE*)g_pNetGame + 0x3de);
    CVehiclePool* vehicles = *(CVehiclePool**)(pools + 0x0);
    CVehicle* vehicle = id < 2000 && vehicles->m_bNotEmpty[id] ? vehicles->m_pObjects[id] : 0;
    CPed* ped = m_state.ped;
    if (!ped || !vehicle || ped->IsInVehicle())
        return;
    DWORD ref = vehicles->GetRef((int)id);
    if (!ref || ref == 0xffff)
        return;
    m_state.ped->SetKeys(0, 0, 0);
    m_state.ped->EnterVehicle(ref, passenger);
}

// 0x00016230
void CRemotePlayer::ExitVehicle()
{
    CPed* ped = m_state.ped;
    if (!ped || !ped->IsInVehicle())
        return;
    m_state.ped->SetKeys(0, 0, 0);
    m_state.ped->ExitVehicle();
}

// 0x00016270
void CRemotePlayer::ChangeState(BYTE newState, BYTE oldState)
{
    if (newState != 19 || oldState != 17)
        return;
    CPed* ped = g_pGame->GetPlayerPed();
    if (!ped || !ped->IsInVehicle() || ped->IsPassenger())
        return;
    CVehiclePool* vehicles = *(CVehiclePool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x0);
    WORD id = vehicles->Find(ped->GetVehicle());
    if (id != m_state.vehicleId)
        return;
    CMatrix matrix;
    ped->GetMatrix(&matrix);
    float z = matrix.position.z + 1.0f;
    ped->WarpFromVehicle(matrix.position.x, matrix.position.y, z);
    g_pGame->DisplayGameText("~r~Car Jacked~w~!", 1000, 5);
}

// 0x00016370
void CRemotePlayer::UpdateBullet(const void* data)
{
    CPed* ped = m_state.ped;
    if (!ped || !ped->DoesExist())
        return;
    const BulletSyncData* sync = (const BulletSyncData*)data;
    PedBulletData bullet;
    memset(&bullet, 0, sizeof(bullet));
    bullet.origin.x = sync->origin.x;
    bullet.origin.y = sync->origin.y;
    bullet.origin.z = sync->origin.z;
    bullet.target.x = sync->target.x;
    bullet.target.y = sync->target.y;
    bullet.target.z = sync->target.z;
    bullet.offset.x = sync->offset.x;
    bullet.offset.y = sync->offset.y;
    bullet.offset.z = sync->offset.z;
    BYTE type = sync->type;
    if (type)
    {
        // The native comparisons accept unordered offsets and both endpoints.
        if (bullet.offset.x > 300.0f || bullet.offset.x < (-300.0f) ||
            bullet.offset.y > 300.0f || bullet.offset.y < (-300.0f) ||
            bullet.offset.z > 300.0f || bullet.offset.z < (-300.0f))
            return;
        if (type == 1)
        {
            CPlayerPool* players = ((CNetGame*)g_pNetGame)->pools->players;
            if (players)
            {
                WORD player = sync->targetId;
                if (player == players->localId)
                    bullet.entity = g_pGame->GetPlayerPed()->m_pGamePed;
                else
                {
                    if (player == m_state.id)
                        return;
                    if (players->IsConnected(player))
                    {
                        CPed* target = players->GetPlayer(player)->m_state.ped;
                        if (target)
                            bullet.entity = target->m_pGamePed;
                    }
                }
            }
        }
        else if (type == 2)
        {
            CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->pools->vehicles;
            if (vehicles)
            {
                WORD vehicle = sync->targetId;
                if (vehicles->DoesExist(vehicle))
                    bullet.entity = vehicles->Get(vehicle)->m_pGameVehicle;
            }
        }
    }
    if (m_state.ped->DoesExist())
    {
        BYTE weapon = sync->weapon;
        if ((BYTE)m_state.ped->GetCurrentWeapon() != weapon)
        {
            m_state.ped->SetArmedWeapon(weapon, 1);
            weapon = sync->weapon;
            if ((BYTE)m_state.ped->GetCurrentWeapon() != weapon)
            {
                m_state.ped->GiveWeapon(weapon, 9999);
                m_state.ped->SetArmedWeapon(sync->weapon, 1);
            }
        }
    }
    m_state.ped->SetBulletData(&bullet);
    m_state.ped->FireWeapon();
}

// 0x000166b0
void CRemotePlayer::Process()
{
    CMatrix matrix;
    CMatrix pedMatrix;
    if (m_state.ped && m_state.playerState)
    {
    DWORD elapsed = GetTickCount() - m_state.lastUpdateTick;
    if (m_state.playerState == 17 && m_state.updateType == 16 && !m_state.ped->IsInVehicle())
    {
        if (!HasSurfingTarget())
        {
            SetOnfootTarget(&m_state.onfoot.position, &m_state.onfoot.speed);
            UpdateOnfootSpeedAndPosition();
        }
        else
            SetOnfootTarget(&m_state.onfoot.position, &m_state.onfoot.speed);
        if (m_state.ped->DoesExist())
        {
            BYTE weapon = m_state.onfoot.weaponAim;
            if ((BYTE)m_state.ped->GetCurrentWeapon() != (BYTE)(weapon & 0x3f))
            {
                m_state.ped->SetArmedWeapon(weapon & 0x3f, 0);
                weapon = m_state.onfoot.weaponAim;
                if ((BYTE)m_state.ped->GetCurrentWeapon() != (BYTE)(weapon & 0x3f))
                {
                    m_state.ped->GiveWeapon(weapon & 0x3f, 9999);
                    m_state.ped->SetArmedWeapon(m_state.onfoot.weaponAim & 0x3f, 0);
                }
            }
        }
        if (*(BYTE*)&m_state.onfoot.keys & 0x80)
        {
            if ((BYTE)m_state.ped->GetCurrentWeapon() == 34 || (BYTE)m_state.ped->GetCurrentWeapon() == 35 || (BYTE)m_state.ped->GetCurrentWeapon() == 36)
                m_state.ped->SetState(12);
        }
        else if (m_state.ped->GetState() == 12)
            m_state.ped->SetState(1);
        DWORD animation = m_state.onfoot.animation;
        if (m_state.appliedAnimation != animation)
        {
            if (animation)
                m_state.ped->ApplyPackedAnimation(animation);
            if (!m_state.onfoot.animation && m_state.appliedAnimation == 0x1804067c)
            {
                m_state.ped->ApplyAnimation("VEND_EAT_P", "VENDING", 4.0f, 0, 0, 0, 0, -1);
                m_state.onfoot.animation = 0xffffffff;
            }
            animation = m_state.onfoot.animation;
            m_state.appliedAnimation = animation;
            m_state.scriptedAnimation = 0;
        }
        if (!m_state.scriptedAnimation && !animation && m_state.ped->HasNamedAnimationTask())
            m_state.ped->ApplyAnimation("crry_prtial", "CARRY", 4.0f, 0, 0, 0, 0, 0);
        m_state.vehicle = 0;
        m_state.updateType = 0;
    }
    else if (m_state.playerState == 19 && m_state.updateType == 17 && m_state.ped->IsInVehicle())
    {
        if (!m_state.vehicle || !m_state.vehicle->DoesExist())
            return;
        GameQuaternionNormalize(&m_state.incar.rotation);
        GameQuaternionToMatrixComponents(&m_state.incar.rotation, &matrix);
        matrix.position = m_state.incar.position;
        if (m_state.vehicle->GetModelIndex() == 538 || m_state.vehicle->GetModelIndex() == 537 || m_state.vehicle->GetModelIndex() == 449)
        {
            float trainSpeed;
            memcpy(&trainSpeed, &m_state.incar.modelData, sizeof(float));
            UpdateTrain(&matrix, &m_state.incar.speed, trainSpeed);
        }
        else
        {
            SetIncarTarget(&matrix, &m_state.incar.position, &m_state.incar.speed);
            UpdateIncarSpeedAndPosition();
        }
        if (m_state.vehicle->GetModelIndex() == 520)
            m_state.vehicle->SetHydraThrusters(m_state.incar.modelData);
        if (m_state.vehicle->GetSubtype() == 2 || m_state.vehicle->GetSubtype() == 6)
        {
            float leanAngle;
            memcpy(&leanAngle, &m_state.incar.modelData, sizeof(float));
            m_state.vehicle->SetBikeDesiredLeanAngle(leanAngle);
        }
        m_state.vehicle->EnableSiren(m_state.incar.siren);
        m_state.vehicle->SetLandingGearState(m_state.incar.landingGear);
        m_state.vehicle->SetHealth(m_state.incar.health);
        WORD trailer = m_state.incar.trailer;
        if (!trailer || trailer >= 2000)
        {
            if (m_state.vehicle->GetTrailer())
            {
                m_state.vehicle->DetachTrailer();
                m_state.vehicle->SetTrailer(0);
            }
        }
        BYTE weapon = m_state.incar.weaponAim;
        if ((BYTE)m_state.ped->GetCurrentWeapon() != (BYTE)(weapon & 0x3f))
        {
            m_state.ped->SetArmedWeapon(weapon & 0x3f, 0);
            weapon = m_state.incar.weaponAim;
            if ((BYTE)m_state.ped->GetCurrentWeapon() != (BYTE)(weapon & 0x3f))
            {
                m_state.ped->GiveWeapon(weapon & 0x3f, 9999);
                m_state.ped->SetArmedWeapon(m_state.incar.weaponAim & 0x3f, 0);
            }
        }
        m_state.updateType = 0;
    }
    else if (m_state.playerState == 18 && m_state.updateType == 18 && m_state.ped->IsInVehicle())
    {
        CVehicle* vehicle = m_state.vehicle;
        if (!vehicle || !vehicle->DoesExist())
            return;
        if (m_state.ped->DoesExist())
        {
            BYTE weapon = m_state.passenger.weaponAim;
            if ((BYTE)m_state.ped->GetCurrentWeapon() != (BYTE)(weapon & 0x3f))
            {
                m_state.ped->SetArmedWeapon(weapon & 0x3f, 0);
                weapon = m_state.passenger.weaponAim;
                if ((BYTE)m_state.ped->GetCurrentWeapon() != (BYTE)(weapon & 0x3f))
                {
                    m_state.ped->GiveWeapon(weapon & 0x3f, 9999);
                    m_state.ped->SetArmedWeapon(m_state.passenger.weaponAim & 0x3f, 0);
                }
            }
        }
        if (m_state.ped->GetState() == 50)
        {
            if ((m_state.passenger.seatFlags & 0x40) && !m_state.ped->HasGangDrivebyTask() && m_state.ped->DoesExist() && m_state.ped->EnablePassengerDrivebyMode())
                m_state.passengerDriveby = 1;
            if (!(m_state.passenger.seatFlags & 0x40) && m_state.ped->HasGangDrivebyTask() && m_state.ped->DoesExist())
            {
                m_state.ped->StopGangDrivebyTask();
                m_state.passengerDriveby = 0;
            }
        }
        if ((m_state.passenger.seatFlags & 0x80) && !m_state.ped->HasDanceState())
            m_state.ped->SetDancePoseState(1);
        else if (!(m_state.passenger.seatFlags & 0x80) && m_state.ped->HasDanceState())
            m_state.ped->SetDancePoseState(0);
        m_state.updateType = 0;
    }
    if (m_state.playerState == 17 && !m_state.ped->IsInVehicle())
    {
        UpdateOnfootRotation();
        ProcessHead();
        ProcessSpecialAction();
        m_state.passengerDriveby = 0;
        m_state.ped->SetKeys(m_state.onfoot.keys, m_state.onfoot.leftRight, m_state.onfoot.upDown);
        if (HasSurfingTarget())
        {
            if (m_state.onfoot.surfingVehicle < 2000)
            {
                m_state.ped->SetCollisionProcessed(FALSE);
                m_state.ped->SetCollisionFlag(FALSE);
            }
        }
        else if (m_state.specialAction == 3)
        {
            m_state.ped->SetCollisionProcessed(FALSE);
            m_state.ped->SetCollisionFlag(FALSE);
        }
        else
        {
            m_state.ped->SetCollisionProcessed(TRUE);
            m_state.ped->SetCollisionFlag(TRUE);
        }
        if (m_state.onfoot.speed.x == 0 && m_state.onfoot.speed.y == 0 && m_state.onfoot.speed.z == 0)
        {
            m_state.ped->SetSpeed(m_state.onfoot.speed);
            if (m_state.status != 2 && (int)elapsed >= 3000)
                m_state.status = 2;
        }
        else if (m_state.status != 2 && (int)elapsed >= 1500)
            m_state.status = 2;
        if (GetTickCount() - m_state.lastUpdateTick > 3000)
        {
            CVector zero = {0, 0, 0};
            m_state.onfoot.leftRight = 0;
            m_state.onfoot.upDown = 0;
            m_state.ped->SetSpeed(zero);
            m_state.ped->GetMatrix(&pedMatrix);
            pedMatrix.position.x = m_state.onfoot.position.x;
            pedMatrix.position.y = m_state.onfoot.position.y;
            pedMatrix.position.z = m_state.onfoot.position.z;
            m_state.ped->SetMatrix(pedMatrix);
        }
    }
    else if (m_state.playerState == 19 && m_state.ped->IsInVehicle())
    {
        if (m_state.vehicle && m_state.vehicle->GetModelIndex() != 538 && m_state.vehicle->GetModelIndex() != 537 && m_state.vehicle->GetModelIndex() != 449)
            UpdateIncarRotation();
        m_state.passengerDriveby = 0;
        m_state.ped->DestroyParachute();
        if (m_state.vehicle && m_state.vehicle->IsRC())
            m_state.ped->Remove();
        if (m_state.isNpc && m_state.incar.speed.x == 0 && m_state.incar.speed.y == 0 && m_state.incar.speed.z == 0 && m_state.vehicle)
            m_state.vehicle->SetSpeed(m_state.incar.speed);
        m_state.ped->SetKeys(m_state.incar.keys, m_state.incar.leftRight, m_state.incar.upDown);
        m_state.ped->ProcessVehicleHorn();
        if (m_state.incar.speed.x == 0 && m_state.incar.speed.y == 0 && m_state.incar.speed.z == 0)
        {
            if (m_state.status != 2 && (int)elapsed > 3000)
                m_state.status = 2;
        }
        else if (m_state.status != 2 && (int)elapsed > 1500)
            m_state.status = 2;
        ProcessHead();
    }
    else if (m_state.playerState == 18 && m_state.ped->IsInVehicle())
    {
        m_state.ped->DestroyParachute();
        m_state.ped->SetKeys(m_state.passenger.keys, 0, 0);
        if (m_state.status != 2 && (int)elapsed >= 3000)
            m_state.status = 2;
        ProcessHead();
    }
    else
    {
        CVector zero = {0, 0, 0};
        m_state.ped->SetSpeed(zero);
        m_state.ped->SetKeys(0, 0, 0);
        m_state.passengerDriveby = 0;
    }
    if (m_state.playerState != 32)
        m_state.ped->SetHealth(1000.0f);
    if (m_state.status == 2 && (int)elapsed < 1500)
        m_state.status = 0;
    }
    else if (m_state.ped)
    {
        ResetData();
        g_pGame->RemovePed(m_state.ped);
        m_state.ped = 0;
    }
}


// 0x00001080
BOOL CRemotePlayer::IsActive()
{
    return m_state.ped && m_state.playerState != 0;
}

// 0x00016180
DWORD CRemotePlayer::GetColorAsARGB()
{
    return (PlayerColors::Get(m_state.id) >> 8) | 0xff000000;
}

// 0x00016330
int CRemotePlayer::GetStatus()
{
    if (!m_state.ped || !m_state.ped->DoesExist() || m_state.ped->GetVehicleTransitionTaskState() || m_state.ped->HasLeaveCarTask())
        return 0;
    return (int)m_state.status;
}

// R5 address to verify
BYTE CRemotePlayer::GetState()
{
    return m_state.playerState;
}

// R5 address to verify
void CRemotePlayer::SetId(WORD id)
{
    m_state.id = id;
}

// R5 address to verify
WORD CRemotePlayer::GetId()
{
    return m_state.id;
}

// R5 address to verify
void CRemotePlayer::SetNpc(DWORD value)
{
    m_state.isNpc = value;
}

// R5 address to verify
void CRemotePlayer::ResetStateAndLabels()
{
    m_state.playerState = 0;
    m_state.showNameTag = 1;
}

// R5 address to verify
BYTE CRemotePlayer::GetSpecialAction()
{
    return m_state.specialAction;
}

// R5 address to verify
DWORD CRemotePlayer::IsNpc()
{
    return m_state.isNpc;
}

// R5 address to verify
CPed* CRemotePlayer::GetPed()
{
    return m_state.ped;
}
