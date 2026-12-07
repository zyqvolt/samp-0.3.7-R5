#include "game/playerped.h"
#include <NetworkTypes.h>

#include "exceptions.h"
#include "game/aimstuff.h"
#include "game/animation.h"
#include "game/building_removal.h"
#include "game/custommodels.h"
#include "game/debug.h"
#include "game/entity.h"
#include "game/game.h"
#include "game/hooks.h"
#include "game/keystuff.h"
#include "game/object.h"
#include "game/scripting.h"
#include "game/task.h"
#include "game/textdraw.h"
#include "game/util.h"
#include "game/vehicle.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "gui/objectedit.h"
#include "gui/label.h"
#include "main.h"
#include "net/localplayer.h"
#include "net/playerpool.h"
#include "net/vehiclepool.h"

#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// R5 0x1026b3e8..0x1026b410
char g_pedShoppingName[32] = {0};
void* g_pedCommandTaskSnapshot = 0;
DWORD g_pedDrunkVehicleTick = 0;

// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// 0x000e6130
// 0x000e55f8
// R5 0x100ecd94..0x100ed13f (46 ped opcodes in exact R5 order; g_entityTeleportCommand moved to entity.cpp)
const Scripting::OpcodeInfo g_pedCreateArrowCommand = {0x187, {0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedCreatePlayerCommand = {0x53, "vfffv"};
const Scripting::OpcodeInfo g_pedGetPlayerHandleCommand = {0x1f5, "vv"};
const Scripting::OpcodeInfo g_pedSelectInteriorCommand = {0x4bb, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedTrainCameraCommand = {0x158, {0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedDeleteArrowCommand = {0x164, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedArrowColorCommand = {0x165, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedControllableCommand = {0x1b4, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedSetArmedWeaponCommand = {0x1b9, "ii"};
const Scripting::OpcodeInfo g_pedGetCurrentWeaponCommand = {0x470, "iv"};
const Scripting::OpcodeInfo g_pedWarpDriverCommand = {0x36a, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedImmunitiesCommand = {0x2ab, {0x69, 0x69, 0x69, 0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedCommand0446 = {0x446, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedBehaviorCreateObjectCommand = {0x107, "ifffv"};
const Scripting::OpcodeInfo g_pedBehaviorEffectCommand = {0x18c, "fffi"};
const Scripting::OpcodeInfo g_pedWarpFromVehicle = {0x362, "ifff"};
const Scripting::OpcodeInfo g_pedEnterDriverCommand = {0x5cb, {0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedEnterPassengerCommand = {0x5ca, {0x69, 0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedExitVehicleCommand = {0x5cd, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedRotationCommand = {0x173, {0x69, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedBehaviorDrivebyCommand = {0x713, "iiiffffiii"};
const Scripting::OpcodeInfo g_pedFreezeCommand = {0x4d7, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedRefreshInteriorCommand = {0x4e4, {0x66, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedWarpPassengerCommand = {0x430, {0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedKillCommand = {0x321, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedBehaviorWalkStyleCommand = {0x245, "is"};
const Scripting::OpcodeInfo g_pedApplyAnimationCommand = {0x812, {0x69, 0x73, 0x73, 0x66, 0x69, 0x69, 0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedIsPerformingAnimationCommand = {0x611, {0x69, 0x73, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedCommand087e = {0x87e, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedCommand03fe = {0x3fe, "ii"};
const Scripting::OpcodeInfo g_pedLinkInteriorCommand = {0x860, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedBehaviorObjectAnimationCommand = {0x75a, "issfii"};
const Scripting::OpcodeInfo g_pedBehaviorAttachCommand = {0x69b, "iiffffff"};
const Scripting::OpcodeInfo g_pedBehaviorObjectFlagCommand = {0x750, "ii"};
const Scripting::OpcodeInfo g_pedDestroyParachute = {0x9a2, "i"};
const Scripting::OpcodeInfo g_pedDetachParachute = {0x682, "ifffi"};
const Scripting::OpcodeInfo g_pedBehaviorObjectScalarCommand = {0x8d2, "if"};
const Scripting::OpcodeInfo g_pedArrowModeCommand = {0x18b, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedCellphoneCommand = {0x729, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedHandsUpCommand = {0x5c4, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedFightingStyleCommand = {0x7fe, {0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedParachuteCleanupCommand = {0x108, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedStopUrinationEffectCommand = {0x650, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedCreateUrinationEffectCommand = {0x66a, {0x73, 0x69, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedStartUrinationEffectCommand = {0x64c, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedDrunkShakeCommand = {0x52c, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
const Scripting::OpcodeInfo g_pedDropStuff = {0x70a, "iifffiissi"};
// 0x000ec2fc
// 0x00116dd8
char g_pedDanceLibraries[4][16] = {0x57, 0x4f, 0x50, 0x0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x47, 0x46, 0x55, 0x4e, 0x4b, 0x0,
                                   0x0,  0x0,  0x0,  0x0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0, 0x52, 0x55, 0x4e, 0x4e, 0x49, 0x4e, 0x47, 0x4d, 0x41, 0x4e, 0x0,  0x0,
                                   0x0,  0x0,  0x0,  0x0, 0x53, 0x54, 0x52, 0x49, 0x50, 0x0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0};
// 0x00116e18
char g_pedDanceNames[4][16] = {0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x4c, 0x4f, 0x4f, 0x50, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f,
                               0x4c, 0x4f, 0x4f, 0x50, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x4c, 0x4f, 0x4f, 0x50, 0x0,  0x0,
                               0x0,  0x0,  0x0,  0x0,  0x53, 0x54, 0x52, 0x5f, 0x4c, 0x6f, 0x6f, 0x70, 0x5f, 0x42, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0};
// 0x00116e58
char g_pedDanceMoveTables[3][16][16] = {
    0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x31, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x32, 0x0,  0x0,  0x0,  0x0,  0x0,
    0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x33, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x34, 0x0,  0x0,
    0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x35, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47,
    0x36, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x37, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43,
    0x45, 0x5f, 0x47, 0x38, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x39, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44,
    0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x31, 0x30, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x31, 0x31, 0x0,  0x0,  0x0,  0x0,  0x0,
    0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x31, 0x32, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x31, 0x33, 0x0,  0x0,
    0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x31, 0x34, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x31,
    0x35, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x31, 0x36, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45,
    0x5f, 0x42, 0x31, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x32, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41,
    0x4e, 0x43, 0x45, 0x5f, 0x42, 0x33, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x34, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,
    0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x35, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x36, 0x0,  0x0,  0x0,  0x0,
    0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x37, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x38, 0x0,
    0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x39, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f,
    0x42, 0x31, 0x30, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x31, 0x31, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e,
    0x43, 0x45, 0x5f, 0x42, 0x31, 0x32, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x31, 0x33, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,
    0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x31, 0x34, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x31, 0x35, 0x0,  0x0,  0x0,  0x0,
    0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x31, 0x36, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x73, 0x74, 0x72, 0x69, 0x70, 0x5f, 0x41, 0x0,  0x0,  0x0,
    0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x73, 0x74, 0x72, 0x69, 0x70, 0x5f, 0x42, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x73, 0x74, 0x72, 0x69, 0x70, 0x5f, 0x43,
    0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x73, 0x74, 0x72, 0x69, 0x70, 0x5f, 0x44, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x73, 0x74, 0x72, 0x69,
    0x70, 0x5f, 0x45, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x73, 0x74, 0x72, 0x69, 0x70, 0x5f, 0x46, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x73,
    0x74, 0x72, 0x69, 0x70, 0x5f, 0x47, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x53, 0x54, 0x52, 0x5f, 0x41, 0x32, 0x42, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,
    0x0,  0x0,  0x53, 0x54, 0x52, 0x5f, 0x42, 0x32, 0x41, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x53, 0x54, 0x52, 0x5f, 0x42, 0x32, 0x43, 0x0,  0x0,  0x0,  0x0,
    0x0,  0x0,  0x0,  0x0,  0x0,  0x53, 0x54, 0x52, 0x5f, 0x43, 0x31, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x53, 0x54, 0x52, 0x5f, 0x43, 0x32, 0x0,  0x0,
    0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x53, 0x54, 0x52, 0x5f, 0x43, 0x32, 0x42, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x53, 0x54, 0x52, 0x5f, 0x41,
    0x32, 0x42, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x53, 0x54, 0x52, 0x5f, 0x42, 0x32, 0x43, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x53, 0x54,
    0x52, 0x5f, 0x43, 0x32, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0};
// (ped opcodes moved to unified R5 block above)
// 0x000ed158
// 0x000e8898
// 0x000ed168
// 0x000ed150
// 0x000ed298
// 0x000ed2a0
// 0x000ed2a8
// 0x000ed290
// 0x000ed280
// 0x000ea960
// 0x000ed288
// R5 address to verify
struct PedPoseQuaternion
{
    DWORD value[4];
};

static DWORD g_pedSecondaryPose[12][5] = {
    {0x00000007, 0x3d440e17, 0xbd80895d, 0x3f147b03, 0x3f4f8f69}, {0x00000009, 0xbf24ab2e, 0xbd978a2b, 0xbf3f8cfc, 0xbe140a28},
    {0x0000000e, 0x00000000, 0x00000000, 0x3dee03b4, 0x3f7e43ee}, {0x00000013, 0x397fda40, 0x00000000, 0x3e2d883c, 0x3f7c4c16},
    {0x0000000a, 0xbe05c422, 0x3f0c8440, 0xbde2070c, 0x3f517657}, {0x0000000b, 0x00000000, 0x00000000, 0xbf1f0175, 0x3f48a1cf},
    {0x0000000c, 0xbf7ca3d7, 0xbd98023a, 0x3cdc0336, 0xbe104253}, {0x0000000d, 0xb97fda40, 0x00000000, 0x3e2d883c, 0x3f7c4c16},
    {0x0000000f, 0x3f25b888, 0x3db5097d, 0xbf3d89be, 0xbe21c865}, {0x00000010, 0x3e368944, 0xbf13e76d, 0xbd8b06c4, 0x3f4b2a39},
    {0x00000011, 0x00000000, 0x00000000, 0xbf1228dd, 0x3f522cba}, {0x00000012, 0xbf768134, 0xbd170a3d, 0xbc68101f, 0x3e88a99b},
};
// 0x00117248 (legacy pose table present in R5 .data before g_pedDancePose)
static DWORD g_pedLegacyPose[6][5] = {
    {0x00000001, 0xbf050df1, 0xbf050df1, 0xbef579af, 0x3ef579af}, {0x00000002, 0x3b600086, 0x3ba80065, 0xbc84039b, 0x3f7ff63c},
    {0x00000003, 0x3c2400fc, 0x3d5a0275, 0x3d307076, 0x3f7f62e9}, {0x00000004, 0xbcf40c41, 0xbc940789, 0x3e05186e, 0x3f7dabf3},
    {0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000}, {0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000},
};
// 0x001172c0
static DWORD g_pedDancePose[9][5] = {
    {0x00000009, 0xbf2b14fd, 0x3e38cda7, 0xbf38b8e1, 0xbc4c0bdd}, {0x0000000a, 0x3d2bd2b7, 0x3f07455a, 0x3d9ce0fc, 0x3f583090},
    {0x0000000b, 0xbdcc5543, 0x3f0e6245, 0x3e959429, 0x3f4586fd}, {0x0000000c, 0xbf05aa93, 0xbec5dfa8, 0xbee184a1, 0x3f1ea37b},
    {0x0000000d, 0xb97fda40, 0x00000000, 0x3e9b074a, 0x3f73fb8b}, {0x0000000f, 0x3f23e3c1, 0xbe08e326, 0xbf41388b, 0xbd510d39},
    {0x00000010, 0x3c69ff0d, 0xbf01e00d, 0x3de86163, 0x3f5aa876}, {0x00000011, 0x3e027aea, 0xbf0cee39, 0x3ea91eeb, 0x3f418bc6},
    {0x00000012, 0x3f1470da, 0x3eede311, 0xbe784a0e, 0x3f1fb0a3},
};
// R5 address to verify
// R5 address to verify
// R5 address to verify
// 0x000ea6ac

// 0x00002cd0
BYTE CPed::GetCameraMode()
{
    if (!m_nPlayerNumber)
        return AimStuff::GetCameraMode();
    return AimStuff::GetPlayerCameraMode(m_nPlayerNumber);
}

// R5 address to verify
void* CPed::GetGtaActor()
{
    return m_pGamePed;
}

// 0x00013680
void* CPed::GetAccessory(int index)
{
    if (index < 0 || index >= 10 || !m_accessoryOccupied[index])
        return 0;
    return m_accessoryObjects[index];
}

// 0x00014340
void CPed::SetCameraMode(BYTE mode)
{
    AimStuff::SetPlayerCameraMode(mode, m_nPlayerNumber);
}

// 0x00014360
void CPed::SetCameraExtZoomAndAspectRatio(float zoom, float aspect)
{
    AimStuff::SetPlayerCamera(m_nPlayerNumber, zoom, aspect);
}

// 0x00071b30
PedAccessoryState* CPed::GetAccessoryInfo(int index)
{
    if (index < 0 || index >= 10 || !m_accessoryOccupied[index])
        return 0;
    return &m_accessoryInfo[index];
}

// 0x000ace30
BOOL CPed::HasUnusedAimFlag()
{
    return FALSE;
}

// R5 address to verify
PedBulletData* CPed::GetBulletData()
{
    return *(DWORD*)(m_bulletData + 44) ? (PedBulletData*)m_bulletData : 0;
}

// 0x000b3b70
void* __stdcall GamePoolPedGetAt(int handle)
{
    void* result;
    // GTA SA thiscall backend. The pool goes in ECX and the handle on the stack.
    // clang-format off
    __asm {
        mov ebx,0xb74490
        mov ecx,[ebx]
        push handle
        mov ebx,0x404910
        call ebx
        mov result,eax
    }
    // clang-format on
    return result;
}

// 0x000b3e20
int __stdcall GameGetWeaponModel(int weapon)
{
    switch (weapon)
    {
        case 1:
            return 331;
        case 2:
            return 333;
        case 3:
            return 334;
        case 4:
            return 335;
        case 5:
            return 336;
        case 6:
            return 337;
        case 7:
            return 338;
        case 8:
            return 339;
        case 9:
            return 341;
        case 10:
            return 321;
        case 11:
            return 322;
        case 12:
            return 323;
        case 13:
            return 324;
        case 14:
            return 325;
        case 15:
            return 326;
        case 16:
            return 342;
        case 17:
            return 343;
        case 18:
            return 344;
        case 22:
            return 346;
        case 23:
            return 347;
        case 24:
            return 348;
        case 25:
            return 349;
        case 26:
            return 350;
        case 27:
            return 351;
        case 28:
            return 352;
        case 29:
            return 353;
        case 30:
            return 355;
        case 31:
            return 356;
        case 32:
            return 372;
        case 33:
            return 357;
        case 34:
            return 358;
        case 35:
            return 359;
        case 36:
            return 360;
        case 37:
            return 361;
        case 38:
            return 362;
        case 39:
            return 363;
        case 40:
            return 364;
        case 41:
            return 365;
        case 42:
            return 366;
        case 43:
            return 367;
        case 44:
            return 368;
        case 45:
            return 369;
        case 46:
            return 371;
        default:
            return -1;
    }
}

// 0x000b41c0
BOOL __stdcall GameIsBackendOnScreen(void* backend)
{
    // GTA SA virtual address: thiscall backend, raw EAX normalized to BOOL.
    int result = 0;
    // clang-format off
    __asm {
        mov ecx,backend
        mov edx,534540h
        call edx
        mov result,eax
    }
    // clang-format on
    return result != 0;
}

// R5 address to verify
void GameInitializePlayerPedTables()
{
    memset(g_gamePlayerPeds, 0, sizeof(g_gamePlayerPeds));
    memset(g_gamePlayerControllerState, 0, sizeof(g_gamePlayerControllerState));
}

// Native byte index is unchecked;210..255 reaches the adjacent controller state.
// R5 address to verify
void* __stdcall GameGetPlayerPedUnchecked(BYTE player)
{
    return g_gamePlayerPeds[player];
}

// R5 address to verify
void __stdcall GameSetPlayerControllerWords(BYTE player, DWORD first, DWORD second, DWORD third, DWORD fourth)
{
    if (player < 210)
    {
        *(DWORD*)&g_gamePlayerControllerState[player][0] = first;
        *(DWORD*)&g_gamePlayerControllerState[player][4] = second;
        *(DWORD*)&g_gamePlayerControllerState[player][8] = third;
        *(DWORD*)&g_gamePlayerControllerState[player][12] = fourth;
    }
}

// R5 address to verify
BYTE* __stdcall GameGetPlayerControlFlags(BYTE player)
{
    return player < 210 ? g_gamePlayerControllerState[player] : 0;
}

// R5 address to verify
BYTE __stdcall GameFindPlayerIndexByClump(void* clump)
{
    BYTE player = 0;
    do
    {
        void* ped = g_gamePlayerPeds[player];
        if (ped)
        {
            void* object = *(void**)((BYTE*)ped + 0x18);
            if (object && object == clump)
                return player;
        }
        ++player;
    }
    while (player != 210);
    return 0;
}

// Native byte index is unchecked, unlike the existing bounded flags getter.
// R5 address to verify
DWORD __stdcall GameGetPlayerFlagsUnchecked(BYTE player)
{
    return g_gamePlayerFlags[player];
}

// 0x000b44c0
void __stdcall GameSetPlayerFlag(BYTE player, DWORD value)
{
    g_gamePlayerFlags[player] = value;
}

// 0x000aba70
CPed::CPed()
{
    m_nHandle = 1;
    m_pGamePed = GameFindLocalPed();
    m_pGameEntity = GameFindLocalPed();
    m_nPlayerNumber = 0;
    GameAssignPlayerPed(0, m_pGamePed);
    Scripting::ProcessCommand(&g_pedCommand087e, m_nHandle, 1);
    Scripting::ProcessCommand(&g_pedCommand0446, m_nHandle, 0);
    unknown2a8 = 1;
    unknown2ac = 1;
    m_arrow = 0;
    m_parachuteObject = 0;
    m_bUrinating = 0;
    m_dancing = 0;
    m_bDancing = 0;
    m_danceStyle = 0;
    m_bUsingCellphone = 0;
    m_lastDanceMove = 0;
    m_stuffType = 0;
    m_stuffObject = 0;
    m_drunkLevel = 0;
    m_blockPedInputAt1C = 0;
    m_blockPedInputAt24 = 0;
    m_blockPedInputAt20 = 0;
    for (int i = 0; i < 10; i++)
    {
        m_accessoryOccupied[i] = FALSE;
        m_accessoryObjects[i] = 0;
        memset(&m_accessoryInfo[i], 0, 52);
    }
    m_aimMarker = 0;
}

// 0x000abc20
CameraAim* CPed::GetCameraAim()
{
    return AimStuff::GetInternalAim();
}

// 0x000abc30
void CPed::SetAim(const CameraAim* aim)
{
    AimStuff::SetAim(m_nPlayerNumber, aim);
}

// 0x000abc50
BYTE CPed::GetCurrentWeapon()
{
    if (!m_pGamePed)
        return 0;
    if (!GamePoolPedGetAt(m_nHandle))
        return 0;
    DWORD weapon;
    Scripting::ProcessCommand(&g_pedGetCurrentWeaponCommand, m_nHandle, &weapon);
    return (BYTE)weapon;
}

// 0x000abc90
inline DWORD CPed::GetVehicleRef()
{
    if (!m_pGamePed)
        return 0;
    void* vehicle = *(void**)((BYTE*)m_pGamePed + 0x58c);
    return GamePoolVehicleGetIndex(vehicle);
}

// 0x000abcb0
void CPed::DeleteArrow()
{
    if (m_arrow)
    {
        Scripting::ProcessCommand(&g_pedDeleteArrowCommand, m_arrow);
    }
    m_arrow = 0;
}

// 0x000abce0
BOOL CPed::IsOnScreen()
{
    return m_pGamePed ? GameIsBackendOnScreen(m_pGamePed) : FALSE;
}

// 0x000abd00
void CPed::SetImmunities(DWORD bullet, DWORD fire, DWORD explosion, DWORD collision, DWORD melee)
{
    if (m_pGamePed && GamePoolPedGetAt(m_nHandle))
        Scripting::ProcessCommand(&g_pedImmunitiesCommand, m_nHandle, bullet, fire, explosion, collision, melee);
}

// 0x000abd50
float CPed::GetHealth()
{
    if (!m_pGamePed)
        return g_objectScaleLowerBound;
    return *(float*)((BYTE*)m_pGamePed + 0x540);
}

// 0x000abd70
void CPed::SetHealth(float health)
{
    if (m_pGamePed)
        *(DWORD*)((BYTE*)m_pGamePed + 0x540) = *(DWORD*)&health;
}

// 0x000abd90
float CPed::GetArmour()
{
    if (!m_pGamePed)
        return g_objectScaleLowerBound;
    return *(float*)((BYTE*)m_pGamePed + 0x548);
}

// 0x000abdb0
void CPed::SetArmour(float armour)
{
    if (m_pGamePed)
        *(DWORD*)((BYTE*)m_pGamePed + 0x548) = *(DWORD*)&armour;
}

// 0x000abdd0
DWORD CPed::GetFlags()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped)
        return (DWORD)ped;
    return *(DWORD*)(ped + 0x46c);
}

// 0x000ae2e0
const char* CPed::GetLoadedShoppingDataSubsection()
{
    if (!m_pGamePed)
        return 0;
    // GTA SA virtual address: 0x00a9a7d8; returns the address, not a pointer loaded there.
    return GamePoolPedGetAt(m_nHandle) ? (const char*)0xa9a7d8 : 0;
}

// 0x000abdf0
void CPed::SetFlags(DWORD flags)
{
    if (m_pGamePed)
        *(DWORD*)((BYTE*)m_pGamePed + 0x46c) = flags;
}

// 0x000abe10
BOOL CPed::IsDead()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (ped && *(float*)(ped + 0x540) > g_objectScaleLowerBound)
        return FALSE;
    return TRUE;
}

// 0x000abe40
BYTE CPed::GetState()
{
    return *((BYTE*)m_pGamePed + 0x530);
}

// 0x000abe50
void CPed::SetState(BYTE state)
{
    if (m_pGamePed)
        *(DWORD*)((BYTE*)m_pGamePed + 0x530) = state;
}

// 0x000abe70
BOOL CPed::IsInVehicle()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped)
        return (BOOL)ped;
    return (*(DWORD*)(ped + 0x46c) >> 8) & 1;
}

// 0x000abf10
void CPed::ForceRotation(float rotation)
{
    if (m_pGamePed && GamePoolPedGetAt(m_nHandle))
    {
        *(float*)((BYTE*)m_pGamePed + 0x55c) = GameHeadingToRadians(rotation);
        *(float*)((BYTE*)m_pGamePed + 0x558) = GameHeadingToRadians(rotation);
    }
}

// 0x000abf60
void CPed::SetRotation(float rotation)
{
    if (m_pGamePed && GamePoolPedGetAt(m_nHandle))
    {
        *(float*)((BYTE*)m_pGamePed + 0x55c) = GameHeadingToRadians(rotation);
        *(float*)((BYTE*)m_pGamePed + 0x558) = GameHeadingToRadians(rotation);
        Scripting::ProcessCommand(&g_pedRotationCommand, m_nHandle, (double)rotation);
    }
}

// 0x000abfc0
BOOL CPed::IsPassenger()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    BYTE* vehicle = *(BYTE**)(ped + 0x58c);
    if (vehicle && (*(DWORD*)(ped + 0x46c) & 0x100) && (*(void**)(vehicle + 0x460) != ped || *(WORD*)(vehicle + 0x22) == 0x23a || *(WORD*)(vehicle + 0x22) == 0x239))
        return TRUE;
    return FALSE;
}

// 0x000ac000
void* CPed::GetVehicle()
{
    return *(void**)((BYTE*)m_pGamePed + 0x58c);
}

// 0x000ac010
void CPed::ClearWeapons()
{
    void* ped = m_pGamePed;
    *g_clientCrashPedContext = m_nPlayerNumber;
    if (ped)
    {
        // clang-format off
        // GTA SA virtual address: 0x005e6320, unchecked backend ECX, no stack arguments.
        __asm { mov ecx,ped
            mov eax,0x5e6320
            call eax
        }
        // clang-format on
    }
    *g_clientCrashPedContext = 0;
}

// 0x000ac060
void CPed::SetArmedWeapon(DWORD weapon, BYTE direct)
{
    if (m_pGamePed && GamePoolPedGetAt(m_nHandle))
    {
        *g_clientCrashPedContext = m_nPlayerNumber;
        AimStuff::UpdateLocalSkills();
        AimStuff::ApplyPlayerSkills(m_nPlayerNumber);
        void* ped = m_pGamePed;
        if ((!ped || !(*(DWORD*)((BYTE*)ped + 0x46c) & 0x100)) && !direct)
        {
            Scripting::ProcessCommand(&g_pedSetArmedWeaponCommand, m_nHandle, weapon);
        }
        else
        {
            DWORD dwPed = (DWORD)ped;
            if (dwPed)
            {
                // GTA SA virtual address: CPed::SetCurrentWeapon 0x005e6280, thiscall.
                // clang-format off
                _asm mov ecx, dwPed
                _asm push weapon
                _asm mov edx, 0x5e6280
                _asm call edx
                // clang-format on
            }
        }
        AimStuff::ApplyLocalSkills();
        *g_clientCrashPedContext = 0;
    }
}

// 0x000ac110
void CPed::RemoveWeaponWhenEnteringVehicle()
{
    void* ped = m_pGamePed;
    if (ped)
    {
        // clang-format off
        // GTA SA virtual address: 0x005e6370, backend ECX, argument0.
        __asm { mov ecx,ped
            push 0
            mov edx,0x5e6370
            call edx
        }
        // clang-format on
    }
}

// 0x000ac140
inline void* CPed::GetCurrentWeaponSlot()
{
    if (m_pGamePed)
        return (BYTE*)m_pGamePed + 0x5a0 + ((BYTE*)m_pGamePed)[0x718] * 0x1c;
    return 0;
}

// 0x000ac160
BOOL CPed::CurrentWeaponHasAmmo()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped)
        return TRUE;
    BYTE* slot = (BYTE*)((DWORD)ped + 0x5a0 + *(ped + 0x718) * 0x1c);
    if (!slot)
        return TRUE;
    DWORD weapon = *(DWORD*)slot;
    if (weapon <= 15 || weapon == 46 || *(DWORD*)(slot + 0x0c))
        return TRUE;
    return FALSE;
}

// 0x000ac1a0
float CPed::GetDistanceToEntity(CEntity* entity)
{
    CMatrix first, second;
    GetMatrix(&first);
    entity->GetMatrix(&second);
    const double z = (double)first.position.z - second.position.z;
    const double y = (double)first.position.y - second.position.y;
    const double x = (double)first.position.x - second.position.x;
    return (float)sqrt(x * x + y * y + z * z);
}

// 0x000ac200
int CPed::GetVehicleSeatIndex()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (ped[0x530] == 50)
    {
        BYTE* vehicle = *(BYTE**)(ped + 0x58c);
        if (vehicle)
        {
            BYTE** seats = (BYTE**)(vehicle + 0x460);
            if (seats[0] == ped) return 0;
            if (seats[1] == ped) return 1;
            if (seats[2] == ped) return 2;
            if (seats[3] == ped) return 3;
            if (seats[4] == ped) return 4;
            if (seats[5] == ped) return 5;
            if (seats[6] == ped) return 6;
            if (seats[7] == ped) return 7;
        }
    }
    return -1;
}

// 0x000ac290
void CPed::PutIntoVehicle(int vehicle, int seat)
{
    if (!m_pGamePed || !GamePoolVehicleGetAt(vehicle) || !GamePoolPedGetAt(m_nHandle))
        return;
    if (GetCurrentWeapon() == 46)
        SetArmedWeapon(0, 0);
    BYTE* backend = (BYTE*)GamePoolVehicleGetAt(vehicle);
    // GTA SA virtual address: excluded vehicle vtable.
    if (*(float*)(backend + 0x4c0) == g_objectScaleLowerBound || *(DWORD*)backend == 0x863c40)
        return;
    if ((GameGetVehicleSubtype(backend) == 1 || GameGetVehicleSubtype(backend) == 2) && seat > (int)*(backend + 0x488))
        return;
    if (seat == 0)
    {
        BYTE* driver = *(BYTE**)(backend + 0x460);
        if (driver && (*(DWORD*)(driver + 0x46c) & 0x100))
            return;
        Scripting::ProcessCommand(&g_pedWarpDriverCommand, m_nHandle, vehicle);
    }
    else
        Scripting::ProcessCommand(&g_pedWarpPassengerCommand, m_nHandle, vehicle, (DWORD)seat - 1u);
    void* ped = m_pGamePed;
    if (ped == GameFindLocalPed() && (*(DWORD*)((BYTE*)ped + 0x46c) & 0x100))
        g_pGame->m_pCamera->Restore();
    if (g_pNetGame)
    {
        BYTE* pools = *(BYTE**)((BYTE*)g_pNetGame + 0x3de);
        CVehiclePool* pool = *(CVehiclePool**)(pools + 0x0);
        WORD id = pool->Find(backend);
        if (id == 0xffff || id > 2000)
            return;
        CVehicle* wrapper = pool->Get(id);
        if (wrapper && wrapper->IsTrainPart() && m_pGamePed == GameFindLocalPed())
            Scripting::ProcessCommand(&g_pedTrainCameraCommand, wrapper->m_nHandle, 3, 2);
    }
}

// 0x000ac410
void CPed::EnterVehicle(int vehicle, BOOL passenger)
{
    if (!m_pGamePed)
        return;
    BYTE* backend = (BYTE*)GamePoolVehicleGetAt(vehicle);
    if (!backend || !GamePoolPedGetAt(m_nHandle))
        return;
    g_pedVehicleEntryFlag = 1;
    if ((BYTE)GetCurrentWeapon() == 46)
        SetArmedWeapon(0, 0);
    if (passenger)
    {
        if (*(WORD*)(backend + 0x22) == 570 && m_pGamePed == GameFindLocalPed())
            Scripting::ProcessCommand(&g_pedWarpPassengerCommand, m_nHandle, vehicle, -1);
        else
            Scripting::ProcessCommand(&g_pedEnterPassengerCommand, m_nHandle, vehicle, 3000, -1);
    }
    else
        Scripting::ProcessCommand(&g_pedEnterDriverCommand, m_nHandle, vehicle, 3000);
}

// 0x000ac4e0
void CPed::ExitVehicle()
{
    if (!m_pGamePed || !GamePoolPedGetAt(m_nHandle))
        return;
    if (!(*(DWORD*)((BYTE*)m_pGamePed + 0x46c) & 0x100))
        return;
    if (!GetVehicleRef())
        return;
    BYTE* vehicle = (BYTE*)GamePoolVehicleGetAt(GetVehicleRef());
    if (!vehicle)
        return;
    WORD model = *(WORD*)(vehicle + 0x22);
    if (model == 570 || model == 538)
        return;
    Scripting::ProcessCommand(&g_pedExitVehicleCommand, m_nHandle, GetVehicleRef());
}

// 0x000ac570
void CPed::WarpFromVehicle(float x, float y, float z)
{
    if (GamePoolPedGetAt(m_nHandle) && m_pGamePed && (*(DWORD*)((BYTE*)m_pGamePed + 0x46c) & 0x100))
        Scripting::ProcessCommand(&g_pedWarpFromVehicle, m_nHandle, (double)x, (double)y, (double)z);
}

// 0x000ac5d0
int CPed::GetVehicleTransitionTaskState()
{
    if (!GamePoolPedGetAt(m_nHandle) || !m_pGamePed)
        return 0;
    BYTE* tasks = *(BYTE**)((BYTE*)m_pGamePed + 0x47c);
    if (!tasks)
        return 0;
    void* task = *(void**)(tasks + 0x10);
    if (!task)
        return 0;
    DWORD type = GameGetTaskType(task);
    if (type == 700 || type == 712)
        return 2;
    if (type == 701 || type == 713)
        return 1;
    return 0;
}

// 0x000ac640
BOOL CPed::HasLeaveCarTask()
{
    if (!GamePoolPedGetAt(m_nHandle) || !m_pGamePed)
        return FALSE;
    BYTE* tasks = *(BYTE**)((BYTE*)m_pGamePed + 0x47c);
    if (!tasks)
        return FALSE;
    void* task = *(void**)(tasks + 0x10);
    if (task && GameGetTaskType(task) == 704)
        return TRUE;
    return FALSE;
}

// 0x000ac690
BOOL CPed::IsDucking()
{
    if (!GamePoolPedGetAt(m_nHandle) || !m_pGamePed)
        return FALSE;
    return (*(DWORD*)((BYTE*)m_pGamePed + 0x46c) >> 26) & 1;
}

// 0x000ac6c0
void CPed::ClearTasksIfOnFoot()
{
    if (!GamePoolPedGetAt(m_nHandle) || !m_pGamePed)
        return;
    if (*(DWORD*)((BYTE*)m_pGamePed + 0x46c) & 0x100)
        return;
    if (IsDucking())
        return;
    void* tasks = *(void**)((BYTE*)m_pGamePed + 0x47c);
    if (tasks)
    {
        // clang-format off
        // GTA SA virtual address: task-manager thiscall, argument 0.
        __asm {
            push 0
            mov ecx,tasks
            mov edx,601230h
            call edx
        }
        // clang-format on
    }
}

// 0x000ac720
void CPed::ClearDuckingFlag()
{
    if (!GamePoolPedGetAt(m_nHandle) || !m_pGamePed)
        return;
    *(DWORD*)((BYTE*)m_pGamePed + 0x46c) &= 0xfbffffff;
}

// 0x000ac750
void CPed::SetSpawnInfo(const CVector* position, float rotation)
{
    // GTA SA spawn state.
    *(WORD*)0xa4326c = 0;
    DWORD* destination = (DWORD*)0xa43318;
    const DWORD* coordinates = (const DWORD*)position;
    memcpy(destination, coordinates, 4);
    destination[1] = coordinates[1];
    destination[2] = coordinates[2];
    DWORD rotationBits;
    memcpy(&rotationBits, &rotation, sizeof(rotationBits));
    *(DWORD*)0xa432e8 = rotationBits;
    *(DWORD*)0xa432c0 = 0;
}

// 0x000ac790
void CPed::SetControllable(BOOL enabled)
{
    if (!GamePoolPedGetAt(m_nHandle))
        return;
    if (!enabled)
    {
        Scripting::ProcessCommand(&g_pedControllableCommand, (DWORD)m_nPlayerNumber, 0);
        Scripting::ProcessCommand(&g_pedFreezeCommand, m_nHandle, 1);
    }
    else
    {
        Scripting::ProcessCommand(&g_pedControllableCommand, (DWORD)m_nPlayerNumber, 1);
        Scripting::ProcessCommand(&g_pedFreezeCommand, m_nHandle, 0);
        if (m_pGamePed && (*(DWORD*)((BYTE*)m_pGamePed + 0x46c) & 0x100))
            return;
        CMatrix matrix;
        GetMatrix(&matrix);
        Teleport(matrix.position.x, matrix.position.y, matrix.position.z);
    }
}

// 0x000ac850
BYTE CPed::GetDeathInfo(WORD* killer)
{
    BYTE reason;
    WORD id;
    CVehiclePool* vehicles;
    CPlayerPool* players;

    if (g_pNetGame)
    {
        vehicles = ((CNetGame*)g_pNetGame)->pools->vehicles;
        players = ((CNetGame*)g_pNetGame)->pools->players;
    }
    else
    {
        *killer = 0xffff;
        return 0xff;
    }

    if (m_pGamePed)
    {
        BYTE* ped = (BYTE*)m_pGamePed;
        reason = ped[0x760];
        if (reason < 43 || reason == 50 || reason == 51)
        {
            if (*(void**)(ped + 0x764))
            {
                id = players->Find(*(void**)(ped + 0x764));
                if (id != 0xffff)
                {
                    *killer = id;
                    return reason;
                }
                else if (vehicles->Find(*(void**)((BYTE*)m_pGamePed + 0x764)) != 0xffff)
                {
                    BYTE* vehicle = *(BYTE**)((BYTE*)m_pGamePed + 0x764);
                    id = players->Find(*(void**)(vehicle + 0x460));
                    if (id != 0xffff)
                    {
                        *killer = id;
                        return reason;
                    }
                }
            }
            *killer = 0xffff;
            return 0xff;
        }
        else
        {
            if (reason == 53)
            {
                *killer = 0xffff;
                return 53;
            }
            else if (reason == 49)
            {
                if (*(void**)(ped + 0x764))
                {
                    if (vehicles->Find(*(void**)(ped + 0x764)) != 0xffff)
                    {
                        BYTE* vehicle = *(BYTE**)((BYTE*)m_pGamePed + 0x764);
                        id = players->Find(*(void**)(vehicle + 0x460));
                        if (id != 0xffff)
                        {
                            *killer = id;
                            return 49;
                        }
                    }
                }
            }
            else if (reason == 54)
            {
                if (*(void**)(ped + 0x764))
                {
                    if (vehicles->Find(*(void**)(ped + 0x764)) != 0xffff)
                    {
                        BYTE* vehicle = *(BYTE**)((BYTE*)m_pGamePed + 0x764);
                        id = players->Find(*(void**)(vehicle + 0x460));
                        if (id != 0xffff)
                        {
                            *killer = id;
                            return 54;
                        }
                    }
                    else
                    {
                        *killer = 0xffff;
                        return 54;
                    }
                }
            }
        }
    }
    *killer = 0xffff;
    return 0xff;
}

// 0x000aca10
void* CPed::GetFloor()
{
    if (!m_pGamePed || (*(DWORD*)((BYTE*)m_pGamePed + 0x46c) & 0x100) || !GamePoolPedGetAt(m_nHandle))
        return 0;
    CVector origin, target;
    origin.x = (*(CMatrix**)((BYTE*)m_pGamePed + 0x14))->position.x;
    origin.y = (*(CMatrix**)((BYTE*)m_pGamePed + 0x14))->position.y;
    origin.z = (*(CMatrix**)((BYTE*)m_pGamePed + 0x14))->position.z - 0.25f;
    target.x = origin.x;
    target.y = origin.y;
    target.z = origin.z - 1.75f;
    BYTE collision[52];
    void* entity;
    GameProcessLineOfSightRaw(&origin, &target, collision, &entity, 0, 1, 0, 1, 0, 0, 0, 0);
    return entity;
}

// 0x000acb10
void CPed::HandsUp()
{
    if (m_pGamePed && !(*(DWORD*)((BYTE*)m_pGamePed + 0x46c) & 0x100) && CEntity::DoesExist() && GamePoolPedGetAt(m_nHandle))
        Scripting::ProcessCommand(&g_pedHandsUpCommand, m_nHandle, -2);
}

// 0x000acb60
BOOL CPed::DoesHandsUp()
{
    if (m_pGamePed && !(*(DWORD*)((BYTE*)m_pGamePed + 0x46c) & 0x100) && CEntity::DoesExist() && GamePoolPedGetAt(m_nHandle))
    {
        BYTE* manager = *(BYTE**)((BYTE*)m_pGamePed + 0x47c);
        BYTE* task = *(BYTE**)(manager + 0x10);
        // GTA SA virtual address: task vtable0x0085a29c.
        if (task)
            return *(DWORD*)task == 0x85a29c;
    }
    return FALSE;
}

// 0x000acbc0
void CPed::HoldObject(DWORD object)
{
    if (m_pGamePed && CEntity::DoesExist() && GamePoolPedGetAt(m_nHandle))
    {
        void* ped = m_pGamePed;
        // clang-format off
        // GTA SA virtual address: 0x005e4390, ECX backend, arguments object/1.
        __asm { push 1
            push object
            mov ecx,ped
            mov ebx,0x5e4390
            call ebx
        }
        // clang-format on
    }
}

// 0x000acc10
BOOL CPed::HasJumpTask()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped || (*(DWORD*)(ped + 0x46c) & 0x100))
        return FALSE;
    // Native task-manager pointer is unchecked here.
    void* task = *(void**)(*(BYTE**)(ped + 0x47c) + 0x10);
    return task ? GameGetTaskType(task) == 211 : FALSE;
}

// R5 address to verify
BOOL CPed::HasFightTask()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped || (*(DWORD*)(ped + 0x46c) & 0x100))
        return FALSE;
    // Native task-manager pointer is unchecked here.
    void* task = *(void**)(*(BYTE**)(ped + 0x47c) + 0x18);
    return task ? GameGetTaskType(task) == 1016 : FALSE;
}

// 0x000acc90
BOOL CPed::HasFallAndGetUpTask()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped || (*(DWORD*)(ped + 0x46c) & 0x100))
        return FALSE;
    // Native task-manager pointer is unchecked here.
    void* task = *(void**)(*(BYTE**)(ped + 0x47c) + 0x4);
    return task ? GameGetTaskType(task) == 208 : FALSE;
}

// 0x000accd0
BOOL CPed::HasInWaterTask()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (ped && !(*(DWORD*)(ped + 0x46c) & 0x100))
    {
        void* task = *(void**)(*(BYTE**)(ped + 0x47c) + 0xc);
        if (task)
            return GameGetTaskType(task) == 0x10c;
    }
    return FALSE;
}

// 0x000acd10
void CPed::EnableJetpack()
{
    if (m_pGamePed)
    {
        *g_clientCrashPedContext = m_nPlayerNumber;
        CMatrix* matrix = *(CMatrix**)((BYTE*)m_pGamePed + 0x14);
        Teleport(matrix->position.x, matrix->position.y, matrix->position.z);
        // GTA SA virtual address: 0x00439600, no stack arguments.
        // clang-format off
        _asm mov eax, 0x439600
        _asm call eax
        // clang-format on
        *g_clientCrashPedContext = 0;
    }
}

// 0x000acd60
void CPed::DisableJetpack()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (ped && !(*(DWORD*)(ped + 0x46c) & 0x100))
    {
        BYTE* manager = *(BYTE**)(ped + 0x47c);
        void* task = *(void**)(manager + 0x10);
        // GTA SA virtual addresses: vtable0x008705c4 and callee0x006801d0.
        if (task && *(DWORD*)task == 0x8705c4)
        {
            void* backendTask = task;
            // clang-format off
            __asm { mov ecx,backendTask
                mov edx,0x6801d0
                push 1
                call edx
            }
            // clang-format on
            manager = *(BYTE**)((BYTE*)m_pGamePed + 0x47c);
            *(DWORD*)(manager + 0x10) = 0;
        }
    }
}

// 0x000acdc0
BOOL CPed::HasJetpack()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped || (*(DWORD*)(ped + 0x46c) & 0x100))
        return FALSE;
    BYTE* tasks = *(BYTE**)(ped + 0x47c);
    BYTE* task = *(BYTE**)(tasks + 0x10);
    // GTA SA virtual address: 0x008705c4, native task vtable comparison.
    if (!task)
        return FALSE;
    return *(DWORD*)task == 0x8705c4;
}

// R5 address to verify
BOOL CPed::HasAimTarget()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped)
        return FALSE;
    if (*(DWORD*)(ped + 0x500) || m_lastDanceMove)
        return TRUE;
    return FALSE;
}

// 0x000ace40
BOOL CPed::HasDanceStyle()
{
    return m_danceStyle != 0;
}

// 0x000ace50
void CPed::SetSecondaryPoseState(DWORD state)
{
    m_danceStyle = state;
    if (state)
    {
        m_blockPedInputAt24 = 1;
        m_blockPedInputAt1C = 1;
        m_blockPedInputAt20 = 1;
    }
    else
    {
        m_blockPedInputAt24 = 0;
        m_blockPedInputAt1C = 0;
        m_blockPedInputAt20 = 0;
    }
}

// 0x000ace90
void CPed::ProcessSecondaryPoseWeapon()
{
    if (!m_danceStyle || !m_pGamePed || !GamePoolPedGetAt(m_nHandle))
        return;
    DWORD weapon;
    Scripting::ProcessCommand(&g_pedGetCurrentWeaponCommand, m_nHandle, &weapon);
    if ((BYTE)weapon)
        SetArmedWeapon(0, 0);
}

// 0x000acef0
BOOL CPed::HasDanceState()
{
    return m_bDancing != 0;
}

// 0x000acf00
void CPed::SetDancePoseState(DWORD state)
{
    m_bDancing = state;
    m_blockPedInputAt20 = state != 0;
}

// 0x000acf20
void CPed::ProcessDancePoseWeapon()
{
    if (!m_bDancing)
        return;
    if (g_deviceObjectEdit && ((CObjectEdit*)g_deviceObjectEdit)->IsEnabled())
        m_blockPedInputAt20 = 0;
    if (!m_pGamePed || !GamePoolPedGetAt(m_nHandle))
        return;
    DWORD weapon;
    Scripting::ProcessCommand(&g_pedGetCurrentWeaponCommand, m_nHandle, &weapon);
    if ((BYTE)weapon)
        SetArmedWeapon(0, 0);
}

// 0x000acf90
BOOL CPed::EnablePassengerDrivebyMode()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped || !(*(DWORD*)(ped + 0x46c) & 0x100) || !*(void**)(ped + 0x58c))
        return FALSE;
    DWORD weapon = (BYTE)GetCurrentWeapon();
    if (weapon == 46)
    {
        SetArmedWeapon(0, 0);
        return FALSE;
    }
    SetArmedWeapon(weapon, 0);
    Scripting::ProcessCommand(&g_pedBehaviorDrivebyCommand, m_nHandle, -1, -1, 0.0, 0.0, 0.0, 300.0, 8, 1, 20);
    return TRUE;
}

// 0x000ad030
BOOL CPed::HasGangDrivebyTask()
{
    if (!m_pGamePed || !GamePoolPedGetAt(m_nHandle))
        return FALSE;
    void* task = *(void**)(*(BYTE**)((BYTE*)m_pGamePed + 0x47c) + 0x10);
    if (task && GameGetTaskType(task) == 1022)
        return TRUE;
    return FALSE;
}

// 0x000ad080
void CPed::StopGangDrivebyTask()
{
    if (!m_pGamePed || !GamePoolPedGetAt(m_nHandle))
        return;
    void* task = *(void**)(*(BYTE**)((BYTE*)m_pGamePed + 0x47c) + 0x10);
    if (!task || GameGetTaskType(task) != 1022)
        return;
    // clang-format off
    // GTA SA virtual address: original task teardown, thiscall/1.
    __asm {
        mov ecx,task
        mov edx,6275e0h
        push 1
        call edx
    }
    // clang-format on
    // Native reloads the backend and task manager after teardown.
    *(DWORD*)(*(BYTE**)((BYTE*)m_pGamePed + 0x47c) + 0x10) = 0;
}

// 0x000adb70
const char* CPed::GetAnimationForDance(int move)
{
    if (m_dancing)
    {
        int style = *(int*)m_danceMoveState;
        if (style >= 0 && style <= 2)
        {
            if (GetModelTable28() != 5 && GetModelTable28() != 22)
                return (const char*)((DWORD)g_pedDanceMoveTables + 0x100 + ((DWORD)move << 4));
            return (const char*)((DWORD)g_pedDanceMoveTables + ((DWORD)move << 4));
        }
        if (style == 3)
            return (const char*)((DWORD)g_pedDanceMoveTables + 0x200 + ((DWORD)move << 4));
    }
    return "";
}

// 0x000ad0f0
void CPed::ExtinguishPedAndVehicleFire()
{
    if (m_pGamePed)
    {
        void* state = *(void**)((BYTE*)m_pGamePed + 0x730);
        if (state)
        {
            // clang-format off
            // GTA SA virtual address: 0x005393f0, ECX raw state/no arguments.
            __asm { mov ecx,state
                mov eax,0x5393f0
                call eax
            }
            // clang-format on
        }
        BYTE* ped = (BYTE*)m_pGamePed;
        if (*(DWORD*)(ped + 0x46c) & 0x100)
        {
            BYTE* vehicle = *(BYTE**)(ped + 0x58c);
            if (vehicle)
            {
                state = *(void**)(vehicle + 0x490);
                if (state)
                {
                    // clang-format off
                    __asm { mov ecx,state
                        mov eax,0x5393f0
                        call eax
                    }
                    // clang-format on
                }
            }
        }
    }
}

// 0x000ad150
WORD CPed::GetCurrentWeaponTotalAmmo()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (ped)
    {
        DWORD slot = (DWORD)ped + 0x5a0 + (DWORD)ped[0x718] * 28;
        if (slot)
        {
            DWORD weapon = *(DWORD*)slot;
            if (weapon > 15 && weapon != 46)
                return *(WORD*)(slot + 0xc);
        }
        return 0xffff;
    }
    return 0;
}

// 0x000ad190
void* CPed::GetWeaponSlot(DWORD weapon)
{
    BYTE* ped = (BYTE*)m_pGamePed;
    BYTE index;
    if (ped)
    {
        DWORD id = weapon;
        index = 0;
        do
        {
            if (*(DWORD*)(ped + 0x5a0 + index * 0x1c) == id)
                goto found;
        }
        while (++index < 13);
    }
    return 0;

found:
    return ped + 0x5a0 + index * 0x1c;
}

// 0x000ad1d0
void CPed::SetWalkStyle(const char* name)
{
    if (m_pGamePed)
        Scripting::ProcessCommand(&g_pedBehaviorWalkStyleCommand, m_nHandle, name);
}

// 0x000ad200
void CPed::SetMoney(int amount)
{
    Scripting::ProcessCommand(&g_pedCommand03fe, m_nHandle, 0);
    Scripting::ProcessCommand(&g_pedCommand03fe, m_nHandle, amount);
}

// 0x000ad230
void CPed::ApplyAnimation(const char* name, const char* library, float speed, DWORD loop, DWORD lockX, DWORD lockY, DWORD freeze, int time)
{
    int attempts = 0;
    if (!m_pGamePed || !GamePoolPedGetAt(m_nHandle))
        return;
    if (_stricmp(library, "SEX") == 0)
        return;
    if (!g_pGame->IsAnimationLoaded(library))
    {
        g_pGame->RequestAnimation(library);
        if (!g_pGame->IsAnimationLoaded(library))
        {
            do
            {
                Sleep(1);
                if (++attempts == 15)
                    return;
            }
            while (!g_pGame->IsAnimationLoaded(library));
        }
    }
    Scripting::ProcessCommand(&g_pedApplyAnimationCommand, m_nHandle, name, library, (double)speed, loop, lockX, lockY, freeze, time);
}

// R5 address to verify
BOOL CPed::IsPerformingAnimation(const char* name)
{
    if (m_pGamePed && Scripting::ProcessCommand(&g_pedIsPerformingAnimationCommand, m_nHandle, name))
        return TRUE;
    return FALSE;
}

// 0x000ad340
void CPed::LinkToInterior(BYTE interior, BOOL refresh)
{
    if (!m_pGamePed)
        return;
    if (m_nPlayerNumber == 0)
    {
        Scripting::ProcessCommand(&g_pedSelectInteriorCommand, (DWORD)interior);
        Scripting::ProcessCommand(&g_pedLinkInteriorCommand, m_nHandle, (DWORD)interior);
        if (refresh)
        {
            CMatrix matrix;
            GetMatrix(&matrix);
            Scripting::ProcessCommand(&g_pedRefreshInteriorCommand, (double)matrix.position.x, (double)matrix.position.y);
        }
    }
    else
        Scripting::ProcessCommand(&g_pedLinkInteriorCommand, m_nHandle, (DWORD)interior);
}

// 0x000ad3e0
void CPed::DestroyParachute()
{
    if (m_parachuteObject)
    {
        Scripting::ProcessCommand(&g_pedDetachParachute, m_parachuteObject, 0.0, 0.0, 0.0, 0);
        Scripting::ProcessCommand(&g_pedParachuteCleanupCommand, m_parachuteObject);
        m_parachuteObject = 0;
    }
}

// 0x000ad440
void CPed::CheckParachuteWeapon()
{
    if (!GamePoolPedGetAt(m_nHandle) || !DoesExist() || !m_parachuteObject)
        return;
    if ((BYTE)GetCurrentWeapon() == 46)
        return;
    Scripting::ProcessCommand(&g_pedDetachParachute, m_parachuteObject, 0.0, 0.0, 0.0, 0);
    Scripting::ProcessCommand(&g_pedDestroyParachute, m_parachuteObject);
    m_parachuteObject = 0;
}

// 0x000ad4d0
BOOL CPed::OpenParachute()
{
    if (m_parachuteObject)
        return TRUE;
    CMatrix matrix;
    GetMatrix(&matrix);
    Scripting::ProcessCommand(&g_pedBehaviorCreateObjectCommand, 3131, (double)matrix.position.x, (double)matrix.position.y, (double)matrix.position.z, &m_parachuteObject);
    if (!GamePoolObjectGetAt(m_parachuteObject))
    {
        m_parachuteObject = 0;
        return FALSE;
    }
    Scripting::ProcessCommand(&g_pedBehaviorAttachCommand, m_parachuteObject, m_nHandle, 0.0, 0.0, 0.0, 0.0,
                              0.0, 0.0);
    Scripting::ProcessCommand(&g_pedBehaviorObjectFlagCommand, m_parachuteObject, 0);
    Scripting::ProcessCommand(&g_pedBehaviorObjectScalarCommand, m_parachuteObject, 0.0);
    Scripting::ProcessCommand(&g_pedBehaviorObjectAnimationCommand, m_parachuteObject, "PARA_OPEN_O", "PARACHUTE", 1000.0, 0, 1);
    Scripting::ProcessCommand(&g_pedBehaviorObjectFlagCommand, m_parachuteObject, 1);
    Scripting::ProcessCommand(&g_pedBehaviorObjectScalarCommand, m_parachuteObject, 1.0);
    return TRUE;
}

extern "C"
{
    // MSVC CRT x87 conversion helper, provided by selected runtime.
    // 0x000c7444
    __int64 __cdecl _ftol2();
}

// 0x000ad620
void CPed::ProcessParachuteEvent(const char* name)
{
    if (!m_pGamePed || !GamePoolPedGetAt(m_nHandle))
        return;
    DWORD weapon;
    Scripting::ProcessCommand(&g_pedGetCurrentWeaponCommand, m_nHandle, &weapon);
    if ((BYTE)weapon != 46)
        return;
    if (!strcmp(name, "PARA_OPEN"))
    {
        if (!OpenParachute())
            return;
        CMatrix matrix;
        GetMatrix(&matrix);
        if (!GameFindLocalPed())
            return;
        CMatrix* local = *(CMatrix**)((BYTE*)GameFindLocalPed() + 0x14);
        CVector effect;
        effect.x = (matrix.position.x - local->position.x) * 0.1f + local->position.x;
        effect.y = (matrix.position.y - local->position.y) * 0.1f + local->position.y;
        effect.z = (matrix.position.z - local->position.z) * 0.1f + local->position.z;
        Scripting::ProcessCommand(&g_pedBehaviorEffectCommand, effect.x, effect.y, effect.z, 1039);
    }
    else if (!strcmp(name, "PARA_DECEL"))
    {
        if (!OpenParachute())
            return;
        Scripting::ProcessCommand(&g_pedBehaviorObjectAnimationCommand, m_parachuteObject, "PARA_DECEL_O", "PARACHUTE", 1.0, 1, 1);
    }
    else if (!strcmp(name, "PARA_FLOAT"))
    {
        if (!OpenParachute())
            return;
        Scripting::ProcessCommand(&g_pedBehaviorObjectAnimationCommand, m_parachuteObject, "PARA_FLOAT_O", "PARACHUTE", 1.0, 1, 1);
    }
    else if (!strcmp(name, "PARA_STEERR"))
    {
        if (!OpenParachute())
            return;
        Scripting::ProcessCommand(&g_pedBehaviorObjectAnimationCommand, m_parachuteObject, "PARA_STEERR_O", "PARACHUTE", 1.0, 1, 1);
    }
    else if (!strcmp(name, "PARA_STEERL"))
    {
        if (!OpenParachute())
            return;
        Scripting::ProcessCommand(&g_pedBehaviorObjectAnimationCommand, m_parachuteObject, "PARA_STEERL_O", "PARACHUTE", 1.0, 1, 1);
    }
    else if (!strcmp(name, "PARA_LAND_WATER"))
    {
        if (!OpenParachute())
            return;
        Scripting::ProcessCommand(&g_pedBehaviorObjectAnimationCommand, m_parachuteObject, "PARA_LAND_WATER_O", "PARACHUTE", 1.0, 0, 1);
    }
}

// 0x000ad860
BOOL CPed::IsOnGround()
{
    return m_pGamePed && (*((BYTE*)m_pGamePed + 0x46c) & 3) ? TRUE : FALSE;
}

// 0x000ad880
void CPed::ResetDamageEntity()
{
    if (m_pGamePed)
    {
        *(DWORD*)((BYTE*)m_pGamePed + 0x764) = 0;
        *(DWORD*)((BYTE*)m_pGamePed + 0x760) = 255;
    }
}

// 0x000ad8b0
void CPed::RemoveWeaponModel(int weapon)
{
    if (m_pGamePed)
    {
        DWORD dwPed = (DWORD)m_pGamePed;
        DWORD dwInfo = (DWORD)g_pGame->GetWeaponInfo(weapon, 1);
        // GTA SA virtual address: 0x005e3990, ECX backend, argument weapon model.
        // clang-format off
        _asm mov ebx, dwInfo
        _asm mov eax, [ebx + 0xc]
        _asm push eax
        _asm mov ecx, dwPed
        _asm mov edx, 0x5e3990
        _asm call edx
        // clang-format on
    }
}

// 0x000ad8f0
float CPed::GetAimZ()
{
    if (m_pGamePed)
    {
        DWORD state = *(DWORD*)((BYTE*)m_pGamePed + 0x480);
        float z;
        // clang-format off
        _asm mov eax, state
        _asm mov ebx, [eax+0x54]
        _asm mov z, ebx
        // clang-format on
        return z;
    }
    return g_objectScaleLowerBound;
}

// 0x000ad930
void CPed::SetAimZ(float value)
{
    if (!_isnan(value) && !(value > 100.0f) && !(value < (-100.0f)) && m_pGamePed)
    {
        DWORD state = *(DWORD*)((BYTE*)m_pGamePed + 0x480);
        // clang-format off
        _asm mov eax, state
        _asm mov ebx, value
        _asm mov [eax+0x54], ebx
        // clang-format on
    }
}

// 0x000ad9a0
void* CPed::GetContactEntity()
{
    return *(void**)((BYTE*)m_pGamePed + 0x584);
}

// 0x000ad9b0
void* CPed::GetContactVehicle()
{
    return *(void**)((BYTE*)m_pGamePed + 0x568);
}

// 0x000ad9c0
inline DWORD CPed::GetModelTable28()
{
    if (!m_pGamePed)
        return 0xffffffff;
    return GameReadPedModelTable28(((EntityBackendPrefix*)m_pGamePed)->model);
}

// 0x000ad9e0
inline DWORD CPed::GetModelTable24()
{
    if (!m_pGamePed)
        return 0xffffffff;
    return GameReadPedModelTable24(((EntityBackendPrefix*)m_pGamePed)->model);
}

// 0x000ada00
BOOL CPed::PerformingCustomAnimation()
{
    if (!m_pGamePed)
        return FALSE;
    else if (!CEntity::DoesExist())
        return FALSE;
    else
    {
        BYTE* tasks = *(BYTE**)((BYTE*)m_pGamePed + 0x47c);
        return *(DWORD*)(tasks + 0x10) != 0;
    }
}

// 0x000ada40
BOOL CPed::HasNamedAnimationTask()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    // GTA SA virtual address: excluded backend vtable.
    void* clump = 0;
    if (ped && *(DWORD*)ped != 0x863c40)
        clump = *(void**)(ped + 0x18);
    if (!clump)
        return FALSE;
    void* task = *(void**)(*(BYTE**)(ped + 0x47c) + 0x10);
    if (!task)
        return FALSE;
    if (GameGetTaskType(task) != 401)
    {
        while ((task = GameGetTaskChild(task)) != 0)
        {
            if (GameGetTaskType(task) == 401)
                break;
        }
        if (!task || GameGetTaskType(task) != 401)
            return FALSE;
    }
    return TRUE;
}

// 0x000adad0
void CPed::StartDancing(int style)
{
    if (style < 0 || style > 3)
        return;
    m_dancing = 1;
    *(DWORD*)m_danceMoveState = style;
    if (m_nPlayerNumber == 0)
        ApplyAnimation(g_pedDanceNames[style], g_pedDanceLibraries[style], 16.0f, 1, 0, 0, 0, -1);
}

// The native callers expand the same backend bone lookup with stack-resident inputs.
// clang-format off
// SA-MP inlined validity check: wrapper present and still in GTA's ped pool.
#define IsPedValid(ped) ((ped)->m_pGamePed ? (DWORD)GamePoolPedGetAt((ped)->m_nHandle) : 0)

#define READ_MAPPED_BONE_ID(ped, index, output) \
    _asm mov edi, ped \
    _asm mov eax, index \
    _asm mov edx, [edi + eax * 4 + 0x488] \
    _asm mov eax, [edx + 0x14] \
    _asm mov output, eax
// clang-format on

// 0x000abe90
__declspec(naked) float CPed::GetRotation()
{
    // clang-format off
    __asm { sub esp,0x40
        push esi
        mov esi,ecx
        mov eax,[esi+0x2a4]
        test eax,eax
        jz no_rotation
        mov eax,[esi+0x44]
        push eax
        call GamePoolPedGetAt
        test eax,eax
        jnz rotation_matrix
    no_rotation:
        fld dword ptr [g_objectScaleLowerBound]
        pop esi
        add esp,0x40
        ret
    rotation_matrix:
        lea ecx,[esp+4]
        push ecx
        mov ecx,esi
        call CEntity::GetMatrix
        fld dword ptr [esp+0x14]
        fchs
        fld dword ptr [esp+0x18]
        fpatan
        fmul dword ptr [g_entityRadiansToDegrees]
        fcom dword ptr [g_objectScaleLowerBound]
        fnstsw ax
        test ah,5
        jp rotation_upper
        fadd dword ptr [g_anglePeriod]
        pop esi
        add esp,0x40
        ret
    rotation_upper:
        fcom dword ptr [g_anglePeriod]
        fnstsw ax
        test ah,1
        jnz rotation_done
        fsub dword ptr [g_anglePeriod]
    rotation_done:
        pop esi
        add esp,0x40
        ret
    }
    // clang-format on
}

// 0x000acac0
__declspec(naked) void* CPed::GetCurrentWeaponInfo()
{
    // clang-format off
    // Preserve the native uninitialized output slot on a null-backend path.
    __asm { mov eax,[ecx+0x2a4]
        sub esp,8
        test eax,eax
        jz weapon_info_return
        test eax,eax
        jz no_weapon_slot
        movzx ecx,byte ptr [eax+0x718]
        imul ecx,ecx,0x1c
        lea eax,[ecx+eax+0x5a0]
        jmp query_weapon_info
    no_weapon_slot:
        xor eax,eax
    query_weapon_info:
        mov edx,[eax]
        mov ecx,g_pGame
        push ebx
        push 1
        push edx
        call CGame::GetWeaponInfo
        mov [esp+8],eax
        mov ebx,[esp+8]
        lea eax,[ebx+0x24]
        mov [esp+4],eax
        pop ebx
    weapon_info_return:
        mov eax,[esp]
        add esp,8
        ret
    }
    // clang-format on
}

// 0x000adb20
void CPed::StopDancing()
{
    CMatrix matrix;
    m_dancing = 0;
    GetMatrix(&matrix);
    Teleport(matrix.position.x, matrix.position.y, matrix.position.z);
}

// 0x000adb60
BOOL CPed::DoesDancing()
{
    return m_dancing != 0;
}

// 0x000adc00
void CPed::DropStuff()
{
    if (m_stuffObject)
    {
        Scripting::ProcessCommand(&g_pedDropStuff, m_nHandle, m_stuffObject, 0.0, 0.0, 0.0, 6, 16, "NULL", "NULL", 0);
        m_stuffObject = 0;
    }
    CMatrix matrix;
    GetMatrix(&matrix);
    Teleport(matrix.position.x, matrix.position.y, matrix.position.z);
    m_stuffType = 0;
}

// 0x000adc90
DWORD CPed::GetHeldObjectType()
{
    return m_stuffType;
}

// 0x000adca0
BOOL CPed::ApplyStuff()
{
    if (!m_stuffType)
        return FALSE;
    else if (!m_pGamePed)
        return FALSE;
    else if (!CEntity::DoesExist())
        return FALSE;
    KeyPad* keys;
    if (!m_nPlayerNumber)
        keys = KeyStuff::GetInternalKeys();
    else
        keys = KeyStuff::GetPlayerKeys(m_nPlayerNumber);
    SetArmedWeapon(0, 0);
    if (m_nPlayerNumber || PerformingCustomAnimation() || !keys->keys1[17])
        return FALSE;
    DWORD type = m_stuffType;
    if (type == 1 || type == 2 || type == 3)
    {
        if (GetModelTable28() == 5 || GetModelTable28() == 22)
            ApplyAnimation("dnk_stndF_loop", "BAR", 4.0f, 0, 0, 0, 0, -1);
        else
            ApplyAnimation("dnk_stndM_loop", "BAR", 4.0f, 0, 0, 0, 0, -1);
        // Native reload after ApplyAnimation, modular add followed by signed upper bound.
        if (m_stuffType != 3)
        {
            if ((int)(m_drunkLevel += 1250u) > 50000)
                m_drunkLevel = 50000;
        }
        return TRUE;
    }
    if (type == 4)
    {
        ApplyAnimation("smkcig_prtl", "GANGS", 700.0f, 0, 0, 0, 0, 2750);
        return TRUE;
    }
    return FALSE;
}

// 0x000addf0
void CPed::ProcessDrunk()
{
    float delta = 0.0f;
    int level = (int)m_drunkLevel;
    if (level > 2000 && !m_nPlayerNumber)
    {
        int shake = (int)(level * 0.02f);
        if (shake > 250) shake = 250;
        else if (shake < 5) shake = 0;
        Scripting::ProcessCommand(&g_pedDrunkShakeCommand, 0, shake);
        if ((int)m_drunkLevel > 2000)
        {
            BYTE* ped = (BYTE*)m_pGamePed;
            if (ped && (*(DWORD*)(ped + 0x46c) & 0x100) && !IsPassenger())
            {
                BYTE* vehicle = *(BYTE**)(ped + 0x58c);
                if (vehicle)
                {
                    if (!g_pedDrunkVehicleTick || GetTickCount() - g_pedDrunkVehicleTick > 200u)
                    {
                        int outcome = rand() % 40;
                        if (outcome >= 20)
                        {
                            if (outcome > 30)
                            {
                                if ((int)m_drunkLevel < 5000) delta = 0.012f;
                                else delta = 0.015f;
                            }
                            else
                            {
                                delta = -0.012f;
                                if ((int)m_drunkLevel >= 5000) delta = -0.015f;
                            }
                        }
                        if (FloatOffset(*(float*)(vehicle + 0x44), 0.0f) > 0.05f ||
                            FloatOffset(*(float*)(vehicle + 0x48), 0.0f) > 0.05f)
                            *(float*)(vehicle + 0x58) += delta;
                        g_pedDrunkVehicleTick = GetTickCount();
                    }
                }
            }
        }
        --m_drunkLevel;
    }
    else if (2000 >= level && !m_nPlayerNumber)
    {
        if (level > 0)
            m_drunkLevel = (DWORD)(level - 1);
        Scripting::ProcessCommand(&g_pedDrunkShakeCommand, 0, 0);
    }
}

// 0x000adfa0
DWORD CPed::GetDrunkLevel()
{
    return m_drunkLevel;
}

// 0x000adfb0
void CPed::SetDrunkLevel(DWORD level)
{
    m_drunkLevel = level;
}

// 0x000adfc0
void CPed::OnUnusedAction(DWORD param1, DWORD param2, DWORD param3)
{
    (void)param1;
    (void)param2;
    (void)param3;
}

// 0x000adfd0
void CPed::ApplyCommandTask(const char* name, int p1, int p2, int p3, const CVector* p4, int p5, float p6, int p7, int p8, int p9)
{
    void* ped = m_pGamePed;
    if (ped)
    {
        // clang-format off
        // GTA SA virtual addresses: receiver0x00c15448, callee0x00618970.
        __asm { push p9
            push p8
            push p7
            push p6
            push p5
            push p4
            push p3
            push p2
            push p1
            push ped
            push name
            mov ecx,0xc15448
            mov edx,0x618970
            call edx
        }
        // clang-format on
    }
}

// 0x000ae020
void CPed::DestroyCommandTask()
{
    if (m_pGamePed)
    {
        BYTE* manager = *(BYTE**)((BYTE*)m_pGamePed + 0x47c);
        void* task = *(void**)(manager + 0x2c);
        g_pedCommandTaskSnapshot = task;
        if (task)
        {
            // clang-format off
            // GTA SA virtual address: 0x00639330, ECX published task, argument1.
            __asm { mov ecx,g_pedCommandTaskSnapshot
                mov edx,0x639330
                push 1
                call edx
            }
            // clang-format on
            manager = *(BYTE**)((BYTE*)m_pGamePed + 0x47c);
            *(DWORD*)(manager + 0x2c) = 0;
        }
    }
}

// 0x000ae070
void CPed::EnableCellphone(BOOL enabled)
{
    if (m_pGamePed)
    {
        m_bUsingCellphone = enabled;
        Scripting::ProcessCommand(&g_pedCellphoneCommand, m_nHandle, enabled);
    }
}

// 0x000ae0a0
BOOL CPed::UsingCellphone()
{
    return m_bUsingCellphone;
}

// R5 address to verify
DWORD CPed::GetFightingStyle()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped)
        return (DWORD)ped;
    return ped[0x72d];
}

// 0x000ae0d0
void CPed::SetFightingStyle(int style)
{
    if (m_pGamePed)
        Scripting::ProcessCommand(&g_pedFightingStyleCommand, m_nHandle, style, 6);
}

// 0x000ae100
void CPed::StartUrinating()
{
    if (!m_pGamePed || !GamePoolPedGetAt(m_nHandle) || m_bUrinating)
        return;
    if (m_nPlayerNumber == 0)
        ApplyAnimation("PISS_LOOP", "PAULNMAC", 4.0f, 1, 0, 0, 0, -1);
    Scripting::ProcessCommand(&g_pedCreateUrinationEffectCommand, "PETROLCAN", m_nHandle, 0.0, 0.57999998331069946, (-0.079999998211860657),
                              0.0, 0.0099999997764825821, 0.0, 1, (DWORD*)m_urinationEffectHandle);
    Scripting::ProcessCommand(&g_pedStartUrinationEffectCommand, *(DWORD*)m_urinationEffectHandle);
    m_bUrinating = 1;
}

// 0x000ae1e0
void CPed::StopUrinating()
{
    if (m_pGamePed && GamePoolPedGetAt(m_nHandle) && m_bUrinating)
    {
        DWORD* effect = (DWORD*)m_urinationEffectHandle;
        if (*effect)
        {
            Scripting::ProcessCommand(&g_pedStopUrinationEffectCommand, *effect);
            *effect = 0;
        }
        CMatrix matrix;
        GetMatrix(&matrix);
        Teleport(matrix.position.x, matrix.position.y, matrix.position.z);
        m_bUrinating = 0;
    }
}

// 0x000ae260
BOOL CPed::DoesUrinating()
{
    return m_bUrinating;
}

// 0x000ae270
void CPed::ProcessVehicleHorn()
{
    if (!m_pGamePed || !GamePoolPedGetAt(m_nHandle))
        return;
    KeyPad* keys;
    BYTE player = m_nPlayerNumber;
    if (!player)
        keys = KeyStuff::GetInternalKeys();
    else
        keys = KeyStuff::GetPlayerKeys(player);
    BYTE* ped = (BYTE*)m_pGamePed;
    BYTE* vehicle = *(BYTE**)(ped + 0x58c);
    if (vehicle && (*(DWORD*)(ped + 0x46c) & 0x100) && *(void**)(vehicle + 0x460) == ped)
        *(BYTE*)(vehicle + 0x514) = *(WORD*)((BYTE*)keys + 0x24) != 0;
}

// 0x000ae300
void CPed::LoadShoppingDataSubsection(const char* name)
{
    if (strlen(name) <= 8)
    {
        // GTA SA virtual address: 0x0049bbe0, cdecl.
        // clang-format off
        _asm push name
        _asm mov edx, 0x49bbe0
        _asm call edx
        _asm pop edx
        // clang-format on
    }
}

// 0x000ae380
void CPed::SetBackendShoppingName(const char* name)
{
    if (!IsPedValid(this))
        return;
    DWORD ped = (DWORD)m_pGamePed;
    if (name && strlen(name))
    {
        if (strlen(name) > 31)
            return;
        memset(g_pedShoppingName, 0, 32);
        strncpy(g_pedShoppingName, name, 32);
        // clang-format off
        _asm mov eax, ped
        _asm mov ebx, offset g_pedShoppingName
        _asm mov [eax+0x78c], ebx
        // clang-format on
    }
    else
    {
        // clang-format off
        _asm mov eax, ped
        _asm mov byte ptr [eax+0x78c], 0
        // clang-format on
    }
}

// 0x000ae450
void CPed::SetWeaponSkill(int skill, WORD value)
{
    BYTE player = m_nPlayerNumber;
    if (!player)
        return AimStuff::SetLocalSkill(skill, value);
    AimStuff::SetPlayerSkill(player, skill, value);
}

// 0x000ae480
DWORD CPed::GetBonePosition(int bone, CVector* position)
{
    void* backend = m_pGamePed;
    // GTA SA virtual addresses: excluded vtable0x00863c40, callee0x005e4280.
    if (!backend)
        goto invalid;
    else if (*(DWORD*)backend == 0x863c40)
    {
invalid:
        return 0;
    }
    void* ped = backend;
    DWORD result;
    // clang-format off
    __asm { push 0
        push bone
        push position
        mov ecx,ped
        mov edx,0x5e4280
        call edx
        mov result,eax
    }
    // clang-format on
    return result;
}

// Raw quaternion DWORDs from the native animation-frame tables.

// 0x000ae4d0
DWORD CPed::GetTransformedBonePosition(DWORD first, DWORD second)
{
    void* backend = m_pGamePed;
    if (!backend)
        goto invalid;
    else if (*(DWORD*)backend == 0x863c40)
    {
invalid:
        return 0;
    }
    void* ped = backend;
    DWORD result;
    // clang-format off
    // GTA SA virtual address: thiscall backend(second,first,0).
    __asm {
        push 0
        push first
        push second
        mov ecx,ped
        mov edx,5e01c0h
        call edx
        mov result,eax
    }
    // clang-format on
    return result;
}

// R5 address to verify
void CPed::ResetLocalControlWord()
{
    // GTA SA virtual address: local control word.
    *(WORD*)0xb7cedc = 0;
}

// 0x000ae530
void CPed::UpdateClumpAnimations(float timeStep, DWORD onScreen)
{
    if (!m_pGamePed)
        return;
    void* clump = GetRwObject();
    if (clump)
        GameRwUpdateClumpAnimations(clump, timeStep, onScreen);
}

// 0x000ae560
void CPed::ApplyClumpAnimation(int mode, DWORD first, DWORD second, DWORD third)
{
    BYTE* ped = (BYTE*)m_pGamePed;
    void* rwObject = 0;
    if (ped && *(DWORD*)ped != 0x863c40)
        rwObject = *(void**)(ped + 0x18);
    if (!rwObject)
        return;
    void* clump = rwObject;
    // GTA SA virtual addresses: native clump animation backends.
    // clang-format off
    if (mode == 1)
    {
        _asm push second
        _asm push first
        _asm push clump
        _asm mov edx, 0x4d3aa0
        _asm call edx
        _asm add esp, 12
    }
    else if (mode == 2)
    {
        _asm push third
        _asm push second
        _asm push first
        _asm push clump
        _asm mov edx, 0x4d4610
        _asm call edx
        _asm add esp, 16
    }
    // clang-format on
}

// R5 address to verify
BYTE* CPed::GetControlFlags()
{
    return m_nPlayerNumber ? GameGetPlayerControlFlags(m_nPlayerNumber) : 0;
}

// 0x000ae5f0
DWORD CPed::PackAnimationTask(const void* task)
{
    const BYTE* data = (const BYTE*)task;
    WORD index = GameFindAnimation((const char*)data + 0x28, (const char*)data + 0x10);
    BYTE speed = (BYTE)(int)*(const float*)(data + 0x38);
    DWORD flags = *(const DWORD*)(data + 0x5c);
    BYTE loop = 0;
    BYTE lockX = 0;
    BYTE lockY = 0;
    BYTE direction = 0;
    BYTE freeze = 1;
    if (flags & 2)
        loop = 1;
    if (flags & 0x40)
        lockX = 1;
    if (flags & 0x80)
        lockY = 1;
    if (flags & 8)
        freeze = 0;

    int time = *(const int*)(data + 0x40);
    if (time > 0)
        direction = 2;
    else if (time == 0)
        direction = 0;
    else if (time < 0)
        direction = 1;

    DWORD packed = (direction << 1) | freeze;
    packed = (packed << 1) | lockY;
    packed = (packed << 1) | lockX;
    packed = (packed << 1) | loop;
    packed = (packed << 8) | speed;
    return (packed << 16) | (DWORD)(int)(short)index;
}

// 0x000ae6a0
DWORD CPed::PackQueuedAnimation()
{
    DWORD key = GameGetAnimationGroupKey(g_hookQueuedAnimationGroup, g_hookQueuedAnimationId);
    short index = (short)GameFindAnimationByKey(key);
    BYTE speed = (BYTE)(int)*(float*)&g_hookQueuedAnimationBlend;
    return (DWORD)(int)index | ((0xffff8000u | (DWORD)speed) << 16);
}

// 0x000ae6e0
void* CPed::FindAnimationTask()
{
    void* task = *(void**)(*(BYTE**)((BYTE*)m_pGamePed + 0x47c) + 0x10);
    if (!task)
        return 0;
    if (GameGetTaskType(task) == 401 || GameGetTaskType(task) == 934)
        return task;
    task = GameGetTaskChild(task);
    while (task)
    {
        if (GameGetTaskType(task) == 401 || GameGetTaskType(task) == 934)
        {
            // Native repeats the matching-child type tests before returning it.
            if (task && (GameGetTaskType(task) == 401 || GameGetTaskType(task) == 934))
                return task;
            return 0;
        }
        task = GameGetTaskChild(task);
    }
    return 0;
}

// 0x000ae790
DWORD CPed::GetPackedAnimation()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped)
        return 0;
    if (*(DWORD*)ped == 0x863c40)
        return 0;
    if (!*(void**)(ped + 0x18))
        return 0;
    void* task = FindAnimationTask();
    return task ? PackAnimationTask(task) : PackQueuedAnimation();
}

// 0x000ae7d0
void CPed::ApplyPackedAnimation(DWORD packed)
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped || *(DWORD*)ped == 0x863c40 || !*(void**)(ped + 0x18))
        return;
    short index = (short)packed;
    packed >>= 16;
    int time = 0;
    float speed = (float)(packed & 0xff);
    packed >>= 8;
    BYTE loop = packed & 1;
    packed >>= 1;
    BYTE lockX = packed & 1;
    packed >>= 1;
    BYTE lockY = packed & 1;
    packed >>= 1;
    BYTE freeze = packed & 1;
    packed >>= 1;
    BYTE direction = packed & 3;
    if (direction == 2)
        time = 1;
    else if (direction == 1)
        time = -1;
    else if (direction == 0)
        time = 0;
    char* combined = GameGetAnimationName(index);
    char library[32], name[32];
    memset(library, 0, sizeof(library));
    memset(name, 0, sizeof(name));
    if (combined)
    {
        char* separator = strchr(combined, ':');
        if (separator)
        {
            // Retain native unbounded split/copy behavior; do not add truncation.
            strncpy(library, combined, separator - combined);
            strcpy(name, separator + 1);
            ApplyAnimation(name, library, speed, loop, lockX, lockY, freeze, time);
        }
    }
    if (!strcmp(library, "PARACHUTE"))
        ProcessParachuteEvent(name);
}

// 0x000ae960
inline int CPed::GetBoneId(int bone)
{
    DWORD ped = (DWORD)m_pGamePed;
    int id;
    READ_MAPPED_BONE_ID(ped, bone, id)
    return id;
}

// 0x000ae990
DWORD CPed::GetBoneHierarchyFlags()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    void* rwObject = 0;
    if (ped && *(DWORD*)ped != 0x863c40)
        rwObject = *(void**)(ped + 0x18);
    if (!rwObject)
        return 0;
    void* clump = rwObject;
    DWORD result;
    // GTA SA virtual address: GetAnimHierarchyFromSkinClump.
    DWORD dwFunc = 0x734a40;
    // clang-format off
    _asm push clump
    _asm mov edx, dwFunc
    _asm call edx
    _asm pop edx
    _asm mov edx, [eax]
    _asm mov result, edx
    // clang-format on
    return result;
}

// 0x000ae9e0
int CPed::GetBoneCount()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    void* rwObject = 0;
    if (ped && *(DWORD*)ped != 0x863c40)
        rwObject = *(void**)(ped + 0x18);
    if (!rwObject)
        return 0;
    void* clump = rwObject;
    DWORD result;
    // GTA SA virtual address: GetAnimHierarchyFromSkinClump.
    DWORD dwFunc = 0x734a40;
    // clang-format off
    _asm push clump
    _asm mov edx, dwFunc
    _asm call edx
    _asm pop edx
    _asm mov edx, [eax + 4]
    _asm mov result, edx
    // clang-format on
    return (int)result;
}

// 0x000aea30
CMatrix* CPed::GetBoneMatrices()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    void* rwObject = 0;
    if (ped && *(DWORD*)ped != 0x863c40)
        rwObject = *(void**)(ped + 0x18);
    if (!rwObject)
        return 0;
    void* clump = rwObject;
    CMatrix* result;
    // GTA SA virtual address: GetAnimHierarchyFromSkinClump.
    DWORD dwFunc = 0x734a40;
    // clang-format off
    _asm push clump
    _asm mov edx, dwFunc
    _asm call edx
    _asm pop edx
    _asm mov edx, [eax + 8]
    _asm mov result, edx
    // clang-format on
    return result;
}

// 0x000aea80
void CPed::GetBoneMatrixById(CMatrix* out, int bone)
{
    BYTE* ped = (BYTE*)m_pGamePed;
    // GTA SA virtual address: excluded vtable 0x00863c40.
    if (!ped || *(DWORD*)ped == 0x863c40)
        return;
    void* clump = *(void**)(ped + 0x18);
    if (!clump)
        return;
    // GTA SA virtual addresses: hierarchy lookup and US/EU bone-index lookup.
    struct
    {
        const BYTE* volatile matrices;
        volatile int index;
        void* clump;
        BYTE* hierarchy;
        DWORD hierarchyFunction;
        DWORD indexFunction;
    } lookup;
    lookup.clump = clump;
    lookup.hierarchy = 0;
    lookup.hierarchyFunction = 0x734a40;
    lookup.indexFunction = 0x7c51a0;
    if (g_gameVersion != 1)
        lookup.indexFunction = 0x7c51e0;
    _asm push lookup.clump
    _asm mov edx, lookup.hierarchyFunction
    _asm call edx
    _asm pop edx
    _asm mov lookup.hierarchy, eax
    _asm push bone
    _asm push lookup.hierarchy
    _asm mov edx, lookup.indexFunction
    _asm call edx
    _asm pop edx
    _asm pop edx
    _asm mov lookup.index, eax
    _asm mov eax, lookup.hierarchy
    _asm mov edx, [eax + 8]
    _asm mov lookup.matrices, edx
    DWORD offset = (DWORD)lookup.index * sizeof(CMatrix);
    const BYTE* source = lookup.matrices;
    source += offset;
    memcpy(out, source, sizeof(CMatrix));
}

// 0x000aeb10
void CPed::SetBoneMatrixById(const CMatrix* matrix, int bone)
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped || *(DWORD*)ped == 0x863c40)
        return;
    void* clump = *(void**)(ped + 0x18);
    if (!clump)
        return;
    // GTA SA virtual addresses: hierarchy lookup and US/EU bone-index lookup.
    volatile struct
    {
        volatile int index;
        void* clump;
        BYTE* hierarchy;
        DWORD hierarchyFunction;
        DWORD indexFunction;
        BYTE* volatile matrices;
    } lookup;
    lookup.clump = clump;
    lookup.hierarchy = 0;
    lookup.hierarchyFunction = 0x734a40;
    lookup.indexFunction = 0x7c51a0;
    if (g_gameVersion != 1)
        lookup.indexFunction = 0x7c51e0;
    _asm push lookup.clump
    _asm mov edx, lookup.hierarchyFunction
    _asm call edx
    _asm pop edx
    _asm mov lookup.hierarchy, eax
    _asm push bone
    _asm push lookup.hierarchy
    _asm mov edx, lookup.indexFunction
    _asm call edx
    _asm pop edx
    _asm pop edx
    _asm mov lookup.index, eax
    _asm mov eax, lookup.hierarchy
    _asm mov edx, [eax + 8]
    _asm mov lookup.matrices, edx
    _asm mov eax, lookup.index
    _asm mov edi, lookup.matrices
    _asm mov esi, matrix
    _asm shl eax, 6
    _asm add edi, eax
    _asm mov ecx, 0x10
    _asm mov lookup.matrices, edi
    _asm rep movsd
    ((CMatrix*)lookup.matrices)->flags &= 0xfffdfffc;
}

// 0x000aebb0
inline void* CPed::GetBoneQuaternion(int bone)
{
    BYTE* ped = (BYTE*)m_pGamePed;
    DWORD clumpCheck = 0;
    // GTA SA virtual address: excluded vtable 0x00863c40.
    if (ped && *(DWORD*)ped != 0x863c40)
        clumpCheck = *(DWORD*)(ped + 0x18);
    if (!clumpCheck)
        return 0;
    DWORD clump = clumpCheck;
    BYTE* hierarchy = 0;
    // GTA SA virtual address: clump animation hierarchy lookup.
    DWORD getHierarchy = 0x734a40;
    // clang-format off
    _asm push clump
    _asm mov edx, getHierarchy
    _asm call edx
    _asm pop edx
    _asm mov hierarchy, eax
    // clang-format on
    BYTE* animation = *(BYTE**)(hierarchy + 0x20);
    return animation + 0x4c + *(DWORD*)(animation + 0x24) * bone;
}

// 0x000aec10
void CPed::GetBoneMatrix(CMatrix* out, int bone)
{
    GetBoneMatrixById(out, GetBoneId(bone));
}

// R5 address to verify
void CPed::SetBoneMatrix(const CMatrix* matrix, int bone)
{
    DWORD dwPed = (DWORD)m_pGamePed;
    int id;
    // clang-format off
    _asm mov edi, dwPed
    _asm mov eax, bone
    _asm mov edx, [edi + eax * 4 + 0x488]
    _asm mov eax, [edx + 0x14]
    _asm mov id, eax
    // clang-format on
    SetBoneMatrixById(matrix, id);
}

// 0x000aec90
__forceinline void CPed::UpdateBoneMatrices()
{
    void* ped = m_pGamePed;
    if (ped)
    {
        // clang-format off
        // GTA SA virtual address: native thiscall backend.
        __asm {
            mov ecx,ped
            mov eax,532b20h
            call eax
        }
        // clang-format on
    }
}

// 0x000aecb0
void CPed::ApplySecondaryPose()
{
    for (int i = 0; i < 12; i++)
    {
        PedPoseQuaternion* destination = (PedPoseQuaternion*)GetBoneQuaternion(g_pedSecondaryPose[i][0]);
        if (destination)
            *destination = *(const PedPoseQuaternion*)&g_pedSecondaryPose[i][1];
    }
    void* backend = m_pGamePed;
    if (backend)
    {
        // clang-format off
        // GTA SA virtual address: update ped bone matrices, thiscall.
        __asm {
            mov ecx,backend
            mov eax,532b20h
            call eax
        }
        // clang-format on
    }
}

// 0x000aed60
float CPed::GetArmBoneDistance()
{
    CMatrix first, second;
    memset(&first, 0, 64);
    memset(&second, 0, 64);
    int leftBone = 5;
    DWORD leftPed = (DWORD)m_pGamePed;
    int leftId;
    READ_MAPPED_BONE_ID(leftPed, leftBone, leftId)
    GetBoneMatrixById(&first, leftId);
    int rightBone = 6;
    DWORD rightPed = (DWORD)m_pGamePed;
    int rightId;
    READ_MAPPED_BONE_ID(rightPed, rightBone, rightId)
    GetBoneMatrixById(&second, rightId);
    return GameDistanceBetweenPoints(first.position.x, first.position.y, first.position.z, second.position.x, second.position.y, second.position.z);
}

// 0x000aee30
BOOL CPed::HasAccessory()
{
    for (int i = 0; i < 10; ++i)
        if (m_accessoryOccupied[i] == 1)
            return TRUE;
    return FALSE;
}

// 0x000aee50
void CPed::DeleteAccessory(int index)
{
    if (index < 0 || index >= 10 || m_accessoryOccupied[index] != 1)
        return;
    if (m_accessoryObjects[index])
    {
        delete (CEntity*)m_accessoryObjects[index];
        m_accessoryObjects[index] = 0;
    }
    memset(&m_accessoryInfo[index], 0, sizeof(m_accessoryInfo[index]));
    m_accessoryOccupied[index] = 0;
}

// 0x000aeeb0
BOOL CPed::GetAccessoryState(int index)
{
    if (index < 0 || index >= 10)
        return FALSE;
    return m_accessoryOccupied[index] == 1;
}

// 0x000aeee0
void CPed::GetAimOffsetMatrix(CMatrix* matrix)
{
    int bone = 2;
    DWORD ped = (DWORD)m_pGamePed;
    int id;
    READ_MAPPED_BONE_ID(ped, bone, id)
    GetBoneMatrixById(matrix, id);
    CameraAim* aim = AimStuff::GetInternalAim();
    // Native float constants at RVAs 0011b31c and 0011f384.
    matrix->position.x = aim->front.x * 0.04f + matrix->position.x;
    matrix->position.y = aim->front.y * 0.04f + matrix->position.y;
    matrix->position.z = matrix->position.z + 0.08f;
}

// 0x000aef60
void* CPed::GetAimedPed()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    // GTA SA virtual address: excluded vtable0x00863c40.
    if (!ped)
        return 0;
    if (*(DWORD*)ped == 0x863c40)
        return 0;
    if (!*(DWORD*)(ped + 0x18))
        return 0;
    return *(void**)(ped + 0x79c);
}

// 0x000aef90
void CPed::DrawBoneIds()
{
    int bone = 0;
    if (!g_deviceLabel)
        return;
    g_deviceLabel->Begin();
    CMatrix matrix;
    for (; bone != 64; ++bone)
    {
        GetBoneMatrixById(&matrix, bone);
        CVector position;
        memcpy(&position, &matrix.position, 12);
        char text[256];
        sprintf(text, "%d", bone);
        g_deviceLabel->Draw(&position, text, 0xffffffff, 1, 0);
    }
    g_deviceLabel->End();
}

// 0x000af020
void CPed::DrawMappedBoneIds()
{
    int bone = 1;
    if (!g_deviceLabel)
        return;
    g_deviceLabel->Begin();
    CMatrix matrix;
    do
    {
        int index = bone;
        DWORD ped = (DWORD)m_pGamePed;
        int id;
        READ_MAPPED_BONE_ID(ped, index, id)
        GetBoneMatrixById(&matrix, id);
        CVector position;
        memcpy(&position, &matrix.position, 12);
        char text[256];
        sprintf(text, "%d", bone);
        g_deviceLabel->Draw(&position, text, 0xffffffff, 1, 0);
    } while (++bone <= 18);
    g_deviceLabel->End();
}

// 0x000af0f0
void CPed::DrawAnimationFrameIds()
{
    int bone = 0;
    if (!g_deviceLabel)
        return;
    CMatrix matrix;
    GetMatrix(&matrix);
    g_deviceLabel->Begin();
    CVector transformed;
    do
    {
        BYTE* frame = (BYTE*)GetBoneQuaternion(bone);
        if (frame)
        {
            CVector position;
            GameTransformPoint(&transformed, &matrix, (CVector*)(frame + 0x10));
            position = transformed;
            char text[256];
            sprintf(text, "%d", bone);
            g_deviceLabel->Draw(&position, text, 0xffffffff, 1, 0);
        }
    }
    while (++bone != 30);
    g_deviceLabel->End();
}

// 0x000af1f0
void CPed::UpdateAndDrawBoneIds()
{
    UpdateBoneMatrices();
    DrawBoneIds();
}

// 0x000af220
float CPed::GetRootPoseFactor()
{
    void* quaternion = GetBoneQuaternion(0);
    if (!quaternion)
        return 0.0f;
    CVector axis = {0, 0, 0};
    float angle = 0.0f;
    GameQueryRwQuaternionAngle(quaternion, &axis, &angle);
    // Native returns the subtraction in extended ST0, without a float spill.
    return 1.0f - axis.z;
}

// 0x000af280
void CPed::SetBulletData(PedBulletData* data)
{
    DWORD& active = *(DWORD*)(m_bulletData + sizeof(PedBulletData));
    if (!data)
    {
        active = 0;
        memset(m_bulletData, 0, sizeof(PedBulletData));
        return;
    }
    active = 1;
    *(void**)(m_bulletData + offsetof(PedBulletData, entity)) = data->entity;
    *(CVector*)(m_bulletData + offsetof(PedBulletData, origin)) = data->origin;
    *(CVector*)(m_bulletData + offsetof(PedBulletData, target)) = data->target;
    *(CVector*)(m_bulletData + offsetof(PedBulletData, offset)) = data->offset;
    if (m_nPlayerNumber || !g_pNetGame)
        return;
    CPlayerPool* players = *(CPlayerPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 4);
    if (players)
        (*(CLocalPlayer**)((BYTE*)players + 0x26))->SendBullet(data);
}

// 0x000af340
void CPed::SetKeys(WORD mask, WORD leftRight, WORD upDown)
{
    KeyPad* keys = KeyStuff::GetPlayerKeys(m_nPlayerNumber);
    if (keys->keys1[0] && leftRight)
    {
        keys->keys1[0] = leftRight;
        keys->keys2[0] = leftRight;
    }
    else if (leftRight && !keys->keys1[0])
    {
        keys->keys1[0] = leftRight;
        keys->keys2[0] = 0;
    }
    else if (!leftRight)
    {
        keys->keys1[0] = 0;
        keys->keys2[0] = 0;
    }
    if (keys->keys1[1] && upDown)
    {
        keys->keys1[1] = upDown;
        keys->keys2[1] = upDown;
    }
    else if (upDown && !keys->keys1[1])
    {
        keys->keys1[1] = upDown;
        keys->keys2[1] = 0;
    }
    else if (!upDown)
    {
        keys->keys1[1] = 0;
        keys->keys2[1] = 0;
    }
    if ((mask & 1))
    {
        if (keys->keys1[4] != 0)
        {
            keys->keys1[4] = 255;
            keys->keys2[4] = 255;
        }
        else
        {
            keys->keys1[4] = 255;
            keys->keys2[4] = 0;
        }
    }
    else
    {
        keys->keys1[4] = 0;
        keys->keys2[4] = 0;
    }
    BYTE* backend = (BYTE*)m_pGamePed;
    mask >>= 1;
    if (backend && (*(volatile DWORD*)(backend + 0x46c) & 0x100) && (mask & 1))
    {
        if (keys->keys1[18] != 0)
        {
            keys->keys1[18] = 255;
            keys->keys2[18] = 255;
        }
        else
        {
            keys->keys1[18] = 255;
            keys->keys2[18] = 0;
        }
    }
    else
    {
        keys->keys1[18] = 0;
        keys->keys2[18] = 0;
    }
    mask >>= 1;
    if ((mask & 1))
    {
        if (keys->keys1[17] != 0)
        {
            keys->keys1[17] = 255;
            keys->keys2[17] = 255;
        }
        else
        {
            keys->keys1[17] = 255;
            keys->keys2[17] = 0;
        }
    }
    else
    {
        keys->keys1[17] = 0;
        keys->keys2[17] = 0;
    }
    mask >>= 1;
    if ((mask & 1))
    {
        if (keys->keys1[16] != 0)
        {
            keys->keys1[16] = 255;
            keys->keys2[16] = 255;
        }
        else
        {
            keys->keys1[16] = 255;
            keys->keys2[16] = 0;
        }
    }
    else
    {
        keys->keys1[16] = 0;
        keys->keys2[16] = 0;
    }
    mask >>= 1;
    BYTE* current;
    BYTE* task;
    if ((mask & 1) &&
        (!(current = (BYTE*)*(void* volatile*)&m_pGamePed) ||
         (*(volatile DWORD*)(current + 0x46c) & 0x100) ||
         !(task = *(BYTE**)(*(BYTE**)(current + 0x47c) + 0x10)) ||
         *(DWORD*)task != 0x8705c4))
    {
        if (keys->keys1[15] != 0)
        {
            keys->keys1[15] = 255;
            keys->keys2[15] = 255;
        }
        else
        {
            keys->keys1[15] = 255;
            keys->keys2[15] = 0;
        }
    }
    else
    {
        keys->keys1[15] = 0;
        keys->keys2[15] = 0;
    }
    mask >>= 1;
    if ((mask & 1))
    {
        if (keys->keys1[14] != 0)
        {
            keys->keys1[14] = 255;
            keys->keys2[14] = 255;
        }
        else
        {
            keys->keys1[14] = 255;
            keys->keys2[14] = 0;
        }
    }
    else
    {
        keys->keys1[14] = 0;
        keys->keys2[14] = 0;
    }
    mask >>= 1;
    if ((mask & 1))
    {
        if (keys->keys1[7] != 0)
        {
            keys->keys1[7] = 255;
            keys->keys2[7] = 255;
        }
        else
        {
            keys->keys1[7] = 255;
            keys->keys2[7] = 0;
        }
    }
    else
    {
        keys->keys1[7] = 0;
        keys->keys2[7] = 0;
    }
    mask >>= 1;
    if ((mask & 1))
    {
        if (keys->keys1[6] != 0)
        {
            keys->keys1[6] = 255;
            keys->keys2[6] = 255;
        }
        else
        {
            keys->keys1[6] = 255;
            keys->keys2[6] = 0;
        }
    }
    else
    {
        keys->keys1[6] = 0;
        keys->keys2[6] = 0;
    }
    mask >>= 1;
    if ((mask & 1))
    {
        if (keys->keys1[5] != 0)
        {
            keys->keys1[5] = 255;
            keys->keys2[5] = 255;
        }
        else
        {
            keys->keys1[5] = 255;
            keys->keys2[5] = 0;
        }
    }
    else
    {
        keys->keys1[5] = 0;
        keys->keys2[5] = 0;
    }
    mask >>= 1;
    if ((mask & 1))
    {
        if (keys->keys1[19] == 255)
        {
            keys->keys1[19] = 255;
            keys->keys2[19] = 255;
        }
        else
        {
            keys->keys1[19] = 255;
            keys->keys2[19] = 0;
        }
    }
    else
    {
        keys->keys1[19] = 0;
        keys->keys2[19] = 0;
    }
    mask >>= 1;
    if ((mask & 1))
    {
        if (keys->keys1[21] == 255)
        {
            keys->keys1[21] = 255;
            keys->keys2[21] = 255;
        }
        else
        {
            keys->keys1[21] = 255;
            keys->keys2[21] = 0;
        }
    }
    else
    {
        keys->keys1[21] = 0;
        keys->keys2[21] = 0;
    }
    mask >>= 1;
    BYTE direction = (BYTE)mask & 3;
    if (direction == 2)
    {
        keys->keys1[3] = 0x0080;
        keys->keys2[3] = 0x0080;
    }
    else if (direction == 1)
    {
        keys->keys1[3] = 0xff80;
        keys->keys2[3] = 0xff80;
    }
    else
    {
        keys->keys1[3] = 0;
        keys->keys2[3] = 0;
    }
    direction = ((BYTE)mask >> 2) & 3;
    if (direction == 2)
    {
        keys->keys1[2] = 0x0080;
        keys->keys2[2] = 0x0080;
    }
    else if (direction == 1)
    {
        keys->keys1[2] = 0xff80;
        keys->keys2[2] = 0xff80;
    }
    else
    {
        keys->keys1[2] = 0;
        keys->keys2[2] = 0;
    }
    KeyStuff::SetKeys(m_nPlayerNumber, keys);
}

// 0x000af5d0
WORD CPed::GetKeys(WORD* leftRight, WORD* upDown)
{
    DWORD bits = 0;
    KeyPad* keys = KeyStuff::GetInternalKeys();
    *leftRight = keys->keys1[0];
    *upDown = keys->keys1[1];
    short horizontal = (short)keys->keys1[2];
    if (horizontal > 0)
        bits |= 1;
    bits <<= 1;
    if (horizontal < 0)
        bits |= 1;
    bits <<= 1;
    short vertical = (short)keys->keys1[3];
    if (vertical > 0)
        bits |= 1;
    bits <<= 1;
    if (vertical < 0)
        bits |= 1;
    bits <<= 1;
    if (keys->keys1[21])
        bits |= 1;
    bits <<= 1;
    if (keys->keys1[19])
        bits |= 1;
    bits <<= 1;
    BYTE* backend = (BYTE*)m_pGamePed;
    if (backend && (*(volatile DWORD*)(backend + 0x46c) & 0x100) && keys->keys1[5])
        bits |= 1;
    bits <<= 1;
    if (keys->keys1[6])
        bits |= 1;
    bits <<= 1;
    if (backend && (*(volatile DWORD*)(backend + 0x46c) & 0x100) && keys->keys1[7])
        bits |= 1;
    bits <<= 1;
    if (keys->keys1[14])
        bits |= 1;
    bits <<= 1;
    BOOL suppress = FALSE;
    if (backend && !(*(volatile DWORD*)(backend + 0x46c) & 0x100))
    {
        BYTE* manager = *(BYTE**)(backend + 0x47c);
        BYTE* task = *(BYTE**)(manager + 0x10);
        // GTA SA virtual address: native jetpack task vtable0x008705c4.
        suppress = task && *(DWORD*)task == 0x8705c4;
    }
    if (!suppress && keys->keys1[15])
        bits |= 1;
    bits <<= 1;
    if (keys->keys1[16])
        bits |= 1;
    bits <<= 1;
    BOOL fire = TRUE;
    if (backend)
    {
        // Native reload is separate from the earlier cached nonnull gate.
        BYTE* current = (BYTE*)*(void* volatile*)&m_pGamePed;
        BYTE* slot = (BYTE*)((DWORD)current + 0x5a0 + *(current + 0x718) * 0x1c);
        if (slot)
        {
            DWORD weapon = *(DWORD*)slot;
            if (weapon > 15 && weapon != 46 && !*(DWORD*)(slot + 0x0c))
                fire = FALSE;
        }
    }
    if (fire && keys->keys1[17])
        bits |= 1;
    bits <<= 1;
    if (keys->keys1[18])
        bits |= 1;
    bits <<= 1;
    if (keys->keys1[4])
        bits |= 1;
    return (WORD)bits;
}

// 0x000af730
void CPed::CreateArrow(DWORD color)
{
    if (m_arrow)
    {
        Scripting::ProcessCommand(&g_pedDeleteArrowCommand, m_arrow);
        m_arrow = 0;
    }
    Scripting::ProcessCommand(&g_pedCreateArrowCommand, m_nHandle, &m_arrow);
    Scripting::ProcessCommand(&g_pedArrowColorCommand, m_arrow, color);
    Scripting::ProcessCommand(&g_pedArrowModeCommand, m_arrow, 2);
}

// 0x000af790
void CPed::GiveWeapon(int weapon, int ammo)
{
    if (!m_pGamePed || !GamePoolPedGetAt(m_nHandle))
        return;
    int model = GameGetWeaponModel(weapon);
    if (model == -1)
        return;
    if (!g_pGame->IsModelAvailable(model))
    {
        g_pGame->RequestModel(model, 2);
        g_pGame->LoadRequestedModels();
        while (!g_pGame->IsModelAvailable(model))
            Sleep(1);
    }
    *g_clientCrashPedContext = m_nPlayerNumber;
    AimStuff::UpdateLocalSkills();
    AimStuff::ApplyPlayerSkills(m_nPlayerNumber);
    void* ped = m_pGamePed;
    // clang-format off
    // GTA SA virtual address: backend GiveWeapon(weapon,ammo,1), thiscall.
    __asm {
        mov ecx,ped
        push 1
        push ammo
        push weapon
        mov edx,5e6080h
        call edx
    }
    // clang-format on
    AimStuff::ApplyLocalSkills();
    SetArmedWeapon(weapon, 0);
    *g_clientCrashPedContext = 0;
}

// 0x000af890
void* CPed::GetAimHit(CVector* position)
{
    void* entity = 0;
    if (!m_pGamePed)
        return 0;
    BYTE mode;
    if (!m_nPlayerNumber)
        mode = AimStuff::GetCameraMode();
    else
        mode = AimStuff::GetPlayerCameraMode(m_nPlayerNumber);
    if (mode != 4)
        return 0;
    CMatrix unused;
    GetMatrix(&unused);
    CameraAim* aim = AimStuff::GetInternalAim();
    CVector bone;
    GetBonePosition(8, &bone);
    CVector origin, target;
    origin.x = aim->front.x * 0.2f;
    origin.x += bone.x;
    origin.y = aim->front.y * 0.2f;
    origin.y += bone.y;
    origin.z = aim->front.z * 0.2f;
    origin.z += bone.z;
    target.x = aim->front.x * 50.0f;
    target.x += bone.x;
    target.y = aim->front.y * 50.0f;
    target.y += bone.y;
    target.z = aim->front.z * 50.0f;
    target.z += bone.z;
    struct
    {
        CVector position;
        BYTE pad[40];
    } collision;
    GameProcessLineOfSightRaw(&origin, &target, &collision, &entity, 1, 1, 1, 1, 0, 1, 0, 1);
    if (entity)
    {
        position->x = collision.position.x;
        position->y = collision.position.y;
        position->z = collision.position.z;
    }
    return entity;
}

// 0x000af9c0
BOOL CPed::GetWeaponAimOffsets(BOOL alternate, CVector* position, CVector* weaponOffsetOut)
{
    int bone = 24;
    if (alternate)
        bone = 34;
    CVector* weaponOffset = (CVector*)GetCurrentWeaponInfo();
    // Preserve read-before-backend-validation and raw three-word copy.
    DWORD x = *(DWORD*)&weaponOffset->x;
    DWORD* output = (DWORD*)weaponOffsetOut;
    output[0] = x;
    output[1] = *(DWORD*)&weaponOffset->y;
    output[2] = *(DWORD*)&weaponOffset->z;
    if (m_pGamePed && *(DWORD*)m_pGamePed != 0x863c40)
    {
        void* ped = m_pGamePed;
        DWORD result;
        // clang-format off
        // GTA SA virtual address: backend(position,bone,0), thiscall.
        __asm {
            push 0
            push bone
            push position
            mov ecx,ped
            mov edx,5e4280h
            call edx
            mov result,eax
        }
        // clang-format on
    }
    position->z = (weaponOffset->z + position->z) + 0.15f;
    if (m_pGamePed && *(DWORD*)m_pGamePed != 0x863c40)
    {
        void* ped = m_pGamePed;
        DWORD result;
        // clang-format off
        // GTA SA virtual address: backend(weaponOffsetOut,bone,0), thiscall.
        __asm {
            push 0
            push bone
            push weaponOffsetOut
            mov ecx,ped
            mov edx,5e01c0h
            call edx
            mov result,eax
        }
        // clang-format on
    }
    return TRUE;
}

// 0x000afa70
BOOL CPed::FireWeapon()
{
    BYTE savedMode;
    WORD savedModeWord;
    if (m_nPlayerNumber)
    {
        savedMode = *g_aimInternalCameraMode;
        *g_aimInternalCameraMode = AimStuff::GetPlayerCameraMode(m_nPlayerNumber);
        savedModeWord = *g_hookCameraModeWord;
        *g_hookCameraModeWord = AimStuff::GetPlayerCameraMode(m_nPlayerNumber);
        if (*g_hookCameraModeWord == 4)
            *g_hookCameraModeWord = 0;
        AimStuff::UpdateCamera();
        AimStuff::ApplyPlayerCamera(m_nPlayerNumber);
        AimStuff::UpdateAim();
        AimStuff::ApplyPlayerAim(m_nPlayerNumber);
        AimStuff::UpdateLocalSkills();
        AimStuff::ApplyPlayerSkills(m_nPlayerNumber);
    }
    g_pedFiringContext = this;
    BYTE* firingData = *(DWORD*)(m_bulletData + 44) ? m_bulletData : 0;
    g_pedFiringData = firingData;
    CVector origin = {0, 0, 0}, muzzle = {0, 0, 0};
    DWORD weapon;
    if (IsPedValid(this))
    {
        Scripting::ProcessCommand(&g_pedGetCurrentWeaponCommand, m_nHandle, &weapon);
        const BYTE weaponId = (BYTE)weapon;
        if (weaponId == 34)
        {
            GameWeaponFireSniper(GetCurrentWeaponSlot(), m_pGamePed);
            goto restoreAim;
        }
    }
    GetWeaponAimOffsets(0, &origin, &muzzle);
    {
        GameWeaponFireInstantHit(GetCurrentWeaponSlot(), m_pGamePed, &origin, &muzzle, 0, 0, 0, 0, 1);
    }
restoreAim:
    g_pedFiringContext = 0;
    g_pedFiringData = 0;
    if (m_nPlayerNumber)
    {
        *g_aimInternalCameraMode = savedMode;
        *g_hookCameraModeWord = savedModeWord;
        AimStuff::ApplyLocalCamera();
        AimStuff::ApplyLocalAim();
        AimStuff::ApplyLocalSkills();
    }
    return TRUE;
}

// 0x000afc70
void CPed::GetCameraAimRay(CVector* origin, CVector* target)
{
    CVector source = {0, 0, 0}, destination = {0, 0, 0};
    // Native saves these only on the nonlocal path. A later changed player byte
    // still controls restoration, so do not invent initialized fallback values.
    BYTE savedMode;
    WORD savedModeWord;
    if (m_nPlayerNumber)
    {
        savedMode = *g_aimInternalCameraMode;
        *g_aimInternalCameraMode = AimStuff::GetPlayerCameraMode(m_nPlayerNumber);
        savedModeWord = *g_hookCameraModeWord;
        *g_hookCameraModeWord = AimStuff::GetPlayerCameraMode(m_nPlayerNumber);
        if (*g_hookCameraModeWord == 4)
            *g_hookCameraModeWord = 0;
        AimStuff::UpdateCamera();
        AimStuff::ApplyPlayerCamera(m_nPlayerNumber);
        AimStuff::UpdateAim();
        AimStuff::ApplyPlayerAim(m_nPlayerNumber);
        AimStuff::UpdateLocalSkills();
        AimStuff::ApplyPlayerSkills(m_nPlayerNumber);
    }
    // This camera-mode query is present even though its return is unused.
    if (!m_nPlayerNumber)
        AimStuff::GetCameraMode();
    else
        AimStuff::GetPlayerCameraMode(m_nPlayerNumber);
    CVector* weaponOffset = (CVector*)GetCurrentWeaponInfo();
    if (*g_aimInternalCameraMode == 55)
    {
        CMatrix matrix;
        BYTE* ped = (BYTE*)m_pGamePed;
        BYTE* entry = *(BYTE**)(ped + 0x4a0);
        GetBoneMatrixById(&matrix, *(int*)(entry + 0x14));
        GameTransformRwPoint(origin, weaponOffset, &matrix);
    }
    else
    {
        DWORD result;
        if (m_pGamePed && *(DWORD*)m_pGamePed != 0x863c40)
        {
            void* ped = m_pGamePed;
            // clang-format off
            // GTA SA virtual address: backend(origin,24,0), thiscall.
            __asm {
                push 0
                push 24
                push origin
                mov ecx,ped
                mov edx,5e4280h
                call edx
                mov result,eax
            }
            // clang-format on
        }
        origin->z = (weaponOffset->z + origin->z) + 0.15f;
    }
    float distance = 300.0f;
    float x = origin->x, y = origin->y, z = origin->z;
    // clang-format off
    // GTA SA virtual addresses: camera 00b6f028, thiscall 00514970.
    __asm {
        lea eax,destination
        push eax
        lea eax,source
        push eax
        push z
        push y
        push x
        push distance
        mov ecx,0b6f028h
        mov eax,514970h
        call eax
    }
    // clang-format on
    target->x = destination.x;
    memcpy(&target->y, &destination.y, 8);
    if (m_nPlayerNumber)
    {
        *g_aimInternalCameraMode = savedMode;
        *g_hookCameraModeWord = savedModeWord;
        AimStuff::ApplyLocalSkills();
        AimStuff::ApplyLocalCamera();
        AimStuff::ApplyLocalAim();
    }
}

// 0x000ae330

const char* CPed::GetBackendShoppingName()
{
    if (!IsPedValid(this))
        return 0;
    DWORD ped = (DWORD)m_pGamePed;
    const char* name = 0;
    // clang-format off
    _asm mov eax, ped
    _asm mov ebx, [eax+0x78c]
    _asm mov name, ebx
    // clang-format on
    return name;
}

// 0x000afe60
void CPed::EnableGoggles()
{
    if (m_pGamePed && (*(DWORD*)((BYTE*)m_pGamePed + 0x500) || m_lastDanceMove))
        return;
    if (!GetWeaponSlot(44) && !GetWeaponSlot(45))
        GiveWeapon(44, 1);
    CTaskUseGoggles* task = new CTaskUseGoggles;
    // The native allocation/constructor path does not handle a null result here.
    task->ApplyToPed(this);
    m_lastDanceMove = 1;
}

// 0x000aff10
void CPed::ClearAimTarget()
{
    void* ped = m_pGamePed;
    if (!ped)
        return;
    if (!*(DWORD*)((BYTE*)ped + 0x500) && !m_lastDanceMove)
        return;
    m_lastDanceMove = 0;
    void* backendPed = ped;
    // clang-format off
    // GTA SA virtual address: native thiscall backend, no arguments.
    __asm {
        mov ecx,backendPed
        mov eax,5e6010h
        call eax
    }
    // clang-format on
}

// 0x000aff50
void CPed::SetModelIndex(int model)
{
    void* ped = m_pGamePed;
    if (GamePoolPedGetAt(m_nHandle))
    {
        if (!GameIsPedModel(model))
            model = 0;
        if (ped)
        {
            // GTA SA virtual address: persistent one-byte patch0x005a82c0.
            UnFuck((void*)0x5a82c0, 1);
            *(BYTE*)0x5a82c0 = 0xc3;
            DestroyCommandTask();
            CEntity::SetModelIndex(model);
            // clang-format off
            // GTA SA virtual address: 0x004e68d0, ECX original backend+294, argument original backend.
            __asm { mov eax,ped
                lea ecx,[eax+0x294]
                push eax
                mov ebx,0x4e68d0
                call ebx
            }
            // clang-format on
        }
    }
}

// 0x000affd0
void CPed::Kill()
{
    if (!m_nHandle || !m_pGamePed)
        return;
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!(*(DWORD*)(ped + 0x46c) & 0x100))
    {
        BYTE* task = *(BYTE**)(*(BYTE**)(ped + 0x47c) + 0x10);
        if (task && *(DWORD*)task == 0x8705c4)
            DisableJetpack();
    }
    ExtinguishPedAndVehicleFire();
    CMatrix matrix;
    GetMatrix(&matrix);
    Teleport(matrix.position.x, matrix.position.y, matrix.position.z);
    *(DWORD*)((BYTE*)m_pGamePed + 0x540) = 0;
    *g_clientCrashPedContext = m_nPlayerNumber;
    Scripting::ProcessCommand(&g_pedKillCommand, m_nHandle);
    *g_clientCrashPedContext = 0;
}

// 0x000b0080
void CPed::SetWeaponAmmo(BYTE weapon, WORD ammo)
{
    if (m_pGamePed)
    {
        BYTE* slot = (BYTE*)GetWeaponSlot(weapon);
        if (slot)
            *(DWORD*)(slot + 0x0c) = ammo;
    }
}

// 0x000b00b0
void CPed::ProcessDancing()
{
    if (!m_dancing || !m_pGamePed || !CEntity::DoesExist() || m_nPlayerNumber)
        return;
    KeyPad* keys = KeyStuff::GetInternalKeys();
    short vertical = (short)keys->keys2[1], horizontal = (short)keys->keys2[0];
    if (!PerformingCustomAnimation())
    {
        DWORD style = *(DWORD*)m_danceMoveState;
        ApplyAnimation(g_pedDanceNames[style], g_pedDanceLibraries[style], 4.0f, 1, 0, 0, 0, 0);
    }
    int alternate = keys->keys1[16];
    int move = 0;
    if (vertical > 0 && !horizontal && !alternate)
        move = 0;
    else if (vertical < 0 && !horizontal && !alternate)
        move = 1;
    else if (!vertical && horizontal < 0 && !alternate)
        move = 2;
    else if (!vertical && horizontal > 0 && !alternate)
        move = 3;
    else if (vertical > 0 && horizontal < 0 && !alternate)
        move = 4;
    else if (vertical > 0 && horizontal > 0 && !alternate)
        move = 5;
    else if (vertical < 0 && horizontal < 0 && !alternate)
        move = 6;
    else if (vertical < 0 && horizontal > 0 && !alternate)
        move = 7;
    else if (vertical > 0 && !horizontal && alternate)
        move = 8;
    else if (vertical < 0 && !horizontal && alternate)
        move = 9;
    else if (!vertical && horizontal < 0 && alternate)
        move = 10;
    else if (!vertical && horizontal > 0 && alternate)
        move = 11;
    else if (vertical > 0 && horizontal < 0 && alternate)
        move = 12;
    else if (vertical > 0 && horizontal > 0 && alternate)
        move = 13;
    else if (vertical < 0 && horizontal < 0 && alternate)
        move = 14;
    else if (vertical < 0 && horizontal > 0 && alternate)
        move = 15;
    else
        return;
    DWORD* last = (DWORD*)(m_danceMoveState + 4);
    if ((DWORD)move == *last)
        return;
    *last = move;
    const char* animation = GetAnimationForDance(move);
    if (animation)
    {
        DWORD style = *(DWORD*)m_danceMoveState;
        ApplyAnimation(animation, g_pedDanceLibraries[style], 4.0f, 0, 0, 0, 0, 0);
    }
}

// 0x000b02d0
void CPed::GiveStuff(int type)
{
    if (m_stuffObject)
        DropStuff();
    CMatrix matrix;
    GetMatrix(&matrix);
    if (type == 4)
    {
        Scripting::ProcessCommand(&g_pedBehaviorCreateObjectCommand, 1485, (double)matrix.position.x, (double)matrix.position.y, (double)matrix.position.z, &m_stuffObject);
        if (!GamePoolObjectGetAt(m_stuffObject))
            goto clearObject;
        Scripting::ProcessCommand(&g_pedDropStuff, m_nHandle, m_stuffObject, 0.0, 0.0, 0.0, 6, 16, "NULL", "NULL", -1);
        m_stuffType = 4;
        return;
    }
    if (type == 1)
    {
        Scripting::ProcessCommand(&g_pedBehaviorCreateObjectCommand, 1543, (double)matrix.position.x, (double)matrix.position.y, (double)matrix.position.z, &m_stuffObject);
        if (!GamePoolObjectGetAt(m_stuffObject))
            goto clearObject;
        Scripting::ProcessCommand(&g_pedDropStuff, m_nHandle, m_stuffObject, 0.05000000074505806, 0.029999999329447746, (-0.30000001192092896), 6, 16, "NULL", "NULL", -1);
        m_stuffType = 1;
        return;
    }
    if (type == 2)
    {
        Scripting::ProcessCommand(&g_pedBehaviorCreateObjectCommand, 1486, (double)matrix.position.x, (double)matrix.position.y, (double)matrix.position.z, &m_stuffObject);
        if (!GamePoolObjectGetAt(m_stuffObject))
            goto clearObject;
        Scripting::ProcessCommand(&g_pedDropStuff, m_nHandle, m_stuffObject, 0.05000000074505806, 0.029999999329447746, (-0.05000000074505806), 6, 16, "NULL", "NULL", -1);
        m_stuffType = 2;
        return;
    }
    if (type == 3)
    {
        Scripting::ProcessCommand(&g_pedBehaviorCreateObjectCommand, 1546, (double)matrix.position.x, (double)matrix.position.y, (double)matrix.position.z, &m_stuffObject);
        if (!GamePoolObjectGetAt(m_stuffObject))
            goto clearObject;
        Scripting::ProcessCommand(&g_pedDropStuff, m_nHandle, m_stuffObject, 0.03999999910593033, 0.10000000149011612, (-0.019999999552965164), 6, 16, "NULL", "NULL", -1);
        m_stuffType = 3;
        return;
    }
    return;

clearObject:
    m_stuffObject = 0;
}

// 0x000b0580
void CPed::ProcessAccessories()
{
    bool bonesUpdated = false;
    for (int i = 0; i < 10; i++)
    {
        if (i < 0 || i >= 10 || m_accessoryOccupied[i] != 1)
            continue;
        CEntity* object = (CEntity*)m_accessoryObjects[i];
        if (!object || !object->m_pGameEntity)
            continue;
        // The native ECX is this ped, not the accessory wrapper.
        if (DoesExist())
        {
            if (!bonesUpdated)
            {
                DWORD ped = (DWORD)m_pGamePed;
                if (ped)
                {
                    // clang-format off
                    // GTA SA virtual address: update ped bone matrices, thiscall.
                    _asm mov ecx, ped
                    _asm mov eax, 0x532b20
                    _asm call eax
                    // clang-format on
                }
                bonesUpdated = true;
            }
            DWORD vtable = *(DWORD*)((CEntity*)m_accessoryObjects[i])->m_pGameEntity;
            DWORD backend = (DWORD)((CEntity*)m_accessoryObjects[i])->m_pGameEntity;
            // clang-format off
            _asm mov eax, vtable
            _asm mov ecx, backend
            _asm call dword ptr [eax + 0xc]
            // clang-format on
            CMatrix matrix;
            {
                int bone = m_accessoryInfo[i].bone;
                DWORD ped = (DWORD)m_pGamePed;
                int id;
                READ_MAPPED_BONE_ID(ped, bone, id)
                GetBoneMatrixById(&matrix, id);
            }
            CVector position;
            GameTransformPoint(&position, &matrix, &m_accessoryInfo[i].offset);
            matrix.position = position;
            if (m_accessoryInfo[i].rotation.x != g_objectScaleLowerBound)
                GameRotateRwMatrixOnAxis(&matrix, 0, m_accessoryInfo[i].rotation.x);
            if (m_accessoryInfo[i].rotation.y != g_objectScaleLowerBound)
                GameRotateRwMatrixOnAxis(&matrix, 1, m_accessoryInfo[i].rotation.y);
            if (m_accessoryInfo[i].rotation.z != g_objectScaleLowerBound)
                GameRotateRwMatrixOnAxis(&matrix, 2, m_accessoryInfo[i].rotation.z);
            GameScaleRwMatrix(&matrix, &m_accessoryInfo[i].scale);
            ((CEntity*)m_accessoryObjects[i])->SetMatrix(matrix);
            ((CEntity*)m_accessoryObjects[i])->UpdateRwFrame();
            // clang-format off
            _asm mov eax, vtable
            _asm mov ecx, backend
            _asm call dword ptr [eax + 8]
            // clang-format on
        }
        else
            ((CEntity*)m_accessoryObjects[i])->Teleport(0.0f, 0.0f, 0.0f);
    }
}

// 0x000b0760
void CPed::ApplyDancePose()
{
    for (int i = 0; i < 9; i++)
    {
        PedPoseQuaternion* destination = (PedPoseQuaternion*)GetBoneQuaternion(g_pedDancePose[i][0]);
        if (destination)
            *destination = *(const PedPoseQuaternion*)&g_pedDancePose[i][1];
    }
    {
        float factor;
        void* root = GetBoneQuaternion(0);
        if (!root)
            factor = 0.0f;
        else
        {
            CVector axis = {0, 0, 0};
            factor = 0.0f;
            GameQueryRwQuaternionAngle(root, &axis, &factor);
            factor = 1.0f - axis.z;
        }
        // Keep repeated backend/model lookups: each native helper may change state.
        if (GetModelTable28() == 5 || GetModelTable28() == 22)
        {
            void* quaternion = GetBoneQuaternion(9);
            if (quaternion)
            {
                GameRotateRwQuaternion(quaternion, 1, -6.25f, 1);
                GameRotateRwQuaternion(quaternion, 0, 12.5f, 1);
            }
            quaternion = GetBoneQuaternion(15);
            if (quaternion)
            {
                GameRotateRwQuaternion(quaternion, 1, 6.25f, 1);
                GameRotateRwQuaternion(quaternion, 0, -12.5f, 1);
            }
        }
        else if (GetModelTable24() == 124)
        {
            void* quaternion = GetBoneQuaternion(9);
            if (quaternion)
            {
                GameRotateRwQuaternion(quaternion, 1, 10.0f, 1);
                GameRotateRwQuaternion(quaternion, 0, 25.0f, 1);
            }
            quaternion = GetBoneQuaternion(15);
            if (quaternion)
            {
                GameRotateRwQuaternion(quaternion, 1, -10.0f, 1);
                GameRotateRwQuaternion(quaternion, 0, -25.0f, 1);
            }
        }
        else
        {
            // Native float constants: RVAs 0011e33c/0011f3c8/0011f3c4/
            // 0011c194/0011f3c0. Every product is spilled to a float argument.
            factor = factor + 0.25f;
            void* quaternion = GetBoneQuaternion(9);
            if (quaternion)
            {
                GameRotateRwQuaternion(quaternion, 1, factor * -5.0f, 1);
                GameRotateRwQuaternion(quaternion, 0, factor * 25.0f, 1);
            }
            quaternion = GetBoneQuaternion(15);
            if (quaternion)
            {
                GameRotateRwQuaternion(quaternion, 1, factor * 5.0f, 1);
                GameRotateRwQuaternion(quaternion, 0, factor * -25.0f, 1);
            }
        }
    }
    void* backend = m_pGamePed;
    if (backend)
    {
        // clang-format off
        // GTA SA virtual address: update ped bone matrices, thiscall.
        __asm {
            mov ecx,backend
            mov eax,532b20h
            call eax
        }
        // clang-format on
    }
}

// 0x000b0ab0
void CPed::DeleteAllAccessories()
{
    int i = 0;
    BOOL* occupied = m_accessoryOccupied;
    PedAccessoryState* state = m_accessoryInfo;
    for (; i < 10; ++i, ++occupied, ++state)
    {
        if (i < 0 || i >= 10 || *occupied != 1)
            continue;
        const size_t objectOffset = offsetof(CPed, m_accessoryObjects) - offsetof(CPed, m_accessoryOccupied);
        void*& object = *(void**)((BYTE*)occupied + objectOffset);
        if (object)
        {
            delete (CEntity*)object;
            object = 0;
        }
        memset(state, 0, sizeof(m_accessoryInfo[i]));
        *occupied = 0;
    }
}

// 0x000b0b10
void CPed::AddAccessory(int index, const PedAccessoryState* info)
{
    BYTE* ped = (BYTE*)m_pGamePed;
    // GTA SA virtual address: excluded backend vtable0x00863c40.
    if (!ped || *(DWORD*)ped == 0x863c40 || !*(void**)(ped + 0x18))
        return;
    if (index < 0 || index >= 10 || info->bone <= 0 || info->bone > 18)
        return;
    if (GetAccessoryState(index))
        DeleteAccessory(index);
    CMatrix matrix;
    GetMatrix(&matrix);
    PedAccessoryState* stored = &m_accessoryInfo[index];
    *stored = *info;
    if (stored->model < 0 && g_customModels && g_customModels->IsObjectEntry(stored->model) && !g_customModels->GetLoadedFlag(stored->model) &&
        !g_customModels->LoadObjectEntry(stored->model))
        stored->model = 18631;
    CObject* object = new CObject(stored->model, matrix.position.x, matrix.position.y, matrix.position.z, m_accessoryInfo[index].rotation, 200.0f, 1, 0, 0);
    m_accessoryObjects[index] = object;
    if (info->materialColor1)
        object->SetMaterial(-1, 0, 0, 0, info->materialColor1);
    if (info->materialColor2)
        ((CObject*)m_accessoryObjects[index])->SetMaterial(-1, 1, 0, 0, info->materialColor2);
    ((CObject*)m_accessoryObjects[index])->SetCollisionFlag(FALSE);
    m_accessoryOccupied[index] = 1;
}

// 0x000b0fa0
void CPed::Destroy()
{
    DWORD original = (DWORD)m_pGamePed;
    KeyStuff::ResetKeys(m_nPlayerNumber);
    GameAssignPlayerPed(m_nPlayerNumber, 0);
    if (m_pGamePed && GamePoolPedGetAt(m_nHandle) && *(DWORD*)m_pGamePed != 0x863c40)
    {
        if (m_parachuteObject)
        {
            Scripting::ProcessCommand(&g_pedDetachParachute, m_parachuteObject, 0.0, 0.0, 0.0, 0);
            Scripting::ProcessCommand(&g_pedDestroyParachute, m_parachuteObject);
            m_parachuteObject = 0;
        }
        if (HasAccessory())
            DeleteAllAccessories();
        if (m_stuffType)
            DropStuff();
        if (*(DWORD*)((BYTE*)m_pGamePed + 0x46c) & 0x100)
            WarpFromVehicle(100.0f, 100.0f, 10.0f);
        // The native frame contains this short GTA virtual destructor call.
        // clang-format off
        _asm mov esi, original
        _asm mov eax, [esi + 0x480]
        _asm mov dword ptr [eax + 0x4c], 0
        _asm mov ecx, original
        _asm mov ebx, [ecx]
        _asm push 1
        _asm call dword ptr [ebx]
        // clang-format on
        m_pGamePed = 0;
        m_pGameEntity = 0;
        // Native successful deletion deliberately retains m_nHandle.
        return;
    }
    m_pGamePed = 0;
    m_pGameEntity = 0;
    m_nHandle = 0;
}

// 0x000b10e0
void* CPed::GetCameraAimHit(CVector* position)
{
    void* entity = 0;
    if (!m_pGamePed)
        return 0;
    BYTE mode;
    if (!m_nPlayerNumber)
        mode = AimStuff::GetCameraMode();
    else
        mode = AimStuff::GetPlayerCameraMode(m_nPlayerNumber);
    if (mode != 53 && mode != 55 && mode != 65)
        return 0;
    CVector origin, target;
    GetCameraAimRay(&origin, &target);
    BYTE collision[52];
    GameProcessLineOfSightRaw(&origin, &target, collision, &entity, 0, 1, 1, 1, 0, 0, 0, 0);
    if (entity)
    {
        position->x = *(float*)collision;
        memcpy(&position->y, collision + 4, 8);
    }
    return entity;
}

// 0x000b1190
void CPed::ProcessAimMarker()
{
    CVector position;
    if (GetAimHit(&position))
    {
        if (!m_aimMarker)
        {
            CVector rotation = {0, 0, 0};
            srand((unsigned)time(0));
            CObject* object = g_pGame->NewObject(19282, 0, 0, 0, rotation, 200.0f, 0, 0);
            m_aimMarker = (DWORD)object;
            object->SetCollisionFlag(0);
            ((CEntity*)m_aimMarker)->Add();
        }
        ((CEntity*)m_aimMarker)->Teleport(position.x, position.y, position.z);
    }
    else if (m_aimMarker)
    {
        delete (CObject*)m_aimMarker;
        m_aimMarker = 0;
    }
}

// 0x000b1270
void CPed::ProcessAnimationPose()
{
    if (m_bDancing)
        ApplyDancePose();
    if (m_danceStyle)
        ApplySecondaryPose();
}

// 0x000b0ce0
CPed::CPed(BYTE player, int model, float x, float y, float z, float rotation)
{
    DWORD handle = 0, scriptPlayer = (BYTE)player;
    m_pGamePed = 0;
    m_nHandle = 0;
    Scripting::ProcessCommand(&g_pedCreatePlayerCommand, &scriptPlayer, (double)x, (double)y, (double)z, &handle);
    Scripting::ProcessCommand(&g_pedGetPlayerHandleCommand, &scriptPlayer, &handle);
    m_nHandle = handle;
    m_pGamePed = GamePoolPedGetAt(handle);
    m_pGameEntity = m_pGamePed;
    m_nPlayerNumber = (BYTE)player;
    GameAssignPlayerPed((BYTE)player, m_pGamePed);
    Scripting::ProcessCommand(&g_pedCommand087e, m_nHandle, 1);
    Scripting::ProcessCommand(&g_pedImmunitiesCommand, m_nHandle, 0, 0, 1, 0, 0);
    Scripting::ProcessCommand(&g_pedCommand0446, m_nHandle, 0);
    if (g_pNetGame)
    {
        DWORD setting = *(DWORD*)(*(BYTE**)((BYTE*)g_pNetGame + 0x3d5) + 1);
        Scripting::ProcessCommand(&g_pedCommand03fe, m_nHandle, 0);
        Scripting::ProcessCommand(&g_pedCommand03fe, m_nHandle, setting);
    }
    unknown2a8 = 1;
    unknown2ac = 1;
    m_arrow = 0;
    m_parachuteObject = 0;
    m_bUsingCellphone = 0;
    m_lastDanceMove = 0;
    m_dancing = 0;
    m_bUrinating = 0;
    m_bDancing = 0;
    m_danceStyle = 0;
    SetModelIndex(model);
    if (m_pGamePed && GamePoolPedGetAt(m_nHandle))
    {
        *(float*)((BYTE*)m_pGamePed + 0x55c) = GameHeadingToRadians(rotation);
        *(float*)((BYTE*)m_pGamePed + 0x558) = GameHeadingToRadians(rotation);
    }
    KeyStuff::ResetKeys(m_nPlayerNumber);
    m_stuffType = 0;
    m_stuffObject = 0;
    m_drunkLevel = 0;
    m_blockPedInputAt1C = 0;
    m_blockPedInputAt24 = 0;
    m_blockPedInputAt20 = 0;
    *(DWORD*)((BYTE*)this + 0x329) = 0;
    memset(m_bulletData, 0, 44);
    CMatrix matrix;
    GetMatrix(&matrix);
    matrix.position.x = x;
    matrix.position.y = y;
    matrix.position.z = z + 0.15f;
    SetMatrix(matrix);
    for (int i = 0; i < 10; i++)
    {
        m_accessoryOccupied[i] = 0;
        m_accessoryObjects[i] = 0;
        memset(&m_accessoryInfo[i], 0, 52);
    }
    m_aimMarker = 0;
    *(DWORD*)((BYTE*)this + 0x329) = 0;
    memset(m_bulletData, 0, 44);
}

// 0x000abbb0
void CPed::ResetPointers()
{
    m_pGamePed = GamePoolPedGetAt(m_nHandle);
    m_pGameEntity = m_pGamePed;
}

// 0x000abbd0
void CPed::SetInitialState()
{
    // GTA SA virtual address: 0x0060cd20, backend ECX, one callee-popped argument.
    void* ped = m_pGamePed;
    // clang-format off
    __asm { push 0
        mov ecx,ped
        mov edx,0x60cd20
        call edx
    }
    // clang-format on
}

// 0x000abbf0
BYTE CPed::GetAim()
{
    KeyPad* keys = KeyStuff::GetInternalKeys();
    if (keys->keys1[11])
        return 1;
    if (keys->keys1[10])
        return 2;
    BYTE mask = (keys->keys1[9] == 0) - 1;
    return mask & 3;
}

// R5 address to verify
CPed::~CPed()
{
    Destroy();
}

// 0x000b12f0
void CPed::ProcessCameraAimMarker()
{
    CVector position;
    if (GetCameraAimHit(&position))
    {
        if (!m_aimMarker)
        {
            CVector rotation = {0, 0, 0};
            srand((unsigned)time(0));
            CObject* object = g_pGame->NewObject(3065, 0, 0, 0, rotation, 200.0f, 0, 0);
            m_aimMarker = (DWORD)object;
            object->SetCollisionFlag(0);
            ((CEntity*)m_aimMarker)->Add();
        }
        ((CEntity*)m_aimMarker)->Teleport(position.x, position.y, position.z);
    }
    else if (m_aimMarker)
    {
        delete (CObject*)m_aimMarker;
        m_aimMarker = 0;
    }
}

#undef READ_MAPPED_BONE_ID

// R5 strings 0x100ed2bc..0x100ed317 (at end of playerped.obj before task.obj)
void* GameRwDumpAtomicMaterials(void* object, void* data)
{
    BYTE* atomic = (BYTE*)object;
    if (atomic[0] == 1)
    {
        if (*(void**)(atomic + 0x18))
        {
            int count = *(int*)(*(BYTE**)(atomic + 0x18) + 0x24);
            if (g_pChat)
                g_pChat->AddDebugMessage("NumMaterials = %d", count);
            for (int i = 0; i < count; ++i)
            {
                BYTE* geometry = *(BYTE**)(atomic + 0x18);
                BYTE* material = (*(BYTE***)(geometry + 0x20))[i];
                if (material)
                {
                    BYTE* texture = *(BYTE**)material;
                    if (texture)
                    {
                        if (g_pChat)
                            g_pChat->AddDebugMessage("Material Index: %d TextureName: %s", i, (char*)texture + 0x10);
                    }
                    else if (g_pChat)
                        g_pChat->AddDebugMessage("Material Index: %d Texture: NULL", i);
                }
            }
        }
    }
    return object;
}
