#ifndef SAMP_GAME_DEBUG_H
#define SAMP_GAME_DEBUG_H
#include <stdio.h>
#include <windows.h>
// R5 address to verify
const char* GameGetTaskName(void* task);
// R5 address to verify
// 0x000b40a0
DWORD GameGetTaskType(void* task);
// Validates the raw GTA vtable range before calling virtual slot +8.
// 0x000b4050
void* GameGetTaskChild(void* task);
struct CVector;
struct KeyPad;
class CCamera;
class CVehicle;
// 0x0009e0a0
void GameSetDebugState(DWORD first, DWORD second, DWORD stage);
// R5 address to verify
void GameClearDebugState();
// 0x001138ec
extern DWORD g_debugSelectedVehicleModel;
// R5 address to verify
extern KeyPad* g_debugVehicleKeys;
// R5 address to verify
extern CCamera* g_debugVehicleCamera;
// R5 address to verify
extern DWORD g_debugVehicleSelectionActive;
// 0x0014ff9c
extern CVehicle* g_debugSelectedVehicle;
// 0x0014ff54
extern DWORD g_debugSelectionFlagA;
// 0x0014ff58
extern DWORD g_debugSelectionFlagB;
// 0x000ec438
// 0x000ea170
// 0x0009e0d0
void GameRebuildDebugVehicle();
// Historical public name; the body is the native vehicle selector.
// 0x0009e110
void GameDrawDebugEntities();
// 0x000b3e00
#endif

// Raw original debug export state; broader flag semantics remain unresolved.
// R5 address to verify
extern BYTE g_nativeDebugFlag18DC20;
// R5 address to verify
extern float g_debugHeightmapStartX;
// R5 address to verify
extern float g_debugHeightmapStartY;
// R5 address to verify
extern DWORD g_debugHeightmapStage;
// R5 address to verify
extern DWORD g_debugHeightmapFlagCopy;
// R5 address to verify
extern FILE* g_debugHeightmapFile;
// 0x000ec414
// Existing shared mode storage in custommodels.cpp.
// 0x000e5d34
// 0x0009de40
float GameDebugGroundHeight(const CVector* position);
// 0x0009de90
void GameDebugWriteHeightmap();
// R5 address to verify
void GameDebugOpenHeightmap();
// R5 address to verify
void __stdcall GameSetNativeDebugFlag18DC20(BYTE value);

#ifndef SAMP_GAME_DEBUG_PLACEMENT_H
#define SAMP_GAME_DEBUG_PLACEMENT_H
#pragma pack(push, 1)
#pragma pack(pop)
// 0x000eb798
// Raw GTA backend entity; not a SA-MP CEntity wrapper pointer.

#endif

// R5 address to verify
extern DWORD g_debugHeightmapTileEnd;
// R5 address to verify
extern DWORD g_debugHeightmapFinished;
// R5 address to verify
extern DWORD g_debugHeightmapTilePrepared;
// R5 address to verify
extern DWORD g_debugHeightmapWaitFrames;
// 0x000ec3e0
// 0x000ec42c
// R5 address to verify
void GameDebugSelectHeightmapBlock(int index);
// R5 address to verify
void GameDebugMoveToHeightmapBlock();
// R5 address to verify
void GameDebugProcessHeightmap();

// 0x000ed484
// 0x000ed4bc
// 0x000ed490
// 0x000ed49c
// R5 address to verify
void GameDebugBindRasterResult();
// 0x000b5b50
void GameDebugWriteRasterImage(void* raster, const char* filename);
// R5 address to verify
void GameDebugDumpRasterImages();
