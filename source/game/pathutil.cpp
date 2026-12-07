#include "config.h"
#include "d3dhook/ID3DXFontHook.h"

#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

// 0x000b5dc0
__declspec(noinline) BOOL ClientPathExists(const char* path)
{
    struct _stat info;
    return _stat(path, &info) == 0;
}

// 0x000b5e40
int FontIsWideHexDigit(unsigned short value)
{
    return (value >= '0' && value <= '9') || (value >= 'A' && value <= 'F') || (value >= 'a' && value <= 'f');
}

// 0x000b5f90
unsigned long FontParseWideColorTag(const wchar_t* text)
{
    if (text[0] && text[0] == L'{' && text[1] && FontIsWideHexDigit(text[1]) && text[2] && FontIsWideHexDigit(text[2]) && text[3] && FontIsWideHexDigit(text[3]) && text[4] &&
        FontIsWideHexDigit(text[4]) && text[5] && FontIsWideHexDigit(text[5]) && text[6] && FontIsWideHexDigit(text[6]) && text[7] && text[7] == L'}')
    {
        wchar_t digits[17];
        memset(digits, 0, sizeof(digits));
        wcsncpy(digits, text + 1, 6);
        return wcstoul(digits, 0, 16);
    }
    return 0xffffffff;
}
