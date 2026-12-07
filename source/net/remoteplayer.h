#ifndef REMOTEPLAYER_H
#define REMOTEPLAYER_H

#include "net/localplayer.h"

#include <stddef.h>
#include <windows.h>

#include <static_assert.h>

struct CVector;
class CMatrix;
#pragma pack(push, 1)
class CPed;
class CVehicle;
// Packed observed storage, not a separately constructed native object.
// Unused cache regions retain offset names rather than inferred meanings.
struct RemotePlayerState
{
    // Field order follows the original constructor (0x100165e0).
    DWORD unknown0c, showNameTag, jetpackState;
    BYTE specialAction;
    BYTE unknown114[12];
    LocalIncarSyncData incar;
    BYTE unknownbf[54];
    BYTE unknownf5[31];
    LocalPassengerSyncData passenger;
    LocalOnfootSyncData onfoot;
    BYTE team, playerState, seat;
    DWORD isNpc, passengerDriveby;
    BYTE unknown150[0x40];
    BYTE unknown1b4[12];
    CVector positionInaccuracy; // 0x160 (R5)
    GameQuaternion incarTargetRotation;
    CVector onfootTargetPosition, onfootTargetSpeed; // 0x17c, 0x188 (R5)
    CVector incarTargetPosition, incarTargetSpeed;   // 0x194, 0x1a0 (R5)
    float reportedArmour, reportedHealth;
    DWORD appliedAnimation;
    BYTE updateType;
    DWORD lastUpdateTick, lastNetworkTimestamp;
    // Script ApplyAnimation/ClearAnimations RPC flag, stored even without a ped.
    DWORD scriptedAnimation;
    DWORD status;
    CVector headDirection;
    DWORD lastHeadUpdateTick, lastHeadTaskTick;
    CPed* ped;
    CVehicle* vehicle;
    WORD id, vehicleId;
    DWORD markerEnabled;
    int markerX, markerY, markerZ;
    DWORD marker;
};
class CRemotePlayer
{
public:
    // Any nonzero input byte becomes DWORD1; this is not a raw BOOL copy.
    // R5 address to verify
    void ShowNameTag(BYTE show);
    // Synchronization caches, not queries to the GTA ped backend.
    // R5 address to verify
    float GetReportedHealth() { return m_state.reportedHealth; }
    // R5 address to verify
    float GetReportedArmour() { return m_state.reportedArmour; }
    // R5 address to verify
    void SetTeam(BYTE team);
    // R5 address to verify
    BYTE GetTeam();
    // R5 address to verify
    CPed* GetPed();

    // R5 address to verify
    BYTE GetState();
    // R5 address to verify
    void SetId(WORD id);
    // R5 address to verify
    WORD GetId();
    // R5 address to verify
    void SetNpc(DWORD value);
    // R5 address to verify
    void ResetStateAndLabels();
    // R5 address to verify
    BYTE GetSpecialAction();
    // R5 address to verify
    DWORD IsNpc();

    union
    {
        RemotePlayerState m_state;
        // Existing raw view is retained for installed hooks and x87 assembly.
        BYTE nativeState[0x1fd];
    };
    // 0x000158d0
    void UpdateUnoccupied(const void* data);
    // 0x00015c90
    void UpdateTrailer(const void* data);
    // 0x00016370
    void UpdateBullet(const void* data);
    // R5 address to verify
    void SetState(BYTE state);
    // 0x000166b0
    void Process();
    // 0x000143a0
    void ProcessHead();
    // Raw DWORD state is retained, not normalized to bool.
    // 0x00014500
    void SetMarkerState(BOOL enabled);
    // 0x00014540
    void SetMarkerPosition(short x, short y, short z);
    // 0x000145f0
    BOOL HasSurfingTarget();
    // 0x00014620
    BOOL SurfingOnObject();
    // 0x00014950
    void ProcessSpecialAction();
    // 0x00014c40
    void UpdateOnfootSpeedAndPosition();
    // R5 address to verify
    void UpdateOnfootXYSpeedAndPosition();
    // 0x00015140
    void UpdateIncarSpeedAndPosition();
    // 0x00014ff0
    void UpdateOnfootRotation();
    // 0x00015460
    void UpdateIncarRotation();
    // 0x00015650
    void UpdateTrain(const CMatrix* matrix, const CVector* speed, float trainSpeed);
    // 0x000150d0
    void SetOnfootTarget(const CVector* position, const CVector* speed);
    // 0x000155e0
    void SetIncarTarget(const CMatrix* matrix, const CVector* position, const CVector* speed);
    // Team argument is consumed by ABI but not read by this native body.
    // 0x00017130
    BOOL Spawn(BYTE team, int model, int customModel, const CVector* position, float rotation, DWORD color, BYTE fightingStyle);
    // 0x00017260
    void UpdateOnfoot(const void* data, DWORD timestamp);
    // 0x00017340
    void UpdateIncar(const void* data, DWORD timestamp);
    // 0x00017440
    void UpdatePassenger(const void* data);
    // 0x00015760
    void UpdateAim(const void* data);
    // 0x00014800
    void OnEnterVehicle();
    // 0x000148f0
    void OnExitVehicle();
    // 0x00017610
    void Chat(char* text);
    // 0x000165e0
    CRemotePlayer();
    // 0x00016660
    ~CRemotePlayer();
    // 0x00015fa0
    void ResetData();
    // Native distance returns extended ST0; the other ped has no extra null guard.
    // 0x000160a0
    float GetDistanceToPlayer(CRemotePlayer* other);
    // 0x00016120
    float GetDistanceToLocalPlayer();
    // 0x00016150
    void SetColor(DWORD color);
    // 0x00016170
    DWORD GetColorAsRGBA();
    // 0x000161a0
    void EnterVehicle(WORD id, BOOL passenger);
    // 0x00016230
    void ExitVehicle();
    // 0x00016270
    void ChangeState(BYTE newState, BYTE oldState);
    // 0x00017570
    void Kill();
    // 0x00016180
    DWORD GetColorAsARGB();
    // 0x00016330
    int GetStatus();
    // Requires a ped pointer and nonzero native state byte.
    // 0x00001080
    BOOL IsActive();
    // Native on-foot attachment/surfing matrix pass.
    // 0x00014650
    void ApplySurfingMatrix();
    // 0x00017530
    void Remove();
};
#pragma pack(pop)
STATIC_ASSERT(offsetof(RemotePlayerState, unknown0c) == 0x00);
STATIC_ASSERT(offsetof(RemotePlayerState, showNameTag) == 0x04);
STATIC_ASSERT(offsetof(RemotePlayerState, jetpackState) == 0x08);
STATIC_ASSERT(offsetof(RemotePlayerState, specialAction) == 0x0c);
STATIC_ASSERT(offsetof(RemotePlayerState, incar) == 0x19);
STATIC_ASSERT(offsetof(RemotePlayerState, unknownf5) == 0x8e);
STATIC_ASSERT(offsetof(RemotePlayerState, passenger) == 0xad);
STATIC_ASSERT(offsetof(RemotePlayerState, onfoot) == 0xc5);
STATIC_ASSERT(offsetof(RemotePlayerState, unknown150) == 0x114);
STATIC_ASSERT(offsetof(RemotePlayerState, incarTargetRotation) == 0x16c);
STATIC_ASSERT(offsetof(RemotePlayerState, reportedArmour) == 0x1ac);
STATIC_ASSERT(offsetof(RemotePlayerState, reportedHealth) == 0x1b0);
STATIC_ASSERT(offsetof(RemotePlayerState, team) == 0x109);
STATIC_ASSERT(offsetof(RemotePlayerState, playerState) == 0x10a);
STATIC_ASSERT(offsetof(RemotePlayerState, isNpc) == 0x10c);
STATIC_ASSERT(offsetof(RemotePlayerState, positionInaccuracy) == 0x160);
STATIC_ASSERT(offsetof(RemotePlayerState, onfootTargetPosition) == 0x17c);
STATIC_ASSERT(offsetof(RemotePlayerState, incarTargetPosition) == 0x194);
STATIC_ASSERT(offsetof(RemotePlayerState, updateType) == 0x1b8);
STATIC_ASSERT(offsetof(RemotePlayerState, lastUpdateTick) == 0x1b9);
STATIC_ASSERT(offsetof(RemotePlayerState, scriptedAnimation) == 0x1c1);
STATIC_ASSERT(offsetof(RemotePlayerState, lastHeadUpdateTick) == 0x1d5);
STATIC_ASSERT(offsetof(RemotePlayerState, lastHeadTaskTick) == 0x1d9);
STATIC_ASSERT(offsetof(RemotePlayerState, ped) == 0x1dd);
STATIC_ASSERT(offsetof(RemotePlayerState, id) == 0x1e5);
STATIC_ASSERT(offsetof(RemotePlayerState, vehicleId) == 0x1e7);
STATIC_ASSERT(offsetof(RemotePlayerState, markerEnabled) == 0x1e9);
STATIC_ASSERT(offsetof(RemotePlayerState, marker) == 0x1f9);
STATIC_ASSERT(sizeof(RemotePlayerState) == 0x1fd);
STATIC_ASSERT(sizeof(CRemotePlayer) == 0x1fd);
// R5 address to verify
// 0x000e6158
// R5 address to verify
// 0x000e613c
// Raw native switch, default1. Other native writers remain unreviewed.
// R5 address to verify
extern DWORD g_remoteClampTurnSpeed;
// R5 address to verify
// Raw correction coefficients; native default values, other writers unreviewed.
// R5 address to verify
extern float g_remoteOnfootCorrection;
// R5 address to verify
extern float g_remoteIncarCorrection;
// 0x000e590c
// 0x000e5804
// 0x000e57f8
// 0x000e6188
// 0x000e6194
// 0x000e6174
// 0x000e6180
// R5 address to verify
// 0x000e6170
// R5 address to verify
// 0x000e6140
// R5 address to verify

#endif // REMOTEPLAYER_H
