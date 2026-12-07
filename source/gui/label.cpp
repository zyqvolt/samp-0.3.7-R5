#include "gui/label.h"
#include <NetworkTypes.h>

#include "d3dhook/IDirect3DDevice9Hook.h"
#include "game/aimstuff.h"
#include "game/quaternion.h"
#include "game/scripting.h"
#include "gui/gui.h"

// 0x000ea618
const Scripting::OpcodeInfo g_labelLineOfSightCommand = {0x6bd, "ffffffiiiii"};

// 0x0006bbb0
CLabel::CLabel(IDirect3DDevice9* value)
{
    device = value;
    D3DXCreateSprite(device, &sprite);
}

// 0x0006bbd0
CLabel::~CLabel()
{
    if (sprite)
    {
        ::operator delete(sprite);
        sprite = 0;
    }
}

// 0x0006bbf0
void CLabel::OnLostDevice()
{
    if (sprite)
        sprite->OnLostDevice();
}

// 0x0006bc00
void CLabel::OnResetDevice()
{
    if (sprite)
        sprite->OnResetDevice();
}

// 0x0006bc10
BOOL CLabel::HasLineOfSight(float x, float y, float z)
{
    CameraAim* aim = AimStuff::GetInternalAim();
    if (aim && Scripting::ProcessCommand(&g_labelLineOfSightCommand, x, y, z, aim->source.x, aim->source.y, aim->source.z, 1, 0, 0, 1, 0))
        return TRUE;
    return FALSE;
}

// 0x0006bc70
void CLabel::Begin()
{
    if (sprite)
        sprite->Begin(D3DXSPRITE_ALPHABLEND);
}

// 0x0006bc80
void CLabel::End()
{
    if (sprite)
        sprite->End();
}

// 0x0006bc90
void CLabel::Draw(const CVector* position, const char* text, DWORD color, BOOL shadow, BYTE status)
{
    if (!device)
        return;
    // Native tests only the low byte of the fifth argument.
    if (status && !HasLineOfSight(position->x, position->y, position->z))
        return;
    D3DVIEWPORT9 viewport;
    device->GetViewport(&viewport);
    D3DXMATRIX identity;
    D3DXMatrixIdentity(&identity);
    D3DXVECTOR3 projected;
    D3DXVec3Project(&projected, (const D3DXVECTOR3*)position, &viewport, (const D3DXMATRIX*)&g_deviceProjectionMatrix, (const D3DXMATRIX*)&g_deviceViewMatrix, &identity);
    if (projected.z > g_quaternionMatrixOne)
        return;
    int x = (int)projected.x, y = (int)projected.y;
    RECT rect = {x, y, x + 1, y + 1};
    g_deviceFonts->DrawLittleText(sprite, text, rect, 0x101, color, shadow);
}

// Unreferenced in R5: depth of the current RenderWare camera's frame buffer raster
// (RwCamera +0x60 frameBuffer, RwRaster +0x14 depth); 0 without a camera.
// 0x0006bdf0
DWORD GameGetCameraRasterDepth()
{
    DWORD result = 0;
    DWORD camera = *(DWORD*)0xc1703c;
    if (!camera)
        return result;
    // clang-format off
    __asm {
        mov eax,camera
        mov ebx,[eax + 0x60]
        mov eax,[ebx + 0x14]
        mov result,eax
    }
    // clang-format on
    return result;
}
