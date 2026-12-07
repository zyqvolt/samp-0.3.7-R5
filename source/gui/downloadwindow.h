#ifndef DOWNLOADWINDOW_H
#define DOWNLOADWINDOW_H

#include <windows.h>

#include <static_assert.h>

struct IDirect3DDevice9;
class CDXUTDialog;
#pragma pack(push, 1)
// Packed download record.
struct DownloadRecord
{
    DWORD row;
    BYTE type;
    DWORD id;
    BYTE status;
    DWORD downloaded, total;
};
STATIC_ASSERT(sizeof(DownloadRecord) == 18);
// The record storage is the first subobject of the window.
struct DownloadRecordStorage
{
    BYTE nativeState[0x260];

    DownloadRecordStorage()
    {
        *(DWORD*)nativeState = 0;
        *(DWORD*)(nativeState + 4) = 0;
    }
    ~DownloadRecordStorage();
    bool ResizeRecords(DWORD count);
};

class CDownloadWindow : public DownloadRecordStorage
{
public:
    // First two window DWORDs are a specialized pointer-array view.
    // R5 address to verify
    DownloadRecord* GetRecord(DWORD index);
    // R5 address to verify
    int GetFilesCount();
    // Window state DWORD 12 (cleared by Hide).
    BOOL IsVisible() { return *(DWORD*)(nativeState + 0x30); }
    // R5 address to verify
    // R5 address to verify
    void TrimRecords();
    // 0x0006abd0
    int FindRecord(DWORD id);
    // R5 address to verify
    void ResetRecordStorage();
    // 0x0006ac10
    int AddRecord(DownloadRecord* record);
    // 0x0006ac70
    bool RemoveRecord(DWORD index);
    // 0x0006aca0
    void ClearRecords();
    // 0x0006ace0
    void UpdateRecord(BYTE type, DWORD id, BYTE status, DWORD downloaded, DWORD total, int error, const char* detail);
    // 0x0006b0d0
    void Hide();
    // 0x0006afd0
    CDownloadWindow(IDirect3DDevice9* device);
    // 0x0006a750
    BOOL MsgProc(UINT uMsg, WPARAM wParam, LPARAM lParam);
    // Also lays out the dialog and list control.
    // 0x0006a760
    void ResetFonts();
    // 0x0006a840
    void GetRect(RECT* out);
    // 0x0006a870
    void Show(DWORD mode);
    // 0x0006a910
    void Draw();
    // 0x0006aac0
    void ResetDialogControls(CDXUTDialog* dialog);
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(CDownloadWindow) == 0x260);
// 0x000ea354
extern const char g_downloadWindowTitle[18];
// 0x000ea3ec
// 0x000ea3e4
// 0x000ea3dc
// 0x000ea3d8
// 0x000ea3d0
// 0x000ea3b8
// 0x000ea3a0
// 0x000ea390
// 0x000ea368
// 0x000e98e0

#endif // DOWNLOADWINDOW_H
