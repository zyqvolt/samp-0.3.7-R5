#include "game/scripting.h"
#include <NetworkTypes.h>

#include "gui/chatwindow.h"
#include "main.h"

#include <stdarg.h>
#include <string.h>

// R5 0x1026b410..0x1026b568
DWORD* g_scriptVariables[18] = {0};
BYTE g_scriptBuffer[256] = {0};
CRunningScript* g_scriptThread = 0;
DWORD g_scriptLastOpcode = 0;
BOOL g_scriptLocalDebug = 0;
static DWORD g_scriptPad1 = 0;
// 0x0026b558
// 0x0026b458
// R5 address to verify
// 0x0026b55c
// 0x0026b560

// 0x001173b8
FARPROC g_scriptProcessOneCommand = (FARPROC)0x469eb0;
// R5 address to verify

// 0x000b2550
void Scripting::Initialize()
{
    g_scriptThread = (CRunningScript*)operator new(224);
    memset(g_scriptThread, 0, 224);
}

// 0x000b22d0
__declspec(naked) DWORD Scripting::ExecBuffer()
{
    // The backend receives the script thread in ECX and can replace it.
    // clang-format off
    __asm {
        mov dword ptr [g_scriptLocalDebug],1
        mov eax,offset g_scriptBuffer
        mov ecx,g_scriptThread
        mov [ecx+0x14],eax
        call g_scriptProcessOneCommand
        mov ecx,g_scriptThread
        mov eax,[ecx+0xc5]
        mov dword ptr [g_scriptLocalDebug],0
        ret
    }
    // clang-format on
}

// 0x000b2310
DWORD __cdecl Scripting::ProcessCommand(const OpcodeInfo* command, ...)
{
    va_list args;
    const char* format = command->parameters;
    va_start(args, command);
    memcpy(g_scriptBuffer, &command->opcode, 2);
    int position = 2;
    WORD variables = 0;
    for (int i = 0; i < 18; i++)
        ((DWORD*)(g_scriptThread->opaque + 0x3c))[i] = 0;
    g_scriptLastOpcode = command->opcode;
    while (*format)
    {
        switch (*format)
        {
            case 'i':
            {
                int value = va_arg(args, int);
                g_scriptBuffer[position] = 1;
                position++;
                memcpy(&g_scriptBuffer[position], &value, 4);
                position += 4;
                break;
            }
            case 'f':
            {
                float value = (float)va_arg(args, double);
                g_scriptBuffer[position] = 6;
                position++;
                memcpy(&g_scriptBuffer[position], &value, 4);
                position += 4;
                break;
            }
            case 'v':
            {
                DWORD* value = va_arg(args, DWORD*);
                g_scriptBuffer[position] = 3;
                position++;
                g_scriptVariables[variables] = value;
                ((DWORD*)(g_scriptThread->opaque + 0x3c))[variables] = *value;
                memcpy(&g_scriptBuffer[position], &variables, 2);
                position += 2;
                variables++;
                break;
            }
            case 's':
            {
                char* text = va_arg(args, char*);
                unsigned char length = (unsigned char)strlen(text);
                g_scriptBuffer[position] = 14;
                position++;
                g_scriptBuffer[position] = length;
                position++;
                memcpy(&g_scriptBuffer[position], text, length);
                position += length;
                break;
            }
            case 'z':
            {
                g_scriptBuffer[position] = 0;
                position++;
                break;
            }
            default:
            {
                return 0;
            }
        }
        ++format;
    }
    va_end(args);

    DWORD result = 0;
    __try
    {
        result = ExecBuffer();
        if (variables)
        {
            for (int i = 0; i < variables; i++)
                *g_scriptVariables[i] = ((DWORD*)(g_scriptThread->opaque + 0x3c))[i];
        }
    }
    __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "opcode")) {}
    return result;
}
