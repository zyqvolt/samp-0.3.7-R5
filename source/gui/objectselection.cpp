#include "gui/objectselection.h"
#include <NetworkTypes.h>

#include "game/playerped.h"
#include "gui/cmdwindow.h"
#include "gui/gui.h"
#include "gui/objectedit.h"
#include "main.h"
#include "net/objectpool.h"

#include <BitStream.h>
#include <RakClientInterface.h>

#include <stdio.h>
#include <string.h>

// R5 address to verify
// 0x000ea664
// 0x000e5e9c

// 0x0006da00
CObjectSelection::CObjectSelection()
{
    enabled = 0;
    objectId = 0xffff;
}

// 0x0006da10
WORD CObjectSelection::DefineObject()
{
    if (!g_pNetGame)
        return 0xffff;
    CVector origin, end;
    ObjectEditBuildCursorRay(150.0f, &origin, &end);
    // Reload the network/pool globals after the cursor-ray helper.
    CObjectPool* pool = *(CObjectPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0xc);
    return pool->FindInRay(150.0f, &origin, &end);
}

// 0x0006da60
void CObjectSelection::DrawLabels()
{
    if (!g_pNetGame)
        return;
    CObjectPool* pool = *(CObjectPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0xc);
    // The original also accepts object ID 1000.
    if (!pool->IsActive(objectId))
        return;
    CObject* object = (CObject*)pool->Get(objectId);
    if (!object)
        return;
    if (!(object->GetDistanceToCamera() <= 150.0f))
        return;
    CMatrix matrix;
    object->GetMatrix(&matrix);
    CVector position = matrix.position;
    ((CObjectEdit*)g_deviceObjectEdit)->RenderAxes(&matrix, 1.0f);
    char text[MAX_PATH];
    sprintf(text, "[id: %d, type: %d]\nDistance: %.2fm\n", (unsigned)objectId, object->GetModelIndex(), (double)object->GetDistanceToCamera());
    g_deviceLabel->Begin();
    g_deviceLabel->Draw(&position, text, 0xffd47b75, TRUE, FALSE);
    g_deviceLabel->End();
}

// 0x0006db80
void CObjectSelection::Enable(BOOL on)
{
    if (enabled)
    {
        if (!on)
        {
            g_pGame->SetCursorMode(0, TRUE);
            if (g_pInput->m_bEnabled)
            {
                g_pInput->Close();
                g_pInput->Open();
            }
        }
        if (enabled)
        {
            enabled = on;
            return;
        }
    }
    if (on)
    {
        g_pGame->SetCursorMode(0, TRUE);
        g_pGame->m_nInputEnableWaitFrames = 0;
        g_pGame->ProcessInputEnabling();
    }
    enabled = on;
}

// 0x0006dc00
void CObjectSelection::Draw()
{
    if (!enabled)
        return;
    WORD leftRight, upDown;
    WORD keys = g_pGame->GetPlayerPed()->GetKeys(&leftRight, &upDown);
    if (keys & 8)
        g_pGame->SetCursorMode(0, TRUE);
    else
    {
        g_gameD3DDevice->ShowCursor(TRUE);
        g_pGame->SetCursorMode(3, FALSE);
    }
    objectId = 0xffff;
    if (!g_pGame->m_nCursorMode)
        return;
    WORD id = DefineObject();
    if (id == 0xffff)
        return;
    CObjectPool* pool = *(CObjectPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0xc);
    if (id > 1000 || !*(DWORD*)((BYTE*)pool + 4 + id * 4))
        return;
    CEntity* object = pool->Get(id);
    if (!object)
        return;
    if (object->GetDistanceToCamera() <= 150.0f)
    {
        objectId = id;
        DrawLabels();
    }
}

// 0x0006dcd0
void CObjectSelection::SendNotification()
{
    BYTE* pool = *(BYTE**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0xc);
    WORD id = objectId;
    if (id > 1000 || !*(DWORD*)(pool + 4 + id * 4))
        return;
    CObject* object = *(CObject**)(pool + 0xfa4 + id * 4);
    if (!object)
        return;
    CMatrix matrix;
    object->GetMatrix(&matrix);
    RakNet::BitStream stream;
    stream.Write((DWORD)0);
    stream.Write(objectId);
    stream.Write((DWORD)object->GetModelIndex());
    stream.Write(matrix.position.x);
    stream.Write(matrix.position.y);
    stream.Write(matrix.position.z);
    (*(RakClientInterface**)g_pNetGame)->RPC((int*)"\x1b", &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// 0x0006de40
BOOL CObjectSelection::MsgProc(UINT message, WPARAM, LPARAM)
{
    if (enabled && message == WM_LBUTTONUP)
    {
        SendNotification();
        return TRUE;
    }
    return FALSE;
}
