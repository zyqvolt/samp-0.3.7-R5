#include "net/netgame.h"

#include "anticheat.h"
#include "archive/ArchiveFS.h"
#include "config.h"
#include "filechecks.h"
#include "game/aimstuff.h"
#include "game/camera.h"
#include "game/custommodels.h"
#include "game/patches.h"
#include "game/playerped.h"
#include "game/quaternion.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "main.h"
#include "net/actorpool.h"
#include "net/gangzonepool.h"
#include "net/labelpool.h"
#include "net/localplayer.h"
#include "net/menupool.h"
#include "net/netrpc.h"
#include "net/objectpool.h"
#include "net/pickuppool.h"
#include "net/playerinfo.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"
#include "net/scriptrpc.h"
#include "net/textdrawpool.h"
#include "net/vehiclepool.h"

#include <BitStream.h>
#include <GetTime.h>
#include <NetworkTypes.h>
#include <RakClientInterface.h>
#include <RakNetworkFactory.h>
#include <SocketLayer.h>

#include <math.h>
#include <sstream>
#include <stdlib.h>
#include <string.h>

#include <static_assert.h>

namespace {
struct NetGameStreamLocaleAnchor {
    static void Anchor() {
        std::ostringstream s;
        s << 0;
    }
};
}

// R5 0x10118990..0x10118a24
DWORD g_netStatsShotCompMode = 0;
static DWORD g_netGamePad1[3] = {0};
DWORD g_cachedActivePlayerCount = 0;
DWORD g_activePlayerCountCountdown = 0;
BYTE g_commandCameraTargetLabels = 0;
static BYTE g_netGamePad3[0x5b] = {0};
DWORD g_netVehicleProcessCounter = 0;
DWORD g_netPickupProcessCounter = 0;
static DWORD g_netGamePad4 = 0;
DWORD g_netPlayersInfoTick = 0;

// 0x000e5bb8
// 0x000e5afc
// 0x000e5b58
// 0x000e5b98
// 0x000E5B8C (0.3.7-r5 samp.dll)
// R5 address to verify
// 0x000e5b30
// 0x000e5b38

// 0x000e5b3c
// R5 address to verify
// 0x00118a10
// R5 address to verify
// 0x000e59bc
// 0x000e59b4
// 0x000e59c9
// 0x000E596C (0.3.7-r5 samp.dll)
// 0x000e5a80
// 0x000e5aa0
// 0x000e599c
// 0x000e59f4
// 0x000e5a18
// 0x000e5a3c
// 0x000e5a60
// 0x000e5ab8
// 0x000e5958
const Scripting::OpcodeInfo g_netRemoveMapIconCommand = {0x164, "i"};
// 0x00118a18
// 0x000e5b28

STATIC_ASSERT(offsetof(Packet, length) == 8);
STATIC_ASSERT(offsetof(Packet, data) == 16);
// Inlined at every caller in R5 (no standalone body): assigns the remote player or 0.
#define GET_SYNC_PLAYER(remote, pool, player)                                                                                                          \
    {                                                                                                                                                  \
        CPlayerPool* syncPool = (pool);                                                                                                                \
        remote = 0;                                                                                                                                    \
        if ((player) <= 1004)                                                                                                                          \
        {                                                                                                                                              \
            CPlayerInfo* info = *(CPlayerInfo**)((BYTE*)syncPool + offsetof(CPlayerPool, players) + (player) * sizeof(CPlayerInfo*));                 \
            if (info)                                                                                                                                  \
                remote = info->remote;                                                                                                                 \
        }                                                                                                                                              \
    }

// Source-only wrapper for the two native BitStream<float> instantiations.
// No fields or virtual interface are added: native ECX remains the base stream.
class NativeSyncBitStream : public RakNet::BitStream
{
public:
    // 0x00009680
    template <typename T>
    bool ReadQuaternion(T& w, T& x, T& y, T& z);
    // 0x0000a3b0
    bool ReadVelocity(float& x, float& y, float& z);
};

// 0x00001170
inline CPlayerPool* CNetGame::GetPlayerPool()
{
    return pools->players;
}

// 0x00002e10
CObjectPool* CNetGame::GetObjectPool()
{
    return pools->objects;
}

// 0x00002e20
CActorPool* CNetGame::GetActorPool()
{
    return pools->actors;
}

// 0x00002e30
DWORD CNetGame::GetState()
{
    return gameState;
}

// 0x00002e40
BOOL CNetGame::LanMode()
{
    return (BOOL)lanMode;
}

// 0x000084a0
CPickupPool::CPickupPool()
{
    STATIC_ASSERT(offsetof(CPickupPool, count) == 0);
    STATIC_ASSERT(offsetof(CPickupPool, handles) == 4);
    STATIC_ASSERT(offsetof(CPickupPool, indices) == 0x4004);
    STATIC_ASSERT(offsetof(CPickupPool, cooldown) == 0x8004);
    STATIC_ASSERT(offsetof(CPickupPool, weapons) == 0xc004);
    STATIC_ASSERT(offsetof(CPickupPool, pickups) == 0xf004);
    // Native deliberately leaves the weapon-owner records untouched.
    memset(pickups, 0, sizeof(pickups));
    count = 0;
    for (int i = 0; i < Capacity; ++i)
    {
        handles[i] = 0;
        cooldown[i] = 0;
        indices[i] = -1;
    }
}

// 0x000084e0
inline CPickupPool* CNetGame::GetPickupPool()
{
    return pools->pickups;
}

// 0x000084f0
inline CMenuPool* CNetGame::GetMenuPool()
{
    return pools->menus;
}

// 0x00008500
void CNetGame::SetGameState(DWORD state)
{
    gameState = state;
}

// 0x0000b930
CNetGame::CNetGame(const char* host, int port, const char* nickname, const char* password)
{
    settings = (CNetGameSettings*)calloc(1, sizeof(CNetGameSettings));
    memset(hostName, 0, 256);
    memset(hostOrIp, 0, 256);
    memcpy(hostName, "SA-MP", 6);
    strncpy(hostOrIp, host, 257);
    serverPort = port;
    rakClient = RakNetworkFactory::GetRakClientInterface();
    InitializePools();
    pools->players->localName = nickname;
    // Native helper RVA 0x0001f1d0 sets the datagram port key to port XOR 0xCCCC.
    SocketLayer::SetDatagramPort((unsigned short)port);
    RegisterRPCs(rakClient);
    RegisterScriptRPCs(rakClient);
    rakClient->SetPassword(password);
    for (size_t icon = 0; icon != sizeof(mapIcons) / sizeof(mapIcons[0]); ++icon)
        mapIcons[icon] = 0;
    g_pGame->EnableClock(false);
    g_pGame->EnableZoneDisplaying(0);
    settings->deathDropMoney = 0;
    settings->spawnsAvailable = 0;
    settings->nameTagLineOfSight = 1;
    settings->holdWorldTime = 1;
    settings->useCJWalk = 0;
    settings->disableEnterExits = 0;
    settings->zoneNames = 0;
    settings->instantKill = 0;
    *(DWORD*)&settings->nameTagDrawDistance = 0x42700000;
    settings->unknown22 = 1;
    settings->worldHour = 12;
    settings->worldMinute = 0;
    settings->weather = 1;
    *(DWORD*)&settings->gravity = 0x3c03126f;
    showNameTagStatus = 1;
    if (g_pConfig && g_pConfig->GetIntValue("nonametagstatus"))
        showNameTagStatus = 0;
    disableVehicleCollisions = 0;
    updateCameraTarget = 0;
    lastConnectAttempt = GetTickCount();
    gameState = StateWaitingToConnect;
    lanMode = 0;
    modelWaitActive = 0;
    if (g_pChat)
        g_pChat->AddDebugMessage("{FFFFFF}SA-MP {B9C9BF}0.3.7-R5 {FFFFFF}Started");
}

// 0x00009880
CNetGame::~CNetGame()
{
    rakClient->Disconnect(0, 0);
    UnRegisterRPCs(rakClient);
    UnRegisterScriptRPCs(rakClient);
    RakNetworkFactory::DestroyRakClientInterface(rakClient);
    CPlayerPool* players = pools->players;
    if (players)
    {
        delete players;
        pools->players = 0;
    }
    CVehiclePool* vehicles = pools->vehicles;
    if (vehicles)
    {
        delete vehicles;
        pools->vehicles = 0;
    }
    CActorPool* actors = pools->actors;
    if (actors)
    {
        delete actors;
        pools->actors = 0;
    }
    CTextDrawPool* textDraws = pools->textDraws;
    if (textDraws)
    {
        delete textDraws;
        pools->textDraws = 0;
    }
    CGangZonePool* gangZones = pools->gangZones;
    if (gangZones)
    {
        delete gangZones;
        pools->gangZones = 0;
    }
    CLabelPool* labels = pools->labels;
    if (labels)
    {
        delete labels;
        pools->labels = 0;
    }
    CPickupPool* pickups = pools->pickups;
    if (pickups)
    {
        delete pickups;
        pools->pickups = 0;
    }
    CObjectPool* objects = pools->objects;
    if (objects)
    {
        delete objects;
        pools->objects = 0;
    }
    CMenuPool* menus = pools->menus;
    if (menus)
    {
        delete menus;
        pools->menus = 0;
    }
    if (pools)
    {
        operator delete(pools);
        pools = 0;
    }
    void* savedSettings = settings;
    if (savedSettings)
    {
        operator delete(savedSettings);
        settings = 0;
    }
}

// 0x0000b5b0
void CNetGame::Process()
{
    ClientGetFrameElapsed();
    DWORD start = ClientIntegrityFrame(1);
    UpdateNetwork();
    CNetGameSettings* settings = this->settings;
    if (settings->holdWorldTime)
        g_pGame->SetWorldTime(settings->worldHour, settings->worldMinute);
    g_pGame->LoadAnimationsAndModels();
    if (gameState == StateConnected)
    {
        if (g_customModels && !((BYTE*)g_customModels)[0x221])
        {
            g_customModels->Process();
            ProcessCustomModelWait();
        }
        else
        {
            if (g_renderDownloadWindow && g_renderDownloadWindow->IsVisible())
                g_renderDownloadWindow->Hide();
            ProcessPools();
        }
    }
    else
        SpawnScreen();
    if (gameState == StateWaitingToConnect)
        Connect();
    if ((int)(ClientIntegrityFrame(0) - start) < 1 && GameIntegrityMismatch(69, 1, 6, 12, 17, 2, 50) != 69)
        exit(0);
    if (g_clientIntegrityFrameMarker == 69 && GameIntegrityMismatch(77, 1, 6, 12, 17, 2, 50) != 69)
        exit(0);
}

// 0x00008540
void CNetGame::InitializePools()
{
    pools = (CNetGamePools*)calloc(1, sizeof(CNetGamePools));
    CObjectPool* objects = new CObjectPool;
    pools->objects = objects;
    CMenuPool* menus = new CMenuPool;
    pools->menus = menus;
    CLabelPool* labels = new CLabelPool;
    pools->labels = labels;
    CTextDrawPool* textDraws = new CTextDrawPool;
    pools->textDraws = textDraws;
    CGangZonePool* gangZones = new CGangZonePool;
    pools->gangZones = gangZones;
    CPlayerPool* players = new CPlayerPool;
    pools->players = players;
    CVehiclePool* vehicles = new CVehiclePool;
    pools->vehicles = vehicles;
    CPickupPool* pickups = new CPickupPool;
    pools->pickups = pickups;
    CActorPool* actors = new CActorPool;
    pools->actors = actors;
}

// 0x00008760
void CNetGame::InitialNotification()
{
    if (g_pChat)
        g_pChat->AddDebugMessage("{FFFFFF}SA-MP {B9C9BF}0.3.7-R5 {FFFFFF}Started");
}

// Descriptive free-function names; no native receiver use was observed.
// R5 address to verify
inline BYTE __stdcall NetGetPacketId(Packet* packet)
{
    if (!packet)
        return 0xff;
    BYTE id = packet->data[0];
    if (id == 40)
        return packet->data[5];
    return id;
}

// R5 address to verify
inline BYTE __stdcall NetIsTimestampedPacket(Packet* packet)
{
    if (!packet)
        return 0;
    if (packet->data[0] == 40)
        return 1;
    return 0;
}

// 0x0000b260
void CNetGame::UpdateNetwork()
{
    Packet* packet = rakClient->Receive();
    while (packet)
    {
        BYTE id = NetGetPacketId(packet);
        switch (id)
        {
            case 207:
                Packet_OnfootSync(packet);
                break;
            case 200:
                Packet_IncarSync(packet);
                break;
            case 211:
                Packet_PassengerSync(packet);
                break;
            case 206:
                Packet_BulletSync(packet);
                break;
            case 203:
                Packet_AimSync(packet);
                break;
            case 210:
                Packet_TrailerSync(packet);
                break;
            case 209:
                Packet_UnoccupiedSync(packet);
                break;
            case 208:
                Packet_MarkersSync(packet);
                break;
            case 12:
                Packet_AuthKey(packet);
                break;
            case 36:
                g_pChat->AddDebugMessage("You are banned from this server.");
                break;
            case 35:
                g_pChat->AddDebugMessage("Failed to initialize encryption.");
                break;
            case 31:
                g_pChat->AddDebugMessage("The server is full. Retrying...");
                gameState = StateWaitingToConnect;
                break;
            case 32:
                Packet_DisconnectionNotification(packet);
                break;
            case 33:
                Packet_ConnectionLost(packet);
                break;
            case 37:
                g_pChat->AddDebugMessage("Wrong server password.");
                rakClient->Disconnect(0, 0);
                break;
            case 38:
                Packet_ModifiedPacket(packet);
                break;
            case 29:
                g_pChat->AddDebugMessage("The server didn't respond. Retrying..");
                gameState = StateWaitingToConnect;
                break;
            case 34:
                Packet_ConnectionSucceeded(packet);
                break;
        }
        rakClient->DeallocatePacket(packet);
        packet = rakClient->Receive();
    }
}

// 0x000088e0
__declspec(naked) __int64 CNetGame::GetCounter()
{
    // clang-format off
    // Do not zero-extend a typed32-bit return: native forwards both registers.
    __asm jmp RakNet::GetTime
    // clang-format on
}

// 0x000088f0
void CNetGame::InitializeGameLogic()
{
    if (settings->manualVehicleControl)
        GameApplyManualVehicleControlPatches();
    *(DWORD*)&settings->worldBounds[0] = 0x469c4000;
    *(DWORD*)&settings->worldBounds[1] = 0xc69c4000;
    *(DWORD*)&settings->worldBounds[2] = 0x469c4000;
    *(DWORD*)&settings->worldBounds[3] = 0xc69c4000;
}

// 0x00008940
void CNetGame::Connect()
{
    DWORD(WINAPI * tick)() = GetTickCount;
    if (tick() - lastConnectAttempt > 3000)
    {
        if (g_pChat)
            g_pChat->AddDebugMessage("Connecting to %s:%d...", hostOrIp, serverPort);
        rakClient->Connect(hostOrIp, (WORD)serverPort, 0, 0, 2);
        lastConnectAttempt = tick();
        gameState = StateConnecting;
    }
}

// 0x000089b0
void CNetGame::SpawnScreen()
{
    if (g_pGame->GetPlayerPed()->IsInVehicle())
        g_pGame->GetPlayerPed()->WarpFromVehicle(1093.4000244140625f, -2036.5f, 82.710601806640625f);
    else
    {
        g_pGame->GetPlayerPed()->Teleport(1133.0504150390625f, -2038.4034423828125f, 69.09999847412109375f);
    }
    g_pGame->m_pCamera->Set(1093.0f, -2036.0f, 90.0f, 0.0f, 0.0f, 0.0f);
    g_pGame->m_pCamera->PointAt(384.0f, -1557.0f, 20.0f, 2);
    g_pGame->SetWorldWeather(1);
    g_pGame->EnableHUD(FALSE);
}

// 0x00008a60
void CNetGame::ProcessCustomModelWait()
{
    if (g_customModels && !modelWaitActive && pools->players->local->m_state.active && *(DWORD*)((BYTE*)g_customModels + 0x217) && g_customModels->MarkResourceRequests() > 0)
    {
        modelWaitActive = 1;
        g_pGame->GetPlayerPed()->SetControllable(FALSE);
        g_pGame->GetPlayerPed()->SetCollisionFlag(FALSE);
        g_pGame->GetPlayerPed()->SetCollisionProcessed(FALSE);
        g_pGame->m_pCamera->Restore();
    }
    g_pGame->EnableHUD(FALSE);
    if (modelWaitActive)
        modelWaitTick = (DWORD)RakNet::GetTime();
}

// 0x00008b20
void CNetGame::ProcessPools()
{
    if (modelWaitActive)
    {
        if ((DWORD)RakNet::GetTime() - modelWaitTick <= 1000)
            return;
        modelWaitActive = 0;
        CLocalPlayer* local = GetPlayerPool()->local;
        if (local->m_state.active)
        {
            g_pGame->GetPlayerPed()->SetControllable(TRUE);
            g_pGame->GetPlayerPed()->SetCollisionFlag(TRUE);
            g_pGame->GetPlayerPed()->SetCollisionProcessed(TRUE);
        }
    }
    if (settings->disableEnterExits)
    {
        CPed* ped = g_pGame->GetPlayerPed();
        if (ped && !ped->GetBackendShoppingName() && strlen(ped->GetLoadedShoppingDataSubsection()))
            ped->LoadShoppingDataSubsection("");
    }
    if (GetPlayerPool())
        GetPlayerPool()->Process();
    if (GetVehiclePool() && (LONG)g_netVehicleProcessCounter > 2)
    {
        __try
        {
            CVehiclePool* vehicles = GetVehiclePool();
            vehicles->Process();
        }
        __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s004"))
        {
            // Native continues to the counter reset after a handled error.
        }
        g_netVehicleProcessCounter = 0;
    }
    else
        ++g_netVehicleProcessCounter;
    if (GetPickupPool() && (LONG)g_netPickupProcessCounter > 5)
    {
        __try
        {
            CPickupPool* pickups = GetPickupPool();
            pickups->Process();
        }
        __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s005"))
        {
            // Native continues to the counter reset after a handled error.
        }
        g_netPickupProcessCounter = 0;
    }
    else
        ++g_netPickupProcessCounter;
    if (GetMenuPool())
    {
        __try
        {
            CMenuPool* menus = GetMenuPool();
            menus->Process();
        }
        __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s006"))
        {
            // Native menu handler returns without additional cleanup.
        }
    }
}

// 0x00008d50
void CNetGame::Packet_RSAPublicKeyMismatch(Packet* packet)
{
    (void)packet;
    g_pChat->AddDebugMessage("Failed to initialize encryption.");
}

// 0x00008d70
void CNetGame::Packet_ConnectionBanned(Packet* packet)
{
    (void)packet;
    g_pChat->AddDebugMessage("You are banned from this server.");
}

// 0x00008d90
void CNetGame::Packet_ConnectionRequestAccepted(Packet* packet)
{
    (void)packet;
    g_pChat->AddDebugMessage("Server has accepted the connection.");
}

// 0x00008db0
void CNetGame::Packet_NoFreeIncomingConnections(Packet* packet)
{
    (void)packet;
    g_pChat->AddDebugMessage("The server is full. Retrying...");
    gameState = StateWaitingToConnect;
}

// 0x00008de0
void CNetGame::Packet_DisconnectionNotification(Packet* packet)
{
    (void)packet;
    g_pChat->AddDebugMessage("Server closed the connection.");
    if (g_renderAudioStream)
        g_renderAudioStream->Stop(true);
    rakClient->Disconnect(2000, 0);
}

// 0x00008e20
void CNetGame::Packet_InvalidPassword(Packet* packet)
{
    (void)packet;
    g_pChat->AddDebugMessage("Wrong server password.");
    rakClient->Disconnect(0, 0);
}

// 0x00008e60
void CNetGame::Packet_ConnectionAttemptFailed(Packet* packet)
{
    (void)packet;
    g_pChat->AddDebugMessage("The server didn't respond. Retrying..");
    gameState = StateWaitingToConnect;
}

// 0x00008e90
void CNetGame::ToggleNameTagStatus()
{
    if (!showNameTagStatus)
    {
        g_pChat->AddInfoMessage("NameTag Player Status: ON");
        if (g_pConfig)
            g_pConfig->WriteIntValue("nonametagstatus", 0, FALSE);
        showNameTagStatus = 1;
    }
    else
    {
        g_pChat->AddInfoMessage("NameTag Player Status: OFF");
        if (g_pConfig)
            g_pConfig->WriteIntValue("nonametagstatus", 1, FALSE);
        showNameTagStatus = 0;
    }
}

// 0x00008f10
void CNetGame::UpdatePlayersInfo()
{
    if (GetTickCount() - g_netPlayersInfoTick > 3000)
    {
        g_netPlayersInfoTick = GetTickCount();
        RakNet::BitStream stream;
        RakClientInterface* client = rakClient;
        if (client)
            client->RPC((int*)"\x9b", &stream, HIGH_PRIORITY, RELIABLE, 0, false);
    }
}

// 0x00008fb0
void CNetGame::RemoveMapIcon(BYTE index)
{
    if (index < 100)
    {
        DWORD* icon = &mapIcons[index];
        Scripting::ProcessCommand(&g_netRemoveMapIconCommand, *icon);
        *icon = 0;
    }
}

// 0x00008fe0
void CNetGame::ResetPlayerPool()
{
    CPlayerPool* old = pools->players;
    if (old)
        delete old;
    CPlayerPool* created = new CPlayerPool;
    pools->players = created;
}

// 0x00009080
void CNetGame::ResetVehiclePool()
{
    CVehiclePool* old = pools->vehicles;
    if (old)
        delete old;
    CVehiclePool* created = new CVehiclePool;
    pools->vehicles = created;
}

// 0x00009110
void CNetGame::ResetTextDrawPool()
{
    CTextDrawPool* old = pools->textDraws;
    if (old)
        delete old;
    CTextDrawPool* created = new CTextDrawPool;
    pools->textDraws = created;
}

// 0x000091b0
void CNetGame::ResetObjectPool()
{
    CObjectPool* old = pools->objects;
    if (old)
        delete old;
    CObjectPool* created = new CObjectPool;
    pools->objects = created;
}

// 0x00009250
void CNetGame::ResetGangZonePool()
{
    CGangZonePool* old = pools->gangZones;
    if (old)
        delete old;
    CGangZonePool* created = new CGangZonePool;
    pools->gangZones = created;
}

// 0x000092f0
void CNetGame::ResetPickupPool()
{
    CPickupPool* old = pools->pickups;
    if (old)
        delete old;
    CPickupPool* created = new CPickupPool;
    pools->pickups = created;
}

// 0x00009350
void CNetGame::ResetMenuPool()
{
    CMenuPool* old = pools->menus;
    if (old)
        delete old;
    CMenuPool* created = new CMenuPool;
    pools->menus = created;
}

// 0x000093f0
void CNetGame::ResetLabelPool()
{
    CLabelPool* old = pools->labels;
    if (old)
        delete old;
    CLabelPool* created = new CLabelPool;
    pools->labels = created;
}

// 0x00009490
void CNetGame::ResetActorPool()
{
    CActorPool* old = pools->actors;
    if (old)
        delete old;
    CActorPool* created = new CActorPool;
    pools->actors = created;
}

// 0x00009680
#pragma auto_inline(off)
template <typename T>
bool NativeSyncBitStream::ReadQuaternion(T& w, T& x, T& y, T& z)
{
    bool wNegative, xNegative, yNegative, zNegative;
    unsigned short cx, cy, cz;
    Read(wNegative);
    Read(xNegative);
    Read(yNegative);
    Read(zNegative);
    Read(cx);
    Read(cy);
    if (!Read(cz))
        return false;
    x = (T)(cx * (1.0 / 65535.0));
    y = (T)(cy * (1.0 / 65535.0));
    z = (T)(cz * (1.0 / 65535.0));
    if (xNegative)
        x = -x;
    if (yNegative)
        y = -y;
    if (zNegative)
        z = -z;
    float difference = 1.0f - x * x - y * y - z * z;
    if (difference < 0.0f)
        difference = 0.0f;
    float root = (float)sqrt(difference);
    w = root;
    if (wNegative)
        w = -root;
    return true;
}
#pragma auto_inline(on)
template bool NativeSyncBitStream::ReadQuaternion<float>(float&, float&, float&, float&);

// 0x0000a3b0
bool NativeSyncBitStream::ReadVelocity(float& x, float& y, float& z)
{
    float magnitude;
    if (!Read(magnitude))
        return false;
    if (magnitude > 0.00001f)
    {
        float normalizedX, normalizedY, normalizedZ;
        ReadCompressed(normalizedX);
        ReadCompressed(normalizedY);
        if (!ReadCompressed(normalizedZ))
            return false;
        x = normalizedX;
        y = normalizedY;
        z = normalizedZ;
        x *= magnitude;
        y *= magnitude;
        z *= magnitude;
    }
    else
    {
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
    }
    return true;
}

// 0x00009a40
void CNetGame::Packet_UnoccupiedSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    BYTE packetId = 0;
    if (gameState != StateConnected)
        return;
    WORD player;
    UnoccupiedSyncData data;
    memset(&data, 0, sizeof(data));
    stream.ReadBits(&packetId, 8, true);
    stream.ReadBits((BYTE*)&player, 16, true);
    stream.Read((char*)&data, 67);
    CRemotePlayer* remote;
    GET_SYNC_PLAYER(remote, *(CPlayerPool* volatile*)&pools->players, player)
    if (remote)
        remote->UpdateUnoccupied(&data);
}

// 0x00009b40
void CNetGame::Packet_BulletSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    if (gameState != StateConnected)
        return;
    BYTE packetId = 0;
    BulletSyncData data;
    DWORD player = 0;
    stream.ReadBits(&packetId, 8, true);
    stream.ReadBits((BYTE*)&player, 16, true);
    stream.Read((char*)&data, 40);
    CPlayerPool* players = pools->players;
    if ((WORD)player < 1004)
    {
        unsigned offset = (WORD)player * sizeof(DWORD);
        if (*(DWORD*)((BYTE*)players + offsetof(CPlayerPool, connected) + offset))
        {
            CPlayerInfo* info = *(CPlayerInfo**)((BYTE*)players + offsetof(CPlayerPool, players) + offset);
            if (info && info->remote)
                info->remote->UpdateBullet(&data);
        }
    }
}

// 0x00009c40
void CNetGame::Packet_AimSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    BYTE packetId = 0;
    if (gameState != StateConnected)
        return;
    WORD player;
    LocalAimSyncData data;
    stream.ReadBits(&packetId, 8, true);
    stream.ReadBits((BYTE*)&player, 16, true);
    stream.Read((char*)&data, 31);
    CRemotePlayer* remote;
    GET_SYNC_PLAYER(remote, *(CPlayerPool* volatile*)&pools->players, player)
    if (remote)
        remote->UpdateAim(&data);
}

// 0x00009d30
void CNetGame::Packet_PassengerSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    BYTE packetId = 0;
    if (gameState != StateConnected)
        return;
    WORD player;
    LocalPassengerSyncData data;
    stream.ReadBits(&packetId, 8, true);
    stream.ReadBits((BYTE*)&player, 16, true);
    stream.Read((char*)&data, 24);
    CRemotePlayer* remote;
    GET_SYNC_PLAYER(remote, *(CPlayerPool* volatile*)&pools->players, player)
    if (remote)
        remote->UpdatePassenger(&data);
}

// 0x00009e20
void CNetGame::Packet_TrailerSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    if (gameState != StateConnected)
        return;
    BYTE packetId = 0;
    LocalTrailerSyncData data;
    WORD player;
    stream.ReadBits(&packetId, 8, true);
    stream.ReadBits((BYTE*)&player, 16, true);
    stream.Read((char*)&data, 54);
    CRemotePlayer* remote;
    GET_SYNC_PLAYER(remote, *(CPlayerPool* volatile*)&pools->players, player)
    if (remote)
        remote->UpdateTrailer(&data);
}

// 0x00009f10
void CNetGame::Packet_MarkersSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    if (gameState != StateConnected)
        return;
    BYTE packetId = 0;
    long count = 0;
    long index = 0;
    CPlayerPool* players = pools->players;
    stream.ReadBits(&packetId, 8, true);
    stream.Read(count);
    WORD player;
    short x, y, z;
    if (count)
    {
        BYTE active = packetId;
        do
        {
            stream.ReadBits((BYTE*)&player, 16, true);
            stream.Read(*(bool*)&active);
            if (active)
            {
                stream.ReadBits((BYTE*)&x, 16, true);
                stream.ReadBits((BYTE*)&y, 16, true);
                stream.ReadBits((BYTE*)&z, 16, true);
            }
            if (player < 1004 && players->connected[player])
            {
                CPlayerInfo* info = players->players[player];
                CRemotePlayer* remote = info ? info->remote : 0;
                if (!active)
                    remote->SetMarkerState(FALSE);
                else
                    remote->SetMarkerPosition(x, y, z);
            }
        }
        while (++index != count);
    }
}

// 0x0000a100
void CNetGame::Packet_AuthKey(Packet* packet)
{
    RakNet::BitStream input((char*)packet->data, (int)packet->length, false);
    BYTE packetId = 0;
    int state = (int)gameState;
    if (state < 1 || state > 6)
        return;
    BYTE length = 0;
    char response[260], challenge[260];
    input.ReadBits(&packetId, 8, true);
    input.ReadBits(&length, 8, true);
    input.Read(challenge, length);
    challenge[length] = 0;
    NetGenerateAuthKey(response, challenge);
    BYTE responseLength = (BYTE)strlen(response);
    RakNet::BitStream output;
    output.Write((BYTE)12);
    output.Write(responseLength);
    output.Write(response, responseLength);
    rakClient->Send(&output, (PacketPriority)0, (PacketReliability)8, 0);
}

// 0x0000a300
void CNetGame::CreateMapIcon(BYTE index, float x, float y, float z, BYTE icon, DWORD color, int type)
{
    if (index < 100)
    {
        DWORD* slot = &mapIcons[index];
        if (*slot)
        {
            Scripting::ProcessCommand(&g_netRemoveMapIconCommand, *slot);
            *slot = 0;
        }
        *slot = g_pGame->CreateMarker(icon, x, y, z, color, type);
    }
}

// 0x0000a4f0
void CNetGame::ResetPools()
{
    ResetVehiclePool();
    ResetActorPool();
    ResetTextDrawPool();
    ResetGangZonePool();
    ResetLabelPool();
    ResetMapIcons();
    ResetPickupPool();
    ResetObjectPool();
    ResetMenuPool();
}

// 0x0000a540
void CNetGame::ShutdownForRestart()
{
    WORD id = 0;
    do
    {
        CPlayerPool* players = *(CPlayerPool* volatile*)&pools->players;
        CRemotePlayer* remote;
    GET_SYNC_PLAYER(remote, players, id)
        if (remote)
        {
            remote->m_state.team = 0xff;
            remote->ResetData();
        }
    } while (++id < 1004);
    pools->players->local->ResetData();
    pools->players->local->ToggleSpectating(FALSE);
    AimStuff::ResetLocalSkills();
    gameState = StateRestarting;
    pools->players->Deactivate();
    pools->players->Process();
    ResetVehiclePool();
    ResetActorPool();
    ResetTextDrawPool();
    ResetGangZonePool();
    ResetLabelPool();
    ResetMapIcons();
    ResetPickupPool();
    ResetObjectPool();
    ResetMenuPool();
    settings->disableEnterExits = 0;
    *(DWORD*)&settings->nameTagDrawDistance = 0x42700000;
    settings->worldHour = 12;
    settings->worldMinute = 0;
    settings->weather = 1;
    settings->holdWorldTime = 1;
    settings->nameTagLineOfSight = 1;
    settings->useCJWalk = 0;
    *(DWORD*)&settings->gravity = 0x3c03126f;
    settings->deathDropMoney = 0;
    *(DWORD*)((BYTE*)g_pGame + 0x4d) = 0;
    *(DWORD*)((BYTE*)g_pGame + 0x29) = 0;
    g_pGame->GetPlayerPed()->LinkToInterior(0, TRUE);
    g_pGame->ResetMoney();
    g_pGame->GetPlayerPed()->Kill();
    g_pGame->GetPlayerPed()->SetArmour(0.0f);
    g_pGame->EnableZoneDisplaying(0);
    settings->zoneNames = 0;
    PlayerColors::Initialize();
    g_pGame->SetWorldGravity(settings->gravity);
    g_pGame->SetWantedLevel(0);
    g_pGame->EnableClock(false);
    g_pChat->AddInfoMessage("The server is restarting..");
}

// 0x0000a740
void CNetGame::Packet_OnfootSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    struct
    {
        bool animation;
        BYTE weapon;
        BYTE packetId;
        BYTE health;
    } state;
    state.packetId = 0;
    bool surfing = false;
    state.animation = false;
    if (gameState != StateConnected)
        return;
    LocalOnfootSyncData data;
    memset(&data, 0, sizeof(data));
    DWORD timestamp = 0;
    if (NetIsTimestampedPacket(packet))
    {
        stream.ReadBits(&state.packetId, 8, true);
        stream.ReadBits((BYTE*)&timestamp, 32, true);
    }
    stream.ReadBits(&state.packetId, 8, true);
    WORD player;
    stream.ReadBits((BYTE*)&player, 16, true);
    bool present;
    stream.Read(present);
    if (present)
        stream.ReadBits((BYTE*)&data.leftRight, 16, true);
    stream.Read(present);
    if (present)
        stream.ReadBits((BYTE*)&data.upDown, 16, true);
    stream.ReadBits((BYTE*)&data.keys, 16, true);
    stream.Read((char*)&data.position, 12);
    ((NativeSyncBitStream&)stream).ReadQuaternion(data.rotation.w, data.rotation.x, data.rotation.y, data.rotation.z);
    stream.ReadBits(&state.health, 8, true);
    BYTE armour = state.health & 15, pedHealth = state.health >> 4;
    if (armour == 15)
        data.armour = 100;
    else if (armour == 0)
        data.armour = 0;
    else
        data.armour = armour * 7;
    if (pedHealth == 15)
        data.health = 100;
    else if (pedHealth == 0)
        data.health = 0;
    else
        data.health = pedHealth * 7;
    state.weapon = 0;
    stream.ReadBits(&state.weapon, 8, true);
    data.weapon = state.weapon;
    stream.ReadBits((BYTE*)&data.specialAction, 8, true);
    ((NativeSyncBitStream&)stream).ReadVelocity(data.speed.x, data.speed.y, data.speed.z);
    stream.Read(surfing);
    if (surfing)
    {
        stream.ReadBits((BYTE*)&data.surfingVehicle, 16, true);
        stream.Read((char*)&data.surfingOffset, 12);
    }
    else
        data.surfingVehicle = 0xffff;
    stream.Read(state.animation);
    if (state.animation)
        stream.ReadBits((BYTE*)&data.animation, 32, true);
    else
        data.animation = 0;
    CPlayerPool* players = *(CPlayerPool* volatile*)&pools->players;
    if (player <= 1004)
    {
        CPlayerInfo* info = *(CPlayerInfo**)((BYTE*)players + offsetof(CPlayerPool, players) + player * sizeof(CPlayerInfo*));
        if (info && info->remote)
            info->remote->UpdateOnfoot(&data, timestamp);
    }
}

// 0x0000aa10
void CNetGame::Packet_IncarSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    struct
    {
        bool present;
        BYTE weapon;
        BYTE packetId;
        BYTE health;
        WORD vehicleHealth;
        WORD pad;
        WORD player;
    } state;
    state.packetId = 0;
    if (gameState != StateConnected)
        return;
    LocalIncarSyncData data;
    memset(&data, 0, sizeof(data));
    DWORD timestamp = 0;
    if (NetIsTimestampedPacket(packet))
    {
        stream.ReadBits(&state.packetId, 8, true);
        stream.ReadBits((BYTE*)&timestamp, 32, true);
    }
    stream.ReadBits(&state.packetId, 8, true);
    stream.ReadBits((BYTE*)&state.player, 16, true);
    stream.ReadBits((BYTE*)&data.vehicle, 16, true);
    stream.ReadBits((BYTE*)&data.leftRight, 16, true);
    stream.ReadBits((BYTE*)&data.upDown, 16, true);
    stream.ReadBits((BYTE*)&data.keys, 16, true);
    ((NativeSyncBitStream&)stream).ReadQuaternion(data.rotation.w, data.rotation.x, data.rotation.y, data.rotation.z);
    stream.Read((char*)&data.position, 12);
    ((NativeSyncBitStream&)stream).ReadVelocity(data.speed.x, data.speed.y, data.speed.z);
    stream.ReadBits((BYTE*)&state.vehicleHealth, 16, true);
    data.health = (float)state.vehicleHealth;
    stream.ReadBits(&state.health, 8, true);
    BYTE armour = state.health & 15, pedHealth = state.health >> 4;
    if (armour == 15)
        data.armour = 100;
    else if (armour == 0)
        data.armour = 0;
    else
        data.armour = armour * 7;
    if (pedHealth == 15)
        data.pedHealth = 100;
    else if (pedHealth == 0)
        data.pedHealth = 0;
    else
        data.pedHealth = pedHealth * 7;
    state.weapon = 0;
    stream.ReadBits(&state.weapon, 8, true);
    data.weapon = state.weapon;
    stream.Read(state.present);
    if (state.present)
        data.siren = 1;
    stream.Read(state.present);
    if (state.present)
        data.landingGear = 1;
    stream.Read(state.present);
    if (state.present)
        stream.ReadBits((BYTE*)&data.modelData, 32, true);
    stream.Read(state.present);
    if (state.present)
        stream.ReadBits((BYTE*)&data.trailer, 16, true);
    CPlayerPool* pool = pools->players;
    if (state.player <= 1004)
    {
        CPlayerInfo* info = *(CPlayerInfo**)((BYTE*)pool + offsetof(CPlayerPool, players) + state.player * sizeof(CPlayerInfo*));
        if (info && info->remote)
            info->remote->UpdateIncar(&data, timestamp);
    }
}


// 0x0000acf0
void CNetGame::Packet_ConnectionLost(Packet* packet)
{
    (void)packet;
    RakClientInterface* client = rakClient;
    if (client)
        client->Disconnect(0, 0);
    g_pChat->AddDebugMessage("Lost connection to the server. Reconnecting..");
    ShutdownForRestart();
    if (pools->players)
        for (DWORD i = 0; i != 1004; ++i)
        {
            if ((WORD)i < 1004)
            {
                CPlayerPool* players = pools->players;
                if (players->connected[(WORD)i])
                    players->Delete((WORD)i, 0);
            }
        }
    if (g_renderAudioStream)
        g_renderAudioStream->Stop(true);
    gameState = StateWaitingToConnect;
}

// 0x0000a2c0
void CNetGame::ResetMapIcons()
{
    BYTE index = 0;
    do
    {
        DWORD* icon = &mapIcons[index];
        if (*icon && index < 100)
        {
            Scripting::ProcessCommand(&g_netRemoveMapIconCommand, *icon);
            *icon = 0;
        }
    } while (++index < 100);
}

// 0x0000ad80
void CNetGame::Packet_ConnectionSucceeded(Packet* packet)
{
    char serial[101];
    RakNet::BitStream input((char*)packet->data, (int)packet->length, true);
    memset(serial, 0, sizeof(serial));
    BYTE packetId = 0;
    DWORD address = 0, port = 0, player = 0, challenge = 0;
    input.ReadBits(&packetId, 8, true);
    input.ReadBits((BYTE*)&address, 32, true);
    input.ReadBits((BYTE*)&port, 16, true);
    input.ReadBits((BYTE*)&player, 16, true);
    input.ReadBits((BYTE*)&challenge, 32, true);
    challenge ^= 4057; // 0xfd9
    if (g_pChat)
        g_pChat->AddDebugMessage("Connected. Joining the game...");
    gameState = StateAwaitingInit;
    const CPlayerPool* players = pools->players;
    const BYTE* nameState = (const BYTE*)players;
    const char* name = *(const DWORD*)(nameState + 0x1e) >= 16 ? *(const char* const*)(nameState + 0xa) : (const char*)(nameState + 0xa);
    size_t length = strlen(name);
    RakNet::BitStream output;
    DWORD version = 4057; // 0xfd9
    BYTE byte = 1;
    output.Write(version);
    output.Write(byte);
    byte = (BYTE)length;
    output.Write(byte);
    nameState = (const BYTE*)pools->players;
    name = *(const DWORD*)(nameState + 0x1e) >= 16 ? *(const char* const*)(nameState + 0xa) : (const char*)(nameState + 0xa);
    output.Write(name, byte);
    output.Write(challenge);
    // GTA SA virtual address: 0x00c9236c, original serial seed string.
    NetGenerateGpci(serial, (const char*)0xc9236c, 1001);
    byte = (BYTE)strlen(serial);
    output.Write(byte);
    output.Write(serial, byte);
    byte = 8;
    output.Write(byte);
    output.Write("0.3.7-R5", 8);
    output.Write(challenge);
    rakClient->RPC((int*)"\x19", &output, (PacketPriority)1, (PacketReliability)8, 0, false);
}

// R5 address to verify
CLabelPool* CNetGame::GetLabelPool()
{
    return pools->labels;
}

// R5 address to verify
void CNetGame::SetLanMode(DWORD value)
{
    lanMode = value;
}

// R5 address to verify
RakClientInterface* CNetGame::GetRakClient()
{
    return rakClient;
}

// R5 address to verify
CTextDrawPool* CNetGame::GetTextDrawPool()
{
    return pools->textDraws;
}

// R5 address to verify
CGangZonePool* CNetGame::GetGangZonePool()
{
    return pools->gangZones;
}

// 0x00008e50
void CNetGame::Packet_ModifiedPacket(Packet* packet)
{
    (void)packet;
}

// R5 address to verify
DWORD CNetGame::GetUseCJWalk()
{
    return settings->useCJWalk;
}
