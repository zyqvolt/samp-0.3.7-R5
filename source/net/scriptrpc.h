#ifndef SCRIPTRPC_H
#define SCRIPTRPC_H

class RakClientInterface;
struct RPCParameters;
namespace Scripting
{
struct OpcodeInfo;
}
namespace RakNet
{
class BitStream;
}
class CObject;
// Reads count material records from an existing borrowed stream.
// 0x0001b070
void ObjectReadMaterials(unsigned char count, CObject* object, RakNet::BitStream* stream);
// 0x0001b340
void ScrCreateObject(RPCParameters* parameters);
// 0x0001b6a0
void ScrSetObjectMaterial(RPCParameters* parameters);
// 0x0001c6a0
void ScrAttachObjectToPlayer(RPCParameters* parameters);
// 0x00018f00
void ScrSetPlayerAttachedObject(RPCParameters* parameters);
// Native updates custom-model state; higher-level name remains unestablished.
// 0x0001dcc0
void ScrSetCustomModelVirtualWorld(RPCParameters* parameters);
// R5 address to verify
extern const Scripting::OpcodeInfo g_rpcAttachObjectToPlayerCommand;
// 0x0001dfd0
void ScrSetPlayerName(RPCParameters* parameters);
// 0x00018db0
void ScrSetPlayerDrunkLevel(RPCParameters* parameters);
// 0x00018e50
void ScrSetPlayerArmedWeapon(RPCParameters* parameters);
// 0x00019ff0
void ScrAttachCameraToObject(RPCParameters* parameters);
// 0x0001a0f0
void ScrInterpolateCamera(RPCParameters* parameters);
// 0x0001d650
void ClickTextDraw(RPCParameters* parameters);
// 0x0001c170
void ScrStopObjectCameraCollision(RPCParameters* parameters);
// 0x0001d530
void ScrRemoveBuildingForPlayer(RPCParameters* parameters);
// 0x00019050
void ScrPlayCrimeReport(RPCParameters* parameters);
// R5 address to verify
void ScrPlayerOpcode052C(RPCParameters* parameters);
// R5 address to verify
void ScrPlayerOpcode03FD(RPCParameters* parameters);
// The original returns immediately.
// R5 address to verify
void ScrIgnoreRpc125(RPCParameters* parameters);
// Native consumes and discards a WORD, with stream construction/destruction.
// 0x0001a700
void ScrReadAndDiscardRpc64(RPCParameters* parameters);
// R5 address to verify
extern const Scripting::OpcodeInfo g_rpcPlayerOpcode052cCommand;
// R5 address to verify
extern const Scripting::OpcodeInfo g_rpcPlayerOpcode03fdCommand;
// 0x00017f50
void ScrSetSpawnInfo(RPCParameters* parameters);
// 0x00018740
void ScrSetPlayerFightingStyle(RPCParameters* parameters);
// 0x0001ac10
void ScrSetPlayerAmmo(RPCParameters* parameters);
// 0x00019710
void ScrSetPlayerTeam(RPCParameters* parameters);
// 0x00019190
void ScrSetPlayerSkin(RPCParameters* parameters);
// 0x0001a950
void ScrApplyAnimation(RPCParameters* parameters);
// 0x00018580
void ScrClearAnimations(RPCParameters* parameters);
// 0x0001c5c0
void ScrMoveVehicleComponent(RPCParameters* parameters);
// 0x00018ac0
void ScrSetPlayerWidescreen(RPCParameters* parameters);
// R5 address to verify
void ScrSetVehicleTires(RPCParameters* parameters);
// R5 address to verify
extern const Scripting::OpcodeInfo g_rpcWidescreenCommand;
// 0x000e63bc
// 0x000e63cc
// 0x000e620c
extern const Scripting::OpcodeInfo g_rpcExplosionCommand;
// 0x0001ba10
void ScrSetObjectPosition(RPCParameters* parameters);
// 0x0001bb20
void ScrSetObjectRotation(RPCParameters* parameters);
// 0x0001bc20
void ScrDestroyObject(RPCParameters* parameters);
// 0x0001bf00
void ScrMoveObject(RPCParameters* parameters);
// 0x0001c0b0
void ScrStopObject(RPCParameters* parameters);
// 0x0001d750
void ScrSetActorAnimation(RPCParameters* parameters);
// R5 address to verify
void ScrClearActorAnimations(RPCParameters* parameters);
// 0x0001d9f0
void ScrSetActorRotation(RPCParameters* parameters);
// 0x0001dad0
void ScrSetActorPosition(RPCParameters* parameters);
// 0x0001dbe0
void ScrSetActorHealth(RPCParameters* parameters);
// 0x0001a790
void ScrSetPlayerMapIcon(RPCParameters* parameters);
// 0x0001a8b0
void ScrRemovePlayerMapIcon(RPCParameters* parameters);
// 0x0001bd10
void ScrCreateExplosion(RPCParameters* parameters);
// 0x0001be20
void ScrShowPlayerNametagForPlayer(RPCParameters* parameters);
// 0x00019c70
void ScrSetVehiclePosition(RPCParameters* parameters);
// 0x00019d80
void ScrSetVehicleZAngle(RPCParameters* parameters);
// 0x00019e60
void ScrSetVehicleParamsForPlayer(RPCParameters* parameters);
// 0x00019f30
void ScrLinkVehicleToInterior(RPCParameters* parameters);
// 0x0001ad70
void ScrSetVehicleHealth(RPCParameters* parameters);
// 0x0001ae50
void ScrAttachTrailerToVehicle(RPCParameters* parameters);
// 0x0001af90
void ScrDetachTrailerFromVehicle(RPCParameters* parameters);
// 0x00018950
void ScrSetVehicleVelocity(RPCParameters* parameters);
// 0x0001c230
void ScrSetNumberPlate(RPCParameters* parameters);
// 0x0001c350
void ScrTogglePlayerSpectating(RPCParameters* parameters);
// 0x0001c400
void ScrPlayerSpectatePlayer(RPCParameters* parameters);
// 0x0001c4e0
void ScrPlayerSpectateVehicle(RPCParameters* parameters);
// 0x00019600
void ScrPutPlayerInVehicle(RPCParameters* parameters);
// 0x00017ff0
void ScrRemovePlayerFromVehicle(RPCParameters* parameters);
// 0x000198f0
void ScrDisplayGametext(RPCParameters* parameters);
// 0x00017e50
void ScrSetPlayerShopName(RPCParameters* parameters);
// 0x00019800
void ScrSetPlayerColor(RPCParameters* parameters);
// 0x0001dd70
void ScrDeathMessage(RPCParameters* parameters);
// 0x0001c870
void ScrInitMenu(RPCParameters* parameters);
// 0x0001cb90
void ScrShowMenu(RPCParameters* parameters);
// 0x0001cc40
void ScrHideMenu(RPCParameters* parameters);
// 0x0001cd90
void ScrShowTextDraw(RPCParameters* parameters);
// 0x0001cec0
void ScrHideTextDrawForPlayer(RPCParameters* parameters);
// 0x0001cf70
void ScrTextDrawSetString(RPCParameters* parameters);
// 0x0001a330
void ScrPlaySound(RPCParameters* parameters);
// 0x0001d3c0
void ScrPlayAudioStream(RPCParameters* parameters);
// 0x000180f0
void ScrStopAudioStream(RPCParameters* parameters);
// 0x000e6404
// 0x00019aa0
void ScrSetPlayerCameraPosition(RPCParameters* parameters);
// 0x00019b70
void ScrSetPlayerCameraLookAt(RPCParameters* parameters);
// 0x00018080
void ScrSetCameraBehindPlayer(RPCParameters* parameters);
// 0x00019320
void ScrSetPlayerPosition(RPCParameters* parameters);
// 0x00019440
void ScrSetPlayerPositionFindZ(RPCParameters* parameters);
// 0x00018850
void ScrSetPlayerVelocity(RPCParameters* parameters);
// 0x0001a410
void ScrSetPlayerWorldBounds(RPCParameters* parameters);
// 0x0001a5a0
void ScrSetPlayerFacingAngle(RPCParameters* parameters);
// 0x00017d50
void ScrEnableStuntBonusForPlayer(RPCParameters* parameters);
// 0x000180d0
void ScrForceClassSelection(RPCParameters* parameters);
// 0x000180a0
void ScrResetPlayerWeapons(RPCParameters* parameters);
// 0x0001a640
void ScrGivePlayerWeapon(RPCParameters* parameters);
// 0x0001d080
void ScrGangZoneCreate(RPCParameters* parameters);
// 0x0001d1a0
void ScrGangZoneDestroy(RPCParameters* parameters);
// 0x0001d250
void ScrGangZoneFlash(RPCParameters* parameters);
// 0x0001d310
void ScrGangZoneStopFlash(RPCParameters* parameters);
// 0x00017de0
void ScrDisableVehicleCollisions(RPCParameters* parameters);
// 0x0001acd0
void ScrSetGravity(RPCParameters* parameters);
// 0x0001ccf0
void ScrSetPlayerWantedLevel(RPCParameters* parameters);
// 0x00019550
void ScrSetPlayerHealth(RPCParameters* parameters);
// 0x0001ab60
void ScrSetPlayerArmor(RPCParameters* parameters);
// 0x00019a00
void ScrSetPlayerInterior(RPCParameters* parameters);
// 0x0001a500
void ScrGivePlayerMoney(RPCParameters* parameters);
// 0x00018090
void ScrResetPlayerMoney(RPCParameters* parameters);
// 0x00018690
void ScrSetPlayerSpecialAction(RPCParameters* parameters);
// 0x0001a290
void ScrTogglePlayerControllable(RPCParameters* parameters);
// R5 address to verify
// 0x0001e130
void RegisterScriptRPCs(RakClientInterface* client);
// 0x00018110
void UnRegisterScriptRPCs(RakClientInterface* client);
// 0x000e63b8
// 0x000e63b4
// 0x000e63b0
// R5 address to verify
// 0x000e63a8
// R5 address to verify
// 0x000e63a0
// 0x000e639c
// 0x000e6398
// 0x000e6394
// 0x000e6390
// 0x000e638c
// 0x000e6388
// 0x000e6384
// 0x000e6380
// 0x000e637c
// 0x000e6378
// 0x000e6374
// 0x000e637c
// 0x000e636c
// 0x000e6368
// 0x000e6364
// 0x000e6360
// R5 address to verify
// R5 address to verify
// R5 address to verify
// 0x000e635c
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
// 0x000e6310
// 0x000e630c
// 0x000e6308
// 0x000e6304
// R5 address to verify
// R5 address to verify
// R5 address to verify
// 0x000e62f4
// 0x000e62f0
// 0x000e62ec
// R5 address to verify
// R5 address to verify
// 0x000e62d4
// 0x000e62d0
// 0x000e62cc
// R5 address to verify
// 0x000e62d0
// R5 address to verify
// 0x000e62c8
// 0x000e62b8
// 0x000e62b4
// 0x000e62b0
// 0x000e62ac
// 0x000e62a8
// 0x000e62a4
// 0x000e62a0
// 0x000e629c
// 0x000e6298
// 0x000e6294
// 0x000e6290
// 0x000e628c
// 0x000e6288
// 0x000e6284
// R5 address to verify
// R5 address to verify
// 0x000e6284
// 0x000e6280
// R5 address to verify
// R5 address to verify
// 0x000e6264
// 0x000e6260
// 0x000e625c
// 0x000e6258
// 0x000e6254
// 0x000e6250
// 0x000e624c
// R5 address to verify

#endif // SCRIPTRPC_H
