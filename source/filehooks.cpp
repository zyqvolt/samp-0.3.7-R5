#include "filehooks.h"

#include "archive/ArchiveFS.h"
#include "filechecks.h"
#include "game/custommodels.h"
#include "md5.h"
#include "main.h"

#include <detours.h>

#include <ctype.h>
#include <stdio.h>
#include <string.h>

// R5 0x1012de80..0x1012e364
BOOL g_archiveRecordUsed[50] = {0};
ArchiveFileRecord g_archiveOpenRecords[50] = {0};
static DWORD g_archivePad1 = 0;
BYTE* g_archiveRealGetFileSize = 0;
BYTE* g_archiveRealSetFilePointer = 0;
BYTE* g_archiveRealCreateFileA = 0;
BYTE* g_archiveRealCreateFileAValidation = 0;
BYTE* g_archiveRealReadFile = 0;
BYTE* g_archiveRealCloseHandle = 0;
BYTE* g_archiveRealGetFileType = 0;
BYTE* g_archiveRealShowCursor = 0;
static DWORD g_archivePad2[3] = {0};
BOOL g_archiveHooksInstalled = 0;
// 0x0012df48
// 0x0012de80
// 0x0012e360
// 0x0012e334
// 0x0012e338
// 0x0012e33c
// 0x0012e344
// 0x0012e348
// 0x0012e34c
// R5 address to verify
// R5 address to verify

// R5 address to verify
int WINAPI Arch_ShowCursor(BOOL visible)
{
    return visible ? 0 : -1;
}

// 0x00062580
BOOL ArchiveIsCustomHandle(DWORD handle)
{
    return handle >= 0xff000001 && handle < 0xff000101;
}

// 0x000625a0
int ArchiveFindUnusedRecord()
{
    for (int i = 0; i != 50; i++)
        if (g_archiveRecordUsed[i] == FALSE)
            return i;
    return -1;
}

// 0x000625c0
int ArchiveFindRecord(HANDLE handle)
{
    for (int i = 0; i != 50; i++)
        if (g_archiveRecordUsed[i] == TRUE && g_archiveOpenRecords[i].handle == handle)
            return i;
    return -1;
}

// 0x000625f0
HANDLE ArchiveCreateRecord(DWORD index)
{
    int slot = ArchiveFindUnusedRecord();
    if (slot == -1)
        return 0;
    g_archiveRecordUsed[slot] = TRUE;
    g_archiveOpenRecords[slot].handle = (HANDLE)g_archiveNextHandle;
    g_archiveNextHandle += 2;
    g_archiveOpenRecords[slot].position = 0;
    g_archiveOpenRecords[slot].size = g_pArchive->GetFileSize(index);
    g_archiveOpenRecords[slot].start = g_pArchive->GetFileData(index);
    g_archiveOpenRecords[slot].current = g_archiveOpenRecords[slot].start;
    return g_archiveOpenRecords[slot].handle;
}

// 0x00062990
char* ArchiveFileNameOnly(char* path)
{
    if (path[strlen(path) - 1] == ' ')
        path[strlen(path) - 1] = 0;
    char* search = path + strlen(path);
    while (search != path)
    {
        if (*search == '/' || *search == '\\')
            return search + 1;
        --search;
    }
    return path;
}

// 0x00062a50
char* ArchiveLowercaseName(char* name)
{
    char* start = name;
    if (*name)
    {
        do
        {
            *name = (char)tolower(*name);
        }
        while (*++name);
    }
    return start;
}

// 0x00062670
BOOL WINAPI Arch_ReadFile(HANDLE file, LPVOID buffer, DWORD requested, LPDWORD read, LPOVERLAPPED overlapped)
{
    HANDLE event = 0;
    int slot;
    if (ArchiveIsCustomHandle((DWORD)file) && (slot = ArchiveFindRecord(file)) != -1)
    {
        DWORD size = g_archiveOpenRecords[slot].size;
        if (overlapped)
        {
            g_archiveOpenRecords[slot].position = overlapped->Offset;
            g_archiveOpenRecords[slot].current = (BYTE*)((DWORD)g_archiveOpenRecords[slot].start + overlapped->Offset);
            event = overlapped->hEvent;
        }
        const DWORD position = g_archiveOpenRecords[slot].position;
        if (position >= size)
        {
            if (read)
                *read = 0;
            if (event)
                SetEvent(event);
            SetLastError(ERROR_HANDLE_EOF);
            return TRUE;
        }
        DWORD end = position + requested;
        if (end >= size)
        {
            DWORD count = requested - (end - size);
            memcpy(buffer, g_archiveOpenRecords[slot].current, count);
            g_archiveOpenRecords[slot].current += count;
            g_archiveOpenRecords[slot].position += count;
            if (read)
                *read = count;
            if (event)
                SetEvent(event);
            SetLastError(ERROR_HANDLE_EOF);
            return TRUE;
        }
        {
            memcpy(buffer, g_archiveOpenRecords[slot].current, requested);
            g_archiveOpenRecords[slot].current += requested;
            g_archiveOpenRecords[slot].position += requested;
            if (read)
                *read = requested;
            if (event)
                SetEvent(event);
        }
        return TRUE;
    }
    typedef BOOL(WINAPI * Original)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
    return ((Original)g_archiveRealReadFile)(file, buffer, requested, read, overlapped);
}

// 0x000627f0
DWORD WINAPI Arch_GetFileSize(HANDLE file, PDWORD high)
{
    int slot;
    if (ArchiveIsCustomHandle((DWORD)file) && (slot = ArchiveFindRecord(file)) != -1)
    {
        if (high)
            *high = 0;
        return g_archiveOpenRecords[slot].size;
    }
    typedef DWORD(WINAPI * Original)(HANDLE, PDWORD);
    return ((Original)g_archiveRealGetFileSize)(file, high);
}

// 0x00062840
DWORD WINAPI Arch_SetFilePointer(HANDLE file, LONG distance, PLONG high, DWORD method)
{
    int slot;
    if (ArchiveIsCustomHandle((DWORD)file) && (slot = ArchiveFindRecord(file)) != -1)
    {
        if (method == FILE_BEGIN)
        {
            g_archiveOpenRecords[slot].position = distance;
            g_archiveOpenRecords[slot].current = (BYTE*)((DWORD)g_archiveOpenRecords[slot].start + (DWORD)distance);
        }
        else if (method == FILE_CURRENT)
        {
            g_archiveOpenRecords[slot].position += distance;
            g_archiveOpenRecords[slot].current = (BYTE*)((DWORD)g_archiveOpenRecords[slot].current + (DWORD)distance);
        }
        else if (method == FILE_END)
        {
            g_archiveOpenRecords[slot].position = g_archiveOpenRecords[slot].size;
            g_archiveOpenRecords[slot].current = (BYTE*)((DWORD)g_archiveOpenRecords[slot].start + g_archiveOpenRecords[slot].size);
        }
        return g_archiveOpenRecords[slot].position;
    }
    typedef DWORD(WINAPI * Original)(HANDLE, LONG, PLONG, DWORD);
    return ((Original)g_archiveRealSetFilePointer)(file, distance, high, method);
}

// 0x000628e0
BOOL WINAPI Arch_CloseHandle(HANDLE file)
{
    int slot;
    if (ArchiveIsCustomHandle((DWORD)file) && (slot = ArchiveFindRecord(file)) != -1)
    {
        g_archiveRecordUsed[slot] = FALSE;
        return TRUE;
    }
    typedef BOOL(WINAPI * Original)(HANDLE);
    return ((Original)g_archiveRealCloseHandle)(file);
}

// 0x00062920
DWORD WINAPI Arch_GetFileType(HANDLE file)
{
    int slot;
    if (ArchiveIsCustomHandle((DWORD)file) && (slot = ArchiveFindRecord(file)) != -1)
        return FILE_TYPE_DISK;
    typedef DWORD(WINAPI * Original)(HANDLE);
    return ((Original)g_archiveRealGetFileType)(file);
}

// R5 address to verify
BOOL ArchiveIsIdeOrIplExtension(const char* extension)
{
    if (((BYTE)*extension++ & 0xdf) != 'I')
        return FALSE;
    else
    {
        BYTE second = (BYTE)*extension;
        if ((((char)second | 0x20) + 7) != 'k')
        {
            if ((second & 0xdf) - 0x11 == 0x3f && ((extension[1] | 0x20) - 'k') == 1)
                return TRUE;
            else
                return FALSE;
        }
        else
            return (((BYTE)extension[1] & 0xdf) - 'E') == 0;
    }
}

// R5 address to verify
DWORD ArchiveHashLowercaseName(const char* name)
{
    DWORD hash = 0;
    const char* end = name + strlen(name);
    while (name < end)
    {
        char current = *name;
        int value;
        if (current <= 'Z' && current >= 'A')
            value = (int)current | 0x20;
        else
            value = current;
        hash += (DWORD)value;
        hash *= 0x401;
        hash ^= (DWORD)((LONG)hash >> 6);
        ++name;
    }
    hash *= 9;
    hash ^= (DWORD)((LONG)hash >> 11);
    return hash * 0x8001;
}

// R5 address to verify
char* ArchiveFileExtension(char* path)
{
    if (path[strlen(path) - 1] == ' ')
        path[strlen(path) - 1] = 0;
    char* search = path + strlen(path);
    while (search != path)
    {
        if (*search == '.')
            return search + 1;
        --search;
    }
    return path;
}

// R5 address to verify
void ArchiveCheckFileDigest(DWORD hash, HANDLE file)
{
    DWORD index = g_pArchive->GetFileIndex((DWORD)0xa848b69a);
    if (index == 0xffffffff)
        return;
    BYTE* data = g_pArchive->GetFileData(index);
    const BYTE count = *data;
    ++data;
    BYTE node = 0;
    BYTE* record;
    bool found = false;
    while (!found)
    {
        if (node >= count)
            return;
        record = data + node * 8;
        LONG key = *(LONG*)record;
        if (key == (LONG)hash)
            found = true;
        else if (key < (LONG)hash)
            node = record[5];
        else
            node = record[4];
    }
    BYTE digestIndex = record[6];
    if (digestIndex >= count)
        return;
    BYTE* expected = data + 8 * ((DWORD)count + (DWORD)digestIndex * 2);
    MD5Context context;
    MD5Init(&context);
    BYTE buffer[1024], digest[16];
    DWORD read;
    while (Arch_ReadFile(file, buffer, 1024, &read, 0) && read)
        MD5Update(&context, buffer, read);
    MD5Final(digest, &context);
    LONG high = 0;
    Arch_SetFilePointer(file, 0, &high, FILE_BEGIN);
    for (BYTE i = 0; i < 16; ++i)
        if (*(volatile BYTE*)&digest[i] != expected[i])
            break;
}

// R5 address to verify
HANDLE WINAPI Arch_CreateFileAWithValidation(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD disposition, DWORD flags, HANDLE templateFile)
{
    typedef HANDLE(WINAPI * Original)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
    HANDLE file = ((Original)g_archiveRealCreateFileAValidation)(name, access, share, security, disposition, flags, templateFile);
    if (ArchiveIsIdeOrIplExtension(ArchiveFileExtension((char*)name)))
        ArchiveCheckFileDigest(ArchiveHashLowercaseName(ArchiveLowercaseName(ArchiveFileNameOnly((char*)name))), file);
    return file;
}

// 0x00062ed0
void ArchiveComputeFileDigest(const char* filename, DWORD* digest)
{
    ArchiveNameSha1 sha;
    BYTE* buffer = (BYTE*)calloc(1, 0x8000);
    memset(digest, 0, 20);
    if (!buffer)
        return;
    FILE* file = fopen(filename, "rb");
    if (file)
    {
        while (!feof(file))
        {
            int count = (int)fread(buffer, 1, 0x8000, file);
            if (count > 0)
                sha.Input((const char*)buffer, count);
        }
        fclose(file);
        free(buffer);
        sha.Result(digest);
    }
}

// 0x00062fe0
void ArchiveComputeNameDigest(const void* data, DWORD length, DWORD* digest)
{
    ArchiveNameSha1 sha;
    memset(digest, 0, 20);
    if (IsBadReadPtr(data, length))
        return;
    sha.Input((const char*)data, length);
    sha.Result(digest);
}

#define ArchiveMatchesNameDigest(digest, tracked)                                                                                              \
    ((digest)[0] == (tracked)[0] && (digest)[1] == (tracked)[1] && (digest)[2] == (tracked)[2] && (digest)[3] == (tracked)[3] &&                     \
     (digest)[4] == (tracked)[4])

// 0x00062a80
void ArchivePublishNameDigest(const DWORD* digest)
{
    if (ArchiveMatchesNameDigest(digest, g_archiveTrackedNameDigests[0]) && g_pGame)
        g_pGame->IncrementTrackedNameDigestMatches();
    if (ArchiveMatchesNameDigest(digest, g_archiveTrackedNameDigests[1]) && g_pGame)
        g_pGame->IncrementTrackedNameDigestMatches();
    if (ArchiveMatchesNameDigest(digest, g_archiveTrackedNameDigests[2]) && g_pGame)
        g_pGame->IncrementTrackedNameDigestMatches();
}

// 0x00062e20
DWORD __cdecl CustomModelCrc(DWORD seed, const void* data, DWORD length)
{
    DWORD crc = ~seed;
    const BYTE* bytes = (const BYTE*)data;
    while (length--)
    {
        crc = (crc >> 8) ^ g_customCrcTable[(crc ^ *bytes++) & 0xff];
    }
    return ~crc;
}

// 0x00062e50
DWORD __cdecl CustomModelFileCrc(const char* filename)
{
    DWORD crc = 0;
    FILE* file = fopen(filename, "rb");
    if (!file)
        return crc;
    BYTE data[1024];
    while (!(file->_flag & _IOEOF))
    {
        DWORD length = (DWORD)fread(data, 1, 1024, file);
        crc = CustomModelCrc(crc, data, length);
    }
    fclose(file);
    return crc;
}


// 0x00062b50
HANDLE WINAPI Arch_CreateFileA(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD disposition, DWORD flags, HANDLE templateFile)
{
    DWORD index = g_pArchive->GetFileIndex(ArchiveFileNameOnly((char*)name));
    if (index != 0xffffffff)
    {
        HANDLE handle = ArchiveCreateRecord(index);
        char fileName[MAX_PATH + 4];
        DWORD digest[5];
        strcpy(fileName, ArchiveFileNameOnly((char*)name));
        ArchiveLowercaseName(fileName);
        ArchiveComputeNameDigest(fileName, strlen(fileName), digest);
        ArchivePublishNameDigest(digest);
        return handle;
    }
    typedef HANDLE(WINAPI * Original)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
    return ((Original)g_archiveRealCreateFileA)(name, access, share, security, disposition, flags, templateFile);
}

// R5 address to verify
void ArchiveInstallCursorHook()
{
    g_archiveRealShowCursor = DetourFunction(DetourFindFunction("user32.dll", "ShowCursor"), (BYTE*)Arch_ShowCursor);
}


// 0x00062ca0
void ArchiveInstallFileHooks()
{
    if (g_archiveHooksInstalled)
        return;
    memset(g_archiveOpenRecords, 0, 1000);
    memset(g_archiveRecordUsed, 0, 200);
    g_archiveRealCreateFileA = DetourFunction(DetourFindFunction("kernel32.dll", "CreateFileA"), (BYTE*)Arch_CreateFileA);
    g_archiveRealReadFile = DetourFunction(DetourFindFunction("kernel32.dll", "ReadFile"), (BYTE*)Arch_ReadFile);
    g_archiveRealGetFileSize = DetourFunction(DetourFindFunction("kernel32.dll", "GetFileSize"), (BYTE*)Arch_GetFileSize);
    g_archiveRealSetFilePointer = DetourFunction(DetourFindFunction("kernel32.dll", "SetFilePointer"), (BYTE*)Arch_SetFilePointer);
    g_archiveRealCloseHandle = DetourFunction(DetourFindFunction("kernel32.dll", "CloseHandle"), (BYTE*)Arch_CloseHandle);
    g_archiveRealGetFileType = DetourFunction(DetourFindFunction("kernel32.dll", "GetFileType"), (BYTE*)Arch_GetFileType);
    g_archiveHooksInstalled = TRUE;
}


// 0x00062d90
void ArchiveRemoveHooks()
{
    if (!g_archiveHooksInstalled)
        return;
    DetourRemove(g_archiveRealCreateFileA, (BYTE*)Arch_CreateFileA);
    DetourRemove(g_archiveRealReadFile, (BYTE*)Arch_ReadFile);
    DetourRemove(g_archiveRealGetFileSize, (BYTE*)Arch_GetFileSize);
    DetourRemove(g_archiveRealSetFilePointer, (BYTE*)Arch_SetFilePointer);
    DetourRemove(g_archiveRealCloseHandle, (BYTE*)Arch_CloseHandle);
    DetourRemove(g_archiveRealGetFileType, (BYTE*)Arch_GetFileType);
    DetourRemove(g_archiveRealShowCursor, (BYTE*)Arch_ShowCursor);
    g_archiveHooksInstalled = FALSE;
}



// R5 address to verify
char* GetSHA1Result(unsigned int* digest, char* buffer)
{
    sprintf(buffer, "%08X%08X%08X%08X%08X", digest[4], digest[2], digest[3], digest[1], digest[0]);
    return buffer;
}


