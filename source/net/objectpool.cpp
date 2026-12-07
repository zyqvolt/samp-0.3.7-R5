#include "net/objectpool.h"

#include "game/custommodels.h"
#include "gui/gui.h"
#include "gui/label.h"
#include "main.h"

#include <GetTime.h>

#include <string.h>

// R5 0x10118a28..0x10118a64
GameEntityCollisionShape g_objectPoolRayEnd = {0};
GameEntityCollisionShape g_objectPoolRayOrigin = {0};
CObject* g_objectPoolRayDebugObject = 0;
DWORD g_objectPoolLastTick = 0;
static DWORD g_objectPoolPad[3] = {0};
// R5 address to verify
// 0x000e60a4

// R5 address to verify
// R5 address to verify
// R5 address to verify
// 0x000e60b0
// 0x000e60a8

// 0x00012800
CObjectPool::CObjectPool()
{
    for (int i = 0; i < 1000; ++i)
    {
        active[i] = 0;
        objects[i] = 0;
    }
    largestId = 0;
}

// 0x000127a0
void CObjectPool::UpdateLargestId()
{
    int largest = 0;
    for (int i = 0; i < 1000; ++i)
        if (active[i])
            largest = i;
    largestId = largest;
}

// 0x00012830
int CObjectPool::GetCount()
{
    int count = 0;
    const DWORD* slot = active;
    int remaining = 1000;
    do
    {
        if (*slot)
            ++count;
        ++slot;
    }
    while (--remaining);
    return count;
}

// 0x00012850
BOOL CObjectPool::Delete(WORD id)
{
    BYTE* state = (BYTE*)this;
    if (id > 1000 || !*(DWORD*)(state + 4 + id * 4) || !*(CObject**)(state + 0xfa4 + id * 4))
        return FALSE;
    CObject* object = *(CObject**)(state + 0xfa4 + id * 4);
    CCamera* camera = g_pGame->m_pCamera;
    if (camera->m_pAttachedTo == object)
        camera->Attach(0);
    object = *(CObject**)(state + 0xfa4 + id * 4);
    *(DWORD*)(state + 4 + id * 4) = 0;
    delete object;
    *(CObject**)(state + 0xfa4 + id * 4) = 0;
    UpdateLargestId();
    return TRUE;
}

// 0x00013160
CObjectPool::~CObjectPool()
{
    for (int i = 0; i < 1000; ++i)
        Delete((WORD)i);
}

// 0x000129d0
CObject* CObjectPool::Find(void* backend)
{
    int largest = largestId;
    for (int i = 1; i <= largest; ++i)
        if (objects[i] && backend == objects[i]->m_pGameEntity)
            return objects[i];
    return 0;
}

// 0x00012a10
WORD CObjectPool::GetId(void* backend)
{
    int largest = largestId;
    int i = 1;
    for (; i <= largest; ++i)
        if (objects[i] && backend == objects[i]->m_pGameEntity)
            goto found;
    i = 0xffff;
found:
    return (WORD)i;
}

// 0x00012a50
void CObjectPool::Process()
{
    if (!g_objectPoolLastTick)
        g_objectPoolLastTick = RakNet::GetTime();
    DWORD now = RakNet::GetTime();
    LONG delta = (LONG)(now - g_objectPoolLastTick);
    float seconds = (float)delta * 0.001f;
    DWORD i = 0;
    if ((LONG)i <= largestId)
    {
        do
        {
            if (active[i])
                (objects[i])->Process(seconds);
        }
        while ((LONG)++i <= largestId);
    }
    g_objectPoolLastTick = now;
}

// 0x00012b10
void CObjectPool::ConstructMaterials()
{
    DWORD i = 0;
    if ((LONG)i <= largestId)
    {
        do
        {
            if (active[i])
            {
                CObject* object = objects[i];
                if (object->hasMaterials)
                    object->ConstructMaterialText();
            }
        }
        while ((LONG)++i <= largestId);
    }
}

// 0x00012b50
void CObjectPool::ShutdownMaterials()
{
    DWORD i = 0;
    if ((LONG)i <= largestId)
    {
        do
        {
            if (active[i])
            {
                CObject* object = objects[i];
                if (object->hasMaterials)
                    object->ShutdownMaterialText();
            }
        }
        while ((LONG)++i <= largestId);
    }
}

// 0x000128d0
BOOL CObjectPool::Create(WORD id, int model, CVector position, CVector rotation, float drawDistance)
{
    BYTE* state = (BYTE*)this;
    if (*(CObject**)(state + 0xfa4 + id * 4))
        Delete(id);
    BYTE firstHour = 0, lastHour = 0;
    if (model < 0 && g_customModels && g_customModels->IsObjectEntry(model))
    {
        firstHour = g_customModels->GetObjectFirstHour(model);
        lastHour = g_customModels->GetObjectLastHour(model);
        if (!g_customModels->GetLoadedFlag(model) && !g_customModels->LoadObjectEntry(model))
            model = 18631;
    }
    CObject* object = g_pGame->NewObject(model, position.x, position.y, position.z, rotation, drawDistance, firstHour, lastHour);
    *(CObject**)(state + 0xfa4 + id * 4) = object;
    if (object)
    {
        *(DWORD*)(state + 4 + id * 4) = 1;
        UpdateLargestId();
        return TRUE;
    }
    return FALSE;
}

// 0x00012b90
void CObjectPool::Draw()
{
    for (int i = 0; i <= largestId; ++i)
        if (active[i])
        {
            CObject* object = objects[i];
            if (object->renderReady && !object->drawLast)
                object->Draw();
        }
}

// 0x00012bd0
void CObjectPool::DrawLast()
{
    float distances[1000];
    CObject* ordered[1000];
    memset(distances, 0, sizeof(distances));
    memset(ordered, 0, sizeof(ordered));
    int count = 0;
    for (int i = 0; i <= largestId; ++i)
        if (active[i] && count < 1000)
        {
            CObject* object = objects[i];
            if (object->renderReady && object->drawLast)
            {
                ordered[count] = object;
                distances[count] = object->GetDistanceToCamera();
                ++count;
            }
        }
    // Stable descending bubble pass; unordered pairs do not exchange places.
    for (int pass = 0; pass < count - 1; ++pass)
        for (int i = 0; i < count - pass - 1; ++i)
            if (distances[i + 1] > distances[i])
            {
                float distance = distances[i];
                CObject* object = ordered[i];
                distances[i] = distances[i + 1];
                distances[i + 1] = distance;
                ordered[i] = ordered[i + 1];
                ordered[i + 1] = object;
            }
    for (int j = 0; j < count; ++j)
        if (ordered[j])
            ordered[j]->Draw();
}

// R5 address to verify
bool CObjectPool::TestCollisionShapes(const GameEntityCollisionShape* first, const GameEntityCollisionShape* second)
{
    for (int i = 0; i <= largestId; ++i)
        if (active[i])
        {
            CObject* object = objects[i];
            if (object && object->IsAdded() && !object->cameraCollisionDisabled &&
                object->GetDistanceToCamera() < 200.0f && !object->IsIgnored() &&
                object->CEntity::TestCollisionShapes(first, second, 1))
                return true;
        }
    return false;
}

// 0x00012e70
WORD CObjectPool::FindInRay(float maxDistance, const CVector* origin, const CVector* end)
{
    struct RayPoint
    {
        CVector point;
        float value;
        DWORD unknown10;
    };
    RayPoint from, to;
    from.point.x = origin->x;
    from.point.y = origin->y;
    from.point.z = origin->z;
    to.point.x = end->x;
    to.point.y = end->y;
    to.point.z = end->z;
    from.value = 0.25f;
    memcpy(&g_objectPoolRayOrigin, &from, sizeof(from));
    to.value = 0.25f;
    memcpy(&g_objectPoolRayEnd, &to, sizeof(to));
    float bestDistance = maxDistance;
    DWORD selected = 0xffff;
    for (int i = 0; i <= largestId; ++i)
    {
        if (!active[i])
            continue;
        CObject* object = objects[i];
        float distance = object->GetDistanceToPoint(origin->x, origin->y, origin->z);
        if (!object || !object->IsAdded() || object->GetModelIndex() == 19300 || !(distance < bestDistance))
            continue;
        BYTE* collision = (BYTE*)GameGetModelCollision(object->GetModelIndex());
        if (!collision)
            continue;
        if (object->GetCollisionFlag() && *(DWORD*)(collision + 0x2c))
        {
            if (!object->CEntity::TestCollisionShapes((const GameEntityCollisionShape*)&from, (const GameEntityCollisionShape*)&to, 0))
                continue;
        }
        else
        {
            CVector centre;
            object->GetBoundCentre(&centre);
            if (!GameTestEntityLineSphere(&from.point, &to.point, object->m_pGameEntity, &centre, 1.0f, 1))
                continue;
        }
        bestDistance = distance;
        selected = i;
    }
    return (WORD)selected;
}

// R5 address to verify
void DrawObjectPoolCollisionDebug()
{
    if (!g_deviceLabel)
        return;
    CVector origin, end;
    memcpy(&origin, g_objectPoolRayOrigin.words, 12);
    memcpy(&end, g_objectPoolRayEnd.words, 12);
    g_deviceLabel->Draw(&origin, "Sphere1", 0xffffffff, TRUE, FALSE);
    g_deviceLabel->Draw(&end, "Sphere2", 0xffffffff, TRUE, FALSE);
    if (!g_objectPoolRayDebugObject)
    {
        CVector rotation = {0, 0, 0};
        g_objectPoolRayDebugObject = g_pGame->NewObject(3065, 0, 0, 0, rotation, 200.0f, 0, 0);
        g_objectPoolRayDebugObject->SetCollisionFlag(FALSE);
        g_objectPoolRayDebugObject->Add();
    }
    const CVector& position = *(const CVector*)g_objectPoolRayEnd.words;
    g_objectPoolRayDebugObject->Teleport(position.x, position.y, position.z);
}

// R5 address to verify
int CObjectPool::GetLargestId()
{
    return largestId;
}

// R5 address to verify
void CObjectPool::UpdateAttachedObjectRotations()
{
    DWORD i = 0;
    if ((LONG)i > largestId)
        return;
    do
    {
        if (active[i])
            (objects[i])->UpdateAttachedObjectRotation();
    }
    while ((LONG)++i <= largestId);
}
