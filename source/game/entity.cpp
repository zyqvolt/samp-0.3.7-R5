#include "game/entity.h"
#include <NetworkTypes.h>

#include "game/camera.h"
#include "game/game.h"
#include "game/scripting.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "main.h"

#include <math.h>
#include <string.h>
// R5 0x100ec50c
extern const Scripting::OpcodeInfo g_entityTeleportCommand = {0x7c7, {0x69, 0x66, 0x66, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// R5 0x100ec54c (pooled float literal 100000.0f)
#pragma comment(linker, "/alternatename:?g_entityUnavailableDistance@@3MB=__real@47c35000")
// g_chatBubbleHeightLift moved to gui.cpp
// g_entityRadiansToDegrees -> remoteplayer.cpp, g_entityEulerSign -> model_preview.cpp

// R5 0x1014ffb4..0x10150330
GameEntityCollisionShape g_entityCollisionShapeB = {0};
GameEntityCollisionShape g_entityCollisionShapeA = {0};
static DWORD g_entityPad1[2] = {0};
void* g_entityCollisionEntity = 0;
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify
// 0x000ec554

// 0x0009eb10
void CEntity::GetMatrix(CMatrix* matrix)
{
    if (!m_pEntity || !m_pEntity->matrix)
        return;
    matrix->right.x = m_pEntity->matrix->right.x;
    matrix->right.y = m_pEntity->matrix->right.y;
    matrix->right.z = m_pEntity->matrix->right.z;
    matrix->up.x = m_pEntity->matrix->up.x;
    matrix->up.y = m_pEntity->matrix->up.y;
    matrix->up.z = m_pEntity->matrix->up.z;
    matrix->at.x = m_pEntity->matrix->at.x;
    matrix->at.y = m_pEntity->matrix->at.y;
    matrix->at.z = m_pEntity->matrix->at.z;
    matrix->position.x = m_pEntity->matrix->position.x;
    matrix->position.y = m_pEntity->matrix->position.y;
    matrix->position.z = m_pEntity->matrix->position.z;
}

// 0x0009f040
void CEntity::Teleport(float x, float y, float z)
{
    void* entity = m_pGameEntity;
    if (entity && *(DWORD*)entity != 0x863c40)
    {
        WORD model = *(WORD*)((BYTE*)entity + 0x22);
        if (model == 0x21a || model == 0x219 || model == 0x1c1)
            Scripting::ProcessCommand(&g_entityTeleportCommand, m_nHandle, (double)x, (double)y, (double)z);
        else
        {
            // clang-format off
            __asm {
                mov ecx,entity
                mov edx,[ecx]
                push 0
                push z
                push y
                push x
                call dword ptr [edx+0x38]
            }
            // clang-format on
        }
    }
}

// 0x0009f300
void CEntity::Add()
{
    if (m_pGameEntity && *(DWORD*)m_pGameEntity != 0x863c40 && !*(DWORD*)((BYTE*)m_pGameEntity + 0xb4))
    {
        CVector zero = {0.0f, 0.0f, 0.0f};
        SetSpeed(zero);
        SetTurnSpeed(zero);
        GameWorldAdd(m_pGameEntity);
        CMatrix matrix;
        GetMatrix(&matrix);
        Teleport(matrix.position.x, matrix.position.y, matrix.position.z);
    }
}

// 0x0009f400
void CEntity::Remove()
{
    if (m_pGameEntity && *(DWORD*)m_pGameEntity != 0x863c40 && *(DWORD*)((BYTE*)m_pGameEntity + 0xb4))
        GameWorldRemove(m_pGameEntity);
}

// 0x0009ebc0
void CEntity::SetMatrix(CMatrix matrix)
{
    if (!m_pEntity || !m_pEntity->matrix)
        return;
    m_pEntity->matrix->right.x = matrix.right.x;
    m_pEntity->matrix->right.y = matrix.right.y;
    m_pEntity->matrix->right.z = matrix.right.z;
    m_pEntity->matrix->up.x = matrix.up.x;
    m_pEntity->matrix->up.y = matrix.up.y;
    m_pEntity->matrix->up.z = matrix.up.z;
    m_pEntity->matrix->at.x = matrix.at.x;
    m_pEntity->matrix->at.y = matrix.at.y;
    m_pEntity->matrix->at.z = matrix.at.z;
    m_pEntity->matrix->position.x = matrix.position.x;
    m_pEntity->matrix->position.y = matrix.position.y;
    m_pEntity->matrix->position.z = matrix.position.z;
}

// 0x0009ece0
void CEntity::GetSpeed(CVector* speed)
{
    speed->x = m_pEntity->speed.x;
    speed->y = m_pEntity->speed.y;
    speed->z = m_pEntity->speed.z;
}

// 0x0009ed10
void CEntity::SetSpeed(CVector speed)
{
    m_pEntity->speed.x = speed.x;
    m_pEntity->speed.y = speed.y;
    m_pEntity->speed.z = speed.z;
}

// 0x0009ee30
void CEntity::GetTurnSpeed(CVector* speed)
{
    speed->x = m_pEntity->turnSpeed.x;
    speed->y = m_pEntity->turnSpeed.y;
    speed->z = m_pEntity->turnSpeed.z;
}

// 0x0009ee60
void CEntity::SetTurnSpeed(CVector speed)
{
    m_pEntity->turnSpeed.x = speed.x;
    m_pEntity->turnSpeed.y = speed.y;
    m_pEntity->turnSpeed.z = speed.z;
}

// 0x0009ee90
void CEntity::ApplyTurnSpeed()
{
    void* entity = m_pGameEntity;
    if (!entity)
        return;
    // GTA SA virtual address: ECX thiscall backend.
    // clang-format off
    __asm {
        mov ecx,entity
        mov eax,0x542e20
        call eax
    }
    // clang-format on
}

// GTA returns raw float bits in EAX, not an ST0 float result.
// 0x0009eeb0
float CEntity::GetDistanceFromCentreOfMassToBaseOfModel()
{
    void* entity = m_pGameEntity;
    float distance = 0.0f;
    if (!entity)
        return 0.0f;
    // GTA SA virtual address: result is raw float bits in EAX.
    // clang-format off
    __asm {
        mov ecx,entity
        mov edx,0x536be0
        call edx
        mov distance,eax
    }
    // clang-format on
    return distance;
}

// 0x0009eef0
void CEntity::GetBoundCentre(CVector* centre)
{
    void* entity = m_pGameEntity;
    if (!entity)
        return;
    // GTA SA virtual address: ECX entity, one callee-popped pointer.
    // clang-format off
    __asm {
        push centre
        mov ecx,entity
        mov edx,0x534250
        call edx
    }
    // clang-format on
}

// 0x0009f030
int CEntity::GetModelIndex()
{
    return m_pEntity->model;
}

// 0x0009f3d0
BOOL CEntity::DoesExist()
{
    return m_pGameEntity && *(DWORD*)m_pGameEntity != 0x863c40 && *(DWORD*)((BYTE*)m_pGameEntity + 0xb4) ? TRUE : FALSE;
}

// 0x0009f420
BOOL CEntity::EnforceWorldBoundries(float positiveX, float negativeX, float positiveY, float negativeY)
{
    if (!m_pEntity)
        return FALSE;
    CMatrix matrix;
    CVector speed;
    GetMatrix(&matrix);
    GetSpeed(&speed);
    if (matrix.position.x > positiveX)
    {
        if (speed.x != 0.0f)
        {
            speed.x = -0.2f;
            speed.z = 0.1f;
        }
        SetSpeed(speed);
        matrix.position.z += 0.03999999910593033f;
        SetMatrix(matrix);
        return TRUE;
    }
    else if (matrix.position.x < negativeX)
    {
        if (speed.x != 0.0f)
        {
            speed.x = 0.2f;
            speed.z = 0.1f;
        }
        SetSpeed(speed);
        matrix.position.z += 0.03999999910593033f;
        SetMatrix(matrix);
        return TRUE;
    }
    else if (matrix.position.y > positiveY)
    {
        if (speed.y != 0.0f)
        {
            speed.y = -0.2f;
            speed.z = 0.1f;
        }
        SetSpeed(speed);
        matrix.position.z += 0.03999999910593033f;
        SetMatrix(matrix);
        return TRUE;
    }
    else if (matrix.position.y < negativeY)
    {
        if (speed.y != 0.0f)
        {
            speed.y = 0.2f;
            speed.z = 0.1f;
        }
        SetSpeed(speed);
        matrix.position.z += 0.03999999910593033f;
        SetMatrix(matrix);
        return TRUE;
    }
    return FALSE;
}

// 0x0009f5c0
BOOL CEntity::HasExceededWorldBoundries(float positiveX, float negativeX, float positiveY, float negativeY)
{
    if (!m_pEntity)
        return FALSE;
    CMatrix matrix;
    GetMatrix(&matrix);
    if (matrix.position.x > positiveX)
        return TRUE;
    else if (matrix.position.x < negativeX)
        return TRUE;
    else if (matrix.position.y > positiveY)
        return TRUE;
    else if (matrix.position.y < negativeY)
        return TRUE;
    return FALSE;
}

// 0x0009f660
DWORD CEntity::GetCollisionFlag()
{
    if (!m_pEntity || (DWORD)m_pEntity->vtable == 0x863c40)
        return 1;
    return *(BYTE*)&m_pEntity->flags & 1;
}

// 0x0009f630
void CEntity::SetCollisionFlag(BOOL enabled)
{
    if (m_pEntity && (DWORD)m_pEntity->vtable != 0x863c40)
    {
        if (enabled)
            m_pEntity->flags |= 1;
        else
            m_pEntity->flags &= ~1u;
    }
}

// 0x0009f680
void CEntity::SetCollisionProcessed(BOOL processed)
{
    if (m_pEntity && (DWORD)m_pEntity->vtable != 0x863c40)
    {
        if (processed)
            m_pEntity->flags &= 0x7ffffffd;
        else
            m_pEntity->flags |= 0x80000002;
    }
}

// 0x0009f8f0
void CEntity::GetEulerInverted(float* x, float* y, float* z)
{
    if (m_pGameEntity)
    {
        void* matrix = *(void**)((BYTE*)m_pGameEntity + 0x14);
        if (matrix)
        {
            // GTA SA virtual address: ECX matrix and four callee-popped words.
            // clang-format off
            __asm {
                push 0x15
                push z
                push y
                push x
                mov ecx,matrix
                mov eax,0x59a840
                call eax
            }
            // clang-format on
        }
        // clang-format off
        // Keep the two native x87 multiplies and the store only at the end.
        __asm {
            mov eax,x
            fld dword ptr [eax]
            fmul g_entityRadiansToDegrees
            fmul g_entityEulerSign
            fstp dword ptr [eax]
            mov eax,y
            fld dword ptr [eax]
            fmul g_entityRadiansToDegrees
            fmul g_entityEulerSign
            fstp dword ptr [eax]
            mov eax,z
            fld dword ptr [eax]
            fmul g_entityRadiansToDegrees
            fmul g_entityEulerSign
            fstp dword ptr [eax]
        }
        // clang-format on
    }
}

// 0x0009fa60
DWORD* CEntity::GetRwObject()
{
    if (!m_pEntity)
        return 0;
    return m_pEntity->rwObject;
}

// 0x0009fbb0
void CEntity::DeleteRwObject()
{
    if (m_pEntity && m_pEntity->rwObject)
    {
        void* entity = m_pGameEntity;
        // GTA SA vtable slot8, ECX entity.
        // clang-format off
        __asm {
            mov ecx,entity
            mov eax,[ecx]
            call dword ptr [eax+0x20]
        }
        // clang-format on
    }
}

// 0x0009fce0
bool CEntity::IsIgnored()
{
    if (m_pGameEntity && m_pGameEntity == *(void**)0xb7cd68)
        return true;
    return false;
}

// 0x0009fde0
BOOL CEntity::IsStationary()
{
    if (!DoesExist())
        return FALSE;
    if (m_pEntity->speed.x == 0.0f && m_pEntity->speed.y == 0.0f && m_pEntity->speed.z == 0.0f)
        return TRUE;
    return FALSE;
}

// 0x0009ec80
void CEntity::UpdateRwFrame()
{
    if (m_pEntity && (DWORD)m_pEntity->vtable != 0x863c40)
    {
        void* object = m_pEntity->rwObject;
        CMatrix* matrix = m_pEntity->matrix;
        void* entity = m_pGameEntity;
        if (!entity || !object || !matrix)
            return;
        // GTA SA virtual addresses: matrix copy and backend frame update.
        // clang-format off
        __asm {
            mov edx,object
            mov eax,[edx+4]
            add eax,0x10
            push eax
            mov ecx,matrix
            mov edx,0x59ad70
            call edx
            mov ecx,entity
            mov edx,0x532b00
            call edx
        }
        // clang-format on
    }
}

// clang-format off
// 0x0009fd00
__declspec(naked) void CEntity::ApplyMatrix(CMatrix matrix)
{
    enum {
        Backend = offsetof(CEntity, m_pGameEntity),
        Matrix = offsetof(EntityBackendPrefix, matrix),
        MatrixBytes = sizeof(CMatrix), MatrixWords = sizeof(CMatrix) / sizeof(DWORD),
        FrameBytes = 8, TableLocal = 8, EntityLocal = 4,
        Slot3 = 3 * sizeof(DWORD), Slot2 = 2 * sizeof(DWORD)
    };
    __asm {
        push ebp
        mov ebp,esp
        sub esp,FrameBytes
        push ebx
        mov ebx,ecx
        mov eax,[ebx+Backend]
        test eax,eax
        push esi
        push edi
        jz matrix_done
        mov ecx,[eax+Matrix]
        test ecx,ecx
        jz matrix_done
        mov ecx,eax
        mov edx,[ecx]
        mov [ebp-TableLocal],edx
        mov [ebp-EntityLocal],eax
        mov eax,[ebp-TableLocal]
        mov ecx,[ebp-EntityLocal]
        call dword ptr [eax+Slot3]
        sub esp,MatrixBytes
        mov edi,esp
        mov ecx,MatrixWords
        lea esi,[ebp+8]
        rep movsd
        mov ecx,ebx
        call CEntity::SetMatrix
        mov ecx,ebx
        call CEntity::UpdateRwFrame
        mov eax,[ebp-TableLocal]
        mov ecx,[ebp-EntityLocal]
        call dword ptr [eax+Slot2]
    matrix_done:
        pop edi
        pop esi
        pop ebx
        mov esp,ebp
        pop ebp
        ret MatrixBytes
    }
}
// clang-format on
// 0x0009f2b0
float CEntity::GetDistanceToPoint(float x, float y, float z)
{
    CMatrix matrix;
    GetMatrix(&matrix);
    float dz = matrix.position.z - z;
    float dy = matrix.position.y - y;
    float dx = matrix.position.x - x;
    return (float)sqrt(dx * dx + dy * dy + dz * dz);
}

// 0x0009f780
void CEntity::ClearBackendFlag8()
{
    if (m_pGameEntity)
        *(DWORD*)((BYTE*)m_pGameEntity + 0x40) &= 0xfffffff7;
}

// 0x0009ef50
BOOL CEntity::SetModelIndex(int model)
{
    if (!m_pGameEntity)
        return FALSE;
    BOOL loaded = FALSE;
    int polls = 0;
    if (!g_pGame->IsModelAvailable(model) && !GameGetModelData1c(model))
    {
        g_pGame->RequestModel(model, 2);
        g_pGame->LoadRequestedModels();
        while (!g_pGame->IsModelAvailable(model))
        {
            Sleep(1);
            if (++polls > 200)
            {
                if (g_pChat)
                    g_pChat->AddDebugMessage("Warning: Model %u wouldn't load in time!", model);
                return FALSE;
            }
        }
        loaded = TRUE;
    }
    void* entity = m_pGameEntity;
    // GTA SA virtual slots8/5. Native retains the entity and model through both.
    // clang-format off
    __asm {
        mov esi,entity
        mov edi,model
        mov edx,[esi]
        mov ecx,esi
        call dword ptr [edx+0x20]
        mov eax,[esi]
        mov edx,edi
        push edi
        mov ecx,esi
        mov word ptr [esi+0x22],dx
        call dword ptr [eax+0x14]
    }
    // clang-format on
    return loaded;
}

// GTA SA virtual address: 0x00403EC0; ECX is the opaque GTA entity.
// Native forwards the complete argument word; backend reads its low model WORD.
// 0x000b3d90
void GameChangeBackendEntityModel(void* entity, DWORD model)
{
    // clang-format off
    __asm {
        push model
        mov ecx,entity
        mov edx,0x403ec0
        call edx
    }
    // clang-format on
}
// Caller context/semantic object type is not established; raw first DWORD only.
// R5 address to verify
DWORD __stdcall GameReadBackendDword(const void* backend)
{
    return *(const DWORD*)backend;
}

// Native thiscall; preserve uninitialized GetMatrix outputs and extended ST0.
// 0x0009f0c0
__declspec(naked) float CEntity::GetDistanceToLocalPlayer()
{
    // clang-format off
    __asm {
        sub esp,0x80
        push esi
        mov esi,ecx
        mov ecx,dword ptr g_pGame
        push edi
        call CGame::GetPlayerPed
        mov edi,eax
        test edi,edi
        jnz branch_1009ef2a
        fld float ptr g_entityUnavailableDistance
        pop edi
        pop esi
        add esp,0x80
        ret
    branch_1009ef2a:
        lea eax,[esp + 0x48]
        push eax
        mov ecx,esi
        call CEntity::GetMatrix
        mov eax,g_pNetGame
        test eax,eax
        jz branch_1009ef7f
        mov ecx,dword ptr [eax + 0x3de]
        mov edx,dword ptr [ecx + 0x4]
        mov eax,dword ptr [edx + 0x26]
        test eax,eax
        jz branch_1009ef78
        mov ecx,dword ptr [eax + 0x108]
        test ecx,ecx
        jnz branch_1009ef63
        mov ecx,dword ptr [eax + 0x1d0]
        test ecx,ecx
        jz branch_1009ef78
    branch_1009ef63:
        mov ecx,dword ptr g_pGame
        mov ecx,dword ptr [ecx + 0x4]
        lea eax,[esp + 0x8]
        push eax
        call CCamera::GetMatrix
        jmp branch_1009ef8b
    branch_1009ef78:
        lea edx,[esp + 0x8]
        push edx
        jmp branch_1009ef84
    branch_1009ef7f:
        lea eax,[esp + 0x8]
        push eax
    branch_1009ef84:
        mov ecx,edi
        call CEntity::GetMatrix
    branch_1009ef8b:
        fld float ptr [esp + 0x80]
        pop edi
        fsub float ptr [esp + 0x3c]
        pop esi
        fld float ptr [esp + 0x74]
        fsub float ptr [esp + 0x34]
        fld float ptr [esp + 0x70]
        fsub float ptr [esp + 0x30]
        fld st(0)
        fmul st(0),st(1)
        fld st(2)
        fmul st(0),st(3)
        faddp st(1),st(0)
        fld st(3)
        fmul st(0),st(4)
        faddp st(1),st(0)
        fsqrt
        fstp st(3)
        fstp st(0)
        fstp st(0)
        add esp,0x80
        ret
    }
    // clang-format on
}

// Native thiscall; preserve uninitialized GetMatrix outputs and extended ST0.
// 0x0009f190
float CEntity::GetDistanceToCamera()
{
    if (!m_pEntity || (DWORD)m_pEntity->vtable == 0x863c40)
        return 100000.0f;
    CMatrix matrix;
    GetMatrix(&matrix);
    // GTA SA camera position; native reads Z, Y, X.
    float z = matrix.position.z - *(const float*)0xb6f9d4;
    float y = matrix.position.y - *(const float*)0xb6f9d0;
    float x = matrix.position.x - *(const float*)0xb6f9cc;
    return (float)sqrt(x * x + y * y + z * z);
}

// Native thiscall; preserve uninitialized GetMatrix outputs and extended ST0.
// 0x0009f1f0
__declspec(naked) float CEntity::GetDistanceToLocalPlayerNoHeight()
{
    // clang-format off
    __asm {
        sub esp,0x80
        push esi
        mov esi,ecx
        mov ecx,dword ptr g_pGame
        push edi
        call CGame::GetPlayerPed
        mov edi,eax
        test edi,edi
        jnz branch_1009f05a
        fld float ptr g_entityUnavailableDistance
        pop edi
        pop esi
        add esp,0x80
        ret
    branch_1009f05a:
        lea eax,[esp + 0x48]
        push eax
        mov ecx,esi
        call CEntity::GetMatrix
        mov eax,g_pNetGame
        test eax,eax
        jz branch_1009f0af
        mov ecx,dword ptr [eax + 0x3de]
        mov edx,dword ptr [ecx + 0x4]
        mov eax,dword ptr [edx + 0x26]
        test eax,eax
        jz branch_1009f0a8
        mov ecx,dword ptr [eax + 0x108]
        test ecx,ecx
        jnz branch_1009f093
        mov ecx,dword ptr [eax + 0x1d0]
        test ecx,ecx
        jz branch_1009f0a8
    branch_1009f093:
        mov ecx,dword ptr g_pGame
        mov ecx,dword ptr [ecx + 0x4]
        lea eax,[esp + 0x8]
        push eax
        call CCamera::GetMatrix
        jmp branch_1009f0bb
    branch_1009f0a8:
        lea edx,[esp + 0x8]
        push edx
        jmp branch_1009f0b4
    branch_1009f0af:
        lea eax,[esp + 0x8]
        push eax
    branch_1009f0b4:
        mov ecx,edi
        call CEntity::GetMatrix
    branch_1009f0bb:
        fld float ptr [esp + 0x7c]
        pop edi
        fsub float ptr [esp + 0x38]
        pop esi
        fld float ptr [esp + 0x70]
        fsub float ptr [esp + 0x30]
        fld st(0)
        fmul st(0),st(1)
        fld st(2)
        fmul st(0),st(3)
        faddp st(1),st(0)
        fsqrt
        fstp st(2)
        fstp st(0)
        add esp,0x80
        ret
    }
    // clang-format on
}

// 0x0009f720
void CEntity::SetBackendHighFlag()
{
    DWORD* backend = (DWORD*)m_pGameEntity;
    if (backend && *backend != 0x863c40)
        backend[7] |= 0x80000000;
}

// GTA vtable slot 10 (+28), ProcessControl. Native does not check backend.
// 0x0009fbe0
void CEntity::ProcessControl()
{
    DWORD vtable = m_pEntity->vtable;
    void* entity = m_pGameEntity;
    // GTA SA vtable slot10; no null check in native.
    // clang-format off
    __asm {
        mov eax,vtable
        mov ecx,entity
        call dword ptr [eax+0x28]
    }
    // clang-format on
}

// GTA callees use their original ECX/stack ABI.
// 0x0009ef20
void CEntity::GetBackendBoundRect(DWORD argument)
{
    void* entity = m_pGameEntity;
    if (!entity)
        return;
    // clang-format off
    // GTA SA virtual address: 0x00534120; ECX=entity, one callee-popped word.
    __asm {
        push argument
        mov ecx,entity
        mov edx,0x534120
        call edx
    }
    // clang-format on
}

// GTA callees use their original ECX/stack ABI.
// 0x0009f790
void CEntity::SetRenderClumpAlpha(DWORD argument)
{
    if (!m_pEntity || !m_pEntity->rwObject || (DWORD)m_pEntity->vtable == 0x863c40)
        return;
    void* entity = m_pGameEntity;
    // GTA SA virtual addresses: 0x00863C40 sentinel; 0x00732B00 cdecl backend.
    // Native reloads the render pointer after its presence/sentinel checks.
    // clang-format off
    __asm {
        mov eax,entity
        mov edx,[eax+0x18]
        push argument
        push edx
        mov eax,0x732b00
        call eax
        pop edx
        pop edx
    }
    // clang-format on
}

// GTA callees use their original ECX/stack ABI.
// 0x0009f9d0
void CEntity::ApplyBackendTurnForce(DWORD a1, DWORD a2, DWORD a3, DWORD a4, DWORD a5, DWORD a6)
{
    void* entity = m_pGameEntity;
    if (!entity)
        return;
    // clang-format off
    // GTA SA virtual address: 0x00542A50; six raw words, callee pops 24 bytes.
    __asm {
        push a6
        push a5
        push a4
        push a3
        push a2
        push a1
        mov eax,0x542a50
        mov ecx,entity
        call eax
    }
    // clang-format on
}

// GTA callees use their original ECX/stack ABI.
// 0x0009fa00
void CEntity::AddVehicleAudioEvent(DWORD argument)
{
    void* entity = m_pGameEntity;
    if (!entity)
        return;
    // GTA SA virtual address: ECX subobject, two callee-popped words.
    // clang-format off
    __asm {
        push 0
        push argument
        mov edx,entity
        lea ecx,[edx+0x138]
        mov edx,0x4f6420
        call edx
    }
    // clang-format on
}

// GTA callees use their original ECX/stack ABI.
// clang-format off
// 0x0009fb20
__declspec(naked) void CEntity::RenderForModelPreview()
{
    enum {
        Backend = offsetof(CEntity, m_pGameEntity),
        RwObject = offsetof(EntityBackendPrefix, rwObject),
        Model = offsetof(EntityBackendPrefix, model),
        FrameBytes = 12, TableLocal = 12, RenderLocal = 8, EntityLocal = 4,
        Slot17 = 17 * sizeof(DWORD), FirstVehicle = 400, LastVehicle = 611,
        Backend733160 = 0x733160, Backend553260 = 0x553260
    };
    // Preserve the native unsigned model range checks and captured pointers across GTA calls.
    __asm {
        push ebp
        mov ebp,esp
        sub esp,FrameBytes
        push esi
        mov esi,ecx
        mov eax,[esi+Backend]
        mov ecx,[eax]
        mov [ebp-TableLocal],ecx
        mov ecx,eax
        test ecx,ecx
        push edi
        mov [ebp-EntityLocal],ecx
        jnz render_have_backend
        xor edi,edi
        jmp render_have_object
    render_have_backend:
        mov edi,[eax+RwObject]
    render_have_object:
        mov ax,[eax+Model]
        cmp ax,FirstVehicle
        mov [ebp-RenderLocal],edi
        jb render_prepare
        cmp ax,LastVehicle
        ja render_prepare
        test edi,edi
        jz render_prepare
        push dword ptr [ebp-RenderLocal]
        mov edx,Backend733160
        call edx
        pop edx
    render_prepare:
        mov eax,[ebp-TableLocal]
        mov ecx,[ebp-EntityLocal]
        call dword ptr [eax+Slot17]
        mov edx,[esi+Backend]
        mov ax,[edx+Model]
        cmp ax,FirstVehicle
        jb render_other_model
        cmp ax,LastVehicle
        ja render_other_model
        test edi,edi
        jz render_done
        push dword ptr [ebp-EntityLocal]
        mov edx,Backend553260
        call edx
        pop edx
        pop edi
        pop esi
        mov esp,ebp
        pop ebp
        ret
    render_other_model:
        test edi,edi
        jz render_done
        push dword ptr [ebp-EntityLocal]
        mov edx,Backend553260
        call edx
        pop edx
    render_done:
        pop edi
        pop esi
        mov esp,ebp
        pop ebp
        ret
    }
}
// clang-format on

// GTA callees use their original ECX/stack ABI.
// 0x0009fd60
void CEntity::ApplyLinearSpeed()
{
    if (m_pEntity)
    {
        // GTA SA timestep VA. Capture before GetMatrix, as in native.
        float timeStep = *(const float*)0xb7cb5c;
        CMatrix matrix;
        GetMatrix(&matrix);
        matrix.position.x += timeStep * m_pEntity->speed.x;
        matrix.position.y += timeStep * m_pEntity->speed.y;
        matrix.position.z += timeStep * m_pEntity->speed.z;
        ApplyMatrix(matrix);
    }
}

// R5 address to verify

// R5 address to verify
__declspec(naked) bool CEntity::TestCollisionShapes(const GameEntityCollisionShape* first, const GameEntityCollisionShape* second, BYTE mode)
{
    // clang-format off
    __asm {
        push esi
        mov esi,ecx
        mov eax,dword ptr [esi + 0x40]
        test eax,eax
        jz branch_1009fb0e
        cmp dword ptr [eax],0x863c40
        jz branch_1009fb0e
        movzx eax,word ptr [eax + 0x22]
        push eax
        call GameGetModelCollisionRadius
        fcomp float ptr g_objectScaleLowerBound
        add esp,0x4
        fnstsw ax
        test ah,0x41
        jnp branch_1009fb0e
        mov ecx,dword ptr [esp + 0x8]
        mov edx,dword ptr [ecx]
        mov dword ptr g_entityCollisionShapeA,edx
        mov eax,dword ptr [ecx + 0x4]
        mov [g_entityCollisionShapeA+4],eax
        mov edx,dword ptr [ecx + 0x8]
        mov dword ptr [g_entityCollisionShapeA+8],edx
        mov eax,dword ptr [ecx + 0xc]
        mov edx,dword ptr [esp + 0xc]
        mov [g_entityCollisionShapeA+12],eax
        mov ecx,dword ptr [ecx + 0x10]
        mov dword ptr [g_entityCollisionShapeA+16],ecx
        mov eax,dword ptr [edx]
        mov g_entityCollisionShapeB,eax
        mov ecx,dword ptr [edx + 0x4]
        mov dword ptr [g_entityCollisionShapeB+4],ecx
        mov eax,dword ptr [edx + 0x8]
        mov [g_entityCollisionShapeB+8],eax
        mov ecx,dword ptr [edx + 0xc]
        mov al,byte ptr [esp + 0x10]
        test al,al
        mov dword ptr [g_entityCollisionShapeB+12],ecx
        mov edx,dword ptr [edx + 0x10]
        mov dword ptr [g_entityCollisionShapeB+16],edx
        mov esi,dword ptr [esi + 0x40]
        push esi
        push offset g_entityCollisionShapeB
        mov dword ptr g_entityCollisionEntity,esi
        push offset g_entityCollisionShapeA
        jz branch_1009faff
        call GameEntityCollisionQueryDirect
        test al,al
        jz branch_1009fb0e
        mov al,0x1
        pop esi
        ret 0xc
    branch_1009faff:
        call GameEntityCollisionQueryScoped
        test al,al
        jz branch_1009fb0e
        mov al,0x1
        pop esi
        ret 0xc
    branch_1009fb0e:
        xor al,al
        pop esi
        ret 0xc
    }
    // clang-format on
}

// 0x000b6360
__declspec(naked) float __cdecl GameGetModelCollisionRadius(int model)
{
    // clang-format off
    __asm {
        sub esp,0x8
        push esi
        mov esi,dword ptr [esp + 0x10]
        push esi
        call GameGetModelInfo
        test eax,eax
        jz branch_100b5ed7
        push esi
        call GameGetModelInfo
        mov dword ptr [esp + 0x8],eax
        mov dword ptr [esp + 0x4],0x0
        mov eax,dword ptr [esp + 0x8]
        mov edx,dword ptr [eax + 0x14]
        mov dword ptr [esp + 0x4],edx
        mov eax,dword ptr [esp + 0x4]
        test eax,eax
        jnz branch_100b5ee2
    branch_100b5ed7:
        fld float ptr g_objectScaleLowerBound
        pop esi
        add esp,0x8
        ret
    branch_100b5ee2:
        fld float ptr [eax + 0x24]
        pop esi
        add esp,0x8
        ret
    }
    // clang-format on
}

// 0x000b6530
__declspec(naked) bool __stdcall GameEntityCollisionQueryDirect(const GameEntityCollisionShape* first, const GameEntityCollisionShape* second, void* entity)
{
    // clang-format off
    __asm {
        mov eax,dword ptr [esp + 0xc]
        mov ecx,dword ptr [esp + 0x8]
        mov edx,dword ptr [esp + 0x4]
        push eax
        push ecx
        push edx
        call dword ptr g_entityCollisionBackend
        add esp,0xc
        ret 0xc
    }
    // clang-format on
}

// 0x000b6550
__declspec(naked) bool __stdcall GameEntityCollisionQueryScoped(const GameEntityCollisionShape* first, const GameEntityCollisionShape* second, void* entity)
{
    // clang-format off
    __asm {
        mov eax,g_entityCollisionContextSlot
        mov ecx,dword ptr [eax]
        mov edx,dword ptr [esp + 0xc]
        mov dword ptr g_entityCollisionSavedContext,ecx
        mov ecx,dword ptr [esp + 0x4]
        mov dword ptr [eax],offset g_entityCollisionScratch
        mov eax,dword ptr [esp + 0x8]
        push edx
        push eax
        push ecx
        call dword ptr g_entityCollisionBackend
        mov edx,dword ptr g_entityCollisionSavedContext
        mov g_entityCollisionResult,al
        mov eax,g_entityCollisionContextSlot
        mov dword ptr [eax],edx
        mov al,g_entityCollisionResult
        add esp,0xc
        ret 0xc
    }
    // clang-format on
}

// GTA SA virtual address: 0x00411E70; exactly two cdecl arguments.
// 0x000b65a0
BOOL GameTestCollisionSpheres(const GameCollisionSphere* first, const GameCollisionSphere* second)
{
    BOOL intersects = FALSE;
    // clang-format off
    __asm {
        push second
        push first
        mov edx,0x411e70
        call edx
        mov intersects,eax
        pop edx
        pop edx
    }
    // clang-format on
    return intersects;
}

// GTA SA virtual address: 0x00410CE0; exact query semantics remain unresolved.
// Native forwards the input pointer plus a literal zero and returns raw AL.
// 0x000b47f0
BYTE GameHasCollisionLoaded(const void* data)
{
    BYTE loaded = 0;
    // clang-format off
    __asm {
        push 0
        push data
        mov edx,0x410ce0
        call edx
        mov loaded,al
        pop edx
        pop edx
    }
    // clang-format on
    return loaded;
}

// GTA SA virtual address: 0x0056BA00. Native is a transparent tail bridge:
// preserve caller argument copies and the backend's raw AL return.
// 0x000b3b10
__declspec(naked) BYTE GameProcessLineOfSightRaw(const CVector* origin, const CVector* target, void* colPoint, void** entity, DWORD buildings, DWORD vehicles, DWORD peds,
                                                 DWORD objects, DWORD dummies, DWORD seeThrough, DWORD cameraIgnore, DWORD shootThrough)
{
    // clang-format off
    __asm {
        mov eax,0x56ba00
        jmp eax
    }
    // clang-format on
}

// R5 address to verify
void CEntity::SetStaticWaitingForCollision(BOOL enabled)
{
    if (!m_pGameEntity || *(DWORD*)m_pGameEntity == 0x863c40)
        return;
    if (enabled)
        *(DWORD*)((BYTE*)m_pGameEntity + 0x1c) |= 0x40000;
    else
    {
        *(DWORD*)((BYTE*)m_pGameEntity + 0x1c) &= ~0x40000u;
        Add();
    }
}

// R5 address to verify
void CEntity::DisableStreamingAndDeletion()
{
    if (m_pGameEntity && *(DWORD*)m_pGameEntity != 0x863c40)
        *(DWORD*)((BYTE*)m_pGameEntity + 0x1c) |= 0x80400;
}

// R5 address to verify
void CEntity::SetSpeedApplicationEnabled(BOOL clear)
{
    if (!m_pEntity || (DWORD)m_pEntity->vtable == 0x863c40)
        return;
    DWORD entity = (DWORD)m_pEntity;
    // Tests bit 13 of the physical flags.
    // clang-format off
    if (!clear)
    {
        __asm mov edx,entity
        __asm mov eax,[edx+0x40]
        __asm or ah,0x20
        __asm mov [edx+0x40],eax
    }
    else
    {
        __asm mov edx,entity
        __asm mov eax,[edx+0x40]
        __asm and ah,0xdf
        __asm mov [edx+0x40],eax
    }
    // clang-format on
}

// R5 address to verify
DWORD CEntity::GetRwObjectWord38()
{
    void* backend = m_pGameEntity;
    if (!backend)
        return 0;
    BYTE* object = *(BYTE**)((BYTE*)backend + 0x18);
    if (!object || *(DWORD*)backend == 0x863c40)
        return 0;
    return *(DWORD*)(object + 0x38);
}

// R5 address to verify
void CEntity::GetRwMatrixAngles(float* x, float* y, float* z)
{
    if (!m_pGameEntity)
        return;
    CMatrix* matrix = *(CMatrix**)((BYTE*)m_pGameEntity + 0x14);
    if (!matrix)
        return;
    float angle = 0;
    GameQueryRwMatrixAngle(matrix, 0, &angle);
    *x = angle;
    GameQueryRwMatrixAngle(matrix, 1, &angle);
    *y = angle;
    GameQueryRwMatrixAngle(matrix, 2, &angle);
    *z = angle;
}

// R5 address to verify
int CEntity::GetModelAtomicCount()
{
    if (m_pEntity)
    {
        DWORD clump = GameGetModelData1c(m_pEntity->model);
        if (clump)
            return GameRwCountClumpAtomics((void*)clump);
    }
    return -1;
}

// Native x87 precision/spill boundaries and repeated backend loads are significant.
// History moves from last toward first in place: overlapping copies deliberately cascade.
// R5 address to verify
__declspec(naked) void CEntity::SetAveragedSpeed(CVector speed)
{
    // clang-format off
    __asm {
        push esi
        lea esi, [ecx + 0x28]
        push edi
        mov eax, esi
        mov edx, 4
        align 16
    native_0009eb90:
        mov edi, dword ptr [eax + 0xc]
        mov dword ptr [eax], edi
        mov edi, dword ptr [eax + 0x10]
        mov dword ptr [eax + 4], edi
        mov edi, dword ptr [eax + 0x14]
        mov dword ptr [eax + 8], edi
        sub eax, 0xc
        dec edx
        jne native_0009eb90
        mov eax, dword ptr [esp + 0xc]
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [ecx + 0x34], eax
        mov eax, dword ptr [esp + 0x14]
        mov dword ptr [ecx + 0x3c], eax
        mov dword ptr [ecx + 0x38], edx
        fld dword ptr [ecx + 4]
        fld dword ptr [ecx + 8]
        mov edx, dword ptr [ecx + 0xc]
        fxch st(1)
        mov dword ptr [esp + 0x14], edx
        fadd dword ptr [ecx + 0x10]
        mov eax, dword ptr [ecx + 0x40]
        pop edi
        fstp dword ptr [esp + 8]
        fadd dword ptr [ecx + 0x14]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [ecx + 0x18]
        fld dword ptr [esp + 8]
        fadd dword ptr [ecx + 0x1c]
        fstp dword ptr [esp + 8]
        fxch st(1)
        fadd dword ptr [ecx + 0x20]
        fstp dword ptr [esp + 0xc]
        fadd dword ptr [ecx + 0x24]
        fld dword ptr [esp + 8]
        fadd dword ptr [esi]
        pop esi
        fld dword ptr [esp + 8]
        fadd dword ptr [ecx + 0x2c]
        fstp dword ptr [esp + 8]
        fxch st(1)
        fadd dword ptr [ecx + 0x30]
        fstp dword ptr [esp + 0xc]
        fadd dword ptr [ecx + 0x34]
        fld dword ptr [esp + 8]
        fadd dword ptr [ecx + 0x38]
        fstp dword ptr [esp + 8]
        fld dword ptr [esp + 0xc]
        fadd dword ptr [ecx + 0x3c]
        fstp dword ptr [esp + 0xc]
        fmul g_chatBubbleHeightLift
        fld dword ptr [esp + 8]
        fmul g_chatBubbleHeightLift
        fld dword ptr [esp + 0xc]
        fmul g_chatBubbleHeightLift
        fstp dword ptr [esp + 0xc]
        fxch st(1)
        fstp dword ptr [eax + 0x44]
        mov edx, dword ptr [ecx + 0x40]
        fstp dword ptr [edx + 0x48]
        mov eax, dword ptr [ecx + 0x40]
        mov ecx, dword ptr [esp + 0xc]
        mov dword ptr [eax + 0x4c], ecx
        ret 0xc
    }
    // clang-format on
}

// 0x0009f7f0
void CEntity::SetEulerRotation(float x, float y, float z)
{
    x *= 0.01745329238474369f;
    y *= 0.01745329238474369f;
    z *= 0.01745329238474369f;
    float cx = (float)cos(x), sx = (float)sin(x);
    float cy = (float)cos(y), sy = (float)sin(y);
    float cz = (float)cos(z), sz = (float)sin(z);
    float sxsz = sx * sz, sxcz = sx * cz;
    m_pEntity->matrix->right.x = cz * cy - sxsz * sy;
    m_pEntity->matrix->right.y = sxcz * sy + sz * cy;
    m_pEntity->matrix->right.z = -(sy * cx);
    m_pEntity->matrix->up.x = -(sz * cx);
    m_pEntity->matrix->up.y = cz * cx;
    m_pEntity->matrix->up.z = sx;
    m_pEntity->matrix->at.x = sxsz * cy + cz * sy;
    m_pEntity->matrix->at.y = sz * sy - sxcz * cy;
    m_pEntity->matrix->at.z = cy * cx;
}

// Does not use incoming ECX.
// GTA SA virtual addresses: 0x00733160 and 0x00553260.
// 0x0009fa70
void __cdecl GameDetachBackendRwObject(void* entity, void* object)
{
    if (!entity || !object)
        return;
    __try
    {
        void* backend;
        BYTE* vtable = *(BYTE**)entity;
        backend = entity;
        if (*(WORD*)((BYTE*)backend + 0x22) >= (WORD)400 &&
            *(WORD*)((BYTE*)backend + 0x22) <= (WORD)611)
        {
            // clang-format off
            __asm {
                push object
                mov edx,0x733160
                call edx
                pop edx
            }
            // clang-format on
        }
        // clang-format off
        __asm {
            mov eax,vtable
            mov ecx,backend
            call dword ptr [eax+0x44]
            mov eax,vtable
            mov ecx,backend
            call dword ptr [eax+0x48]
            push backend
            mov edx,0x553260
            call edx
            pop edx
        }
        // clang-format on
    }
    __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s113"))
    {}
}
