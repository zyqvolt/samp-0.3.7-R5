#include "game/textdraw.h"
#include <NetworkTypes.h>

#include "d3dhook/IDirect3DDevice9Hook.h"
#include "game/custommodels.h"
#include "game/font.h"
#include "game/game.h"
#include "game/model_preview.h"
#include "game/util.h"
#include "main.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// R5 0x1026b568..0x1026bba8
void* g_textDrawTextures[200] = {0};
DWORD g_textDrawTextureUsed[200] = {0};

// 0x0026b568
// 0x0026b888
// g_textDrawHalf moved to gui.cpp
// 0x000ed454
// 0x000ed458

// 0x000ed43c
// 0x000ed414

// 0x000b3960
void GameDestroyTextDrawTexture(void* texture)
{
    void* spriteTexture = texture;
    // GTA CSprite2d deletion receives the address of a one-pointer local.
    // clang-format off
    __asm {
        lea ecx,spriteTexture
        mov edx,0x7281e0
        call edx
    }
    // clang-format on
}

// 0x000b2b20
int GameAllocateTextDrawTexture()
{
    for (int i = 0; i != 200; i++)
        if (!g_textDrawTextureUsed[i])
        {
            g_textDrawTextureUsed[i] = 1;
            return i;
        }
    return -1;
}

// 0x000b2b50
void GameReleaseTextDrawTexture(int slot)
{
    if (slot >= 0 && slot < 200)
    {
        g_textDrawTextureUsed[slot] = 0;
        if (g_textDrawTextures[slot])
            GameDestroyTextDrawTexture(g_textDrawTextures[slot]);
        g_textDrawTextures[slot] = 0;
    }
}

// 0x000b2cd0
void CTextDraw::LoadTexture()
{
    char dictionary[65], texture[65], selected[65];
    memset(dictionary, 0, sizeof(dictionary));
    memset(texture, 0, sizeof(texture));
    memset(selected, 0, sizeof(selected));
    const char* text = data.text;
    const char* colon = strchr(text, ':');
    if (!colon || strlen(text) >= 64 || strchr(text, '\\') || strchr(text, '/'))
        return;
    strncpy(dictionary, text, colon - text);
    strcpy(texture, colon + 1);
    if (data.format.textureSlot == -1)
        return;
    if (!strcmp(dictionary, "hud"))
        strcpy(selected, "hud");
    else if (!strcmp(dictionary, "samaps"))
    {
        strcpy(selected, "samaps");
        if (!GameLoadTextureDictionary(selected, "samaps", 1))
            return;
    }
    else if (!strcmp(dictionary, "vehicleprev"))
    {
        strcpy(selected, "vehicleprev");
        if (!GameLoadTextureDictionary(selected, "vehicles128", 1))
            return;
    }
    else if (g_customModels && strlen(dictionary) < 10 && !strncmp(dictionary, "mdl", 3))
    {
        int model = atoi(dictionary + 3);
        if (!g_customModels->IsObjectEntry(model))
            return;
        if (!g_customModels->GetLoadedFlag(model) && !g_customModels->LoadObjectEntry(model))
            return;
        DWORD hash = g_customModels->GetObjectTextureHash(model);
        if (!hash)
            return;
        sprintf(selected, "%X", hash);
    }
    else
    {
        strncpy(selected, dictionary, 10);
        if (!GameLoadTextureDictionary(selected, dictionary, 0))
            return;
    }
    void* loaded = GameLoadDictionaryTexture(selected, texture);
    g_textDrawTextures[data.format.textureSlot] = loaded;
}

// 0x000b2f60
void CTextDraw::SetText(const char* text)
{
    BYTE* state = (BYTE*)this;
    // Clear precedes input length lookup, including aliased input.
    memset(state, 0, 800);
    if (strlen(text) >= 800)
        return;
    strncpy((char*)state, text, 800);
    state[800] = 0;
    data.hasKeyCodes = 0;
    char* p = (char*)state;
    bool inside = false, valid = true;
    int length = 0;
    for (; *p; ++p)
    {
        if (*p == '~')
        {
            if (!inside)
            {
                inside = true;
                if (p[1] == 'k' || p[1] == 'K')
                    data.hasKeyCodes = 1;
            }
            else
            {
                length = 0;
                inside = false;
                continue;
            }
        }
        if (inside && ++length > 24)
            valid = false;
    }
    if (!valid || inside)
    {
        memcpy(state, "Error: unmatched tilde", 23);
        data.hasKeyCodes = 0;
    }
    if (data.hasKeyCodes && strlen((char*)state) > 255)
    {
        memcpy(state, "Error: can't use k-codes in long string", 40);
        data.hasKeyCodes = 0;
    }
    if (data.format.style == 4 && data.format.textureSlot != -1)
    {
        GameReleaseTextDrawTexture(data.format.textureSlot);
        data.format.textureSlot = GameAllocateTextDrawTexture();
        LoadTexture();
    }
}

// 0x000b3480
void CTextDraw::Draw()
{
    if (data.format.textureSlot != -1)
        DrawTexture();
    else
        DrawText();
}

// 0x000b36b0
void CTextDraw::OnLostDevice()
{
    if (data.format.style == 5 && data.format.textureSlot != -1)
    {
        GameReleaseTextDrawTexture(data.format.textureSlot);
        data.format.textureSlot = -1;
    }
}

extern "C"
{
    // Provided by the static MSVC runtime.
    // 0x000c7444
    __int64 __cdecl _ftol2();
}

// 0x000b2ca0
void GameDrawTextDrawTexture(void* texture, TextDrawRect* rect, DWORD* color)
{
    if (texture)
    {
        ClientSetRenderState(9, 2);
        // GTA SA virtual address; raw handle remains the this argument.
        // clang-format off
        __asm {
            push color
            push rect
            mov ecx,texture
            mov edx,728350h
            call edx
        }
        // clang-format on
    }
}

// 0x000b3090
void CTextDraw::DrawTexture()
{
    BYTE highlighted = data.hovered;
    float scaleX = *(int*)0xc17044 * *(float*)0x859520;
    float scaleY = *(int*)0xc17048 * *(float*)0x859524;
    float x = data.format.x, y = data.format.y;
    TextDrawRect rect;
    rect.left = x * scaleX;
    rect.top = y * scaleY;
    rect.right = (x + data.format.lineWidth) * scaleX;
    rect.bottom = (y + data.format.lineHeight) * scaleY;
    if (highlighted)
        GameDrawTextDrawTexture(g_textDrawTextures[data.format.textureSlot], &rect, &data.hoverColor);
    else
        GameDrawTextDrawTexture(g_textDrawTextures[data.format.textureSlot], &rect, &data.format.letterColor);
    int left = (data.selectableRect.left = (int)rect.left);
    data.selectableRect.right = (int)((double)(data.format.lineWidth * scaleX) + left);
    int top = (data.selectableRect.top = (int)rect.top);
    data.selectableRect.bottom = (int)((double)(data.format.lineHeight * scaleY) + top);
    data.hasSelectableRect = 1;
}

// 0x000b31a0
void CTextDraw::DrawText()
{
    if (!this)
        return;
    if (!strlen(data.text))
        return;
    strcpy(data.processedText, data.text);

    int width = g_pGame->GetScreenWidth();
    int height = g_pGame->GetScreenHeight();
    float hudY = g_pGame->GetHudVertScale();
    float hudX = g_pGame->GetHudHorizScale();
    Font_SetScale(hudX * data.format.letterWidth * (float)width, hudY * data.format.letterHeight * (float)height * 0.5f);
    if (data.hovered)
        Font_SetColor(data.hoverColor);
    else
        Font_SetColor(data.format.letterColor);
    Font_SetJustify(0);
    if (data.format.alignRight)
        Font_SetOrientation(2);
    else if (data.format.centered)
        Font_SetOrientation(0);
    else
        Font_SetOrientation(1);
    float wrapX = hudX * data.format.lineWidth * (float)width;
    Font_SetLineWidth(wrapX);
    float wrapY = hudX * data.format.lineHeight * (float)width;
    Font_SetLineHeight(wrapY);
    Font_UseBox(data.format.box, 0);
    Font_UseBoxColor(data.format.boxColor);
    Font_SetProportional(data.format.proportional);
    Font_SetDropColor(data.format.backgroundColor);
    if (data.format.outline)
        Font_SetOutline(data.format.outline);
    else
        Font_SetShadow(data.format.shadow);
    Font_SetFontStyle(data.format.style);
    Font_GetTextSubstitutionAddress(data.processedText, -1, -1, -1, -1, -1, -1, data.processedText);
    if (data.hasKeyCodes)
        Font_ExpandKeyTokens(data.processedText);
    float posY = (float)height - (448.0f - data.format.y) * (hudY * (float)height);
    float posX = (float)width - (640.0f - data.format.x) * (hudX * (float)width);
    Font_PrintString(posX, posY, data.processedText);
    Font_SetOutline(0);
    if (data.format.alignRight)
    {
        data.selectableRect.left = (int)(posX - (wrapX - posX));
        data.selectableRect.right = (int)posX;
        data.selectableRect.top = (int)posY;
        data.selectableRect.bottom = (int)(posY + wrapY);
    }
    else if (data.format.centered)
    {
        int left = (int)(posX - wrapY * 0.5f);
        data.selectableRect.left = left;
        data.selectableRect.right = left + (int)wrapY;
        data.selectableRect.top = (int)posY;
        data.selectableRect.bottom = (int)(posY + wrapX);
    }
    else
    {
        data.selectableRect.left = (int)posX;
        data.selectableRect.right = (int)((wrapX - posX) + posX);
        data.selectableRect.top = (int)posY;
        data.selectableRect.bottom = (int)(posY + wrapY);
    }
    data.hasSelectableRect = 1;
}

// Native clears usage flags first, then texture words, without releasing them.
// 0x000b2af0
BOOL GameInitializeTextDrawTextures()
{
    memset(g_textDrawTextureUsed, 0, sizeof(g_textDrawTextureUsed));
    memset(g_textDrawTextures, 0, sizeof(g_textDrawTextures));
    return TRUE;
}

// 0x000b34a0
void CTextDraw::PrepareModelPreview()
{
    if (data.format.style != 5 || data.format.textureSlot != -1)
        return;
    short* model = &data.format.model;
    if (g_customModels)
    {
        if (g_customModels->IsPedEntry(*model))
        {
            if (!GameIsPedModel(*model) && !g_customModels->DoesExist(*model))
                *model = 0;
        }
        else if (g_customModels->IsObjectEntry(*model) && !g_customModels->GetLoadedFlag(*model) && !g_customModels->LoadObjectEntry(*model))
        {
            *model = 0x48c7;
        }
    }
    void* created;
    if (GameIsPedModel(*model))
    {
        if (!GameHasModelInfo(*model))
            *model = 0;
        created = g_modelPreview->RenderPed(*model, data.format.backgroundColor, (CVector*)data.format.rotation, data.format.zoom);
    }
    else if (*model >= 400 && *model <= 611)
    {
        created = g_modelPreview->RenderVehicle(*model, data.format.backgroundColor, (CVector*)data.format.rotation, data.format.zoom, data.format.vehicleColor1,
                                                data.format.vehicleColor2);
    }
    else if ((*model > 320 && *model <= 373) || *model >= 615)
    {
        if (!GameHasModelInfo(*model))
            *model = 0x48c7;
        created = g_modelPreview->RenderObject(*model, data.format.backgroundColor, (CVector*)data.format.rotation, data.format.zoom);
    }
    else
    {
        if (*model >= 0)
            return;
        if (!GameHasModelInfoForObject(*model))
            *model = 0x48c7;
        created = g_modelPreview->RenderObject(*model, data.format.backgroundColor, (CVector*)data.format.rotation, data.format.zoom);
    }
    if (created)
    {
        int slot = GameAllocateTextDrawTexture();
        data.format.textureSlot = slot;
        // The original publishes the slot even when it is -1.
        g_textDrawTextures[slot] = created;
    }
}

// R5 address to verify
RECT* CTextDraw::GetSelectableRect()
{
    return data.format.selectable && data.hasSelectableRect ? &data.selectableRect : 0;
}

// R5 address to verify
void CTextDraw::SetHover(BYTE active, DWORD color)
{
    data.hovered = active;
    data.hoverColor = color;
}

// 0x000b2f50
CTextDraw::~CTextDraw()
{
    GameReleaseTextDrawTexture(data.format.textureSlot);
}

// 0x000b36e0
CTextDraw::CTextDraw(const TextDrawTransmit* info, const char* text)
{
    memset(&data.format, 0, sizeof(data.format));
    *(DWORD*)&data.format.letterWidth = *(const DWORD*)&info->letterWidth;
    *(DWORD*)&data.format.letterHeight = *(const DWORD*)&info->letterHeight;
    data.format.letterColor = info->letterColor;
    data.format.unknown0c = 0;
    data.format.centered = (info->flags >> 3) & 1;
    data.format.box = info->flags & 1;
    *(DWORD*)&data.format.lineWidth = *(const DWORD*)&info->lineWidth;
    *(DWORD*)&data.format.lineHeight = *(const DWORD*)&info->lineHeight;
    data.format.boxColor = info->boxColor;
    data.format.proportional = (info->flags >> 4) & 1;
    data.format.backgroundColor = info->backgroundColor;
    data.format.shadow = info->shadow;
    data.format.outline = info->outline;
    data.format.alignLeft = (info->flags >> 1) & 1;
    data.format.alignRight = (info->flags >> 2) & 1;
    data.format.style = info->style;
    *(DWORD*)&data.format.x = *(const DWORD*)&info->x;
    *(DWORD*)&data.format.y = *(const DWORD*)&info->y;
    data.format.parameter1 = 0xffffffff;
    data.format.parameter2 = 0xffffffff;
    data.format.selectable = info->selectable;
    data.format.model = info->model;
    *(DWORD*)&data.format.rotation[0] = *(const DWORD*)&info->rotation[0];
    *(DWORD*)&data.format.rotation[1] = *(const DWORD*)&info->rotation[1];
    *(DWORD*)&data.format.rotation[2] = *(const DWORD*)&info->rotation[2];
    *(DWORD*)&data.format.zoom = *(const DWORD*)&info->zoom;
    data.format.vehicleColor1 = info->vehicleColor1;
    data.format.vehicleColor2 = info->vehicleColor2;
    data.hasKeyCodes = 0;
    data.format.textureSlot = -1;
    SetText(text);
    if (data.format.style == 4)
    {
        data.format.textureSlot = GameAllocateTextDrawTexture();
        LoadTexture();
    }
    data.hasSelectableRect = 0;
    data.selectableRect.left = 0;
    data.selectableRect.right = 0;
    data.selectableRect.top = 0;
    data.selectableRect.bottom = 0;
    data.hovered = 0;
    data.hoverColor = 0;
}
