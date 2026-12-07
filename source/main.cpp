#include "main.h"

// 0x000c3a40
IDirect3DDevice9* GameGetCurrentD3DDevice()
{
    return *(IDirect3DDevice9**)0xc97c28;
}

#include "gui/textdrawselection.h"

#include "anticheat.h"
#include "cmdprocs.h"
#include "config.h"
#include "d3dhook/ID3DXFontHook.h"
#include "d3dhook/IDirect3DDevice9Hook.h"
#include "game/game.h"
#include "game/hooks.h"
#include "game/model_preview.h"
#include "gui/chatwindow.h"
#include "gui/cmdwindow.h"
#include "gui/gui.h"
#include "game/custommodels.h"
#include "archive/ArchiveFS.h"
#include "filehooks.h"
#include "net/vehiclepool.h"

#include <RakClientInterface.h>

#include <mmsystem.h>
#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <static_assert.h>

// Client runtime globals, initialization and frame coordination.
// 0x00117470
BYTE g_hookHudAspectFix = 1;
// 0x00117474
BYTE g_mainUnusedFlag[4] = {0xff, 0x00, 0xff, 0x00};
// 0x00117478
DWORD g_clientIntegrityFrameMarker = 69;

// Forward declarations for pointer globals moved to main.cpp (R5 0x1026dfe0..0x1026ec50)
class CArchiveFS;
class CCustomModels;
class CFonts;
class CPlayerTags;
class CScoreboard;
class CDialog;
class CRenderPanel;
class CDownloadWindow;
class CLabel;
class CObjectSelection;
class CTextDrawSelection;
class CNetStats;
class CSrvNetStats;
class CHelpDialog;
class CChatBubble;
class CAudioStream;
class CSpawnScreen;
class CObjectMaterialText;
class CDXUTDialogResourceManager;
class CDXUTDialog;

// R5 0x1026dfe0 .. 0x1026ec50 (.bss in exact R5 declaration order via explicit zero-init)
IDirect3DDevice9* g_clientSavedGameDevice = 0;       // 0x1026dfe0
ClientSettings g_clientSettings = {0};               // 0x1026dfe8
char g_customProxy[261] = {0};                       // 0x1026e500
char g_clientConfigFilename[520] = {0};              // 0x1026e608
char g_clientChatFilename[264] = {0};                // 0x1026e810
char g_clientDataDirectory[261] = {0};               // 0x1026e918
char g_clientCacheDirectory[261] = {0};              // 0x1026ea20
int g_gameVersion = 0;                               // 0x1026eb28
static DWORD g_mainUnused1026eb2c = 0;               // 0x1026eb2c
DWORD g_clientQuitRequested = 0;                     // 0x1026eb30
DWORD g_clientQuitStarted = 0;                       // 0x1026eb34
HMODULE g_clientModule = 0;                          // 0x1026eb38
DWORD g_gameLoopAddress = 0;                         // 0x1026eb3c
IDirect3DDevice9* g_gameD3DDevice = 0;               // 0x1026eb40
CArchiveFS* g_pArchive = 0;                          // 0x1026eb44
CPlayerTags* g_devicePlayerTags = 0;                 // 0x1026eb48
CScoreboard* g_deviceScoreboard = 0;                 // 0x1026eb4c
CDialog* g_renderDialog = 0;                         // 0x1026eb50
CRenderPanel* g_renderPanel = 0;                     // 0x1026eb54
CDownloadWindow* g_renderDownloadWindow = 0;         // 0x1026eb58
CLabel* g_deviceLabel = 0;                           // 0x1026eb5c
BYTE* g_deviceObjectEdit = 0;                        // 0x1026eb60
CObjectSelection* g_renderObjectSelection = 0;       // 0x1026eb64
CTextDrawSelection* g_renderTextDrawSelection = 0;   // 0x1026eb68
CNetStats* g_renderNetStats = 0;                     // 0x1026eb6c
CSrvNetStats* g_renderServerNetStats = 0;            // 0x1026eb70
CHelpDialog* g_renderHelp = 0;                       // 0x1026eb74
CChatBubble* g_renderChatBubble = 0;                 // 0x1026eb78
CConfig* g_pConfig = 0;                              // 0x1026eb7c
CChat* g_pChat = 0;                                  // 0x1026eb80
CInput* g_pInput = 0;                                // 0x1026eb84
BYTE* g_deviceDeathWindow = 0;                       // 0x1026eb88
CAudioStream* g_renderAudioStream = 0;               // 0x1026eb8c
CSpawnScreen* g_deviceSpawnScreen = 0;               // 0x1026eb90
void* g_pNetGame = 0;                                // 0x1026eb94
CCustomModels* g_customModels = 0;                   // 0x1026eb98
CFonts* g_deviceFonts = 0;                           // 0x1026eb9c
BYTE* g_devicePlateManager = 0;                      // 0x1026eba0
CObjectMaterialText* g_deviceMaterialText = 0;       // 0x1026eba4
CModelPreview* g_modelPreview = 0;                   // 0x1026eba8
CGame* g_pGame = 0;                                  // 0x1026ebac
DWORD g_clientDeviceInitialized = 0;                 // 0x1026ebb0
DWORD g_clientNetworkInitialized = 0;                // 0x1026ebb4
BYTE g_renderShowVehicleInfo = 0;                    // 0x1026ebb8
static DWORD g_mainUnused1026ebbc = 0;               // 0x1026ebbc
DWORD g_clientPreviousRenderState = 0;               // 0x1026ebc0
DWORD g_clientRenderCaller = 0;                      // 0x1026ebc4
DWORD g_clientRenderState = 0;                       // 0x1026ebc8
DWORD g_clientRenderValue = 0;                       // 0x1026ebcc
DWORD g_clientIntegrityFailures = 0;                 // 0x1026ebd0
DWORD g_clientIntegrityFailed = 0;                   // 0x1026ebd4
DWORD g_clientSkipGameFrame = 0;                     // 0x1026ebd8
DWORD g_hookFogEnabled = 0;                          // 0x1026ebdc
DWORD g_hookDisableFog = 0;                          // 0x1026ebe0
static DWORD g_mainUnused1026ebe4 = 0;               // 0x1026ebe4
DWORD g_clientIntegrityFramePrevious = 0;            // 0x1026ebe8
DWORD g_clientIntegrityFrameFirst = 0;               // 0x1026ebec
DWORD g_clientIntegrityFrameCounter = 0;             // 0x1026ebf0
double g_clientTimerPreviousSeconds = 0.0;           // 0x1026ebf8
__int64 g_clientTimerPreviousCounter = 0;            // 0x1026ec00
DWORD g_clientTimerFlags = 0;                        // 0x1026ec08
__int64 g_clientTimerFrequency = 0;                  // 0x1026ec10
DWORD g_clientTimerUsePerformanceCounter = 0;        // 0x1026ec18
DWORD g_clientTimerFrequencyAttempted = 0;           // 0x1026ec1c
CDXUTDialogResourceManager* g_deviceDialogResources = 0; // 0x1026ec20
CDXUTDialog* g_renderFirstDialog = 0;                // 0x1026ec24
CDXUTDialog* g_guiScoreboardDialog = 0;              // 0x1026ec28
CDXUTDialog* g_renderSecondDialog = 0;               // 0x1026ec2c
CDXUTDialog* g_guiServerDialog = 0;                  // 0x1026ec30
CDXUTDialog* g_guiPanelDialog = 0;                   // 0x1026ec34
CDXUTDialog* g_guiDownloadDialog = 0;                // 0x1026ec38
IDirect3DSurface9* g_deviceCursorSurface = 0;        // 0x1026ec3c

// 0x0026ebac
// 0x0026eb84
// 0x0026eb80
// 0x0026eb94

// R5 address to verify
// R5 address to verify
// R5 address to verify
STATIC_ASSERT(sizeof(CNetGame) == 0x3e2);
STATIC_ASSERT(sizeof(CTextDrawSelection) == 10);
// 0x0026ebd0
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify


// R5 address to verify
void __cdecl ClientStartupThread(void* argument)
{
    (void)argument;
    if (g_pGame)
        g_pGame->InitGame();
    while (*(volatile DWORD*)0xc8d4c0 != 7)
        Sleep(5);
    GameMarkStartupStage();
    g_pGame->StartGame();
    ExitThread(0);
}

// 0x000c3ad0
const char* ClientGetDataDirectory()
{
    return g_clientDataDirectory;
}

// 0x000c3ae0
const char* ClientGetCacheDirectory()
{
    return g_clientCacheDirectory;
}

// 0x000c3af0
void ClientInitializeCacheDirectory()
{
    memset(g_clientCacheDirectory, 0, 261);
    BYTE configured[261];
    DWORD length = 260, type;
    memset(configured, 0, sizeof(configured));
    HKEY key;
    sprintf(g_clientCacheDirectory, "%s\\cache", g_clientDataDirectory);
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\SAMP", 0, KEY_READ, &key) == ERROR_SUCCESS)
    {
        if (RegQueryValueExA(key, "model_cache", 0, &type, configured, &length) == ERROR_SUCCESS)
            strncpy(g_clientCacheDirectory, (const char*)configured, 261);
    }
    // Native does not close key and does not validate value type or copied termination.
    if (!ClientPathExists(g_clientCacheDirectory))
        CreateDirectoryA(g_clientCacheDirectory, 0);
    char local[264];
    sprintf(local, "%s\\local", g_clientCacheDirectory);
    if (!ClientPathExists(local))
        CreateDirectoryA(local, 0);
}

// 0x000c3c00
const char* CustomModelGetProxy()
{
    memset(g_customProxy, 0, 261);
    HKEY key;
    DWORD length = 260, type;
    LONG status = RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\SAMP", 0, 0x20019, &key);
    if (!status)
    {
        // Native intentionally does not close the opened key.
        return RegQueryValueExA(key, "artwork_proxy", (LPDWORD)status, &type, (BYTE*)g_customProxy, &length) == 0 ? g_customProxy : 0;
    }
    return 0;
}

// 0x000c3c70
void ClientInitializePaths()
{
    memset(g_clientDataDirectory, 0, 261);
    const char* documents = (const char*)0xc92368; // GTA SA virtual address.
    if (!strlen(documents))
    {
        GetCurrentDirectoryA(261, g_clientDataDirectory);
        return;
    }
    sprintf(g_clientDataDirectory, "%s\\SAMP", documents);
    if (!ClientPathExists(g_clientDataDirectory))
        CreateDirectoryA(g_clientDataDirectory, 0);
    char screens[264];
    sprintf(screens, "%s\\screens", g_clientDataDirectory);
    BOOL screensExist = ClientPathExists(screens);
    if (!screensExist)
        CreateDirectoryA(screens, (LPSECURITY_ATTRIBUTES)screensExist);
    ClientInitializeCacheDirectory();
}

// 0x000c3d30
void GameSetupD3DFog(DWORD enabled)
{
    if (g_hookDisableFog)
        enabled = 0;
    if (g_gameD3DDevice)
    {
        g_gameD3DDevice->SetRenderState(D3DRS_FOGENABLE, enabled);
        g_gameD3DDevice->SetRenderState(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
        g_gameD3DDevice->SetRenderState(D3DRS_FOGVERTEXMODE, D3DFOG_LINEAR);
    }
}

// 0x000c3d80
__declspec(naked) void ClientRenderStateHook()
{
    // clang-format off
    __asm {
        mov eax,[esp]
        mov g_clientRenderCaller,eax
        mov eax,[esp+4]
        mov g_clientRenderState,eax
        mov eax,[esp+8]
        mov g_clientRenderValue,eax
        cmp g_clientRenderState,14
        jne forward
        cmp g_clientRenderValue,0
        je fog_off
        push 1
        call GameSetupD3DFog
        add esp,4
        mov g_hookFogEnabled,1
        jmp clear_fog
    fog_off:
        push 0
        call GameSetupD3DFog
        add esp,4
        mov g_hookFogEnabled,0
    clear_fog:
        mov byte ptr [esp+8],0
    forward:
        mov eax,g_clientPreviousRenderState
        jmp eax
    }
    // clang-format on
}

// 0x000c3df0
void ClientInstallRenderStateHook()
{
    // GTA SA VA: 0x00c97b24; native uses an inline asm hook install.
    DWORD hook = (DWORD)ClientRenderStateHook;
    // clang-format off
    __asm {
        mov ebx, 0xc97b24
        mov eax, [ebx]
        mov edx, [eax+0x20]
        mov g_clientPreviousRenderState, edx
        mov edx, hook
        mov [eax+0x20], edx
    }
    // clang-format on
}

// 0x000c3e20
void ClientSetRenderState(DWORD state, DWORD value)
{
    // Call the RenderWare engine's render-state callback in GTA.
    _asm push value
    _asm push state
    _asm mov ebx, 0xc97b24
    _asm mov eax, [ebx]
    _asm call dword ptr [eax+0x20]
    _asm add esp, 8
}

// 0x000c3e40
__declspec(naked) DWORD GameRwInvokeEngineSlot24(DWORD first, DWORD second)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        push ebx
        push dword ptr [ebp+0xc]
        push dword ptr [ebp+8]
        mov ebx,0xc97b24
        mov eax,dword ptr [ebx]
        call dword ptr [eax+0x24]
        add esp,8
        pop ebx
        pop ebp
        ret
    }
    // clang-format on
}

// 0x000c4ff0
void ClientGameLoop()
{
    __asm pushad
    ClientProcessFrame();
    __asm popad

    if (!g_clientSkipGameFrame)
    {
        __asm mov edx, 0x53e230
        __asm call edx
    }
    if (g_clientSkipGameFrame)
        g_clientSkipGameFrame = 0;

    __asm pushad
    if (g_pGame && !g_pGame->IsMenuVisible() && g_pNetGame)
    {
        CTextDrawPool* pool = ((CNetGame*)g_pNetGame)->pools->textDraws;
        if (pool)
            pool->Draw();
    }
    if (g_clientQuitRequested)
    {
        if (GetTickCount() - g_clientQuitStarted > 1000)
        {
            if (g_pNetGame)
            {
                delete (CNetGame*)g_pNetGame;
                g_pNetGame = 0;
            }
            ExitProcess(0);
        }
        __asm popad
        return;
    }
    if (g_pGame)
        g_pGame->ProcessInputEnabling();
    if (g_clientIntegrityFailures > 10)
        g_clientIntegrityFailed = 1;
    __asm popad
}

// 0x000c3e80
void ClientRequestQuit()
{
    if (g_pNetGame && *(DWORD*)((BYTE*)g_pNetGame + 0x3cd) == 5)
        (*(RakClientInterface**)g_pNetGame)->Disconnect(500, 0);
    g_clientQuitRequested = 1;
    g_clientQuitStarted = GetTickCount();
}

// 0x000c3ec0
void Settings::GetFromCommandLine(const char* line, char* output)
{
    while (*line == ' ')
        ++line;
    while (*line && *line != ' ' && *line != '-' && *line != '/')
        *output++ = *line++;
    *output = 0;
}

// 0x000c3f10
void Settings::GetFromQuotes(const char* line, char* output)
{
    while (*line != '"')
        ++line;
    ++line;
    while (*line && *line != '"')
        *output++ = *line++;
    *output = 0;
}

// 0x000c3f50
void ClientDeviceObjectsLost()
{
    if (g_devicePlayerTags)
        g_devicePlayerTags->OnLostDevice();
    if (g_deviceFonts)
        g_deviceFonts->OnLostDevice();
    if (g_deviceSpawnScreen)
        g_deviceSpawnScreen->OnLostDevice();
    if (g_deviceLabel)
        g_deviceLabel->OnLostDevice();
    if (g_devicePlateManager)
        ((CLicensePlate*)g_devicePlateManager)->OnLostDevice();
    if (g_deviceMaterialText)
        g_deviceMaterialText->OnLostDevice();
    if (g_pNetGame && *(DWORD*)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0xc))
        (*(CObjectPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0xc))->ShutdownMaterials();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x137))
        (*(ID3DXFont**)(g_deviceDeathWindow + 0x137))->OnLostDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x13b))
        (*(ID3DXFont**)(g_deviceDeathWindow + 0x13b))->OnLostDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x13f))
        (*(ID3DXFont**)(g_deviceDeathWindow + 0x13f))->OnLostDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x14f))
        (*(ID3DXFont**)(g_deviceDeathWindow + 0x14f))->OnLostDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x153))
        (*(ID3DXFont**)(g_deviceDeathWindow + 0x153))->OnLostDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x143))
        (*(ID3DXSprite**)(g_deviceDeathWindow + 0x143))->OnLostDevice();
    if (g_deviceObjectEdit && *(DWORD*)(g_deviceObjectEdit + 0x10b))
        (*(ID3DXFont**)(g_deviceObjectEdit + 0x10b))->OnLostDevice();
    if (g_deviceObjectEdit && *(DWORD*)(g_deviceObjectEdit + 0x10f))
        (*(ID3DXFont**)(g_deviceObjectEdit + 0x10f))->OnLostDevice();
    if (g_deviceObjectEdit && *(DWORD*)(g_deviceObjectEdit + 0x107))
        (*(ID3DXLine**)(g_deviceObjectEdit + 0x107))->OnLostDevice();
    if (g_pChat)
        g_pChat->OnLostDevice();
    if (g_pChat && *(DWORD*)((BYTE*)g_pChat + 0x63a6))
        (*(ID3DXSprite**)((BYTE*)g_pChat + 0x63a6))->OnLostDevice();
    if (g_pChat && *(DWORD*)((BYTE*)g_pChat + 0x63aa))
        (*(ID3DXSprite**)((BYTE*)g_pChat + 0x63aa))->OnLostDevice();
    if (g_pInput && g_pInput->m_bEnabled)
        g_pInput->Close();
    if (g_deviceScoreboard && *(DWORD*)g_deviceScoreboard)
        g_deviceScoreboard->Close(true);
    if (g_deviceDialogResources)
        g_deviceDialogResources->OnLostDevice();
    if (g_deviceCursorSurface)
    {
        g_deviceCursorSurface->Release();
        g_deviceCursorSurface = 0;
    }
    g_deviceResetMarker = 0;
    g_hookKeepBuffer = 0;
    if (g_pNetGame)
    {
        BYTE* pool = *(BYTE**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x0);
        if (pool)
        {
            *(DWORD*)(pool + 0x17894) = 0;
            (*(CVehiclePool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x0))->ShutdownLicensePlates();
        }
        if (g_pNetGame && *(DWORD*)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x1c))
            (*(CTextDrawPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x1c))->OnLostDevice();
    }
}

// 0x000c41b0
void ClientDeviceObjectsReset()
{
    SetCursor(0);
    if (g_deviceDialogResources)
        g_deviceDialogResources->OnResetDevice();
    if (g_devicePlayerTags)
        g_devicePlayerTags->OnResetDevice();
    if (g_deviceFonts)
        g_deviceFonts->OnResetDevice();
    if (g_deviceSpawnScreen)
        g_deviceSpawnScreen->OnResetDevice();
    if (g_deviceLabel)
        g_deviceLabel->OnResetDevice();
    if (g_devicePlateManager)
        ((CLicensePlate*)g_devicePlateManager)->OnResetDevice();
    if (g_deviceMaterialText)
        g_deviceMaterialText->OnResetDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x137))
        (*(ID3DXFont**)(g_deviceDeathWindow + 0x137))->OnResetDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x13b))
        (*(ID3DXFont**)(g_deviceDeathWindow + 0x13b))->OnResetDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x13f))
        (*(ID3DXFont**)(g_deviceDeathWindow + 0x13f))->OnResetDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x14f))
        (*(ID3DXFont**)(g_deviceDeathWindow + 0x14f))->OnResetDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x153))
        (*(ID3DXFont**)(g_deviceDeathWindow + 0x153))->OnResetDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x143))
        (*(ID3DXSprite**)(g_deviceDeathWindow + 0x143))->OnResetDevice();
    if (g_deviceObjectEdit && *(DWORD*)(g_deviceObjectEdit + 0x10b))
        (*(ID3DXFont**)(g_deviceObjectEdit + 0x10b))->OnResetDevice();
    if (g_deviceObjectEdit && *(DWORD*)(g_deviceObjectEdit + 0x10f))
        (*(ID3DXFont**)(g_deviceObjectEdit + 0x10f))->OnResetDevice();
    if (g_deviceObjectEdit && *(DWORD*)(g_deviceObjectEdit + 0x107))
        (*(ID3DXLine**)(g_deviceObjectEdit + 0x107))->OnResetDevice();
    if (g_pChat)
        g_pChat->OnResetDevice();
    if (g_pChat && *(DWORD*)((BYTE*)g_pChat + 0x63a6))
        (*(ID3DXSprite**)((BYTE*)g_pChat + 0x63a6))->OnResetDevice();
    if (g_pChat && *(DWORD*)((BYTE*)g_pChat + 0x63aa))
        (*(ID3DXSprite**)((BYTE*)g_pChat + 0x63aa))->OnResetDevice();
    g_gameD3DDevice->CreateOffscreenPlainSurface(32, 32, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &g_deviceCursorSurface, 0);
    D3DXLoadSurfaceFromFileA(g_deviceCursorSurface, 0, 0, "mouse.png", 0, D3DX_FILTER_NONE, 0, 0);
    if (g_deviceCursorSurface)
        g_gameD3DDevice->SetCursorProperties(0, 0, g_deviceCursorSurface);
    if (g_deviceScoreboard)
        g_deviceScoreboard->Recalc();
    if (!g_pGame->IsMenuVisible())
    {
        g_pGame->SetCursorMode(2, FALSE);
        g_pGame->SetCursorMode(0, TRUE);
        g_pGame->ProcessInputEnabling();
    }
    g_hookKeepBuffer = 1;
    if (g_pNetGame)
    {
        BYTE* pool = *(BYTE**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x0);
        if (pool)
            *(DWORD*)(pool + 0x17894) = 1;
    }
}

// Native clock initialization, QPC delta and multimedia fallback; preserve ST0.
// 0x000c4420
__declspec(naked) double __cdecl ClientGetFrameElapsed()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [g_clientTimerFrequencyAttempted]
        sub esp, 8
        test eax, eax
        jne timer_c5b42
        lea eax, [esp]
        push eax
        mov dword ptr [g_clientTimerFrequencyAttempted], 1
        call dword ptr [QueryPerformanceFrequency]
        test eax, eax
        mov dword ptr [g_clientTimerUsePerformanceCounter], eax
        je timer_c5baf
        mov ecx, dword ptr [esp]
        mov edx, dword ptr [esp + 4]
        mov dword ptr [g_clientTimerFrequency], ecx
        mov dword ptr [g_clientTimerFrequency+4], edx
        jmp timer_c5b47
    timer_c5b42:
        mov eax, dword ptr [g_clientTimerUsePerformanceCounter]
    timer_c5b47:
        test eax, eax
        je timer_c5baf
        push esi
        push edi
        lea eax, [esp + 8]
        push eax
        call dword ptr [QueryPerformanceCounter]
        mov al, byte ptr [g_clientTimerFlags]
        mov ecx, dword ptr [esp + 8]
        test al, 1
        mov eax, dword ptr [esp + 0ch]
        jne timer_c5b76
        or dword ptr [g_clientTimerFlags], 1
        mov esi, ecx
        mov edx, eax
        jmp timer_c5b82
    timer_c5b76:
        mov edx, dword ptr [g_clientTimerPreviousCounter+4]
        mov esi, dword ptr [g_clientTimerPreviousCounter]
    timer_c5b82:
        mov edi, ecx
        sub edi, esi
        mov esi, eax
        sbb esi, edx
        mov dword ptr [esp + 8], edi
        mov dword ptr [esp + 0ch], esi
        fild qword ptr [esp + 8]
        fild qword ptr [g_clientTimerFrequency]
        pop edi
        mov dword ptr [g_clientTimerPreviousCounter], ecx
        mov dword ptr [g_clientTimerPreviousCounter+4], eax
        fdivp st(1),st(0)
        pop esi
        add esp, 8
        ret
    timer_c5baf:
        call dword ptr [timeGetTime]
        test eax, eax
        mov dword ptr [esp], eax
        fild dword ptr [esp]
        jge timer_c5bc5
        fadd qword ptr [g_clientTimerUnsignedBias]
    timer_c5bc5:
        mov cl, byte ptr [g_clientTimerFlags]
        fmul qword ptr [g_clientTimerMillisecondScale]
        mov eax, 2
        test cl, al
        jne timer_c5bfa
        mov ecx, dword ptr [g_clientTimerFlags]
        fld st(0)
        fld st(1)
        or ecx, eax
        fsubrp st(1),st(0)
        mov dword ptr [g_clientTimerFlags], ecx
        fxch st(1)
        fstp qword ptr [g_clientTimerPreviousSeconds]
        add esp, 8
        ret
    timer_c5bfa:
        fld qword ptr [g_clientTimerPreviousSeconds]
        fld st(1)
        fsubrp st(1),st(0)
        fxch st(1)
        fstp qword ptr [g_clientTimerPreviousSeconds]
        add esp, 8
        ret
    }
    // clang-format on
}

// 0x000c4530
DWORD __stdcall GameIntegrityMismatch(DWORD code, DWORD a, DWORD b, DWORD c, DWORD d, DWORD e, DWORD f)
{
    if (g_pNetGame && g_pGame)
    {
        UnFuck((void*)0x541df5, 5);
        memset((void*)0x541df5, 0x90, 5);
        GameDisableMouseCalls();
        GameClearMouseDelta();
        GameUpdateMouse();
        UnFuck((void*)0x6194a0, 1);
        *(BYTE*)0x6194a0 = 0xc3;
        ++g_clientIntegrityFailures;
    }
    return 69;
}

// 0x000c4790
void ClientInitializeDeviceAndGui()
{
    if (!g_clientDeviceInitialized)
    {
        ClientInitializePaths();
        sprintf(g_clientConfigFilename, "%s\\sa-mp.cfg", g_clientDataDirectory);
        sprintf(g_clientChatFilename, "%s\\chatlog.txt", g_clientDataDirectory);
        g_pConfig = new CConfig(g_clientConfigFilename);
        timeBeginPeriod(1);
        GameMarkStartupStage();
        ClientInstallWindowProcedure();
        g_clientSavedGameDevice = *(IDirect3DDevice9**)0xc97c28;
        g_gameD3DDevice = g_pGame->GetDevice();
        *(IDirect3DDevice9**)0xc97c28 = new IDirect3DDevice9Hook;
        g_gameD3DDevice->ShowCursor(FALSE);
        g_deviceFonts = new CFonts(g_gameD3DDevice);
        g_pChat = new CChat(g_gameD3DDevice, g_deviceFonts, g_clientChatFilename);
        g_pInput = new CInput(g_gameD3DDevice);
        g_fontOriginalText = (char*)calloc(1, 100001);
        g_fontStrippedText = (char*)calloc(1, 100001);
        if (g_pConfig->GetIntValue("timestamp"))
        {
            CChat* chat = g_pChat;
            chat->m_bTimestamps = true;
            chat->m_bRedraw = TRUE;
        }
        if (g_pConfig->GetIntValue("pagesize"))
            g_pChat->SetPageSize(g_pConfig->GetIntValue("pagesize"));
        if (g_pConfig->GetIntValue("nohudscalefix") == 1)
            g_hookHudAspectFix = 0;
        ClientInitializeDialogResources();
        if (g_clientSettings.online)
        {
            g_deviceDeathWindow = (BYTE*)new CDeathWindow(g_gameD3DDevice);
            g_deviceSpawnScreen = new CSpawnScreen(g_gameD3DDevice);
            g_devicePlayerTags = new CPlayerTags(g_gameD3DDevice);
            g_deviceScoreboard = new CScoreboard(g_gameD3DDevice);
            g_renderDialog = new CDialog(g_gameD3DDevice);
            g_renderPanel = new CRenderPanel(g_gameD3DDevice);
            g_renderDownloadWindow = new CDownloadWindow(g_gameD3DDevice);
            g_renderNetStats = new CNetStats(g_gameD3DDevice);
            g_renderServerNetStats = new CSrvNetStats(g_gameD3DDevice);
            g_renderHelp = new CHelpDialog(g_gameD3DDevice);
            g_renderChatBubble = new CChatBubble;
        }
        g_deviceLabel = new CLabel(g_gameD3DDevice);
        g_deviceObjectEdit = (BYTE*)new CObjectEdit(g_gameD3DDevice);
        g_renderObjectSelection = new CObjectSelection;
        g_renderTextDrawSelection = new CTextDrawSelection;
        g_devicePlateManager = (BYTE*)new CLicensePlate(g_gameD3DDevice);
        g_deviceMaterialText = new CObjectMaterialText(g_gameD3DDevice);
        g_modelPreview = new CModelPreview;
        ClientInitializeGui();
        Commands::Setup();
        {
            // GTA SA VA: 0x00c97b24; native uses an inline asm hook install.
            DWORD hook = (DWORD)ClientRenderStateHook;
            // clang-format off
            __asm {
                mov ebx, 0xc97b24
                mov eax, [ebx]
                mov edx, [eax+0x20]
                mov g_clientPreviousRenderState, edx
                mov edx, hook
                mov [eax+0x20], edx
            }
            // clang-format on
        }
        g_pGame->SetMaxStats();
        g_pGame->LetTimeGo(0);
        if (g_clientSettings.debug)
        {
            CCamera* camera = g_pGame->m_pCamera;
            camera->Detach();
            camera->Restore();
            g_pGame->EnableHUD(TRUE);
            g_pGame->EnableClock(false);
            if (strlen(g_clientSettings.debugScript))
                DebugScript::Initialize(g_clientSettings.debugScript);
        }
        int limit = g_pConfig->GetIntValue("fpslimit");
        if (!limit)
        {
            g_pConfig->WriteIntValue("fpslimit", 48, FALSE);
            limit = 48;
        }
        if (limit >= 20 && limit <= 90)
            g_pGame->SetFrameLimiter(limit);
        if (!g_pConfig->DoesExist("multicore"))
            g_pConfig->WriteIntValue("multicore", 1, FALSE);
        if (!g_pConfig->GetIntValue("multicore"))
            SetProcessAffinityMask(GetCurrentProcess(), 1);
        g_renderAudioStream = new CAudioStream;
        g_renderAudioStream->Reset();
        g_pGame->m_bHeadMove = g_pConfig->GetIntValue("disableheadmove") == 0;
        g_clientDeviceInitialized = 1;
    }
    else if (!g_clientNetworkInitialized && g_clientSettings.online)
    {
        g_pNetGame = new CNetGame(g_clientSettings.host, atoi(g_clientSettings.port), g_clientSettings.nickname, g_clientSettings.password);
        g_clientNetworkInitialized = 1;
    }
}

// 0x000c45b0
void Settings::Initialize()
{
    const char* line = GetCommandLineA();
    memset(&g_clientSettings, 0, sizeof(g_clientSettings));
    while (*line)
    {
        if (*line == '-' || *line == '/')
        {
            ++line;
            switch (*line)
            {
                case 'd':
                    g_clientSettings.debug = TRUE;
                    g_clientSettings.online = FALSE;
                    break;
                case 'c':
                    g_clientSettings.online = TRUE;
                    g_clientSettings.debug = FALSE;
                    break;
                case 'z':
                    GetFromCommandLine(++line, g_clientSettings.password);
                    break;
                case 'h':
                    GetFromCommandLine(++line, g_clientSettings.host);
                    break;
                case 'p':
                    GetFromCommandLine(++line, g_clientSettings.port);
                    break;
                case 'n':
                    GetFromCommandLine(++line, g_clientSettings.nickname);
                    break;
                case 'l':
                    GetFromQuotes(++line, g_clientSettings.debugScript);
                    break;
            }
        }
        ++line;
    }
}

// 0x000c46b0
DWORD __cdecl ClientIntegrityFrame(BYTE check)
{
    if (g_clientIntegrityFrameMarker == 69)
    {
        g_clientIntegrityFrameFirst = g_integrityComparisons;
        g_clientIntegrityFramePrevious = g_integrityComparisons;
        g_clientIntegrityFrameMarker = 70;
        return ++g_clientIntegrityFrameCounter;
    }
    if (check)
    {
        if (g_integrityComparisons <= g_clientIntegrityFrameFirst && GameIntegrityMismatch(0x3b, 1, 6, 12, 17, 2, 50) != 69)
            exit(0);
        if (g_clientIntegrityFramePrevious >= g_integrityComparisons && GameIntegrityMismatch(0x3c, 1, 6, 12, 17, 2, 50) != 69)
            exit(0);
        g_clientIntegrityFramePrevious = g_integrityComparisons;
    }
    if (g_clientIntegrityFailures > 5 && GameIntegrityMismatch(0x41, 1, 6, 12, 17, 2, 50) != 69)
        exit(0);
    return ++g_clientIntegrityFrameCounter;
}

// 0x000c4f70
void ClientProcessFrame()
{
    ClientInitializeDeviceAndGui();
    DWORD fogEnabled = TRUE;
    if (g_hookDisableFog)
        fogEnabled = FALSE;
    if (g_gameD3DDevice)
    {
        g_gameD3DDevice->SetRenderState(D3DRS_FOGENABLE, fogEnabled);
        g_gameD3DDevice->SetRenderState(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
        g_gameD3DDevice->SetRenderState(D3DRS_FOGVERTEXMODE, D3DFOG_LINEAR);
    }
    if (g_pNetGame)
        ((CNetGame*)g_pNetGame)->Process();
    if (g_renderAudioStream)
        g_renderAudioStream->ControlGameRadio();
    if (g_pGame)
        g_pGame->m_pAudio->Process();
}

// 0x000c50c0
BOOL WINAPI ClientDllMain(HINSTANCE module, DWORD reason, LPVOID reserved)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        g_clientModule = module;
        Settings::Initialize();
        if (g_clientSettings.debug || g_clientSettings.online)
        {
            SetUnhandledExceptionFilter(ClientExceptionFilter);
            g_gameLoopAddress = (DWORD)ClientGameLoop;
            char archivePath[MAX_PATH];
            GetModuleFileNameA(g_clientModule, archivePath, MAX_PATH);
            int end = strlen(archivePath);
            while (archivePath[end] != '\\')
                --end;
            memcpy(archivePath + end + 1, "samp.saa", 9);
            // Native computes archivePath but opens the relative name below.
            g_pArchive = new CArchiveFS;
            if (!g_pArchive->Load("samp.saa"))
            {
                // clang-format off
                __asm { int 3 }
                // clang-format on
            }
            AddFontResourceA("gtaweap3.ttf");
            AddFontResourceA("sampaux3.ttf");
            ArchiveInstallFileHooks();
            ArchiveInstallCursorHook();
            g_pGame = new CGame;
            _beginthread(ClientStartupThread, 0, 0);
        }
    }
    else if (reason == DLL_PROCESS_DETACH && (g_clientSettings.debug || g_clientSettings.online))
    {
        ArchiveRemoveHooks();
    }
    return TRUE;
}

// 0x000c5270
extern "C" BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID reserved)
{
    return ClientDllMain(module, reason, reserved);
}
