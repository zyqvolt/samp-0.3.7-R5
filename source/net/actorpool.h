#ifndef ACTORPOOL_H
#define ACTORPOOL_H

#include "game/actor.h"

#include <windows.h>

#include <static_assert.h>

#pragma pack(push, 1)
// Packed native creation request (R5 wire layout; CActorPool::Create reads heading at 0x12).
struct ActorCreateInfo
{
    WORD id;
    int model;
    CVector position;
    float heading, health;
    BYTE invulnerable;
};
STATIC_ASSERT(sizeof(ActorCreateInfo) == 27);
class CActorPool
{
    STATIC_ASSERT(offsetof(CActor, actorBackend) == 0x48);
    STATIC_ASSERT(offsetof(CActor, invulnerable) == 0x55);
    int largestId;
    CActor* actors[1000];
    DWORD active[1000];
    void* peds[1000];
    // The constructor leaves both arrays untouched.
    DWORD state2ee4[1000];
    DWORD state3e84[1000];

public:
    // 0x00001610
    CActor* Get(WORD id)
    {
        return id < 1000 && active[id] ? actors[id] : 0;
    }
    // Raw active DWORD, not normalized to bool.
    // 0x00001640
    BOOL DoesExist(WORD id);
    // Copies the fourth float directly into the ray records.
    // 0x00001770
    WORD FindInRay(float maxCameraDistance, const CVector* origin, const CVector* end, float rayValue);
    // 0x00001900
    BOOL Create(const ActorCreateInfo* info);
    // 0x000016c0
    CActorPool();
    // 0x000018e0
    ~CActorPool();
    // 0x00001660
    void UpdateLargestId();
    // 0x000016f0
    BOOL Delete(WORD id);
    // 0x00001760
    void OnUnusedEvent(DWORD param1, DWORD param2);
    // R5 address to verify
    int GetLargestId();
    // ID in AX; native failure preserves the high half of the EAX counter.
    // 0x000018b0
    WORD Find(void* ped);
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(CActorPool) == 0x4e24);

#endif // ACTORPOOL_H
