#include "audiostream.h"
#include <NetworkTypes.h>

#include "config.h"
#include "game/entity.h"
#include "game/game.h"
#include "game/playerped.h"
#include "game/quaternion.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "main.h"
#include "render/fontrender.h"

#include <bass.h>

#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
// 0x0012e7b4
// 0x001027c8
char g_audioStreamAgent[10] = "SA-MP/0.3";
// 0x0012e7b8
// 0x0012e5a8
// 0x0012e398
// 0x000e9bb8
// 0x001027d2
// 0x001027d2
BYTE g_audioStreamStopRequested = 1;
// 0x000e9bd0
// 0x000e9bc8
// 0x000e9bc0
// 0x000e6548
// R5 address to verify

// R5 address to verify
// R5 address to verify
// 0x001027d4
float g_audioStreamRadius = 50.0f;

// R5 0x1012e398..0x1012e968
char g_audioStreamStation[257] = {0};
char g_audioStreamUrl[257] = {0};
char g_audioStreamTitle[257] = {0};
char g_audioStreamStationUrl[257] = {0};
DWORD g_audioStreamHandle = 0;
BYTE g_audioStreamRadioActive = 0;
CVector g_audioStreamPosition = {0};
BYTE g_audioStreamSpatial = 0;
static DWORD g_audioStreamUnusedPad[2] = {0};
// 0x000e9bb4
// R5 address to verify
// 0x000e9bf0
// 0x000e9be4
// 0x000e9c10
// 0x000e9bfc
// 0x000e9c60 (inlined in CAudioStream::Update3D)
// 0x000e9c3c
// 0x000e9c1c

// R5 address to verify

// 0x00066480
BOOL CAudioStream::Reset()
{
    g_audioStreamHandle = 0;
    BASS_Free();
    if (BASS_Init(-1, 44100, 0, 0, 0))
    {
        BASS_SetConfigPtr(16, g_audioStreamAgent);
        DWORD volume = (DWORD)(__int64)(g_pGame->m_pAudio->GetRadioVolume() * 7000.0f);
        BASS_SetConfig(5, volume);
        BASS_SetConfig(21, 1);
        BASS_SetConfig(11, 10000);
        if (!g_pConfig->DoesExist("audioproxyoff"))
            g_pConfig->WriteIntValue("audioproxyoff", 0, FALSE);
        if (g_pConfig->GetIntValue("audioproxyoff"))
            BASS_SetConfigPtr(17, 0);
        BASS_SetEAXParameters(-1, 0.0f, -1.0f, -1.0f);
        initialized = 1;
        return TRUE;
    }
    return FALSE;
}

// 0x00066a80
void CAudioStream::ControlGameRadio()
{
    if (initialized && g_audioStreamRadioActive)
    {
        g_pGame->m_pAudio->StartRadio(-1);
        g_pGame->m_pAudio->StopRadio();
    }
}

// 0x00066ab0
void CAudioStream::DrawInfo()
{
    if (!initialized || !g_audioStreamRadioActive)
        return;
    char text[257];
    memset(text, 0, sizeof(text));
    if (!strlen(g_audioStreamTitle) || !strlen(g_audioStreamStation))
        return;
    _snprintf(text, 256, "%s - %s", g_audioStreamTitle, g_audioStreamStation);
    // GTA SA virtual addresses: screen height0x00c17048, width0x00c17044.
    DWORD height = *(DWORD*)0xc17048, width = (DWORD)(*(int*)0x00c17044);
    RECT rect;
    rect.left = 15;
    rect.top = (LONG)(height - 20);
    rect.bottom = (LONG)((DWORD)rect.top + 30);
    rect.right = (LONG)width;
    g_deviceFonts->DrawLittleText(0, text, rect, 0x100, 0x99ffffff, FALSE);
}

// 0x00066b90
__declspec(noinline) void __cdecl AudioStreamSwapYZNegateX(const CVector* input, CVector* output)
{
    output->x = -input->x;
    output->y = input->z;
    output->z = input->y;
}

// 0x00066bb0
__declspec(noinline) void __cdecl AudioStreamSwapNegateYZ(const CVector* input, CVector* output)
{
    output->x = input->x;
    output->y = -input->z;
    output->z = -input->y;
}

#pragma auto_inline(off)
// 0x00066560
BOOL CAudioStream::Stop(bool wait)
{
    if (!initialized)
        return FALSE;
    if (!g_audioStreamRadioActive)
        return FALSE;
    g_audioStreamStopRequested = 1;
    while (wait && g_audioStreamRadioActive)
    {
        Sleep(2);
    }
    BASS_StreamFree(g_audioStreamHandle);
    g_audioStreamHandle = 0;
    return TRUE;
}
#pragma auto_inline(on)

// 0x000665c0
void CAudioStream::ReadMetadata()
{
    memset(g_audioStreamTitle, 0, 257);
    const char* tags = BASS_ChannelGetTags(g_audioStreamHandle, 5);
    if (tags)
    {
        const char* title = strstr(tags, "StreamTitle='");
        if (title)
        {
            char* copy = strdup(title + 13);
            // Original assumes allocation and a trailing quote/semicolon are present.
            char* separator = strchr(copy, ';');
            separator[-1] = 0;
            _snprintf(g_audioStreamTitle, 256, "%s", copy);
            free(copy);
        }
        return;
    }
    const char* comments = BASS_ChannelGetTags(g_audioStreamHandle, 2);
    if (!comments)
        return;
    char first = *comments;
    const char* tag = comments;
    const char *artist = 0, *title = 0;
    if (first)
    {
        do
        {
            if (!strnicmp(tag, "artist=", 7))
                artist = tag + 7;
            if (!strnicmp(tag, "title=", 6))
                title = tag + 6;
            tag += strlen(tag) + 1;
        }
        while (*tag);
    }
    if (artist)
        _snprintf(g_audioStreamTitle, 256, "%s - %s", artist, title);
    else if (title)
        _snprintf(g_audioStreamTitle, 256, "%s", title);
}

// 0x000666f0
void CALLBACK CAudioStream::MetadataSync(DWORD, DWORD, DWORD, void*)
{
    ReadMetadata();
}

// 0x00066700
void __cdecl CAudioStream::Worker(void*)
{
    g_audioStreamRadioActive = 1;
    if (g_audioStreamHandle)
    {
        BASS_ChannelStop(g_audioStreamHandle);
        g_audioStreamHandle = 0;
    }
    g_audioStreamHandle = BASS_StreamCreateURL(g_audioStreamUrl, 0, 0x940000, 0, 0);
    BASS_ChannelPlay(g_audioStreamHandle, FALSE);
    memset(g_audioStreamStation, 0, 257);
    memset(g_audioStreamStationUrl, 0, 257);
    const char* tags = BASS_ChannelGetTags(g_audioStreamHandle, 4);
    if (!tags)
        tags = BASS_ChannelGetTags(g_audioStreamHandle, 3);
    if (tags)
        while (*tags)
        {
            if (!_strnicmp(tags, "icy-name:", 9))
                _snprintf(g_audioStreamStation, 256, "%s", tags + 9);
            if (!_strnicmp(tags, "icy-url:", 8))
                _snprintf(g_audioStreamStationUrl, 256, "%s", tags + 8);
            tags += strlen(tags) + 1;
        }
    ReadMetadata();
    BASS_ChannelSetSync(g_audioStreamHandle, 4, 0, MetadataSync, 0);
    BASS_ChannelSetSync(g_audioStreamHandle, 12, 0, MetadataSync, 0);
    while (!*(volatile BYTE*)&g_audioStreamStopRequested)
    {
        BASS_StreamGetFilePosition(g_audioStreamHandle, 4);
        if (!g_pGame->IsMenuVisible())
        {
            HWND window = (*(HWND*)0x00c97c1c);
            if (GetForegroundWindow() == window)
            {
                if (g_audioStreamSpatial)
                {
                    int baseVolume = (int)(g_pGame->m_pAudio->GetRadioVolume() * 8000.0f);
                    int volume = 0;
                    CPed* ped = g_pGame->GetPlayerPed();
                    if (ped)
                    {
                        const float distance = ped->GetDistanceToPoint(g_audioStreamPosition.x, g_audioStreamPosition.y, g_audioStreamPosition.z);
                        if (distance < g_audioStreamRadius)
                            volume = (int)(baseVolume * (g_quaternionMatrixOne - distance / g_audioStreamRadius));
                    }
                    BASS_SetConfig(5, (DWORD)volume);
                }
                else
                {
                    BASS_SetConfig(5, (DWORD)(int)(g_pGame->m_pAudio->GetRadioVolume() * 7000.0f));
                }
            }
            else
                BASS_SetConfig(5, 0);
        }
        else
            BASS_SetConfig(5, 0);
        Sleep(20);
    }
    BASS_ChannelStop(g_audioStreamHandle);
    g_audioStreamHandle = 0;
    g_audioStreamRadioActive = 0;
}

// 0x00066960
BOOL CAudioStream::Play(const char* url, float x, float y, float z, float radius, bool spatial)
{
    if (!initialized)
        return FALSE;
    Stop(true);
    if (g_audioStreamHandle)
    {
        BASS_ChannelStop(g_audioStreamHandle);
        g_audioStreamHandle = 0;
    }
    if (g_pGame->m_pAudio->GetRadioVolume() <= g_objectScaleLowerBound)
        return FALSE;
    memset(g_audioStreamUrl, 0, 257);
    strncpy(g_audioStreamUrl, url, 256);
    memset(g_audioStreamTitle, 0, 257);
    memset(g_audioStreamStation, 0, 257);
    memset(g_audioStreamStationUrl, 0, 257);
    memcpy(&g_audioStreamPosition.x, &x, 4);
    memcpy(&g_audioStreamPosition.y, &y, 4);
    memcpy(&g_audioStreamPosition.z, &z, 4);
    memcpy(&g_audioStreamRadius, &radius, 4);
    g_audioStreamSpatial = spatial;
    if (!g_pConfig->GetIntValue("audiomsgoff"))
        g_pChat->AddInfoMessage("Audio stream: %s", g_audioStreamUrl);
    g_audioStreamStopRequested = 0;
    _beginthread(Worker, 0, 0);
    return TRUE;
}

// 0x00066bd0
void CAudioStream::Update3D()
{
    CPed* ped = g_pGame->GetPlayerPed();
    if (!ped)
        return;
    struct AimPair
    {
        CVector front;
        CVector source;
    };
    CVector front;
    CVector transformed;
    {
        AimPair aim = *(const AimPair*)ped->GetCameraAim();
        AudioStreamSwapNegateYZ(&aim.front, &transformed);
        front = transformed;
        AudioStreamSwapYZNegateX(&aim.source, &transformed);
    }
    CVector velocity;
    CVector offset;
    {
        CVector listener = transformed;
        AudioStreamSwapYZNegateX(&g_audioStreamPosition, &transformed);
        memset(&velocity, 0, sizeof(velocity));
        if (ped->IsInVehicle())
        {
            BYTE* backend = (BYTE*)ped->GetVehicle();
            if (!backend)
                return;
            CVector* speed = (CVector*)(backend + 0x44);
            velocity.x = speed->x;
            velocity.y = speed->y;
            velocity.z = speed->z;
        }
        else
        {
            BYTE* entity = (BYTE*)ped->m_pGamePed;
            velocity.x = *(float*)(entity + 0x44);
            velocity.y = *(float*)(entity + 0x48);
            velocity.z = *(float*)(entity + 0x4c);
        }
        BASS_Set3DFactors(1.0f, 1.0f, 2.0f);
        BASS_Set3DPosition(0, (const BASS_3DVECTOR*)&velocity, (const BASS_3DVECTOR*)&front, 0);
        if (g_audioStreamHandle && g_audioStreamSpatial)
        {
            CChat* chat = g_pChat;
            offset.x = listener.x - transformed.x;
            offset.y = listener.y - transformed.y;
            offset.z = listener.z - transformed.z;
            chat->AddDebugMessage("BASS_ChannelSet3DAttributes offset: %f %f %f", offset.x, offset.y, offset.z);
            if (!BASS_ChannelSet3DAttributes(g_audioStreamHandle, 1, 10.0f, 100.0f, 360, 360, 1.0f))
                g_pChat->AddDebugMessage("BASS_ChannelSet3DAttributes Error");
            if (!BASS_ChannelSet3DPosition(g_audioStreamHandle, (const BASS_3DVECTOR*)&offset, 0, 0))
                g_pChat->AddDebugMessage("BASS_ChannelSet3DPosition Error");
        }
    }
    BASS_Apply3D();
}
