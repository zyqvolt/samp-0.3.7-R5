#include "game/hooks.h"
#include <NetworkTypes.h>

#include "cmdprocs.h"
#include "exceptions.h"
#include "game/aimstuff.h"
#include "game/animation.h"
#include "game/building_removal.h"
#include "game/debugscript.h"
#include "game/game.h"
#include "game/keystuff.h"
#include "game/patches.h"
#include "game/playerped.h"
#include "game/scripting.h"
#include "game/textdraw.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "main.h"
#include "net/actorpool.h"
#include "net/gangzonepool.h"
#include "net/localplayer.h"
#include "net/menupool.h"
#include "net/netgame.h"
#include "net/pickuppool.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"
#include "net/vehiclepool.h"

#include <stdlib.h>
#include <string.h>

// R5 0x00113968 .. 0x00113b34 (.data in exact R5 order)
char g_gameEightByteName[9] = "SAMP03";
BYTE* g_aimInternalCameraMode = (BYTE*)0xb6f1a8;
BYTE* g_clientCrashPedContext = (BYTE*)0xb7cd74; // GTA SA virtual address.
WORD* g_hookCameraModeWord = (WORD*)0xb6f858;
DWORD g_hookLegacyPtr90b9b6 = 0x00b6b990;
float g_gameFarClipDistance = 1400.0f;
WORD g_hookFaultPlayerId = 0xffff;
BYTE g_hookLegacyJump1[6] = {0xff, 0x25, 0xd1, 0xbe, 0x53, 0x00};
BYTE g_gameHookJump0015197c[7] = {0xff, 0x25, 0xbb, 0x19, 0x69, 0x00, 0x90};
BYTE g_gameHookJump00151984[7] = {0xff, 0x25, 0xba, 0xb8, 0x63, 0x00, 0x90};
BYTE g_gameHookJump0015198c[7] = {0xff, 0x25, 0x79, 0x4a, 0x58, 0x00, 0x90};
BYTE g_gameHookJump00151994[7] = {0xff, 0x25, 0xaa, 0x85, 0x43, 0x00, 0x90};
BYTE g_hookLegacyJump2[6] = {0xff, 0x25, 0x33, 0x14, 0x42, 0x00};
BYTE g_hookLegacyJump3[9] = {0xff, 0x25, 0x61, 0x36, 0x53, 0x00, 0x90, 0x90, 0x90};
BYTE g_gameHookJump001519b0[7] = {0xff, 0x25, 0xf1, 0xc8, 0x53, 0x00, 0x90};
BYTE g_gameHookJump001519b8[6] = {0xff, 0x25, 0xbc, 0x5a, 0x4b, 0x00};
BYTE g_hookLegacyJump4[10] = {0xff, 0x25, 0x74, 0x22, 0x50, 0x00, 0x90, 0x90, 0x90, 0x90};
BYTE g_hookLegacyJump5[6] = {0xff, 0x25, 0x61, 0x38, 0x4c, 0x00};
BYTE g_gameHookJump001519d4[9] = {0xff, 0x25, 0x43, 0x00, 0x6a, 0x00, 0x90, 0x90, 0x90};
BYTE g_hookLegacyJump6[7] = {0xff, 0x25, 0xd8, 0xff, 0x5e, 0x00, 0x90};
BYTE g_gameHookJump001519e8[6] = {0xff, 0x25, 0x1b, 0x8b, 0x73, 0x00};
BYTE g_gameHookJump001519f0[6] = {0xff, 0x25, 0x5b, 0x88, 0x73, 0x00};
BYTE g_hookLegacyJump7[7] = {0xff, 0x25, 0x36, 0xa0, 0x63, 0x00, 0x90};
BYTE g_hookLegacyJump8[7] = {0xff, 0x25, 0x77, 0xab, 0x5e, 0x00, 0x90};
BYTE g_hookLegacyJump9[8] = {0xff, 0x25, 0x39, 0x88, 0x4c, 0x00, 0x90, 0x90};
BYTE g_gameHookJump00151a10[10] = {0xff, 0x25, 0x34, 0x39, 0x4d, 0x00, 0x90, 0x90, 0x90, 0x90};
BYTE g_gameHookJump00151a1c[7] = {0xff, 0x25, 0x09, 0x46, 0x4d, 0x00, 0x90};
BYTE g_hookLegacyJump10[7] = {0xff, 0x25, 0xe5, 0x42, 0x4d, 0x00, 0x90};
BYTE g_hookLegacyJump11[6] = {0xff, 0x25, 0x29, 0x3b, 0x4d, 0x00};
BYTE g_gameHookJump00151a34[6] = {0xff, 0x25, 0x21, 0xc7, 0x59, 0x00};
BYTE g_gameHookJump00151a3c[7] = {0xff, 0x25, 0x84, 0x80, 0x53, 0x00, 0x90};
BYTE g_gameHookJump00151a44[9] = {0xff, 0x25, 0xa6, 0x34, 0x55, 0x00, 0x90, 0x90, 0x90};
BYTE g_gameHookJump00151a50[6] = {0xff, 0x25, 0x33, 0x34, 0x4b, 0x00};
BYTE g_hookLegacyJump12[8] = {0xff, 0x25, 0xc6, 0x84, 0x6d, 0x00, 0x90, 0x90};
BYTE g_gameCustomModelHookJump[6] = {0xff, 0x25, 0xd7, 0x87, 0x40, 0x00};
BYTE g_gameHookJump00151a68[6] = {0xff, 0x25, 0xdb, 0x74, 0x56, 0x00};
DWORD* g_hookHudWidthSetting = (DWORD*)0x866b74;
DWORD* g_hookHudHeightSetting = (DWORD*)0x866b78;
BYTE g_hookPedRestoreA[6] = {0xd9, 0x96, 0x5c, 0x05, 0, 0};
BYTE g_hookLegacyPedRestore1[6] = {0xd9, 0x9e, 0x5c, 0x05, 0, 0};
BYTE g_hookLegacyPedRestore2[6] = {0xd9, 0x9e, 0x5c, 0x05, 0, 0};
BYTE g_hookPedRestoreB[6] = {0xd9, 0x96, 0x5c, 0x05, 0, 0};
BYTE g_hookPedRemoteRestore[5] = {0xe8, 0x17, 0x88, 0xff, 0xff};
BYTE g_hookLegacyPedRemote2[5] = {0xe8, 0x9f, 0x37, 0xff, 0xff};
DWORD g_hookExitTaskArgument = 0xffffffff;
DWORD g_hookAnimationContinueA = 0x4d3aaa;
DWORD g_hookAnimationContinueB = 0x4d4617;
DWORD g_hookPedAnimationRequestContinue = 0x4d4417;
DWORD g_hookResolveAnimationContinue = 0x4d3b30;
WORD g_hookResolvedAnimationIndex = 0xffff;
DWORD g_hookKeepBuffer = 1;
DWORD g_hookAllocateFunction = 0x7fb270;
WORD g_hookLegacyWordFFFF1 = 0xffff;
WORD g_hookVehicleFlagId = 0xffff;
BYTE g_hookRenderRestore[3] = {0xff, 0x52, 0x20};
BYTE g_hookObjectRestore[5] = {0xe8, 0x3c, 0xff, 0xff, 0xff};
DWORD g_hookVisibilityCameraPosition[3] = {0x0, 0x0, 0x41700000};
BYTE g_hookVisibilityCheckOriginalCode[22] = {0x8b, 0xce, 0xe8, 0x79, 0x1, 0xfe, 0xff, 0x84, 0xc0, 0x74, 0xb5, 0x8b, 0xce, 0xe8, 0xe, 0xb7, 0x1c, 0x0, 0x84, 0xc0, 0x75, 0xaa};
WORD g_hookVisibilityBranchOriginalCode = 0x4774;
WORD g_hookDamagePlayerId = 0xffff;
WORD g_hookLegacyWordFFFF2 = 0xffff;
float g_hookLegacyFloat1 = 0.02f;
float g_hookLegacyFloat2 = 60.0f;
WORD g_hookSirenVehicleId = 0xffff;
DWORD g_hookLegacyPtrA444B7 = 0x00b744a4;

// R5 0x101506a8 .. 0x10151828 (all 198 hooks.obj BSS globals in exact R5 order)
DWORD g_hookCameraTargetThis = 0; // 0x101506a8
DWORD g_hookSpeechForceAudible = 0; // 0x101506ac
DWORD g_hookCapture0018E548 = 0; // 0x101506b0
DWORD g_hookCapture0018E54C = 0; // 0x101506b4
DWORD g_hookExitTask = 0; // 0x101506b8
static DWORD g_hkPadD0 = 0;
static DWORD g_hkPadD1 = 0;
static DWORD g_hkPadD2 = 0;
DWORD g_hookCollisionPed = 0; // 0x101506c8
DWORD g_hookCapture0018E564 = 0; // 0x101506cc
WORD g_hookEventVehicleId = 0; // 0x101506d0
GameEntityCollisionShape g_hookCollisionSecond = {0}; // 0x101506d4
DWORD g_hookTrailerBackend = 0; // 0x101506e8
DWORD g_hookAnimationClump = 0; // 0x101506ec
DWORD g_hookSavedGunTaskParameter = 0; // 0x101506f0
DWORD g_hookCapture0018E58C = 0; // 0x101506f4
PedBulletData g_hookBulletHitData = {0}; // 0x101506f8
DWORD g_hookQuitDeadline = 0; // 0x10150724
static DWORD g_hkPadD4 = 0;
DWORD g_hookCapture0018E5C4 = 0; // 0x1015072c
WORD g_hookSavedCameraModeWord = 0; // 0x10150730
DWORD g_hookMenuTextResult = 0; // 0x10150734
static DWORD g_hkPadD5 = 0;
CVehiclePool* g_hookEventVehiclePool = 0; // 0x1015073c
DWORD g_hookCapture0018E5D8 = 0; // 0x10150740
static DWORD g_hkPadD6 = 0;
static DWORD g_hkPadD7 = 0;
static DWORD g_hkPadD8 = 0;
static DWORD g_hkPadD9 = 0;
static DWORD g_hkPadD10 = 0;
static DWORD g_hkPadD11 = 0;
static DWORD g_hkPadD12 = 0;
static DWORD g_hkPadD13 = 0;
static DWORD g_hkPadD14 = 0;
static DWORD g_hkPadD15 = 0;
static DWORD g_hkPadD16 = 0;
static DWORD g_hkPadD17 = 0;
static DWORD g_hkPadD18 = 0;
static DWORD g_hkPadD19 = 0;
static DWORD g_hkPadD20 = 0;
static DWORD g_hkPadD21 = 0;
static DWORD g_hkPadD22 = 0;
static DWORD g_hkPadD23 = 0;
static DWORD g_hkPadD24 = 0;
static DWORD g_hkPadD25 = 0;
static DWORD g_hkPadD26 = 0;
static DWORD g_hkPadD27 = 0;
static DWORD g_hkPadD28 = 0;
static DWORD g_hkPadD29 = 0;
static DWORD g_hkPadD30 = 0;
static DWORD g_hkPadD31 = 0;
static DWORD g_hkPadD32 = 0;
static DWORD g_hkPadD33 = 0;
static DWORD g_hkPadD34 = 0;
static DWORD g_hkPadD35 = 0;
static DWORD g_hkPadD36 = 0;
static DWORD g_hkPadD37 = 0;
static DWORD g_hkPadD38 = 0;
static DWORD g_hkPadD39 = 0;
static DWORD g_hkPadD40 = 0;
static DWORD g_hkPadD41 = 0;
static DWORD g_hkPadD42 = 0;
static DWORD g_hkPadD43 = 0;
static DWORD g_hkPadD44 = 0;
static DWORD g_hkPadD45 = 0;
static DWORD g_hkPadD46 = 0;
static DWORD g_hkPadD47 = 0;
static DWORD g_hkPadD48 = 0;
static DWORD g_hkPadD49 = 0;
static DWORD g_hkPadD50 = 0;
static DWORD g_hkPadD51 = 0;
static DWORD g_hkPadD52 = 0;
static DWORD g_hkPadD53 = 0;
static DWORD g_hkPadD54 = 0;
static DWORD g_hkPadD55 = 0;
static DWORD g_hkPadD56 = 0;
static DWORD g_hkPadD57 = 0;
static DWORD g_hkPadD58 = 0;
static DWORD g_hkPadD59 = 0;
static DWORD g_hkPadD60 = 0;
static DWORD g_hkPadD61 = 0;
static DWORD g_hkPadD62 = 0;
static DWORD g_hkPadD63 = 0;
static DWORD g_hkPadD64 = 0;
static DWORD g_hkPadD65 = 0;
static DWORD g_hkPadD66 = 0;
static DWORD g_hkPadD67 = 0;
static DWORD g_hkPadD68 = 0;
static DWORD g_hkPadD69 = 0;
static DWORD g_hkPadD70 = 0;
static DWORD g_hkPadD71 = 0;
static DWORD g_hkPadD72 = 0;
static DWORD g_hkPadD73 = 0;
static DWORD g_hkPadD74 = 0;
static DWORD g_hkPadD75 = 0;
static DWORD g_hkPadD76 = 0;
static DWORD g_hkPadD77 = 0;
static DWORD g_hkPadD78 = 0;
static DWORD g_hkPadD79 = 0;
static DWORD g_hkPadD80 = 0;
static DWORD g_hkPadD81 = 0;
static DWORD g_hkPadD82 = 0;
static DWORD g_hkPadD83 = 0;
static DWORD g_hkPadD84 = 0;
static DWORD g_hkPadD85 = 0;
static DWORD g_hkPadD86 = 0;
static DWORD g_hkPadD87 = 0;
static DWORD g_hkPadD88 = 0;
static DWORD g_hkPadD89 = 0;
static DWORD g_hkPadD90 = 0;
static DWORD g_hkPadD91 = 0;
static DWORD g_hkPadD92 = 0;
static DWORD g_hkPadD93 = 0;
static DWORD g_hkPadD94 = 0;
static DWORD g_hkPadD95 = 0;
static DWORD g_hkPadD96 = 0;
static DWORD g_hkPadD97 = 0;
static DWORD g_hkPadD98 = 0;
static DWORD g_hkPadD99 = 0;
static DWORD g_hkPadD100 = 0;
static DWORD g_hkPadD101 = 0;
static DWORD g_hkPadD102 = 0;
static DWORD g_hkPadD103 = 0;
static DWORD g_hkPadD104 = 0;
static DWORD g_hkPadD105 = 0;
static DWORD g_hkPadD106 = 0;
static DWORD g_hkPadD107 = 0;
static DWORD g_hkPadD108 = 0;
static DWORD g_hkPadD109 = 0;
static DWORD g_hkPadD110 = 0;
static DWORD g_hkPadD111 = 0;
static DWORD g_hkPadD112 = 0;
static DWORD g_hkPadD113 = 0;
static DWORD g_hkPadD114 = 0;
static DWORD g_hkPadD115 = 0;
static DWORD g_hkPadD116 = 0;
static DWORD g_hkPadD117 = 0;
static DWORD g_hkPadD118 = 0;
static DWORD g_hkPadD119 = 0;
static DWORD g_hkPadD120 = 0;
static DWORD g_hkPadD121 = 0;
static DWORD g_hkPadD122 = 0;
static DWORD g_hkPadD123 = 0;
static DWORD g_hkPadD124 = 0;
static DWORD g_hkPadD125 = 0;
static DWORD g_hkPadD126 = 0;
static DWORD g_hkPadD127 = 0;
static DWORD g_hkPadD128 = 0;
static DWORD g_hkPadD129 = 0;
static DWORD g_hkPadD130 = 0;
static DWORD g_hkPadD131 = 0;
static DWORD g_hkPadD132 = 0;
static DWORD g_hkPadD133 = 0;
static DWORD g_hkPadD134 = 0;
static DWORD g_hkPadD135 = 0;
DWORD g_hookSavedRendererCameraX = 0; // 0x1015094c
DWORD g_hookSavedRendererCameraY = 0; // 0x10150950
DWORD g_hookSavedRendererCameraZ = 0; // 0x10150954
WORD g_hookTrailerId = 0; // 0x10150958
CRemotePlayer* g_hookSurfingRemote = 0; // 0x1015095c
DWORD g_hookPickupBackend = 0; // 0x10150960
CVehiclePool* g_hookTrailerPool = 0; // 0x10150964
CVector g_hookAimRayTarget = {0}; // 0x10150968
DWORD g_hookVehicleAimCamera = 0; // 0x10150974
DWORD g_hookVehicleProcess = 0; // 0x10150978
DWORD g_hookCapture0018E814 = 0; // 0x1015097c
DWORD g_hookCameraTargetSourceOut = 0; // 0x10150980
CVehicle* g_hookEnterVehicle = 0; // 0x10150984
static DWORD g_hkPadD136 = 0;
CRemotePlayer* g_hookFaultRemotePlayer = 0; // 0x1015098c
CMatrix g_hookBulletInverseMatrix = {0}; // 0x10150990
CVehicle* g_hookExitVehicle = 0; // 0x101509d0
DWORD g_hookCapture0018E86C = 0; // 0x101509d4
static DWORD g_hkPadD137 = 0;
DWORD g_hookCameraTargetOriginY = 0; // 0x101509dc
CMatrix g_hookAimOffsetMatrix = {0}; // 0x101509e0
DWORD g_hookVehicleSetClumpCaller = 0; // 0x10150a20
static DWORD g_hkPadD138 = 0;
DWORD g_hookPedControlField540 = 0; // 0x10150a28
static DWORD g_hkPadD139 = 0;
DWORD g_hookSpeechContext = 0; // 0x10150a30
DWORD g_hookVehicleLeanTarget = 0; // 0x10150a34
DWORD g_hookControlVehicle = 0; // 0x10150a38
DWORD g_hookCapture0018E8D4 = 0; // 0x10150a3c
static DWORD g_hkPadD140 = 0;
static DWORD g_hkPadD141 = 0;
DWORD g_hookSavedMatrix[16] = {0}; // 0x10150a48
static DWORD g_hkPadD142 = 0;
DWORD g_hookCameraTargetDestinationOut = 0; // 0x10150a8c
DWORD g_hookSpeechFrontEnd = 0; // 0x10150a90
DWORD g_hookCapture0018E92C = 0; // 0x10150a94
static DWORD g_hkPadD143 = 0;
DWORD g_hookVehicleKeys = 0; // 0x10150a9c
BYTE g_hookVehicleStatus = 0; // 0x10150aa0
static BYTE g_hkPadB144 = 0;
static BYTE g_hkPadB145 = 0;
static BYTE g_hkPadB146 = 0;
static DWORD g_hkPadD147 = 0;
static DWORD g_hkPadD148 = 0;
static DWORD g_hkPadD149 = 0;
static DWORD g_hkPadD150 = 0;
static DWORD g_hkPadD151 = 0;
static DWORD g_hkPadD152 = 0;
static DWORD g_hkPadD153 = 0;
static DWORD g_hkPadD154 = 0;
static DWORD g_hkPadD155 = 0;
static DWORD g_hkPadD156 = 0;
static DWORD g_hkPadD157 = 0;
static DWORD g_hkPadD158 = 0;
static DWORD g_hkPadD159 = 0;
static DWORD g_hkPadD160 = 0;
static DWORD g_hkPadD161 = 0;
static DWORD g_hkPadD162 = 0;
static DWORD g_hkPadD163 = 0;
static DWORD g_hkPadD164 = 0;
static DWORD g_hkPadD165 = 0;
static DWORD g_hkPadD166 = 0;
static DWORD g_hkPadD167 = 0;
static DWORD g_hkPadD168 = 0;
static DWORD g_hkPadD169 = 0;
static DWORD g_hkPadD170 = 0;
static DWORD g_hkPadD171 = 0;
static DWORD g_hkPadD172 = 0;
static DWORD g_hkPadD173 = 0;
static DWORD g_hkPadD174 = 0;
static DWORD g_hkPadD175 = 0;
static DWORD g_hkPadD176 = 0;
static DWORD g_hkPadD177 = 0;
static DWORD g_hkPadD178 = 0;
static DWORD g_hkPadD179 = 0;
static DWORD g_hkPadD180 = 0;
static DWORD g_hkPadD181 = 0;
static DWORD g_hkPadD182 = 0;
static DWORD g_hkPadD183 = 0;
static DWORD g_hkPadD184 = 0;
static DWORD g_hkPadD185 = 0;
static DWORD g_hkPadD186 = 0;
static DWORD g_hkPadD187 = 0;
static DWORD g_hkPadD188 = 0;
static DWORD g_hkPadD189 = 0;
static DWORD g_hkPadD190 = 0;
static DWORD g_hkPadD191 = 0;
static DWORD g_hkPadD192 = 0;
static DWORD g_hkPadD193 = 0;
static DWORD g_hkPadD194 = 0;
static DWORD g_hkPadD195 = 0;
static DWORD g_hkPadD196 = 0;
static DWORD g_hkPadD197 = 0;
static DWORD g_hkPadD198 = 0;
static DWORD g_hkPadD199 = 0;
static DWORD g_hkPadD200 = 0;
static DWORD g_hkPadD201 = 0;
static DWORD g_hkPadD202 = 0;
static DWORD g_hkPadD203 = 0;
static DWORD g_hkPadD204 = 0;
static DWORD g_hkPadD205 = 0;
static DWORD g_hkPadD206 = 0;
static DWORD g_hkPadD207 = 0;
static DWORD g_hkPadD208 = 0;
static DWORD g_hkPadD209 = 0;
static DWORD g_hkPadD210 = 0;
static DWORD g_hkPadD211 = 0;
CVector g_hookAimRayOrigin = {0}; // 0x10150ba8
static DWORD g_hkPadD212 = 0;
static DWORD g_hkPadD213 = 0;
DWORD g_hookVehicleVtable = 0; // 0x10150bbc
BYTE g_hookSavedCameraMode = 0; // 0x10150bc0
static BYTE g_hkPadB214 = 0;
static BYTE g_hkPadB215 = 0;
static BYTE g_hkPadB216 = 0;
static DWORD g_hkPadD217 = 0;
CMatrix g_hookBulletOrthoMatrix = {0}; // 0x10150bc8
DWORD g_hookCameraTargetOriginX = 0; // 0x10150c08
float g_hookSpeechProbability = 0;  // 0x10150c0c
DWORD g_hookDoorAnimationCaller = 0; // 0x10150c10
DWORD g_hookStreamingFileBuffer = 0; // 0x10150c14
DWORD g_hookCapture0018EAB0 = 0; // 0x10150c18
DWORD g_hookSavedSpeed[3] = {0}; // 0x10150c1c
GameEntityCollisionShape g_hookCollisionFirst = {0}; // 0x10150c28
static DWORD g_hkPadD218 = 0;
CMatrix g_hookMountedMatrix = {0}; // 0x10150c40
CLocalPlayer* g_hookEventLocalPlayer = 0; // 0x10150c80
DWORD g_hookCapture0018EB1C = 0; // 0x10150c84
DWORD g_hookVehicleLean = 0; // 0x10150c88
DWORD g_hookHornVehicle = 0; // 0x10150c8c
static DWORD g_hkPadD219 = 0;
DWORD g_hookRandomReturn = 0; // 0x10150c94
CMatrix g_hookExitMatrix = {0}; // 0x10150c98
DWORD g_hookCameraTargetOriginZ = 0; // 0x10150cd8
DWORD g_hookVehicleAimInternalAim = 0; // 0x10150cdc
DWORD g_hookCapture0018EB78 = 0; // 0x10150ce0
CVector g_hookAdjustedShotPoint = {0}; // 0x10150ce4
DWORD g_hookAnimationLocalClump = 0; // 0x10150cf0
DWORD g_hookCapture0018EB8C = 0; // 0x10150cf4
DWORD g_hookAnimationPed = 0; // 0x10150cf8
DWORD g_gamePreviewPed[488] = {0}; // 0x10150d00
DWORD g_hookCapture0018F338 = 0; // 0x101514a0
DWORD g_hookSpeechOverrideSilence = 0; // 0x101514a4
DWORD g_hookSpeechStartDelay = 0; // 0x101514a8
DWORD g_hookStreamingThirdStackWord = 0; // 0x101514ac
DWORD g_hookVisibilityDistanceOut = 0; // 0x101514b0
DWORD g_hookCapture0018F34C = 0; // 0x101514b4
DWORD g_hookCapture0018F350 = 0; // 0x101514b8
DWORD g_hookCapture0018F354 = 0; // 0x101514bc
DWORD g_hookCapture0018F358 = 0; // 0x101514c0
DWORD g_hookVehicleAimCaller = 0; // 0x101514c4
DWORD g_hookCameraTargetRange = 0; // 0x101514c8
DWORD g_hookCapture0018F364 = 0; // 0x101514cc
DWORD g_hookCapture0018F368 = 0; // 0x101514d0
static DWORD g_hkPadD220 = 0;
static DWORD g_hkPadD221 = 0;
static DWORD g_hkPadD222 = 0;
CPlayerPool* g_hookFaultPlayerPool = 0; // 0x101514e0
DWORD g_hookGunTaskResult = 0; // 0x101514e4
DWORD g_hookVehicleAimVehicle = 0; // 0x101514e8
char g_gameFrameNodeError[256] = {0}; // 0x101514f0
static DWORD g_hkPadD223 = 0;
DWORD g_hookRemoteSkillTask = 0; // 0x101515f4
DWORD g_hookStreamingModelId = 0; // 0x101515f8
static DWORD g_hkPadD224 = 0;
DWORD g_gameVersionAddressA = 0; // 0x10151600
DWORD g_gameVersionAddressB = 0; // 0x10151604
static DWORD g_hkPadD225 = 0;
DWORD g_pedVehicleEntryFlag = 0; // 0x1015160c
DWORD g_hookIgnoreNextExit = 0; // 0x10151610
BYTE g_hookSavedPlayer = 0; // 0x10151614
DWORD g_hookCameraPed = 0; // 0x10151618
BYTE g_hookPlayerIndex = 0; // 0x1015161c
static BYTE g_hkPadB226 = 0;
static BYTE g_hkPadB227 = 0;
static BYTE g_hkPadB228 = 0;
static DWORD g_hkPadD229 = 0;
static DWORD g_hkPadD230 = 0;
DWORD g_hookPedControlThis = 0; // 0x10151628
DWORD g_hookAnimationReturn = 0; // 0x1015162c
DWORD g_hookRadarIndex = 0; // 0x10151630
DWORD g_hookCheatFunction = 0; // 0x10151634
DWORD g_hookGate18F4D0 = 0; // 0x10151638
static DWORD g_hkPadD231 = 0;
static DWORD g_hkPadD232 = 0;
static DWORD g_hkPadD233 = 0;
static DWORD g_hkPadD234 = 0;
static DWORD g_hkPadD235 = 0;
static DWORD g_hkPadD236 = 0;
DWORD g_hookAnimationType = 0; // 0x10151654
DWORD g_hookQueuedAnimationGroup = 0; // 0x10151658
DWORD g_hookQueuedAnimationId = 0; // 0x1015165c
DWORD g_hookQueuedAnimationBlend = 0; // 0x10151660
static DWORD g_hkPadD237 = 0;
static DWORD g_hkPadD238 = 0;
DWORD g_hookHudScaleX = 0; // 0x1015166c
DWORD g_hookHudScaleY = 0; // 0x10151670
float g_hookHudWidth = 0.0f; // 0x10151674
float g_hookHudHeight = 0.0f; // 0x10151678
BYTE g_hookHudAspectActive = 0; // 0x1015167c
BYTE g_hookCameraHudPrepared = 0; // 0x1015167d
static BYTE g_hkPadB239 = 0;
static BYTE g_hkPadB240 = 0;
static DWORD g_hkPadD241 = 0;
DWORD g_hookWeaponResult = 0; // 0x10151684
DWORD g_hookRestoreSkills = 0; // 0x10151688
DWORD g_hookLocalPedControl = 0; // 0x1015168c
DWORD g_hookRestoreKeys = 0; // 0x10151690
DWORD g_hookHornArgument = 0; // 0x10151694
DWORD g_hookHornThis = 0; // 0x10151698
BYTE g_hookHornStatus = 0; // 0x1015169c
DWORD g_hookDamageResponse = 0; // 0x101516a0
DWORD g_hookDamagePed = 0; // 0x101516a4
DWORD g_hookRenderEsi = 0; // 0x101516a8
DWORD g_hookRenderEbx = 0; // 0x101516ac
DWORD g_hookAnimationGroup = 0; // 0x101516b0
DWORD g_hookAnimationId = 0; // 0x101516b4
DWORD g_hookAnimationBlend = 0; // 0x101516b8
static DWORD g_hkPadD242 = 0;
DWORD g_hookCapture0018F558 = 0; // 0x101516c0
DWORD g_hookResolvedAnimationKey = 0; // 0x101516c4
DWORD g_hookCachedBuffer = 0; // 0x101516c8
void* g_devicePlateTexture = 0; // 0x101516cc
DWORD g_hookFreedBuffer = 0; // 0x101516d0
DWORD g_gameHookFarClipReturn = 0; // 0x101516d4
DWORD g_hookSavedEsi = 0; // 0x101516d8
DWORD g_hookMaterialBackend = 0; // 0x101516dc
CObject* g_hookObjectDrawWrapper = 0; // 0x101516e0
CPlayerPool* g_hookMaterialPlayerPool = 0; // 0x101516e4
DWORD g_hookMaterialReturn = 0; // 0x101516e8
WORD g_clientCrashLastRenderedObject = 0; // 0x101516ec
static BYTE g_hkPadB243 = 0;
static BYTE g_hkPadB244 = 0;
static DWORD g_hkPadD245 = 0;
static DWORD g_hkPadD246 = 0;
static DWORD g_hkPadD247 = 0;
DWORD g_hookDoorAnimationPed = 0; // 0x101516fc
DWORD g_hookVehicleFlagGameVehicle = 0; // 0x10151700
DWORD g_hookVehicleFlagPool = 0; // 0x10151704
DWORD g_hookVehicleFlagWrapper = 0; // 0x10151708
DWORD g_hookSurfingIndex = 0; // 0x1015170c
CVector g_hookPassengerCameraPosition = {0}; // 0x10151710
DWORD g_hookMarker = 0; // 0x1015171c
DWORD g_hookMarkerArgument = 0; // 0x10151720
DWORD g_hookSuppressAllMarkers = 0; // 0x10151724
static DWORD g_hkPadD248 = 0;
DWORD g_hookRenderReturn = 0; // 0x1015172c
DWORD g_hookCapturedObject = 0; // 0x10151730
DWORD g_hookRenderObject = 0; // 0x10151734
static DWORD g_hkPadD249 = 0;
DWORD g_hookSavedFontA = 0; // 0x1015173c
DWORD g_hookSavedFontB = 0; // 0x10151740
DWORD g_vehicleDetachingTrailer = 0; // 0x10151744
CVehicle* g_hookTrailerVehicle = 0; // 0x10151748
DWORD g_hookCapture0018F5E4 = 0; // 0x1015174c
static DWORD g_hkPadD250 = 0;
static DWORD g_hkPadD251 = 0;
static DWORD g_hkPadD252 = 0;
static DWORD g_hkPadD253 = 0;
DWORD g_hookObjectBackend = 0; // 0x10151760
CObject* g_hookObjectRotationWrapper = 0; // 0x10151764
DWORD g_hookObjectSavedStack = 0; // 0x10151768
DWORD g_hookObjectResult = 0; // 0x1015176c
DWORD g_hookVisibilityOverrideEntity = 0; // 0x10151770
DWORD g_hookVisibilityEntity = 0; // 0x10151774
DWORD g_hookVisibilityResult = 0; // 0x10151778
CObjectPool* g_hookObjectDrawPool = 0; // 0x1015177c
DWORD g_hookObjectDrawBackend = 0; // 0x10151780
static DWORD g_hkPadD254 = 0;
static DWORD g_hkPadD255 = 0;
CPlayerPool* g_hookDamagePlayerPool = 0; // 0x1015178c
DWORD g_hookVehicleDamageAttacker = 0; // 0x10151790
DWORD g_hookVehicleDamageReceiver = 0; // 0x10151794
DWORD g_hookVehicleDamageWord = 0; // 0x10151798
DWORD g_hookVehicleDamageBlocked = 0; // 0x1015179c
DWORD g_hookVehicleDamageReturn = 0; // 0x101517a0
DWORD g_hookPedQueryThis = 0; // 0x101517a4
DWORD g_hookPedQueryPed = 0; // 0x101517a8
void* g_hookBulletHitEntity = 0; // 0x101517ac
DWORD g_hookShotLineResult = 0; // 0x101517b0
static DWORD g_hkPadD256 = 0;
static DWORD g_hkPadD257 = 0;
static DWORD g_hkPadD258 = 0;
DWORD g_hookGamepadInputThis = 0; // 0x101517c0
DWORD g_hookGamepadAimVector = 0; // 0x101517c4
DWORD g_hookGamepadAimThis = 0; // 0x101517c8
CPed* g_pedFiringContext = 0; // 0x101517cc
void* g_pedFiringData = 0; // 0x101517d0
DWORD g_hookShotArguments[8] = {0}; // 0x101517d4
BYTE g_hookCollisionResult = 0; // 0x101517f4
DWORD g_hookContactThis = 0; // 0x101517f8
DWORD g_hookContactOther = 0; // 0x101517fc
DWORD g_hookContactReturn = 0; // 0x10151800
DWORD g_hookSirenVehicle = 0; // 0x10151804
BYTE g_hookSirenResult = 0; // 0x10151808
DWORD g_hookSirenOnce = 0; // 0x1015180c
DWORD g_hookAudioSavedState = 0; // 0x10151810
DWORD g_hookAudioArgument0 = 0; // 0x10151814
DWORD g_hookAudioArgument1 = 0; // 0x10151818
bool g_gameCustomStreamRead = false; // 0x1015181c
void* g_gameStreamBuffer = 0; // 0x10151820
static DWORD g_hookVerticalLineReturn = 0; // 0x10151824



// 0x00113974
// 0x00113978
// 0x00113984

// R5 address to verify

// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// 0x0026eb3c
// R5 address to verify
// 0x00113a28
// 0x00113a34
// 0x00113994
// 0x0011399c
// 0x001139ac
// 0x001139a4
// 0x001139c8
// 0x001139d0
// 0x00113a00
// 0x00113a08
// 0x001139ec
// 0x00113a4c
// 0x00113a54
// 0x00113a5c
// 0x00113a68
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// 0x001516c8
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// GTA radar and crosshair layout values.
// 0x000ea700
// R5 address to verify
// R5 address to verify
// 0x0026ebe0
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// 0x0011397c
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// g_hookCollisionBoundHigh defined in debug.cpp
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// 0x000ea634
// g_hookTrainExitOffset defined in model_preview.cpp
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// 0x000ecad4
// 0x000ecab4

// GTA CWeather::Update adapter. No native caller has been established.
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify

// R5 address to verify
__declspec(naked) void GameUpdateWeather()
{
    // clang-format off
    __asm {
        mov edx, 0x72b850
        call edx
        ret
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookValidateCustomModelIndex()
{
    // clang-format off
    __asm {
        cmp ebp,0
        jl custom_model_negative
        push esi
        push edi
        lea edi,[ebp+ebp*4]
        mov eax,0x4087f0
        jmp eax
    custom_model_negative:
        pop ebp
        pop ebx
        ret
    }
    // clang-format on
}

// 0x000a6ff0
void GameInstallModelInfoHook()
{
    GameInstallHook(0x4087ea, (DWORD)GameHookValidateCustomModelIndex, 0x4087d7, g_gameCustomModelHookJump, 6);
}

// 0x000a7010
void GameInstallShotHooks()
{
    GameWriteProtectedRelativeBranch(0x742495, (DWORD)GameHookProcessShotLineOfSight, 0xe8);
    GameWriteProtectedRelativeBranch(0x7424ec, (DWORD)GameHookProcessShotLineOfSight, 0xe8);
    GameWriteProtectedRelativeBranch(0x742548, (DWORD)GameHookProcessShotLineOfSight, 0xe8);
    GameWriteProtectedRelativeBranch(0x740721, (DWORD)GameProcessShotLineOfSight, 0xe8);
    GameWriteProtectedRelativeBranch(0x740b69, (DWORD)GameProcessShotLineOfSight, 0xe8);
    GameWriteProtectedRelativeBranch(0x736247, (DWORD)GameProcessShotLineOfSight, 0xe8);
    GameWriteProtectedRelativeBranch(0x7424cb, (DWORD)GameHookProcessShotLineOfSightSimple, 0xe8);
    GameWriteProtectedRelativeBranch(0x73ac4b, (DWORD)GameHookAdjustShotRayPoint, 0xe8);
}

// 0x000a6040
void GameInstallHook(DWORD address, DWORD function, DWORD storage, const BYTE* jumpCode, int size)
{
    DWORD oldProtect, ignored;
    VirtualProtect((void*)storage, 4, PAGE_EXECUTE_READWRITE, &oldProtect);
    *(DWORD*)storage = function;
    VirtualProtect((void*)storage, 4, oldProtect, &ignored);
    VirtualProtect((void*)address, size, PAGE_EXECUTE_READWRITE, &oldProtect);
    memcpy((void*)address, jumpCode, size);
    VirtualProtect((void*)address, size, oldProtect, &ignored);
}

// 0x000a60f0
void GamePrepareHooks()
{
    UnFuck((void*)0x53eb13, 4);
    *(DWORD*)0x0053eb13 = g_gameLoopAddress - 0x53eb17;
    GameWriteProtectedRelativeBranch(0x0058fc53, (DWORD)GameHookDrawScaledRadar, 0xe8);
    GameWriteProtectedRelativeBranch(0x0058fbbf, (DWORD)GameHookDrawScaledCrosshair, 0xe8);
    GameWriteProtectedRelativeBranch(0x0053c104, (DWORD)GameHookUpdateCameraOwner, 0xe8);
    GameWriteProtectedRelativeBranch(0x0053e981, (DWORD)GameHookProcessMultiplayerFrame, 0xe8);
    GameWriteProtectedDword(0x0086d1b0, (DWORD)GameHookOverrideFogDuringRender);
    GameWriteProtectedDword(0x0086c0f0, (DWORD)GameHookOverrideFogDuringRender);
    GameWriteProtectedDword(0x0086c168, (DWORD)GameHookOverrideFogDuringRender);
    GameWriteProtectedDword(0x0086c248, (DWORD)GameHookOverrideFogDuringRender);
    GameWriteProtectedDword(0x0086c3a0, (DWORD)GameHookOverrideFogDuringRender);
    GameWriteProtectedRelativeBranch(0x0053e930, (DWORD)GameHookYieldBeforeWorldUpdate, 0xe8);
    return;
}

// 0x000a62e0
void GameInstallHooks()
{
    GamePrepareHooks();
    GameInstallHook(0x4d3aa0, (DWORD)GameHookAddPedAnimation, 0x4d3934, g_gameHookJump00151a10, 10);
    GameInstallHook(0x4d4610, (DWORD)GameHookBlendPedAnimation, 0x4d4609, g_gameHookJump00151a1c, 7);
    GameWriteProtectedDword(0x0086d190, (DWORD)GameHookProcessPedControl);
    GameWriteProtectedDword(0x0086c0d0, (DWORD)GameHookPreservePedTransform);
    GameWriteProtectedDword(0x0086d744, (DWORD)GameHookProcessRemoteGunTask);
    GameWriteProtectedRelativeBranch(0x007330a2, (DWORD)GameHookApplyRemoteWeaponSkills, 0xe8);
    GameWriteProtectedDword(0x0086d194, (DWORD)GameHookGuardPhysicalProcessCollision);
    GameWriteProtectedRelativeBranch(0x005689fd, (DWORD)GameHookUpdateSurfingAttachment, 0xe8);
    GameWriteProtectedRelativeBranch(0x0053ea03, (DWORD)GameHookPostProcessRemotePeds, 0xe8);
    GameWriteProtectedDword(0x00871148, (DWORD)GameHookProcessRemoteVehicleControl);
    GameWriteProtectedDword(0x008721c8, (DWORD)GameHookProcessRemoteVehicleControl);
    GameWriteProtectedDword(0x00871388, (DWORD)GameHookProcessRemoteVehicleControl);
    GameWriteProtectedDword(0x00871970, (DWORD)GameHookProcessRemoteVehicleControl);
    GameWriteProtectedDword(0x008716a8, (DWORD)GameHookProcessRemoteVehicleControl);
    GameWriteProtectedDword(0x00871550, (DWORD)GameHookProcessRemoteVehicleControl);
    GameWriteProtectedDword(0x00871800, (DWORD)GameHookProcessRemoteVehicleControl);
    GameWriteProtectedDword(0x00871b10, (DWORD)GameHookProcessRemoteVehicleControl);
    GameWriteProtectedDword(0x00872398, (DWORD)GameHookProcessRemoteVehicleControl);
    GameWriteProtectedDword(0x00871c50, (DWORD)GameHookProcessRemoteVehicleControl);
    GameWriteProtectedRelativeBranch(0x00501b1d, (DWORD)GameHookHandleVehicleHorn, 0xe8);
    GameWriteProtectedRelativeBranch(0x00501b42, (DWORD)GameHookHandleVehicleHorn, 0xe8);
    GameWriteProtectedRelativeBranch(0x00501fc2, (DWORD)GameHookHandleVehicleHorn, 0xe8);
    GameWriteProtectedRelativeBranch(0x00502067, (DWORD)GameHookHandleVehicleHorn, 0xe8);
    GameWriteProtectedRelativeBranch(0x005021ae, (DWORD)GameHookHandleVehicleHorn, 0xe8);
    GameWriteProtectedRelativeBranch(0x005869bf, (DWORD)GameHookDrawGangZones, 0xe8);
    GameWriteProtectedRelativeBranch(0x005759e4, (DWORD)GameHookDrawGangZones, 0xe8);
    GameWriteProtectedRelativeBranch(0x00609a4e, (DWORD)GameHookMarkRemotePedState, 0xe8);
    GameWriteProtectedRelativeBranch(0x004579c6, (DWORD)GameHookNotifyPickupCollected, 0xe9);
    GameWriteProtectedRelativeBranch(0x0073c252, (DWORD)GameHookSetLocalCameraFlags, 0xe9);
    GameWriteProtectedRelativeBranch(0x0073ace2, (DWORD)GameHookDisableSniperCameraShake, 0xe8);
    GameWriteProtectedRelativeBranch(0x006f8cf8, (DWORD)GameHookPreserveTrainSpeedOnDerailment, 0xe8);
    GameInstallHook(0x6402f0, (DWORD)GameHookNotifyVehicleEnter, 0x6919bb, g_gameHookJump0015197c, 7);
    GameInstallHook(0x63b8c0, (DWORD)GameHookNotifyVehicleExit, 0x63b8ba, g_gameHookJump00151984, 7);
    GameInstallHook(0x438576, (DWORD)GameHookDisableCheatProcessing, 0x4385aa, g_gameHookJump00151994, 7);
    GameInstallHook(0x584770, (DWORD)GameHookTranslateRadarColor, 0x584a79, g_gameHookJump0015198c, 7);
    GameInstallHook(0x53c900, (DWORD)GameHookDeferGameShutdown, 0x53c8f1, g_gameHookJump001519b0, 7);
    GameInstallHook(0x4b5ac0, (DWORD)GameHookNotifyPedDamage, 0x4b5abc, g_gameHookJump001519b8, 6);
    GameWriteProtectedRelativeBranch(0x004d41c0, (DWORD)GameHookGuardAnimationDecompression, 0xe9);
    GameWriteProtectedRelativeBranch(0x004e7427, (DWORD)GameHookGetPreviewPedBuffer, 0xe8);
    GameInstallHook(0x738f3a, (DWORD)GameHookGuardMissingRenderMaterial, 0x738b1b, g_gameHookJump001519e8, 6);
    GameInstallHook(0x738877, (DWORD)GameHookFilterRenderStateType, 0x73885b, g_gameHookJump001519f0, 6);
    GameInstallHook(0x6a0050, (DWORD)GameHookResolveMultiplayerMenuText, 0x6a0043, g_gameHookJump001519d4, 9);
    GameWriteProtectedRelativeBranch(0x006fded6, (DWORD)GameHookAllocateCachedRenderBuffer, 0xe8);
    if (g_gameVersion == 1)
    {
        GameInstallHook(0x7fb020, (DWORD)GameHookPreserveCachedRenderBuffer, 0x59c721, g_gameHookJump00151a34, 6);
        g_gameHookFarClipReturn = 0x7fb026;
    }
    else
    {
        GameInstallHook(0x7fb060, (DWORD)GameHookPreserveCachedRenderBuffer, 0x59c721, g_gameHookJump00151a34, 6);
        g_gameHookFarClipReturn = 0x7fb066;
    }
    GameWriteProtectedRelativeBranch(0x006d0e7e, (DWORD)GameHookCaptureRenderEsi, 0xe8);
    GameWriteProtectedDword(0x00866fa8, (DWORD)GameHookApplyCustomObjectMaterials);
    GameWriteProtectedRelativeBranch(0x00586c0a, (DWORD)GameHookGetContextPlayerSpeed, 0xe8);
    GameInstallHook(0x538090, (DWORD)GameHookSuppressWorldMarker, 0x538084, g_gameHookJump00151a3c, 7);
    GameWriteProtectedRelativeBranch(0x00718599, (DWORD)GameHookAdjustFontScale, 0xe8);
    GameWriteProtectedDword(0x00866f7c, (DWORD)GameHookPatchRenderCallback);
    GameWriteProtectedDword(0x00866f80, (DWORD)GameHookRenderCustomObjects);
    GameWriteProtectedDword(0x008585e8, (DWORD)GameHookRenderCustomObjects);
    GameWriteProtectedDword(0x00871218, (DWORD)GameHookHandleVehicleTowLink);
    GameWriteProtectedDword(0x00871778, (DWORD)GameHookHandleVehicleTowLink);
    GameWriteProtectedDword(0x008718d0, (DWORD)GameHookHandleVehicleTowLink);
    GameWriteProtectedDword(0x00871a40, (DWORD)GameHookHandleVehicleTowLink);
    GameWriteProtectedDword(0x00871be0, (DWORD)GameHookHandleVehicleTowLink);
    GameWriteProtectedRelativeBranch(0x005648d3, (DWORD)GameHookUpdateAttachedObjectRotation, 0xe8);
    GameWriteProtectedRelativeBranch(0x0053dfdd, (DWORD)GameHookRenderMultiplayerObjects, 0xe8);
    GameWriteProtectedRelativeBranch(0x0053e019, (DWORD)GameHookRenderLateMultiplayerObjects, 0xe8);
    GameInstallHook(0x5534b0, (DWORD)GameHookFilterObjectRenderList, 0x5534a6, g_gameHookJump00151a44, 9);
    GameWriteProtectedRelativeBranch(0x005342f9, (DWORD)GameHookGuardNullVehicleArgument, 0xe8);
    GameInstallHook(0x4b35a0, (DWORD)GameHookResolvePedPlayerContext, 0x4b3433, g_gameHookJump00151a50, 6);
    GameWriteProtectedRelativeBranch(0x0041b02e, (DWORD)GameHookTestMultiplayerCollisionShapes, 0xe8);
    GameWriteProtectedRelativeBranch(0x0041af80, (DWORD)GameHookFilterCollisionTest, 0xe8);
    GameWriteProtectedRelativeBranch(0x0041ab78, (DWORD)GameHookFilterCameraIgnoredObject, 0xe8);
    GameWriteProtectedDword(0x00871178, (DWORD)GameHookFilterAutomobileCollision);
    GameWriteProtectedDword(0x008716d8, (DWORD)GameHookFilterAutomobileCollision);
    GameWriteProtectedDword(0x008719a0, (DWORD)GameHookFilterAutomobileCollision);
    GameWriteProtectedDword(0x00871b40, (DWORD)GameHookFilterAutomobileCollision);
    GameWriteProtectedDword(0x008713b8, (DWORD)GameHookFilterBikeCollision);
    GameWriteProtectedDword(0x00871580, (DWORD)GameHookFilterBikeCollision);
    GameWriteProtectedDword(0x00871830, (DWORD)GameHookFilterBoatCollision);
    GameWriteProtectedDword(0x008721f8, (DWORD)GameHookFilterPhysicalEntityCollision);
    GameWriteProtectedRelativeBranch(0x006e0954, (DWORD)GameHookOverrideVehicleSiren, 0xe8);
    GameWriteProtectedRelativeBranch(0x006b2bcb, (DWORD)GameHookOverrideVehicleSiren, 0xe8);
    GameWriteProtectedRelativeBranch(0x004f77da, (DWORD)GameHookOverrideVehicleSiren, 0xe8);
    GameWriteProtectedDword(0x00872a74, (DWORD)GameHookOverrideVehicleAudioState);
    GameInstallHook(0x5674e0, (DWORD)GameHookOverrideVerticalLineCollisionFlags, 0x5674db, g_gameHookJump00151a68, 6);
    return;
}

// Yield before entering the original game update routine.
// R5 address to verify
__declspec(naked) void GameHookYieldBeforeWorldUpdate()
{
    // clang-format off
    __asm { push 1
        call dword ptr [Sleep]
        mov edx,0x561a80
        jmp edx }
    // clang-format on
}
// 0x000a23f0
// Unreferenced in R5 (kept by /OPT:NOREF): drops a 0x190-byte frame and returns.
__declspec(naked) void GameHookReturnDropFrame190()
{
    // clang-format off
    __asm { add esp,0x190
        ret }
    // clang-format on
}
// The original argument remains on the caller's stack; Get consumes its copy.
// R5 address to verify
__declspec(naked) void GameHookTranslateRadarColor()
{
    // clang-format off
    __asm { mov eax,[esp+4]
        mov g_hookRadarIndex,eax
        mov eax,g_hookRadarIndex
        push eax
        call PlayerColors::Get
        ret }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookDisableCheatProcessing()
{
    // clang-format off
    __asm { mov g_hookCheatFunction,eax
        pushad
        mov edx,0x96918c
        mov byte ptr [edx],1
        popad
        mov edx,0x438581
        cmp eax,0
        jmp edx }
    // clang-format on
}
// clang-format off
// Intentional native one-RET callback, not a replacement for an unknown body.
// R5 address to verify
__declspec(naked) void GameHookDisableSniperCameraShake() { __asm ret }
// clang-format on
// R5 address to verify
__declspec(naked) void GameHookSetLocalCameraFlags()
{
    // clang-format off
    __asm { mov ebx,[esp+8]
        mov g_hookCameraPed,ebx
        pushad
        call GameFindLocalPed
        cmp g_hookCameraPed,eax
        jne original
        // mov byte ptr [0xc8a7c0],1 (default DS segment).
        _emit 0xc6
        _emit 0x05
        _emit 0xc0
        _emit 0xa7
        _emit 0xc8
        _emit 0x00
        _emit 0x01
        // mov byte ptr [0xc8a7c1],1 (default DS segment).
        _emit 0xc6
        _emit 0x05
        _emit 0xc1
        _emit 0xa7
        _emit 0xc8
        _emit 0x00
        _emit 0x01
    original:
        popad
        mov ebx,0x73c260
        jmp ebx }
    // clang-format on
}
// Preserve the sign bit while replacing the remaining float bits by 1.0f.
// R5 address to verify
__declspec(naked) void GameHookPreserveTrainSpeedOnDerailment()
{
    // clang-format off
    __asm { mov eax,[esi+0x5a4]
        and eax,0x80000000
        or eax,0x3f800000
        mov [esi+0x5a4],eax
        ret }
    // clang-format on
}
// The non-null branch continues after GTA's original PUSH EDI prologue.
// 0x000a3dc0
__declspec(naked) void GameHookGuardAnimationDecompression()
{
    // clang-format off
    __asm { push edi
        mov edi,[esp+8]
        test edi,edi
        jz missing
        mov eax,0x4d41c5
        jmp eax
    missing:
        pop edi
        ret }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookGuardMissingRenderMaterial()
{
    // clang-format off
    __asm { mov g_hookRenderEsi,esi
        mov g_hookRenderEbx,ebx
        pushad
        mov eax,g_hookRenderEbx
        mov ecx,[eax+4]
        test ecx,ecx
        jnz present
        push g_hookRenderEsi
        mov eax,0x739a40
        call eax
        add esp,4
        popad
        mov dl,0xff
        jmp resume
    present:
        popad
        mov ecx,[ebx+4]
        mov dl,[ecx+0x36]
    resume:
        push 0x738f40
        ret }
    // clang-format on
}
// EBP is an incoming GTA frame pointer, not a compiler-owned C++ frame.
// R5 address to verify
__declspec(naked) void GameHookFilterRenderStateType()
{
    // clang-format off
    __asm { cmp dword ptr ds:[esi-0x20],0x27
        mov edi,ss:[ebp]
        jne fallback
        mov eax,[esp]
        cmp ds:[esi-0x1c],eax
        jne fallback
        mov eax,0x738880
        jmp eax
    fallback:
        mov eax,0x7388db
        jmp eax }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookGuardPhysicalProcessCollision()
{
    // clang-format off
    __asm { test ecx,ecx
        jnz present
        ret
    present:
        mov eax,[ecx+0x1c]
        shr eax,31
        cmp eax,1
        jne original
        ret
    original:
        mov edx,0x54dfb0
        jmp edx }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookPreserveCachedRenderBuffer()
{
    // clang-format off
    __asm { mov eax,[esp+4]
        mov g_hookFreedBuffer,eax
        pushad
        cmp g_hookKeepBuffer,0
        je original
        cmp g_hookCachedBuffer,0
        je original
        mov eax,g_hookFreedBuffer
        cmp eax,g_hookCachedBuffer
        jne original
        popad
        mov eax,1
        ret
    original:
        popad
        push esi
        mov esi,[esp+8]
        push esi
        mov edx,g_gameHookFarClipReturn
        jmp edx }
    // clang-format on
}
// Preserve the native sticky allocator selection and four POP EBX operations.
// R5 address to verify
__declspec(naked) void GameHookAllocateCachedRenderBuffer()
{
    // clang-format off
    __asm { mov eax,g_hookCachedBuffer
        test eax,eax
        jnz cached
        cmp g_gameVersion,1
        jne allocate
        mov g_hookAllocateFunction,0x7fb230
    allocate:
        push 0x604
        push 0x20
        push 0x10
        push 0x40
        mov ebx,g_hookAllocateFunction
        call ebx
        mov g_hookCachedBuffer,eax
        pop ebx
        pop ebx
        pop ebx
        pop ebx
    cached:
        mov eax,g_hookCachedBuffer
        ret }
    // clang-format on
}
// clang-format off
// R5 address to verify
__declspec(naked) void GameHookCaptureRenderEsi() { __asm { mov g_hookSavedEsi,esi
        ret } }
// clang-format on
// R5 address to verify
__declspec(naked) void GameHookPatchRenderCallback()
{
    // clang-format off
    __asm { mov eax,[esp]
        mov g_hookRenderReturn,eax
        pushad
        push 3
        push 0x4096aa
        call UnFuck
        mov eax,0x90909090
        mov ecx,0x4096aa
        mov word ptr [ecx],ax
        add esp,8
        mov byte ptr [ecx+2],al
        popad
        mov eax,0x533d30
        call eax
        pushad
        mov ax,word ptr g_hookRenderRestore
        mov edx,0x4096aa
        mov word ptr [edx],ax
        mov cl,byte ptr g_hookRenderRestore[2]
        mov byte ptr [edx+2],cl
        popad
        ret }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookAdjustFontScale()
{
    // clang-format off
    __asm { pushad
        push 4
        push 0x858ba4
        call UnFuck
        push 4
        push 0x858f84
        call UnFuck
        // mov eax,dword ptr [0x858ba4]
        _emit 0xa1
        _emit 0xa4
        _emit 0x8b
        _emit 0x85
        _emit 0x00
        mov g_hookSavedFontA,eax
        // mov ecx,dword ptr [0x858f84]
        _emit 0x8b
        _emit 0x0d
        _emit 0x84
        _emit 0x8f
        _emit 0x85
        _emit 0x00
        mov g_hookSavedFontB,ecx
        // mov dword ptr [0x858ba4],0x42200000
        _emit 0xc7
        _emit 0x05
        _emit 0xa4
        _emit 0x8b
        _emit 0x85
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0x20
        _emit 0x42
        add esp,16
        // mov dword ptr [0x858f84],0x42480000
        _emit 0xc7
        _emit 0x05
        _emit 0x84
        _emit 0x8f
        _emit 0x85
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0x48
        _emit 0x42
        popad
        mov eax,0x717d30
        call eax
        pushad
        mov edx,g_hookSavedFontA
        // mov dword ptr [0x858ba4],edx
        _emit 0x89
        _emit 0x15
        _emit 0xa4
        _emit 0x8b
        _emit 0x85
        _emit 0x00
        mov eax,g_hookSavedFontB
        // mov dword ptr [0x858f84],eax
        _emit 0xa3
        _emit 0x84
        _emit 0x8f
        _emit 0x85
        _emit 0x00
        popad
        ret }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookGuardNullVehicleArgument()
{
    // clang-format off
    __asm { mov eax,[esp+4]
        test eax,eax
        jz missing
        mov eax,0x6ff350
        jmp eax
    missing:
        ret }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookFilterCameraIgnoredObject()
{
    // clang-format off
    __asm { mov eax,[esp+4]
        test eax,eax
        jz skip
        mov ecx,[eax+0xfc]
        cmp ecx,0
        jne skip
        mov edx,0x563f40
        jmp edx
    skip:
        mov eax,1
        ret }
    // clang-format on
}
// Keep the original collision flags for checkpoint placement.
// 0x000a5fc0 (0.3.7-R5)

__declspec(naked) void GameHookOverrideVerticalLineCollisionFlags()
{
    // clang-format off
    __asm {
        mov eax,[esp]
        mov g_hookVerticalLineReturn,eax
        cmp eax,0x59e8f9
        je original
        mov eax,[esp+0x14]
        test eax,eax
        jz original
        mov byte ptr [esp+0x20],1
    original:
        sub esp,0x2c
        mov eax,0x407c37
        jmp eax }
    // clang-format on
}

// Unreferenced in R5 (kept by /OPT:NOREF). GTA SA virtual address: CPools::Initialise 550F10.
// 0x000a5ff0
void GameInitialisePools()
{
    // clang-format off
    __asm {
        mov edx,0x550f10
        call edx
    }
    // clang-format on
}

// The comparison and repeated division retain x87 precision until the final
// float store. A rounded float ratio changes the native 16:10 boundary.
// 0x000a2400
void GamePrepareHudDraw()
{
    if (!g_hookHudAspectFix)
        return;

    g_hookHudScaleX = *(DWORD*)0x859520;
    g_hookHudScaleY = *(DWORD*)0x859524;
    g_hookHudWidth = (float)*(int*)0xc17044;
    g_hookHudHeight = (float)*(int*)0xc17048;
    if (*(volatile int*)0xc17044 <= 0 || *(volatile int*)0xc17048 <= 0)
        return;

    if (g_hookHudWidth / g_hookHudHeight >= 1.6f)
    {
        *g_hookHudWidthSetting = 0x42a40000;
        *g_hookHudHeightSetting = 0x42c00000;
        *(DWORD*)0x859524 = 0x3b1e98dd;
        *(float*)0x859520 = 0.00221999991f / (g_hookHudWidth / g_hookHudHeight);
        g_hookHudAspectActive = 1;
    }
    else
    {
        *g_hookHudWidthSetting = 0x42980000;
        *g_hookHudHeightSetting = 0x42bc0000;
    }
}

// 0x000a2500
__declspec(naked) void GameHookDrawScaledRadar()
{
    // clang-format off
    __asm {
        pushad
        call GamePrepareHudDraw
        popad
        mov edx,0x58a330
        call edx
        pushad
    }
    // clang-format on
    if (g_hookHudAspectActive == 1)
    {
        *(DWORD*)0x859520 = g_hookHudScaleX;
        *(DWORD*)0x859524 = g_hookHudScaleY;
        *g_hookHudWidthSetting = 0x42980000;
        *g_hookHudHeightSetting = 0x42bc0000;
        g_hookHudAspectActive = 0;
    }
    __asm popad
    __asm ret
}

// R5 address to verify
__declspec(naked) void GameHookPreservePedTransform()
{
    // clang-format off
    __asm {
        mov g_hookCameraPed,ecx
        pushad
        mov ecx,g_hookCameraPed
        mov edx,ecx
        mov g_hookCollisionPed,edx
        mov eax,[ecx+0x40]
        xor ebx,ebx
        test eax,0x40000
        jz save
        test eax,0x800000
        jz save
        test eax,0x200000
        jz save
        mov [ecx+0x44],ebx
        mov eax,g_hookCollisionPed
        mov [eax+0x48],ebx
        mov edx,g_hookCollisionPed
    save:
        mov esi,[edx+0x14]
        cmp esi,ebx
        jz original
        mov ecx,16
        mov edi,offset g_hookSavedMatrix
        rep movsd
        mov ecx,[edx+0x44]
        mov g_hookSavedSpeed[0],ecx
        mov eax,[edx+0x48]
        mov g_hookSavedSpeed[4],eax
        mov ecx,[edx+0x4c]
        mov g_hookSavedSpeed[8],ecx
    original:
        mov ecx,g_hookCameraPed
        mov edx,0x5ddbf0
        call edx
        mov ecx,g_hookCollisionPed
        mov eax,[ecx+0x40]
        test eax,0x40000
        jz done
        test eax,0x800000
        jz done
        test eax,0x200000
        jz done
        mov eax,[ecx+0x14]
        cmp eax,ebx
        jz zero_speed
        mov edx,g_hookSavedMatrix[48]
        mov [eax+0x30],edx
        mov eax,g_hookCollisionPed
        mov ecx,[eax+0x14]
        mov edx,g_hookSavedMatrix[52]
        mov [ecx+0x34],edx
        mov eax,g_hookCollisionPed
        mov ecx,[eax+0x14]
        mov edx,g_hookSavedMatrix[56]
        mov [ecx+0x38],edx
        mov ecx,g_hookCollisionPed
    zero_speed:
        mov [ecx+0x44],ebx
        mov eax,g_hookCollisionPed
        mov [eax+0x48],ebx
    done:
        popad
        ret
    }
    // clang-format on
}
// Original thiscall consumes one stack argument and restores only the status
// byte it saved, leaving the GTA callee's other results intact.
// R5 address to verify
__declspec(naked) void GameHookHandleVehicleHorn()
{
    // clang-format off
    __asm {
        mov g_hookHornThis,ecx
        mov edx,[esp+4]
        mov g_hookHornArgument,edx
        mov eax,[edx+0x10]
        mov g_hookHornVehicle,eax
        mov eax,g_hookHornVehicle
        mov cl,[eax+0x36]
        mov g_hookHornStatus,cl
        mov ecx,[eax+0x460]
        test ecx,ecx
        jz non_player
        mov edx,[ecx+0x46c]
        test dh,1
        jz non_player
        mov byte ptr [eax+0x36],2
        jmp original
    non_player:
        mov byte ptr [eax+0x36],0x22
    original:
        push g_hookHornArgument
        mov ecx,g_hookHornThis
        mov edx,0x5002c0
        call edx
        mov edx,g_hookHornVehicle
        mov al,g_hookHornStatus
        mov [edx+0x36],al
        ret 4
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookOverrideFogDuringRender()
{
    // clang-format off
    __asm {
        pushad
        push 0
        call GameSetupD3DFog
        add esp,4
        popad
        mov edx,0x5e7680
        call edx
        pushad
        mov eax,g_hookFogEnabled
        test eax,eax
        jz disabled
        push 1
        jmp restore
    disabled:
        push 0
    restore:
        call GameSetupD3DFog
        add esp,4
        popad
        ret
    }
    // clang-format on
}

// 0x000a4160
__declspec(naked) void GameHookGetPreviewPedBuffer()
{
    // clang-format off
    __asm {
        mov eax,offset g_gamePreviewPed
        ret
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookAddPedAnimation()
{
    // clang-format off
    __asm {
        mov edx,[esp]
        mov g_hookAnimationReturn,edx
        mov edx,[esp+4]
        mov g_hookAnimationClump,edx
        mov edx,[esp+8]
        mov g_hookAnimationGroup,edx
        mov edx,[esp+12]
        mov g_hookAnimationId,edx
        pushad
        call GameFindLocalPed
        mov g_hookAnimationPed,eax
        cmp g_hookAnimationPed,0
        jz missing
        mov eax,g_hookAnimationPed
        mov ecx,[eax+0x18]
        mov g_hookAnimationLocalClump,ecx
        jmp test_clump
    missing:
        mov g_hookAnimationLocalClump,0
    test_clump:
        mov edx,g_hookAnimationClump
        cmp edx,g_hookAnimationLocalClump
        jne original
        cmp g_hookAnimationGroup,0
        jne queue
        cmp g_hookAnimationId,0xa0
        je original
    queue:
        mov g_hookAnimationType,1
        mov eax,g_hookAnimationGroup
        mov g_hookQueuedAnimationGroup,eax
        mov ecx,g_hookAnimationId
        mov g_hookQueuedAnimationId,ecx
    original:
        popad
        mov eax,[esp+12]
        mov edx,dword ptr ds:[0xb4ea34]
        jmp dword ptr [g_hookAnimationContinueA]
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookBlendPedAnimation()
{
    // clang-format off
    __asm {
        mov edx,[esp]
        mov g_hookAnimationReturn,edx
        mov edx,[esp+4]
        mov g_hookAnimationClump,edx
        mov edx,[esp+8]
        mov g_hookAnimationGroup,edx
        mov edx,[esp+12]
        mov g_hookAnimationId,edx
        mov edx,[esp+16]
        mov g_hookAnimationBlend,edx
        pushad
        call GameFindLocalPed
        mov g_hookAnimationPed,eax
        cmp g_hookAnimationPed,0
        jz missing
        mov eax,g_hookAnimationPed
        mov ecx,[eax+0x18]
        mov g_hookAnimationLocalClump,ecx
        jmp test_clump
    missing:
        mov g_hookAnimationLocalClump,0
    test_clump:
        mov edx,g_hookAnimationClump
        cmp edx,g_hookAnimationLocalClump
        jne original
        cmp g_hookAnimationGroup,0
        jne queue
        cmp g_hookAnimationId,0xa0
        je original
    queue:
        mov g_hookAnimationType,2
        mov eax,g_hookAnimationGroup
        mov g_hookQueuedAnimationGroup,eax
        mov ecx,g_hookAnimationId
        mov g_hookQueuedAnimationId,ecx
        mov edx,g_hookAnimationBlend
        mov g_hookQueuedAnimationBlend,edx
    original:
        popad
        sub esp,0x14
        mov ecx,[esp+0x18]
        jmp dword ptr [g_hookAnimationContinueB]
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookSuppressWorldMarker()
{
    // clang-format off
    __asm {
        mov eax,[esp+4]
        mov g_hookMarker,eax
        mov eax,[esp+8]
        mov g_hookMarkerArgument,eax
        pushad
        cmp g_hookMarker,0
        je override_all
        mov eax,g_hookMarker
        mov ecx,[eax+8]
        push ecx
        mov edx,g_hookMarker
        mov eax,[edx+4]
        push eax
        mov ecx,g_hookMarker
        mov edx,[ecx]
        push edx
        mov eax,g_hookMarker
        mov ecx,[eax+0x1c]
        push ecx
        call GameShouldSuppressMarker
        add esp,16
        test eax,eax
        je override_all
        mov edx,g_hookMarker
        mov dword ptr [edx+0x1c],0x4b64
    override_all:
        cmp g_hookSuppressAllMarkers,0
        je original
        mov eax,g_hookMarker
        mov dword ptr [eax+0x1c],0x4b64
    original:
        popad
        push -1
        push 0x83c931
        mov eax,0x538097
        jmp eax
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookRenderCustomObjects()
{
    // clang-format off
    __asm {
        mov eax,[esp]
        mov g_hookRenderReturn,eax
        mov g_hookRenderObject,ecx
        pushad
        mov eax,g_hookRenderObject
        movzx ecx,word ptr [eax+0x22]
        cmp ecx,0xe02
        je patch
        mov edx,g_hookRenderObject
        movzx eax,word ptr [edx+0x22]
        cmp eax,0xe9f
        je patch
        mov ecx,g_hookRenderObject
        movzx edx,word ptr [ecx+0x22]
        cmp edx,0x2314
        je patch
        mov eax,g_hookRenderObject
        movzx ecx,word ptr [eax+0x22]
        cmp ecx,0x2313
        jne original
    patch:
        push 5
        push 0x71791f
        call UnFuck
        add esp,8
        mov edx,0x90909090
        mov eax,0x71791f
        mov [eax],edx
        mov [eax+4],dl
        popad
        mov eax,0x534030
        call eax
        pushad
        mov ecx,0x71791f
        mov edx,dword ptr g_hookObjectRestore
        mov [ecx],edx
        mov al,byte ptr g_hookObjectRestore[4]
        mov [ecx+4],al
        popad
        ret
    original:
        popad
        mov eax,0x534030
        jmp eax
    }
    // clang-format on
}

// R5 address to verify

// Raw GTA entry ABIs: preserve live registers and native CALL/JMP/RET behavior.
// 0x000a2550
__declspec(naked) void GameHookDrawScaledCrosshair()
{
    // clang-format off
    __asm {
        pushad
        mov ecx,g_pGame
        test ecx,ecx
        mov g_hookCameraHudPrepared,0
        jz draw
        call CGame::GetPlayerPed
        test eax,eax
        jz draw
        mov ecx,g_pGame
        call CGame::GetPlayerPed
        mov al,[eax+0x2b0]
        test al,al
        jnz player_mode
        call AimStuff::GetCameraMode
        jmp check_mode
    player_mode:
        push eax
        call AimStuff::GetPlayerCameraMode
    check_mode:
        cmp al,0x35
        jne draw
        call GamePrepareHudDraw
        mov g_hookCameraHudPrepared,1
    draw:
        popad
        mov edx,0x58e020
        call edx
        pushad
    }
    // clang-format on
    if (g_hookCameraHudPrepared)
    {
        if (g_hookHudAspectActive == 1)
        {
            *(DWORD*)0x859520 = g_hookHudScaleX;
            *(DWORD*)0x859524 = g_hookHudScaleY;
            *g_hookHudWidthSetting = 0x42980000;
            *g_hookHudHeightSetting = 0x42bc0000;
            g_hookHudAspectActive = 0;
        }
        g_hookCameraHudPrepared = 0;
    }
    __asm popad
    __asm ret
}

// R5 address to verify
__declspec(naked) void GameHookPostProcessRemotePeds()
{
    // clang-format off
    __asm {
        mov edx,0x563430
        call edx
        pushad
        mov eax,g_pNetGame
        test eax,eax
        jz finish
        mov eax,[eax+0x3de]
        mov ecx,[eax+4]
        test ecx,ecx
        jz finish
        call CPlayerPool::ProcessPlayerPosesAndAccessories
    finish:
        popad
        ret
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookUpdateCameraOwner()
{
    // clang-format off
    __asm {
        pushad
        cmp g_pGame,0
        je continue_game
        mov ecx,g_pGame
        call CGame::GetCamera
        mov ecx,eax
        call CCamera::SetToOwner
    continue_game:
        popad
        mov eax,0x52b730
        jmp eax
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookOverrideVehicleAudioState()
{
    // clang-format off
    __asm {
        mov edx,[esp+4]
        mov g_hookAudioArgument0,edx
        mov edx,[esp+8]
        mov g_hookAudioArgument1,edx
        // mov eax,dword ptr [0xb72914]
        _emit 0xa1
        _emit 0x14
        _emit 0x29
        _emit 0xb7
        _emit 0x00
        mov g_hookAudioSavedState,eax
        mov eax,g_pGame
        test eax,eax
        jz play
        mov ecx,[eax]
        mov al,[ecx+4]
        test al,al
        jz play
        // mov dword ptr [0xb72914],1
        _emit 0xc7
        _emit 0x05
        _emit 0x14
        _emit 0x29
        _emit 0xb7
        _emit 0x00
        _emit 0x01
        _emit 0x00
        _emit 0x00
        _emit 0x00
    play:
        push g_hookAudioArgument1
        push g_hookAudioArgument0
        mov edx,0x505a00
        call edx
        mov edx,g_hookAudioSavedState
        // mov dword ptr [0xb72914],edx
        _emit 0x89
        _emit 0x15
        _emit 0x14
        _emit 0x29
        _emit 0xb7
        _emit 0x00
        ret 8
    }
    // clang-format on
}

// 0x0014ffac

// 0x000a2660
void GameHookProcessMultiplayerFrame()
{
    if (g_pGame)
        g_pGame->ProcessFrameLimiter();
    if (g_pNetGame && ((CNetGame*)g_pNetGame)->pools->objects)
    {
        __try
        {
            CObjectPool* processingPool = ((CNetGame*)g_pNetGame)->pools->objects;
            processingPool->Process();
        }
        __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s003"))
        {}
    }
    if (g_debugScriptObjects)
    {
        __try
        {
            g_debugScriptObjects->Process();
        }
        __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s003d"))
        {}
    }
    if (g_pNetGame && ((CNetGame*)g_pNetGame)->pools->vehicles)
        ((CNetGame*)g_pNetGame)->pools->vehicles->ConstructLicensePlates();
    if (g_pNetGame && ((CNetGame*)g_pNetGame)->pools->objects)
        ((CNetGame*)g_pNetGame)->pools->objects->ConstructMaterials();
    if (g_pChat)
        g_pChat->RenderToSurface();
    __try
    {
        // clang-format off
        _asm mov edx, 0x53bee0
        _asm call edx
        // clang-format on
    }
    __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s007"))
    {}
    if (g_pNetGame && ((CNetGame*)g_pNetGame)->pools->textDraws)
        ((CNetGame*)g_pNetGame)->pools->textDraws->PrepareModelPreviews();
}

using AimStuff::ApplyLocalAim;
using AimStuff::ApplyLocalCamera;
using AimStuff::ApplyLocalSkills;
using AimStuff::ApplyPlayerAim;
using AimStuff::ApplyPlayerCamera;
using AimStuff::ApplyPlayerSkills;
using AimStuff::GetPlayerCameraMode;
using AimStuff::UpdateAim;
using AimStuff::UpdateCamera;
using AimStuff::UpdateLocalSkills;
using KeyStuff::ApplyLocalKeys;
using KeyStuff::ApplyPlayerKeys;
using KeyStuff::GetInternalKeys;
using KeyStuff::UpdateKeys;
// Raw entry ABI: weapon ECX=ped; ped control ECX=this, [ESP+4]=ped;
// vehicle ECX=vehicle. Vehicle control preserves PUSHAD registers.

// R5 address to verify
BOOL __stdcall GameIsTrainVehicle(void* vehicle)
{
    if (vehicle)
    {
        g_gameVehicleModel = *(unsigned short*)((BYTE*)vehicle + 0x22);
        if (g_gameVehicleModel == 0x21a || g_gameVehicleModel == 0x23a || g_gameVehicleModel == 0x219 || g_gameVehicleModel == 0x239 || g_gameVehicleModel == 0x1c1)
            return TRUE;
    }
    return FALSE;
}

// 0x000b4860
BOOL __stdcall GameHasOccupiedLinkedVehicle(void* vehicle)
{
    if (!vehicle)
        return FALSE;
    BYTE* linked = *(BYTE**)((BYTE*)vehicle + 0x4c4);
    if (!linked)
        return FALSE;
    g_gameLinkedVehicle = (DWORD)linked;
    BYTE* driver = *(BYTE**)(linked + 0x460);
    return driver && (*(DWORD*)(driver + 0x46c) & 0x100) ? TRUE : FALSE;
}

// R5 address to verify
__declspec(naked) void GameHookApplyRemoteWeaponSkills()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookCameraPed],ecx
        mov eax,[g_hookCameraPed]
        mov ecx,dword ptr [g_clientCrashPedContext]
        mov [g_hookCollisionPed],eax
        mov dl,byte ptr [ecx]
        push eax
        mov byte ptr [g_hookSavedPlayer],dl
        call GameFindPlayerPedIndex
        mov ecx,dword ptr [g_hookCameraPed]
        test ecx,ecx
        mov [g_hookPlayerIndex],al
        jz branch_100a2b0c
        test al,al
        jz branch_100a2b0c
        mov al,[g_hookSavedPlayer]
        test al,al
        jnz branch_100a2b0c
        call UpdateLocalSkills
        movzx eax,byte ptr [g_hookPlayerIndex]
        push eax
        call ApplyPlayerSkills
        mov dword ptr [g_hookRestoreSkills],0x1
    branch_100a2b0c:
        mov ecx,dword ptr [g_hookCameraPed]
        movsx eax,byte ptr [ecx + 0x718]
        imul eax,eax,0x1c
        mov eax,dword ptr [eax + ecx*0x1 + 0x5a0]
        push eax
        mov edx,0x5e3b60
        call edx
        mov [g_hookWeaponResult],eax
        mov eax,[g_hookRestoreSkills]
        test eax,eax
        jz branch_100a2b48
        call ApplyLocalSkills
        mov dword ptr [g_hookRestoreSkills],0x0
    branch_100a2b48:
        mov eax,[g_hookWeaponResult]
        ret
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookProcessRemoteGunTask()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookPedControlThis],ecx
        mov eax,dword ptr [esp + 0x4]
        mov [g_hookCameraPed],eax
        mov eax,[g_clientCrashPedContext]
        mov edx,dword ptr [g_hookCameraPed]
        mov cl,byte ptr [eax]
        push edx
        mov byte ptr [g_hookSavedPlayer],cl
        call GameFindPlayerPedIndex
        mov ecx,dword ptr [g_hookCameraPed]
        test ecx,ecx
        mov [g_hookPlayerIndex],al
        jz branch_100a2ca4
        test al,al
        jz branch_100a2ca4
        mov al,[g_hookSavedPlayer]
        test al,al
        jnz branch_100a2ca4
        call UpdateKeys
        movzx eax,byte ptr [g_hookPlayerIndex]
        push eax
        call ApplyPlayerKeys
        mov ecx,dword ptr [g_aimInternalCameraMode]
        mov dl,byte ptr [ecx]
        xor eax,eax
        mov al,[g_hookPlayerIndex]
        add esp,0x4
        mov byte ptr [g_hookSavedCameraMode],dl
        push eax
        call GetPlayerCameraMode
        mov ecx,dword ptr [g_aimInternalCameraMode]
        mov byte ptr [ecx],al
        mov edx,dword ptr [g_hookCameraModeWord]
        mov ax,word ptr [edx]
        xor ecx,ecx
        mov cl,byte ptr [g_hookPlayerIndex]
        mov [g_hookSavedCameraModeWord],ax
        push ecx
        call GetPlayerCameraMode
        movzx dx,al
        mov eax,[g_hookCameraModeWord]
        mov word ptr [eax],dx
        mov eax,[g_hookCameraModeWord]
        cmp word ptr [eax],0x4
        jnz branch_100a2c11
        mov word ptr [eax],0x0
    branch_100a2c11:
        call UpdateCamera
        xor ecx,ecx
        mov cl,byte ptr [g_hookPlayerIndex]
        push ecx
        call ApplyPlayerCamera
        call UpdateAim
        movzx edx,byte ptr [g_hookPlayerIndex]
        push edx
        call ApplyPlayerAim
        call UpdateLocalSkills
        movzx eax,byte ptr [g_hookPlayerIndex]
        push eax
        call ApplyPlayerSkills
        mov ecx,dword ptr [g_clientCrashPedContext]
        mov dl,byte ptr [g_hookPlayerIndex]
        mov byte ptr [ecx],dl
        mov ecx,dword ptr [g_hookPedControlThis]
        push dword ptr [g_hookCameraPed]
        mov eax,0x624ed0
        call eax
        mov al,[g_hookSavedCameraMode]
        mov ecx,dword ptr [g_aimInternalCameraMode]
        mov byte ptr [ecx],al
        mov dx,word ptr [g_hookSavedCameraModeWord]
        mov eax,[g_hookCameraModeWord]
        mov word ptr [eax],dx
        call ApplyLocalSkills
        call ApplyLocalCamera
        mov ecx,dword ptr [g_clientCrashPedContext]
        mov byte ptr [ecx],0x0
        call ApplyLocalAim
        call ApplyLocalKeys
        jmp branch_100a2ccb
    branch_100a2ca4:
        mov dword ptr [g_hookLocalPedControl],0x1
        mov ecx,dword ptr [g_hookPedControlThis]
        push dword ptr [g_hookCameraPed]
        mov eax,0x624ed0
        call eax
        mov dword ptr [g_hookLocalPedControl],0x0
    branch_100a2ccb:
        ret 0x4
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookProcessRemoteVehicleControl()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookControlVehicle],ecx
        mov eax,dword ptr [ecx]
        mov [g_hookVehicleVtable],eax
        pushad
        mov eax,[g_hookVehicleVtable]
        cmp eax,0x871120
        mov edi,0x871680
        jnz branch_100a2e9e
        mov dword ptr [g_hookVehicleProcess],0x6b1880
        jmp branch_100a2f4a
    branch_100a2e9e:
        cmp eax,0x8721a0
        jnz branch_100a2eb4
        mov dword ptr [g_hookVehicleProcess],0x6f1770
        jmp branch_100a2f4a
    branch_100a2eb4:
        cmp eax,0x871360
        jnz branch_100a2eca
        mov dword ptr [g_hookVehicleProcess],0x6b9250
        jmp branch_100a2f4a
    branch_100a2eca:
        cmp eax,0x871948
        jnz branch_100a2edd
        mov dword ptr [g_hookVehicleProcess],0x6c9260
        jmp branch_100a2f4a
    branch_100a2edd:
        cmp eax,edi
        jnz branch_100a2eed
        mov dword ptr [g_hookVehicleProcess],0x6c7050
        jmp branch_100a2f4a
    branch_100a2eed:
        cmp eax,0x871528
        jnz branch_100a2f00
        mov dword ptr [g_hookVehicleProcess],0x6bfa30
        jmp branch_100a2f4a
    branch_100a2f00:
        cmp eax,0x8717d8
        jnz branch_100a2f13
        mov dword ptr [g_hookVehicleProcess],0x6c8250
        jmp branch_100a2f4a
    branch_100a2f13:
        cmp eax,0x871ae8
        jnz branch_100a2f26
        mov dword ptr [g_hookVehicleProcess],0x6cdcc0
        jmp branch_100a2f4a
    branch_100a2f26:
        cmp eax,0x872370
        jnz branch_100a2f39
        mov dword ptr [g_hookVehicleProcess],0x6f86a0
        jmp branch_100a2f4a
    branch_100a2f39:
        cmp eax,0x871c28
        jnz branch_100a2f4a
        mov dword ptr [g_hookVehicleProcess],0x6ced20
    branch_100a2f4a:
        // mov al, byte ptr [0x00b7cd74] (absolute accumulator load)
        _emit 0xa0
        _emit 0x74
        _emit 0xcd
        _emit 0xb7
        _emit 0x00
        mov ecx,dword ptr [g_hookControlVehicle]
        mov [g_hookSavedPlayer],al
        mov esi,dword ptr [ecx + 0x460]
        xor ebx,ebx
        cmp esi,ebx
        jz branch_100a3331
        cmp dword ptr [esi + 0x598],ebx
        jnz branch_100a327a
        call GameFindLocalPed
        cmp esi,eax
        jz branch_100a3274
        cmp byte ptr [g_hookSavedPlayer],bl
        jnz branch_100a3274
        push esi
        call GameFindPlayerPedIndex
        mov [g_hookPlayerIndex],al
        call UpdateKeys
        movzx ecx,byte ptr [g_hookPlayerIndex]
        push ecx
        call ApplyPlayerKeys
        mov edx,dword ptr [g_aimInternalCameraMode]
        mov al,byte ptr [edx]
        xor ecx,ecx
        mov cl,byte ptr [g_hookPlayerIndex]
        add esp,0x4
        mov [g_hookSavedCameraMode],al
        push ecx
        call GetPlayerCameraMode
        mov edx,dword ptr [g_aimInternalCameraMode]
        mov byte ptr [edx],al
        mov eax,[g_hookCameraModeWord]
        mov cx,word ptr [eax]
        xor edx,edx
        mov dl,byte ptr [g_hookPlayerIndex]
        mov word ptr [g_hookSavedCameraModeWord],cx
        push edx
        call GetPlayerCameraMode
        mov ecx,dword ptr [g_hookCameraModeWord]
        movzx ax,al
        mov word ptr [ecx],ax
        mov eax,[g_hookCameraModeWord]
        cmp word ptr [eax],0x4
        jnz branch_100a300a
        mov word ptr [eax],bx
    branch_100a300a:
        call UpdateAim
        movzx edx,byte ptr [g_hookPlayerIndex]
        push edx
        call ApplyPlayerAim
        mov eax,[g_hookControlVehicle]
        test byte ptr [eax + 0x428],0x10
        jnz branch_100a3063
        cmp dword ptr [g_hookVehicleVtable],edi
        jnz branch_100a3036
        or byte ptr [eax + 0x36],0x20
    branch_100a3036:
        call GetInternalKeys
        mov [g_hookVehicleKeys],eax
        mov word ptr [eax + 0x1c],bx
        mov eax,[g_hookVehicleKeys]
        mov word ptr [eax + 0x4c],bx
        mov ecx,dword ptr [g_hookVehicleKeys]
        mov word ptr [ecx + 0x20],bx
        mov edx,dword ptr [g_hookVehicleKeys]
        mov word ptr [edx + 0x50],bx
        jmp branch_100a3067
    branch_100a3063:
        and byte ptr [eax + 0x36],0xdf
    branch_100a3067:
        mov eax,[g_hookControlVehicle]
        mov ecx,dword ptr [eax + 0x648]
        mov dword ptr [g_hookVehicleLean],ecx
        mov edx,dword ptr [eax + 0x64c]
        mov eax,[g_clientCrashPedContext]
        mov dword ptr [g_hookVehicleLeanTarget],edx
        mov byte ptr [eax],bl
        mov ecx,dword ptr [g_hookControlVehicle]
        mov edx,dword ptr [ecx + 0x460]
        mov dword ptr [edx + 0x598],0x4
        mov eax,[g_hookControlVehicle]
        mov cl,byte ptr [eax + 0x36]
        mov byte ptr [g_hookVehicleStatus],cl
        mov byte ptr [eax + 0x36],0x1a
        mov edx,dword ptr [g_hookControlVehicle]
        lea ecx,[edx + 0x138]
        mov edx,0x502280
        call edx
        mov al,[g_hookVehicleStatus]
        mov edx,dword ptr [g_hookControlVehicle]
        mov byte ptr [edx + 0x36],al
        mov ecx,dword ptr [g_hookControlVehicle]
        mov edx,dword ptr [ecx + 0x460]
        mov dword ptr [edx + 0x598],ebx
        mov al,[g_hookPlayerIndex]
        mov ecx,dword ptr [g_clientCrashPedContext]
        mov byte ptr [ecx],al
        mov eax,[g_hookControlVehicle]
        mov esi,dword ptr [eax + 0x14]
        cmp esi,ebx
        jz branch_100a3126
        mov ecx,0x10
        mov edi,offset g_hookSavedMatrix
        rep movsd
        mov edx,dword ptr [eax + 0x44]
        mov dword ptr [g_hookSavedSpeed],edx
        mov ecx,dword ptr [eax + 0x48]
        mov dword ptr [g_hookSavedSpeed+4],ecx
        mov edx,dword ptr [eax + 0x4c]
        mov dword ptr [g_hookSavedSpeed+8],edx
    branch_100a3126:
        mov ecx,dword ptr [g_hookControlVehicle]
        mov eax,[g_hookVehicleProcess]
        call eax
        mov eax,[g_hookControlVehicle]
        cmp dword ptr [eax + 0x14],ebx
        jz branch_100a3169
        push eax
        call GameIsVehicleInStreamingArea
        test eax,eax
        jnz branch_100a3169
        mov eax,[g_hookControlVehicle]
        push eax
        call GameIsTrainVehicle
        test eax,eax
        jnz branch_100a3169
        mov ecx,dword ptr [g_hookControlVehicle]
        mov edx,dword ptr [ecx + 0x14]
        mov eax,[g_hookSavedMatrix+56]
        mov dword ptr [edx + 0x38],eax
        jmp branch_100a3198
    branch_100a3169:
        mov edx,dword ptr [g_hookControlVehicle]
        mov ecx,dword ptr [edx + 0x14]
        cmp ecx,ebx
        jz branch_100a31a7
        mov eax,[g_hookVehicleProcess]
        cmp eax,0x6f1770
        jz branch_100a3190
        cmp eax,0x6c9260
        jz branch_100a3190
        cmp eax,0x6c7050
        jnz branch_100a31ac
    branch_100a3190:
        mov eax,[g_hookSavedMatrix+56]
        mov dword ptr [ecx + 0x38],eax
    branch_100a3198:
        fld dword ptr [g_hookSavedSpeed+8]
        mov ecx,dword ptr [g_hookControlVehicle]
        fstp dword ptr [ecx + 0x4c]
    branch_100a31a7:
        mov eax,[g_hookVehicleProcess]
    branch_100a31ac:
        cmp eax,0x6bfa30
        jz branch_100a31be
        cmp eax,0x6b9250
        jnz branch_100a323f
    branch_100a31be:
        mov eax,[g_hookControlVehicle]
        mov edx,dword ptr [g_hookVehicleLean]
        mov dword ptr [eax + 0x648],edx
        fld dword ptr [g_hookVehicleLeanTarget]
        mov ecx,dword ptr [g_hookControlVehicle]
        fstp dword ptr [ecx + 0x64c]
        mov ecx,dword ptr [g_hookControlVehicle]
        fld dword ptr [ecx + 0x64c]
        fcomp dword ptr [ecx + 0x648]
        fld dword ptr [ecx + 0x64c]
        fnstsw ax
        test ah,0x41
        jnz branch_100a3214
        fsub dword ptr [ecx + 0x648]
        fmul dword ptr [g_textDrawHalf]
        fadd dword ptr [ecx + 0x648]
        jmp branch_100a3239
    branch_100a3214:
        fcomp dword ptr [ecx + 0x648]
        fnstsw ax
        test ah,0x5
        jp branch_100a323f
        fld dword ptr [ecx + 0x648]
        fsub dword ptr [ecx + 0x64c]
        fmul dword ptr [g_textDrawHalf]
        fsubr dword ptr [ecx + 0x648]
    branch_100a3239:
        fstp dword ptr [ecx + 0x648]
    branch_100a323f:
        mov edx,dword ptr [g_clientCrashPedContext]
        mov byte ptr [edx],bl
        call ApplyLocalKeys
        mov al,[g_hookSavedCameraMode]
        mov ecx,dword ptr [g_aimInternalCameraMode]
        mov byte ptr [ecx],al
        mov dx,word ptr [g_hookSavedCameraModeWord]
        mov eax,[g_hookCameraModeWord]
        mov word ptr [eax],dx
        call ApplyLocalAim
        popad
        ret
        jmp restore_registers
    branch_100a3274:
        mov ecx,dword ptr [g_hookControlVehicle]
    branch_100a327a:
        cmp esi,ebx
        jz branch_100a3331
        cmp dword ptr [esi + 0x598],ebx
        jnz branch_100a3331
        call GameFindLocalPed
        mov ecx,dword ptr [g_hookControlVehicle]
        cmp dword ptr [ecx + 0x460],eax
        jnz branch_100a3331
        test byte ptr [ecx + 0x428],0x10
        jnz branch_100a32f6
        cmp dword ptr [g_hookVehicleVtable],edi
        jnz branch_100a32ba
        or byte ptr [ecx + 0x36],0x20
    branch_100a32ba:
        mov dword ptr [g_hookRestoreKeys],0x1
        call UpdateKeys
        call GetInternalKeys
        mov [g_hookVehicleKeys],eax
        mov word ptr [eax + 0x1c],bx
        mov ecx,dword ptr [g_hookVehicleKeys]
        mov word ptr [ecx + 0x4c],bx
        mov edx,dword ptr [g_hookVehicleKeys]
        mov word ptr [edx + 0x20],bx
        mov eax,[g_hookVehicleKeys]
        mov word ptr [eax + 0x50],bx
        jmp branch_100a32fa
    branch_100a32f6:
        and byte ptr [ecx + 0x36],0xdf
    branch_100a32fa:
        mov edx,dword ptr [g_hookControlVehicle]
        lea ecx,[edx + 0x138]
        mov edx,0x502280
        call edx
        mov ecx,dword ptr [g_hookControlVehicle]
        mov eax,[g_hookVehicleProcess]
        call eax
        cmp dword ptr [g_hookRestoreKeys],ebx
        jz branch_100a332d
        mov dword ptr [g_hookRestoreKeys],ebx
        call ApplyLocalKeys
    branch_100a332d:
        popad
        ret
        jmp restore_registers
    branch_100a3331:
        push ecx
        call GameHasOccupiedLinkedVehicle
        test eax,eax
        jnz branch_100a335b
        mov ecx,dword ptr [g_hookControlVehicle]
        push ecx
        call GameIsTrainVehicle
        test eax,eax
        jnz branch_100a335b
        mov edx,dword ptr [g_hookControlVehicle]
        push edx
        call GameIsVehicleInStreamingArea
        test eax,eax
        jz branch_100a33ad
    branch_100a335b:
        mov eax,[g_hookControlVehicle]
        mov esi,dword ptr [eax + 0x14]
        cmp esi,ebx
        jz branch_100a338d
        mov ecx,0x10
        mov edi,offset g_hookSavedMatrix
        rep movsd
        mov ecx,dword ptr [eax + 0x44]
        mov dword ptr [g_hookSavedSpeed],ecx
        mov edx,dword ptr [eax + 0x48]
        mov dword ptr [g_hookSavedSpeed+4],edx
        mov eax,dword ptr [eax + 0x4c]
        mov [g_hookSavedSpeed+8],eax
    branch_100a338d:
        mov edx,dword ptr [g_hookControlVehicle]
        lea ecx,[edx + 0x138]
        mov edx,0x502280
        call edx
        mov ecx,dword ptr [g_hookControlVehicle]
        mov eax,[g_hookVehicleProcess]
        call eax
    branch_100a33ad:
        popad
        ret
    restore_registers:
        popad
        ret
    }
    // clang-format on
}
// Raw GTA collision method ABI; suppression returns with RET8.
// R5 address to verify
__declspec(naked) void GameHookFilterAutomobileCollision()
{
    // clang-format off
    __asm {
        mov g_hookContactThis,ecx
        mov edx,[esp]
        mov g_hookContactReturn,edx
        mov edx,[esp+4]
        mov g_hookContactOther,edx
        pushad
        cmp g_pNetGame,0
        je original
        mov eax,g_pNetGame
        movzx ecx,byte ptr [eax+0x232]
        test ecx,ecx
        je original
        cmp g_hookContactThis,0
        je original
        cmp g_hookContactOther,0
        je original
        mov edx,g_hookContactOther
        movzx eax,word ptr [edx+0x22]
        cmp eax,400
        jl original
        mov ecx,g_hookContactOther
        movzx edx,word ptr [ecx+0x22]
        cmp edx,611
        jg original
        mov eax,g_hookContactThis
        cmp dword ptr [eax+0x460],0
        je original
        mov ecx,g_hookContactOther
        cmp dword ptr [ecx+0x460],0
        je original
        popad
        mov eax,0
        ret 8
    original:
        popad
        mov edx,0x6ace70
        jmp edx
    }
    // clang-format on
}

// Raw GTA collision method ABI; suppression returns with RET8.
// R5 address to verify
__declspec(naked) void GameHookFilterBikeCollision()
{
    // clang-format off
    __asm {
        mov g_hookContactThis,ecx
        mov edx,[esp]
        mov g_hookContactReturn,edx
        mov edx,[esp+4]
        mov g_hookContactOther,edx
        pushad
        cmp g_pNetGame,0
        je original
        mov eax,g_pNetGame
        movzx ecx,byte ptr [eax+0x232]
        test ecx,ecx
        je original
        cmp g_hookContactThis,0
        je original
        cmp g_hookContactOther,0
        je original
        mov edx,g_hookContactOther
        movzx eax,word ptr [edx+0x22]
        cmp eax,400
        jl original
        mov ecx,g_hookContactOther
        movzx edx,word ptr [ecx+0x22]
        cmp edx,611
        jg original
        mov eax,g_hookContactThis
        cmp dword ptr [eax+0x460],0
        je original
        mov ecx,g_hookContactOther
        cmp dword ptr [ecx+0x460],0
        je original
        popad
        mov eax,0
        ret 8
    original:
        popad
        mov edx,0x6bdea0
        jmp edx
    }
    // clang-format on
}

// Raw GTA collision method ABI; suppression returns with RET8.
// R5 address to verify
__declspec(naked) void GameHookFilterBoatCollision()
{
    // clang-format off
    __asm {
        mov g_hookContactThis,ecx
        mov edx,[esp]
        mov g_hookContactReturn,edx
        mov edx,[esp+4]
        mov g_hookContactOther,edx
        pushad
        cmp g_pNetGame,0
        je original
        mov eax,g_pNetGame
        movzx ecx,byte ptr [eax+0x232]
        test ecx,ecx
        je original
        cmp g_hookContactThis,0
        je original
        cmp g_hookContactOther,0
        je original
        mov edx,g_hookContactOther
        movzx eax,word ptr [edx+0x22]
        cmp eax,400
        jl original
        mov ecx,g_hookContactOther
        movzx edx,word ptr [ecx+0x22]
        cmp edx,611
        jg original
        mov eax,g_hookContactThis
        cmp dword ptr [eax+0x460],0
        je original
        mov ecx,g_hookContactOther
        cmp dword ptr [ecx+0x460],0
        je original
        popad
        mov eax,0
        ret 8
    original:
        popad
        mov edx,0x6c8ae0
        jmp edx
    }
    // clang-format on
}

// Raw GTA collision method ABI; suppression returns with RET8.
// R5 address to verify
__declspec(naked) void GameHookFilterPhysicalEntityCollision()
{
    // clang-format off
    __asm {
        mov g_hookContactThis,ecx
        mov edx,[esp]
        mov g_hookContactReturn,edx
        mov edx,[esp+4]
        mov g_hookContactOther,edx
        pushad
        cmp g_pNetGame,0
        je original
        mov eax,g_pNetGame
        movzx ecx,byte ptr [eax+0x232]
        test ecx,ecx
        je original
        cmp g_hookContactThis,0
        je original
        cmp g_hookContactOther,0
        je original
        mov edx,g_hookContactOther
        movzx eax,word ptr [edx+0x22]
        cmp eax,400
        jl original
        mov ecx,g_hookContactOther
        movzx edx,word ptr [ecx+0x22]
        cmp edx,611
        jg original
        mov eax,g_hookContactThis
        cmp dword ptr [eax+0x460],0
        je original
        mov ecx,g_hookContactOther
        cmp dword ptr [ecx+0x460],0
        je original
        popad
        mov eax,0
        ret 8
    original:
        popad
        mov edx,0x546d00
        jmp edx
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookFilterCollisionTest()
{
    // clang-format off
    __asm {
        pushad
        cmp g_pNetGame,0
        je original
        mov eax,g_pNetGame
        movzx ecx,byte ptr [eax+0x232]
        test ecx,ecx
        je original
        popad
        xor eax,eax
        ret
    original:
        popad
        mov eax,0x41a990
        jmp eax
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookResolvePedPlayerContext()
{
    // clang-format off
    __asm {
        mov g_hookPedQueryThis,ecx
        mov eax,[esp+4]
        mov g_hookPedQueryPed,eax
        pushad
        cmp g_pNetGame,0
        je original
        call GameFindLocalPed
        cmp g_hookPedQueryPed,eax
        jne original
        mov eax,g_clientCrashPedContext
        movzx ecx,byte ptr [eax]
        test ecx,ecx
        je original
        popad
        xor eax,eax
        mov al,1
        ret 4
    original:
        popad
        sub esp,12
        push esi
        mov esi,ecx
        mov eax,0x4b35a6
        jmp eax
    }
    // clang-format on
}
// Raw siren query returns AL. The one-shot path deliberately leaves upper EAX.
// R5 address to verify
__declspec(naked) void GameHookOverrideVehicleSiren()
{
    // clang-format off
    __asm {
        mov eax,g_hookSirenOnce
        test eax,eax
        je backend
        mov g_hookSirenOnce,0
        mov al,1
        ret
    backend:
        mov g_hookSirenVehicle,ecx
        mov edx,0x6d8470
        call edx
        mov g_hookSirenResult,al
        mov al,g_hookSirenResult
        test al,al
        jne finish
        pushad
        mov eax,g_pNetGame
        test eax,eax
        je restore
        mov eax,[eax+0x3de]
        mov ecx,[eax+0x0]
        test ecx,ecx
        je restore
        mov edx,g_hookSirenVehicle
        push edx
        call CVehiclePool::Find
        cmp ax,0xffff
        mov g_hookSirenVehicleId,ax
        je restore
        mov ecx,g_pNetGame
        mov edx,[ecx+0x3de]
        mov ecx,[edx+0x0]
        push eax
        call CVehiclePool::Get
        mov ecx,eax
        call CVehicle::HasSiren
        test eax,eax
        je restore
        mov g_hookSirenResult,1
    restore:
        popad
    finish:
        mov al,g_hookSirenResult
        ret
    }
    // clang-format on
}

// R5 address to verify
BOOL GameNotifyEnterVehicle()
{
    CNetGame* net = (CNetGame*)g_pNetGame;
    if (net)
    {
        g_hookEventVehiclePool = net->pools->vehicles;
        CPlayerPool* players = net->pools->players;
        g_hookEventLocalPlayer = players->local;
        g_hookEventVehicleId = g_hookEventVehiclePool->Find((void*)g_hookControlVehicle);
        if (g_hookEventVehicleId == 0xffff)
            return FALSE;
        if (!g_hookEventVehiclePool->DoesExist(g_hookEventVehicleId))
            return FALSE;
        CVehicle* vehicle = (g_hookEventVehicleId < 2000 && g_hookEventVehiclePool->m_bNotEmpty[g_hookEventVehicleId])
                                ? g_hookEventVehiclePool->m_pObjects[g_hookEventVehicleId]
                                : NULL;
        g_hookEnterVehicle = vehicle;
        if (vehicle->m_dwLocked || *(WORD*)((BYTE*)vehicle->m_pGameVehicle + 0x22) == 0x23a)
            return FALSE;
        if (g_hookEventLocalPlayer)
        {
            CPed* ped = g_hookEventLocalPlayer->m_state.ped;
            if (ped && ped->HasDanceState())
                return FALSE;
            if (g_hookEventLocalPlayer)
            {
                ped = g_hookEventLocalPlayer->m_state.ped;
                if (ped && ped->HasDanceStyle())
                    return FALSE;
            }
        }
        BYTE* driver = *(BYTE**)((BYTE*)g_hookEnterVehicle->m_pGameVehicle + 0x460);
        if (driver)
        {
            if (*(DWORD*)(driver + 0x598))
                return FALSE;
            WORD player = players->Find(driver);
            if (players->IsConnected(player) && players->GetPlayerInfoFlag(player))
                return FALSE;
        }
        // Native deliberately has no local-player null guard on this final path.
        CPed* ped = g_hookEventLocalPlayer->m_state.ped;
        if (ped && ped->GetCurrentWeapon() == 46)
        {
            ped = g_hookEventLocalPlayer->m_state.ped;
            ped->SetArmedWeapon(0, 0);
        }
        g_hookEventLocalPlayer->EnterVehicle(g_hookEventVehicleId, FALSE);
    }
    return TRUE;
}

// R5 address to verify
WORD GameResolveDamagePlayer(void* entity)
{
    if (!entity)
        return 0xffff;
    CPlayerPool* players = *(CPlayerPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 4);
    WORD result = players->Find(entity);
    if (result == 0xffff)
    {
        CVehiclePool* vehicles = *(CVehiclePool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x0);
        WORD vehicle = vehicles->Find(entity);
        if (vehicle != 0xffff)
        {
            BYTE* state = (BYTE*)players;
            LONG last = *(LONG*)(state + 0x2f3a);
            for (DWORD slot = 0; (LONG)slot <= last; ++slot)
            {
                WORD player = (WORD)slot;
                if (player < 1004 && *(DWORD*)(state + 0x2a + player * 4))
                {
                    BYTE* entry = *(BYTE**)(state + 0x1f8a + player * 4);
                    BYTE* remote = entry ? *(BYTE**)(entry + 0x10) : 0;
                    if (*(WORD*)(remote + 0x1e7) == vehicle)
                    {
                        result = player;
                        break;
                    }
                }
            }
        }
    }
    return result;
}

// R5 address to verify
WORD GameResolveDamageActor(void* entity)
{
    if (!entity)
        return 0xffff;
    CActorPool* actors = *(CActorPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x10);
    return actors->Find(entity);
}
// Observed first four DWORDs only, not a complete native allocation layout.
struct GameDamageResponsePrefix
{
    void* entity;
    float damage;
    DWORD bodyPart, weapon;
};
// R5 address to verify
BOOL __stdcall GameNotifyPedDamage(void* response, void* ped)
{
    void* local = GameFindLocalPed();
    CNetGame* net = (CNetGame*)g_pNetGame;
    BYTE taken = 0;
    if (!net)
        return FALSE;
    GameDamageResponsePrefix* damage = (GameDamageResponsePrefix*)response;
    void* attacker = damage->entity;
    if (attacker != local && ped && *(DWORD*)ped == 0x86c0a8)
        return TRUE;
    if (ped != local)
    {
        if (attacker != local)
            return FALSE;
    }
    else
        taken = 1;
    CPlayerPool* players = net->pools->players;
    WORD player;
    if (taken)
    {
        CEntity* protectedObject = players->local->m_state.surfingEntity;
        if (protectedObject)
        {
            if (*(void**)((BYTE*)protectedObject + 0x40) == attacker || damage->weapon == 54)
                return TRUE;
        }
        player = GameResolveDamagePlayer(attacker);
        players->local->SendTakeDamage(player, damage->damage, damage->weapon, damage->bodyPart);
    }
    else
    {
        player = GameResolveDamagePlayer(ped);
        if (player != 0xffff)
        {
            players->local->SendGiveDamage(player, damage->damage, damage->weapon, damage->bodyPart);
            if (players->GetPlayer(player)->m_state.isNpc)
                return TRUE;
        }
        else
        {
            WORD actor = GameResolveDamageActor(ped);
            if (actor != 0xffff)
            {
                players->local->SendActorDamage(actor, damage->damage, damage->weapon, damage->bodyPart);
                return TRUE;
            }
        }
    }
    net = (CNetGame*)g_pNetGame;
    if (net->settings->unknown22)
    {
        BYTE team = players->local->m_state.team;
        if (team != 0xff && player != 0xffff)
        {
            if (net->pools->players->GetPlayer(player)->m_state.team == team)
                return TRUE;
        }
    }
    return FALSE;
}

// Raw installed GTA ABI; void() is an address declaration only.
// R5 address to verify
__declspec(naked) void GameHookDrawGangZones()
{
    // clang-format off
    __asm {
        pushad
        mov eax, dword ptr [g_pNetGame]
        test eax, eax
        je hook_a3c60_a3c7c
        mov eax, dword ptr [eax + 0x3de]
        mov ecx, dword ptr [eax + 0x14]
        test ecx, ecx
        je hook_a3c60_a3c7c
        call CGangZonePool::Draw
    hook_a3c60_a3c7c:
        popad
        ret
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.
// R5 address to verify
__declspec(naked) void GameHookMarkRemotePedState()
{
    // clang-format off
    __asm {
        pushad
        mov eax, dword ptr [g_pNetGame]
        test eax, eax
        je hook_a3c80_a3c9e
        mov eax, dword ptr [eax + 0x3d5]
        cmp byte ptr [eax], 0
        je hook_a3c80_a3c9e
        popad
        mov dword ptr [esi + 0x4d4], eax
        jmp hook_a3c80_a3c9f
    hook_a3c80_a3c9e:
        popad
    hook_a3c80_a3c9f:
        ret
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.
// R5 address to verify
__declspec(naked) void GameHookNotifyPickupCollected()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookPickupBackend], esi
        pushad
        mov eax, dword ptr [g_pNetGame]
        test eax, eax
        je hook_a3ca0_a3cd2
        mov eax, dword ptr [eax + 0x3de]
        mov ecx, dword ptr [eax + 0x8]
        test ecx, ecx
        je hook_a3ca0_a3cd2
        mov edx, dword ptr [g_hookPickupBackend]
        add edx, 0xff687740
        shr edx, 5
        push edx
        call CPickupPool::SendNotification
    hook_a3ca0_a3cd2:
        popad
        mov al, byte ptr [esi + 0x1c]
        cmp al, 6
        push 0x4579cb
        ret
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.
// 0x000a4030
__declspec(naked) void GameHookResolveMultiplayerMenuText()
{
    // clang-format off
    __asm {
        sub esp, 0x20
        push esi
        push edi
        mov edi, dword ptr [esp + 0x2c]
        pushad
        mov dword ptr [g_hookPedControlThis], edi
        mov dword ptr [g_hookMenuTextResult], 0
        cmp dword ptr [g_pNetGame], 0
        je hook_a3d90_a3e1c
        mov eax, dword ptr [g_hookPedControlThis]
        movsx ecx, byte ptr [eax]
        cmp ecx, 0x53
        jne hook_a3d90_a3e1c
        mov edx, dword ptr [g_hookPedControlThis]
        movsx eax, byte ptr [edx + 1]
        cmp eax, 0x41
        jne hook_a3d90_a3e1c
        mov ecx, dword ptr [g_hookPedControlThis]
        movsx edx, byte ptr [ecx + 2]
        cmp edx, 0x4d
        jne hook_a3d90_a3e1c
        mov eax, dword ptr [g_hookPedControlThis]
        movsx ecx, byte ptr [eax + 3]
        cmp ecx, 0x50
        jne hook_a3d90_a3e1c
        mov ecx, dword ptr [g_pNetGame]
        call CNetGame::GetMenuPool
        test eax, eax
        je hook_a3d90_a3e1c
        mov edx, dword ptr [g_hookPedControlThis]
        add edx, 4
        push edx
        mov ecx, dword ptr [g_pNetGame]
        call CNetGame::GetMenuPool
        mov ecx, eax
        call CMenuPool::GetTextPointer
        mov dword ptr [g_hookMenuTextResult], eax
    hook_a3d90_a3e1c:
        popad
        cmp dword ptr [g_hookMenuTextResult], 0
        je hook_a3d90_a3e33
        mov eax, dword ptr [g_hookMenuTextResult]
        pop edi
        pop esi
        add esp, 0x20
        ret 4
    hook_a3d90_a3e33:
        mov eax, 0x6a0059
        jmp eax
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.
// R5 address to verify
__declspec(naked) void GameHookGetContextPlayerSpeed()
{
    // clang-format off
    __asm {
        cmp dword ptr [g_pGame], 0
        je hook_a4770_a47bb
        mov ecx, dword ptr [g_pGame]
        call CGame::GetPlayerPed
        test eax, eax
        je hook_a4770_a47bb
        mov ecx, dword ptr [g_pGame]
        call CGame::GetPlayerPed
        mov ecx, eax
        call CPed::IsInVehicle
        test eax, eax
        je hook_a4770_a47bb
        mov ecx, dword ptr [g_pGame]
        call CGame::GetPlayerPed
        mov ecx, eax
        call CPed::IsPassenger
        test eax, eax
        je hook_a4770_a47bb
        lea eax, [g_hookPassengerCameraPosition]
        ret
    hook_a4770_a47bb:
        mov edx, 0x56e090
        jmp edx
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.
// R5 address to verify
__declspec(naked) void GameHookHandleVehicleTowLink()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookTrailerBackend], ecx
        pushad
        cmp dword ptr [g_pNetGame], 0
        je hook_a49d0_a4a90
        cmp dword ptr [g_vehicleDetachingTrailer], 0
        jne hook_a49d0_a4a90
        cmp dword ptr [g_hookTrailerBackend], 0
        je hook_a49d0_a4a90
        mov eax, dword ptr [g_hookTrailerBackend]
        fld dword ptr [eax + 0x4c0]
        fcomp dword ptr [g_objectScaleLowerBound]
        fnstsw ax
        test ah, 0x41
        jne hook_a49d0_a4a90
        mov ecx, dword ptr [g_pNetGame]
        call CNetGame::GetVehiclePool
        mov dword ptr [g_hookTrailerPool], eax
        mov ecx, dword ptr [g_hookTrailerBackend]
        mov edx, dword ptr [ecx + 0x4c4]
        push edx
        mov ecx, dword ptr [g_hookTrailerPool]
        call CVehiclePool::Find
        mov word ptr [g_hookTrailerId], ax
        movzx eax, word ptr [g_hookTrailerId]
        cmp eax, 0xffff
        je hook_a49d0_a4a90
        mov cx, word ptr [g_hookTrailerId]
        push ecx
        mov ecx, dword ptr [g_hookTrailerPool]
        call CVehiclePool::Get
        mov dword ptr [g_hookTrailerVehicle], eax
        cmp dword ptr [g_hookTrailerVehicle], 0
        je hook_a49d0_a4a90
        mov ecx, dword ptr [g_hookTrailerVehicle]
        call CVehicle::DriverIsPlayerPed
        test eax, eax
        jne hook_a49d0_a4a90
        mov edx, dword ptr [g_hookTrailerVehicle]
        cmp dword ptr [edx + 0x48], 0
        je hook_a49d0_a4a90
        popad
        ret
    hook_a49d0_a4a90:
        popad
        mov eax, 0x6a4400
        jmp eax
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.
// R5 address to verify
__declspec(naked) void GameHookUpdateAttachedObjectRotation()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookObjectSavedStack], esp
        mov dword ptr [g_hookObjectBackend], ecx
        pushad
        mov ecx, dword ptr [g_hookObjectBackend]
        mov ebx, 0x546ff0
        call ebx
        mov dword ptr [g_hookObjectResult], eax
        mov eax, dword ptr [g_pNetGame]
        test eax, eax
        je hook_a4c30_a4c81
        mov eax, dword ptr [eax + 0x3de]
        mov ecx, dword ptr [eax + 0xc]
        test ecx, ecx
        je hook_a4c30_a4c81
        mov edx, dword ptr [g_hookObjectBackend]
        push edx
        call CObjectPool::Find
        test eax, eax
        mov dword ptr [g_hookObjectRotationWrapper], eax
        je hook_a4c30_a4c81
        mov ecx, eax
        call CObject::UpdateAttachedObjectRotation
    hook_a4c30_a4c81:
        popad
        mov eax, dword ptr [g_hookObjectResult]
        ret
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.
// R5 address to verify
__declspec(naked) void GameHookRenderMultiplayerObjects()
{
    // clang-format off
    __asm {
        mov eax, 0x553aa0
        call eax
        mov eax, dword ptr [g_pNetGame]
        test eax, eax
        je hook_a4df0_a4e18
        mov eax, dword ptr [eax + 0x3de]
        mov ecx, dword ptr [eax + 0xc]
        test ecx, ecx
        mov dword ptr [g_hookObjectDrawPool], ecx
        je hook_a4df0_a4e18
        call CObjectPool::Draw
    hook_a4df0_a4e18:
        mov ecx, dword ptr [g_debugScriptObjects]
        test ecx, ecx
        je hook_a4df0_a4e27
        call CObjectPool::Draw
    hook_a4df0_a4e27:
        ret
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.
// R5 address to verify
__declspec(naked) void GameHookRenderLateMultiplayerObjects()
{
    // clang-format off
    __asm {
        mov eax, 0x5531e0
        call eax
        mov eax, dword ptr [g_pNetGame]
        test eax, eax
        je hook_a4e30_a4e58
        mov eax, dword ptr [eax + 0x3de]
        mov ecx, dword ptr [eax + 0xc]
        test ecx, ecx
        mov dword ptr [g_hookObjectDrawPool], ecx
        je hook_a4e30_a4e58
        call CObjectPool::DrawLast
    hook_a4e30_a4e58:
        mov ecx, dword ptr [g_debugScriptObjects]
        test ecx, ecx
        je hook_a4e30_a4e67
        call CObjectPool::DrawLast
    hook_a4e30_a4e67:
        ret
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.
// 0x000a5110
__declspec(naked) void GameHookFilterObjectRenderList()
{
    // clang-format off
    __asm {
        push esi
        mov esi, dword ptr [esp + 8]
        mov dword ptr [g_hookObjectDrawBackend], esi
        pushad
        cmp dword ptr [g_pNetGame], 0
        je hook_a4e70_a4f0e
        cmp dword ptr [g_hookObjectDrawBackend], 0
        je hook_a4e70_a4f0e
        mov eax, dword ptr [g_hookObjectDrawBackend]
        cmp dword ptr [eax], 0x866f60
        jne hook_a4e70_a4f0e
        mov ecx, dword ptr [g_hookObjectDrawBackend]
        mov edx, dword ptr [ecx + 0x1c]
        and edx, 0x80000000
        je hook_a4e70_a4f0e
        mov eax, dword ptr [g_hookObjectDrawBackend]
        push eax
        mov ecx, dword ptr [g_pNetGame]
        call CNetGame::GetObjectPool
        mov ecx, eax
        call CObjectPool::Find
        mov dword ptr [g_hookObjectDrawWrapper], eax
        cmp dword ptr [g_hookObjectDrawWrapper], 0
        je hook_a4e70_a4f0e
        mov ecx, dword ptr [g_hookObjectDrawWrapper]
        cmp dword ptr [ecx + 0x118b], 0
        jne hook_a4e70_a4f0b
        mov edx, dword ptr [g_hookObjectDrawWrapper]
        fld dword ptr [edx + 0x54]
        fcomp dword ptr [g_objectStreamingNearDistance]
        fnstsw ax
        test ah, 0x41
        je hook_a4e70_a4f0b
        mov eax, dword ptr [g_hookObjectDrawWrapper]
        movzx ecx, byte ptr [eax + 0x1199]
        test ecx, ecx
        je hook_a4e70_a4f0e
    hook_a4e70_a4f0b:
        popad
        pop esi
        ret
    hook_a4e70_a4f0e:
        cmp dword ptr [g_debugScriptObjects], 0
        je hook_a4e70_a4f85
        cmp dword ptr [g_hookObjectDrawBackend], 0
        je hook_a4e70_a4f85
        mov edx, dword ptr [g_hookObjectDrawBackend]
        cmp dword ptr [edx], 0x866f60
        jne hook_a4e70_a4f85
        mov eax, dword ptr [g_hookObjectDrawBackend]
        mov ecx, dword ptr [eax + 0x1c]
        and ecx, 0x80000000
        je hook_a4e70_a4f85
        mov edx, dword ptr [g_hookObjectDrawBackend]
        push edx
        mov ecx, dword ptr [g_debugScriptObjects]
        call CObjectPool::Find
        mov dword ptr [g_hookObjectDrawWrapper], eax
        cmp dword ptr [g_hookObjectDrawWrapper], 0
        je hook_a4e70_a4f85
        mov eax, dword ptr [g_hookObjectDrawWrapper]
        cmp dword ptr [eax + 0x118b], 0
        jne hook_a4e70_a4f82
        mov ecx, dword ptr [g_hookObjectDrawWrapper]
        fld dword ptr [ecx + 0x54]
        fcomp dword ptr [g_objectStreamingNearDistance]
        fnstsw ax
        test ah, 0x41
        jne hook_a4e70_a4f85
    hook_a4e70_a4f82:
        popad
        pop esi
        ret
    hook_a4e70_a4f85:
        popad
        mov esi, dword ptr [g_hookObjectDrawBackend]
        movsx eax, word ptr [esi + 0x22]
        mov edx, 0x5534b9
        jmp edx
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an installation-address type only.
// R5 address to verify
__declspec(naked) void GameHookApplyCustomObjectMaterials()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp]
        mov dword ptr [g_hookMaterialReturn], eax
        mov dword ptr [g_hookMaterialBackend], ecx
        pushad
        mov eax, dword ptr [g_hookMaterialBackend]
        test eax, eax
        je hook_a42d0_a42f3
        mov cx, word ptr [eax + 0x22]
        mov word ptr [g_clientCrashLastRenderedObject], cx
    hook_a42d0_a42f3:
        mov ecx, dword ptr [g_pNetGame]
        test ecx, ecx
        mov dword ptr [g_hookObjectDrawWrapper], 0
        mov esi, 0x80000000
        je hook_a42d0_a4366
        test eax, eax
        je hook_a42d0_a4366
        test dword ptr [eax + 0x1c], esi
        je hook_a42d0_a4366
        mov edx, dword ptr [ecx + 0x3de]
        mov ecx, dword ptr [edx + 0xc]
        push eax
        call CObjectPool::Find
        test eax, eax
        mov dword ptr [g_hookObjectDrawWrapper], eax
        jne hook_a42d0_a435a
        mov eax, dword ptr [g_pNetGame]
        mov ecx, dword ptr [eax + 0x3de]
        mov ecx, dword ptr [ecx + 4]
        test ecx, ecx
        mov dword ptr [g_hookMaterialPlayerPool], ecx
        je hook_a42d0_a4361
        mov edx, dword ptr [g_hookMaterialBackend]
        push edx
        call CPlayerPool::FindAccessory
        test eax, eax
        mov dword ptr [g_hookObjectDrawWrapper], eax
        je hook_a42d0_a4361
    hook_a42d0_a435a:
        mov ecx, eax
        call CObject::BeforeMaterialRender
    hook_a42d0_a4361:
        mov eax, dword ptr [g_hookMaterialBackend]
    hook_a42d0_a4366:
        mov ecx, dword ptr [g_debugScriptObjects]
        test ecx, ecx
        je hook_a42d0_a438f
        test eax, eax
        je hook_a42d0_a438f
        test dword ptr [eax + 0x1c], esi
        je hook_a42d0_a438f
        push eax
        call CObjectPool::Find
        test eax, eax
        mov dword ptr [g_hookObjectDrawWrapper], eax
        je hook_a42d0_a438f
        mov ecx, eax
        call CObject::BeforeMaterialRender
    hook_a42d0_a438f:
        popad
        mov eax, 0x59f180
        call eax
        pushad
        mov eax, dword ptr [g_pNetGame]
        test eax, eax
        mov ecx, dword ptr [g_hookObjectDrawWrapper]
        je hook_a42d0_a43b6
        test ecx, ecx
        je hook_a42d0_a43b6
        call CObject::AfterMaterialRender
        mov ecx, dword ptr [g_hookObjectDrawWrapper]
    hook_a42d0_a43b6:
        mov eax, dword ptr [g_debugScriptObjects]
        test eax, eax
        je hook_a42d0_a43c8
        test ecx, ecx
        je hook_a42d0_a43c8
        call CObject::AfterMaterialRender
    hook_a42d0_a43c8:
        popad
        ret
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an installation-address type only.
// R5 address to verify
__declspec(naked) void GameHookUpdateSurfingAttachment()
{
    // clang-format off
    __asm {
        mov edx, 0x5647f0
        call edx
        pushad
        mov esi, dword ptr [g_pNetGame]
        test esi, esi
        je hook_a46b0_a4768
        mov eax, dword ptr [esi + 0x3de]
        mov eax, dword ptr [eax + 4]
        test eax, eax
        je hook_a46b0_a46e1
        mov ecx, dword ptr [eax + 0x26]
        call CLocalPlayer::ApplySurfingPhysics
        mov esi, dword ptr [g_pNetGame]
    hook_a46b0_a46e1:
        test esi, esi
        je hook_a46b0_a4768
        mov ecx, dword ptr [esi + 0x3de]
        mov eax, dword ptr [ecx + 4]
        test eax, eax
        je hook_a46b0_a4768
        xor edx, edx
        mov dword ptr [g_hookSurfingIndex], edx
        mov edi, edi
    hook_a46b0_a4700:
        cmp dx, 0x3ec
        jae hook_a46b0_a4759
        mov eax, dword ptr [esi + 0x3de]
        mov ecx, dword ptr [eax + 4]
        movzx eax, dx
        shl eax, 2
        mov edi, dword ptr [eax + ecx + 0x2a]
        test edi, edi
        je hook_a46b0_a4759
        mov eax, dword ptr [eax + ecx + 0x1f8a]
        test eax, eax
        je hook_a46b0_a472e
        mov ecx, dword ptr [eax + 0x10]
        jmp hook_a46b0_a4730
    hook_a46b0_a472e:
        xor ecx, ecx
    hook_a46b0_a4730:
        test ecx, ecx
        mov dword ptr [g_hookSurfingRemote], ecx
        je hook_a46b0_a4759
        mov eax, dword ptr [ecx + 0x1dd]
        test eax, eax
        je hook_a46b0_a4759
        mov al, byte ptr [ecx + 0x10a]
        test al, al
        je hook_a46b0_a4759
        call CRemotePlayer::ApplySurfingMatrix
        mov esi, dword ptr [g_pNetGame]
        mov edx, dword ptr [g_hookSurfingIndex]
    hook_a46b0_a4759:
        inc edx
        cmp edx, 0x3ec
        mov dword ptr [g_hookSurfingIndex], edx
        jne hook_a46b0_a4700
    hook_a46b0_a4768:
        popad
        ret
    }
    // clang-format on
}

// 0x000a5240
BOOL GameShouldBlockVehicleDamage(void* vehicle, void* attacker, DWORD unused)
{
    (void)unused;
    if (!g_pNetGame || !g_pGame || !g_pGame->GetPlayerPed() || !g_pGame->GetPlayerPed()->IsInVehicle() || g_pGame->GetPlayerPed()->IsPassenger() ||
        g_pGame->GetPlayerPed()->GetVehicle() != vehicle)
        return FALSE;
    WORD id = GameResolveDamagePlayer(attacker);
    g_hookDamagePlayerId = id;
    if (id == 0xffff)
        return FALSE;
    CNetGame* net = (CNetGame*)g_pNetGame;
    CPlayerPool* players = net->pools->players;
    g_hookDamagePlayerPool = players;
    if (!players)
        return FALSE;
    if ((*(BYTE**)(net->nativeState + 0x3d5))[0x22])
    {
        BYTE team = players->local->m_state.team;
        if (team == 0xff)
            return FALSE;
        if (net->pools->players->GetPlayer(id)->m_state.team == team)
            return TRUE;
    }
    return FALSE;
}

// R5 address to verify
__declspec(naked) void GameHookFilterVehicleDamage()
{
    // clang-format off
    __asm {
        mov g_hookVehicleDamageReceiver,ecx
        mov eax,[esp]
        mov g_hookVehicleDamageReturn,eax
        mov eax,[esp+4]
        mov g_hookVehicleDamageAttacker,eax
        mov eax,[esp+8]
        mov g_hookVehicleDamageWord,eax
        pushad
        mov eax,g_hookVehicleDamageWord
        push eax
        mov ecx,g_hookVehicleDamageAttacker
        push ecx
        mov edx,g_hookVehicleDamageReceiver
        push edx
        call GameShouldBlockVehicleDamage
        add esp,0ch
        mov g_hookVehicleDamageBlocked,eax
        popad
        cmp g_hookVehicleDamageBlocked,0
        je vehicle_damage_continue
        xor eax,eax
        ret 18h
    vehicle_damage_continue:
        cmp g_gameVersion,1
        jne vehicle_damage_eu
        push -1
        mov eax,404cdch
        jmp eax
        jmp vehicle_damage_end
    vehicle_damage_eu:
        push -1
        mov eax,404ce3h
        jmp eax
    vehicle_damage_end:
    }
    // clang-format on
}

// 0x000a5400
int GameUnusedHookReturnTwo()
{
    return 2;
}

// 0x000a5410
void __stdcall GameRecordBulletHit(const CVector* origin, const CVector* target, const CVector* collision, void** entity)
{
    (void)target;
    memset(&g_hookBulletHitData, 0, sizeof(g_hookBulletHitData));
    memcpy(&g_hookBulletHitData.origin, origin, 12);
    memcpy(&g_hookBulletHitData.target.x, &collision->x, sizeof(float));
    memcpy(&g_hookBulletHitData.target.y, &collision->y, sizeof(float));
    memcpy(&g_hookBulletHitData.target.z, &collision->z, sizeof(float));
    if (entity)
    {
        void* hit = *entity;
        g_hookBulletHitEntity = hit;
        if (hit && *(CMatrix**)((BYTE*)hit + 0x14))
        {
            if (!g_netStatsShotCompMode)
            {
                memset(&g_hookBulletInverseMatrix, 0, sizeof(g_hookBulletInverseMatrix));
                memset(&g_hookBulletOrthoMatrix, 0, sizeof(g_hookBulletOrthoMatrix));
                GameOrthoNormalizeRwMatrix(&g_hookBulletOrthoMatrix, *(CMatrix**)((BYTE*)hit + 0x14));
                GameInvertRwMatrix(&g_hookBulletInverseMatrix, &g_hookBulletOrthoMatrix);
                GameTransformPoint(&g_hookBulletHitData.offset, &g_hookBulletInverseMatrix, collision);
                hit = g_hookBulletHitEntity;
            }
            else
            {
                CMatrix* volatile* matrix = (CMatrix* volatile*)((BYTE*)hit + 0x14);
                g_hookBulletHitData.offset.x = collision->x - (*matrix)->position.x;
                g_hookBulletHitData.offset.y = collision->y - (*matrix)->position.y;
                g_hookBulletHitData.offset.z = collision->z - (*matrix)->position.z;
            }
            g_hookBulletHitData.entity = hit;
        }
    }
    g_pGame->GetPlayerPed()->SetBulletData(&g_hookBulletHitData);
}

// R5 address to verify
__declspec(naked) void GameHookProcessShotLineOfSight()
{
    // clang-format off
    __asm {
        mov eax,[esp+4]
        mov g_hookShotArguments,eax
        mov eax,[esp+8]
        mov [g_hookShotArguments+4],eax
        mov eax,[esp+0ch]
        mov [g_hookShotArguments+8],eax
        mov eax,[esp+10h]
        mov [g_hookShotArguments+12],eax
        mov eax,[esp+14h]
        mov [g_hookShotArguments+16],eax
        mov eax,[esp+18h]
        mov [g_hookShotArguments+20],eax
        mov eax,[esp+1ch]
        mov [g_hookShotArguments+24],eax
        mov eax,[esp+20h]
        mov [g_hookShotArguments+28],eax
        pushad
        call GameFindLocalPed
        cmp g_hookShotArguments,eax
        je shot_with_collision
        popad
        ret 20h
    shot_with_collision:
        mov eax,g_pNetGame
        test eax,eax
        je shot_fire_local
        mov eax,[eax+3deh]
        mov ecx,[eax+4]
        test ecx,ecx
        je shot_fire_local
        call CPlayerPool::ForceCollision
    shot_fire_local:
        mov ecx,g_pGame
        test ecx,ecx
        je shot_restore_collision
        call CGame::GetPlayerPed
        test eax,eax
        je shot_restore_collision
        mov ecx,g_pGame
        call CGame::GetPlayerPed
        mov ecx,eax
        call CPed::FireWeapon
    shot_restore_collision:
        mov eax,g_pNetGame
        test eax,eax
        je shot_finished
        mov ecx,[eax+3deh]
        mov ecx,[ecx+4]
        test ecx,ecx
        je shot_finished
        call CPlayerPool::RestoreCollision
    shot_finished:
        popad
        ret 20h
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookProcessShotLineOfSightSimple()
{
    // clang-format off
    __asm {
        mov eax,[esp+4]
        mov g_hookShotArguments,eax
        pushad
        call GameFindLocalPed
        cmp g_hookShotArguments,eax
        je shot_three_local
        popad
        ret 0ch
    shot_three_local:
        mov ecx,g_pGame
        test ecx,ecx
        je shot_three_finished
        call CGame::GetPlayerPed
        test eax,eax
        je shot_three_finished
        mov ecx,g_pGame
        call CGame::GetPlayerPed
        mov ecx,eax
        call CPed::FireWeapon
    shot_three_finished:
        popad
        ret 0ch
    }
    // clang-format on
}

// 0x000a58f0
__declspec(naked) void GameHookAdjustShotRayPoint()
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        fld dword ptr [ebp+1ch]
        fmul dword ptr [g_frameScaleNumerator]
        fstp dword ptr [ebp+1ch]
        fld dword ptr [ebp+20h]
        fmul dword ptr [g_frameScaleNumerator]
        fstp dword ptr [ebp+20h]
        fld dword ptr [ebp+24h]
        fmul dword ptr [g_frameScaleNumerator]
        fstp dword ptr [ebp+24h]
        push dword ptr [ebp+24h]
        push dword ptr [ebp+20h]
        push dword ptr [ebp+1ch]
        push dword ptr [ebp+18h]
        push dword ptr [ebp+14h]
        push dword ptr [ebp+10h]
        push dword ptr [ebp+0ch]
        push dword ptr [ebp+8]
        mov edx,736010h
        call edx
        add esp,20h
        mov edx,7360d0h
        call edx
        pop ebp
        ret
    }
    // clang-format on
}

// 0x000a55f0
int GameUnusedHookReturnZero()
{
    return 0;
}

// R5 address to verify
__declspec(naked) DWORD GameProcessShotLineOfSight(const CVector* origin, CVector* target, void* collision, void** entity, DWORD buildings, DWORD vehicles, DWORD peds,
                                                   DWORD objects, DWORD dummies, DWORD seeThrough, DWORD cameraIgnore, DWORD shootThrough)
{
    // clang-format off
    __asm {
        cmp g_netStatsShotCompMode,2
        push ebx
        mov ebx,[esp+0ch]
        push ebp
        mov ebp,[esp+0ch]
        push esi
        push edi
        je shot_los_backend
        mov eax,g_pedFiringContext
        test eax,eax
        je shot_los_backend
        mov ecx,g_pGame
        call CGame::GetPlayerPed
        cmp g_pedFiringContext,eax
        je shot_los_backend
        mov eax,g_pedFiringData
        test eax,eax
        je shot_los_backend
        mov ecx,[eax+28h]
        test ecx,ecx
        je shot_los_backend
        cmp dword ptr [ecx],863c40h
        je shot_los_backend
        mov ecx,[ecx+14h]
        test ecx,ecx
        je shot_los_backend
        mov edx,g_netStatsShotCompMode
        test edx,edx
        jne shot_los_translation
        add eax,1ch
        push eax
        push ecx
        push offset g_hookAdjustedShotPoint
        call GameTransformPoint
        add esp,0ch
        jmp shot_los_endpoint
    shot_los_translation:
        mov ecx,[eax+28h]
        mov edx,[ecx+14h]
        fld dword ptr [edx+30h]
        fadd dword ptr [eax+1ch]
        fstp dword ptr [g_hookAdjustedShotPoint]
        mov ecx,[eax+28h]
        mov edx,[ecx+14h]
        fld dword ptr [edx+34h]
        fadd dword ptr [eax+20h]
        fstp dword ptr [g_hookAdjustedShotPoint+4]
        mov ecx,[eax+28h]
        mov edx,[ecx+14h]
        fld dword ptr [edx+38h]
        fadd dword ptr [eax+24h]
        fstp dword ptr [g_hookAdjustedShotPoint+8]
    shot_los_endpoint:
        fld dword ptr [g_hookAdjustedShotPoint]
        fsub dword ptr [ebp]
        fadd dword ptr [g_hookAdjustedShotPoint]
        fstp dword ptr [ebx]
        fld dword ptr [g_hookAdjustedShotPoint+4]
        fsub dword ptr [ebp+4]
        fadd dword ptr [g_hookAdjustedShotPoint+4]
        fstp dword ptr [ebx+4]
        fld dword ptr [g_hookAdjustedShotPoint+8]
        fsub dword ptr [ebp+8]
        fadd dword ptr [g_hookAdjustedShotPoint+8]
        fstp dword ptr [ebx+8]
    shot_los_backend:
        mov eax,[esp+40h]
        mov ecx,[esp+3ch]
        mov edx,[esp+38h]
        mov edi,[esp+20h]
        mov esi,[esp+1ch]
        push eax
        mov eax,[esp+38h]
        push ecx
        mov ecx,[esp+38h]
        push edx
        mov edx,[esp+38h]
        push eax
        mov eax,[esp+38h]
        push ecx
        mov ecx,[esp+38h]
        push edx
        push eax
        push ecx
        push edi
        push esi
        push ebx
        push ebp
        call GameProcessLineOfSightRaw
        mov g_hookShotLineResult,eax
        mov eax,g_netStatsShotCompMode
        add esp,30h
        cmp eax,2
        je shot_los_record_local
        mov eax,g_pedFiringContext
        test eax,eax
        je shot_los_return
        mov ecx,g_pGame
        call CGame::GetPlayerPed
        cmp g_pedFiringContext,eax
        je shot_los_record_local
        mov eax,g_pedFiringData
        test eax,eax
        je shot_los_record_local
        mov ecx,[eax+28h]
        test ecx,ecx
        jne shot_los_record_local
        call GameFindLocalPed
        cmp [edi],eax
        je shot_los_clear_hit
        call GameFindLocalPed
        mov ecx,[eax+46ch]
        test ch,1
        je shot_los_record_local
        call GameFindLocalPed
        mov edx,[edi]
        cmp edx,[eax+58ch]
        jne shot_los_record_local
    shot_los_clear_hit:
        xor eax,eax
        mov [edi],eax
        pop edi
        mov [esi],eax
        mov [esi+4],eax
        mov [esi+8],eax
        pop esi
        pop ebp
        pop ebx
        ret
    shot_los_record_local:
        mov eax,g_pedFiringContext
        test eax,eax
        je shot_los_return
        mov ecx,g_pGame
        call CGame::GetPlayerPed
        cmp g_pedFiringContext,eax
        jne shot_los_return
        push edi
        push esi
        push ebx
        push ebp
        call GameRecordBulletHit
    shot_los_return:
        mov eax,g_hookShotLineResult
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
    // clang-format on
}

// Native leaves the cache published during the hooked raster-destroy call.
// 0x000a44a0
void GameReleaseCachedRasterBuffer()
{
    DWORD target = 0x7fb060;
    if (g_gameVersion == 1)
        target = 0x7fb020;
    if (g_hookCachedBuffer)
    {
        // clang-format off
        __asm {
            push g_hookCachedBuffer
            mov edx,target
            call edx
            pop edx
        }
        // clang-format on
    }
    g_hookCachedBuffer = 0;
}

// 0x000a2920
void GameDisablePedRemoteCall()
{
    // GTA SA virtual address: five-byte call site; page remains writable.
    UnFuck((void*)0x5e92f4, 5);
    memset((void*)0x5e92f4, 0x90, 5);
}

// R5 address to verify
void GameRestorePedRemoteCall()
{
    // Native restore does not call VirtualProtect or flush the instruction cache.
    memcpy((void*)0x5e92f4, g_hookPedRemoteRestore, sizeof(g_hookPedRemoteRestore));
}

// R5 address to verify
void GameWriteProtectedDword(DWORD address, DWORD value)
{
    BOOL(WINAPI * protect)(LPVOID, SIZE_T, DWORD, PDWORD) = VirtualProtect;
    DWORD oldProtection, ignoredProtection;
    protect((void*)address, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)address = value;
    protect((void*)address, 4, oldProtection, &ignoredProtection);
}

// Opcode byte is passed through without restricting it to CALL/JMP.
// R5 address to verify
void GameWriteProtectedRelativeBranch(DWORD address, DWORD target, BYTE opcode)
{
    BOOL(WINAPI * protect)(LPVOID, SIZE_T, DWORD, PDWORD) = VirtualProtect;
    DWORD oldProtection, ignoredProtection;
    protect((void*)address, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)address = opcode;
    *(DWORD*)(address + 1) = target - address - 5;
    protect((void*)address, 5, oldProtection, &ignoredProtection);
}

// 0x000a24c0
void GameRestoreHudDraw()
{
    if (g_hookHudAspectActive == 1)
    {
        *(DWORD*)0x859520 = g_hookHudScaleX;
        *(DWORD*)0x859524 = g_hookHudScaleY;
        *g_hookHudWidthSetting = 0x42980000;
        *g_hookHudHeightSetting = 0x42bc0000;
        g_hookHudAspectActive = 0;
    }
}

// R5 address to verify
__declspec(naked) void GameDisablePedControlCalls()
{
    // clang-format off
    __asm {
        mov eax, 0x90909090
        mov ecx, 0x6884c4
        mov dword ptr [ecx], eax
        mov word ptr [ecx + 4], ax
        mov edx, eax
        mov eax, 0x688200
        mov dword ptr [eax], edx
        mov word ptr [eax + 4], dx
        ret
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameRestorePedControlCalls()
{
    // clang-format off
    __asm {
        mov ecx, dword ptr [g_hookPedRestoreA]
        mov eax, 0x6884c4
        mov dword ptr [eax], ecx
        mov dx, word ptr [g_hookPedRestoreA+4]
        mov word ptr [eax + 4], dx
        mov ecx, dword ptr [g_hookPedRestoreB]
        mov eax, 0x688200
        mov dword ptr [eax], ecx
        mov dx, word ptr [g_hookPedRestoreB+4]
        mov word ptr [eax + 4], dx
        ret
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookFilterVehicleCreation()
{
    // clang-format off
    __asm {
        pushad
        cmp dword ptr [g_hookGate18F4D0], 0
        jne hook_a378e
        popad
        xor eax, eax
        ret
    hook_a378e:
        popad
        mov eax, 0x421446
        jmp eax
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookOverrideFarClipDistance()
{
    // clang-format off
    __asm {
        fld dword ptr [g_gameFarClipDistance]
        push esi
        mov esi, dword ptr [esp + 8]
        mov edx, dword ptr [g_gameVersionAddressB]
        jmp edx
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookGuardGameWindowState()
{
    // clang-format off
    __asm {
        mov eax, dword ptr ds:[0xc17054]
        test eax, eax
        je hook_a3b50
        push 0x746929
        ret
    hook_a3b50:
        xor eax, eax
        ret
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookGuardNullPedTask()
{
    // clang-format off
    __asm {
        push esi
        test ecx, ecx
        je hook_a3d64
        mov esi, dword ptr ss:[esp + 8]
        mov eax, dword ptr ds:[esi]
        mov edx, 0x63a047
        jmp edx
    hook_a3d64:
        mov esi, 0x63a04d
        jmp esi
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookGuardVehicleColorAccess()
{
    // clang-format off
    __asm {
        test eax, eax
        je hook_a3d82
        mov ecx, 0x47eab8
        mov cl, byte ptr ds:[0xa43c7c]
        jmp ecx
    hook_a3d82:
        mov esi, 0x47eaca
        jmp esi
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookCaptureRandomResult()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp]
        mov dword ptr [g_hookRandomReturn], eax
        call rand
        ret
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void* GameAllocateHookBuffer()
{
    // clang-format off
    __asm {
        cmp dword ptr [g_gameVersion], 1
        push ebx
        jne hook_a4254
        mov dword ptr [g_hookAllocateFunction], 0x7fb230
    hook_a4254:
        push 0x604
        push 0x20
        push 0x10
        push 0x40
        mov ebx, dword ptr [g_hookAllocateFunction]
        call ebx
        mov dword ptr [g_hookCachedBuffer], eax
        pop ebx
        pop ebx
        pop ebx
        pop ebx
        pop ebx
        ret
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookApplyFrameLimiter()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        push eax
        mov eax, 0x5618d0
        call eax
        pop edx
        pushad
        mov ecx, dword ptr [g_pGame]
        test ecx, ecx
        je hook_a4c2d
        call CGame::ProcessFrameLimiter
    hook_a4c2d:
        popad
        ret
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookGuardMenuState()
{
    // clang-format off
    __asm {
        mov ecx, dword ptr [g_pGame]
        call CGame::IsMenuVisible
        test eax, eax
        je hook_a4ca0
        ret
    hook_a4ca0:
        mov edx, 0x69efc0
        jmp edx
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookSetGunMoveAnimation()
{
    // clang-format off
    __asm {
        pushad
        popad
        mov eax, 0x61e3f0
        jmp eax
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookCaptureVehicleSetClumpCaller()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp]
        mov dword ptr [g_hookVehicleSetClumpCaller], eax
        pushad
        popad
        mov eax, 0x4c95c0
        jmp eax
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookCaptureObjectCall()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp]
        mov dword ptr [g_hookRenderReturn], eax
        mov dword ptr [g_hookCapturedObject], ecx
        pushad
        popad
        mov eax, 0x5a2bd0
        jmp eax
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookOverrideGunTaskParameter()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookPedControlThis], ecx
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookCameraPed], eax
        push 4
        push 0x858ef0
        call UnFuck
        // mov eax, dword ptr [0x858ef0] (default DS segment).
        _emit 0xa1
        _emit 0xf0
        _emit 0x8e
        _emit 0x85
        _emit 0x00
        mov dword ptr [g_hookSavedGunTaskParameter], eax
        add esp, 8
        // mov dword ptr [0x858ef0], 0x40000000 (default DS segment).
        _emit 0xc7
        _emit 0x05
        _emit 0xf0
        _emit 0x8e
        _emit 0x85
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0x40
        mov ecx, dword ptr [g_hookPedControlThis]
        push dword ptr [g_hookCameraPed]
        mov eax, 0x62a380
        call eax
        mov dword ptr [g_hookGunTaskResult], eax
        mov ecx, dword ptr [g_hookSavedGunTaskParameter]
        // mov dword ptr [0x858ef0], ecx (default DS segment).
        _emit 0x89
        _emit 0x0d
        _emit 0xf0
        _emit 0x8e
        _emit 0x85
        _emit 0x00
        mov eax, dword ptr [g_hookGunTaskResult]
        ret 4
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookAllocatePedTask()
{
    // clang-format off
    __asm {
        mov edi, dword ptr [esp + 4]
        mov dword ptr [g_hookPickupBackend], edi
        mov dword ptr [g_hookCapture0018EB8C], ecx
        pushad
        mov edx, dword ptr [edi]
        mov ecx, edi
        call dword ptr [edx + 4]
        mov dword ptr [g_hookCapture0018E58C], eax
        popad
        mov eax, dword ptr fs:[0]
        mov edx, 0x4c3876
        jmp edx
    }
    // clang-format on
}


// R5 address to verify
__declspec(naked) void GameHookTemporarilyBypassRenderInit()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookCapture0018EAB0], eax
        mov eax, dword ptr [esp + 8]
        mov dword ptr [g_hookCapture0018F350], eax
        push 1
        push 0x6d64f0
        call UnFuck
        add esp, 8
        // mov byte ptr [0x6d64f0], 0xc3 (default DS segment).
        _emit 0xc6
        _emit 0x05
        _emit 0xf0
        _emit 0x64
        _emit 0x6d
        _emit 0x00
        _emit 0xc3
        push 0
        push dword ptr [g_hookCapture0018EAB0]
        mov edx, 0x811c80
        call edx
        pop edx
        pop edx
        mov edx, 0x4c8848
        cmp byte ptr [esp + 8], 0xff
        jmp edx
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookCapturePedAnimationRequest()
{
    // clang-format off
    __asm {
        mov edx, dword ptr [esp]
        mov dword ptr [g_hookAnimationReturn], edx
        mov edx, dword ptr [esp + 4]
        mov dword ptr [g_hookAnimationClump], edx
        mov edx, dword ptr [esp + 8]
        mov dword ptr [g_hookCapture0018EB1C], edx
        mov edx, dword ptr [esp + 0xc]
        mov dword ptr [g_hookAnimationId], edx
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [g_hookAnimationBlend], edx
        pushad
        call GameFindLocalPed
        mov dword ptr [g_hookAnimationPed], eax
        cmp dword ptr [g_hookAnimationPed], 0
        je raw_a40f5
        mov eax, dword ptr [g_hookAnimationPed]
        mov ecx, dword ptr [eax + 0x18]
        mov dword ptr [g_hookAnimationLocalClump], ecx
        jmp raw_a40ff
    raw_a40f5:
        mov dword ptr [g_hookAnimationLocalClump], 0
    raw_a40ff:
        popad
        push -1
        push 0x83bd6b
        jmp dword ptr [g_hookPedAnimationRequestContinue]
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookResolveAnimationByKey()
{
    // clang-format off
    __asm {
        mov edx, dword ptr [esp + 4]
        mov dword ptr [g_hookAnimationClump], edx
        mov edx, dword ptr [esp + 8]
        mov dword ptr [g_hookCapture0018F558], edx
        mov edx, dword ptr [esp + 0xc]
        mov dword ptr [g_hookAnimationGroup], edx
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [g_hookAnimationId], edx
        pushad
        mov eax, dword ptr [g_hookAnimationId]
        push eax
        mov ecx, dword ptr [g_hookAnimationGroup]
        push ecx
        call GameGetAnimationGroupKey
        mov dword ptr [g_hookResolvedAnimationKey], eax
        mov edx, dword ptr [g_hookResolvedAnimationKey]
        push edx
        call GameFindAnimationByKey
        add esp, 4
        mov word ptr [g_hookResolvedAnimationIndex], ax
        popad
        jmp dword ptr [g_hookResolveAnimationContinue]
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookSkipVehicleDoorWhenDancing()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp]
        mov dword ptr [g_hookDoorAnimationCaller], eax
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookDoorAnimationPed], eax
        mov eax, dword ptr [esp + 8]
        mov dword ptr [g_hookCapture0018EB78], eax
        mov eax, dword ptr [esp + 0xc]
        mov dword ptr [g_hookCapture0018E5C4], eax
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [g_hookCapture0018E5D8], eax
        mov eax, dword ptr [esp + 0x14]
        mov dword ptr [g_hookCapture0018F354], eax
        pushad
        call GameFindLocalPed
        cmp dword ptr [g_hookDoorAnimationPed], eax
        jne raw_a4444
        cmp dword ptr [g_pNetGame], 0
        je raw_a4444
        mov ecx, dword ptr [g_pNetGame]
        call CNetGame::GetPlayerPool
        mov ecx, eax
        call CPlayerPool::GetLocalPlayer
        mov ecx, eax
        call CLocalPlayer::GetPed
        mov ecx, eax
        call CPed::HasDanceState
        test eax, eax
        je raw_a4444
        popad
        ret 0x14
    raw_a4444:
        popad
        mov eax, 0x6a6ae0
        jmp eax
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookUpdateVehicleStateFlags()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookVehicleFlagGameVehicle], esi
        pushad
        cmp dword ptr [g_pNetGame], 0
        je raw_a4505
        mov ecx, dword ptr [g_pNetGame]
        call CNetGame::GetVehiclePool
        mov dword ptr [g_hookVehicleFlagPool], eax
        mov eax, dword ptr [g_hookVehicleFlagGameVehicle]
        push eax
        mov ecx, dword ptr [g_hookVehicleFlagPool]
        call CVehiclePool::Find
        mov word ptr [g_hookVehicleFlagId], ax
        movzx ecx, word ptr [g_hookVehicleFlagId]
        cmp ecx, 0xffff
        je raw_a4505
        mov dx, word ptr [g_hookVehicleFlagId]
        push edx
        mov ecx, dword ptr [g_hookVehicleFlagPool]
        call CVehiclePool::Get
        mov dword ptr [g_hookVehicleFlagWrapper], eax
        cmp dword ptr [g_hookVehicleFlagWrapper], 0
        je raw_a4505
        mov ecx, dword ptr [g_hookVehicleFlagWrapper]
        call CVehicle::GetLightsState
        test eax, eax
        je raw_a44e7
        mov eax, dword ptr [g_hookVehicleFlagGameVehicle]
        movzx ecx, byte ptr [eax + 0x428]
        or ecx, 0x40
        mov edx, dword ptr [g_hookVehicleFlagGameVehicle]
        mov byte ptr [edx + 0x428], cl
        jmp raw_a4505
    raw_a44e7:
        mov eax, dword ptr [g_hookVehicleFlagGameVehicle]
        movzx ecx, byte ptr [eax + 0x428]
        and ecx, 0xbf
        mov edx, dword ptr [g_hookVehicleFlagGameVehicle]
        mov byte ptr [edx + 0x428], cl
    raw_a4505:
        popad
        mov eax, 0x6d55c0
        jmp eax
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookCaptureThirdPersonCameraTarget()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookCameraTargetThis], ecx
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookCameraTargetRange], eax
        mov eax, dword ptr [esp + 8]
        mov dword ptr [g_hookCameraTargetOriginX], eax
        mov eax, dword ptr [esp + 0xc]
        mov dword ptr [g_hookCameraTargetOriginY], eax
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [g_hookCameraTargetOriginZ], eax
        mov eax, dword ptr [esp + 0x14]
        mov dword ptr [g_hookCameraTargetSourceOut], eax
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [g_hookCameraTargetDestinationOut], eax
        pushad
        popad
        push dword ptr [g_hookCameraTargetDestinationOut]
        push dword ptr [g_hookCameraTargetSourceOut]
        push dword ptr [g_hookCameraTargetOriginZ]
        push dword ptr [g_hookCameraTargetOriginY]
        push dword ptr [g_hookCameraTargetOriginX]
        push dword ptr [g_hookCameraTargetRange]
        mov ecx, dword ptr [g_hookCameraTargetThis]
        mov eax, 0x514970
        call eax
        pushad
        popad
        ret 0x18
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookCaptureWeaponAimRay()
{
    // clang-format off
    __asm {
        mov ebx, dword ptr [esp + 4]
        mov dword ptr [g_hookCapture0018F5E4], ebx
        mov ebx, dword ptr [esp + 8]
        mov dword ptr [g_hookCapture0018E564], ebx
        mov ebx, dword ptr [esp + 0xc]
        mov dword ptr [g_hookCapture0018E814], ebx
        pushad
        cmp dword ptr [g_pGame], 0
        je raw_a4b73
        mov ecx, dword ptr [g_pGame]
        call CGame::GetPlayerPed
        test eax, eax
        je raw_a4b73
        push offset g_hookAimRayTarget
        push offset g_hookAimRayOrigin
        mov ecx, dword ptr [g_pGame]
        call CGame::GetPlayerPed
        mov ecx, eax
        call CPed::GetCameraAimRay
    raw_a4b73:
        popad
        mov ebx, 0x742300
        jmp ebx
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookCaptureCameraAimRay()
{
    // clang-format off
    __asm {
        mov ebx, dword ptr [esp + 4]
        mov dword ptr [g_hookCapture0018F5E4], ebx
        mov ebx, dword ptr [esp + 8]
        mov dword ptr [g_hookCapture0018E564], ebx
        mov ebx, dword ptr [esp + 0xc]
        mov dword ptr [g_hookCapture0018E814], ebx
        mov ebx, dword ptr [esp + 0x10]
        mov dword ptr [g_hookCapture0018E8D4], ebx
        mov ebx, dword ptr [esp + 0x14]
        mov dword ptr [g_hookCapture0018F34C], ebx
        mov ebx, dword ptr [esp + 0x18]
        mov dword ptr [g_hookCapture0018E86C], ebx
        mov ebx, dword ptr [esp + 0x1c]
        mov dword ptr [g_hookCapture0018F368], ebx
        pushad
        cmp dword ptr [g_pGame], 0
        je raw_a4bfb
        mov ecx, dword ptr [g_pGame]
        call CGame::GetPlayerPed
        test eax, eax
        je raw_a4bfb
        push offset g_hookAimRayTarget
        push offset g_hookAimRayOrigin
        mov ecx, dword ptr [g_pGame]
        call CGame::GetPlayerPed
        mov ecx, eax
        call CPed::GetCameraAimRay
    raw_a4bfb:
        popad
        mov ebx, 0x73fb10
        jmp ebx
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookSkipGamepadInputPath()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookGamepadInputThis], ecx
        pushad
        mov ecx, dword ptr [g_pGame]
        test ecx, ecx
        je raw_a52b2
        call CGame::UsingGamepad
        test eax, eax
        je raw_a52b2
        popad
        mov ecx, dword ptr [g_hookGamepadInputThis]
        ret
    raw_a52b2:
        mov ecx, dword ptr [g_hookGamepadInputThis]
        mov edx, 0x60dc50
        call edx
        popad
        mov ecx, dword ptr [g_hookGamepadInputThis]
        ret
    }
    // clang-format on
}


// Additional native control/camera/patch callbacks and their shared aggregates.

// R5 address to verify
__declspec(naked) void GameHookApplyRemoteSkillContextA()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookRemoteSkillTask], ecx
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookCameraPed], eax
        mov eax, dword ptr [esp + 8]
        mov dword ptr [g_hookCapture0018E548], eax
        mov eax, dword ptr [esp + 0xc]
        mov dword ptr [g_hookCapture0018F364], eax
        mov eax, dword ptr [g_clientCrashPedContext]
        mov edx, dword ptr [g_hookCameraPed]
        mov cl, byte ptr [eax]
        push edx
        mov byte ptr [g_hookSavedPlayer], cl
        call GameFindPlayerPedIndex
        mov ecx, dword ptr [g_hookCameraPed]
        test ecx, ecx
        mov byte ptr [g_hookPlayerIndex], al
        je context_a2dbe
        test al, al
        je context_a2dbe
        mov al, byte ptr [g_hookSavedPlayer]
        test al, al
        jne context_a2dbe
        call AimStuff::UpdateLocalSkills
        movzx eax, byte ptr [g_hookPlayerIndex]
        push eax
        call AimStuff::ApplyPlayerSkills
        push dword ptr [g_hookCapture0018F364]
        push dword ptr [g_hookCapture0018E548]
        push dword ptr [g_hookCameraPed]
        mov ecx, dword ptr [g_hookRemoteSkillTask]
        mov edx, 0x6857e0
        call edx
        call AimStuff::ApplyLocalSkills
        jmp context_a2ddd
    context_a2dbe:
        push dword ptr [g_hookCapture0018F364]
        push dword ptr [g_hookCapture0018E548]
        push dword ptr [g_hookCameraPed]
        mov ecx, dword ptr [g_hookRemoteSkillTask]
        mov edx, 0x6857e0
        call edx
    context_a2ddd:
        ret 0xc
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookApplyRemoteSkillContextB()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookCameraPed], eax
        mov dword ptr [g_hookRemoteSkillTask], ecx
        mov eax, dword ptr [g_clientCrashPedContext]
        mov edx, dword ptr [g_hookCameraPed]
        mov cl, byte ptr [eax]
        push edx
        mov byte ptr [g_hookSavedPlayer], cl
        call GameFindPlayerPedIndex
        mov ecx, dword ptr [g_hookCameraPed]
        test ecx, ecx
        mov byte ptr [g_hookPlayerIndex], al
        je context_a2e50
        test al, al
        je context_a2e50
        mov al, byte ptr [g_hookSavedPlayer]
        test al, al
        jne context_a2e50
        call AimStuff::UpdateLocalSkills
        movzx eax, byte ptr [g_hookPlayerIndex]
        push eax
        call AimStuff::ApplyPlayerSkills
        push dword ptr [g_hookCameraPed]
        mov ecx, dword ptr [g_hookRemoteSkillTask]
        mov edx, 0x688810
        call edx
        call AimStuff::ApplyLocalSkills
        jmp context_a2e63
    context_a2e50:
        push dword ptr [g_hookCameraPed]
        mov ecx, dword ptr [g_hookRemoteSkillTask]
        mov edx, 0x688810
        call edx
    context_a2e63:
        ret 4
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookAdjustVehicleAimMatrix()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookVehicleAimCamera], ecx
        mov eax, dword ptr [esp]
        mov dword ptr [g_hookVehicleAimCaller], eax
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookCapture0018F358], eax
        mov eax, dword ptr [esp + 8]
        mov dword ptr [g_hookCapture0018E54C], eax
        mov eax, dword ptr [esp + 0xc]
        mov dword ptr [g_hookCapture0018E92C], eax
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [g_hookCapture0018F338], eax
        pushad
        push dword ptr [g_hookCapture0018F338]
        push dword ptr [g_hookCapture0018E92C]
        push dword ptr [g_hookCapture0018E54C]
        push dword ptr [g_hookCapture0018F358]
        mov ecx, dword ptr [g_hookVehicleAimCamera]
        mov edx, 0x521500
        call edx
        mov ecx, dword ptr [g_pGame]
        push offset g_hookAimOffsetMatrix
        call CGame::GetPlayerPed
        mov ecx, eax
        call CPed::GetAimOffsetMatrix
        mov ecx, dword ptr [g_pGame]
        call CGame::GetPlayerPed
        mov ecx, eax
        call CPed::IsInVehicle
        test eax, eax
        je context_a4647
        mov ecx, dword ptr [g_pGame]
        call CGame::GetPlayerPed
        mov ecx, eax
        call CPed::GetVehicle
        test eax, eax
        mov dword ptr [g_hookVehicleAimVehicle], eax
        je context_a4647
        mov esi, dword ptr [eax + 0x14]
        push 0x42b40000
        push 2
        mov ecx, 0x10
        mov edi, offset g_hookMountedMatrix
        push offset g_hookMountedMatrix
        rep movsd
        call GameRotateRwMatrixOnAxis
        push 0x42b40000
        push 0
        push offset g_hookMountedMatrix
        call GameRotateRwMatrixOnAxis
        add esp, 0x18
        call AimStuff::GetInternalAim
        mov ecx, dword ptr [g_hookMountedMatrix]
        mov dword ptr [g_hookVehicleAimInternalAim], eax
        mov dword ptr [eax], ecx
        fld dword ptr [g_hookMountedMatrix+0x4]
        mov edx, dword ptr [g_hookVehicleAimInternalAim]
        fstp dword ptr [edx + 4]
        mov eax, dword ptr [g_hookVehicleAimInternalAim]
        fld dword ptr [g_hookMountedMatrix+0x8]
        fstp dword ptr [eax + 8]
        mov ecx, dword ptr [g_hookVehicleAimInternalAim]
        fld dword ptr [g_hookMountedMatrix+0x10]
        fstp dword ptr [ecx + 0x24]
        mov edx, dword ptr [g_hookVehicleAimInternalAim]
        fld dword ptr [g_hookMountedMatrix+0x14]
        fstp dword ptr [edx + 0x28]
        mov eax, dword ptr [g_hookVehicleAimInternalAim]
        fld dword ptr [g_hookMountedMatrix+0x18]
        fstp dword ptr [eax + 0x2c]
    context_a4647:
        fld dword ptr [g_hookAimOffsetMatrix+0x30]
        mov ecx, dword ptr [g_hookVehicleAimCamera]
        fstp dword ptr [ecx + 0x19c]
        mov edx, dword ptr [g_hookVehicleAimCamera]
        fld dword ptr [g_hookAimOffsetMatrix+0x34]
        fstp dword ptr [edx + 0x1a0]
        mov eax, dword ptr [g_hookVehicleAimCamera]
        fld dword ptr [g_hookAimOffsetMatrix+0x38]
        fstp dword ptr [eax + 0x1a4]
        popad
        ret 0x10
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookCaptureStreamingConversion()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookStreamingFileBuffer], eax
        mov eax, dword ptr [esp + 8]
        mov dword ptr [g_hookStreamingModelId], eax
        mov eax, dword ptr [esp + 0xc]
        mov dword ptr [g_hookStreamingThirdStackWord], eax
        pushad
        popad
        mov eax, 0x40c6b0
        jmp eax
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookPatchCustomObjectRenderPath()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        mov edx, dword ptr [g_hookVisibilityOverrideEntity]
        cmp eax, edx
        je context_a4cd5
        mov edx, 0x554230
        jmp edx
    context_a4cd5:
        mov edx, dword ptr [esp + 4]
        mov dword ptr [g_hookVisibilityEntity], edx
        mov edx, dword ptr [esp + 8]
        mov dword ptr [g_hookVisibilityDistanceOut], edx
        pushad
        mov eax, 0xb76870
        mov ecx, dword ptr [eax]
        mov dword ptr [g_hookSavedRendererCameraX], ecx
        mov edx, dword ptr [eax + 4]
        mov dword ptr [g_hookSavedRendererCameraY], edx
        mov eax, dword ptr [eax + 8]
        mov dword ptr [g_hookSavedRendererCameraZ], eax
        mov ecx, 0xb76870
        mov edx, dword ptr [g_hookVisibilityCameraPosition]
        mov dword ptr [ecx], edx
        mov eax, dword ptr [g_hookVisibilityCameraPosition+0x4]
        mov dword ptr [ecx + 4], eax
        mov edx, dword ptr [g_hookVisibilityCameraPosition+0x8]
        mov dword ptr [ecx + 8], edx
        push 0x20
        push 0x5543c0
        call UnFuck
        add esp, 8
        mov eax, 0x90909090
        mov ecx, 0x5543c0
        mov dword ptr [ecx], eax
        mov dword ptr [ecx + 4], eax
        mov dword ptr [ecx + 8], eax
        mov dword ptr [ecx + 0xc], eax
        mov dword ptr [ecx + 0x10], eax
        mov word ptr [ecx + 0x14], ax
        mov edx, 0x90909090
        mov eax, 0x5543dc
        mov word ptr [eax], dx
        push dword ptr [g_hookVisibilityDistanceOut]
        push dword ptr [g_hookVisibilityEntity]
        mov edx, 0x554230
        call edx
        mov dword ptr [g_hookVisibilityResult], eax
        pop edx
        pop edx
        mov ecx, 0xb76870
        mov edx, dword ptr [g_hookSavedRendererCameraX]
        mov dword ptr [ecx], edx
        mov eax, dword ptr [g_hookSavedRendererCameraY]
        mov dword ptr [ecx + 4], eax
        mov edx, dword ptr [g_hookSavedRendererCameraZ]
        mov dword ptr [ecx + 8], edx
        mov eax, 0x5543c0
        mov ecx, dword ptr [g_hookVisibilityCheckOriginalCode]
        mov dword ptr [eax], ecx
        mov edx, dword ptr [g_hookVisibilityCheckOriginalCode+0x4]
        mov dword ptr [eax + 4], edx
        mov ecx, dword ptr [g_hookVisibilityCheckOriginalCode+0x8]
        mov dword ptr [eax + 8], ecx
        mov edx, dword ptr [g_hookVisibilityCheckOriginalCode+0xc]
        mov dword ptr [eax + 0xc], edx
        mov ecx, dword ptr [g_hookVisibilityCheckOriginalCode+0x10]
        mov dword ptr [eax + 0x10], ecx
        mov dx, word ptr [g_hookVisibilityCheckOriginalCode+0x14]
        mov word ptr [eax + 0x14], dx
        mov ax, word ptr [g_hookVisibilityBranchOriginalCode]
        // mov word ptr [0x5543dc], ax (default DS segment).
        _emit 0x66
        _emit 0xa3
        _emit 0xdc
        _emit 0x43
        _emit 0x55
        _emit 0x00
        popad
        mov eax, dword ptr [g_hookVisibilityResult]
        ret
    }
    // clang-format on
}

// Raw GTA task ABI: continuation jumps and original constructor stack words.
// R5 address to verify
__declspec(naked) void GameHookNotifyVehicleEnter()
{
    // clang-format off
    __asm {
        mov eax,[esp]
        mov g_hookAnimationReturn,eax
        mov eax,[esp+4]
        mov g_hookControlVehicle,eax
        pushad
        cmp g_hookAnimationReturn,0x570a20
        je notify
        cmp g_hookAnimationReturn,0x570a99
        jne original
    notify:
        call GameNotifyEnterVehicle
        test eax,eax
        jne original
        popad
        mov ebx,[ecx]
        test ebx,ebx
        jz cancelled
        push 1
        call dword ptr [ebx]
    cancelled:
        pop eax
        pop eax
        mov eax,0x570a9e
        jmp eax
    original:
        popad
        mov eax,[esp+4]
        push esi
        push 0
        mov ebx,0x6402f7
        jmp ebx
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookNotifyVehicleExit()
{
    // clang-format off
    __asm {
        mov ebp,esp
        mov g_hookExitTask,ecx
        mov eax,[ebp]
        mov g_hookAnimationReturn,eax
        mov eax,[ebp+4]
        mov g_hookControlVehicle,eax
        mov g_hookExitTaskArgument,0xffffffff
        cmp g_hookIgnoreNextExit,0
        jne clear_ignore
        cmp g_hookAnimationReturn,0x5704a1
        je notify
        cmp g_hookAnimationReturn,0x5703fc
        jne clear_ignore
    notify:
        cmp g_pNetGame,0
        je done
        call GameFindLocalPed
        mov eax,[eax+0x58c]
        cmp eax,g_hookControlVehicle
        jne done
        mov ecx,g_pNetGame
        call CNetGame::GetVehiclePool
        mov g_hookEventVehiclePool,eax
        call GameFindLocalPed
        mov ecx,[eax+0x58c]
        push ecx
        mov ecx,g_hookEventVehiclePool
        call CVehiclePool::Find
        mov g_hookEventVehicleId,ax
        movzx edx,g_hookEventVehicleId
        cmp edx,0xffff
        je done
        mov ax,g_hookEventVehicleId
        push eax
        mov ecx,g_hookEventVehiclePool
        call CVehiclePool::Get
        mov g_hookExitVehicle,eax
        mov ecx,g_pNetGame
        call CNetGame::GetPlayerPool
        mov ecx,eax
        call CPlayerPool::GetLocalPlayer
        mov g_hookEventLocalPlayer,eax
        cmp g_hookExitVehicle,0
        je done
        cmp g_hookEventLocalPlayer,0
        je done
        mov ecx,g_hookExitVehicle
        call CVehicle::IsTrainPart
        test eax,eax
        je send_exit
        mov g_hookExitTaskArgument,1
        push offset g_hookExitMatrix
        mov ecx,g_hookExitVehicle
        call CEntity::GetMatrix
        mov ecx,dword ptr [g_hookExitMatrix+0x38]
        push ecx
        fld dword ptr [g_hookExitMatrix+0x34]
        fadd g_hookTrainExitOffset
        push ecx
        fstp dword ptr [esp]
        fld dword ptr [g_hookExitMatrix+0x30]
        fadd g_hookTrainExitOffset
        push ecx
        fstp dword ptr [esp]
        mov ecx,g_hookEventLocalPlayer
        call CLocalPlayer::GetPed
        mov ecx,eax
        call CPed::WarpFromVehicle
        jmp done
    send_exit:
        mov dx,g_hookEventVehicleId
        push edx
        mov ecx,g_hookEventLocalPlayer
        call CLocalPlayer::ExitVehicle
    done:
        jmp continue_exit
    clear_ignore:
        mov g_hookIgnoreNextExit,0
    continue_exit:
        push g_hookExitTaskArgument
        push 0x841618
        mov ecx,g_hookExitTask
        mov edx,0x63b8c0
        add edx,7
        jmp edx
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookNotifyPedDamage()
{
    // clang-format off
    __asm {
        mov eax,fs:[0]
        test ecx,ecx
        jz original
        mov g_hookDamageResponse,ecx
        mov ebx,[esp+4]
        test ebx,ebx
        jz original
        mov g_hookDamagePed,ebx
        pushad
        mov eax,g_hookDamagePed
        push eax
        mov ecx,g_hookDamageResponse
        push ecx
        call GameNotifyPedDamage
        test eax,eax
        jz continue_original
        popad
        ret 12
    continue_original:
        popad
    original:
        mov edx,0x4b5ac6
        jmp edx
    }
    // clang-format on
}
// Native does not return. Preserve its unsigned deadline comparison/wrap behavior.
// R5 address to verify
__declspec(naked) void GameHookDeferGameShutdown()
{
    // clang-format off
    __asm {
        mov esi,dword ptr [GetTickCount]
        call esi
        add eax,2000
        mov g_hookQuitDeadline,eax
        call ClientRequestQuit
        call esi
        cmp eax,g_hookQuitDeadline
        jae exit_game
        mov edi,dword ptr [Sleep]
    wait_loop:
        push 100
        call edi
        call esi
        cmp eax,g_hookQuitDeadline
        jb wait_loop
    exit_game:
        push 0
        call dword ptr [ExitProcess]
    }
    // clang-format on
}

// 0x000a27c0
void GameRunPedControlBackend()
{
    __try
    {
        // GTA SA thiscall backend, ECX=the current saved ped.
        // clang-format off
        __asm {
            mov ecx,g_hookCameraPed
            mov edx,0x60ea90
            call edx
        }
        // clang-format on
    }
    __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "playerped"))
    {
        if (*g_clientCrashPedContext && g_pNetGame)
        {
            g_hookFaultPlayerPool = ((CNetGame*)g_pNetGame)->pools->players;
            if (g_hookFaultPlayerPool)
            {
                g_hookFaultPlayerId = g_hookFaultPlayerPool->Find((void*)g_hookCameraPed);
                if (g_hookFaultPlayerId != 0xffff)
                {
                    g_hookFaultRemotePlayer = g_hookFaultPlayerPool->GetPlayer(g_hookFaultPlayerId);
                    if (g_hookFaultRemotePlayer)
                        g_hookFaultRemotePlayer->Remove();
                    if (g_pChat)
                        g_pChat->AddDebugMessage("Removed player %u due to error.", g_hookFaultPlayerId);
                }
            }
        }
    }
}

// extracted readable body
// Raw entry: ECX=GTA ped; original preserves all PUSHAD registers and returns.
// R5 address to verify
__declspec(naked) void GameHookProcessPedControl()
{
    // clang-format off
    __asm mov g_hookCameraPed, ecx
    __asm pushad
    // clang-format on

    g_hookCollisionPed = g_hookCameraPed;
    g_hookSavedPlayer = *g_clientCrashPedContext;
    g_hookPlayerIndex = GameFindPlayerPedIndex((void*)g_hookCameraPed);
    if (g_hookCameraPed && g_hookPlayerIndex && !g_hookSavedPlayer)
    {
        KeyStuff::UpdateKeys();
        KeyStuff::ApplyPlayerKeys(g_hookPlayerIndex);
        g_hookSavedCameraMode = *g_aimInternalCameraMode;
        *g_aimInternalCameraMode = AimStuff::GetPlayerCameraMode(g_hookPlayerIndex);
        g_hookSavedCameraModeWord = *g_hookCameraModeWord;
        *g_hookCameraModeWord = AimStuff::GetPlayerCameraMode(g_hookPlayerIndex);
        if (*g_hookCameraModeWord == 4)
            *g_hookCameraModeWord = 0;
        AimStuff::UpdateCamera();
        AimStuff::ApplyPlayerCamera(g_hookPlayerIndex);
        AimStuff::UpdateAim();
        AimStuff::ApplyPlayerAim(g_hookPlayerIndex);
        AimStuff::UpdateLocalSkills();
        AimStuff::ApplyPlayerSkills(g_hookPlayerIndex);
        *g_clientCrashPedContext = g_hookPlayerIndex;
        g_hookPedControlField540 = *(DWORD*)(g_hookCollisionPed + 0x540);
        UnFuck((void*)0x5e92f4, 5);
        memset((void*)0x5e92f4, 0x90, 5);
        GameRunPedControlBackend();
        memcpy((void*)0x5e92f4, g_hookPedRemoteRestore, 5);
        AimStuff::ApplyLocalSkills();
        *g_aimInternalCameraMode = g_hookSavedCameraMode;
        *g_hookCameraModeWord = g_hookSavedCameraModeWord;
        AimStuff::ApplyLocalCamera();
        *g_clientCrashPedContext = 0;
        KeyStuff::ApplyLocalKeys();
        AimStuff::ApplyLocalAim();
    }
    else
    {
        if (g_pNetGame && ((CNetGame*)g_pNetGame)->pools->players->local->m_state.active)
        {
            BYTE* settings = *(BYTE**)((BYTE*)g_pNetGame + 0x3d5);
            if (g_pGame->GetPlayerPed()->HasExceededWorldBoundries(*(float*)(settings + 5), *(float*)(settings + 9),
                    *(float*)(settings + 0xd), *(float*)(settings + 0x11)) && !g_pGame->GetCurrentInterior() &&
                !(*(DWORD*)(g_hookCollisionPed + 0x46c) & 0x100) && (*(DWORD*)(g_hookCollisionPed + 0x46c) & 3))
            {
                g_hookVehicleKeys = (DWORD)KeyStuff::GetInternalKeys();
                *(WORD*)(g_hookVehicleKeys + 0x1c) = 0xff;
                *(WORD*)(g_hookVehicleKeys + 0x4c) = 0;
            }
        }
        if (g_pGame->GetPlayerPed())
        {
            if (g_pGame->GetPlayerPed()->m_blockPedInputAt24)
            {
                g_hookVehicleKeys = (DWORD)KeyStuff::GetInternalKeys();
                *(WORD*)(g_hookVehicleKeys + 0x24) = 0;
                *(WORD*)(g_hookVehicleKeys + 0x54) = 0;
            }
            if (g_pGame->GetPlayerPed()->m_blockPedInputAt1C)
            {
                g_hookVehicleKeys = (DWORD)KeyStuff::GetInternalKeys();
                *(WORD*)(g_hookVehicleKeys + 0x1c) = 0;
                *(WORD*)(g_hookVehicleKeys + 0x4c) = 0;
            }
            if (g_pGame->GetPlayerPed()->m_blockPedInputAt20)
            {
                g_hookVehicleKeys = (DWORD)KeyStuff::GetInternalKeys();
                *(WORD*)(g_hookVehicleKeys + 0x20) = 0;
                *(WORD*)(g_hookVehicleKeys + 0x50) = 0;
            }
        }
        memcpy((void*)0x6884c4, g_hookPedRestoreA, 6);
        memcpy((void*)0x688200, g_hookPedRestoreB, 6);
        // clang-format off
        __asm mov ecx, g_hookCameraPed
        __asm mov edx, 0x60ea90
        __asm call edx
        // clang-format on
        memset((void*)0x6884c4, 0x90, 6);
        memset((void*)0x688200, 0x90, 6);
    }
    // clang-format off
    __asm popad
    __asm ret
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookLogPedSpeech()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookSpeechContext], eax
        mov eax, dword ptr [esp + 8]
        mov dword ptr [g_hookSpeechStartDelay], eax
        mov eax, dword ptr [esp + 0xc]
        mov dword ptr [g_hookSpeechProbability], eax
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [g_hookSpeechOverrideSilence], eax
        mov eax, dword ptr [esp + 0x14]
        mov dword ptr [g_hookSpeechForceAudible], eax
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [g_hookSpeechFrontEnd], eax
        pushad
    }
    // clang-format on
    if (g_hookSpeechContext != 0x2d && g_pChat)
        g_pChat->AddDebugMessage("CPed::Say(%u,%u,%f,%u,%u,%u)", g_hookSpeechContext, g_hookSpeechStartDelay, g_hookSpeechProbability,
                                 g_hookSpeechOverrideSilence, g_hookSpeechForceAudible, g_hookSpeechFrontEnd);
    // clang-format off
    __asm {
        popad
        mov eax, dword ptr [esp + 4]
        test ax, ax
        mov edx, 0x5effe7
        jmp edx
    }
    // clang-format on
}

// R5 address to verify
__declspec(naked) void GameHookLogGamepadAimUpdate()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookGamepadAimThis], ecx
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookGamepadAimVector], eax
        pushad
    }
    // clang-format on
    if (g_pNetGame && g_pChat)
        g_pChat->AddDebugMessage("Joypad: %d LocalContext: %u UpdateCameraAim: %f %f %f", g_pGame->UsingGamepad(), g_hookLocalPedControl,
                                 ((float*)g_hookGamepadAimVector)[0], ((float*)g_hookGamepadAimVector)[1], ((float*)g_hookGamepadAimVector)[2]);
    // clang-format off
    __asm {
        mov ecx, dword ptr [g_hookGamepadAimThis]
        push dword ptr [g_hookGamepadAimVector]
        mov eax, 0x50cb10
        call eax
        popad
        ret 4
    }
    // clang-format on
}

// Installed as a call at 0x0041b02e.
// 0x000a5950
BYTE __cdecl GameHookTestMultiplayerCollisionShapes(GameEntityCollisionShape* first, GameEntityCollisionShape* second)
{
    g_hookCollisionFirst = *first;
    g_hookCollisionSecond = *second;
    g_hookCollisionResult = 0;
    _asm push second
    _asm push first
    _asm mov edx, 0x41ac40
    _asm call edx
    _asm mov g_hookCollisionResult, al
    _asm pop edx
    _asm pop edx
    if (((float*)second)[0] > g_hookCollisionBoundHigh || ((float*)second)[0] < -3000.0f ||
        ((float*)second)[1] > g_hookCollisionBoundHigh || ((float*)second)[1] < -3000.0f)
    {
        if (g_pNetGame && !g_hookCollisionResult && ((CNetGame*)g_pNetGame)->pools->objects->TestCollisionShapes(&g_hookCollisionFirst, &g_hookCollisionSecond))
            g_hookCollisionResult = 1;
        if (g_debugScriptObjects && !g_hookCollisionResult && g_debugScriptObjects->TestCollisionShapes(&g_hookCollisionFirst, &g_hookCollisionSecond))
            g_hookCollisionResult = 1;
        if (g_pNetGame && !((CNetGame*)g_pNetGame)->disableVehicleCollisions && !g_hookCollisionResult &&
            ((CNetGame*)g_pNetGame)->pools->vehicles->TestCollisionShapes(&g_hookCollisionFirst, &g_hookCollisionSecond))
            g_hookCollisionResult = 1;
    }
    return g_hookCollisionResult;
}

// 0x000a5eb0
DWORD __cdecl GameFrameNodeNameHook(void* arg0, DWORD nameLength, void* arg2)
{
    DWORD result = 0;
    if (nameLength >= 24)
    {
        if (g_pGame)
        {
            _snprintf(g_gameFrameNodeError, 256, "SA-MP: FrameNode name was too long (%u). SA-MP must exit.", nameLength);
            ShowWindow((*(HWND*)0x00c97c1c), SW_MINIMIZE);
            MessageBoxA(0, g_gameFrameNodeError, "SA-MP", MB_ICONWARNING);
        }
        // clang-format off
        __asm mov esp,0
        __asm int 3
        // clang-format on
    }
    // clang-format off
    _asm push arg2
    _asm push nameLength
    _asm push arg0
    _asm mov edx, 0x72fa50
    _asm call edx
    _asm mov result, eax
    _asm pop edx
    _asm pop edx
    _asm pop edx
    // clang-format on
    return result;
}
