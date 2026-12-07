#include "game/building_removal.h"
#include <NetworkTypes.h>

#include "game/hooks.h"
#include "game/util.h"

#include <math.h>
#include <string.h>

// R5 0x1014af68..0x1014fd8c
BuildingRemovalRecord g_buildingRemovalRecords[1000] = {0};
int g_buildingRemovalCount = 0;
BYTE g_nativeDebugFlag18DC20 = 0;
// 0x000ec310
// 0x000ec314
// 0x0014af68
// 0x0014fd88

#pragma auto_inline(off)
// 0x0009cff0
void GameHideObjectEntity(void* entity)
{
    BYTE* object = static_cast<BYTE*>(entity);
    const float z = *reinterpret_cast<float*>(object + 0x0c);
    object[0x2f] = 1;
    *reinterpret_cast<float*>(object + 0x0c) = z - 2000.0f;

    BYTE* matrix = *reinterpret_cast<BYTE**>(object + 0x14);
    if (matrix)
        *reinterpret_cast<float*>(matrix + 0x38) -= 2000.0f;
}

// 0x0009d020
void GameHideBuildingEntity(void* entity)
{
    if (entity)
    {
        BYTE* object = static_cast<BYTE*>(entity);
        const float z = *reinterpret_cast<float*>(object + 0x0c);
        object[0x2f] = 1;
        *reinterpret_cast<float*>(object + 0x0c) = z - 2000.0f;
        BYTE* matrix = *reinterpret_cast<BYTE**>(object + 0x14);
        if (matrix)
            *reinterpret_cast<float*>(matrix + 0x38) -= 2000.0f;
    }
}
#pragma auto_inline(on)

// 0x0009d0c0
void GameRemoveLodBuildings(float x, float y, float z, float radius)
{
    // GTA SA virtual addresses: count0x00c73f98, inline18-byte records0x00c73fa0.
    const int initialCount = *(int*)0xc73f98;
    short* record = (short*)0xc73fa0;
    for (int i = 0; i < initialCount; i++)
    {
        if (GameDistanceBetweenPoints(record[0] * 0.25f, record[1] * 0.25f,
                                      record[2] * 0.25f, x, y, z) < radius)
        {
            record[0] = 0;
            record[1] = 0;
            record[2] = 0;
            record[3] = 0;
            record[4] = 0;
            record[5] = 0;
        }
        record += 9;
    }
}

// 0x0009d180
void GameRemoveBuildingsInRange(int model, float x, float y, float z, float radius)
{
    BYTE* pool = (BYTE*)GamePoolBuildingGetArray();
    GameRemoveLodBuildings(x, y, z, 500.0f);
    for (int i = 0; i < 20000; i++)
    {
        BYTE* entity = pool + i * 0x38;
        DWORD vtable = *(DWORD*)entity;
        // GTA SA virtual address0x00863c40 identifies the skipped backend type.
        if (!vtable || vtable == 0x863c40)
            continue;
        if ((int)*(WORD*)(entity + 0x22) != model && model != -1)
            continue;
        BYTE* matrix = *(BYTE**)(entity + 0x14);
        float dist;
        if (matrix)
            dist = GameDistanceBetweenPoints(*(float*)(matrix + 0x30), *(float*)(matrix + 0x34), *(float*)(matrix + 0x38), x, y, z);
        else
            dist = GameDistanceBetweenPoints(*(float*)(entity + 4), *(float*)(entity + 8), *(float*)(entity + 12), x, y, z);
        if (dist <= radius)
            GameHideBuildingEntity(entity);
    }
    pool = (BYTE*)GamePoolDummyGetArray();
    for (int i = 0; i < 4000; i++)
    {
        BYTE* entity = pool + i * 0x38;
        DWORD vtable = *(DWORD*)entity;
        // GTA SA virtual address0x00863c40 identifies the skipped backend type.
        if (!vtable || vtable == 0x863c40)
            continue;
        if ((int)*(WORD*)(entity + 0x22) != model && model != -1)
            continue;
        BYTE* matrix = *(BYTE**)(entity + 0x14);
        float dist;
        if (matrix)
            dist = GameDistanceBetweenPoints(*(float*)(matrix + 0x30), *(float*)(matrix + 0x34), *(float*)(matrix + 0x38), x, y, z);
        else
            dist = GameDistanceBetweenPoints(*(float*)(entity + 4), *(float*)(entity + 8), *(float*)(entity + 12), x, y, z);
        if (dist <= radius)
            GameHideBuildingEntity(entity);
    }
    pool = (BYTE*)GamePoolObjectGetArray();
    for (int i = 0; i < 3000; i++)
    {
        BYTE* entity = pool + i * 0x19c;
        DWORD vtable = *(DWORD*)entity;
        // GTA SA virtual address0x00863c40 identifies the skipped backend type.
        if (!vtable || vtable == 0x863c40)
            continue;
        if ((int)*(WORD*)(entity + 0x22) != model && model != -1)
            continue;
        BYTE* matrix = *(BYTE**)(entity + 0x14);
        float dist;
        if (matrix)
            dist = GameDistanceBetweenPoints(*(float*)(matrix + 0x30), *(float*)(matrix + 0x34), *(float*)(matrix + 0x38), x, y, z);
        else
            dist = GameDistanceBetweenPoints(*(float*)(entity + 4), *(float*)(entity + 8), *(float*)(entity + 12), x, y, z);
        if (dist <= radius)
            GameHideObjectEntity(entity);
    }
}

// 0x0009d3d0
void GameRemoveBuilding(int model, float x, float y, float z, float radius)
{
    GameRemoveBuildingsInRange(model, x, y, z, radius);
    const int count = static_cast<volatile int&>(g_buildingRemovalCount);
    // Keep the X coordinate as raw bits across the model store.
    const DWORD firstCoordinate = reinterpret_cast<volatile DWORD&>(x);
    static_cast<volatile int&>(g_buildingRemovalRecords[count].model) = model;
    reinterpret_cast<volatile DWORD&>(g_buildingRemovalRecords[count].x) = firstCoordinate;
    g_buildingRemovalRecords[count].y = static_cast<volatile float&>(y);
    g_buildingRemovalRecords[count].z = static_cast<volatile float&>(z);
    g_buildingRemovalRecords[count].radius = static_cast<volatile float&>(radius);
    g_buildingRemovalCount = static_cast<int>(static_cast<DWORD>(count) + 1);
}

// 0x0009d050
BOOL GameShouldSuppressMarker(int model, float x, float y, float z)
{
    for (int i = 0; i != g_buildingRemovalCount; ++i)
    {
        if (g_buildingRemovalRecords[i].model == -1 || model == g_buildingRemovalRecords[i].model)
        {
            if (GameDistanceBetweenPoints(x, y, z, g_buildingRemovalRecords[i].x, g_buildingRemovalRecords[i].y, g_buildingRemovalRecords[i].z) <= g_buildingRemovalRecords[i].radius)
                return TRUE;
        }
    }
    return FALSE;
}

// R5 address to verify
void GameHideAllWorldEntities()
{
    BYTE* cursor = (BYTE*)GamePoolBuildingGetArray();
    for (int count = 20000; count; --count, cursor += 56)
        if (*(DWORD*)cursor && *(DWORD*)cursor != 0x863c40)
            GameHideBuildingEntity(cursor);
    cursor = (BYTE*)GamePoolDummyGetArray();
    for (int count = 4000; count; --count, cursor += 56)
        if (*(DWORD*)cursor && *(DWORD*)cursor != 0x863c40)
            GameHideBuildingEntity(cursor);
    cursor = (BYTE*)GamePoolObjectGetArray();
    for (int count = 3000; count; --count, cursor += 412)
        if (*(DWORD*)cursor && *(DWORD*)cursor != 0x863c40)
            GameHideObjectEntity(cursor);
    g_hookSuppressAllMarkers = 1;
}
