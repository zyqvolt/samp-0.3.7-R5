#include "game/custommodels.h"

#include "config.h"
#include "game/game.h"
#include "game/hooks.h"
#include "game/modelfile.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "main.h"
#include "net/netgame.h"
#include "net/netrpc.h"

#include <Alloc.h>
#include <BitStream.h>
#include <LzmaDec.h>
#include <LzmaLib.h>
#include <RakClientInterface.h>

#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <static_assert.h>

CCustomModels* g_customDownloadManager = 0;

// 0x000e5ca8
// 0x000e5cb4
// 0x000e5cc0
// 0x000e5cf4
// 0x000e5ce8
// 0x000e5cdc

// 0x0026eb98

// 0x000e5bc0
// 0x000e5bcc
// 0x000eccd0
// 0x000ecca4
// 0x000ecc70
// 0x000e5e4c
// 0x000e5e18
// R5 address to verify
// 0x000ed8a4
// 0x000ed8c0
// 0x000e5c28
// 0x000e5c18
// 0x000e5bf0
// 0x000e5d38
// 0x000e5d00
// R5 address to verify
// 0x000e5ccc
// 0x000e5d34
// 0x000e6d8c
// 0x000e5d64
// 0x000e5bd8
// 0x000e5be4
// R5 address to verify
// R5 address to verify
// R5 address to verify

STATIC_ASSERT(sizeof(SizeT) == 4);

// 0x0000bff0
BOOL CCustomModels::IsReady()
{
    return TRUE;
}

// R5 address to verify
DWORD CCustomModels::GetActiveVirtualWorld()
{
    return *(DWORD*)(nativeState + 0x217);
}

// R5 address to verify
BYTE CCustomModels::GetStopFlag()
{
    return nativeState[0x221];
}

// 0x0000bcb0
void CCustomModels::ClearTransferStorage()
{
    memset(nativeState + 0x222, 0, 0x11e);
    for (int i = 0; i < 0xd20; ++i)
        nativeState[0x1345 + i] = 0;
}

// 0x0000bce0
DWORD CCustomModels::SanitizeCacheHost(char* output, DWORD capacity, const char* host)
{
    DWORD length = (DWORD)strlen(host), i = 0, written = i;
    for (; i != length && capacity; ++i)
    {
        char c = host[i];
        if (c == '.' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))
        {
            output[written] = c;
            --capacity;
            ++written;
        }
    }
    output[written] = 0;
    return written;
}

// 0x000b45d0
void __stdcall GamePublishPedClump(int model, void* clump)
{
    model = (int)GameGetModelInfo(model);
    // clang-format off
    __asm {
        mov ecx,model
        mov edx,clump
        mov [ecx+0x1c],edx
        push clump
        mov edx,[ecx]
        call dword ptr [edx+0x40]
    }
    // clang-format on
}

// 0x000b4660
void __stdcall GameSetModelTxd(int model, int index)
{
    DWORD info = (DWORD)GameGetModelInfo(model);
    // clang-format off
    __asm {
        mov edx, info
        mov eax, index
        mov [edx+0xa], ax
    }
    // clang-format on
}

// 0x000b4730
void __stdcall GameSetModelField8(int model, WORD value)
{
    DWORD info = (DWORD)GameGetModelInfo(model);
    if (info)
    {
        // clang-format off
        __asm {
            mov edx, info
            mov bx, value
            mov [edx+8], bx
        }
        // clang-format on
    }
}

// 0x0000bd60
void CCustomModels::Initialize()
{
    if (nativeState[8])
        return;
    GameInitializeCustomModelInfo();
    GameRegisterCustomCollisionPlugin();
    _snprintf((char*)nativeState + 0x10e, 260, "%s\\local", ClientGetCacheDirectory());
    char host[26];
    memset(host, 0, sizeof(host));
    SanitizeCacheHost(host, 25, (const char*)((CNetGame*)g_pNetGame)->nativeState + 0x30);
    _snprintf((char*)nativeState + 9, 260, "%s\\%s.%d", ClientGetCacheDirectory(), host, *(int*)(((CNetGame*)g_pNetGame)->nativeState + 0x235));
    if (!ClientPathExists((char*)nativeState + 9))
        CreateDirectoryA((char*)nativeState + 9, 0);
    nativeState[8] = 1;
    *(DWORD*)(nativeState + 0x213) = 2;
}

// 0x0000be30
bool CCustomModels::IsDffCached(DWORD hash)
{
    char path[264];
    _snprintf(path, 260, "%s/0x%X.dff", (char*)this + 9, hash);
    if (ClientPathExists(path))
        return true;
    _snprintf(path, 260, "%s/0x%X.dff", (char*)this + 0x10e, hash);
    return ClientPathExists(path) ? true : false;
}

// 0x0000bec0
bool CCustomModels::IsTxdCached(DWORD hash)
{
    char path[264];
    _snprintf(path, 260, "%s/0x%X.txd", (char*)this + 9, hash);
    if (ClientPathExists(path))
        return true;
    _snprintf(path, 260, "%s/0x%X.txd", (char*)this + 0x10e, hash);
    return ClientPathExists(path) ? true : false;
}

// 0x0000bf50
void CCustomModels::WriteDownload(CustomModelDownload* download, const void* data, DWORD length)
{
    if (!download)
        download = (CustomModelDownload*)(nativeState + 0x222);
    void* volatile& file = download->file;
    if (!file)
        return;
    download->crc = CustomModelCrc(download->crc, data, length);
    fwrite(data, 1, length, (FILE*)file);
    download->downloaded += length;
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 1, download->downloaded, 0, -1, 0);
}

// R5 address to verify
int CCustomModels::FindWorkerByFile(void* file)
{
    for (int i = 0; i != 6; ++i)
        if (*(void**)(nativeState + 0x1457 + i * 0x230) == file)
            return i;
    return -1;
}

// 0x0000c000
void __cdecl CustomModelDownloadThread(void* argument)
{
    (void)argument;
}

// 0x0000c010
bool CCustomModels::StartWorkers()
{
    int i = 0;
    CustomModelWorker* worker = (CustomModelWorker*)(nativeState + 0x1345);
    for (; i < 6; ++i, ++worker)
    {
        if (workers[i].enabled)
            continue;
        workers[i].thread = (DWORD)_beginthread(CustomModelDownloadThread, 0, &workers[i]);
        if (workers[i].thread == 0xffffffff)
        {
            workers[i].enabled = 0;
            workers[i].failed = 1;
            workers[i].result = 0xffffffff;
            return false;
        }
        workers[i].result = 0xffffffff;
        workers[i].id = i + 1;
        workers[i].enabled = 1;
        workers[i].stop = 0;
        workers[i].active = 0;
        workers[i].failed = 0;
        memset(workers[i].url, 0, 257);
        memset(&workers[i].download, 0, 0x11e);
    }
    workersStarted = 1;
    return true;
}

// 0x0000c0c0
void CCustomModels::StopWorkers()
{
    for (int i = 0; i < 6; ++i)
        nativeState[0x134c + i * 0x230] = 1;
    nativeState[0x1344] = 0;
}

// 0x0000c0f0
bool CCustomModels::PauseReadyWorker()
{
    BYTE* state = (BYTE*)this;
    if (!state[0x1344])
        return false;
    int i = 0;
    BYTE* worker = nativeState + 0x1349;
    for (; i < 6; ++i, worker += 0x230)
    {
        BYTE active = worker[2];
        if (active && !worker[0])
        {
            BYTE paused = worker[1];
            if (!paused)
            {
                nativeState[0x134a + i * 0x230] = 1;
                return true;
            }
        }
    }
    return false;
}

// 0x0000c140
void CCustomModels::ResumeReadyWorker()
{
    if (!nativeState[0x1344])
        return;
    int i = 0;
    BYTE* worker = nativeState + 0x1349;
    for (; i < 6; ++i, worker += 0x230)
    {
        BYTE active = worker[2];
        if (active && !worker[0])
        {
            BYTE paused = worker[1];
            if (paused)
            {
                nativeState[0x134a + i * 0x230] = 0;
                return;
            }
        }
    }
}

// 0x0000c190
int CCustomModels::CountReadyWorkers()
{
    BYTE* state = (BYTE*)this;
    int count = 0;
    for (int i = 0; i < 6; ++i)
    {
        BYTE* worker = state + 0x1349 + i * 0x230;
        if (worker[2] && !worker[0] && !worker[1])
            ++count;
    }
    return count;
}

// R5 address to verify
DWORD CCustomModels::CountEnabledActiveWorkers()
{
    CustomModelWorker* workers = (CustomModelWorker*)(nativeState + 0x1345);
    DWORD count = 0;
    for (int i = 0; i < 6; ++i)
        if (workers[i].enabled && workers[i].active)
            ++count;
    return count;
}

// R5 address to verify
DWORD CCustomModels::CountEnabledPausedWorkers()
{
    CustomModelWorker* workers = (CustomModelWorker*)(nativeState + 0x1345);
    DWORD count = 0;
    for (int i = 0; i < 6; ++i)
        if (workers[i].enabled && workers[i].paused)
            ++count;
    return count;
}

// 0x0000c380
void CCustomModels::QueueUrl(CustomModelDownload* download, const char* url)
{
    if (g_pChat && g_pConfig && g_pConfig->GetIntValue("logurls"))
        g_pChat->AddInfoMessage("[url 0x%X]: %s", download->hash, url);
    g_customDownloadManager = this;
    if (!nativeState[0x1344])
        StartWorkers();
    int i = 0;
    for (; i < 6; ++i)
    {
        CustomModelWorker* worker = (CustomModelWorker*)(nativeState + 0x1345 + i * 0x230);
        if (worker->enabled && !worker->active)
            goto enqueue;
    }
    if (g_pChat)
        g_pChat->AddDebugMessage("[error] AddURLRequest: No free slots!");
    return;

enqueue:
    *(CustomModelDownload*)&nativeState[i * 0x230 + 0x1457] = *download;
    strncpy((char*)&nativeState[i * 0x230 + 0x1351], url, 256);
    nativeState[i * 0x230 + 0x1349] = 1;
    nativeState[i * 0x230 + 0x134a] = 0;
}

// 0x0000c460
bool CCustomModels::VerifyTxd(const char* filename, DWORD hash)
{
    CTxdFile file;
    if (!file.LoadFile(filename))
    {
        g_pChat->AddInfoMessage("[warning] Could not verify 0x%X.txd. Error(%d) Deleting..", hash, file.error);
        return false;
    }
    if (file.textureCount > 1024)
    {
        g_pChat->AddInfoMessage("[warning] Too many textures in 0x%X.txd. (%u) Deleting..", hash, (DWORD)file.textureCount);
        return false;
    }
    return true;
}

// 0x0000c540
DWORD CCustomModels::ParseCacheHash(const char* filename)
{
    if (filename[0] != '0' || filename[1] != 'x')
        return 0;
    char digits[12];
    strncpy(digits, filename + 2, 8);
    return strtoul(digits, 0, 16);
}

// Cache mutation and manifest completion stay with the same manager class.
// R5 address to verify
BOOL CCustomModels::DeleteCachedDff(DWORD hash)
{
    char path[264];
    _snprintf(path, 260, "%s\\0x%X.dff", (char*)this + 9, hash);
    return DeleteFileA(path);
}

// R5 address to verify
BOOL CCustomModels::DeleteCachedTxd(DWORD hash)
{
    char path[264];
    _snprintf(path, 260, "%s\\0x%X.txd", (char*)this + 9, hash);
    return DeleteFileA(path);
}

// R5 address to verify
BOOL CCustomModels::DeleteTemporaryFile(const char* filename)
{
    char path[264];
    _snprintf(path, 260, "%s\\%s", (char*)this + 9, filename);
    return DeleteFileA(path);
}

// 0x0000c650
BOOL CCustomModels::LoadPedModel(DWORD base, DWORD model, DWORD dffHash, DWORD txdHash)
{
    char name[28], txd[264], dff[264];
    sprintf(name, "%X", txdHash);
    sprintf(dff, "%s\\0x%X.dff", (const char*)this + 9, dffHash);
    if (!ClientPathExists(dff))
    {
        sprintf(dff, "%s\\0x%X.dff", (const char*)this + 0x10e, dffHash);
        if (!ClientPathExists(dff))
            return FALSE;
    }
    sprintf(txd, "%s\\0x%X.txd", (const char*)this + 9, txdHash);
    if (!ClientPathExists(txd))
    {
        sprintf(txd, "%s\\0x%X.txd", (const char*)this + 0x10e, txdHash);
        if (!ClientPathExists(txd))
            return FALSE;
    }
    if (GameRegisterCustomPed(base, model, name, dff, txd))
        return TRUE;
    return FALSE;
}

// 0x0000c770
BOOL CCustomModels::LoadObjectModel(DWORD base, DWORD model, DWORD dffHash, DWORD txdHash)
{
    char name[28], txd[264], dff[264];
    sprintf(name, "%X", txdHash);
    sprintf(dff, "%s\\0x%X.dff", (const char*)this + 9, dffHash);
    if (!ClientPathExists(dff))
    {
        sprintf(dff, "%s\\0x%X.dff", (const char*)this + 0x10e, dffHash);
        if (!ClientPathExists(dff))
            return FALSE;
    }
    sprintf(txd, "%s\\0x%X.txd", (const char*)this + 9, txdHash);
    if (!ClientPathExists(txd))
    {
        sprintf(txd, "%s\\0x%X.txd", (const char*)this + 0x10e, txdHash);
        if (!ClientPathExists(txd))
            return FALSE;
    }
    if (GameRegisterCustomObject(base, model, name, dff, txd))
        return TRUE;
    return FALSE;
}

// R5 address to verify
__forceinline void* CCustomModels::GetRecord(DWORD index)
{
    if (index >= *(DWORD*)(nativeState + 4))
        return 0;
    return (*(void***)nativeState)[index];
}

// 0x0000cb70
bool CCustomModels::IsDffRequested(DWORD hash)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; ++i)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (entry && *(DWORD*)(entry + 0x46) == hash && entry[4])
            return true;
    }
    return false;
}

// 0x0000cbb0
bool CCustomModels::IsTxdRequested(DWORD hash)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; ++i)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (entry && *(DWORD*)(entry + 0x4a) == hash && entry[5])
            return true;
    }
    return false;
}

// 0x0000cbf0
void CCustomModels::AbortDownload(CustomModelDownload* download, int error, const char* detail)
{
    if (!download)
        download = (CustomModelDownload*)(nativeState + 0x222);
    if (download->file)
    {
        fclose((FILE*)download->file);
        download->file = 0;
        DeleteFileA(download->temporaryPath);
    }
    DWORD index = download->index;
    if (index < *(DWORD*)(nativeState + 4))
    {
        BYTE* record = (*(BYTE***)nativeState)[index];
        if (record)
            record[6] = 1;
    }
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, error, detail);
    *(DWORD*)(nativeState + 0x213) = 2;
}

// 0x0000cc70
int CCustomModels::FindResourceIndex(BYTE type, DWORD hash)
{
    DWORD count = *(DWORD*)(nativeState + 4);
    for (DWORD i = 0; i != count; ++i)
    {
        BYTE* record = (BYTE*)GetRecord(i);
        if (!record)
            continue;
        if ((type == 1 && *(DWORD*)(record + 0x46) == hash) || (type == 2 && *(DWORD*)(record + 0x4a) == hash))
            return (int)i;
    }
    return -1;
}

// 0x0000ccc0
bool CCustomModels::FillDownloadInfo(BYTE type, DWORD hash, CustomModelDownload* download)
{
    int index = FindResourceIndex(type, hash);
    if (index < 0)
        return false;
    BYTE* record = (BYTE*)GetRecord(index);
    memset(download, 0, 0x11e);
    download->index = index;
    download->type = type;
    download->downloaded = 0;
    download->crc = 0;
    if (type == 1)
    {
        download->hash = *(DWORD*)(record + 0x46);
        download->total = *(DWORD*)(record + 0x4e);
    }
    else if (type == 2)
    {
        download->hash = *(DWORD*)(record + 0x4a);
        download->total = *(DWORD*)(record + 0x52);
    }
    _snprintf(download->temporaryPath, 260, "%s/%05d_%X.temp", (char*)this + 9, index, download->hash);
    return true;
}

// R5 address to verify
int CCustomModels::CountMissingResources()
{
    if (!nativeState[0x21f])
        return -1;
    DWORD count = *(DWORD*)(nativeState + 4);
    DWORD i = 0, missing = 0;
    for (; i != count; ++i)
    {
        BYTE* record = (BYTE*)GetRecord(i);
        if (!record || record[6])
            continue;
        if (record[7] == 1 || (record[7] == 2 && (*(DWORD*)(record + 8) == *(DWORD*)(nativeState + 0x217) || *(DWORD*)(record + 8) == 0xffffffff)))
            if (!record[0] || !record[1])
                ++missing;
    }
    return (int)missing;
}

// 0x0000cde0
bool CCustomModels::HasEarlierResourceRequest(int endIndex, DWORD hash)
{
    if (!nativeState[0x21f])
        return false;
    for (int i = 0; i < endIndex; ++i)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (!entry)
            continue;
        if ((*(DWORD*)(entry + 0x46) == hash && entry[2]) || (*(DWORD*)(entry + 0x4a) == hash && entry[3]))
            return true;
    }
    return false;
}

// 0x0000ce40
int CCustomModels::MarkResourceRequests()
{
    BYTE* state = (BYTE*)this;
    if (!state[0x21f])
        return -1;
    DWORD index = 0, pending = 0, count = *(DWORD*)(state + 4);
    if (count)
    {
        do
        {
            BYTE* entry = (BYTE*)GetRecord(index);
            if ((entry[7] == 1 || (entry[7] == 2 && (*(DWORD*)(entry + 8) == *(DWORD*)(state + 0x217) || *(DWORD*)(entry + 8) == 0xffffffff))) && !entry[6])
            {
                if (!entry[0])
                {
                    entry[2] = 1;
                    if (!HasEarlierResourceRequest((int)index, *(DWORD*)(entry + 0x46)))
                        ++pending;
                }
                if (!entry[1])
                {
                    entry[3] = 1;
                    if (!HasEarlierResourceRequest((int)index, *(DWORD*)(entry + 0x4a)))
                        ++pending;
                }
            }
            count = *(DWORD*)(state + 4);
        }
        while (++index != count);
    }
    return (int)pending;
}

// 0x0000ced0
bool CCustomModels::HasResourceHash(DWORD hash)
{
    if (!nativeState[0x21f])
        return true;
    int count = *(int*)(nativeState + 4);
    for (int i = 0; i < count; ++i)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (entry && (*(DWORD*)(entry + 0x46) == hash || *(DWORD*)(entry + 0x4a) == hash))
            return true;
    }
    return false;
}

// R5 address to verify
void CCustomModels::PurgeUnusedCache()
{
    char temp[264], dff[264], txd[264];
    const char* directory = (char*)this + 9;
    _snprintf(temp, 260, "%s/*.temp", directory);
    _snprintf(dff, 260, "%s/*.dff", directory);
    _snprintf(txd, 260, "%s/*.txd", directory);
    WIN32_FIND_DATAA file;
    HANDLE search = FindFirstFileA(temp, &file);
    if (search != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(file.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                DeleteTemporaryFile(file.cFileName);
        }
        while (FindNextFileA(search, &file));
        FindClose(search);
    }
    search = FindFirstFileA(dff, &file);
    if (search != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(file.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                DWORD hash = ParseCacheHash(file.cFileName);
                if (hash && !HasResourceHash(hash))
                    DeleteCachedDff(hash);
            }
        }
        while (FindNextFileA(search, &file));
        FindClose(search);
    }
    search = FindFirstFileA(txd, &file);
    if (search != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(file.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                DWORD hash = ParseCacheHash(file.cFileName);
                if (hash && !HasResourceHash(hash))
                    DeleteCachedTxd(hash);
            }
        }
        while (FindNextFileA(search, &file));
        FindClose(search);
    }
}

// 0x0000d080
void CCustomModels::RefreshCachedResources()
{
    if (!nativeState[0x21f])
        return;
    DWORD count = *(DWORD*)(nativeState + 4), index = 0;
    if (count)
        do
        {
            BYTE* entry = (BYTE*)GetRecord(index);
            if (entry[7] == 1 || (entry[7] == 2 && (*(DWORD*)(entry + 8) == *(DWORD*)(nativeState + 0x217) || *(DWORD*)(entry + 8) == 0xffffffff)))
            {
                if (!entry[0] && IsDffCached(*(DWORD*)(entry + 0x46)))
                    entry[0] = 1;
                if (!entry[1] && IsTxdCached(*(DWORD*)(entry + 0x4a)))
                    entry[1] = 1;
            }
            count = *(DWORD*)(nativeState + 4);
        }
        while (++index != count);
    PurgeUnusedCache();
}

// 0x0000d110
bool CCustomModels::IsPedEntry(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; i++)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (*(int*)(entry + 0x10) == model && entry[7] == 1)
            return true;
    }
    return false;
}

// 0x0000d150
bool CCustomModels::IsObjectEntry(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; i++)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (*(int*)(entry + 0x10) == model && entry[7] == 2)
            return true;
    }
    return false;
}

// 0x0000d190
BYTE CCustomModels::GetLoadedFlag(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; i++)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (*(int*)(entry + 0x10) == model)
            return entry[0x58];
    }
    return 0;
}

// 0x0000d1d0
void CCustomModels::ReleaseObjectModel(int model)
{
}

// R5 address to verify
void CCustomModels::ProcessDelayedReleases()
{
    DWORD count = *(DWORD*)(nativeState + 4), index = 0;
    if (count)
        do
        {
            BYTE* entry = (BYTE*)GetRecord(index);
            if (entry[0x58] && entry[0x59])
            {
                DWORD delay = *(DWORD*)(entry + 0x5a);
                if (!delay)
                {
                    GameCleanupModelAndTxd(*(int*)(entry + 0x10));
                    entry[0x59] = 0;
                    entry[0x58] = 0;
                }
                else
                    *(DWORD*)(entry + 0x5a) = delay - 1;
            }
            count = *(DWORD*)(nativeState + 4);
        }
        while (++index != count);
}

// R5 address to verify
DWORD CCustomModels::GetObjectDffHash(int model)
{
    DWORD count = *(DWORD*)(nativeState + 4), index = 0;
    if (count)
        do
        {
            BYTE* entry = index < count ? (*(BYTE***)nativeState)[index] : 0;
            if (entry && *(int*)(entry + 0x10) == model && entry[7] == 2)
                return *(DWORD*)(entry + 0x46);
        }
        while (++index != count);
    return 0;
}

// 0x0000d280
DWORD CCustomModels::GetObjectTextureHash(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; ++i)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (entry && *(int*)(entry + 0x10) == model && entry[7] == 2)
            return *(DWORD*)(entry + 0x4a);
    }
    return 0;
}

// 0x0000d2c0
BOOL CCustomModels::DoesExist(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; i++)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (*(int*)(entry + 0x10) == model && entry[7] == 1)
        {
            if (!LoadPedModel(*(DWORD*)(entry + 0xc), *(DWORD*)(entry + 0x10), *(DWORD*)(entry + 0x46), *(DWORD*)(entry + 0x4a)))
                return FALSE;
            entry[0x59] = 0;
            entry[0x58] = 1;
            return TRUE;
        }
    }
    return FALSE;
}

// 0x0000d320
BOOL CCustomModels::LoadObjectEntry(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; i++)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        // This method alone has the observed null-record guard.
        if (entry && *(int*)(entry + 0x10) == model && entry[7] == 2)
        {
            if (!entry[0] || !entry[1])
                return FALSE;
            if (!LoadObjectModel(*(DWORD*)(entry + 0xc), *(DWORD*)(entry + 0x10), *(DWORD*)(entry + 0x46), *(DWORD*)(entry + 0x4a)))
                return FALSE;
            entry[0x59] = 0;
            entry[0x58] = 1;
            return TRUE;
        }
    }
    return FALSE;
}

// 0x0000d390
BYTE CCustomModels::GetObjectFirstHour(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; ++i)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (entry && *(int*)(entry + 0x10) == model && entry[7] == 2)
            return entry[0x56];
    }
    return 0;
}

// 0x0000d3d0
BYTE CCustomModels::GetObjectLastHour(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; ++i)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (entry && *(int*)(entry + 0x10) == model && entry[7] == 2)
            return entry[0x57];
    }
    return 0;
}

// 0x0000d480
bool CCustomModels::SetRecord(DWORD index, void* record)
{
    if (index >= *(DWORD*)(nativeState + 4) && !ResizeRecords(index + 1))
        return false;
    (*(void***)nativeState)[index] = record;
    return true;
}

// 0x0000d4c0
void CCustomModels::SetExpectedRecordCount(DWORD count)
{
    *(DWORD*)(nativeState + 0x21b) = count;
    if (*(DWORD*)(nativeState + 4) == count)
    {
        nativeState[0x21f] = 1;
        RefreshCachedResources();
        if (!*(DWORD*)(nativeState + 0x213))
            *(DWORD*)(nativeState + 0x213) = 2;
    }
}

// 0x0000d500
void CCustomModels::ProcessCompressedChunk(BYTE stage, DWORD unpackedLength, const void* data, DWORD length)
{
    BYTE properties[5] = {0x5d, 0, 0, 1, 0}, output[4096];
    DWORD outputLength = 4096;
    if (unpackedLength > 4096)
        return;
    if (*(DWORD*)(nativeState + 0x1340) + length > 4096)
        return;
    memcpy(nativeState + 0x340 + *(DWORD*)(nativeState + 0x1340), data, length);
    *(DWORD*)(nativeState + 0x1340) += length;
    if (stage == 2)
    {
        int result = LzmaUncompress(output, (size_t*)&outputLength, nativeState + 0x340, (SizeT*)(nativeState + 0x1340), properties, 5);
        if (result != 0 && result != 6)
        {
            AbortDownload(0, 5001, 0);
            *(DWORD*)(nativeState + 0x1340) = 0;
            return;
        }
        WriteDownload(0, output, unpackedLength);
        *(DWORD*)(nativeState + 0x2065) += unpackedLength;
        *(DWORD*)(nativeState + 0x2069) += *(DWORD*)(nativeState + 0x1340);
        *(DWORD*)(nativeState + 0x1340) = 0;
    }
    else if (stage != 1)
        AbortDownload(0, 5002, 0);
}

// 0x0000d650
void CCustomModels::BeginUrlDownload(BYTE type, DWORD hash, const char* url)
{
    CustomModelDownload download;
    if (!FillDownloadInfo(type, hash, &download))
    {
        if (g_pChat)
            g_pChat->AddDebugMessage("DownloadRedirect: Can't fill download info!");
        return;
    }
    *(DWORD*)(nativeState + 0x1340) = 0;
    download.file = fopen(download.temporaryPath, "wb");
    if (!download.file)
    {
        if (g_pChat)
            g_pChat->AddDebugMessage("DownloadRedirect: Can't open temp file for writing!");
        return;
    }
    QueueUrl(&download, url);
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->UpdateRecord(download.type, download.hash, 0, 0, download.total, -1, 0);
    *(DWORD*)(nativeState + 0x213) = 1;
    if (CountReadyWorkers() > 0)
        *(DWORD*)(nativeState + 0x213) = 2;
}

// 0x0000d750
BOOL CCustomModels::BeginDirectDownload(BYTE type, DWORD hash)
{
    CustomModelDownload* download = (CustomModelDownload*)(nativeState + 0x222);
    if (!FillDownloadInfo(type, hash, download))
    {
        if (g_pChat)
            g_pChat->AddDebugMessage("Can't fill download info for CRC: 0x%X", hash);
        return FALSE;
    }
    *(DWORD*)(nativeState + 0x1340) = 0;
    download->file = fopen((char*)(nativeState + 0x23b), "wb");
    if (!download->file)
        return FALSE;
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->UpdateRecord(nativeState[0x226], *(DWORD*)(nativeState + 0x233),
                                             0, 0, *(DWORD*)(nativeState + 0x22b), -1, 0);
    *(DWORD*)(nativeState + 0x213) = 1;
    return TRUE;
}

// 0x0000d800
BOOL CCustomModels::RequestResource(DWORD index, BYTE type, DWORD hash, DWORD size)
{
    (void)index;
    (void)size;
    if (!g_pNetGame)
        return FALSE;
    if (!g_renderDownloadWindow->IsVisible())
        g_renderDownloadWindow->Show(MarkResourceRequests());
    RakNet::BitStream stream;
    stream.Write(hash);
    if (type == 1)
        (((CNetGame*)g_pNetGame)->rakClient)->RPC((int*)"\xb5", &stream, (PacketPriority)1, (PacketReliability)9, 0, false);
    else if (type == 2)
        (((CNetGame*)g_pNetGame)->rakClient)->RPC((int*)"\xb6", &stream, (PacketPriority)1, (PacketReliability)9, 0, false);
    *(DWORD*)((BYTE*)this + 0x213) = 1;
    PauseReadyWorker();
    return TRUE;
}

// 0x0000d920
void CCustomModels::Process()
{
    BYTE* state = (BYTE*)this;
    if (*(DWORD*)(state + 0x213) != 2 || state[0x220] || !state[0x21f])
        return;
    if (state[0x1344] && !CountReadyWorkers())
        return;
    DWORD count = *(DWORD*)(state + 4), index = 0;
    if (count)
        do
        {
            BYTE* entry = index < count ? (*(BYTE***)state)[index] : 0;
            if (entry && entry[6] != 1 && (entry[7] == 1 || (entry[7] == 2 && (*(DWORD*)(entry + 8) == *(DWORD*)(state + 0x217) || *(DWORD*)(entry + 8) == 0xffffffff))))
            {
                if (!entry[0])
                {
                    if (IsDffCached(*(DWORD*)(entry + 0x46)))
                        entry[0] = 1;
                    else if (!IsDffRequested(*(DWORD*)(entry + 0x46)))
                    {
                        RequestResource(index, 1, *(DWORD*)(entry + 0x46), *(DWORD*)(entry + 0x4e));
                        entry[4] = 1;
                        return;
                    }
                }
                if (!entry[1])
                {
                    if (IsTxdCached(*(DWORD*)(entry + 0x4a)))
                        entry[1] = 1;
                    else if (!IsTxdRequested(*(DWORD*)(entry + 0x4a)))
                    {
                        RequestResource(index, 2, *(DWORD*)(entry + 0x4a), *(DWORD*)(entry + 0x52));
                        entry[5] = 1;
                        return;
                    }
                }
            }
            count = *(DWORD*)(state + 4);
        }
        while (++index != count);
    if (state[0x21f] && MarkResourceRequests() <= 0)
    {
        state[0x220] = 1;
        RakNet::BitStream stream;
        stream.Write(true);
        if (g_pNetGame)
            (((CNetGame*)g_pNetGame)->rakClient)->RPC((int*)"\xb8", &stream, (PacketPriority)1, (PacketReliability)9, 0, false);
    }
}

// 0x0000dae0
DWORD CCustomModels::AddRecord(DWORD index, const void* record)
{
    void* copy = calloc(1, 94);
    int base = *(const int*)((const BYTE*)record + 0xc);
    if (base < 0 || base > 20000)
        return 0xffffffff;
    memcpy(copy, record, 94);
    SetRecord(index, copy);
    return index;
}

// 0x0000db30
DWORD CCustomModels::DeleteRecord(DWORD index)
{
    void* record = GetRecord(index);
    if (record)
    {
        free(record);
        EraseRecord(index);
        return index;
    }
    return 0xffffffff;
}

// R5 address to verify
void CCustomModels::ClearRecords()
{
    ResizeRecords(0);
}

// R5 address to verify
void CCustomModels::ClearRecordStorage()
{
    ResizeRecords(0);
}

// 0x0000de20
CCustomModels::CCustomModels()
{
    *(DWORD*)nativeState = 0;
    *(DWORD*)(nativeState + 4) = 0;
    nativeState[8] = 0;
    memset(nativeState + 9, 0, 261);
    *(DWORD*)(nativeState + 0x213) = 0;
    nativeState[0x21f] = 0;
    nativeState[0x221] = 0;
    nativeState[0x220] = 0;
    *(DWORD*)(nativeState + 0x21b) = 0;
    *(DWORD*)(nativeState + 0x217) = 0;
    ClearTransferStorage();
    *(DWORD*)(nativeState + 0x2065) = 0;
    *(DWORD*)(nativeState + 0x2069) = 0;
    nativeState[0x1344] = 0;
}

// 0x0000e010
bool CCustomModels::VerifyDff(const char* filename, DWORD hash)
{
    CDffFile file;
    if (!file.LoadFile(filename))
    {
        g_pChat->AddInfoMessage("[warning] Could not validate 0x%X.dff. Error(%d) Deleting..", hash, file.GetError());
        return false;
    }
    if (!file.ReadFrames())
    {
        g_pChat->AddInfoMessage("[warning] Could not validate 0x%X.dff. Error(%d:0x%X) Deleting..", hash, file.GetError(), file.detail);
        return false;
    }
    if (!file.ReadGeometries())
    {
        g_pChat->AddInfoMessage("[warning] Could not validate 0x%X.dff. Error(%d:0x%X) Deleting..", hash, file.GetError(), file.detail);
        return false;
    }
    return true;
}

// 0x0000e160
void CCustomModels::FinishDownload(CustomModelDownload* download)
{
    if (!download)
        download = (CustomModelDownload*)(nativeState + 0x222);
    DWORD index = download->index;
    BYTE* record;
    if (index >= *(DWORD*)(nativeState + 4))
        record = 0;
    else
        record = (*(BYTE***)nativeState)[index];
    if (download->file)
    {
        fclose((FILE*)download->file);
        download->file = 0;
    }
    if (download->downloaded != download->total)
    {
        if (g_pChat)
            g_pChat->AddDebugMessage("[error] file 0x%X bad length got:%u expected:%u. Deleting..", download->hash, download->downloaded, download->total);
        DeleteFileA(download->temporaryPath);
        record[6] = 1;
        if (g_renderDownloadWindow)
            g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, 100, 0);
        *(DWORD*)(nativeState + 0x213) = 2;
        return;
    }
    if (download->crc != download->hash)
    {
        if (g_pChat)
            g_pChat->AddDebugMessage("[error] file 0x%X bad checksum (0x%X). Deleting..", download->hash, download->crc);
        DeleteFileA(download->temporaryPath);
        record[6] = 1;
        if (g_renderDownloadWindow)
            g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, 101, 0);
        *(DWORD*)(nativeState + 0x213) = 2;
        return;
    }
    char destination[264];
    if (download->type == 1)
    {
        if (!VerifyDff(download->temporaryPath, download->hash))
        {
            DeleteFileA(download->temporaryPath);
            record[6] = 1;
            if (g_renderDownloadWindow)
                g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, 102, 0);
            *(DWORD*)(nativeState + 0x213) = 2;
            return;
        }
    }
    else if (download->type == 2)
    {
        if (!VerifyTxd(download->temporaryPath, download->hash))
        {
            DeleteFileA(download->temporaryPath);
            record[6] = 1;
            if (g_renderDownloadWindow)
                g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, 103, 0);
            *(DWORD*)(nativeState + 0x213) = 2;
            return;
        }
    }
    else
    {
        DeleteFileA(download->temporaryPath);
        record[6] = 1;
        if (g_renderDownloadWindow)
            g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, 104, 0);
        *(DWORD*)(nativeState + 0x213) = 2;
        return;
    }
    if (download->type == 1)
        _snprintf(destination, 260, "%s/0x%X.dff", (char*)this + 9, download->hash);
    else if (download->type == 2)
        _snprintf(destination, 260, "%s/0x%X.txd", (char*)this + 9, download->hash);
    MoveFileA(download->temporaryPath, destination);
    if (download->type == 1)
        record[0] = 1;
    else if (download->type == 2)
        record[1] = 1;
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 4, download->downloaded, 0, -1, 0);
    *(DWORD*)(nativeState + 0x213) = 2;
}

// R5 address to verify
void CCustomModels::SetActiveVirtualWorld(DWORD world)
{
    if (*(DWORD*)(nativeState + 0x217) != world)
    {
        *(DWORD*)(nativeState + 0x217) = world;
        nativeState[0x221] = 0;
        nativeState[0x220] = 0;
    }
}

// 0x0000c890
CCustomModels* CCustomModels::InitializeRecordStorage()
{
    *(void***)nativeState = 0;
    *(DWORD*)(nativeState + 4) = 0;
    return this;
}

// 0x0000c970
bool CCustomModels::ResizeRecords(DWORD count)
{
    BYTE**& records = *(BYTE***)nativeState;
    DWORD& previous = *(DWORD*)(nativeState + 4);
    if (!count)
    {
        if (records)
        {
            free(records);
            records = 0;
        }
        previous = 0;
        return true;
    }
    BYTE** replacement = (BYTE**)realloc(records, count * 4);
    if (!replacement)
        return false;
    records = replacement;
    DWORD i = previous;
    if (i < count)
    {
        do
        {
            records[i] = 0;
        }
        while (++i != count);
    }
    previous = count;
    return true;
}

// R5 address to verify
void CCustomModels::TrimRecords()
{
    DWORD count = *(DWORD*)(nativeState + 4);
    DWORD i = 0;
    DWORD last = 0xffffffff;
    if (count)
    {
        BYTE** record = *(BYTE***)nativeState;
        do
        {
            if (*record)
                last = i;
            ++i;
            ++record;
        }
        while (i != count);
    }
    if (last == 0xffffffff)
        ResizeRecords(0);
    else
        ResizeRecords(last + 1);
}

// 0x0000d450
bool CCustomModels::EraseRecord(DWORD index)
{
    if (index >= *(DWORD*)(nativeState + 4))
        return false;
    (*(BYTE***)nativeState)[index] = 0;
    TrimRecords();
    return true;
}

// R5 address to verify
DWORD CCustomModels::GetCount()
{
    return *(DWORD*)(nativeState + 4);
}
