#include "gui/chatbubble.h"
#include <NetworkTypes.h>

#include "game/game.h"
#include "game/playerped.h"
#include "gui/gui.h"
#include "gui/label.h"
#include "main.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"

#include <string.h>
// R5 address to verify
// R5 address to verify
// 0x000e9c90: 0.2f emitted as COMDAT __real@3e4ccccd; asm-pinned g_chatBubbleHeightLift moved to entity.cpp

// 0x00017690
int FormatChatBubbleText(char* text, int width, int tolerance)
{
    int boundary = 0;
    int remaining = (int)strlen(text);
    int base = 0, cursor = width, rows = 1;
    char temporary[513];
    memset(temporary, 0, sizeof(temporary));
    if (strlen(text) > 512)
        return -1;
    while (remaining > width)
    {
        boundary = width;
        while (text[boundary + base] != ' ' && boundary)
            --boundary;
        int excess = cursor - base;
        excess -= boundary;
        if (excess > tolerance)
        {
            strcpy(temporary, text + cursor);
            text[cursor + 1] = 0;
            text[cursor] = '\n';
            strcat(text, temporary);
            remaining -= width;
            base = cursor + 1;
            cursor = base + width;
        }
        else
        {
            base += boundary;
            text[base] = '\n';
            remaining -= boundary;
            cursor = base + width;
        }
        ++rows;
    }
    return rows;
}

// 0x00066de0
CChatBubble::CChatBubble()
{
    memset(entries, 0, sizeof(entries));
}

// 0x00066e00
CChatBubble::~CChatBubble()
{
}

// 0x00066e10
void CChatBubble::Add(WORD player, const char* text, DWORD color, float drawDistance, int lifespan)
{
    if (player >= 1004)
        return;
    ChatBubbleEntry* entry = &entries[player];
    memset(entry, 0, sizeof(*entry));
    if (strlen(text) > 144)
        return;
    DWORD converted = (color >> 8) | 0xff000000;
    // Native copies only after clearing and validating the source length.
    strcpy(entries[player].text, text);
    entry->rows = FormatChatBubbleText(entry->text, 36, 12);
    entry->color = converted;
    memcpy(&entry->drawDistance, &drawDistance, 4);
    entry->lifespan = (DWORD)lifespan;
    entry->created = GetTickCount();
    entry->active = 1;
}

// 0x00066ed0
void CChatBubble::Draw()
{
    if (!g_pGame->GetPlayerPed())
        return;
    if (!g_pNetGame)
        return;
    CPlayerPool* players = *(CPlayerPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 4);
    DWORD now = GetTickCount();
    if (g_deviceLabel)
        g_deviceLabel->Begin();
    for (int player = 0; player < 1004; player++)
    {
        ChatBubbleEntry* entry = &entries[player];
        if (!entry->active)
            continue;
        // Native compares unsigned absolute sums, including tick overflow.
        if (now > entry->created + entry->lifespan)
        {
            entry->active = 0;
            continue;
        }
        if ((WORD)player >= 1004 || !*(DWORD*)((BYTE*)players + 0x2a + (WORD)player * 4))
            continue;
        BYTE* info = *(BYTE**)((BYTE*)players + 0x1f8a + (WORD)player * 4);
        BYTE* remote = info ? *(BYTE**)(info + 0x10) : 0;
        if (!*(CPed**)(remote + 0x1dd) || !remote[0x10a])
            continue;
        CPed* ped = *(CPed**)((BYTE*)players->GetPlayer((WORD)player) + 0x1dd);
        if (!ped)
            continue;
        if (!(ped->GetDistanceToLocalPlayer() <= entry->drawDistance))
            continue;
        CVector bone;
        float padding;
        CVector position;
        ped->GetBonePosition(8, &bone);
        position = bone;
        int adjustment = (int)(entry->rows - 1);
        padding = 0.02f * adjustment;
        // R5 stores this product before GetDistanceToCamera and reloads it after the call.
        volatile float factor = adjustment * 0.0125f;
        position.z = (ped->GetDistanceToCamera() * (factor + 0.065f) + padding) + position.z + 0.2f;
        // Original per-entry draw is unconditional even if Begin was skipped.
        g_deviceLabel->Draw(&position, entry->text, entry->color, TRUE, FALSE);
    }
    if (g_deviceLabel)
        g_deviceLabel->End();
}
