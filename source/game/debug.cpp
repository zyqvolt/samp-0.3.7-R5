#include "game/debug.h"
#include <NetworkTypes.h>

#include "game/game.h"
#include "game/hooks.h"
#include "game/keystuff.h"
#include "game/playerped.h"
#include "game/quaternion.h"
#include "game/util.h"
#include "game/vehicle.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "main.h"

#include <stdio.h>
#include <string.h>
// R5 0x100ec410 (pooled float literal 3000.0f)
#pragma comment(linker, "/alternatename:?g_hookCollisionBoundHigh@@3MB=__real@453b8000")
// 0x0009cd50
void GameMarkStartupStage()
{
    g_clientStartupMarker = 1;
}

// R5 address to verify
// 0x001138ec
// 0x001138e8
DWORD g_debugHeightmapTileEnd = 900;
// 0x001138ec
DWORD g_debugSelectedVehicleModel = 400;

// R5 0x1014feb0..0x1014ffa0
KeyPad* g_debugVehicleKeys = 0;
CCamera* g_debugVehicleCamera = 0;
float g_debugHeightmapStartX = 0.0f;
static BYTE g_debugPad1[0x8c] = {0};
float g_debugHeightmapStartY = 0.0f;
DWORD g_gameDebugStage = 0;
DWORD g_debugSelectionFlagA = 0;
DWORD g_debugSelectionFlagB = 0;
static BYTE g_debugPad2[0x24] = {0};
DWORD g_debugHeightmapStage = 0;
DWORD g_debugHeightmapFinished = 0;
DWORD g_debugHeightmapTilePrepared = 0;
DWORD g_debugHeightmapWaitFrames = 0;
DWORD g_debugHeightmapFlagCopy = 0;
FILE* g_debugHeightmapFile = 0;
DWORD g_debugVehicleSelectionActive = 0;
CVehicle* g_debugSelectedVehicle = 0;
// R5 address to verify
// R5 address to verify
// R5 address to verify
// 0x0014ff9c
// 0x0014ff54
// 0x0014ff58
// 0x000ec438
// 0x000ea170
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// 0x000ec414
// 0x000eb798
// R5 address to verify
// R5 address to verify
// R5 address to verify
// 0x000ec3e0
// 0x000ec42c

// 0x000ed484
// 0x000ed4bc
// 0x000ed490
// 0x000ed49c

// 0x000b40a0
DWORD GameGetTaskType(void* task)
{
    DWORD result = 0;
    if (task)
    {
        DWORD table = *(DWORD*)task;
        if (table >= 0x800000 && table <= 0x900000)
        {
            // clang-format off
            __asm {
                pushad
                mov edx,task
                mov ebx,[edx]
                mov edx,[ebx+0x10]
                mov ecx,task
                call edx
                mov result,eax
                popad
            }
            // clang-format on
            return result;
        }
    }
    return 0;
}

// 0x000b4050
void* GameGetTaskChild(void* task)
{
    void* result = 0;
    if (task)
    {
        DWORD table = *(DWORD*)task;
        if (table >= 0x800000 && table <= 0x900000)
        {
            // clang-format off
            // GTA SA virtual interface: preserve caller registers across the call.
            __asm {
                pushad
                mov edx,task
                mov ebx,[edx]
                mov edx,[ebx+8]
                mov ecx,task
                call edx
                mov result,eax
                popad
            }
            // clang-format on
            return result;
        }
    }
    return 0;
}

// 0x0009e0a0
void GameSetDebugState(DWORD first, DWORD second, DWORD stage)
{
    g_gameDebugStage = stage;
    g_debugSelectionFlagA = first;
    g_debugSelectionFlagB = second;
}

// R5 address to verify
void GameClearDebugState()
{
    g_gameDebugStage = 0;
}

// 0x0009e0d0
void GameRebuildDebugVehicle()
{
    if (g_debugSelectedVehicle)
        delete g_debugSelectedVehicle;
    g_debugSelectedVehicle = g_pGame->CreateVehicle(g_debugSelectedVehicleModel, 5, 5, 500, 0, FALSE);
}

// R5 address to verify
void __stdcall GameSetNativeDebugFlag18DC20(BYTE value)
{
    g_nativeDebugFlag18DC20 = value;
}

// Ignores GTA result and returns raw collision-position Z, even on failure.
// 0x0009de40
float GameDebugGroundHeight(const CVector* position)
{
    const volatile DWORD* source = (const volatile DWORD*)position;
    DWORD x = source[0];
    DWORD y = source[1];
    CVector end;
    *(DWORD*)&end.x = x;
    *(DWORD*)&end.y = y;
    end.z = -100.0f;
    BYTE collision[52];
    GameProcessLineOfSightRaw(position, &end, collision, (void**)&position, 1, 0, 0, 1, 1, 1, 0, 0);
    return *(float*)(collision + 8);
}

// R5 address to verify
void GameDebugSelectHeightmapBlock(int index)
{
    int row = 0;
    if (index > 29)
        row = index / 30;
    int column = (int)((DWORD)index - (DWORD)row * 30);
    int rawX = (int)((DWORD)column * 200), rawY = (int)((DWORD)row * 200);
    g_debugHeightmapStartX = (float)rawX - 3000.0f;
    double displayY = 3000.0f - (float)rawY;
    g_debugHeightmapStartY = (float)displayY;
    g_pChat->AddDebugMessage("HM Setup Block: %d Row/Col: %d,%d XY: %.2f,%.2f", index, row, column, (double)g_debugHeightmapStartX, displayY);
}

// R5 address to verify
void GameDebugOpenHeightmap()
{
    g_debugHeightmapFile = fopen("c:\\blocks\\SA2_bos.hmap", "wb");
    g_debugHeightmapFlagCopy = g_debugSelectionFlagA;
    g_debugHeightmapStage = 1;
}

// 0x0009de90
void GameDebugWriteHeightmap()
{
    float firstX;
    memcpy(&firstX, &g_debugHeightmapStartX, 4);
    if (!g_debugHeightmapFile)
        return;
    CVector start;
    memcpy(&start.y, &g_debugHeightmapStartY, 4);
    start.z = 530.0f;
    for (int row = 0; row < 200; ++row)
    {
        start.x = firstX;
        for (int column = 0; column < 200; ++column)
        {
            CVector end;
            end.x = start.x;
            memcpy(&end.y, &start.y, 4);
            end.z = -100.0f;
            BYTE collision[52];
            void* entity;
            GameProcessLineOfSightRaw(&start, &end, collision, &entity, 1, 0, 0, 1, 1, 1, 0, 0);
            DWORD height;
            memcpy(&height, collision + 8, 4);
            fwrite(&height, 1, 4, g_debugHeightmapFile);
            start.x += 1.0f;
        }
        start.y -= 1.0f;
    }
}

// R5 address to verify
void GameDebugMoveToHeightmapBlock()
{
    GameDebugSelectHeightmapBlock((int)g_debugHeightmapFlagCopy);
    CPed* ped = g_pGame->GetPlayerPed();
    ped->Teleport(g_debugHeightmapStartX + 100.0f, g_debugHeightmapStartY - 100.0f, 540.0f);
}

// R5 address to verify
void GameDebugProcessHeightmap()
{
    if (!g_debugHeightmapStage)
    {
        GameDebugOpenHeightmap();
        return;
    }
    if (g_debugHeightmapFinished)
    {
        // Native leaves stage, completion flag and the closed FILE pointer intact.
        g_pChat->AddDebugMessage("Finished HM");
        fclose(g_debugHeightmapFile);
        CPed* ped = g_pGame->GetPlayerPed();
        ped->SetCollisionProcessed(TRUE);
        ped->SetCollisionFlag(TRUE);
        return;
    }
    CPed* ped = g_pGame->GetPlayerPed();
    ped->SetCollisionProcessed(FALSE);
    ped->SetCollisionFlag(FALSE);
    if (!g_debugHeightmapTilePrepared)
    {
        GameDebugMoveToHeightmapBlock();
        g_debugHeightmapTilePrepared = 1;
        g_debugHeightmapWaitFrames = 110;
        return;
    }
    if (!g_debugHeightmapWaitFrames)
    {
        GameDebugWriteHeightmap();
        DWORD next = g_debugHeightmapFlagCopy + 1;
        g_debugHeightmapTilePrepared = 0;
        g_debugHeightmapFlagCopy = next;
        if (next == g_debugHeightmapTileEnd)
            g_debugHeightmapFinished = 1;
        return;
    }
    --g_debugHeightmapWaitFrames;
}

// 0x0009e110
void GameDrawDebugEntities()
{
    if (!g_debugVehicleSelectionActive)
    {
        g_debugVehicleKeys = KeyStuff::GetInternalKeys();
        g_debugVehicleCamera = g_pGame->m_pCamera;
        g_debugVehicleCamera->Set(-4.0f, -4.0f, 502.0f, 0.0f, 0.0f, 0.0f);
        g_debugVehicleCamera->PointAt(5.0f, 5.0f, 500.0f, 1);
        g_pGame->GetPlayerPed()->SetControllable(FALSE);
        g_pGame->DisplayGameText("Vehicle Select", 4000, 6);
        GameRebuildDebugVehicle();
        g_debugVehicleSelectionActive = 1;
    }
    g_pGame->EnableHUD(FALSE);
    CVehicle* preview = g_debugSelectedVehicle;
    if (preview && preview->m_pGameEntity)
    {
        CVector turn = {0, 0, 0.03f}, speed = {0, 0, 0};
        preview->SetTurnSpeed(turn);
        g_debugSelectedVehicle->SetSpeed(speed);
        CMatrix matrix;
        g_debugSelectedVehicle->GetMatrix(&matrix);
        matrix.position.x = 5.0f;
        matrix.position.y = 5.0f;
        matrix.position.z = 500.0f;
        g_debugSelectedVehicle->SetMatrix(matrix);
        preview = g_debugSelectedVehicle;
    }
    WORD* keys = (WORD*)g_debugVehicleKeys;
    if (keys[0x1c / 2] && !keys[0x4c / 2])
    {
        --g_debugSelectedVehicleModel;
        if (g_debugSelectedVehicleModel == 538)
            g_debugSelectedVehicleModel = 536;
        else if (g_debugSelectedVehicleModel == 399)
            g_debugSelectedVehicleModel = 611;
        GameRebuildDebugVehicle();
        return;
    }
    if (keys[0x20 / 2] && !keys[0x50 / 2])
    {
        ++g_debugSelectedVehicleModel;
        if (g_debugSelectedVehicleModel == 537)
            g_debugSelectedVehicleModel = 539;
        else if (g_debugSelectedVehicleModel == 612)
            g_debugSelectedVehicleModel = 400;
        GameRebuildDebugVehicle();
        return;
    }
    if (keys[0x1e / 2] && !keys[0x4e / 2])
    {
        if (preview)
            delete preview;
        g_debugSelectedVehicle = 0;
        g_debugVehicleCamera->Restore();
        g_gameDebugStage = 0;
        g_debugSelectionFlagA = 0;
        g_debugSelectionFlagB = 0;
        CPed* ped = g_pGame->GetPlayerPed();
        if (ped)
        {
            CMatrix matrix;
            ped->GetMatrix(&matrix);
            // Native still formats this unused temporary model label.
            char type[9] = {0};
            sprintf(type, "TYPE_%d", g_debugSelectedVehicleModel);
            CVehicle* created = g_pGame->CreateVehicle(g_debugSelectedVehicleModel, matrix.position.x - 5.0f, matrix.position.y - 5.0f, matrix.position.z + 1.0f, 0, FALSE);
            if (created)
                ped->PutIntoVehicle(created->m_nHandle, 0);
        }
        g_debugVehicleCamera->Detach();
        g_debugVehicleCamera->Restore();
        g_pGame->GetPlayerPed()->SetControllable(TRUE);
        g_pGame->EnableHUD(TRUE);
        g_debugVehicleSelectionActive = 0;
    }
}
