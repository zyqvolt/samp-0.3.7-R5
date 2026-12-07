#include "gui/dialog.h"

#include "config.h"
#include "game/game.h"
#include "game/hooks.h"
#include "game/scripting.h"
#include "gui/chatwindow.h"
#include "gui/cmdwindow.h"
#include "gui/gui.h"
#include "main.h"
#include "runutil.h"

#include <BitStream.h>
#include <DXUT.h>
#include <DXUTgui.h>
#include <DXUTmisc.h>
#include <RakClientInterface.h>

#include <assert.h>
#include <new>
#include <stdlib.h>
#include <string.h>

#include <static_assert.h>

struct DialogControlAccess : CDXUTControl
{
    using CDXUTControl::UpdateRects;
};

// 0x000ea2dc
// 0x000e6400
// g_dialogLineScale defined in scriptrpc.cpp (R5 0x100e6400)
// 0x000ea6fc
// 0x000ea320

// 0x0006f480
CDialog::CDialog(IDirect3DDevice9* device)
{
    DWORD* state = (DWORD*)nativeState;
    state[0] = (DWORD)device;
    state[7] = 0;
    state[10] = 0;
    state[13] = 0;
    state[12] = 0;
    state[11] = 0;
    state[3] = 600;
    state[4] = 300;
    state[5] = 100;
    state[6] = 30;
    for (int i = 0; i < 0x204; ++i)
        nativeState[0x89 + i] = 0;
}

// R5 address to verify
bool CDialog::MsgProc(UINT message, WPARAM wparam, LPARAM lparam)
{
    return CDXUTIMEEditBox::StaticMsgProc(message, wparam, lparam) != false;
}

// R5 address to verify
bool CDialog::IsInputHidden()
{
    if (*(DWORD*)(nativeState + 0x24))
        return ChatImeActive();
    return false;
}

// 0x0006f6b0
RECT* CDialog::GetRect(RECT* rect)
{
    int left = x;
    rect->left = left;
    rect->right = width + left;
    int top = y;
    rect->top = top;
    rect->bottom = height + top;
    return rect;
}

// 0x0006f6e0 (0.3.7-R5)
int CDialog::GetTextWidth(const char* value)
{
    ID3DXFont* font = dialog->GetFont(1)->pFont;
    RECT rect = {0, 0, 0, 0};
    if (value && strlen(value) && font)
    {
        char buffer[257];
        memset(buffer, 0, sizeof(buffer));
        strncpy(buffer, value, sizeof(buffer) - 1);
        ChatStripColorTags(buffer);
        font->DrawTextA(0, buffer, -1, &rect, 0x540, 0xffffffff);
        return rect.right - rect.left;
    }
    return -1;
}

// 0x0006f7a0
int CDialog::GetFontHeight()
{
    return dialog->GetFont(1)->nHeight;
}

// 0x0006f7c0
const char* CDialog::CopyColumn(const char* value, char* output, int limit)
{
    while (*value == '\t')
        ++value;
    int copied = 0;
    while (*value && copied < limit && *value != '\n' && *value != '\t')
    {
        output[copied] = *value;
        ++copied;
        ++value;
    }
    output[copied] = 0;
    if (!*value || *value == '\n')
        return 0;
    return value;
}

// 0x0006f820
const char* CDialog::CopyLine(const char* value, char* output, int limit)
{
    int copied = 0;
    while (*value && copied < limit && *value != '\n')
    {
        output[copied] = *value;
        ++copied;
        ++value;
    }
    output[copied] = 0;
    return *value ? value : 0;
}

// 0x0006f500
void CDialog::Recalc()
{
    if (width < buttonWidth * 2 + 30)
        width = buttonWidth * 2 + 30;
    dialog->SetSize(width, height);
    RECT client;
    GetClientRect((*(HWND*)0x00c97c1c), &client);
    x = client.right / 2 - width / 2;
    y = client.bottom / 2 - height / 2;
    dialog->SetLocation(x, y);
    int contentHeight = height - dialog->GetCaptionHeight();
    CDXUTControl* button;
    if (dialog->GetControl(21, 0)->GetVisible())
    {
        button = dialog->GetControl(20, 0);
        button->SetLocation(width / 2 - buttonWidth - 10, contentHeight - buttonHeight - 5);
        button = dialog->GetControl(21, 0);
        button->SetLocation(width / 2 + 10, contentHeight - buttonHeight - 5);
    }
    else
    {
        button = dialog->GetControl(20, 0);
        button->SetLocation(width / 2 - buttonWidth / 2, contentHeight - buttonHeight - 5);
    }
    int editHeight = 14 - (int)(dialog->GetFont(0)->nHeight * (-1.5f));
    input->SetSize(width - 10, editHeight);
    int editFontOffset = (int)(dialog->GetFont(0)->nHeight * 1.5f);
    input->SetLocation(5, contentHeight - editFontOffset - buttonHeight - 24);
}

// 0x0006f890
void CDialog::Draw()
{
    if (!active || g_pInput->m_bEnabled || *(DWORD*)g_deviceScoreboard->nativeState)
        return;
    g_pGame->SetCursorMode(2, FALSE);
    if (!dialog)
        return;
    dialog->OnRender(10.0f);
    RECT rect;
    GetRect(&rect);
    if (text && (type == 1 || type == 0 || type == 3))
    {
        rect.left += 20;
        rect.top += dialog->GetCaptionHeight() + 5;
        g_deviceFonts->DrawLittleText(0, text, rect, 0x140, 0xffa9c4e4, TRUE);
        return;
    }
    if (type == 5)
    {
        rect.top += dialog->GetCaptionHeight() + 3;
        int left = rect.left + 16;
        for (int i = 0; i < columnCount; ++i)
        {
            rect.left = left;
            g_deviceFonts->DrawLittleText(0, columnTitles[i], rect, 0x120, 0xffa9c4e4, TRUE);
            left += columnWidths[i];
        }
    }
}

static char g_dialogListLine[257];
static char g_dialogListCell[129];

// 0x0006fbf0
BOOL CDialog::PopulateList(const char* value, SIZE* size)
{
    list->RemoveAllItems();
    list->columnCount = 0;
    const char* cursor = value;
    int length;
    int widest = 0;
    int totalHeight = 0;
    int row = 0;
    if (cursor)
    {
        do
        {
            if (!*cursor)
                break;
            memset(g_dialogListLine, 0, sizeof(g_dialogListLine));
            cursor = CopyLine(cursor, g_dialogListLine, sizeof(g_dialogListLine) - 1);
            length = (int)strlen(g_dialogListLine);
            if (length)
            {
                int measured = GetTextWidth(g_dialogListLine);
                if (measured > widest)
                    widest = measured;
                totalHeight += GetFontHeight();
                list->AddItem(g_dialogListLine, (void*)row, -1);
                ++row;
            }
            if (!cursor)
                break;
            if (*cursor == '\n')
                ++cursor;
        }
        while (cursor);
    }
    if (size)
    {
        size->cx = widest + 20;
        size->cy = totalHeight;
    }
    return TRUE;
}

// 0x0006fce0
int CDialog::PopulateTable(const char* value, SIZE* size, BOOL header)
{
    list->RemoveAllItems();
    const char* cursor = value;
    list->columnCount = 0;
    int widths[4];
    int columns = 0;
    int totalHeight = 0;
    memset(widths, 0, sizeof(widths));
    memset(g_dialogListLine, 0, sizeof(g_dialogListLine));
    if ((BYTE)header)
        cursor = CopyLine(value, g_dialogListLine, sizeof(g_dialogListLine) - 1);
    else
        CopyLine(value, g_dialogListLine, sizeof(g_dialogListLine) - 1);
    if (strlen(g_dialogListLine))
    {
    const char* column = g_dialogListLine;
    do
    {
        if (columns >= 4)
            break;
        memset(g_dialogListCell, 0, sizeof(g_dialogListCell));
        column = CopyColumn(column, g_dialogListCell, 128);
        memset(columnTitles[columns], 0, 129);
        if ((BYTE)header)
        {
            strncpy(columnTitles[columns], g_dialogListCell, 128);
            int measured = GetTextWidth(g_dialogListCell);
            if (measured > widths[columns])
                widths[columns] = measured;
        }
        ++columns;
    }
    while (column);
    columnCount = columns;
    list->columnCount = columns - 1;
    int row = 0;
    if (cursor)
    {
        do
        {
            if (!*cursor)
                break;
            memset(g_dialogListLine, 0, sizeof(g_dialogListLine) - 1);
            cursor = CopyLine(cursor, g_dialogListLine, sizeof(g_dialogListLine) - 1);
            bool added = false;
            if (strlen(g_dialogListLine))
            {
                int col = 0;
                column = g_dialogListLine;
                do
                {
                    if (col > columnCount)
                        break;
                    memset(g_dialogListCell, 0, sizeof(g_dialogListCell));
                    column = CopyColumn(column, g_dialogListCell, 128);
                    int measured = GetTextWidth(g_dialogListCell);
                    if (measured > widths[col])
                        widths[col] = measured;
                    if (col == 0)
                    {
                        list->AddItem(g_dialogListCell, (void*)row, -1);
                        added = true;
                        totalHeight += GetFontHeight();
                    }
                    else
                        list->SetSubItemText(row, col - 1, g_dialogListCell);
                    ++col;
                }
                while (column);
            }
            if (added)
                ++row;
            if (!cursor)
                break;
            if (*cursor == '\n')
                ++cursor;
        }
        while (cursor);
    }
    for (int i = 0; i < 3; i++)
    {
        list->columnWidths[i] = widths[i] + 20;
        columnWidths[i] = widths[i] + 20;
    }
    int totalWidth = 0;
    for (int i = 0; i < 4; i++)
        totalWidth += widths[i] + 20;
    if (size)
    {
        size->cx = totalWidth;
        size->cy = totalHeight;
    }
    return 1;
    }
    return -1;
}

#define SHOW_DIALOG_TABLE(self, size, header)                                                                        \
    {                                                                                                                \
        self->PopulateTable(self->text, &size, header);                                                              \
        self->width = size.cx + 40;                                                                                  \
        if (self->width < 400)                                                                                       \
        {                                                                                                            \
            self->width = 400;                                                                                       \
            int columns = self->list->columnCount;                                                                   \
            if (columns > 0)                                                                                         \
            {                                                                                                        \
                int i = 0;                                                                                           \
                int extra = (360 - size.cx) / columns;                                                               \
                for (; i != self->list->columnCount; ++i)                                                            \
                {                                                                                                    \
                    int newOwn = self->columnWidths[i] + extra;                                                      \
                    int newWidget = self->list->columnWidths[i] + extra;                                             \
                    self->columnWidths[i] = newOwn;                                                                  \
                    self->list->columnWidths[i] = newWidget;                                                         \
                }                                                                                                    \
            }                                                                                                        \
        }                                                                                                            \
        if (self->width < self->buttonWidth * 2 + 30)                                                                \
            self->width = self->buttonWidth * 2 + 30;                                                                \
        int listHeight = size.cy + self->list->GetBorder() * 2;                                                           \
        if (listHeight < 200)                                                                                        \
            listHeight = 200;                                                                                        \
        else if (listHeight > 400)                                                                                   \
            listHeight = 400;                                                                                        \
        if (header)                                                                                                  \
        {                                                                                                            \
            volatile FontSize headerSize = g_deviceFonts->GetLittleTextScreenSize("Y", 0);            \
            int headerHeight = headerSize.cy;                                                                        \
            self->height = self->dialog->GetCaptionHeight() + self->buttonHeight + headerHeight + listHeight + 15;   \
            ((CDXUTControl*)self->list)->SetLocation(5, headerHeight + 5);                                           \
        }                                                                                                            \
        else                                                                                                         \
        {                                                                                                            \
            self->height = self->dialog->GetCaptionHeight() + self->buttonHeight + listHeight + 15;                  \
            ((CDXUTControl*)self->list)->SetLocation(5, 5);                                                          \
        }                                                                                                            \
        ((CDXUTControl*)self->list)->SetSize(self->width - 10, listHeight);                                          \
        self->input->SetVisible(false);                                                                              \
        self->input->SetEnabled(false);                                                                              \
        ((CDXUTControl*)self->list)->SetVisible(true);                                                               \
        ((CDXUTControl*)self->list)->SetEnabled(true);                                                               \
        ((DialogControlAccess*)self->list)->UpdateRects();                                                           \
    }

// 0x0006fa20
void CDialog::ResetDialogControls(CDXUTDialog* parent)
{
    dialog = parent;
    if (!parent)
        return;
    list = new CDXUTListBoxDL(dialog);
    dialog->AddControl((CDXUTControl*)list);
    ((CDXUTControl*)list)->SetLocation(10, 10);
    ((CDXUTControl*)list)->SetSize(width, height - 100);
    ((CDXUTControl*)list)->OnInit();
    ((CDXUTControl*)list)->GetElement(0)->TextureColor.Init(0xc8ffffff, 0xc8808080, 0);
    list->columnCount = 0;
    ((CDXUTControl*)list)->SetEnabled(false);
    ((CDXUTControl*)list)->SetVisible(false);
    dialog->AddButton(20, "BUTTON1", 10, 5, buttonWidth, buttonHeight, 0, false, 0);
    dialog->AddButton(21, "BUTTON2", 110, 5, buttonWidth, buttonHeight, 0, false, 0);
    dialog->AddIMEEditBox(19, "", 10, 175, 570, 40, true, &input);
    if (g_pConfig->GetIntValue("ime"))
    {
        CDXUTIMEEditBox::EnableImeSystem(true);
        CDXUTIMEEditBox::StaticOnCreateDevice();
    }
    input->GetElement(0)->TextureColor.Init(0xf0050505, 0xc8808080, 0);
    input->SetTextColor(0xffffffff);
    input->SetCaretColor(0xff969696);
    input->SetSelectedBackColor(0xffb92228);
    input->SetSelectedTextColor(0xff0a0a0f);
    input->SetEnabled(false);
    input->SetVisible(false);
}


// 0x0006ffb0
void CDialog::Show(int requestId, int style, const char* caption, const char* value, const char* firstButton, const char* secondButton, BOOL remote)
{
    if (requestId < 0)
    {
        if (active)
            Hide();
        return;
    }
    if (g_pInput && g_pInput->m_bEnabled)
        g_pInput->Close();
    id = requestId;
    type = style;
    serverSide = remote;
    memset(title, 0, sizeof(title));
    strncpy(title, caption, 64);
    if (text)
        free(text);
    text = (char*)calloc(1, strlen(value) + 64);
    strcpy(text, value);
    *(FontSize*)&textWidth = g_deviceFonts->GetLittleTextScreenSize(text, 0x40);
    if (strlen(caption))
    {
        FontSize titleSize = g_deviceFonts->GetTextScreenSize("Y", 0);
        // Native copies the original, untruncated caption and leaves stale caption
        // state untouched when the input caption is empty.
        dialog->SetCaptionText(caption);
        dialog->EnableCaption(true);
        dialog->SetCaptionHeight(titleSize.cy + 4);
    }
    SIZE size = {0, 0};
    int listHeight;
    switch (type)
    {
        case 0:
            width = textWidth + 40;
            height = dialog->GetCaptionHeight() + textHeight + buttonHeight + 25;
            input->SetVisible(false);
            input->SetEnabled(false);
            ((CDXUTControl*)list)->SetVisible(false);
            ((CDXUTControl*)list)->SetEnabled(false);
            break;
        case 1:
        {
            width = textWidth + 40;
            int captionHeight = dialog->GetCaptionHeight();
            height = (int)(dialog->GetFont(1)->nHeight * 1.6f + 14.0f) + textHeight + buttonHeight + captionHeight + 25;
            input->SetVisible(true);
            input->SetEnabled(true);
            input->SetPasswordMode(false);
            input->SetText("", false);
            ((CDXUTControl*)list)->SetVisible(false);
            ((CDXUTControl*)list)->SetEnabled(false);
            break;
        }
        case 3:
        {
            width = textWidth + 40;
            int captionHeight = dialog->GetCaptionHeight();
            height = (int)(dialog->GetFont(1)->nHeight * 1.6f + 14.0f) + textHeight + buttonHeight + captionHeight + 25;
            input->SetVisible(true);
            input->SetEnabled(true);
            input->SetPasswordMode(true);
            input->SetText("", false);
            ((CDXUTControl*)list)->SetVisible(false);
            ((CDXUTControl*)list)->SetEnabled(false);
            break;
        }
        case 2:
        {
            PopulateList(text, &size);
            width = size.cx + 40;
            if (width < 400)
                width = 400;
            if (width > 800)
                width = 800;
            if (width < buttonWidth * 2 + 30)
                width = buttonWidth * 2 + 30;
            int listHeight = size.cy + list->GetBorder() * 2;
            if (listHeight < 200)
                listHeight = 200;
            else if (listHeight > 400)
                listHeight = 400;
            height = dialog->GetCaptionHeight() + buttonHeight + listHeight + 15;
            ((CDXUTControl*)list)->SetLocation(5, 5);
            ((CDXUTControl*)list)->SetSize(width - 10, listHeight);
            input->SetVisible(false);
            input->SetEnabled(false);
            ((CDXUTControl*)list)->SetVisible(true);
            ((CDXUTControl*)list)->SetEnabled(true);
            ((DialogControlAccess*)list)->UpdateRects();
            break;
        }
        case 4:
            SHOW_DIALOG_TABLE(this, size, false)
            break;
        case 5:
            PopulateTable(text, &size, true);
            width = size.cx + 40;
            if (width < 400)
            {
                width = 400;
                int columns = list->columnCount;
                if (columns > 0)
                {
                    int i = 0;
                    int extra = (360 - size.cx) / columns;
                    for (; i != list->columnCount; ++i)
                    {
                        int newOwn = columnWidths[i] + extra;
                        int newWidget = list->columnWidths[i] + extra;
                        columnWidths[i] = newOwn;
                        list->columnWidths[i] = newWidget;
                    }
                }
            }
            if (width < buttonWidth * 2 + 30)
                width = buttonWidth * 2 + 30;
            listHeight = size.cy + list->GetBorder() * 2;
            if (listHeight < 200)
                listHeight = 200;
            else if (listHeight > 400)
                listHeight = 400;
            FontSize headerSize = g_deviceFonts->GetLittleTextScreenSize("Y", 0);
            height = dialog->GetCaptionHeight() + buttonHeight + headerSize.cy + listHeight + 15;
            ((CDXUTControl*)list)->SetLocation(5, headerSize.cy + 5);
            ((CDXUTControl*)list)->SetSize(width - 10, listHeight);
            input->SetVisible(false);
            input->SetEnabled(false);
            ((CDXUTControl*)list)->SetVisible(true);
            ((CDXUTControl*)list)->SetEnabled(true);
            ((DialogControlAccess*)list)->UpdateRects();
            break;
    }
    size_t secondLen = strlen(secondButton);
    CDXUTDialog* dlg = dialog;
    if (secondLen)
    {
        ((CDXUTStatic*)dlg->GetControl(20, 0))->SetText(firstButton);
        ((CDXUTStatic*)dialog->GetControl(21, 0))->SetText(secondButton);
        dialog->GetControl(21, 0)->SetVisible(true);
    }
    else
    {
        ((CDXUTStatic*)dlg->GetControl(20, 0))->SetText(firstButton);
        ((CDXUTStatic*)dialog->GetControl(21, 0))->SetText("");
        dialog->GetControl(21, 0)->SetVisible(false);
    }
    dialog->SetVisible(true);
    if (type == 1 || type == 3)
        dialog->RequestFocus(input);
    if (type == 2 || type == 4 || type == 5)
    {
        dialog->RequestFocus((CDXUTControl*)list);
        list->SelectItem(0);
    }
    Recalc();
    active = TRUE;
}

// 0x0006f860
void CDialog::Hide()
{
    g_pGame->SetCursorMode(0, FALSE);
    dialog->SetVisible(false);
    active = FALSE;
}

// 0x00070630
void CDialog::Close(char response)
{
    if (!active)
        return;
    WORD dialogId = (WORD)id;
    char reply[129];
    memset(reply, 0, sizeof(reply));
    volatile int selection = -1;
    BYTE length = 0;
    if (type == 2 || type == 4 || type == 5)
    {
        selection = list->GetSelectedIndex(-1);
        CDXUTListBoxDL* selectedList = list;
        DXUTListBoxItemDL* item = selectedList->GetItem(selectedList->GetSelectedIndex(-1));
        if (item)
            strncpy(reply, item->text, 128);
        ChatStripColorTags(reply);
        length = (BYTE)strlen(reply);
    }
    else if (type == 1 || type == 3)
    {
        strncpy(reply, input->GetText(), 128);
        length = (BYTE)strlen(reply);
    }
    if (serverSide)
    {
        RakNet::BitStream stream;
        stream.Write(dialogId);
        stream.Write((BYTE)response);
        stream.Write((short)selection);
        stream.Write(length);
        if (length)
            stream.Write(reply, length);
        (*(RakClientInterface**)g_pNetGame)->RPC((int*)">", &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
    }
    Hide();
}
