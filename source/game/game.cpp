#include "game/game.h"
#include <NetworkTypes.h>

#include "game/aimstuff.h"
#include "game/animation.h"
#include "game/custommodels.h"
#include "game/entity.h"
#include "game/hooks.h"
#include "game/keystuff.h"
#include "game/modelfile.h"
#include "game/object.h"
#include "game/patches.h"
#include "game/playerped.h"
#include "game/scripting.h"
#include "game/util.h"
#include "game/vehicle.h"
#include "main.h"

#include <GetTime.h>

#include <process.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CALL_GTA_CLEAR_MOUSE_DELTA() __asm { mov edx, 0x541bd0 } __asm { call edx }
#define CALL_GTA_UPDATE_MOUSE() __asm { mov edx, 0x541dd0 } __asm { call edx }
// 0x00150340

// 0x0026eb40
// 0x0026eb28
// R5 address to verify
// 0x00113920
BYTE g_gameLegacyPatchA[5] = {0x90, 0x90, 0x90, 0x6a, 0x00};
// 0x00113928
BYTE g_gameLegacyPatchB[5] = {0x8d, 0x44, 0x24, 0x13, 0x50};
// 0x00113930
BYTE g_gameKeyCall[5] = {0xe8, 0x46, 0xf3, 0xfe, 0xff};
// 0x00113938
BYTE g_gameMouseCallEU[5] = {0xe8, 0x04, 0x7b, 0x20, 0x00};
// 0x00113940
BYTE g_gameMouseCallUS[5] = {0xe8, 0xb4, 0x7a, 0x20, 0x00};

// R5 0x10150330..0x101506a8
static DWORD g_gamePrePad[210] = {0};
DWORD g_gameMouseDummy = 0;
char* g_gameTextBuffer = 0;
HWND g_gameInputCooperativeWindow = 0;
static DWORD g_gamePad1 = 0;
BOOL g_gameUsedPlayerSlots[210] = {0};
BYTE g_frameKeyCycle = 0;
DWORD g_frameKeyCycleTick = 0;
DWORD g_frameSampleCount = 0;
DWORD g_frameSampleTick = 0;
DWORD g_frameSleepTick = 0;
float g_frameScale = 0.0f;
IUnknown* g_gameLastReleasedResource = 0;
BYTE g_gameTimerOverridden = 0;

// 0x00150334
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// 0x0015181c
// R5 0x100ec56c..0x100ec787 (27 game opcodes in exact R5 order; camera/audio/vehicle opcodes moved to their own TUs)
const Scripting::OpcodeInfo g_gameRequestModelCommand = {0x247, "i"};
const Scripting::OpcodeInfo g_gameLoadModelsCommand = {0x38b, ""};
const Scripting::OpcodeInfo g_gameSetWorldTime = {0xc0, "ii"};
const Scripting::OpcodeInfo g_gameModelAvailableCommand = {0x248, "i"};
const Scripting::OpcodeInfo g_gameDeleteMarkerCommand = {0x164, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_gameMarkerColorCommand = {0x165, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_gameCreateMarkerCommand = {0x4ce, {0x66, 0x66, 0x66, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_gameMarkerModeCommand = {0x168, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_gameCreateMarkerType3Command = {0x2a7, {0x66, 0x66, 0x66, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_gameCreateMarkerType1Command = {0x2a8, {0x66, 0x66, 0x66, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_gameLocateCheckpointCommand = {0xfe, {0x69, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_gameIncreaseMoneyCommand = {0x109, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_gameFindGroundZCommand = {0x2ce, {0x66, 0x66, 0x66, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_gameCreateRacingCheckpointCommand = {0x6d5, {0x69, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_gameDeleteRacingCheckpointCommand = {0x6d6, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_gameDisableTrainTrafficCommand = {0x6d7, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_gameReleaseModelCommand = {0x249, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_gameCurrentInteriorCommand = {0x77e, "v"};
const Scripting::OpcodeInfo g_gameRefreshRendererCommand = {0x4e4, {0x66, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_gameRequestAnimationCommand = {0x4ed, {0x73, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_gameIsAnimationLoadedCommand = {0x4ee, {0x73, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_gameReleaseAnimationCommand = {0x4ef, "s"};
const Scripting::OpcodeInfo g_gameClearTextCommand = {0xbe, {0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_gameCreatePickupCommand = {0x213, {0x69, 0x69, 0x66, 0x66, 0x66, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_gameCreateWeaponPickupCommand = {0x32b, "iiifffv"};
const Scripting::OpcodeInfo g_gameCreateMarkerType2Command = {0x570, {0x66, 0x66, 0x66, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_gameZoneDisplayCommand = {0x9ba, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// g_frameScaleNumerator moved to gui.cpp

// R5 address to verify
int CGame::GetCursorMode()
{
    return m_nCursorMode;
}

// R5 address to verify
void CGame::ResetInputEnableWait()
{
    m_nInputEnableWaitFrames = 0;
}

// R5 address to verify
void CGame::SetHeadMovement(BOOL enabled)
{
    m_bHeadMove = enabled;
}

// R5 address to verify
void CGame::SetCheckpointEnabled(DWORD enabled)
{
    m_checkpoints.enabled = enabled;
}

// R5 address to verify
void CGame::SetRacingCheckpointEnabled(DWORD enabled)
{
    m_checkpoints.raceEnabled = enabled;
}

// 0x0009ff80
CGame::CGame()
{
    m_pAudio = new CAudio;
    m_pCamera = new CCamera;
    m_pPlayerPed = 0;
    m_checkpoints.enabled = 0;
    m_checkpoints.raceEnabled = 0;
    m_checkpoints.raceCheckpoint = 0;
    m_nCursorMode = 0;
    m_nInputEnableWaitFrames = 0;
    m_bClockEnabled = FALSE;
    unknown6d = 0;
    memset(g_gameUsedPlayerSlots, 0, sizeof(g_gameUsedPlayerSlots));
    memset(m_aKeepLoadedVehicleModels, 0, sizeof(m_aKeepLoadedVehicleModels));
    m_nTrackedNameDigestMatches = 0;
    m_bHeadMove = TRUE;
    m_nFrameLimiter = 90;
}

// 0x000a1370
IDirect3DDevice9* CGame::GetDevice()
{
    IDirect3DDevice9* device = 0;
    if (g_gameVersion == 1)
    {
        // clang-format off
        __asm mov edx,0x7f9d50
        __asm call edx
        __asm mov device,eax
        // clang-format on
    }
    else if (g_gameVersion == 2)
    {
        // clang-format off
        __asm mov edx,0x7f9d90
        __asm call edx
        __asm mov device,eax
        // clang-format on
    }
    return device;
}

// 0x000a0930
BOOL CGame::IsStarted()
{
    return *(BYTE*)0xba6831 == 0;
}

// 0x000a0bb0
void CGame::SetFrameLimiter(int value)
{
    m_nFrameLimiter = value;
    UnFuck((void*)0xc1704c, 4);
    *(DWORD*)0xc1704c = 200;
}

// 0x000a1460
void CGame::EnableClock(bool enable)
{
    char format[] = {'%', '0', '2', 'd', ':', '%', '0', '2', 'd', '\0'};
    UnFuck((void*)0x859a6c, 10);
    if (enable)
    {
        UnFuck((void*)0x52cf10, 1);
        *(BYTE*)0x52cf10 = 0x56;
        m_bClockEnabled = TRUE;
        memcpy((void*)0x859a6c, format, sizeof(format));
    }
    else
    {
        UnFuck((void*)0x52cf10, 1);
        *(BYTE*)0x52cf10 = 0xc3;
        m_bClockEnabled = FALSE;
        memset((void*)0x859a6c, 0, 10);
    }
}

// 0x00002d20
CAudio* CGame::GetAudio()
{
    return m_pAudio;
}

// 0x00002d30
CCamera* CGame::GetCamera()
{
    return m_pCamera;
}

// 0x00002d40
BOOL CGame::DoesHeadMoves()
{
    return m_bHeadMove;
}

// GTA SA virtual addresses: fixed range8E6C10..8E7C8C, stride20 (211 records).
// Tests the entire DWORD, never substitute a live vehicle-pool count.
// 0x000a15f0
int CGame::CountBackendVehicleModelRecords()
{
    int count = 0;
    for (DWORD address = 0x8e6c10; address != 0x8e7c8c; address += 20)
    {
        if (*(DWORD*)address)
            ++count;
    }
    return count;
}

// GTA SA virtual addresses: direct original game storage; no SA-MP-owned alias.
// 0x000a0f90
int CGame::GetPlayerMoney()
{
    return *(int*)0xb7ce50;
}

// GTA SA virtual addresses: direct original game storage; no SA-MP-owned alias.
// 0x000a15d0
DWORD CGame::GetUsedMemory()
{
    return *(DWORD*)0x8e4cb4;
}

// GTA SA virtual addresses: direct original game storage; no SA-MP-owned alias.
// 0x000a15e0
DWORD CGame::GetStreamingMemory()
{
    return *(DWORD*)0x8a5a80;
}

// GTA SA virtual addresses: direct original game storage; no SA-MP-owned alias.
// 0x000a1420
void CGame::SetWantedLevel(BYTE level)
{
    *(BYTE*)0x58db60 = level;
}

// GTA SA virtual addresses: direct original game storage; no SA-MP-owned alias.
// 0x000a0ae0
void CGame::GetWorldTime(BYTE* hour, BYTE* minute)
{
    *minute = *(BYTE*)0xb70152;
    *hour = *(BYTE*)0xb70153;
}

// 0x000a0c10
void CGame::DisableTrainTraffic()
{
    Scripting::ProcessCommand(&g_gameDisableTrainTrafficCommand, 0);
}

// 0x000a0c50
void CGame::RequestAnimation(const char* name)
{
    Scripting::ProcessCommand(&g_gameRequestAnimationCommand, name);
}

// 0x000a0c70
DWORD CGame::IsAnimationLoaded(const char* name)
{
    return Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, name);
}

// 0x000a0ec0
void CGame::DeleteMarker(DWORD marker)
{
    Scripting::ProcessCommand(&g_gameDeleteMarkerCommand, marker);
}

// 0x000a0f70
void CGame::IncreasePlayerMoney(int amount)
{
    Scripting::ProcessCommand(&g_gameIncreaseMoneyCommand, 0, amount);
}

// 0x000a1520
void CGame::EnableZoneDisplaying(BYTE enabled)
{
    Scripting::ProcessCommand(&g_gameZoneDisplayCommand, (DWORD)enabled);
}

// 0x000a1540
void CGame::EnableStuntBonus(BYTE enabled)
{
    // GTA SA virtual address: 0x00a4a474.
    UnFuck((void*)0xa4a474, 4);
    *(DWORD*)0xa4a474 = enabled;
}

// 0x000a1400
void CGame::SetWorldGravity(float gravity)
{
    // GTA SA virtual address: 0x00863984; store raw float bits without x87 conversion.
    UnFuck((void*)0x863984, 4);
    *(DWORD*)0x863984 = *(DWORD*)&gravity;
}

// 0x000a15b0
void CGame::LoadScene(const char* name)
{
    // GTA SA virtual address: 0x005b8700, cdecl.
    // clang-format off
    __asm
    {
        push name
        mov ebx, 0x5b8700
        call ebx
        pop ebx
    }
    // clang-format on
}

// 0x000a1b80
void CGame::LoadCollisionFile(const char* name)
{
    // GTA SA virtual address: 0x005b4e60, cdecl; native second argument is zero.
    // clang-format off
    __asm
    {
        push 0
        push name
        mov edx, 0x5b4e60
        call edx
        pop edx
        pop edx
    }
    // clang-format on
}

// 0x000a1ba0
void CGame::LoadCullZone(const char* name)
{
    // GTA SA virtual address: 0x005b4b40, cdecl.
    // clang-format off
    __asm
    {
        push name
        mov edx, 0x5b4b40
        call edx
        pop edx
    }
    // clang-format on
}

// 0x000a13e0
void* CGame::GetWeaponInfo(int weapon, int skill)
{
    // GTA SA virtual address: 0x00743c60, cdecl; raw backend pointer.
    void* info;
    // clang-format off
    __asm
    {
        push skill
        push weapon
        mov edx, 0x743c60
        call edx
        pop ecx
        pop ecx
        mov info, eax
    }
    // clang-format on
    return info;
}

// 0x000a1bd0
void CGame::DisableAutoAiming()
{
    // GTA SA virtual addresses: 0x0060dc50 and 0x0060e530..0x0060e532.
    UnFuck((void*)0x60dc50, 1);
    *(BYTE*)0x60dc50 = 0xc3;
    UnFuck((void*)0x60e530, 3);
    *(BYTE*)0x60e530 = 0xc2;
    *(BYTE*)0x60e531 = 8;
    *(BYTE*)0x60e532 = 0;
}

// 0x000a1560
void CGame::DisableEnterExits()
{
    // GTA SA virtual address: 0x0096a7d8; unchecked native array/count prefix.
    DWORD pool = *(DWORD*)0x96a7d8;
    DWORD entries = *(DWORD*)pool;
    int count = 0;
    int index = 0;
    // clang-format off
    __asm
    {
        mov ecx, pool
        mov eax, [ecx + 8]
        mov count, eax
    }
    // clang-format on
    BYTE* slot;
    while (index != count)
    {
        slot = (BYTE*)entries + 60 * index;
        // clang-format off
        __asm
        {
            mov eax, slot
            and word ptr [eax + 48], 0
        }
        // clang-format on
        ++index;
    }
}

// 0x000a0400
float CGame::FindGroundZ(float x, float y, float z)
{
    Scripting::ProcessCommand(&g_gameFindGroundZCommand, (double)x, (double)y, (double)z, &z);
    return z;
}

// 0x000a0c20
void CGame::RefreshRenderer(float x, float y)
{
    Scripting::ProcessCommand(&g_gameRefreshRendererCommand, (double)x, (double)y);
}

// R5 address to verify
inline BYTE CGame::FindFreePlayerSlot()
{
    for (BYTE player = 2; player != 210; player++)
    {
        if (g_gameUsedPlayerSlots[player] != 1)
            return player;
    }
    return 0;
}

// 0x000a0110
CPed* CGame::CreatePed(int model, float x, float y, float z, float rotation, DWORD, BOOL playerFlag)
{
    BYTE slot = FindFreePlayerSlot();
    if (!slot)
        return 0;
    CPed* ped = new CPed(slot, model, x, y, z, rotation);
    if (ped && ped->m_pGamePed)
    {
        g_gameUsedPlayerSlots[slot] = 1;
        if (playerFlag)
            GameSetPlayerFlag(slot, TRUE);
        else
            GameSetPlayerFlag(slot, FALSE);
    }
    // Native returns an allocated wrapper even when its GTA backend is null.
    return ped;
}

// 0x000a0250
CVehicle* CGame::CreateVehicle(int model, float x, float y, float z, float rotation, BOOL siren)
{
    // Native indexes this+model-0x122 without a model-range check.
    DWORD keepLoaded = 0;
    if (m_aKeepLoadedVehicleModels[model - 400])
        keepLoaded = 1;
    CVehicle* vehicle = new CVehicle(model, x, y, z, rotation, keepLoaded, siren);
    // Native dereferences even a null allocation; failed backend creation leaks this wrapper.
    return vehicle->m_pGameVehicle ? vehicle : 0;
}

// 0x000a0210
BOOL CGame::RemovePed(CPed* ped)
{
    if (ped)
    {
        BYTE player = ped->m_nPlayerNumber;
        delete ped;
        g_gameUsedPlayerSlots[player] = FALSE;
        return TRUE;
    }
    return FALSE;
}

// 0x000a20c0
void CGame::ResetMoney()
{
    // GTA SA virtual address: 0x00b7ce50; native abs/negation also preserves INT_MIN on x86.
    int money = *(int*)0xb7ce50;
    if (money)
    {
        if (money < 0)
            Scripting::ProcessCommand(&g_gameIncreaseMoneyCommand, 0, abs(money));
        else
            Scripting::ProcessCommand(&g_gameIncreaseMoneyCommand, 0, -money);
    }
}

// 0x000a0d60
void CGame::DeleteRacingCheckpoint()
{
    if (m_checkpoints.raceCheckpoint)
    {
        Scripting::ProcessCommand(&g_gameDeleteRacingCheckpointCommand, m_checkpoints.raceCheckpoint);
        m_checkpoints.raceCheckpoint = 0;
    }
    m_checkpoints.raceEnabled = 0;
}

// 0x000a0d90
DWORD CGame::CreateMarker(int icon, float x, float y, float z, DWORD color, int type)
{
    DWORD marker = 0;
    if (type == 0)
        Scripting::ProcessCommand(&g_gameCreateMarkerCommand, (double)x, (double)y, (double)z, icon, &marker);
    else if (type == 1)
        Scripting::ProcessCommand(&g_gameCreateMarkerType1Command, (double)x, (double)y, (double)z, icon, &marker);
    else if (type == 2)
        Scripting::ProcessCommand(&g_gameCreateMarkerType2Command, (double)x, (double)y, (double)z, icon, &marker);
    else if (type == 3)
        Scripting::ProcessCommand(&g_gameCreateMarkerType3Command, (double)x, (double)y, (double)z, icon, &marker);
    else
        Scripting::ProcessCommand(&g_gameCreateMarkerCommand, (double)x, (double)y, (double)z, icon, &marker);
    if (icon == 0)
    {
        if (color < 1004u)
        {
            Scripting::ProcessCommand(&g_gameMarkerColorCommand, marker, color);
            Scripting::ProcessCommand(&g_gameMarkerModeCommand, marker, 2);
        }
        else
        {
            Scripting::ProcessCommand(&g_gameMarkerColorCommand, marker, color);
            Scripting::ProcessCommand(&g_gameMarkerModeCommand, marker, 3);
        }
    }
    return marker;
}

// 0x000a1de0
void CGame::SetCheckpoint(const CVector* position, const CVector* size)
{
    GameCheckpointState* s = &m_checkpoints;
    s->position = *position;
    s->size = *size;
    if (s->marker)
    {
        Scripting::ProcessCommand(&g_gameDeleteMarkerCommand, s->marker);
        s->marker = 0;
        DWORD marker = 0;
        Scripting::ProcessCommand(&g_gameCreateMarkerCommand, (double)s->position.x, (double)s->position.y, (double)s->position.z, 0, &marker);
        Scripting::ProcessCommand(&g_gameMarkerColorCommand, marker, 1005);
        Scripting::ProcessCommand(&g_gameMarkerModeCommand, marker, 3);
        s->marker = marker;
    }
}

// 0x000a1ea0
void CGame::CreateRacingCheckpoint()
{
    GameCheckpointState* s = &m_checkpoints;
    if (s->raceCheckpoint)
    {
        Scripting::ProcessCommand(&g_gameDeleteRacingCheckpointCommand, s->raceCheckpoint);
        s->raceCheckpoint = 0;
    }
    s->raceEnabled = 0;
    Scripting::ProcessCommand(&g_gameCreateRacingCheckpointCommand, (DWORD)s->raceType, (double)s->racePosition.x, (double)s->racePosition.y, (double)s->racePosition.z,
                              (double)s->raceNext.x, (double)s->raceNext.y, (double)s->raceNext.z, (double)s->raceSize, &s->raceCheckpoint);
    s->raceEnabled = 1;
}

// 0x000a2100
void CGame::SetRacingCheckpoint(BYTE type, const CVector* position, const CVector* next, float size)
{
    m_checkpoints.racePosition = *position;
    m_checkpoints.raceNext = *next;
    m_checkpoints.raceSize = size;
    m_checkpoints.raceType = type;
    if (m_checkpoints.raceMarker)
    {
        Scripting::ProcessCommand(&g_gameDeleteMarkerCommand, m_checkpoints.raceMarker);
        m_checkpoints.raceMarker = 0;
        DWORD marker = 0;
        Scripting::ProcessCommand(&g_gameCreateMarkerCommand, (double)m_checkpoints.racePosition.x, (double)m_checkpoints.racePosition.y, (double)m_checkpoints.racePosition.z, 0,
                                  &marker);
        Scripting::ProcessCommand(&g_gameMarkerColorCommand, marker, 1005);
        Scripting::ProcessCommand(&g_gameMarkerModeCommand, marker, 3);
        m_checkpoints.raceMarker = marker;
    }
    CreateRacingCheckpoint();
}

// 0x000a1f20
void CGame::ProcessCheckpoints()
{
    GameCheckpointState* s = &m_checkpoints;
    if (s->enabled)
    {
        CPed* ped = GetPlayerPed();
        if (ped)
        {
            Scripting::ProcessCommand(&g_gameLocateCheckpointCommand, ped->m_nHandle, (double)s->position.x, (double)s->position.y, (double)s->position.z, (double)s->size.x,
                                      (double)s->size.y, (double)s->size.z, 1);
            if (!s->marker)
            {
                DWORD marker = 0;
                Scripting::ProcessCommand(&g_gameCreateMarkerCommand, (double)s->position.x, (double)s->position.y, (double)s->position.z, 0, &marker);
                Scripting::ProcessCommand(&g_gameMarkerColorCommand, marker, 1005);
                Scripting::ProcessCommand(&g_gameMarkerModeCommand, marker, 3);
                s->marker = marker;
            }
        }
    }
    else if (s->marker)
    {
        Scripting::ProcessCommand(&g_gameDeleteMarkerCommand, s->marker);
        s->marker = 0;
    }
    if (s->raceEnabled)
    {
        if (GetPlayerPed() && !s->raceMarker)
        {
            DWORD marker = 0;
            Scripting::ProcessCommand(&g_gameCreateMarkerCommand, (double)s->racePosition.x, (double)s->racePosition.y, (double)s->racePosition.z, 0, &marker);
            Scripting::ProcessCommand(&g_gameMarkerColorCommand, marker, 1005);
            Scripting::ProcessCommand(&g_gameMarkerModeCommand, marker, 3);
            s->raceMarker = marker;
        }
    }
    else if (s->raceMarker)
    {
        Scripting::ProcessCommand(&g_gameDeleteMarkerCommand, s->raceMarker);
        if (s->raceCheckpoint)
        {
            Scripting::ProcessCommand(&g_gameDeleteRacingCheckpointCommand, s->raceCheckpoint);
            s->raceCheckpoint = 0;
        }
        s->raceEnabled = 0;
        s->raceMarker = 0;
    }
}

// 0x000a0ce0 (0.3.7-R5)
void CGame::DisplayGameText(const char* text, int time, int style)
{
    if (style <= 200)
    {
        Scripting::ProcessCommand(&g_gameClearTextCommand);
        *(DWORD*)g_gameTextBuffer = 0;
        strncpy(g_gameTextBuffer, text, 512);
        for (char* character = g_gameTextBuffer; *character; ++character)
        {
            const unsigned char value = *character;
            if (value >= 1 && value < 0x20 && value != '\n')
                *character = ' ';
        }
        // GTA SA virtual address: 0x0069f2b0, cdecl.
        // clang-format off
        __asm
        {
            push style
            push time
            push g_gameTextBuffer
            mov eax, 0x69f2b0
            call eax
            add esp, 12
        }
        // clang-format on
    }
}

// 0x000a11f0
#define IsModelLoaded(model) ((model) > 20000 ? TRUE : Scripting::ProcessCommand(&g_gameModelAvailableCommand, (model)))

DWORD CGame::CreatePickup(int model, int type, float x, float y, float z, DWORD* index)
{
    int selected = model;
    if (!GameHasModelInfoForObject(selected))
        selected = 18631;
    else if (selected > 20000 || selected < 0)
        goto createPickup;
    if (!Scripting::ProcessCommand(&g_gameModelAvailableCommand, selected))
    {
        Scripting::ProcessCommand(&g_gameRequestModelCommand, selected);
        Scripting::ProcessCommand(&g_gameLoadModelsCommand);
        while (!IsModelLoaded(selected))
            ::Sleep(1);
    }
createPickup:
    // The native output aliases the original model argument, not the selected fallback.
    Scripting::ProcessCommand(&g_gameCreatePickupCommand, selected, type, (double)x, (double)y, (double)z, &model);
    // The native handle conversion goes through a byte offset into the pickup pool.
    const int pickupEntrySize = 32;
    int pickupOffset = (model & 0xffff) * pickupEntrySize;
    if (pickupOffset)
        pickupOffset /= pickupEntrySize;
    if (index)
        *index = pickupOffset;
    return (DWORD)model;
}

// 0x000a1440
void CGame::DrawGangZone(const float* position, DWORD color)
{
    // GTA SA virtual addresses: radar flag0x00ba67a4 and cdecl draw0x005853d0.
    ((void(__cdecl*)(const float*, DWORD*, BYTE))0x5853d0)(position, &color, *(BYTE*)0xba67a4);
}

// 0x000a09a0
inline void CGame::ReleaseModel(int model, BYTE force)
{
    if (model >= 0)
    {
        if (model >= 20000)
            return;
        if (force)
        {
            if (Scripting::ProcessCommand(&g_gameModelAvailableCommand, model))
            {
                // GTA SA virtual address: 0x004089a0, cdecl model argument.
                // clang-format off
                __asm
                {
                    push model
                    mov edx, 0x4089a0
                    call edx
                    pop edx
                }
                // clang-format on
            }
        }
        else if (Scripting::ProcessCommand(&g_gameModelAvailableCommand, model))
        {
            Scripting::ProcessCommand(&g_gameReleaseModelCommand, model);
        }
    }
    else
    {
        if (g_customModels && g_customModels->IsObjectEntry(model) && !GamePoolHasObjectModel(model))
            g_customModels->ReleaseObjectModel(model);
    }
}

// 0x000a1610
void CGame::SetRequiredVehicleModels(BYTE* priorities)
{
    memset(m_aKeepLoadedVehicleModels, 0, sizeof(m_aKeepLoadedVehicleModels));
    for (int model = 400; model != 612; model++)
        ReleaseModel(model, 0);
    int models[212];
    int i = 0;
    do
    {
        models[i] = 400 + i;
    }
    while (++i != 212);
    for (int pass = 0; pass < 211; pass++)
    {
        for (int j = 0; j < 211 - pass; j++)
        {
            if (priorities[j + 1] > priorities[j])
            {
                BYTE priority = priorities[j];
                int model = models[j];
                priorities[j] = priorities[j + 1];
                models[j] = models[j + 1];
                priorities[j + 1] = priority;
                models[j + 1] = model;
            }
        }
    }
    i = 0;
    do
    {
        if (priorities[i] > 0)
        {
            int model = models[i];
            Scripting::ProcessCommand(&g_gameRequestModelCommand, model);
            Scripting::ProcessCommand(&g_gameLoadModelsCommand);
            m_aKeepLoadedVehicleModels[model - 400] = true;
        }
    }
    while (++i != 80);
}

// 0x000a04b0
void GameClearMouseDelta()
{
    *(DWORD*)0xb73424 = 0;
    *(DWORD*)0xb73428 = 0;
    // clang-format off
    CALL_GTA_CLEAR_MOUSE_DELTA()
    // clang-format on
}

// R5 address to verify
void GameUpdateMouse()
{
    // clang-format off
    CALL_GTA_UPDATE_MOUSE()
    // clang-format on
}

// 0x000a04e0
void GameDisableMousePointers()
{
    memset((void*)0xb7340c, 0, 3 * sizeof(DWORD));
    UnFuck((void*)0x53f47a, 4);
    UnFuck((void*)0x53f49a, 4);
    UnFuck((void*)0x53f4b3, 4);
    *(DWORD*)0x53f47a = (DWORD)&g_gameMouseDummy;
    *(DWORD*)0x53f49a = (DWORD)&g_gameMouseDummy;
    *(DWORD*)0x53f4b3 = (DWORD)&g_gameMouseDummy;
}

// 0x000a0530
void GameRestoreMousePointers()
{
    UnFuck((void*)0x53f47a, 4);
    UnFuck((void*)0x53f49a, 4);
    UnFuck((void*)0x53f4b3, 4);
    *(DWORD*)0x53f47a = 0xb73410;
    *(DWORD*)0x53f49a = 0xb73414;
    *(DWORD*)0x53f4b3 = 0xb7340c;
}

// 0x000a0580
void GameDisableMouseCalls()
{
    UnFuck((void*)0x53f417, 5);
    memset((void*)0x53f417, 0x90, 5);
    UnFuck((void*)0x53f41f, 4);
    *(BYTE*)0x53f41f = 0x33;
    *(BYTE*)0x53f420 = 0xc0;
    *(BYTE*)0x53f421 = 0x0f;
    *(BYTE*)0x53f422 = 0x84;
}

// 0x000a0920
BOOL CGame::IsMenuVisible()
{
    return *(DWORD*)0xba67a4 != 0;
}

// 0x000a06f0
void CGame::SetCursorMode(int mode, BOOL immediately)
{
    CGame* state = this;
    if (mode == 2)
    {
        UnFuck((void*)0x541df5, 5);
        memset((void*)0x541df5, 0x90, 5);
        GameDisableMouseCalls();
        *(DWORD*)0xb73424 = 0;
        *(DWORD*)0xb73428 = 0;
        // clang-format off
        CALL_GTA_CLEAR_MOUSE_DELTA()
        CALL_GTA_UPDATE_MOUSE()
        // clang-format on
        UnFuck((void*)0x6194a0, 1);
        *(BYTE*)0x6194a0 = 0xc3;
        g_gameD3DDevice->ShowCursor(TRUE);
        state->m_nCursorMode = 2;
    }
    else if (mode == 1)
    {
        if (state->m_nCursorMode != 1)
        {
            UnFuck((void*)0x541df5, 5);
            memset((void*)0x541df5, 0x90, 5);
            state->m_nCursorMode = 1;
        }
    }
    else if (mode == 3)
    {
        if (state->m_nCursorMode != 3)
        {
            GameDisableMouseCalls();
            *(DWORD*)0xb73424 = 0;
            *(DWORD*)0xb73428 = 0;
            // clang-format off
            CALL_GTA_CLEAR_MOUSE_DELTA()
            CALL_GTA_UPDATE_MOUSE()
            // clang-format on
            UnFuck((void*)0x6194a0, 1);
            *(BYTE*)0x6194a0 = 0xc3;
            g_gameD3DDevice->ShowCursor(TRUE);
            state->m_nCursorMode = 3;
        }
    }
    else if (mode == 4)
    {
        if (state->m_nCursorMode != 4)
        {
            GameDisableMousePointers();
            *(DWORD*)0xb73424 = 0;
            *(DWORD*)0xb73428 = 0;
            // clang-format off
            CALL_GTA_CLEAR_MOUSE_DELTA()
            CALL_GTA_UPDATE_MOUSE()
            // clang-format on
            UnFuck((void*)0x6194a0, 1);
            *(BYTE*)0x6194a0 = 0xc3;
            state->m_nCursorMode = 4;
        }
    }
    else if (mode == 0 && state->m_nCursorMode != 0)
    {
        state->m_nInputEnableWaitFrames = immediately ? 0 : 10;
        g_gameD3DDevice->ShowCursor(FALSE);
        state->m_nCursorMode = 0;
    }
}

// 0x000a05d0
void CGame::ProcessInputEnabling()
{
    CGame* state = this;
    if (state->m_nCursorMode == 0)
    {
        if (state->m_nInputEnableWaitFrames == 0)
        {
            UnFuck((void*)0x541df5, 5);
            memcpy((void*)0x541df5, g_gameKeyCall, 5);
            if (g_gameVersion == 1)
            {
                UnFuck((void*)0x53f417, 5);
                memcpy((void*)0x53f417, g_gameMouseCallUS, 5);
            }
            else
            {
                UnFuck((void*)0x53f417, 5);
                memcpy((void*)0x53f417, g_gameMouseCallEU, 5);
            }
            GameRestoreMousePointers();
            // Native changes protection at +2, then writes the four-byte instruction.
            UnFuck((void*)0x53f421, 4);
            *(BYTE*)0x53f41f = 0x85;
            *(BYTE*)0x53f420 = 0xc0;
            *(BYTE*)0x53f421 = 0x0f;
            *(BYTE*)0x53f422 = 0x8c;
            *(DWORD*)0xb73424 = 0;
            *(DWORD*)0xb73428 = 0;
            // clang-format off
            CALL_GTA_CLEAR_MOUSE_DELTA()
            CALL_GTA_UPDATE_MOUSE()
            // clang-format on
            *(DWORD*)0xb73424 = 0;
            *(DWORD*)0xb73428 = 0;
            // clang-format off
            CALL_GTA_CLEAR_MOUSE_DELTA()
            // clang-format on
            UnFuck((void*)0x6194a0, 1);
            *(BYTE*)0x6194a0 = 0xe9;
            g_gameD3DDevice->ShowCursor(FALSE);
            --state->m_nInputEnableWaitFrames;
        }
        else if (state->m_nInputEnableWaitFrames > 0)
            --state->m_nInputEnableWaitFrames;
    }
}

#undef CALL_GTA_CLEAR_MOUSE_DELTA
#undef CALL_GTA_UPDATE_MOUSE

// 0x000a0890
void CGame::InitGame()
{
    g_gameTextBuffer = (char*)calloc(1, 513);
    KeyStuff::Initialize();
    AimStuff::Initialize();
    PlayerColors::Initialize();
    if (!GameInitializeVersionPatches())
    {
        MessageBoxA(0, "I can't determine your GTA version.\r\nSA-MP only supports GTA:SA v1.0 USA/EU", "Version Error", MB_ICONWARNING);
        ExitProcess(1);
    }
}

// GameFrameNodeNameHook moved to hooks.cpp (R5 0x100a5eb0, string R5 0x100ecb48)

// 0x000a5f30
DWORD __cdecl GameDataReadHook(void* arg0, DWORD byteCount, void* arg2)
{
    DWORD result = 0;
    if (g_gameCustomStreamRead)
    {
        g_gameStreamBuffer = calloc(1, byteCount);
        GameReadStream(arg0, g_gameStreamBuffer, byteCount);
        GameParseStreamData(g_gameStreamBuffer, byteCount, arg2);
        if (g_gameStreamBuffer)
        {
            free(g_gameStreamBuffer);
            g_gameStreamBuffer = 0;
        }
        return (DWORD)arg0;
    }
    // clang-format off
    _asm push arg2
    _asm push byteCount
    _asm push arg0
    _asm mov eax, 0x6f9fd0
    _asm call eax
    _asm mov result, eax
    _asm pop eax
    _asm pop eax
    _asm pop eax
    // clang-format on
    return result;
}

// 0x000b1e40
DWORD GameReadStream(void* stream, void* buffer, DWORD byteCount)
{
    DWORD address;
    DWORD count = 0;
    address = g_gameVersion == 1 ? 0x7ec9d0 : 0x7eca10;
    // clang-format off
    __asm {
        push byteCount
        push buffer
        push stream
        mov eax,address
        call eax
        mov count,eax
        pop eax
        pop eax
        pop eax
    }
    // clang-format on
    return count;
}

// 0x000a08e0
void CGame::StartGame()
{
    GameApplyInGamePatches();
    GameInstallHooks();
    Scripting::Initialize();
    GameInitializeAnimationKeys();
    *(DWORD*)0xc8d4c0 = 8;
    *(BYTE*)0xba6831 = 1;
    *(BYTE*)0xba67a4 = 0;
    *(BYTE*)0xba677b = 0;
}

// 0x000b45a0
DWORD __stdcall GameGetModelData1c(int model)
{
    DWORD info = (DWORD)GameGetModelInfo(model);
    DWORD result = 0;
    // clang-format off
    _asm mov eax, info
    _asm mov edx, [eax+0x1c]
    _asm mov result, edx
    // clang-format on
    return result;
}

// 0x000a0940
void CGame::RequestModel(int model, int loadingStream)
{
    (void)loadingStream;
    Scripting::ProcessCommand(&g_gameRequestModelCommand, model);
}

// 0x000a0960
void CGame::LoadRequestedModels()
{
    Scripting::ProcessCommand(&g_gameLoadModelsCommand);
}

// R5 address to verify
void GameLoadRequestedModelsAndEndThread()
{
    g_pGame->LoadRequestedModels();
    _endthread();
}

// Invalid IDs report TRUE. Preserve the inclusive upper bound and raw result.
// 0x000a0970
BOOL CGame::IsModelAvailable(int model)
{
    if (model <= 20000 && model >= 0)
        return Scripting::ProcessCommand(&g_gameModelAvailableCommand, model);
    return TRUE;
}

// 0x000b3db0
BOOL __stdcall GameHasModelInfo(int model)
{
    return GameGetModelInfo(model) != 0;
}

// 0x000b3dd0
inline BOOL __stdcall GameIsPedModel(int model)
{
    if (model >= 0 && model <= 30000)
    {
        void* info = GameGetModelInfo(model);
        // GTA SA virtual vtable address, not a samp.dll RVA.
        if (info && *(DWORD*)info == 0x85bdc0)
            return TRUE;
    }
    return FALSE;
}

// 0x000b44e0
BOOL __stdcall GameIsObjectModelInfo(void* info)
{
    if (info)
    {
        // GTA SA vtable virtual addresses.
        DWORD table = *(DWORD*)info;
        if (table == 0x85bbf0 || table == 0x85bc30 || table == 0x85bc70 || table == 0x85bcb0 || table == 0x85bcf0)
            return TRUE;
    }
    return FALSE;
}

// 0x000b4570
BOOL __stdcall GameHasModelInfoForObject(int model)
{
    void* info = GameGetModelInfo(model);
    return info && (*(DWORD*)info + 0x14u) != 0;
}

// Vtable slot semantics remain unknown; do not relabel this as model type.
// Both successful lookup checks are native, including the second null guard.
#define IsValidModel(model) ((g_pGame && GameGetModelInfo(model)) ? true : false)

// 0x000b6250
DWORD __cdecl GameQueryModelVirtual2c(int model)
{
    void* vtable;
    void* info;
    DWORD result = 0;
    if (!IsValidModel(model))
        return 0;
    info = GameGetModelInfo(model);
    if (!info)
        return 0;
    vtable = *(void**)info;
    // clang-format off
    __asm {
        mov edx,vtable
        mov ecx,info
        call dword ptr [edx+0x2c]
        mov result,eax
    }
    // clang-format on
    return result;
}


// 0x000b4100
DWORD __cdecl GameReadPedModelTable28(int model)
{
    if (!GameIsPedModel(model))
        return 0;
    return *(DWORD*)(*(BYTE**)GameGetModelInfo(model) + 0x28);
}

// R5 address to verify
DWORD __cdecl GameReadPedModelTable2c(int model)
{
    if (!GameIsPedModel(model))
        return 0;
    return *(DWORD*)(*(BYTE**)GameGetModelInfo(model) + 0x2c);
}

// 0x000b4180
DWORD __cdecl GameReadPedModelTable24(int model)
{
    if (!GameIsPedModel(model))
        return 0;
    return *(DWORD*)(*(BYTE**)GameGetModelInfo(model) + 0x24);
}


// Publish one raw DWORD at a time, preserving alias order and NaN payload bits.
// CColModel* of a model (CBaseModelInfo +0x14); no null check, as in the native.
inline void* __stdcall GameGetModelCollision(int model)
{
    DWORD info = (DWORD)GameGetModelInfo(model);
    DWORD result = 0;
    // clang-format off
    _asm mov eax, info
    _asm mov edx, [eax+0x14]
    _asm mov result, edx
    // clang-format on
    return (void*)result;
}

// 0x000b63b0
float __cdecl GameSetModelCollisionRadius(int model, float radius)
{
    if (!GameGetModelInfo(model))
        return g_objectScaleLowerBound;
    BYTE* collision = (BYTE*)GameGetModelCollision(model);
    if (!collision)
        return g_objectScaleLowerBound;
    *(float*)(collision + 0x24) = radius;
    return radius;
}

// 0x000b6410
BOOL __cdecl GameGetModelCollisionCentre(int model, CVector* centre)
{
    if (!GameGetModelInfo(model))
        return FALSE;
    BYTE* collision = (BYTE*)GameGetModelCollision(model);
    if (!collision)
        return FALSE;
    *(DWORD*)&centre->x = *(DWORD*)(collision + 0x18);
    *(DWORD*)&centre->y = *(DWORD*)(collision + 0x1c);
    *(DWORD*)&centre->z = *(DWORD*)(collision + 0x20);
    return TRUE;
}

// Unreferenced in R5. Model-info flags word at +0x12, but the native asm takes the
// address of the parameter itself (`lea edx, info`), so it reads from the stack;
// kept as-is for behavioural parity.
// 0x000b6470
WORD GameGetModelInfoFlagsWord(void* info)
{
    if (!info)
        return 0;
    DWORD flags = 0;
    // clang-format off
    __asm {
        lea edx,info
        xor eax,eax
        mov ax,[edx + 0x12]
        mov word ptr flags,ax
    }
    // clang-format on
    return (WORD)flags;
}

// Native exposes only AL; no meaning is assigned to individual flag bits.
// 0x000b64a0
BYTE __stdcall GameGetModelFlagsByte(int model)
{
    BYTE* info = (BYTE*)GameGetModelInfo(model);
    BYTE flags = 0;
    if (info)
        flags = info[0x12];
    return flags;
}

// Native exposes AX; this reads the full overlapping two-byte field.
// 0x000b64c0
WORD __stdcall GameGetModelFlagsWord(int model)
{
    BYTE* info = (BYTE*)GameGetModelInfo(model);
    WORD flags = 0;
    if (info)
        flags = *(WORD*)(info + 0x12);
    return flags;
}

// These helpers receive an existing backend model-info pointer, not a model ID.
// 0x000b4550
void __stdcall GameSetModelDrawDistance(void* info, float distance)
{
    *(float*)((BYTE*)info + 0x18) = distance;
}

// R5 address to verify
float __stdcall GameGetModelDrawDistance(const void* info)
{
    return *(const float*)((const BYTE*)info + 0x18);
}

// Native writes +1C before invoking the backend virtual slot. Its meaning
// remains unresolved; preserve the unchecked model lookup and callee-pop call.
// 0x000b4600
void __stdcall GameSetModelRenderObjectCall3c(int model, void* object)
{
    BYTE* info = (BYTE*)GameGetModelInfo(model);
    // clang-format off
    __asm {
        mov ecx,info
        mov edx,object
        mov dword ptr [ecx+0x1c],edx
        push object
        mov edx,dword ptr [ecx]
        call dword ptr [edx+0x3c]
    }
    // clang-format on
}

// GTA SA virtual address: 0x004C4BC0; ECX=model info, initPairedModel=0.
// 0x000b4630
void __stdcall GameSetModelCollision(int model, void* collision)
{
    void* info = GameGetModelInfo(model);
    // clang-format off
    __asm {
        mov ecx,info
        push 0
        push collision
        mov edx,0x4c4bc0
        call edx
    }
    // clang-format on
}

// Native zero-extends the WORD, including FFFF -> 65535; lookup failure -> -1.
// 0x000b4680
DWORD __stdcall GameGetModelTxdIndex(int model)
{
    DWORD result = 0xffffffffu;
    const BYTE* info = (const BYTE*)GameGetModelInfo(model);
    if (info)
    {
        // Match the backend WORD read and keep the sentinel for a missing model.
        // clang-format off
        _asm mov edx, info
        _asm xor eax, eax
        _asm mov ax, [edx+0xa]
        _asm mov result, eax
        // clang-format on
    }
    return result;
}

// No null check is present in either of the following native entries.
// 0x000b46d0

// 0x000b4700
WORD __stdcall GameGetModelReferenceCount(int model)
{
    const void* info = GameGetModelInfo(model);
    DWORD result = 0;
    // Native reads the backend WORD without a null guard and returns raw AX.
    // clang-format off
    __asm {
        mov edx,info
        mov bx,word ptr [edx+8]
        mov word ptr result,bx
    }
    // clang-format on
    return (WORD)result;
}

// Native preserves the first model-info pointer across the second lookup made
// by the TXD-index helper. Backend call is ECX, no added failure cleanup.
// 0x000b2040
BOOL GameCleanupModelAndTxd(int model)
{
    void* info = GameGetModelInfo(model);
    if (!info)
        return FALSE;
    int index = (int)GameGetModelTxdIndex(model);
    // clang-format off
    __asm {
        mov ecx,info
        mov edx,0x4c4d50
        call edx
    }
    // clang-format on
    if (GameTxdGetReferenceCount(index) == 0)
    {
        GameTxdRemove(index);
        GameTxdRemoveSlot(index);
    }
    return TRUE;
}

// Clear the observed collision slot only; no destructor or release is native.
// R5 address to verify
void GameClearModelCollision(int model)
{
    BYTE* info = (BYTE*)GameGetModelInfo(model);
    if (info)
        *(void**)(info + 0x14) = 0;
}

// 0x000a0b40
void CGame::SetWorldWeather(int weather)
{
    // GTA SA virtual addresses: 0x00c81318, 0x00c8131c, 0x00c81320.
    if (m_bClockEnabled)
        *(DWORD*)0xc81318 = weather;
    else
    {
        *(DWORD*)0xc81318 = weather;
        *(DWORD*)0xc8131c = weather;
        *(DWORD*)0xc81320 = weather;
    }
}

// 0x000a0ab0
void CGame::SetWorldTime(int hour, int minute)
{
    // GTA SA virtual addresses: minute 0x00b70152, hour 0x00b70153.
    *(BYTE*)0xb70152 = (BYTE)minute;
    *(BYTE*)0xb70153 = (BYTE)hour;
    Scripting::ProcessCommand(&g_gameSetWorldTime, hour, minute);
}

// 0x000a0be0
void CGame::SetMaxStats()
{
    // clang-format off
    __asm
    {
        mov eax, 0x4399d0
        call eax
        mov eax, 0x439940
        call eax
    }
    // clang-format on
    UnFuck((void*)0x55a070, 1);
    *(BYTE*)0x55a070 = 0xc3;
}

// 0x000a0b00
void CGame::LetTimeGo(char enabled)
{
    UnFuck((void*)0x52cf10, 1);
    if (enabled)
    {
        *(BYTE*)0x52cf10 = 0x56;
        m_bClockEnabled = TRUE;
    }
    else
    {
        *(BYTE*)0x52cf10 = 0xc3;
        m_bClockEnabled = FALSE;
    }
}

// GTA SA virtual address: 0x00745C70; no additional validation is native.
// 0x000b61d0
void GameSetVideoMode(DWORD mode)
{
    // clang-format off
    __asm {
        mov eax,0x745c70
        push mode
        call eax
        pop edx
    }
    // clang-format on
}

// 0x000a0010
void CGame::UpdateKeyCycle()
{
    DWORD now = RakNet::GetTime();
    if (!g_frameKeyCycleTick)
    {
        g_frameKeyCycleTick = now;
        return;
    }
    if ((LONG)(now - g_frameKeyCycleTick) > 30)
    {
        ++g_frameKeyCycle;
        if (g_frameKeyCycle == 5)
            g_frameKeyCycle = 0;
        g_frameKeyCycleTick = now;
    }
    *(BYTE*)0xb7356e = g_frameKeyCycle;
}

// 0x000a0090
void CGame::Sleep(int elapsed, int limit)
{
    if (elapsed && limit)
    {
        int period = 1000 / limit;
        if (elapsed < period)
            ::Sleep((DWORD)period - (DWORD)elapsed - 1u);
    }
}

// 0x000a1c10
// R5 address to verify
inline void CGame::SetTimeScale(float scale)
{
    *(float*)0xb7cb5c = scale;
    *(float*)0xb7cb58 = scale;
    g_gamePatchValue1546f0 = scale * 3.0f;
}

void CGame::ProcessFrameLimiter()
{
    DWORD now = RakNet::GetTime();
    if (!g_frameSampleTick)
    {
        *(DWORD*)0xb7cb5c = 0x3f800000;
        *(DWORD*)0xb7cb58 = 0x3f800000;
        g_gamePatchValue1546f0 = 3.0f;
        g_frameSampleTick = RakNet::GetTime();
        g_frameSleepTick = g_frameSampleTick;
        return;
    }
    UpdateKeyCycle();
    ++g_frameSampleCount;
    if ((LONG)(now - g_frameSampleTick) > 250)
    {
        LONG frames = (LONG)(g_frameSampleCount * 4u - 4u);
        SetTimeScale(g_frameScale = frames > 16 ? 50.0f / frames : 3.0f);
        g_frameSampleTick = RakNet::GetTime();
        g_frameSampleCount = 0;
    }
    CPed* ped = GetPlayerPed();
    DWORD elapsed;
    if (ped && GetPlayerPed()->HasInWaterTask())
    {
        if (*(BYTE*)0xba6794 && (DWORD)m_nFrameLimiter <= 45)
        {
            Sleep((int)(now - g_frameSleepTick), m_nFrameLimiter);
        }
        else
        {
            elapsed = now - g_frameSleepTick;
            if (elapsed && (LONG)elapsed < 22)
                ::Sleep(21u - elapsed);
        }
    }
    else
    {
        if (*(BYTE*)0xba6794)
        {
            elapsed = now - g_frameSleepTick;
            int limit = m_nFrameLimiter;
            if (elapsed && limit)
            {
                int period = 1000 / limit;
                if ((LONG)elapsed < period)
                {
                    ::Sleep((DWORD)period - elapsed - 1u);
                    g_frameSleepTick = RakNet::GetTime();
                    return;
                }
            }
        }
        else
        {
            elapsed = now - g_frameSleepTick;
            if (elapsed && (LONG)elapsed < 11)
                ::Sleep(10u - elapsed);
        }
    }
    g_frameSleepTick = RakNet::GetTime();
}

// 0x000a1db0
void CGame::EnableHUD(BOOL enabled)
{
    if (enabled)
    {
        *(BYTE*)0xba6769 = 1;
        *(BYTE*)0xbaa3fb = 0;
    }
    else
    {
        *(BYTE*)0xba6769 = 0;
        *(BYTE*)0xbaa3fb = 1;
    }
}

// 0x000a12d0
#define IsModelValidAndLoaded(model) ((model) > 20000 || (model) < 0 ? TRUE : Scripting::ProcessCommand(&g_gameModelAvailableCommand, (model)))

DWORD CGame::CreateWeaponPickup(int model, int ammo, float x, float y, float z)
{
    if (!IsModelValidAndLoaded(model))
    {
        Scripting::ProcessCommand(&g_gameRequestModelCommand, model);
        Scripting::ProcessCommand(&g_gameLoadModelsCommand);
        while (!IsModelValidAndLoaded(model))
            ::Sleep(5);
    }
    DWORD pickup;
    Scripting::ProcessCommand(&g_gameCreateWeaponPickupCommand, model, 4, ammo, (double)x, (double)y, (double)z, &pickup);
    return pickup;
}

// 0x000b41f0
int __cdecl GameCameraSphereQuery(const void* sphere)
{
    void* camera;
    DWORD address;
    int result = 0;
    camera = *(void**)0xc1703c;
    if (!camera)
        return result;
    address = g_gameVersion == 1 ? 0x7ee2d0 : 0x7ee310;
    // clang-format off
    __asm {
        push sphere
        push camera
        mov edx,address
        call edx
        pop edx
        pop edx
        mov result,eax
    }
    // clang-format on
    return result;
}

// 0x000b65d0
BYTE __stdcall GameTestEntityLineSphere(const CVector* origin, const CVector* end, void* backend, const CVector* centre, float scale, BYTE cameraCheck)
{
    if (!backend || !*(void**)((BYTE*)backend + 0x14))
        return false;
    struct Sphere
    {
        CVector centre;
        float radius;
    };
    struct ColSphere // CColSphere: sphere plus surface/piece bytes
    {
        CVector centre;
        float radius;
        DWORD surface;
    };
    float line[8];
    ColSphere sphere;
    float* linePtr = line;
    memset(line, 0, sizeof(line));
    BYTE* collision = (BYTE*)GameGetModelCollision(*(WORD*)((BYTE*)backend + 0x22));
    if (!collision)
        return false;
    if (cameraCheck)
    {
        Sphere cameraSphere;
        cameraSphere.centre.x = centre->x;
        cameraSphere.centre.y = centre->y;
        cameraSphere.centre.z = centre->z;
        cameraSphere.radius = *(float*)(collision + 0x24);
        if (!GameCameraSphereQuery(&cameraSphere))
            return false;
    }
    sphere.centre.x = 0;
    sphere.centre.y = 0;
    sphere.centre.z = 0;
    line[0] = origin->x - centre->x;
    ColSphere* spherePtr = &sphere;
    line[1] = origin->y - centre->y;
    line[2] = origin->z - centre->z;
    line[4] = end->x - centre->x;
    line[5] = end->y - centre->y;
    line[6] = end->z - centre->z;
    float radius = *(float*)(collision + 0x24);
    if (radius < 0.5f)
        radius = 0.5f;
    if (radius < 1.0f)
        radius *= 1.5f;
    sphere.radius = radius * scale;
    // clang-format off
    _asm push spherePtr
    _asm push linePtr
    _asm mov edx, 0x417470
    _asm call edx
    _asm pop edx
    _asm pop edx
    _asm mov g_gameLineSphereResult, al
    // clang-format on
    return g_gameLineSphereResult;
}

// 0x000a0330
CObject* CGame::NewObject(int model, float x, float y, float z, CVector rotation, float drawDistance, BYTE firstHour, BYTE lastHour)
{
    return new CObject(model, x, y, z, rotation, drawDistance, 0, firstHour, lastHour);
}

// 0x000a0c90
void CGame::ReleaseAnimation(const char* name)
{
    if (Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, name))
        Scripting::ProcessCommand(&g_gameReleaseAnimationCommand, name);
}

// 0x000a0cc0
void CGame::EnableRadar(BOOL enabled)
{
    // GTA SA virtual address: radar-disable byte.
    *(BYTE*)0xbaa3fb = enabled == 0;
}

// 0x000a0f00
void CGame::UpdateFarClippingPlane()
{
    EntityBackendPrefix* ped = (EntityBackendPrefix*)GameFindLocalPed();
    if (ped)
    {
        DWORD interior;
        Scripting::ProcessCommand(&g_gameCurrentInteriorCommand, &interior);
        if ((BYTE)interior == 0)
        {
            g_gameFarClipDistance = 1250.0f - ped->matrix->position.z * 2.0f;
            if (g_gameFarClipDistance < 700.0f)
                g_gameFarClipDistance = 700.0f;
        }
        else
            g_gameFarClipDistance = 400.0f;
    }
    else
        g_gameFarClipDistance = 1250.0f;
}

// 0x000a0fa0
const char* CGame::GetWeaponName(int weapon)
{
    switch (weapon)
    {
        case 1:
            return "Brass Knuckles";
        case 2:
            return "Golf Club";
        case 3:
            return "Nite Stick";
        case 4:
            return "Knife";
        case 5:
            return "Baseball Bat";
        case 6:
            return "Shovel";
        case 7:
            return "Pool Cue";
        case 8:
            return "Katana";
        case 9:
            return "Chainsaw";
        case 10:
        case 11:
            return "Dildo";
        case 12:
        case 13:
            return "Vibrator";
        case 14:
            return "Flowers";
        case 15:
            return "Cane";
        case 16:
            return "Grenade";
        case 17:
            return "Teargas";
        case 18:
            return "Molotov";
        case 19:
        case 20:
        case 21:
        case 44:
        case 45:
        case 47:
        case 48:
        case 50:
        case 51:
        case 52:
            return "";
        case 22:
            return "Colt 45";
        case 23:
            return "Silenced Pistol";
        case 24:
            return "Desert Eagle";
        case 25:
            return "Shotgun";
        case 26:
            return "Sawn-off Shotgun";
        case 27:
            return "Combat Shotgun";
        case 28:
            return "UZI";
        case 29:
            return "MP5";
        case 30:
            return "AK47";
        case 31:
            return "M4";
        case 32:
            return "TEC9";
        case 33:
            return "Rifle";
        case 34:
            return "Sniper Rifle";
        case 35:
            return "Rocket Launcher";
        case 36:
            return "Heat Seaker";
        case 37:
            return "Flamethrower";
        case 38:
            return "Minigun";
        case 39:
            return "Satchel Explosives";
        case 40:
            return "Bomb";
        case 41:
            return "Spray Can";
        case 42:
            return "Fire Extinguisher";
        case 43:
            return "Camera";
        case 46:
            return "Parachute";
        case 49:
            return "Vehicle";
        case 53:
            return "Drowned";
        case 54:
            return "Splat";
        default:
            return "";
    }
}

// 0x000a18a0
void CGame::LoadAnimationsAndModels()
{
    if (!Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, "PARACHUTE"))
        Scripting::ProcessCommand(&g_gameRequestAnimationCommand, "PARACHUTE");
    if (!Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, "BAR"))
        Scripting::ProcessCommand(&g_gameRequestAnimationCommand, "BAR");
    if (!Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, "GANGS"))
        Scripting::ProcessCommand(&g_gameRequestAnimationCommand, "GANGS");
    if (!Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, "PAULNMAC"))
        Scripting::ProcessCommand(&g_gameRequestAnimationCommand, "PAULNMAC");
    if (!Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, "VENDING"))
        Scripting::ProcessCommand(&g_gameRequestAnimationCommand, "VENDING");
    if (!Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, "FIGHT_B"))
        Scripting::ProcessCommand(&g_gameRequestAnimationCommand, "FIGHT_B");
    if (!Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, "FIGHT_C"))
        Scripting::ProcessCommand(&g_gameRequestAnimationCommand, "FIGHT_C");
    if (!Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, "FIGHT_D"))
        Scripting::ProcessCommand(&g_gameRequestAnimationCommand, "FIGHT_D");
    if (!Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, "FIGHT_E"))
        Scripting::ProcessCommand(&g_gameRequestAnimationCommand, "FIGHT_E");
    if (!Scripting::ProcessCommand(&g_gameModelAvailableCommand, 3131))
        Scripting::ProcessCommand(&g_gameRequestModelCommand, 3131);
    if (!Scripting::ProcessCommand(&g_gameModelAvailableCommand, 1485))
        Scripting::ProcessCommand(&g_gameRequestModelCommand, 1485);
    if (!Scripting::ProcessCommand(&g_gameModelAvailableCommand, 1486))
        Scripting::ProcessCommand(&g_gameRequestModelCommand, 1486);
    if (!Scripting::ProcessCommand(&g_gameModelAvailableCommand, 1543))
        Scripting::ProcessCommand(&g_gameRequestModelCommand, 1543);
    if (!Scripting::ProcessCommand(&g_gameModelAvailableCommand, 1546))
        Scripting::ProcessCommand(&g_gameRequestModelCommand, 1546);
    if (!Scripting::ProcessCommand(&g_gameModelAvailableCommand, 343))
        Scripting::ProcessCommand(&g_gameRequestModelCommand, 343);
    if (!Scripting::ProcessCommand(&g_gameModelAvailableCommand, 342))
        Scripting::ProcessCommand(&g_gameRequestModelCommand, 342);
    if (!Scripting::ProcessCommand(&g_gameModelAvailableCommand, 344))
        Scripting::ProcessCommand(&g_gameRequestModelCommand, 344);
    if (!Scripting::ProcessCommand(&g_gameModelAvailableCommand, 330))
        Scripting::ProcessCommand(&g_gameRequestModelCommand, 330);
}


// GTA's mouse routines are also called directly from the cursor handlers.
// clang-format off
// clang-format on

// 0x000a13b0
void CGame::Restart()
{
    // GTA SA virtual addresses: restart flags and three no-argument backend calls.
    *(BYTE*)0xba67a5 = 1;
    *(BYTE*)0xba67a6 = 1;
    // clang-format off
    __asm
    {
        mov edx, 0x53c550
        call edx
        mov edx, 0x561aa0
        call edx
        mov edx, 0x53c680
        call edx
    }
    // clang-format on
    *(BYTE*)0xba6831 = 1;
}

// 0x000a1430
void CGame::SetNumberOfIntroTextLinesThisFrame(WORD value)
{
    *(WORD*)0xa44b68 = value;
}

// 0x000a1770
int CGame::GetTimer()
{
    return *(int*)0xb7cb84;
}

// 0x000a1bc0
BOOL CGame::UsingGamepad()
{
    return *(BYTE*)0xba6818 != 0;
}

// 0x000a00f0
BYTE CGame::CountUsedPlayerSlots()
{
    BYTE count = 0;
    const BOOL* slot = g_gameUsedPlayerSlots + 2;
    int remaining = 208;
    do
    {
        if (*slot == 1)
            ++count;
        ++slot;
    }
    while (--remaining);
    return count;
}

// R5 address to verify
void CGame::SetEightByteName(const char* name)
{
    if (name && *name && strlen(name) <= 8)
        GameSetEightByteName(name);
}

// R5 address to verify
BOOL CGame::DeleteEntity(CEntity* entity)
{
    if (entity)
    {
        delete entity;
        return TRUE;
    }
    return FALSE;
}

// R5 address to verify
int CGame::GetWeaponModel(int weapon)
{
    return GameGetWeaponModel(weapon);
}

// R5 address to verify
BOOL CGame::IsKeyPressed(int key)
{
    KeyPad* keys = KeyStuff::GetInternalKeys();
    return *((WORD*)keys + key) != 0;
}

// 0x000a0a30
BOOL CGame::LoadModelNow(int model)
{
    DWORD offset = (DWORD)model * 20;
    if (model > 20000 || model < 0)
        return TRUE;
    if (Scripting::ProcessCommand(&g_gameModelAvailableCommand, model))
        return TRUE;
    // GTA SA virtual addresses: request/load are direct cdecl backends here.
    // clang-format off
    __asm
    {
        push 2
        push model
        mov edx, 0x4087e0
        call edx
        pop edx
        pop edx
        push 0
        mov edx, 0x40ea10
        call edx
        pop edx
    }
    // clang-format on
    if (*(BYTE*)(0x8e4cd0 + offset) == 1)
    {
        if (*(BYTE*)(0x8e4cc6 + offset) & 2)
        {
            // clang-format off
            __asm
            {
                push model
                mov edx, 0x409c10
                call edx
                pop edx
                push model
                mov edx, 0x409c70
                call edx
                pop edx
            }
            // clang-format on
        }
        return TRUE;
    }
    return FALSE;
}

// R5 address to verify
DWORD CGame::GetWeather()
{
    // GTA SA virtual address: raw weather DWORD.
    return *(DWORD*)0xc81318;
}

// R5 address to verify
BYTE CGame::GetShowHudPreference()
{
    return *(BYTE*)0xba6769;
}

// 0x000a0b80
void CGame::SetUnusedPreference(DWORD value)
{
    (void)value;
}

// R5 address to verify
BOOL CGame::IsVSyncEnabled()
{
    // GTA SA virtual address: frontend flag, normalized to BOOL.
    return *(BYTE*)0xba6794 != 0;
}

// R5 address to verify
void CGame::EnableVSync()
{
    // GTA SA virtual address: native writes exactly one byte.
    *(BYTE*)0xba6794 = 1;
}

// 0x000a1750
void CGame::SetTimer(DWORD value)
{
    if (m_bClockEnabled)
        return;
    // GTA SA virtual address: native timer word, upper two bits stripped.
    *(DWORD*)0xb7cb84 = value & 0x3fffffff;
    g_gameTimerOverridden = 1;
}

// R5 address to verify
DWORD CGame::GetRenderedBuildingCount()
{
    return *(DWORD*)0xb71804;
}

// Eight bytes are read by the native getter; the wrapper also permits8 chars
// plus the terminating NUL. Longer native-helper overflow adjacency is unproven.

// R5 address to verify
void GameSetEightByteName(const char* name)
{
    memset(g_gameEightByteName, 0, 8);
    // Native forward copy also retains the clear-before-read alias behavior.
    size_t offset = (size_t)g_gameEightByteName - (size_t)name;
    char character;
    do
    {
        character = *name;
        *(char*)((size_t)name + offset) = character;
        ++name;
    }
    while (character);
}

// R5 address to verify
bool GameCopyEightByteName(void* output)
{
    volatile DWORD* out = (volatile DWORD*)output;
    const volatile DWORD* source = (const volatile DWORD*)g_gameEightByteName;
    memset(output, 0, 8);
    out[0] = source[0];
    out[1] = source[1];
    return true;
}

// 0x000a1790
void CGame::ApplyPreviewAnimation(DWORD first, DWORD second, BOOL useVehicle, int model, DWORD color)
{
    CVehicle* vehicle = 0;
    memset(g_gamePreviewPed, 0, sizeof(g_gamePreviewPed));
    // GTA SA virtual address: native permanent39-byte NOP patch, no restoration.
    UnFuck((void*)0x4e7529, 39);
    memset((void*)0x4e7529, 0x90, 39);
    BYTE* local = (BYTE*)GameFindLocalPed();
    if (useVehicle && model >= 400 && model < 612)
    {
        vehicle = new CVehicle(model, 0, 0, 0, 0, 0, 0);
        // Native does not handle a failed allocation before this call.
        vehicle->SetColor((int)color, -1);
        vehicle->Remove();
        // Native aliases within the same preview-ped storage, not new globals.
        // samp.dll RVAs: vehicle pointer0018f124, flags0018f004.
        g_gamePreviewPed[0x58c / 4] = (DWORD)vehicle->m_pGameVehicle;
        g_gamePreviewPed[0x46c / 4] |= 0x100;
    }
    if (local)
    {
        BYTE* intelligence = *(BYTE**)(local + 0x480);
        // clang-format off
        // GTA SA virtual address: thiscall backend(receiver,A4,first,second).
        __asm {
            mov ecx,intelligence
            mov eax,[ecx]
            lea ecx,[eax + 0x21c]
            push second
            push first
            push 0a4h
            mov edx,4e71e0h
            call edx
        }
        // clang-format on
    }
    if (vehicle)
        delete vehicle;
}

// R5 address to verify
void GameFreeModelInfo(int model)
{
    void* info = g_gameModelInfoTable[model];
    if (info)
    {
        free(info);
        g_gameModelInfoTable[model] = 0;
    }
}

// 0x000a0ee0
BYTE CGame::GetCurrentInterior()
{
    DWORD interior;
    Scripting::ProcessCommand(&g_gameCurrentInteriorCommand, &interior);
    return (BYTE)interior;
}

// 0x000a7a00
BOOL GameInitializeCustomModelInfo()
{
    // Native clears65535 DWORDs starting at1A0448, ending before enable1E0444.
    memset(&g_gameCustomModelStorage, 0, sizeof(g_gameCustomModelStorage));
    // GTA SA virtual address: original model-info array0x00a9b0c8, exactly20000 entries.
    memcpy(g_gameModelInfoTable, (const void*)0xa9b0c8, 20000 * 4);
    GamePatchModelInfoReferences();
    GameInstallModelInfoHook();
    return TRUE;
}

// 0x000a7d90
void GameRegisterCustomCollisionPlugin()
{
    GameRwRegisterClumpPlugin(0x253f2ff);
    GameRwRegisterClumpPluginStream(0x253f2ff, (DWORD)GameReadCustomCollision);
}
