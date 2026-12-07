#ifndef AUDIOSTREAM_H
#define AUDIOSTREAM_H

#include <windows.h>
struct CVector;
class CAudioStream
{
public:
    CAudioStream() { initialized = 0; }
    BYTE initialized;
    // 0x00066480
    BOOL Reset();
    // Descriptive static coordinator; native entry consumes no this pointer.
    // R5 address to verify
    static void Update3D();
    // 0x00066960
    BOOL Play(const char* url, float x, float y, float z, float radius, bool spatial);
    // CRT _beginthread entry; native ignores its argument and returns normally.
    // 0x00066700
    static void __cdecl Worker(void* argument);
    // 0x00066560
    BOOL Stop(bool wait);
    // Descriptive static helpers; native metadata entry consumes no this pointer.
    // 0x000665c0
    static void ReadMetadata();
    // BASS SYNCPROC ABI; all callback arguments are ignored by the original.
    // 0x000666f0
    static void CALLBACK MetadataSync(DWORD handle, DWORD channel, DWORD data, void* user);
    // 0x00066ab0
    void DrawInfo();
    // 0x00066a80
    void ControlGameRadio();
};
// Descriptive coordinate adapters; preserve sequential stores when input/output alias.
// R5 address to verify
void __cdecl AudioStreamSwapYZNegateX(const CVector* input, CVector* output);
// R5 address to verify
void __cdecl AudioStreamSwapNegateYZ(const CVector* input, CVector* output);
// Proven 257-byte clear regions in native metadata writers.
// 0x0012e5a8
extern char g_audioStreamTitle[257];
// 0x0012e398
extern char g_audioStreamStation[257];
// 0x000e9bb8
// 0x0012e7b4
extern DWORD g_audioStreamHandle;
// 0x001027c8
extern char g_audioStreamAgent[10];
// Observed radio-control gate; stream start/stop writers remain to be recovered.
// 0x0012e7b8
extern BYTE g_audioStreamRadioActive;
// 0x001027d2
extern BYTE g_audioStreamStopRequested;
// 0x000e9bd0
// 0x000e9bc8
// 0x000e9bc0
// 0x000e6548
// R5 address to verify
extern char g_audioStreamUrl[257];
// R5 address to verify
extern char g_audioStreamStationUrl[257];
// R5 address to verify
extern CVector g_audioStreamPosition;
// R5 address to verify
extern BYTE g_audioStreamSpatial;
// 0x001027d4
extern float g_audioStreamRadius;
// 0x000e9bb4
// R5 address to verify
// 0x000e9bf0
// 0x000e9be4
// 0x000e9c10
// 0x000e9bfc
// 0x000e9c60
extern const char g_audioStreamOffsetFormat[45];
// 0x000e9c3c
// 0x000e9c1c

#endif // AUDIOSTREAM_H
