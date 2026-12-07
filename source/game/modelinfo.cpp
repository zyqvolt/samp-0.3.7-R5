#include "game/custommodels.h"

#include "game/game.h"
#include "game/hooks.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "main.h"

#include <stdlib.h>
#include <string.h>

// 0x000a7970
BOOL GamePatchModelInfoReferences()
{
    int offset = 0;
    do
    {
        BYTE* address;
        BYTE expected;
        if (g_gameVersion == 1)
        {
            const BYTE* site = (const BYTE*)g_gameModelReferencePatchesUS + offset;
            address = *(BYTE* const*)site;
            expected = site[4];
        }
        else
        {
            const BYTE* site = (const BYTE*)g_gameModelReferencePatchesEU + offset;
            address = *(BYTE* const*)site;
            expected = site[4];
        }
        if (expected == *address)
        {
            if (expected == 0x8b || expected == 0x89 || expected == 0x39)
            {
                BYTE* operand = address + 3;
                UnFuck(operand, 4);
                *(void***)operand = g_gameModelInfoTable;
            }
            else if (expected == 0xbe || expected == 0xbf)
            {
                BYTE* operand = address + 1;
                UnFuck(operand, 4);
                *(void***)operand = g_gameModelInfoTable;
            }
        }
        offset += sizeof(GameModelReferencePatch);
    } while (offset != sizeof(g_gameModelReferencePatchesUS));
    g_gameUseCustomModelInfo = 1;
    return TRUE;
}

// 0x000a7a40
void* __stdcall GameGetModelInfo(int model)
{
    if (g_gameUseCustomModelInfo)
        return g_gameModelInfoTable[model];
    if (model >= 0 && model <= 20000)
        return ((void**)0xa9b0c8)[model];
    return 0;
}

// 0x000a7a80
void* GameClonePedModelInfo(int base, int model)
{
    void* copy = calloc(0x44, 1);
    void* source = GameGetModelInfo(base);
    if (source && GameIsPedModel(base))
    {
        memcpy(copy, source, 0x44);
        g_gameModelInfoTable[model] = copy;
        return copy;
    }
    // Native validation failure leaks the allocation.
    return 0;
}

// 0x000a7ad0
void* GameCloneObjectModelInfo(int base, int model)
{
    void* existing = g_gameModelInfoTable[model];
    if (existing)
        return existing;
    void* copy = calloc(0x20, 1);
    void* source = GameGetModelInfo(base);
    if (source && GameIsObjectModelInfo(source))
    {
        memcpy(copy, source, 0x20);
        g_gameModelInfoTable[model] = copy;
        return copy;
    }
    return 0;
}

// 0x000a7b60
bool GameAttachModelTxd(int model, const char* name, const char* path)
{
    int index = GameTxdFind(name);
    if (index != -1)
        GameSetModelTxd(model, index);
    else
    {
        index = GameTxdAdd(name);
        if (ClientPathExists(path))
        {
            GameTxdLoad(index, path);
            GameSetModelTxd(model, index);
        }
        else
            return false;
    }
    GameTxdPush();
    GameTxdSetCurrent(index);
    return true;
}

// 0x000a7bd0
BOOL GameRegisterCustomPed(int base, int model, const char* name, const char* dff, const char* txd)
{
    if (GameClonePedModelInfo(base, model) && GameAttachModelTxd(model, name, txd))
    {
        void* clump = GameLoadPedDff(dff);
        if (clump)
        {
            GamePublishPedClump(model, clump);
            return TRUE;
        }
    }
    return FALSE;
}

extern const char g_strModelLoadTextureFail[];
extern const char g_strModelLoadModelFail[];
extern const char g_strModelLoadColAllocFail[];
extern const char g_strModelLoadColFail[];
extern const char g_strModelLoadNotCol3[];

// 0x000a7c30
BOOL GameRegisterCustomObject(int base, int model, const char* name, const char* dff, const char* txd)
{
    g_gameLoadingCustomModel = model;
    if (GameCloneObjectModelInfo(base, model))
    {
        if (GameAttachModelTxd(model, name, txd))
        {
            if (GameLoadObjectDff(dff, model))
                return TRUE;
            if (g_pChat)
                g_pChat->AddDebugMessage(g_strModelLoadModelFail, model);
        }
        else
        {
            if (g_pChat)
                g_pChat->AddDebugMessage(g_strModelLoadTextureFail, model);
        }
    }
    return FALSE;
}

// 0x000a7cc0
DWORD __cdecl GameReadCustomCollision(void* stream, DWORD length)
{
    if (length > 0x40000)
        return 0;
    BYTE* data = (BYTE*)calloc(1, length);
    GameReadStream(stream, data, length);
    if (*(DWORD*)data != 0x334c4f43)
    {
        if (g_pChat)
            g_pChat->AddDebugMessage(g_strModelLoadNotCol3);
        free(data);
        return 0;
    }
    void* collision = GameCreateCollisionModel();
    if (collision)
    {
        if (GameLoadCollisionData(data, length, collision))
        {
            GameSetModelCollision(g_gameLoadingCustomModel, collision);
            free(data);
            return 1;
        }
        if (g_pChat)
            g_pChat->AddDebugMessage(g_strModelLoadColFail);
    }
    else if (g_pChat)
        g_pChat->AddDebugMessage(g_strModelLoadColAllocFail);
    free(data);
    return 0;
}

