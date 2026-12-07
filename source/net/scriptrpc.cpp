#include "net/scriptrpc.h"

#include "game/actor.h"
#include "game/audio.h"
#include "game/building_removal.h"
#include "game/camera.h"
#include "game/custommodels.h"
#include "game/playerped.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "gui/textdrawselection.h"
#include "main.h"
#include "net/actorpool.h"
#include "net/gangzonepool.h"
#include "net/localplayer.h"
#include "net/menupool.h"
#include "net/netgame.h"
#include "net/netrpc.h"
#include "net/objectpool.h"
#include "net/playerinfo.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"
#include "net/textdrawpool.h"
#include "net/vehiclepool.h"

#include <BitStream.h>
#include <RakClientInterface.h>
#include <StringCompressor.h>

#include <string.h>
// R5 0x100e61e4..0x100e6247
const Scripting::OpcodeInfo g_rpcWidescreenCommand = {0x2a3, "i"};
const Scripting::OpcodeInfo g_rpcAttachObjectToPlayerCommand = {0x69b, "iiffffff"};
const Scripting::OpcodeInfo g_rpcExplosionCommand = {0x948, "fffii"};
const Scripting::OpcodeInfo g_rpcPlayerOpcode052cCommand = {0x52c, "ii"};
const Scripting::OpcodeInfo g_rpcPlayerOpcode03fdCommand = {0x3fd, "ii"};
// 0x000e6400: 1.5f emitted as COMDAT __real@3fc00000; asm-pinned g_dialogLineScale moved to util.cpp
// 0x000e6404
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
// R5 address to verify

static char s_menuText[257];

// 0x00017d50
void ScrEnableStuntBonusForPlayer(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    bool enabled;
    stream.Read(enabled);
    g_pGame->EnableStuntBonus((BYTE)enabled);
}

// 0x00017de0
void ScrDisableVehicleCollisions(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    bool disabled = false;
    stream.Read(disabled);
    if (g_pNetGame)
        ((CNetGame*)g_pNetGame)->disableVehicleCollisions = (BYTE)disabled;
}

// 0x00017e50
void ScrSetPlayerShopName(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    char name[33];
    memset(name, 0, sizeof(name));
    stream.Read(name, 32);
    CPed* ped = g_pGame->GetPlayerPed();
    if (ped)
    {
        if (!strlen(name))
        {
            ped->SetBackendShoppingName(0);
            ped->LoadShoppingDataSubsection("");
        }
        else
        {
            ped->SetBackendShoppingName(name);
            ped->LoadShoppingDataSubsection(name);
        }
    }
}

// 0x00017f50
void ScrSetSpawnInfo(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    BYTE info[LocalSpawnInfoWireSize];
    stream.Read((char*)info, sizeof(info));
    pool->local->SetSpawnInfo(info);
}

// 0x00017ff0
void ScrRemovePlayerFromVehicle(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->pools->players;
    CLocalPlayer* local = players->local;
    CPed* ped = local->m_state.ped;
    ped->ExitVehicle();
}

// 0x00018080
void ScrSetCameraBehindPlayer(RPCParameters* parameters)
{
    (void)parameters;
    g_pGame->m_pCamera->Restore();
}

// 0x00018090
void ScrResetPlayerMoney(RPCParameters* parameters)
{
    (void)parameters;
    g_pGame->ResetMoney();
}

// 0x000180a0
void ScrResetPlayerWeapons(RPCParameters* parameters)
{
    (void)parameters;
    CLocalPlayer* local = ((CNetGame*)g_pNetGame)->pools->players->local;
    local->m_state.ped->ClearWeapons();
}

// 0x000180d0
void ScrForceClassSelection(RPCParameters* parameters)
{
    (void)parameters;
    CLocalPlayer* local = ((CNetGame*)g_pNetGame)->pools->players->local;
    local->m_state.wantsAnotherClass = 1;
}

// 0x000180f0
void ScrStopAudioStream(RPCParameters* parameters)
{
    (void)parameters;
    if (g_renderAudioStream)
        g_renderAudioStream->Stop(false);
}

// 0x00018110
void UnRegisterScriptRPCs(RakClientInterface* client)
{
    client->UnregisterAsRemoteProcedureCall((int*)"\xa7");
    client->UnregisterAsRemoteProcedureCall((int*)"J");
    client->UnregisterAsRemoteProcedureCall((int*)"K");
    client->UnregisterAsRemoteProcedureCall((int*)"\x85");
    client->UnregisterAsRemoteProcedureCall((int*)"\x86");
    client->UnregisterAsRemoteProcedureCall((int*)"\x87");
    client->UnregisterAsRemoteProcedureCall((int*)"i");
    client->UnregisterAsRemoteProcedureCall((int*)"l");
    client->UnregisterAsRemoteProcedureCall((int*)"x");
    client->UnregisterAsRemoteProcedureCall((int*)"y");
    client->UnregisterAsRemoteProcedureCall((int*)"U");
    client->UnregisterAsRemoteProcedureCall((int*)"V");
    client->UnregisterAsRemoteProcedureCall((int*)"W");
    client->UnregisterAsRemoteProcedureCall((int*)"X");
    client->UnregisterAsRemoteProcedureCall((int*)"h");
    client->UnregisterAsRemoteProcedureCall((int*)"Y");
    client->UnregisterAsRemoteProcedureCall((int*)"Z");
    client->UnregisterAsRemoteProcedureCall((int*)"[");
    client->UnregisterAsRemoteProcedureCall((int*)"o");
    client->UnregisterAsRemoteProcedureCall((int*)"b");
    client->UnregisterAsRemoteProcedureCall((int*)"\x5c");
    client->UnregisterAsRemoteProcedureCall((int*)"\x96");
    client->UnregisterAsRemoteProcedureCall((int*)"p");
    client->UnregisterAsRemoteProcedureCall((int*)"8");
    client->UnregisterAsRemoteProcedureCall((int*)"\x90");
    client->UnregisterAsRemoteProcedureCall((int*)"\x91");
    client->UnregisterAsRemoteProcedureCall((int*)"\x92");
    client->UnregisterAsRemoteProcedureCall((int*)"\x93");
    client->UnregisterAsRemoteProcedureCall((int*)"\x94");
    client->UnregisterAsRemoteProcedureCall((int*)"\x95");
    client->UnregisterAsRemoteProcedureCall((int*)",");
    client->UnregisterAsRemoteProcedureCall((int*)"-");
    client->UnregisterAsRemoteProcedureCall((int*)".");
    client->UnregisterAsRemoteProcedureCall((int*)"/");
    client->UnregisterAsRemoteProcedureCall((int*)"O");
    client->UnregisterAsRemoteProcedureCall((int*)"P");
    client->UnregisterAsRemoteProcedureCall((int*)"c");
    client->UnregisterAsRemoteProcedureCall((int*)"z");
    client->UnregisterAsRemoteProcedureCall((int*)"{");
    client->UnregisterAsRemoteProcedureCall((int*)"|");
    client->UnregisterAsRemoteProcedureCall((int*)"}");
    client->UnregisterAsRemoteProcedureCall((int*)"~");
    client->UnregisterAsRemoteProcedureCall((int*)"\x7f");
    client->UnregisterAsRemoteProcedureCall((int*)"9");
    client->UnregisterAsRemoteProcedureCall((int*)"!");
    client->UnregisterAsRemoteProcedureCall((int*)"#");
    client->UnregisterAsRemoteProcedureCall((int*)"C");
    client->UnregisterAsRemoteProcedureCall((int*)"q");
    client->UnregisterAsRemoteProcedureCall((int*)")");
    client->UnregisterAsRemoteProcedureCall((int*)"*");
    client->UnregisterAsRemoteProcedureCall((int*)"+");
    client->UnregisterAsRemoteProcedureCall((int*)"D");
    client->UnregisterAsRemoteProcedureCall((int*)"E");
    client->UnregisterAsRemoteProcedureCall((int*)"\x0b");
    client->UnregisterAsRemoteProcedureCall((int*)"\x99");
    client->UnregisterAsRemoteProcedureCall((int*)"\x0c");
    client->UnregisterAsRemoteProcedureCall((int*)"\x0d");
    client->UnregisterAsRemoteProcedureCall((int*)"\x0e");
    client->UnregisterAsRemoteProcedureCall((int*)"F");
    client->UnregisterAsRemoteProcedureCall((int*)"G");
    client->UnregisterAsRemoteProcedureCall((int*)"H");
    client->UnregisterAsRemoteProcedureCall((int*)"I");
    client->UnregisterAsRemoteProcedureCall((int*)"\x9c");
    client->UnregisterAsRemoteProcedureCall((int*)"\x9d");
    client->UnregisterAsRemoteProcedureCall((int*)"\x9e");
    client->UnregisterAsRemoteProcedureCall((int*)"\x9f");
    client->UnregisterAsRemoteProcedureCall((int*)"\xa0");
    client->UnregisterAsRemoteProcedureCall((int*)"\xa1");
    client->UnregisterAsRemoteProcedureCall((int*)"\xa2");
    client->UnregisterAsRemoteProcedureCall((int*)"\x0f");
    client->UnregisterAsRemoteProcedureCall((int*)"\x10");
    client->UnregisterAsRemoteProcedureCall((int*)"\x11");
    client->UnregisterAsRemoteProcedureCall((int*)"\x12");
    client->UnregisterAsRemoteProcedureCall((int*)"\x13");
    client->UnregisterAsRemoteProcedureCall((int*)"\x14");
    client->UnregisterAsRemoteProcedureCall((int*)"\x15");
    client->UnregisterAsRemoteProcedureCall((int*)"\x16");
    client->UnregisterAsRemoteProcedureCall((int*)"@");
    client->UnregisterAsRemoteProcedureCall((int*)"A");
    client->UnregisterAsRemoteProcedureCall((int*)"7");
    client->UnregisterAsRemoteProcedureCall((int*)"Q");
    client->UnregisterAsRemoteProcedureCall((int*)"R");
    client->UnregisterAsRemoteProcedureCall((int*)"S");
    client->UnregisterAsRemoteProcedureCall((int*)"T");
    client->UnregisterAsRemoteProcedureCall((int*)"\xa9");
    client->UnregisterAsRemoteProcedureCall((int*)"\xad");
    client->UnregisterAsRemoteProcedureCall((int*)"\xae");
    client->UnregisterAsRemoteProcedureCall((int*)"\xaf");
    client->UnregisterAsRemoteProcedureCall((int*)"\xb0");
    client->UnregisterAsRemoteProcedureCall((int*)"\xb2");
    client->UnregisterAsRemoteProcedureCall((int*)"0");
    client->UnregisterAsRemoteProcedureCall((int*)"L");
    client->UnregisterAsRemoteProcedureCall((int*)"M");
    client->UnregisterAsRemoteProcedureCall((int*)"N");
}

// 0x00018580
void ScrClearAnimations(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    stream.Read(id);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    if (pool)
    {
        CPed* ped = 0;
        const WORD localId = pool->localId;
        if (id == localId)
            ped = pool->local->m_state.ped;
        else if (id < 1004 && pool->connected[id])
        {
            CPlayerInfo* info = pool->players[id];
            if (CRemotePlayer* remote = info ? info->remote : 0)
            {
                ped = remote->m_state.ped;
                remote->m_state.scriptedAnimation = 0;
            }
        }
        if (ped)
        {
            CMatrix matrix;
            ped->GetMatrix(&matrix);
            ped->Teleport(matrix.position.x, matrix.position.y, matrix.position.z);
        }
    }
}

// 0x00018690
void ScrSetPlayerSpecialAction(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    BYTE action;
    stream.Read(action);
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->pools->players;
    if (players)
    {
        CLocalPlayer* local = players->local;
        local->SetSpecialAction(action);
    }
}

// 0x00018740
void ScrSetPlayerFightingStyle(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    BYTE style = 0;
    stream.Read(id);
    stream.Read(style);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    if (pool)
    {
        CPed* ped;
        const WORD localId = pool->localId;
        if (id == localId)
        {
            CLocalPlayer* local = pool->local;
            ped = local->m_state.ped;
        }
        else
        {
            if (id >= 1004 || !pool->connected[id])
                return;
            CPlayerInfo* info = pool->players[id];
            CRemotePlayer* remote = info ? info->remote : 0;
            ped = remote->m_state.ped;
        }
        if (ped)
            ped->SetFightingStyle(style);
    }
}

// 0x00018850
void ScrSetPlayerVelocity(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CVector velocity;
    stream.Read(velocity.x);
    stream.Read(velocity.y);
    stream.Read(velocity.z);
    CPed* ped = g_pGame->GetPlayerPed();
    if (ped)
    {
        if (ped->IsOnGround())
            ped->SetFlags(ped->GetFlags() ^ 3);
        ped->SetSpeed(velocity);
    }
}

// 0x00018950
void ScrSetVehicleVelocity(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    BYTE type = 0;
    CVector velocity;
    stream.Read(type);
    stream.Read(velocity.x);
    stream.Read(velocity.y);
    stream.Read(velocity.z);
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->pools->vehicles;
    CPed* ped = g_pGame->GetPlayerPed();
    if (ped && ped->IsInVehicle())
    {
        WORD id = pool->Find(ped->GetVehicle());
        if (id != 0xffff && id < 2000 && pool->m_bNotEmpty[id])
        {
            CVehicle* vehicle = pool->m_pObjects[id];
            if (vehicle)
            {
                if (type == 0)
                    vehicle->SetSpeed(velocity);
                else if (type == 1)
                    vehicle->SetTurnSpeed(velocity);
            }
        }
    }
}

// 0x00018ac0
void ScrSetPlayerWidescreen(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE enabled;
    stream.Read(enabled);
    g_pChat->AddDebugMessage("Widescreen = %i", (int)enabled);
    Scripting::ProcessCommand(&g_rpcWidescreenCommand, (int)enabled);
}

// R5 address to verify
void ScrSetVehicleTires(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    BYTE tires;
    stream.Read(id);
    stream.Read(tires);
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->pools->vehicles;
    CVehicle* vehicle = id < 2000 && pool->m_bNotEmpty[id] ? pool->m_pObjects[id] : 0;
    if (pool && vehicle)
        vehicle->SetTires(tires);
}

// R5 address to verify
void ScrPlayerOpcode052C(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    DWORD value;
    stream.Read(value);
    if (g_pGame->GetPlayerPed())
        Scripting::ProcessCommand(&g_rpcPlayerOpcode052cCommand, 0, value);
}

// R5 address to verify
void ScrPlayerOpcode03FD(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    DWORD value;
    stream.Read(value);
    if (g_pGame->GetPlayerPed())
        Scripting::ProcessCommand(&g_rpcPlayerOpcode03fdCommand, 0, value);
}

// 0x00018db0
void ScrSetPlayerDrunkLevel(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    DWORD level;
    stream.Read(level);
    CPed* ped = g_pGame->GetPlayerPed();
    if (ped)
        ped->SetDrunkLevel(level);
}

// 0x00018e50
void ScrSetPlayerArmedWeapon(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CPed* ped = g_pGame->GetPlayerPed();
    if (!ped)
        return;
    int weapon;
    stream.Read(weapon);
    if (weapon >= 0 && weapon <= 46)
        ped->SetArmedWeapon(weapon, 0);
}

// 0x00018f00
void ScrSetPlayerAttachedObject(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    PedAccessoryState info;
    memset(&info, 0, sizeof(info));
    WORD player;
    int index;
    bool create;
    stream.Read(player);
    stream.Read(index);
    stream.Read(create);
    const bool add = create;
    if (add)
        stream.Read((char*)&info, 52);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    if (!pool)
        return;
    CPed* ped;
    const WORD localId = pool->localId;
    if (player == localId)
        ped = pool->local->m_state.ped;
    else
    {
        if (player >= 1004 || !pool->connected[player])
            return;
        CRemotePlayer* remote = pool->players[player] ? pool->players[player]->remote : 0;
        ped = remote->m_state.ped;
    }
    if (ped)
    {
        if (!add)
            ped->DeleteAccessory(index);
        else
            ped->AddAccessory(index, &info);
    }
}

// 0x00019050
void ScrPlayCrimeReport(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD unused;
    BOOL useVehicle = 0;
    int model = 0;
    DWORD color = 0, first = 0;
    CVector position;
    stream.Read(unused);
    stream.Read(useVehicle);
    stream.Read(model);
    stream.Read(color);
    stream.Read(first);
    stream.Read(position.x);
    stream.Read(position.y);
    stream.Read(position.z);
    // Native passes a pointer to the three-word vector, not its first DWORD.
    g_pGame->ApplyPreviewAnimation(first, (DWORD)&position, useVehicle, model, color);
}

// 0x00019190
void ScrSetPlayerSkin(RPCParameters* parameters)
{
    int model = 0;
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    if (!pool)
        return;

    DWORD id;
    stream.Read(id);
    stream.Read(model);
    const int skin = model;
    if (!GameIsPedModel(skin))
    {
        if (g_pChat)
            g_pChat->AddInfoMessage("Warning: SetPlayerSkin %d isn't a valid ped model.", skin);
        return;
    }
    // Fresh load of id after the skin check (R5: push edi; mov edi,[id]).
    DWORD player = *(volatile DWORD*)&id;
    if (player == pool->localId)
    {
        CLocalPlayer* local = pool->local;
        local->m_state.ped->SetModelIndex(skin);
    }
    else if ((WORD)player < 1004 && pool->connected[(WORD)player])
    {
        CRemotePlayer* remote = pool->GetPlayer((WORD)player);
        if (remote->IsActive())
        {
            CPed* ped = pool->GetPlayer((WORD)player)->m_state.ped;
            if (ped)
                ped->SetModelIndex(skin);
        }
    }
}

// 0x00019320
void ScrSetPlayerPosition(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->pools->players;
    if (!players)
        return;
    CLocalPlayer* local = players->local;
    if (!local)
        return;
    CVector position;
    stream.Read(position.x);
    stream.Read(position.y);
    stream.Read(position.z);
    local->m_state.surfingMode = 0;
    local->SetSurfingEntity(0, 0);
    CPed* ped = local->m_state.ped;
    ped->Teleport(position.x, position.y, position.z);
}

// 0x00019440
void ScrSetPlayerPositionFindZ(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->pools->players;
    CLocalPlayer* local = players->local;
    CVector position;
    stream.Read(position.x);
    stream.Read(position.y);
    stream.Read(position.z);
    position.z = g_pGame->FindGroundZ(position.x, position.y, position.z) + 1.5f;
    local->m_state.surfingMode = 0;
    local->SetSurfingEntity(0, 0);
    CPed* ped = local->m_state.ped;
    ped->Teleport(position.x, position.y, position.z);
}

// 0x00019550
void ScrSetPlayerHealth(RPCParameters* parameters)
{
    CNetGame* game = (CNetGame*)g_pNetGame;
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    CPlayerPool* players = game->pools->players;
    CLocalPlayer* local = players->local;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    float health;
    stream.Read(health);
    const float amount = health;
    CPed* ped = local->m_state.ped;
    ped->SetHealth(amount);
}

// 0x00019600
void ScrPutPlayerInVehicle(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    BYTE seat;
    stream.Read(id);
    stream.Read(seat);
    DWORD ref = ((CNetGame*)g_pNetGame)->GetVehiclePool()->GetRef(id);
    CVehiclePool* vp = ((CNetGame*)g_pNetGame)->GetVehiclePool();
    CVehicle* vehicle = (id < 2000 && vp->m_bNotEmpty[id]) ? vp->m_pObjects[id] : 0;
    if (ref && vehicle)
        g_pGame->GetPlayerPed()->PutIntoVehicle(ref, seat);
}

// 0x00019710
void ScrSetPlayerTeam(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    WORD id;
    BYTE team;
    stream.Read(id);
    stream.Read(team);
    const WORD localId = pool->localId;
    if (id == localId)
    {
        CLocalPlayer* local = pool->local;
        local->m_state.team = team;
    }
    else if (id <= 1004)
    {
        CPlayerInfo* info = pool->players[id];
        if (info && info->remote)
            info->remote->m_state.team = team;
    }
}

// 0x00019800
void ScrSetPlayerColor(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    WORD player;
    DWORD color;
    stream.Read(player);
    stream.Read(color);
    const WORD localId = pool->localId;
    if (player == localId)
    {
        CLocalPlayer* local = pool->local;
        local->SetColor(color);
    }
    // The original also accepts player ID 1004.
    else if (player <= 1004)
    {
        CPlayerInfo* info = pool->players[player];
        if (info && info->remote)
            info->remote->SetColor(color);
    }
}

// 0x000198f0
void ScrDisplayGametext(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    char text[256];
    memset(text, 0, sizeof(text));
    int style, time, length;
    stream.Read(style);
    stream.Read(time);
    stream.Read(length);
    if (length >= 1 && length <= 200)
    {
        stream.Read(text, length);
        text[length] = 0;
        g_pGame->DisplayGameText(text, time, style);
    }
}

// 0x00019a00
void ScrSetPlayerInterior(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE interior;
    stream.Read(interior);
    g_pGame->GetPlayerPed()->LinkToInterior(interior, TRUE);
}

// 0x00019aa0
void ScrSetPlayerCameraPosition(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CVector position;
    stream.Read(position.x);
    stream.Read(position.y);
    stream.Read(position.z);
    CCamera* camera = g_pGame->m_pCamera;
    camera->Set(position.x, position.y, position.z, 0.0f, 0.0f, 0.0f);
}

// 0x00019b70
void ScrSetPlayerCameraLookAt(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CVector position;
    BYTE style = 0;
    stream.Read(position.x);
    stream.Read(position.y);
    stream.Read(position.z);
    stream.Read(style);
    if (style < 1 || style > 2)
        style = 2;
    CCamera* camera = g_pGame->m_pCamera;
    camera->PointAt(position.x, position.y, position.z, style);
}

// 0x00019c70
void ScrSetVehiclePosition(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    float x, z, y;
    stream.Read(id);
    stream.Read(x);
    stream.Read(y);
    stream.Read(z);
    if (g_pNetGame)
    {
        if (((CNetGame*)g_pNetGame)->GetVehiclePool() && ((CNetGame*)g_pNetGame)->GetVehiclePool()->DoesExist(id))
        {
            CVehicle* vehicle = (id < 2000 && ((CNetGame*)g_pNetGame)->GetVehiclePool()->m_bNotEmpty[id]) ? ((CNetGame*)g_pNetGame)->GetVehiclePool()->m_pObjects[id] : 0;
            vehicle->Teleport(x, y, z);
        }
    }
}

// 0x00019d80
void ScrSetVehicleZAngle(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    float angle;
    stream.Read(id);
    stream.Read(angle);
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->pools->vehicles;
    if (pool && id < 2000 && pool->m_bNotEmpty[id])
        pool->m_pObjects[id]->SetRotation(angle);
}

// 0x00019e60
void ScrSetVehicleParamsForPlayer(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    BYTE objective, locked;
    stream.Read(id);
    stream.Read(objective);
    stream.Read(locked);
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->pools->vehicles;
    if (pool)
        pool->AssignSpecialParams(id, objective, locked);
}

// 0x00019f30
void ScrLinkVehicleToInterior(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    BYTE interior;
    stream.Read(id);
    stream.Read(interior);
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->pools->vehicles;
    pool->ChangeInterior(id, interior);
}

// 0x00019ff0
void ScrAttachCameraToObject(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    stream.Read(id);
    CObjectPool* pool = ((CNetGame*)g_pNetGame)->pools->objects;
    if (pool->IsActive(id))
    {
        CPlayerPool* players = ((CNetGame*)g_pNetGame)->pools->players;
        CLocalPlayer* local = players->local;
        local->m_state.spectateProcessed = 1;
        CObjectPool* objects = ((CNetGame*)g_pNetGame)->pools->objects;
        CEntity* object = objects->Get(id);
        g_pGame->m_pCamera->Attach(object);
    }
}

// 0x0001a0f0
void ScrInterpolateCamera(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    bool move = true;
    CVector from, to;
    int time;
    BYTE mode;
    stream.Read(move);
    stream.Read(from.x);
    stream.Read(from.y);
    stream.Read(from.z);
    stream.Read(to.x);
    stream.Read(to.y);
    stream.Read(to.z);
    stream.Read(time);
    stream.Read(mode);
    if (mode < 1 || mode > 2)
        mode = 2;
    if (time > 0)
    {
        CPlayerPool* players = ((CNetGame*)g_pNetGame)->pools->players;
        CLocalPlayer* local = players->local;
        local->m_state.spectateProcessed = 1;
        if (move)
        {
            CCamera* camera = g_pGame->m_pCamera;
            camera->SetMoveVector(&from, &to, time, mode);
        }
        else
        {
            CCamera* camera = g_pGame->m_pCamera;
            camera->SetTrackVector(&from, &to, time, mode);
        }
    }
}

// 0x0001a290
void ScrTogglePlayerControllable(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE enabled;
    stream.Read(enabled);
    g_pGame->GetPlayerPed()->SetControllable(enabled);
}

// 0x0001a330
void ScrPlaySound(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    int sound;
    float x, y, z;
    stream.Read(sound);
    stream.Read(x);
    stream.Read(y);
    stream.Read(z);
    CAudio* audio = g_pGame->m_pAudio;
    audio->Play(sound, x, y, z);
}

// 0x0001a410
void ScrSetPlayerWorldBounds(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    stream.Read(((CNetGame*)g_pNetGame)->settings->worldBounds[0]);
    stream.Read(((CNetGame*)g_pNetGame)->settings->worldBounds[1]);
    stream.Read(((CNetGame*)g_pNetGame)->settings->worldBounds[2]);
    stream.Read(((CNetGame*)g_pNetGame)->settings->worldBounds[3]);
}

// 0x0001a500
void ScrGivePlayerMoney(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    int amount;
    stream.Read(amount);
    g_pGame->IncreasePlayerMoney(amount);
}

// 0x0001a5a0
void ScrSetPlayerFacingAngle(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    float angle;
    stream.Read(angle);
    g_pGame->GetPlayerPed()->SetRotation(angle);
}

// 0x0001a640
void ScrGivePlayerWeapon(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    int weapon, ammo;
    stream.Read(weapon);
    stream.Read(ammo);
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->pools->players;
    const int ammunition = ammo;
    CLocalPlayer* local = players->local;
    CPed* ped = local->m_state.ped;
    const int weaponId = weapon;
    ped->GiveWeapon(weaponId, ammunition);
}

// 0x0001a700
void ScrReadAndDiscardRpc64(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD ignored;
    stream.Read(ignored);
}

// 0x0001a790
void ScrSetPlayerMapIcon(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    BYTE id, icon, type;
    CVector position;
    DWORD color;
    stream.Read(id);
    stream.Read(position.x);
    stream.Read(position.y);
    stream.Read(position.z);
    stream.Read(icon);
    stream.Read(color);
    stream.Read(type);
    ((CNetGame*)g_pNetGame)->CreateMapIcon(id, position.x, position.y, position.z, icon, color, type);
}

// 0x0001a8b0
void ScrRemovePlayerMapIcon(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE id;
    stream.Read(id);
    ((CNetGame*)g_pNetGame)->RemoveMapIcon(id);
}

// 0x0001a950
void ScrApplyAnimation(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    char library[256], name[256];
    memset(library, 0, 256);
    memset(name, 0, 256);
    WORD id;
    BYTE libraryLength, nameLength;
    float speed;
    bool loop, lockX, lockY, freeze;
    int time;
    stream.Read(id);
    stream.Read(libraryLength);
    stream.Read(library, libraryLength);
    stream.Read(nameLength);
    stream.Read(name, nameLength);
    stream.Read(speed);
    stream.Read(loop);
    stream.Read(lockX);
    stream.Read(lockY);
    stream.Read(freeze);
    stream.Read(time);
    library[libraryLength] = 0;
    name[nameLength] = 0;
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    if (pool)
    {
        CPed* ped;
        const WORD localId = pool->localId;
        if (id == localId)
        {
            CLocalPlayer* local = pool->local;
            ped = local->m_state.ped;
        }
        else
        {
            if (id >= 1004 || !pool->connected[id])
                return;
            CPlayerInfo* info = pool->players[id];
            if (!info || !info->remote)
                return;
            CRemotePlayer* remote = info->remote;
            ped = remote->m_state.ped;
            remote->m_state.scriptedAnimation = 1;
        }
        if (ped)
            ped->ApplyAnimation(name, library, speed, loop, lockX, lockY, freeze, time);
    }
}

// 0x0001ab60
void ScrSetPlayerArmor(RPCParameters* parameters)
{
    CNetGame* game = (CNetGame*)g_pNetGame;
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    CPlayerPool* players = game->pools->players;
    CLocalPlayer* local = players->local;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    float armour;
    stream.Read(armour);
    const float amount = armour;
    CPed* ped = local->m_state.ped;
    ped->SetArmour(amount);
}

// 0x0001ac10
void ScrSetPlayerAmmo(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    CLocalPlayer* local = ((CNetGame*)g_pNetGame)->pools->players->local;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    BYTE weapon;
    WORD ammo;
    stream.Read(weapon);
    stream.Read(ammo);
    CPed* ped = local->m_state.ped;
    ped->SetWeaponAmmo(weapon, ammo);
}

// 0x0001acd0
void ScrSetGravity(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    float gravity;
    stream.Read(gravity);
    g_pGame->SetWorldGravity(gravity);
}

// 0x0001ad70
void ScrSetVehicleHealth(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    float health;
    stream.Read(id);
    stream.Read(health);
    if (((CNetGame*)g_pNetGame)->GetVehiclePool() && ((CNetGame*)g_pNetGame)->GetVehiclePool()->DoesExist(id))
    {
        CVehicle* vehicle = (id < 2000 && ((CNetGame*)g_pNetGame)->GetVehiclePool()->m_bNotEmpty[id]) ? ((CNetGame*)g_pNetGame)->GetVehiclePool()->m_pObjects[id] : 0;
        if (vehicle)
            vehicle->SetHealth(health);
    }
}

// 0x0001ae50
void ScrAttachTrailerToVehicle(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    if (!((CNetGame*)g_pNetGame)->pools->vehicles)
        return;
    WORD trailerId, tractorId;
    stream.Read(trailerId);
    stream.Read(tractorId);
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->pools->vehicles;
    CVehicle* trailer = trailerId < 2000 && pool->m_bNotEmpty[trailerId] ? pool->m_pObjects[trailerId] : 0;
    CVehicle* tractor = tractorId < 2000 && pool->m_bNotEmpty[tractorId] ? pool->m_pObjects[tractorId] : 0;
    if (trailer && tractor)
    {
        tractor->SetTrailer(trailer);
        tractor->AttachTrailer();
    }
}

// 0x0001af90
void ScrDetachTrailerFromVehicle(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    CVehiclePool* initialPool = ((CNetGame*)g_pNetGame)->pools->vehicles;
    if (!initialPool)
        return;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    stream.Read(id);
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->pools->vehicles;
    if (id < 2000 && pool->m_bNotEmpty[id])
    {
        CVehicle* vehicle = pool->m_pObjects[id];
        if (vehicle)
        {
            vehicle->DetachTrailer();
            vehicle->SetTrailer(0);
        }
    }
}

// 0x0001b070
void ObjectReadMaterials(BYTE count, CObject* object, RakNet::BitStream* stream)
{
    DWORD color = 0;
    BYTE length = 0, type, index, size, fontSize, bold, alignment;
    WORD model;
    DWORD fontColor, backgroundColor;
    char dictionary[257], texture[257], font[257], text[2049];
    for (unsigned left = count; left; --left)
    {
        memset(dictionary, 0, sizeof(dictionary));
        memset(texture, 0, sizeof(texture));
        memset(font, 0, sizeof(font));
        memset(text, 0, sizeof(text));
        stream->Read(type);
        if (type == 1)
        {
            stream->Read(index);
            stream->Read(model);
            stream->Read(length);
            stream->Read(dictionary, length);
            stream->Read(length);
            stream->Read(texture, length);
            stream->Read(color);
            if (strlen(dictionary) < 32 && strlen(texture) < 32)
            {
                int materialModel = model;
                if (materialModel == 0xffff || materialModel > 20000)
                    materialModel = -1;
                if (object)
                    object->SetMaterial(materialModel, index, dictionary, texture, color);
            }
        }
        else if (type == 2)
        {
            stream->Read(index);
            stream->Read(size);
            stream->Read(length);
            stream->Read(font, length);
            stream->Read(fontSize);
            stream->Read(bold);
            stream->Read(fontColor);
            stream->Read(backgroundColor);
            stream->Read(alignment);
            StringCompressor::Instance()->DecodeString(text, 2048, stream, 0);
            if (strlen(font) < 32 && strlen(text) && object)
                object->SetMaterialText(index, text, size, font, fontSize, bold, fontColor, backgroundColor, alignment);
        }
    }
}

// 0x0001b340
void ScrCreateObject(RPCParameters* parameters)
{
    WORD id = 0xffff;
    int model = -1;
    CVector position = {0, 0, 0}, rotation = {0, 0, 0};
    float distance = 0;
    WORD vehicle = 0xffff, attachedObject = 0xffff;
    CVector offset = {0, 0, 0}, attachedRotation = {0, 0, 0};
    BYTE syncRotation = 0, materials = 0, noCameraCollision = 0;
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    stream.Read(id);
    stream.Read(model);
    stream.Read(position.x);
    stream.Read(position.y);
    stream.Read(position.z);
    stream.Read(rotation.x);
    stream.Read(rotation.y);
    stream.Read(rotation.z);
    stream.Read(distance);
    stream.Read(noCameraCollision);
    stream.Read(vehicle);
    stream.Read(attachedObject);
    if (vehicle != 0xffff || attachedObject != 0xffff)
    {
        stream.Read(offset.x);
        stream.Read(offset.y);
        stream.Read(offset.z);
        stream.Read(attachedRotation.x);
        stream.Read(attachedRotation.y);
        stream.Read(attachedRotation.z);
        stream.Read(syncRotation);
    }
    stream.Read(materials);
    CObjectPool* pool = ((CNetGame*)g_pNetGame)->pools->objects;
    pool->Create(id, model, position, rotation, distance);
    BYTE* poolState = (BYTE*)pool;
    CObject* object;
    if (id <= 1000 && *(DWORD*)(poolState + 4 + id * 4))
        object = *(CObject**)(poolState + 0xfa4 + id * 4);
    else
        object = 0;
    if (vehicle != 0xffff)
    {
        if (object)
            object->SetAttachedVehicle(vehicle, &offset, &attachedRotation);
    }
    else if (attachedObject != 0xffff)
    {
        if (object)
            object->SetAttachedObject(attachedObject, &offset, &attachedRotation, syncRotation);
    }
    if (materials > 0)
        ObjectReadMaterials(materials, object, &stream);
    if (object && noCameraCollision)
        ((BYTE*)object)[0x53] = 1;
}

// 0x0001b6a0
void ScrSetObjectMaterial(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    BYTE* pool = (BYTE*)((CNetGame*)g_pNetGame)->pools->objects;
    WORD id;
    stream.Read(id);
    CObject* object;
    if (id <= 1000 && *(DWORD*)(pool + 4 + id * 4))
        object = *(CObject**)(pool + 0xfa4 + id * 4);
    else
        object = 0;
    char dictionary[257], texture[257], font[257], text[2049];
    memset(dictionary, 0, sizeof(dictionary));
    memset(texture, 0, sizeof(texture));
    memset(font, 0, sizeof(font));
    memset(text, 0, sizeof(text));
    BYTE length = 0, type, index, size, fontSize, bold, alignment;
    DWORD color = 0, fontColor, backgroundColor;
    WORD model;
    stream.Read(type);
    if (type == 1)
    {
        stream.Read(index);
        stream.Read(model);
        stream.Read(length);
        stream.Read(dictionary, length);
        stream.Read(length);
        stream.Read(texture, length);
        stream.Read(color);
        if (strlen(dictionary) < 32 && strlen(texture) < 32)
        {
            int materialModel = model;
            if (materialModel == 0xffff)
                materialModel = -1;
            if (object)
                object->SetMaterial(materialModel, index, dictionary, texture, color);
        }
    }
    else if (type == 2)
    {
        stream.Read(index);
        stream.Read(size);
        stream.Read(length);
        stream.Read(font, length);
        stream.Read(fontSize);
        stream.Read(bold);
        stream.Read(fontColor);
        stream.Read(backgroundColor);
        stream.Read(alignment);
        StringCompressor::Instance()->DecodeString(text, 2048, &stream, 0);
        if (strlen(font) < 32 && strlen(text) && object)
            object->SetMaterialText(index, text, size, font, fontSize, bold, fontColor, backgroundColor, alignment);
    }
}

// 0x0001ba10
void ScrSetObjectPosition(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    float x, y, z;
    float unusedRotation;
    stream.Read(id);
    stream.Read(x);
    stream.Read(y);
    stream.Read(z);
    stream.Read(unusedRotation);
    CEntity* object = ((CNetGame*)g_pNetGame)->pools->objects->Get(id);
    if (object)
        object->Teleport(x, y, z);
}

// 0x0001bb20
void ScrSetObjectRotation(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    CVector rotation;
    stream.Read(id);
    stream.Read(rotation.x);
    stream.Read(rotation.y);
    stream.Read(rotation.z);
    CObjectPool* pool = ((CNetGame*)g_pNetGame)->pools->objects;
    if (pool)
    {
        CObject* object = (CObject*)pool->Get(id);
        if (object)
            object->SetRotation(&rotation);
    }
}

// 0x0001bc20
void ScrDestroyObject(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    stream.Read(id);
    CNetGamePools* pools = ((CNetGame*)g_pNetGame)->pools;
    CObjectPool* pool = pools->objects;
    CPlayerPool* players = pools->players;
    CLocalPlayer* local = players->local;
    if (id <= 1000 && *(DWORD*)((BYTE*)pool + 4 + id * 4))
    {
        CObject* object = *(CObject**)((BYTE*)pool + 0xfa4 + id * 4);
        if (object)
        {
            if (local && local->m_state.surfingEntity == object)
            {
                local->m_state.surfingEntity = 0;
                local->m_state.surfingMode = 0;
            }
            pool->Delete(id);
        }
    }
}

// 0x0001bd10
void ScrCreateExplosion(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    float x, y, z, radius;
    int type;
    stream.Read(x);
    stream.Read(y);
    stream.Read(z);
    stream.Read(type);
    stream.Read(radius);
    // Preserve native descriptor "fffii" despite its double-promoted radius argument.
    Scripting::ProcessCommand(&g_rpcExplosionCommand, (double)x, (double)y, (double)z, type, (double)radius);
}

// 0x0001be20
void ScrShowPlayerNametagForPlayer(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    BYTE show;
    stream.Read(id);
    stream.Read(show);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    if (id < 1004)
    {
        const unsigned offset = id * sizeof(DWORD);
        BYTE* state = (BYTE*)pool;
        const DWORD connected = *(DWORD*)(state + offsetof(CPlayerPool, connected) + offset);
        if (connected)
        {
            CPlayerInfo* info = *(CPlayerInfo**)(state + offsetof(CPlayerPool, players) + offset);
            CRemotePlayer* remote = info ? info->remote : 0;
            remote->m_state.showNameTag = show != 0;
        }
    }
}

// 0x0001bf00
void ScrMoveObject(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    // Keep scalar read slots in the native stack order.
    struct
    {
        float positionZ, positionY, positionX;
        CVector rotation;
        float speed;
        float originX, originZ, originY;
    } values;
    stream.Read(id);
    stream.Read(values.originX);
    stream.Read(values.originY);
    stream.Read(values.originZ);
    stream.Read(values.positionX);
    stream.Read(values.positionY);
    stream.Read(values.positionZ);
    stream.Read(values.speed);
    stream.Read(values.rotation.x);
    stream.Read(values.rotation.y);
    stream.Read(values.rotation.z);
    CObjectEdit* edit = (CObjectEdit*)g_deviceObjectEdit;
    if (edit && edit->editing && edit->objectId == id)
        return;
    BYTE* pool = (BYTE*)((CNetGame*)g_pNetGame)->pools->objects;
    if (id <= 1000 && *(DWORD*)(pool + 4 + id * 4))
    {
        CObject* object = *(CObject**)(pool + 0xfa4 + id * 4);
        if (object)
            object->Move(values.positionX, values.positionY, values.positionZ, values.speed, values.rotation.x, values.rotation.y, values.rotation.z);
    }
}

// 0x0001c0b0
void ScrStopObject(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    stream.Read(id);
    BYTE* pool = (BYTE*)((CNetGame*)g_pNetGame)->pools->objects;
    if (id <= 1000 && *(DWORD*)(pool + 4 + id * 4))
    {
        CObject* object = *(CObject**)(pool + 0xfa4 + id * 4);
        if (object)
            object->Stop();
    }
}

// 0x0001c170
void ScrStopObjectCameraCollision(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    stream.Read(id);
    BYTE* objects = (BYTE*)((CNetGame*)g_pNetGame)->pools->objects;
    if (id <= 1000 && *(DWORD*)(objects + 4 + id * 4))
    {
        CEntity* object = *(CEntity**)(objects + 0xfa4 + id * 4);
        if (object)
            ((BYTE*)object)[0x53] = 1;
    }
}

// 0x0001c230
void ScrSetNumberPlate(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    BYTE length = 0;
    char text[33];
    memset(text, 0, sizeof(text));
    WORD id;
    stream.Read(id);
    stream.Read(length);
    if (length <= 32)
    {
        stream.Read(text, length);
        CVehiclePool* pool = ((CNetGame*)g_pNetGame)->pools->vehicles;
        if (pool && id < 2000 && pool->m_bNotEmpty[id])
            pool->m_pObjects[id]->SetLicensePlateText(text);
    }
}

// 0x0001c350
void ScrTogglePlayerSpectating(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->pools->players;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    BOOL enabled;
    stream.Read(enabled);
    CLocalPlayer* local = players->local;
    local->ToggleSpectating(enabled);
}

// 0x0001c400
void ScrPlayerSpectatePlayer(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    BYTE mode;
    stream.Read(id);
    stream.Read(mode);
    switch (mode)
    {
        case 2: mode = 15; break;
        case 3: mode = 14; break;
        default: mode = 4; break;
    }
    CNetGame* game = (CNetGame*)g_pNetGame;
    CPlayerPool* players = game->pools->players;
    CLocalPlayer* local = players->local;
    local->m_state.spectateCameraMode = mode;
    local->SpectatePlayer(id);
}

// 0x0001c4e0
void ScrPlayerSpectateVehicle(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    BYTE mode;
    stream.Read(id);
    stream.Read(mode);
    switch (mode)
    {
        case 2: mode = 15; break;
        case 3: mode = 14; break;
        default: mode = 3; break;
    }
    CNetGame* game = (CNetGame*)g_pNetGame;
    CPlayerPool* players = game->pools->players;
    CLocalPlayer* local = players->local;
    local->m_state.spectateCameraMode = mode;
    local->SpectateVehicle(id);
}

// 0x0001c5c0
void ScrMoveVehicleComponent(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->pools->vehicles;
    if (!pool)
        return;

    WORD id, component;
    stream.Read(id);
    stream.Read(component);
    if (id < 2000 && pool->m_bNotEmpty[id])
    {
        CVehicle* vehicle = pool->m_pObjects[id];
        vehicle->RemoveComponent(component);
    }
}

// 0x0001c6a0
void ScrAttachObjectToPlayer(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD player, id;
    float offsetX, offsetY, offsetZ, rotationX, rotationY, rotationZ;
    stream.Read(id);
    stream.Read(player);
    stream.Read(offsetX);
    stream.Read(offsetY);
    stream.Read(offsetZ);
    stream.Read(rotationX);
    stream.Read(rotationY);
    stream.Read(rotationZ);
    CNetGamePools* pools = ((CNetGame*)g_pNetGame)->pools;
    BYTE* objectPool = (BYTE*)pools->objects;
    if (id > 1000 || !*(DWORD*)(objectPool + 4 + id * 4))
        return;
    CObject* object = *(CObject**)(objectPool + 0xfa4 + id * 4);
    if (!object)
        return;
    CPlayerPool* players = pools->players;
    const WORD localId = players->localId;
    if (player == localId)
    {
        CPed* ped = players->local->m_state.ped;
        DWORD pedHandle = ped->m_nHandle;
        Scripting::ProcessCommand(&g_rpcAttachObjectToPlayerCommand, object->m_nHandle, pedHandle, (double)offsetX, (double)offsetY,
                                  (double)offsetZ, (double)rotationX, (double)rotationY, (double)rotationZ);
    }
    else
    {
        if (player > 1004)
            return;
        CPlayerInfo* info = players->players[player];
        if (!info || !info->remote)
            return;
        DWORD pedHandle = info->remote->m_state.ped->m_nHandle;
        Scripting::ProcessCommand(&g_rpcAttachObjectToPlayerCommand, object->m_nHandle, pedHandle, (double)offsetX, (double)offsetY,
                                  (double)offsetZ, (double)rotationX, (double)rotationY, (double)rotationZ);
    }
}

// 0x0001c870
void ScrInitMenu(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    if (!g_pNetGame)
        return;
    CMenuPool* pool = ((CNetGame*)g_pNetGame)->pools->menus;
    BYTE id;
    int twoColumns;
    float x, y, width1, width2 = 0;
    CMenuInteraction interaction;
    stream.Read(id);
    stream.Read(twoColumns);
    memset(s_menuText, 0, sizeof(s_menuText));
    stream.Read(s_menuText, 32);
    stream.Read(x);
    stream.Read(y);
    stream.Read(width1);
    if (twoColumns)
        stream.Read(width2);
    stream.Read(interaction.enabled);
    for (int i = 0; i < 12; i++)
        stream.Read(interaction.rows[i]);
    // The original also checks menu ID 128.
    if (id <= 128 && pool->active[id])
        pool->Delete(id);
    CMenu* menu = pool->Create(id, x, y, (BYTE)((BYTE)twoColumns + 1), width1, width2, &interaction);
    if (menu)
    {
        menu->SetTitle(s_menuText);
        memset(s_menuText, 0, sizeof(s_menuText));
        stream.Read(s_menuText, 32);
        menu->SetColumnTitle(0, s_menuText);
        BYTE count;
        stream.Read(count);
        if (count > 12)
            return;
        for (BYTE row = 0; row < count; row++)
        {
            memset(s_menuText, 0, sizeof(s_menuText));
            stream.Read(s_menuText, 32);
            menu->AddItem(0, row, s_menuText);
        }
        if (twoColumns)
        {
            memset(s_menuText, 0, sizeof(s_menuText));
            stream.Read(s_menuText, 32);
            menu->SetColumnTitle(1, s_menuText);
            stream.Read(count);
            if (count > 12)
                return;
            for (BYTE row = 0; row < count; row++)
            {
                memset(s_menuText, 0, sizeof(s_menuText));
                stream.Read(s_menuText, 32);
                menu->AddItem(1, row, s_menuText);
            }
        }
    }
}

// 0x0001cb90
void ScrShowMenu(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    if (!g_pNetGame)
        return;

    BYTE id;
    stream.Read(id);
    CMenuPool* menus = ((CNetGame*)g_pNetGame)->pools->menus;
    menus->Show(id);
}

// 0x0001cc40
void ScrHideMenu(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    if (!g_pNetGame)
        return;

    BYTE id;
    stream.Read(id);
    CMenuPool* menus = ((CNetGame*)g_pNetGame)->pools->menus;
    menus->Hide(id);
}

// 0x0001ccf0
void ScrSetPlayerWantedLevel(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    if (!g_pGame)
        return;

    BYTE level;
    stream.Read(level);
    g_pGame->SetWantedLevel(level);
}

// 0x0001cd90
void ScrShowTextDraw(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD length = 0;
    CTextDrawPool* pool = ((CNetGame*)g_pNetGame)->pools->textDraws;
    if (pool)
    {
        WORD id;
        TextDrawTransmit info;
        char text[800];
        stream.Read(id);
        stream.Read((char*)&info, 63);
        stream.Read(length);
        if (length >= 800)
        {
            if (g_pChat)
                g_pChat->AddInfoMessage("Warning: ignoring large TextDraw size=%u", (unsigned)length);
            return;
        }
        stream.Read(text, length);
        text[length] = 0;
        pool->Create(id, &info, text);
    }
}

// 0x0001cec0
void ScrHideTextDrawForPlayer(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CTextDrawPool* pool = ((CNetGame*)g_pNetGame)->pools->textDraws;
    if (pool)
    {
        WORD id;
        stream.Read(id);
        pool->Delete(id);
    }
}

// 0x0001cf70
void ScrTextDrawSetString(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD length = 0;
    CTextDrawPool* pool = ((CNetGame*)g_pNetGame)->pools->textDraws;
    if (pool)
    {
        WORD id;
        char text[800];
        stream.Read(id);
        stream.Read(length);
        // Native accepts800 and writes its terminator one byte beyond this buffer.
        if (length <= 800)
        {
            stream.Read(text, length);
            text[length] = 0;
            if (id < 2304 && pool->active[id] && pool->draws[id])
                pool->draws[id]->SetText(text);
        }
    }
}

// 0x0001d080
void ScrGangZoneCreate(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CGangZonePool* zones = ((CNetGame*)g_pNetGame)->pools->gangZones;
    if (zones)
    {
        WORD id;
        float minX, minY, maxX, maxY;
        DWORD color;
        stream.Read(id);
        stream.Read(minX);
        stream.Read(minY);
        stream.Read(maxX);
        stream.Read(maxY);
        stream.Read(color);
        zones->Create(id, minX, minY, maxX, maxY, color);
    }
}

// 0x0001d1a0
void ScrGangZoneDestroy(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CGangZonePool* zones = ((CNetGame*)g_pNetGame)->pools->gangZones;
    if (zones)
    {
        WORD id;
        stream.Read(id);
        zones->Delete(id);
    }
}

// 0x0001d250
void ScrGangZoneFlash(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CGangZonePool* zones = ((CNetGame*)g_pNetGame)->pools->gangZones;
    if (zones)
    {
        WORD id;
        DWORD color;
        stream.Read(id);
        stream.Read(color);
        zones->StartFlashing(id, color);
    }
}

// 0x0001d310
void ScrGangZoneStopFlash(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CGangZonePool* zones = ((CNetGame*)g_pNetGame)->pools->gangZones;
    if (zones)
    {
        WORD id;
        stream.Read(id);
        zones->StopFlashing(id);
    }
}

// 0x0001d3c0
void ScrPlayAudioStream(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    char url[257];
    memset(url, 0, sizeof(url));
    BYTE length = 0;
    CVector position = {0, 0, 0};
    float radius = 0;
    bool spatial = false;
    stream.Read(length);
    stream.Read(url, length);
    stream.Read(position.x);
    stream.Read(position.y);
    stream.Read(position.z);
    stream.Read(radius);
    stream.ReadBits((BYTE*)&spatial, 8, true);
    if (g_renderAudioStream)
        g_renderAudioStream->Play(url, position.x, position.y, position.z, radius, spatial);
}

// 0x0001d530
void ScrRemoveBuildingForPlayer(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    int model = 0;
    float x = 0, y = 0, z = 0, radius = 0;
    stream.Read(model);
    stream.Read(x);
    stream.Read(y);
    stream.Read(z);
    stream.Read(radius);
    GameRemoveBuilding(model, x, y, z, radius);
}

// 0x0001d650
void ClickTextDraw(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    bool enabled = false;
    DWORD color = 0;
    stream.Read(enabled);
    stream.Read(color);
    if (g_renderObjectSelection && g_renderObjectSelection->enabled)
        g_renderObjectSelection->Enable(FALSE);
    CObjectEdit* edit = (CObjectEdit*)g_deviceObjectEdit;
    if (edit && edit->editing)
        edit->Disable(FALSE);
    if (enabled)
    {
        if (g_renderTextDrawSelection)
            g_renderTextDrawSelection->Enable(color);
    }
    else if (g_renderTextDrawSelection)
    {
        g_renderTextDrawSelection->Disable();
    }
}

// 0x0001d750
void ScrSetActorAnimation(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CActorPool* pool = ((CNetGame*)g_pNetGame)->pools->actors;
    if (pool)
    {
        char library[256], name[256];
        memset(library, 0, 256);
        memset(name, 0, 256);
        BYTE libraryLength, nameLength;
        WORD id;
        float speed;
        bool loop, lockX, lockY, freeze;
        int time;
        stream.Read(id);
        stream.Read(libraryLength);
        stream.Read(library, libraryLength);
        stream.Read(nameLength);
        stream.Read(name, nameLength);
        stream.Read(speed);
        stream.Read(loop);
        stream.Read(lockX);
        stream.Read(lockY);
        stream.Read(freeze);
        stream.Read(time);
        library[libraryLength] = 0;
        name[nameLength] = 0;
        BYTE* slots = (BYTE*)pool;
        if (id < 1000 && *(DWORD*)(slots + 0xfa4 + id * 4))
        {
            CActor* actor = *(CActor**)(slots + 4 + id * 4);
            if (actor)
                actor->PerformAnimation(name, library, speed, loop, lockX, lockY, freeze, time);
        }
    }
}

// R5 address to verify
void ScrClearActorAnimations(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    stream.Read(id);
    BYTE* pool = (BYTE*)((CNetGame*)g_pNetGame)->pools->actors;
    if (pool && id < 1000 && *(DWORD*)(pool + 0xfa4 + id * 4))
    {
        CActor* actor = *(CActor**)(pool + 4 + id * 4);
        if (actor)
            actor->ClearTasks();
    }
}

// 0x0001d9f0
void ScrSetActorRotation(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    float angle;
    WORD id;
    stream.Read(id);
    stream.Read(angle);
    BYTE* pool = (BYTE*)((CNetGame*)g_pNetGame)->pools->actors;
    if (pool && id < 1000 && *(DWORD*)(pool + 0xfa4 + id * 4))
    {
        CActor* actor = *(CActor**)(pool + 4 + id * 4);
        if (actor)
            actor->SetRotation(angle);
    }
}

// 0x0001dad0
void ScrSetActorPosition(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    CVector position;
    stream.Read(id);
    stream.Read(position.x);
    stream.Read(position.y);
    stream.Read(position.z);
    BYTE* pool = (BYTE*)((CNetGame*)g_pNetGame)->pools->actors;
    if (pool && id < 1000 && *(DWORD*)(pool + 0xfa4 + id * 4))
    {
        CActor* actor = *(CActor**)(pool + 4 + id * 4);
        if (actor)
            actor->Teleport(position.x, position.y, position.z);
    }
}

// 0x0001dbe0
void ScrSetActorHealth(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    float health;
    WORD id;
    stream.Read(id);
    stream.Read(health);
    BYTE* pool = (BYTE*)((CNetGame*)g_pNetGame)->pools->actors;
    if (pool && id < 1000 && *(DWORD*)(pool + 0xfa4 + id * 4))
    {
        CActor* actor = *(CActor**)(pool + 4 + id * 4);
        if (actor)
            actor->SetHealth(health);
    }
}

// 0x0001dcc0
void ScrSetCustomModelVirtualWorld(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    DWORD value = 0;
    stream.Read(value);
    BYTE* models = (BYTE*)g_customModels;
    if (models && *(DWORD*)(models + 0x217) != value)
    {
        *(DWORD*)(models + 0x217) = value;
        models[0x221] = 0;
        models[0x220] = 0;
    }
}

// 0x0001dd70
void ScrDeathMessage(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    WORD killer, victim;
    BYTE weapon;
    stream.Read(killer);
    stream.Read(victim);
    stream.Read(weapon);
    if (victim == 0xffff)
        return;
    WORD killerId = *(volatile WORD*)&killer;
    const char* killerName;
    DWORD killerColor;
    DWORD victimColor;
    if (killerId != 0xffff && pool->localId == killerId)
    {
        killerName = pool->localName.c_str();
        killerColor = pool->local->GetColorAsARGB();
    }
    else if (killerId != 0xffff && killerId < 1004 && pool->connected[killerId])
    {
        killerName = pool->GetName(killerId);
        killerColor = pool->GetPlayer(killerId)->GetColorAsARGB();
    }
    else
    {
        killerName = 0;
        killerColor = 0;
    }
    const char* victimName;
    WORD victimId = victim;
    if (pool->localId == victimId)
    {
        victimName = pool->localName.c_str();
        victimColor = pool->local->GetColorAsARGB();
    }
    else
    {
        DWORD isConn = 0;
        BYTE* slot = 0;
        if (victimId < 1004)
        {
            slot = (BYTE*)pool + victimId * 4;
            isConn = *(DWORD*)(slot + 0x2a);
        }
        if (isConn)
        {
            victimName = pool->GetName(victimId);
            CPlayerInfo* entry = 0;
            if (victimId <= 1004)
                entry = *(CPlayerInfo**)(slot + 0x1f8a);
            if (entry)
                victimColor = entry->GetRemotePlayer()->GetColorAsARGB();
            else
                victimColor = ((CRemotePlayer*)0)->GetColorAsARGB();
        }
        else
        {
            victimName = 0;
            victimColor = 0;
        }
    }
    if (g_deviceDeathWindow)
        ((CDeathWindow*)g_deviceDeathWindow)->AddMessage(killerName, victimName, killerColor, victimColor, weapon);
}

// 0x0001dfd0
void ScrSetPlayerName(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    WORD id;
    BYTE length, status;
    char name[25];
    stream.Read(id);
    stream.Read(length);
    if (length <= 24)
    {
        stream.Read(name, length);
        stream.Read(status);
        name[length] = 0;
        if (status == 1 && id <= 1004)
        {
            CPlayerInfo* info = pool->players[id];
            if (info)
                info->name.assign(name, strlen(name));
        }
        if (pool->localId == id)
            pool->localName.assign(name, strlen(name));
    }
}

// 0x0001e130
void RegisterScriptRPCs(RakClientInterface* client)
{
    client->RegisterAsRemoteProcedureCall((int*)"\xa7", ScrDisableVehicleCollisions);
    client->RegisterAsRemoteProcedureCall((int*)"8", ScrSetPlayerMapIcon);
    client->RegisterAsRemoteProcedureCall((int*)"\x90", ScrRemovePlayerMapIcon);
    client->RegisterAsRemoteProcedureCall((int*)"\x91", ScrSetPlayerAmmo);
    client->RegisterAsRemoteProcedureCall((int*)"\x92", ScrSetGravity);
    client->RegisterAsRemoteProcedureCall((int*)"\x93", ScrSetVehicleHealth);
    client->RegisterAsRemoteProcedureCall((int*)"\x94", ScrAttachTrailerToVehicle);
    client->RegisterAsRemoteProcedureCall((int*)"\x95", ScrDetachTrailerFromVehicle);
    client->RegisterAsRemoteProcedureCall((int*)",", ScrCreateObject);
    client->RegisterAsRemoteProcedureCall((int*)"-", ScrSetObjectPosition);
    client->RegisterAsRemoteProcedureCall((int*)".", ScrSetObjectRotation);
    client->RegisterAsRemoteProcedureCall((int*)"/", ScrDestroyObject);
    client->RegisterAsRemoteProcedureCall((int*)"O", ScrCreateExplosion);
    client->RegisterAsRemoteProcedureCall((int*)"P", ScrShowPlayerNametagForPlayer);
    client->RegisterAsRemoteProcedureCall((int*)"c", ScrMoveObject);
    client->RegisterAsRemoteProcedureCall((int*)"z", ScrStopObject);
    client->RegisterAsRemoteProcedureCall((int*)"{", ScrSetNumberPlate);
    client->RegisterAsRemoteProcedureCall((int*)"|", ScrTogglePlayerSpectating);
    client->RegisterAsRemoteProcedureCall((int*)"}", ScrIgnoreRpc125);
    client->RegisterAsRemoteProcedureCall((int*)"~", ScrPlayerSpectatePlayer);
    client->RegisterAsRemoteProcedureCall((int*)"\x7f", ScrPlayerSpectateVehicle);
    client->RegisterAsRemoteProcedureCall((int*)"9", ScrMoveVehicleComponent);
    client->RegisterAsRemoteProcedureCall((int*)"J", ScrForceClassSelection);
    client->RegisterAsRemoteProcedureCall((int*)"K", ScrAttachObjectToPlayer);
    client->RegisterAsRemoteProcedureCall((int*)"\x85", ScrSetPlayerWantedLevel);
    client->RegisterAsRemoteProcedureCall((int*)"\x86", ScrShowTextDraw);
    client->RegisterAsRemoteProcedureCall((int*)"\x87", ScrHideTextDrawForPlayer);
    client->RegisterAsRemoteProcedureCall((int*)"i", ScrTextDrawSetString);
    client->RegisterAsRemoteProcedureCall((int*)"l", ScrGangZoneCreate);
    client->RegisterAsRemoteProcedureCall((int*)"x", ScrGangZoneDestroy);
    client->RegisterAsRemoteProcedureCall((int*)"y", ScrGangZoneFlash);
    client->RegisterAsRemoteProcedureCall((int*)"U", ScrGangZoneStopFlash);
    client->RegisterAsRemoteProcedureCall((int*)"V", ScrApplyAnimation);
    client->RegisterAsRemoteProcedureCall((int*)"W", ScrClearAnimations);
    client->RegisterAsRemoteProcedureCall((int*)"X", ScrSetPlayerSpecialAction);
    client->RegisterAsRemoteProcedureCall((int*)"h", ScrEnableStuntBonusForPlayer);
    client->RegisterAsRemoteProcedureCall((int*)"Y", ScrSetPlayerFightingStyle);
    client->RegisterAsRemoteProcedureCall((int*)"Z", ScrSetPlayerVelocity);
    client->RegisterAsRemoteProcedureCall((int*)"[", ScrSetVehicleVelocity);
    client->RegisterAsRemoteProcedureCall((int*)"o", ScrSetPlayerWidescreen);
    client->RegisterAsRemoteProcedureCall((int*)"b", ScrSetVehicleTires);
    client->RegisterAsRemoteProcedureCall((int*)"\x5c", ScrPlayerOpcode052C);
    client->RegisterAsRemoteProcedureCall((int*)"\x96", ScrPlayerOpcode03FD);
    client->RegisterAsRemoteProcedureCall((int*)"p", ScrPlayCrimeReport);
    client->RegisterAsRemoteProcedureCall((int*)"D", ScrSetSpawnInfo);
    client->RegisterAsRemoteProcedureCall((int*)"E", ScrSetPlayerTeam);
    client->RegisterAsRemoteProcedureCall((int*)"\x99", ScrSetPlayerSkin);
    client->RegisterAsRemoteProcedureCall((int*)"\x0b", ScrSetPlayerName);
    client->RegisterAsRemoteProcedureCall((int*)"\x0c", ScrSetPlayerPosition);
    client->RegisterAsRemoteProcedureCall((int*)"\x0d", ScrSetPlayerPositionFindZ);
    client->RegisterAsRemoteProcedureCall((int*)"\x0e", ScrSetPlayerHealth);
    client->RegisterAsRemoteProcedureCall((int*)"F", ScrPutPlayerInVehicle);
    client->RegisterAsRemoteProcedureCall((int*)"G", ScrRemovePlayerFromVehicle);
    client->RegisterAsRemoteProcedureCall((int*)"H", ScrSetPlayerColor);
    client->RegisterAsRemoteProcedureCall((int*)"I", ScrDisplayGametext);
    client->RegisterAsRemoteProcedureCall((int*)"\x9c", ScrSetPlayerInterior);
    client->RegisterAsRemoteProcedureCall((int*)"\x9d", ScrSetPlayerCameraPosition);
    client->RegisterAsRemoteProcedureCall((int*)"\x9e", ScrSetPlayerCameraLookAt);
    client->RegisterAsRemoteProcedureCall((int*)"\x9f", ScrSetVehiclePosition);
    client->RegisterAsRemoteProcedureCall((int*)"\xa0", ScrSetVehicleZAngle);
    client->RegisterAsRemoteProcedureCall((int*)"\xa1", ScrSetVehicleParamsForPlayer);
    client->RegisterAsRemoteProcedureCall((int*)"\xa2", ScrSetCameraBehindPlayer);
    client->RegisterAsRemoteProcedureCall((int*)"\x0f", ScrTogglePlayerControllable);
    client->RegisterAsRemoteProcedureCall((int*)"\x10", ScrPlaySound);
    client->RegisterAsRemoteProcedureCall((int*)"\x11", ScrSetPlayerWorldBounds);
    client->RegisterAsRemoteProcedureCall((int*)"\x12", ScrGivePlayerMoney);
    client->RegisterAsRemoteProcedureCall((int*)"\x13", ScrSetPlayerFacingAngle);
    client->RegisterAsRemoteProcedureCall((int*)"\x14", ScrResetPlayerMoney);
    client->RegisterAsRemoteProcedureCall((int*)"\x15", ScrResetPlayerWeapons);
    client->RegisterAsRemoteProcedureCall((int*)"\x16", ScrGivePlayerWeapon);
    client->RegisterAsRemoteProcedureCall((int*)"@", ScrReadAndDiscardRpc64);
    client->RegisterAsRemoteProcedureCall((int*)"A", ScrLinkVehicleToInterior);
    client->RegisterAsRemoteProcedureCall((int*)"B", ScrSetPlayerArmor);
    client->RegisterAsRemoteProcedureCall((int*)"7", ScrDeathMessage);
    client->RegisterAsRemoteProcedureCall((int*)"!", ScrSetPlayerShopName);
    client->RegisterAsRemoteProcedureCall((int*)"#", ScrSetPlayerDrunkLevel);
    client->RegisterAsRemoteProcedureCall((int*)"C", ScrSetPlayerArmedWeapon);
    client->RegisterAsRemoteProcedureCall((int*)"q", ScrSetPlayerAttachedObject);
    client->RegisterAsRemoteProcedureCall((int*)")", ScrPlayAudioStream);
    client->RegisterAsRemoteProcedureCall((int*)"*", ScrStopAudioStream);
    client->RegisterAsRemoteProcedureCall((int*)"+", ScrRemoveBuildingForPlayer);
    client->RegisterAsRemoteProcedureCall((int*)"Q", ScrAttachCameraToObject);
    client->RegisterAsRemoteProcedureCall((int*)"R", ScrInterpolateCamera);
    client->RegisterAsRemoteProcedureCall((int*)"S", ClickTextDraw);
    client->RegisterAsRemoteProcedureCall((int*)"T", ScrSetObjectMaterial);
    client->RegisterAsRemoteProcedureCall((int*)"\xa9", ScrStopObjectCameraCollision);
    client->RegisterAsRemoteProcedureCall((int*)"\xad", ScrSetActorAnimation);
    client->RegisterAsRemoteProcedureCall((int*)"\xae", ScrClearActorAnimations);
    client->RegisterAsRemoteProcedureCall((int*)"\xaf", ScrSetActorRotation);
    client->RegisterAsRemoteProcedureCall((int*)"\xb0", ScrSetActorPosition);
    client->RegisterAsRemoteProcedureCall((int*)"\xb2", ScrSetActorHealth);
    client->RegisterAsRemoteProcedureCall((int*)"0", ScrSetCustomModelVirtualWorld);
    client->RegisterAsRemoteProcedureCall((int*)"L", ScrInitMenu);
    client->RegisterAsRemoteProcedureCall((int*)"M", ScrShowMenu);
    client->RegisterAsRemoteProcedureCall((int*)"N", ScrHideMenu);
}

// The original returns immediately.
// R5 address to verify
void ScrIgnoreRpc125(RPCParameters* parameters)
{
    (void)parameters;
}

// 0x00017e40
void ScrUnusedRpc17e40(RPCParameters* parameters)
{
    (void)parameters;
}
