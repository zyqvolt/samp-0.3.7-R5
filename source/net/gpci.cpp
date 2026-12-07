#include "net/netgame.h"

#include "archive/ArchiveFS.h"
#include "filechecks.h"
#include "game/camera.h"
#include "game/game.h"
#include "game/patches.h"
#include "game/playerped.h"
#include "game/util.h"
#include "main.h"

#include <ttmathuint.h>

#include <string.h>

// 0x000576a0
int __cdecl NetHexDigit(int value)
{
    value += 0x30;
    if (value > 0x39)
        value += 7;
    return value;
}

// 0x000576b0
void __cdecl NetDigestToHex(char* output, const BYTE* digest)
{
    int offset = 0;
    while (offset < 40)
    {
        output[offset++] = (char)NetHexDigit(*digest >> 4);
        output[offset++] = (char)NetHexDigit(*digest & 15);
        ++digest;
    }
    output[offset] = 0;
}

// 0x0005ffa0
void __cdecl NetGenerateGpci(char* output, const char* seed, DWORD factor)
{
    ArchiveNameSha1 sha;
    DWORD digest[5];
    memset(digest, 0, sizeof(digest));
    sha.Input(seed, (DWORD)strlen(seed));
    sha.Result(digest);
    BYTE transformed[20];
    memcpy(transformed, digest, 20);
    for (int i = 0; i != 20; ++i)
    {
        BYTE value = transformed[i], a = value & 3, b = (value >> 2) & 3, c = (value >> 4) & 3, d = value >> 6;
        BYTE low = a > b ? (BYTE)((a << 2) | b) : (BYTE)((b << 2) | a);
        BYTE high = c > d ? (BYTE)((c << 2) | d) : (BYTE)((d << 2) | c);
        transformed[i] = (BYTE)((high << 4) | low);
    }
    if (!g_pNetGame)
        --factor;
    char hex[41];
    NetDigestToHex(hex, transformed);
    ttmath::UInt<100> value;
    value.FromString(hex, 16, 0, 0);
    value.MulInt(factor);
    strcpy(output, value.ToString(16).c_str());
}

// 0x000576f0
void __cdecl NetGenerateAuthKey(char* output, const char* challenge)
{
    ArchiveNameSha1 sha;
    if (!g_pGame)
        return;
    if (!GameFindLocalPed())
        return;
    g_pGame->m_pCamera->Set(1093.0f, -2036.0f, 90.0f, 0.0f, 0.0f, 0.0f);
    g_pGame->m_pCamera->PointAt(384.0f, -1557.0f, 20.0f, 2);
    DWORD digest[5];
    memset(digest, 0, sizeof(digest));
    sha.Input(challenge, (DWORD)strlen(challenge));
    sha.Result(digest);
    BYTE result[20];
    memcpy(result, digest, 20);
    g_pGame->GetPlayerPed()->GetDistanceToCamera();
    DWORD index = g_pArchive->GetFileIndex((DWORD)0xbaddea6b);
    if (index != 0xffffffff)
    {
        BYTE* data = g_pArchive->GetFileData(index);
        int i = 0;
        do
        {
            int j = 0;
            do
            {
                result[i] = (BYTE)(data[j] ^ result[i] ^ 0x2f);
            }
            while (++j != 100);
        }
        while (++i != 5);
        do
        {
            int j = 0;
            do
            {
                result[i] = (BYTE)(data[j] ^ result[i] ^ 0x45);
            }
            while (++j != 100);
        }
        while (++i != 10);
        do
        {
            int j = 0;
            do
            {
                result[i] = (BYTE)(data[j] ^ result[i] ^ 0x6f);
            }
            while (++j != 100);
        }
        while (++i != 15);
        do
        {
            int j = 0;
            do
            {
                result[i] = (BYTE)(data[j] ^ result[i] ^ 0xdb);
            }
            while (++j != 100);
        }
        while (++i != 20);
        // GTA SA virtual address: 0x004d3aa0; native changes protection and leaves it changed.
        UnFuck((void*)0x4d3aa0, i);
        BYTE code[40];
        memcpy(code, (const void*)0x4d3aa0, 20);
        int k = 0;
        do
        {
            result[k] ^= code[k];
        }
        while (++k != 20);
    }
    NetDigestToHex(output, result);
}
