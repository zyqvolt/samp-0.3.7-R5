#include "cmdprocs.h"
#include <NetworkTypes.h>
#include "game/game.h"
#include "gui/chatwindow.h"
#include "gui/cmdwindow.h"
#include "gui/gui.h"
#include "gui/objectedit.h"
#include "main.h"

#include <DXUT.h>
#include <DXUTgui.h>
#include <d3dx9.h>

#include <stdio.h>

// R5 0x1012de60..0x1012de80
WNDPROC g_clientPreviousWindowProcedure = 0;
DWORD g_renderScreenshotRequested = 0;
DWORD g_deviceResetMarker = 0;
DWORD g_clientInputOutsideClick = 0;
DWORD g_clientScoreboardOutsideClick = 0;
static DWORD g_subclassPad[3] = {0};

#ifdef GetSystemMetrics
#undef GetSystemMetrics
#endif
// R5 address to verify
// R5 address to verify
// 0x000e98f0
// 0x000ea7b4
// 0x000ea798

// R5 address to verify

// 0x00061650
LRESULT CALLBACK ClientWindowProcedure(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (g_clientIntegrityFailures > 10)
        return 0;
    if (message == WM_ACTIVATEAPP && wparam == 1 && g_pGame && g_gameD3DDevice && !g_pGame->IsMenuVisible() && !g_pGame->m_nCursorMode)
        g_gameD3DDevice->ShowCursor(FALSE);
    if (g_pInput)
        g_pInput->MsgProc(message, wparam, lparam);
    if (g_renderDialog)
        g_renderDialog->MsgProc(message, wparam, lparam);
    if (g_renderFirstDialog && g_pInput && g_pInput->m_bEnabled && !g_pGame->IsMenuVisible())
    {
        if (g_renderFirstDialog->MsgProc(window, message, wparam, lparam))
            return 0;
        if ((message == WM_KEYUP || message == WM_KEYDOWN) && wparam == VK_RETURN)
            return 0;
        if (message == WM_CHAR && wparam == 10)
            return 0;
    }
    else if (g_deviceScoreboard && g_guiScoreboardDialog)
    {
        if (!g_pGame->IsMenuVisible() && message == WM_KEYUP && wparam == VK_TAB)
        {
            if (*(DWORD*)g_deviceScoreboard)
                g_deviceScoreboard->Close(true);
            else if (!g_renderPanel->IsVisible())
                g_deviceScoreboard->Enable();
        }
        if (*(DWORD*)g_deviceScoreboard && !g_pGame->IsMenuVisible())
            g_guiScoreboardDialog->MsgProc(window, message, wparam, lparam);
    }
    if (g_renderSecondDialog && g_renderSecondDialog->GetVisible() && !g_pGame->IsMenuVisible())
        g_renderSecondDialog->MsgProc(window, message, wparam, lparam);
    if (g_renderDialog && g_guiServerDialog && *(DWORD*)(g_renderDialog->nativeState + 0x28) && !*(DWORD*)g_deviceScoreboard && !g_pInput->m_bEnabled &&
        !g_pGame->IsMenuVisible() && g_guiServerDialog->MsgProc(window, message, wparam, lparam))
    {
        if (message == WM_CHAR && wparam == VK_ESCAPE && !g_renderDialog->IsInputHidden())
            g_renderDialog->Close(0);
        return 0;
    }
    if (g_deviceObjectEdit)
    {
        if (((CObjectEdit*)g_deviceObjectEdit)->MsgProc(message, wparam, lparam))
            return 0;
        if (((CObjectEdit*)g_deviceObjectEdit)->IsEnabled() && message == WM_CHAR && wparam == VK_ESCAPE)
        {
            ((CObjectEdit*)g_deviceObjectEdit)->Disable(FALSE);
            return 0;
        }
    }
    if (g_renderObjectSelection)
    {
        if (g_renderObjectSelection->MsgProc(message, wparam, lparam))
            return 0;
        if (g_renderObjectSelection->enabled && message == WM_CHAR && wparam == VK_ESCAPE)
        {
            g_renderObjectSelection->Enable(FALSE);
            return 0;
        }
    }
    if (g_renderTextDrawSelection)
    {
        if (g_renderTextDrawSelection->MsgProc(message, wparam, lparam))
            return 0;
        if (g_renderTextDrawSelection->enabled && message == WM_CHAR && wparam == VK_ESCAPE)
        {
            g_renderTextDrawSelection->Disable();
            return 0;
        }
    }
    if (g_renderPanel && g_guiPanelDialog && g_renderPanel->IsVisible() && !*(DWORD*)g_deviceScoreboard && !g_pInput->m_bEnabled && !g_pGame->IsMenuVisible() &&
        g_guiPanelDialog->MsgProc(window, message, wparam, lparam))
        return 0;
    switch (message)
    {
        case WM_KEYDOWN:
            if (wparam == VK_ESCAPE)
            {
                if (g_pInput && g_pInput->m_bEnabled)
                    return 0;
                if (g_deviceScoreboard && *(DWORD*)g_deviceScoreboard)
                    return 0;
                if (g_renderDialog && *(DWORD*)(g_renderDialog->nativeState + 0x28))
                    return 0;
                if (g_renderPanel && g_renderPanel->IsVisible())
                    return 0;
                if (g_renderSecondDialog && g_renderSecondDialog->GetVisible())
                    return 0;
                if (g_deviceObjectEdit && ((CObjectEdit*)g_deviceObjectEdit)->IsEnabled())
                    return 0;
                if (g_renderObjectSelection && g_renderObjectSelection->enabled)
                    return 0;
                if (g_renderTextDrawSelection && g_renderTextDrawSelection->enabled)
                    return 0;
            }
            break;
        case WM_KEYUP:
            ClientHandleKeyRelease(wparam);
            break;
        case WM_SETCURSOR:
            if (!g_deviceResetMarker)
            {
                SetCursor(0);
                g_deviceResetMarker = 1;
            }
            return 1;
        case WM_KILLFOCUS:
            if (g_deviceScoreboard && *(DWORD*)g_deviceScoreboard)
                g_deviceScoreboard->Close(true);
            if (g_pInput && g_pInput->m_bEnabled)
                g_pInput->Close();
            if (g_renderSecondDialog && g_renderSecondDialog->GetVisible())
                g_pGame->SetCursorMode(0, TRUE);
            g_pGame->ProcessInputEnabling();
            break;
        case WM_CHAR:
            ClientHandleCharacter(wparam);
            break;
        case WM_LBUTTONDOWN:
        {
            RECT rect;
            if (g_deviceScoreboard && *(DWORD*)g_deviceScoreboard)
            {
                int x = (short)LOWORD(lparam), y = (short)HIWORD(lparam);
                g_deviceScoreboard->GetRect(&rect);
                if (x < rect.left || x > rect.right || y < rect.top || y > rect.bottom)
                {
                    g_clientScoreboardOutsideClick = 1;
                    return 0;
                }
            }
            else if (g_pInput && g_pInput->m_bEnabled && !((CObjectEdit*)g_deviceObjectEdit)->IsEnabled() && !g_renderObjectSelection->enabled)
            {
                int x = (short)LOWORD(lparam), y = (short)HIWORD(lparam);
                g_pInput->GetRect(&rect);
                if (x < rect.left || x > rect.right || y < rect.top || y > rect.bottom)
                {
                    g_clientInputOutsideClick = 1;
                    return 0;
                }
            }
            break;
        }
        case WM_SYSKEYUP:
            if (wparam == VK_RETURN)
                ClientToggleWindowedMode();
            break;
        case WM_LBUTTONUP:
            if (g_clientInputOutsideClick)
            {
                if (g_pInput && g_pInput->m_bEnabled)
                    g_pInput->Close();
                g_clientInputOutsideClick = 0;
                return 0;
            }
            if (g_clientScoreboardOutsideClick)
            {
                if (g_deviceScoreboard && *(DWORD*)g_deviceScoreboard)
                    g_deviceScoreboard->Close(true);
                g_clientScoreboardOutsideClick = 0;
                return 0;
            }
            break;
        case WM_MOUSEWHEEL:
            if (g_pInput->m_bEnabled && g_pChat->m_nMode)
            {
                g_pChat->Scroll((short)HIWORD(wparam) / 120);
                return 0;
            }
            break;
    }
    return CallWindowProcA(g_clientPreviousWindowProcedure, window, message, wparam, lparam);
}

// 0x00061590
BOOL ClientHandleCharacter(unsigned int character)
{
    if (g_pInput && g_pInput->m_bEnabled)
    {
        if (character == 27)
        {
            g_pInput->Close();
            return TRUE;
        }
    }
    else if (g_deviceScoreboard && *(DWORD*)g_deviceScoreboard)
    {
        if (character == 27)
        {
            g_deviceScoreboard->Close(true);
            return TRUE;
        }
    }
    else if (g_renderDialog && *(DWORD*)(g_renderDialog->nativeState + 0x28))
    {
        if (character == 27)
        {
            g_renderDialog->Close(0);
            return TRUE;
        }
    }
    else if ((character == 'T' || character == '`' || character == 't') && g_pInput && (!g_renderDialog || !*(DWORD*)(g_renderDialog->nativeState + 0x28)) &&
             !g_pGame->IsMenuVisible())
    {
        g_pInput->Open();
        return TRUE;
    }
    return FALSE;
}

// 0x00061310
void ClientToggleWindowedMode()
{
    // GTA SA virtual addresses: current mode C97C18, mode table C97C48, change-mode 745C70.
    BYTE* modeTable = *(BYTE**)0xc97c48;
    int* modeSlot = (int*)0xc97c18;
    int requestedMode = *modeSlot;
    const int mode = requestedMode;
    BYTE* entry = modeTable + mode * 20;
    DWORD windowed = *(DWORD*)(entry + 16) == 0;
    *(DWORD*)(entry + 16) = windowed;
    *modeSlot = -1;
    // clang-format off
    __asm {
        mov eax,0x745c70
        push requestedMode
        call eax
        add esp,4
    }
    // clang-format on
    *modeSlot = mode;
}

// 0x00062270
int ClientFindScreenshotFilename(std::string* path)
{
    path->assign(ClientGetDataDirectory());
    char candidate[260] = {0};
    int index;
    for (index = 0; index < 1000; index++)
    {
        sprintf(candidate, (*path + "\\screens\\sa-mp-%03i.png").c_str(), index);
        WIN32_FIND_DATAA data;
        HANDLE found = FindFirstFileA(candidate, &data);
        if (found == INVALID_HANDLE_VALUE)
            break;
        FindClose(found);
    }
    path->assign(candidate);
    // If all names exist, native reports1000 but retains the final999 filename.
    return index;
}

// 0x00061ec0
void ClientRefreshWindowProcedure()
{
    HWND window = (*(HWND*)0x00c97c1c);
    if (window)
    {
        g_clientPreviousWindowProcedure = (WNDPROC)GetWindowLongA(window, GWL_WNDPROC);
        if (g_clientPreviousWindowProcedure != ClientWindowProcedure)
            SetWindowLongA(window, GWL_WNDPROC, (LONG)ClientWindowProcedure);
    }
}

// 0x00061ef0
BOOL ClientInstallWindowProcedure()
{
    HWND window = (*(HWND*)0x00c97c1c);
    if (window)
    {
        SetClassLongA(window, GCL_STYLE, GetClassLongA(window, GCL_STYLE) | CS_DBLCLKS);
        HWND current = (*(HWND*)0x00c97c1c);
        if (current)
        {
            g_clientPreviousWindowProcedure = (WNDPROC)GetWindowLongA(current, GWL_WNDPROC);
            if (g_clientPreviousWindowProcedure != ClientWindowProcedure)
                SetWindowLongA(current, GWL_WNDPROC, (LONG)ClientWindowProcedure);
        }
        SetWindowTextA(window, "GTA:SA:MP");
        IsWindowUnicode(window);
        return TRUE;
    }
    return FALSE;
}

// 0x00061360
BOOL ClientHandleKeyRelease(unsigned int key)
{
    switch (key)
    {
        case VK_RETURN:
            if (g_renderDialog && *(DWORD*)(g_renderDialog->nativeState + 0x28))
            {
                g_renderDialog->Close(1);
                return FALSE;
            }
            break;
        case VK_F6:
            if (g_pInput->m_bEnabled)
                g_pInput->Close();
            else
                g_pInput->Open();
            return FALSE;
        case VK_F7:
            g_pChat->SwitchMode();
            return FALSE;
        case VK_F8:
            g_renderScreenshotRequested = 1;
            return FALSE;
        case VK_F9:
            ((CDeathWindow*)g_deviceDeathWindow)->ToggleEnabled();
            return FALSE;
        case VK_PRIOR:
            if (g_pNetGame && g_pChat && !g_pInput->IsActive())
            {
                g_pChat->PageUp();
                return FALSE;
            }
            break;
        case VK_NEXT:
            if (g_pNetGame && g_pChat && !g_pInput->IsActive())
            {
                g_pChat->PageDown();
                return FALSE;
            }
            break;
        case VK_SUBTRACT:
            if (g_clientSettings.debug)
            {
                Commands::SavePositionOnly("");
                return FALSE;
            }
            break;
        case VK_ESCAPE:
            if (g_pInput->m_bEnabled && !g_pInput->IsActive())
            {
                g_pInput->Close();
                return FALSE;
            }
            break;
        case VK_UP:
            if (g_pInput->m_bEnabled && !g_pInput->IsActive())
            {
                g_pInput->RecallUp();
                return FALSE;
            }
            break;
        case VK_DOWN:
            if (g_pInput->m_bEnabled && !g_pInput->IsActive())
                g_pInput->RecallDown();
            break;
    }
    return FALSE;
}
