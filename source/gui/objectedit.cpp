#include "gui/objectedit.h"

#include "d3dhook/IDirect3DDevice9Hook.h"
#include "filehooks.h"
#include "game/entity.h"
#include "game/object.h"
#include "game/playerped.h"
#include "game/quaternion.h"
#include "game/util.h"
#include "gui/cmdwindow.h"
#include "gui/gui.h"
#include "main.h"
#include "net/netgame.h"

#include <BitStream.h>
#include <RakClientInterface.h>

#include <math.h>
#include <string.h>
// 0x000e871c
// 0x000e6304
// 0x000ea318
// 0x000ea314
// 0x000e6310
// 0x000e6280
// 0x000e5810
// 0x000e6284
// 0x000e635c
// 0x000e58e0
// R5 address to verify
// R5 address to verify
// 0x000ea2e8
// 0x000ea31c
// R5 address to verify

// R5 address to verify
// 0x000e5ea0
// 0x000e5ea4

// R5 address to verify
WORD CObjectEdit::GetObjectId()
{
    return objectId;
}

#define GetObjectEditNetGame() ((CNetGame*)g_pNetGame)
#define GetObjectEditPool(game) ((game)->pools->objects)

// 0x00073550
BOOL CObjectEdit::MsgProc(UINT message, WPARAM, LPARAM)
{
    BYTE* state = (BYTE*)this;
    if (!editing)
        return FALSE;
    if (message == WM_LBUTTONDOWN)
    {
        if (state[0xa3])
            return FALSE;
        DWORD type = hoveredControl;
        if (type == 0xffffffff)
            return FALSE;
        if (type == 0 || type == 1 || type == 2)
        {
            state[0xa3] = 1;
            GetCursorPos((POINT*)(state + 0xa7));
            GetCursorPos((POINT*)(state + 0xaf));
            ScreenToClient((*(HWND*)0x00c97c1c), (POINT*)(state + 0xaf));
            SetCapture((*(HWND*)0x00c97c1c));
            ((int(WINAPI*)(BOOL))g_archiveRealShowCursor)(FALSE);
            ClipCursor(0);
            CEntity* object = GetObjectEditPool(GetObjectEditNetGame())->Get(objectId);
            if (object)
                object->GetMatrix((CMatrix*)(state + 0xc3));
            return TRUE;
        }
    }
    else if (message == WM_LBUTTONUP)
    {
        if (state[0xa3])
        {
            state[0xa3] = 0;
            ReleaseCapture();
            ((int(WINAPI*)(BOOL))g_archiveRealShowCursor)(TRUE);
            POINT point;
            if (hoveredControl == 0)
                point = *(POINT*)(state + 8);
            else if (hoveredControl == 1)
                point = *(POINT*)(state + 0x18);
            else if (hoveredControl == 2)
                point = *(POINT*)(state + 0x28);
            else
                point = *(POINT*)(state + 0xaf);
            ClientToScreen((*(HWND*)0x00c97c1c), &point);
            SetCursorPos(point.x, point.y);
            TryChangeProcessType();
            return TRUE;
        }
        if (hoveredControl == 3)
        {
            SetEditMode(0);
            return TRUE;
        }
        if (hoveredControl == 4)
        {
            SetEditMode(1);
            return TRUE;
        }
        if (hoveredControl == 5)
        {
            SetEditMode(2);
            return TRUE;
        }
        if (hoveredControl == 10)
        {
            Disable(TRUE);
            return TRUE;
        }
    }
    else if (message == WM_MOUSEMOVE && state[0xa3])
    {
        ProcessMouseMove();
        return TRUE;
    }
    return FALSE;
}

// 0x000720a0
void CObjectEdit::TryChangeProcessType()
{
    POINT point;
    GetCursorPos(&point);
    ScreenToClient((*(HWND*)0x00c97c1c), &point);
    if (!controlsVisible)
    {
        hoveredControl = 0xffffffff;
        return;
    }
    if (!g_pGame->m_nCursorMode)
    {
        hoveredControl = 0xffffffff;
        return;
    }
    BYTE* state = (BYTE*)this;
    if (PtInRect((RECT*)(state + 0x8), point))
        hoveredControl = 0;
    else if (PtInRect((RECT*)(state + 0x18), point))
        hoveredControl = 1;
    else if (PtInRect((RECT*)(state + 0x28), point))
        hoveredControl = 2;
    else if (PtInRect((RECT*)(state + 0x38), point))
        hoveredControl = 3;
    else if (PtInRect((RECT*)(state + 0x48), point))
        hoveredControl = 4;
    else if (PtInRect((RECT*)(state + 0x58), point))
        hoveredControl = 5;
    else if (PtInRect((RECT*)(state + 0x68), point))
        hoveredControl = 10;
    else
        hoveredControl = 0xffffffff;
}

// 0x000721f0
void CObjectEdit::SetEditMode(int mode)
{
    if (editTarget == 1 && mode == 2)
        mode = 0;
    editMode = mode;
}

// 0x000723c0
void CObjectEdit::ResetMousePos()
{
    RECT rect;
    GetClientRect((*(HWND*)0x00c97c1c), &rect);
    int x = (LONG)((DWORD)rect.right - (DWORD)rect.left) / 2, y = (LONG)((DWORD)rect.bottom - (DWORD)rect.top) / 2;
    BYTE* state = (BYTE*)this;
    *(int*)(state + 0xa7) = x;
    *(int*)(state + 0xab) = y;
    SetCursorPos(x, y);
}

// 0x00073460
void CObjectEdit::ApplyChanges(int axis, float difference)
{
    if (editTarget == 1)
        ApplyObjectChanges(axis, difference);
    else if (editTarget == 2)
        ApplyAttachedChanges(axis, difference);
}

// 0x00073480
void CObjectEdit::ProcessMouseMove()
{
    POINT point;
    DWORD vertical = 0;
    GetCursorPos(&point);
    BYTE* state = (BYTE*)this;
    int axis = (int)hoveredControl;
    BYTE reverse = 0;
    if (axis == 0)
    {
        reverse = state[0xa4];
        vertical = *(DWORD*)(state + 0xb7);
    }
    else if (axis == 1)
    {
        reverse = state[0xa5];
        vertical = *(DWORD*)(state + 0xbb);
    }
    else if (axis == 2)
    {
        reverse = state[0xa6];
        vertical = *(DWORD*)(state + 0xbf);
    }
    int delta;
    if (editMode == 1)
    {
        if (vertical)
            goto horizontal;
    }
    else if (!vertical)
        goto horizontal;
    if (reverse)
        delta = *(int*)(state + 0xab) - point.y;
    else
        delta = point.y - *(int*)(state + 0xab);
    goto apply;
horizontal:
    if (reverse)
        delta = *(int*)(state + 0xa7) - point.x;
    else
        delta = point.x - *(int*)(state + 0xa7);
apply:
    if (delta)
    {
        ApplyChanges(axis, (float)delta * 0.01f);
        ResetMousePos();
    }
}

// 0x00073210
void CObjectEdit::ApplyObjectChanges(int axis, float difference)
{
    float x, y, z;
    CVector position = {0, 0, 0};
    CVector delta = {0, 0, 0};
    BYTE* pool = (BYTE*)GetObjectEditPool(GetObjectEditNetGame());
    WORD id = objectId;
    if (id > 1000 || !*(DWORD*)(pool + 4 + id * 4))
        return;
    CObject* object = *(CObject**)(pool + 0xfa4 + id * 4);
    if (!object)
        return;
    object->GetEulerInverted(&x, &y, &z);
    object->ClearBackendFlag8();
    CMatrix matrix;
    memcpy(&matrix, (BYTE*)this + 0xc3, 64);
    position = matrix.position;
#define APPLY_OBJECT_AXIS(axis, component) \
    if (editMode == 0) \
    { \
        delta.component = difference; \
        GameTransformPoint(&position, &matrix, &delta); \
        matrix.position = position; \
        object->Move(position.x, position.y, position.z, 1.0f, -1000.0f, -1000.0f, -1000.0f); \
    } \
    else if (editMode == 1) \
    { \
        float* angle = (float*)(objectRotation + (axis) * 4); \
        *angle = GameNormalizeAngle(difference * 10.0f + *angle); \
        object->SetRotation((CVector*)(objectRotation)); \
    }
    if (axis == 0)
    {
        APPLY_OBJECT_AXIS(0, x)
    }
    else if (axis == 1)
    {
        APPLY_OBJECT_AXIS(1, y)
    }
    else if (axis == 2)
    {
        APPLY_OBJECT_AXIS(2, z)
    }
#undef APPLY_OBJECT_AXIS
    SendEditEndNotification(2);
    memcpy((BYTE*)this + 0xc3, &matrix, 64);
}
// Written out per axis in the original (no out-of-line template copies exist in R5).
#define APPLY_ATTACHED_AXIS(axis, record, mode, difference) \
    if ((mode) == 0) \
    { \
        float* value = (float*)((record) + 8 + (axis) * 4); \
        *value = (difference) * 0.1f + *value; \
    } \
    else if ((mode) == 1) \
    { \
        float* value = (float*)((record) + 0x14 + (axis) * 4); \
        *value = GameNormalizeAngle((difference) * 10.0f + *value); \
    } \
    else if ((mode) == 2) \
    { \
        float* value = (float*)((record) + 0x20 + (axis) * 4); \
        *value = (difference) * 0.1f + *value; \
        if (*value < g_objectScaleLowerBound) \
            *value = 0; \
    }

// 0x00072210
void CObjectEdit::ApplyAttachedChanges(int axis, float difference)
{
    int slot = attachedObjectSlot;
    CPed* ped = g_pGame->GetPlayerPed();
    if (slot < 0 || slot >= 10 || !ped->m_accessoryOccupied[slot])
        return;
    BYTE* record = (BYTE*)&ped->m_accessoryInfo[slot];
    if (!record)
        return;
    if (axis == 0)
    {
        DWORD mode = editMode;
        const volatile float& diff = difference;
        APPLY_ATTACHED_AXIS(0, record, mode, diff)
    }
    else if (axis == 1)
    {
        DWORD mode = editMode;
        const volatile float& diff = difference;
        APPLY_ATTACHED_AXIS(1, record, mode, diff)
    }
    else if (axis == 2)
    {
        DWORD mode = editMode;
        const volatile float& diff = difference;
        APPLY_ATTACHED_AXIS(2, record, mode, diff)
    }
}

// 0x00071b60
CObjectEdit::CObjectEdit(IDirect3DDevice9* value)
{
    device = value;
    editMode = 0;
    hoveredControl = 0xffffffff;
    editing = 0;
    controlsVisible = 0;
    editTarget = 0;
    flags[1] = 0;
    flags[2] = 0;
    flags[3] = 0;
    flags[4] = 0;
    flags[0] = 0;
    objectId = 0xffff;
    lastTick = GetTickCount();
    D3DXCreateLine(value, &line);
    D3DXCreateFontA(value, 22, 0, 400, 1, FALSE, SYMBOL_CHARSET, 0, 0, 0, "SAMPAUX3", &smallFont);
    D3DXCreateFontA(value, 28, 0, 400, 1, FALSE, SYMBOL_CHARSET, 0, 0, 0, "SAMPAUX3", &largeFont);
}

// 0x00071c20
float CObjectEdit::WorldToScreen(const CVector* position, float* screen)
{
    CVector point;
    memcpy(&point, position, 12);
    D3DVIEWPORT9 viewport;
    device->GetViewport(&viewport);
    D3DXMATRIX identity;
    D3DXMatrixIdentity(&identity);
    D3DXVECTOR3 projected;
    D3DXVec3Project(&projected, (const D3DXVECTOR3*)&point, &viewport, (const D3DXMATRIX*)&g_deviceProjectionMatrix, (const D3DXMATRIX*)&g_deviceViewMatrix, &identity);
    screen[0] = projected.x;
    memcpy(&screen[1], &projected.y, sizeof(float));
    return projected.z;
}

#define DRAW_OBJECT_EDIT_AXIS(editor, matrix, axisSize, negativeSize, vertices, color, axis, onFail)                                                    \
    {                                                                                                                                                  \
        CVector delta = {(axis) == 0 ? axisSize : 0.0f, (axis) == 1 ? axisSize : 0.0f, (axis) == 2 ? axisSize : 0.0f};                                \
        CVector point;                                                                                                                                 \
        GameTransformPoint(&point, matrix, &delta);                                                                                                    \
        if ((editor)->WorldToScreen(&point, (float*)&(vertices)[0]) > 1.0f)                                                                            \
            onFail;                                                                                                                                    \
        if ((axis) == 0)                                                                                                                               \
            negativeSize = -axisSize;                                                                                                                  \
        ((float*)&delta)[axis] = negativeSize;                                                                                                         \
        GameTransformPoint(&point, matrix, &delta);                                                                                                    \
        if ((editor)->WorldToScreen(&point, (float*)&(vertices)[1]) > 1.0f)                                                                            \
            onFail;                                                                                                                                    \
        (editor)->line->Begin();                                                                                                                       \
        (editor)->line->Draw(vertices, 2, color);                                                                                                      \
        (editor)->line->End();                                                                                                                         \
    }

// 0x00071d20
int CObjectEdit::RenderAxes(const CMatrix* matrix, float axisSize)
{
    if (!line)
        return 0;
    line->SetAntialias(TRUE);
    D3DXVECTOR2 vertices[2];
    float negativeSize;
    DRAW_OBJECT_EDIT_AXIS(this, matrix, axisSize, negativeSize, vertices, 0xffcc9999, 0, return 0)
    DRAW_OBJECT_EDIT_AXIS(this, matrix, axisSize, negativeSize, vertices, 0xffcc9999, 1, return 0)
    DRAW_OBJECT_EDIT_AXIS(this, matrix, axisSize, negativeSize, vertices, 0xffcc9999, 2, return 0)
    return 1;
}

// 0x00071f90
const char* CObjectEdit::GetMaxSizeChar()
{
    return "C";
}

// 0x00071fa0
const char* CObjectEdit::GetRenderChar(int axis)
{
    if (axis == 0)
    {
        if (editMode == 0)
            return "6";
        if (editMode == 1)
            return "3";
        if (editMode == 2)
            return "9";
    }
    else if (axis == 1)
    {
        if (editMode == 0)
            return "7";
        if (editMode == 1)
            return "4";
        if (editMode == 2)
            return "A";
    }
    else if (axis == 2)
    {
        if (editMode == 0)
            return "8";
        if (editMode == 1)
            return "5";
        if (editMode == 2)
            return "B";
    }
    return "0";
}

// 0x00072040
void CObjectEdit::CenterButtonRect(RECT* out, const POINT* center)
{
    LONG width = *(LONG*)controlLayout;
    LONG half = width / 2;
    out->left = (LONG)((DWORD)center->x - (DWORD)half);
    out->right = (LONG)(*(DWORD*)controlLayout + (DWORD)out->left);
    LONG height = *(LONG*)(controlLayout + 4);
    half = height / 2;
    out->top = (LONG)((DWORD)center->y - (DWORD)half);
    out->bottom = (LONG)(*(DWORD*)(controlLayout + 4) + (DWORD)out->top);
}

// 0x00072080
void CObjectEdit::ClearButtonRect(RECT* out)
{
    out->left = 0;
    out->right = 0;
    out->top = 0;
    out->bottom = 0;
}

// 0x00072420
void CObjectEdit::EnterEditObject(WORD id, BOOL playerObject)
{
    editing = 1;
    editTarget = 1;
    SetEditMode(0);
    objectId = id;
    this->playerObject = playerObject;
    flags[0] = 0;
    g_pGame->SetCursorMode(0, TRUE);
    g_pGame->m_nInputEnableWaitFrames = 0;
    g_pGame->ProcessInputEnabling();
    if (!g_pNetGame)
        return;
    BYTE* pool = *(BYTE**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0xc);
    // The original also accepts object ID 1000.
    if (id > 1000 || !*(DWORD*)(pool + 4 + id * 4))
        return;
    BYTE* object = *(BYTE**)(pool + 0xfa4 + id * 4);
    if (!object)
        return;
    *(DWORD*)(objectRotation) = *(DWORD*)(object + 0xad);
    *(DWORD*)(objectRotation + 4) = *(DWORD*)(object + 0xb1);
    *(DWORD*)(objectRotation + 8) = *(DWORD*)(object + 0xb5);
}

// 0x000724e0
void CObjectEdit::EnterEditAttachedObject(int index)
{
    editing = 1;
    editTarget = 2;
    SetEditMode(0);
    attachedObjectSlot = index;
    objectId = 0xffff;
    flags[0] = 1;
    g_pGame->SetCursorMode(0, TRUE);
    g_pGame->m_nInputEnableWaitFrames = 0;
    g_pGame->ProcessInputEnabling();
}

#define DRAW_OBJECT_EDIT_AXIS_BUTTON(editor, rect, background, foreground, axis)                                                                       \
    {                                                                                                                                                  \
        if ((editor)->hoveredControl == (axis))                                                                                                        \
            background = (editor)->flags[1] ? 0xff774444 : 0xffaaaaaa;                                                                                 \
        (editor)->largeFont->DrawTextA(0, "C", 1, &rect, 0x105, background);                                                        \
        (editor)->smallFont->DrawTextA(0, (editor)->GetRenderChar(axis), 1, &rect, 0x105, foreground);                                                \
        (editor)->CenterButtonRect((RECT*)((editor)->controlLayout + 8 + (axis) * 16), (const POINT*)&rect);                                          \
    }

#define DRAW_OBJECT_EDIT_MODE_BUTTON(editor, rect, background, glyph, control, slot)                                                                   \
    {                                                                                                                                                  \
        if ((editor)->hoveredControl == (control))                                                                                                     \
            background = 0xffaaaaaa;                                                                                                                   \
        if ((control) != 10 && (editor)->editMode == (DWORD)((control) - 3))                                                                           \
            background = 0xff774444;                                                                                                                   \
        (editor)->largeFont->DrawTextA(0, "C", 1, &rect, 0x105, background);                                                        \
        (editor)->smallFont->DrawTextA(0, glyph, 1, &rect, 0x105, 0xff999999);                                                                        \
        (editor)->CenterButtonRect((RECT*)((editor)->controlLayout + 8 + (slot) * 16), (const POINT*)&rect);                                          \
    }

// Also used as the string "2" by the native editor; share the existing RPC storage.
// 0x00072540
void CObjectEdit::DrawButton(int processType, RECT rect)
{
    DWORD background = 0x99222222;
    if (processType == 0)
        DRAW_OBJECT_EDIT_AXIS_BUTTON(this, rect, background, 0xff9999cc, 0)
    else if (processType == 1)
        DRAW_OBJECT_EDIT_AXIS_BUTTON(this, rect, background, 0xffcc9999, 1)
    else if (processType == 2)
        DRAW_OBJECT_EDIT_AXIS_BUTTON(this, rect, background, 0xff99cc99, 2)
    else if (processType == 3)
        DRAW_OBJECT_EDIT_MODE_BUTTON(this, rect, background, (const char*)(int*)"2", 3, 3)
    else if (processType == 4)
        DRAW_OBJECT_EDIT_MODE_BUTTON(this, rect, background, "0", 4, 4)
    else if (processType == 5)
        DRAW_OBJECT_EDIT_MODE_BUTTON(this, rect, background, "1", 5, 5)
    else if (processType == 10)
        DRAW_OBJECT_EDIT_MODE_BUTTON(this, rect, background, "H", 10, 6)
}

#define DRAW_OBJECT_EDIT_CONTROL(editor, matrix, axisSize, negativeSize, delta, point, vertices, color, axis)                                         \
    {                                                                                                                                                  \
        delta.x = (axis) == 0 ? axisSize : 0.0f;                                                                                                       \
        delta.y = (axis) == 1 ? axisSize : 0.0f;                                                                                                       \
        delta.z = (axis) == 2 ? axisSize : 0.0f;                                                                                                       \
        GameTransformPoint(&point, matrix, &delta);                                                                                                    \
        if ((editor)->WorldToScreen(&point, (float*)&(vertices)[0]) > 1.0f)                                                                            \
            return FALSE;                                                                                                                              \
        if ((axis) == 0)                                                                                                                               \
            negativeSize = -axisSize;                                                                                                                  \
        ((float*)&delta)[axis] = negativeSize;                                                                                                         \
        GameTransformPoint(&point, matrix, &delta);                                                                                                    \
        if ((editor)->WorldToScreen(&point, (float*)&(vertices)[1]) > 1.0f)                                                                            \
            return FALSE;                                                                                                                              \
        (editor)->line->Begin();                                                                                                                       \
        (editor)->line->Draw(vertices, 2, color);                                                                                                      \
        (editor)->line->End();                                                                                                                         \
        if (!(editor)->flags[1])                                                                                                                       \
        {                                                                                                                                              \
            if (abs((vertices)[0].x - (vertices)[1].x) > abs((vertices)[0].y - (vertices)[1].y))                                                     \
            {                                                                                                                                          \
                if ((vertices)[0].x < (vertices)[1].x)                                                                                                 \
                    *((BYTE*)(editor) + 0xa4 + (axis)) = 1;                                                                                            \
                else                                                                                                                                   \
                    *((BYTE*)(editor) + 0xa4 + (axis)) = 0;                                                                                            \
                *(DWORD*)((BYTE*)(editor) + 0xb7 + (axis) * 4) = 0;                                                                                    \
            }                                                                                                                                          \
            else                                                                                                                                       \
            {                                                                                                                                          \
                if ((vertices)[0].y < (vertices)[1].y)                                                                                                 \
                    *((BYTE*)(editor) + 0xa4 + (axis)) = 1;                                                                                            \
                else                                                                                                                                   \
                    *((BYTE*)(editor) + 0xa4 + (axis)) = 0;                                                                                            \
                *(DWORD*)((BYTE*)(editor) + 0xb7 + (axis) * 4) = 1;                                                                                    \
            }                                                                                                                                          \
        }                                                                                                                                              \
        RECT axisRect;                                                                                                                                 \
        axisRect.left = (LONG)(vertices)[0].x;                                                                                                         \
        axisRect.top = (LONG)(vertices)[0].y;                                                                                                          \
        axisRect.right = axisRect.left + 1;                                                                                                            \
        axisRect.bottom = axisRect.top + 1;                                                                                                            \
        (editor)->DrawButton(axis, axisRect);                                                                                                          \
    }

// 0x00072c30
BOOL CObjectEdit::RenderControlsForObject(const CMatrix* matrix, float axisSize)
{
    if (!line)
        return FALSE;
    RECT measured; // Native does not initialize this, including the null-font path.
    if (largeFont)
        largeFont->DrawTextA(0, GetMaxSizeChar(), -1, &measured, 0x505, 0xff000000);
    *(DWORD*)controlLayout = (DWORD)measured.right - (DWORD)measured.left;
    *(DWORD*)(controlLayout + 4) = (DWORD)measured.bottom - (DWORD)measured.top;
    line->SetAntialias(TRUE);
    D3DXVECTOR2 vertices[2];
    CVector delta;
    CVector point;
    float negativeSize;
    DRAW_OBJECT_EDIT_CONTROL(this, matrix, axisSize, negativeSize, delta, point, vertices, 0xff9999cc, 0)
    DRAW_OBJECT_EDIT_CONTROL(this, matrix, axisSize, negativeSize, delta, point, vertices, 0xffcc9999, 1)
    DRAW_OBJECT_EDIT_CONTROL(this, matrix, axisSize, negativeSize, delta, point, vertices, 0xff99cc99, 2)
    RECT rect;
    rect.left = (LONG)vertices[1].x;
    rect.top = (LONG)vertices[1].y;
    rect.right = rect.left + 1;
    rect.bottom = rect.top + 1;
    DrawButton(10, rect);
    if (flags[0])
    {
        rect.left -= *(LONG*)controlLayout + 2;
        rect.right -= *(LONG*)controlLayout + 2;
        DrawButton(5, rect);
    }
    else
        ClearButtonRect((RECT*)((BYTE*)this + 0x58));
    rect.left -= *(LONG*)controlLayout + 2;
    rect.right -= *(LONG*)controlLayout + 2;
    DrawButton(4, rect);
    rect.left -= *(LONG*)controlLayout + 2;
    rect.right -= *(LONG*)controlLayout + 2;
    DrawButton(3, rect);
    return TRUE;
}

// 0x00073200
BOOL CObjectEdit::RenderControls(const CMatrix* matrix, float axisSize)
{
    return RenderControlsForObject(matrix, axisSize);
}

// 0x00073780
void CObjectEdit::Render()
{
    controlsVisible = 0;
    if (!editing)
        return;
    WORD leftRight, upDown;
    WORD keys = g_pGame->GetPlayerPed()->GetKeys(&leftRight, &upDown);
    if (flags[1])
        g_gameD3DDevice->ShowCursor(FALSE);
    else if (keys & 8)
        g_pGame->SetCursorMode(0, TRUE);
    else
    {
        g_gameD3DDevice->ShowCursor(TRUE);
        g_pGame->SetCursorMode(3, TRUE);
    }
    if (!g_pNetGame)
        return;
    CMatrix matrix;
    if (editTarget == 1)
    {
        WORD id = objectId;
        BYTE* pool = *(BYTE**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0xc);
        if (id <= 1000 && *(DWORD*)(pool + 4 + id * 4))
        {
            CEntity* object = *(CEntity**)(pool + 0xfa4 + id * 4);
            if (object)
            {
                object->GetMatrix(&matrix);
                if (RenderControls(&matrix, object->GetDistanceToCamera() * 0.125f))
                    controlsVisible = 1;
            }
        }
    }
    else if (editTarget == 2)
    {
        CEntity* object = (CEntity*)g_pGame->GetPlayerPed()->GetAccessory(attachedObjectSlot);
        // Reload the index and player after the first call, even when object is null.
        PedAccessoryState* info = g_pGame->GetPlayerPed()->GetAccessoryInfo(attachedObjectSlot);
        if (object)
        {
            object->GetMatrix(&matrix);
            float distance = object->GetDistanceToCamera();
            if (!editMode)
            {
                CMatrix boneMatrix;
                g_pGame->GetPlayerPed()->GetBoneMatrix(&boneMatrix, info->bone);
                // Preserve matrix position and all three untouched padding DWORDs.
                matrix.up = boneMatrix.up;
                matrix.right = boneMatrix.right;
                matrix.at = boneMatrix.at;
            }
            if (RenderControls(&matrix, distance * 0.125f))
                controlsVisible = 1;
        }
    }
    if (!flags[1])
        TryChangeProcessType();
}

// 0x000728b0
void CObjectEdit::SendEditEndNotification(int status)
{
    BYTE* pool = (BYTE*)((CNetGame*)g_pNetGame)->pools->objects;
    WORD id = objectId;
    if (id > 1000 || !*(DWORD*)(pool + 4 + id * 4))
        return;
    CEntity* object = *(CEntity**)(pool + 0xfa4 + id * 4);
    if (!object)
        return;
    if (status == 2 && (LONG)(GetTickCount() - lastTick) < 250)
        return;
    lastTick = GetTickCount();
    float x = *(float*)(objectRotation);
    float y = *(float*)(objectRotation + 4);
    float z = *(float*)(objectRotation + 8);
    CMatrix matrix;
    object->GetMatrix(&matrix);
    RakNet::BitStream stream;
    if (playerObject)
        stream.Write1();
    else
        stream.Write0();
    stream.Write(objectId);
    stream.Write(status);
    stream.Write(matrix.position.x);
    stream.Write(matrix.position.y);
    stream.Write(matrix.position.z);
    stream.Write(x);
    stream.Write(y);
    stream.Write(z);
    (*(RakClientInterface**)g_pNetGame)->RPC((int*)"u", &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// 0x00072ac0
void CObjectEdit::SendAttachedEditEndNotification(int status)
{
    RakNet::BitStream stream;
    int index = attachedObjectSlot;
    CPed* ped = g_pGame->GetPlayerPed();
    // Inline native occupancy/bounds lookup; the 52-byte record remains live.
    PedAccessoryState* info = index >= 0 && index < 10 && ped->m_accessoryOccupied[index] ? &ped->m_accessoryInfo[index] : 0;
    DWORD value = status;
    stream.Write(value);
    value = (DWORD)attachedObjectSlot;
    stream.Write(value);
    stream.Write((const char*)info, 52);
    (*(RakClientInterface**)g_pNetGame)->RPC((int*)"t", &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// 0x00072bc0
void CObjectEdit::Disable(BOOL send)
{
    BOOL notify = FALSE;
    if (send)
        notify = TRUE;
    editing = 0;
    g_pGame->SetCursorMode(0, TRUE);
    if (g_pInput->m_bEnabled)
    {
        g_pInput->Close();
        g_pInput->Open();
    }
    if (editTarget == 2)
        SendAttachedEditEndNotification(notify);
    if (editTarget == 1)
        SendEditEndNotification(notify);
}
