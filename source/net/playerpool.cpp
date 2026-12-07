#include "net/playerpool.h"
#include <NetworkTypes.h>

#include "game/game.h"
#include "game/playerped.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "main.h"
#include "net/actorpool.h"
#include "net/localplayer.h"
#include "net/netgame.h"
#include "net/playerinfo.h"
#include "net/remoteplayer.h"

#include <string.h>
// 0x000fe440
char g_quitReasons[3][32] = {"Timeout", "Leaving", "Kicked"};

// R5 0x10118a64..0x10118a70 (followed by scriptrpc 257B buffer -> 0x10118b74)
DWORD g_playerPoolProcessCount = 0;
static DWORD g_playerPoolPad = 0;
static DWORD g_playerPoolPad2 = 0;
extern DWORD g_activePlayerCountCountdown;
// R5 address to verify
// 0x000e60f0
// 0x000e60e8

// R5 address to verify
// R5 address to verify

// 0x000010d0
CPlayerInfo* CPlayerPool::GetPlayerInfo(WORD player)
{
    if (player <= 1004)
    {
        CPlayerInfo* entry = *(CPlayerInfo**)((BYTE*)this + 0x1f8a + (DWORD)player * 4);
        if (entry)
            return entry;
    }
    return 0;
}

// 0x0000a4e0
const char* CPlayerPool::GetLocalPlayerName()
{
    return localName.c_str();
}

// R5 address to verify
void CPlayerPool::SetLocalPlayerName(const char* text)
{
    localName = text;
}

// 0x00013730
void CPlayerPool::SetAt(WORD player, CPlayerInfo* info)
{
    if (player <= 1004)
        *(CPlayerInfo**)((BYTE*)this + 0x1f8a + (DWORD)player * 4) = info;
}

// R5 address to verify
void CPlayerPool::SetName(WORD player, const char* text)
{
    if (player <= 1004 && players[player])
        players[player]->name.assign(text, strlen(text));
}

// 0x000137c0
BOOL CPlayerPool::Process()
{
    ++g_playerPoolProcessCount;
    for (WORD id = 0; id < 1004; ++id)
        if (connected[id] == 1)
        {
            __try
            {
                GetPlayer(id)->Process();
            }
            __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s001"))
            {
                if (GetPlayer(id))
                    GetPlayer(id)->Remove();
            }
        }
    __try
    {
        if (local)
            local->Process();
    }
    __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s002"))
    {
        // Native local-player handler performs no cleanup and returns normally.
    }
    return TRUE;
}

// 0x00013d90
WORD CPlayerPool::FindInRay(float maxCameraDistance, const CVector* origin, const CVector* end, float rayValue)
{
    struct RayPoint
    {
        CVector point;
        float value;
        DWORD unknown10;
    };
    RayPoint from, to;
    from.point.x = origin->x;
    from.point.y = origin->y;
    from.point.z = origin->z;
    from.value = rayValue;
    to.point.x = end->x;
    to.point.y = end->y;
    to.point.z = end->z;
    to.value = rayValue;
    float closest = 100000.0f;
    DWORD selected = 0xffff;
    for (int i = 0; i <= largestId; ++i)
    {
        if (!connected[i])
            continue;
        // Native GetPlayer admits low-WORD ID1004; remote itself is not guarded.
        CRemotePlayer* remote = GetPlayer((WORD)i);
        CPed* ped = remote->m_state.ped;
        if (!ped || !ped->DoesExist())
            continue;
        if (!(ped->GetDistanceToCamera() < maxCameraDistance))
            continue;
        CVector centre;
        ped->GetBoundCentre(&centre);
        if (!GameTestEntityLineSphere(&from.point, &to.point, ped->m_pGameEntity, &centre, 1.5f, 1))
            continue;
        float distance = ped->GetDistanceToPoint(origin->x, origin->y, origin->z);
        if (distance < closest)
        {
            closest = distance;
            selected = i;
        }
    }
    return (WORD)selected;
}

// 0x00013b10
void CPlayerPool::Deactivate()
{
    local->m_state.active = 0;
    *(DWORD*)&this->local->m_state.selectedClass = 0;
    for (WORD id = 0; id < 1004; ++id)
        if (IsConnected(id) == 1)
        {
            CRemotePlayer* remote = players[id] ? players[id]->remote : 0;
            remote->m_state.playerState = 0;
            remote->m_state.showNameTag = 1;
        }
}

// 0x00013f60
CPlayerInfo::~CPlayerInfo()
{
    if (remote)
    {
        delete remote;
        remote = 0;
    }
}

// 0x00013fd0
CPlayerPool::CPlayerPool()
{
    for (WORD id = 0; id < 1004; id++)
    {
        if (id <= 1004)
            players[id] = 0;
        connected[id] = 0;
    }
    local = new CLocalPlayer;
    localScore = 0;
    localPing = 0;
    localId = 0;
    largestId = 0;
}

// 0x00014090
BOOL CPlayerPool::Delete(WORD id, BYTE reason)
{
    (void)reason;
    if (id >= 1004 || !connected[id] || !players[id])
        return FALSE;
    if (local && local->m_state.spectating && local->m_state.spectateId == id)
        local->ToggleSpectating(FALSE);
    connected[id] = 0;
    delete players[id];
    players[id] = 0;
    UpdateLargestId();
    return TRUE;
}

// 0x00014120
CPlayerPool::~CPlayerPool()
{
    if (local)
        delete local;
    local = 0;
    for (WORD id = 0; id < 1004; id++)
        Delete(id, 0);
}

// 0x000141b0
CPlayerInfo::CPlayerInfo(const char* text, DWORD isNpc)
{
    npc = isNpc;
    ping = 0;
    score = 0;
    name.assign(text, strlen(text));
    remote = new CRemotePlayer;
}

// 0x00014250
BOOL CPlayerPool::Create(WORD id, const char* name, DWORD npc)
{
    CPlayerInfo* info = new CPlayerInfo(name, npc);
    if (id <= 1004)
    {
        BYTE* state = (BYTE*)this;
        CPlayerInfo** slot = (CPlayerInfo**)(state + 0x1f8a + id * 4);
        *slot = info;
        if (info)
        {
            info->remote->m_state.id = id;
            if (npc)
            {
                CRemotePlayer* remote = *slot ? (*slot)->remote : 0;
                remote->m_state.isNpc = 1;
            }
            *(DWORD*)(state + 0x2a + id * 4) = 1;
            UpdateLargestId();
            return TRUE;
        }
    }
    return FALSE;
}

// 0x00013750
void CPlayerPool::UpdateLargestId()
{
    int largest = 0;
    for (int id = 0; id < 1004; id++)
        if (connected[id])
            largest = id;
    largestId = largest;
}

// 0x00013c90
void CPlayerPool::ForceCollision()
{
    int highest = largestId;
    for (WORD id = 0; (int)id <= highest; id++)
    {
        if (id >= 1004 || connected[id] != 1)
            continue;
        CRemotePlayer* remote = players[id] ? players[id]->remote : 0;
        CPed* ped = remote->m_state.ped;
        if (ped && !ped->IsInVehicle())
        {
            savedCollision[id] = ped->GetCollisionFlag();
            ped->SetCollisionFlag(TRUE);
        }
    }
}

// 0x00013d10
void CPlayerPool::RestoreCollision()
{
    int highest = largestId;
    for (WORD id = 0; (int)id <= highest; id++)
    {
        if (id >= 1004 || connected[id] != 1)
            continue;
        CRemotePlayer* remote = players[id] ? players[id]->remote : 0;
        CPed* ped = remote->m_state.ped;
        if (ped && !ped->IsInVehicle())
        {
            if (savedCollision[id])
                ped->SetCollisionFlag(TRUE);
            else
                ped->SetCollisionFlag(FALSE);
        }
    }
}

// 0x00001a40
CLocalPlayer* CPlayerPool::GetLocalPlayer()
{
    return local;
}

// 0x000139f0
int CPlayerPool::GetCount(BOOL includeFlagged)
{
    int count = 0;
    if (includeFlagged)
    {
        for (int id = 0; id < 1004; ++id)
            if (IsConnected((WORD)id) == 1)
                ++count;
    }
    else
    {
        for (int id = 0; id < 1004; ++id)
            if (IsConnected((WORD)id) == 1 && !players[(WORD)id]->npc)
                ++count;
    }
    return count;
}

// 0x0006e850
int CPlayerPool::GetScore(WORD player)
{
    BYTE* entry;
    if (player > 1004)
        goto noEntry;
    entry = *(BYTE**)((BYTE*)this + 0x1f8a + player * 4);
    if (!entry)
    {
    noEntry:
        return 0;
    }
    return *(int*)(entry + 4);
}

// 0x0006e880
DWORD CPlayerPool::GetPing(WORD player)
{
    BYTE* entry;
    if (player > 1004)
        goto noEntry;
    entry = *(BYTE**)((BYTE*)this + 0x1f8a + player * 4);
    if (!entry)
    {
    noEntry:
        return 0;
    }
    return *(DWORD*)(entry + 0xc);
}

// 0x0006e8b0
int CPlayerPool::GetLocalScore()
{
    return localScore;
}

// 0x0006e8c0
DWORD CPlayerPool::GetLocalPing()
{
    return localPing;
}

// 0x000010b0
DWORD CPlayerPool::IsConnected(WORD player)
{
    if (player >= 1004)
        return 0;
    return *(DWORD*)((BYTE*)this + 0x2a + player * 4);
}

// R5 address to verify
DWORD CPlayerPool::GetPlayerInfoFlag(WORD player)
{
    BYTE* entry;
    if (player > 1004)
        goto noEntry;
    entry = *(BYTE**)((BYTE*)this + 0x1f8a + player * 4);
    if (!entry)
    {
    noEntry:
        return 0;
    }
    return *(DWORD*)(entry + 8);
}

// 0x000138c0
WORD CPlayerPool::Find(void* ped)
{
    for (WORD player = 0; (int)player <= largestId; ++player)
    {
        if (IsConnected(player) == 1)
        {
            CPlayerInfo* entry = players[player];
            CRemotePlayer* remote = entry ? entry->remote : 0;
            // Native reads the ped pointer without guarding a null remote record.
            CPed* wrapper = remote->m_state.ped;
            if (wrapper && wrapper->m_pGamePed && ped == wrapper->m_pGamePed)
            {
                entry = players[player];
                remote = entry ? entry->remote : 0;
                return remote->m_state.id;
            }
        }
    }
    return 0xffff;
}

// R5 address to verify
void CPlayerPool::ProcessPlayerPosesAndAccessories()
{
    CLocalPlayer* local = this->local;
    if (local && local->m_state.ped)
    {
        local->m_state.ped->ProcessAnimationPose();
        local = this->local;
        local->m_state.ped->ProcessAccessories();
    }
    // Native captures the highest ID once; the WORD counter wraps naturally.
    int highest = largestId;
    for (WORD player = 0; (int)player <= highest; ++player)
    {
        if (player >= 1004 || connected[player] != 1)
            continue;
        CPlayerInfo* entry = players[player];
        CRemotePlayer* remote = entry ? entry->remote : 0;
        // Preserve the native unchecked remote+4 read for inconsistent records.
        if (remote->m_state.ped)
        {
            remote->m_state.ped->ProcessAnimationPose();
            remote->m_state.ped->ProcessAccessories();
        }
    }
}

#define GET_PED_ACCESSORY(ped, slot) \
    ((slot) >= 0 && (slot) < 10 && (ped)->m_accessoryOccupied[slot] \
        ? (CObject*)(ped)->m_accessoryObjects[slot] : 0)

// 0x00013b70
CObject* CPlayerPool::FindAccessory(void* backend)
{
    CLocalPlayer* local = this->local;
    CPed* ped = local ? local->m_state.ped : 0;
    if (ped)
        for (int slot = 0; slot < 10; slot++)
        {
            CObject* object = GET_PED_ACCESSORY(ped, slot);
            if (object && ((CEntity*)object)->m_pGameEntity == backend)
                return GET_PED_ACCESSORY(ped, slot);
        }
    int highest = largestId;
    for (WORD player = 0; (int)player <= highest; ++player)
    {
        if (player >= 1004 || connected[player] != 1)
            continue;
        CPlayerInfo* entry = players[player];
        CRemotePlayer* remote = entry ? entry->remote : 0;
        // Native dereferences remote+4 even for inconsistent records.
        ped = remote->m_state.ped;
        if (!ped)
            continue;
        for (int slot = 0; slot < 10; slot++)
        {
            CObject* object = GET_PED_ACCESSORY(ped, slot);
            if (object && ((CEntity*)object)->m_pGameEntity == backend)
                return GET_PED_ACCESSORY(ped, slot);
        }
    }
    return 0;
}

#undef GET_PED_ACCESSORY

// 0x000175c0
const char* CPlayerPool::GetName(WORD player)
{
    BYTE* state = (BYTE*)this;
    if (player == localId)
        return localName.c_str();
    BYTE* entry = 0;
    if (player <= 1004)
        entry = *(BYTE**)(state + 0x1f8a + player * 4);
    if (!entry)
        return 0;
    return *(DWORD*)(entry + 0x2c) >= 16 ? *(char**)(entry + 0x18) : (char*)entry + 0x18;
}

// R5 address to verify
int CPlayerPool::GetLargestId()
{
    return largestId;
}

// R5 address to verify
WORD CPlayerPool::GetLocalId()
{
    return localId;
}

// R5 address to verify
void CPlayerPool::SetLocalId(WORD id)
{
    localId = id;
}

// R5 address to verify
void CPlayerPool::SetScore(WORD id, int value)
{
    if (id == localId)
    {
        localScore = value;
        return;
    }
    if (id > 1004)
        return;
    CPlayerInfo* info = *(CPlayerInfo**)((BYTE*)this + 0x1f8a + (DWORD)id * 4);
    if (info)
        info->score = value;
}

// R5 address to verify
void CPlayerPool::SetPing(WORD id, DWORD value)
{
    if (id == localId)
    {
        localPing = value;
        return;
    }
    if (id > 1004)
        return;
    CPlayerInfo* info = *(CPlayerInfo**)((BYTE*)this + 0x1f8a + (DWORD)id * 4);
    if (info)
        info->ping = value;
}

// Does not use ECX or stack arguments.
// R5 address to verify
DWORD GetCachedActivePlayerCount()
{
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    DWORD countdown = g_activePlayerCountCountdown;
    WORD id = 0;
    if (countdown)
    {
        g_activePlayerCountCountdown = countdown - 1;
        return g_cachedActivePlayerCount;
    }
    DWORD count = 0;
    g_activePlayerCountCountdown = 30;
    g_cachedActivePlayerCount = count;
    if (pool)
    {
        int largest = pool->largestId;
        for (; (int)id <= largest; ++id)
        {
            if (id < 1004 && pool->connected[id])
            {
                CPlayerInfo* info = pool->players[id];
                CRemotePlayer* remote = info ? info->remote : 0;
                // The native body deliberately has no null-remote guard here.
                if (*(void**)((BYTE*)remote + 0x1dd) && remote->m_state.playerState)
                    g_cachedActivePlayerCount = ++count;
            }
        }
    }
    return count;
}

// 0x00017610
void CRemotePlayer::Chat(char* text)
{
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->pools->players;
    const char* name = players->GetName(m_state.id);
    g_pChat->AddChatMessage(name, (PlayerColors::Get(m_state.id) >> 8) | 0xff000000, text);
}
