#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>

#include <memory>
#include <string>
#include <vector>

#include "IDiskProvider.h"
#include "Localization.h"

namespace du {

// Beschreibt, welcher Knoten im Baum aktuell ausgewaehlt ist.
struct Selection {
    int diskIndex = -1;    // Index in disks_, -1 = keine Auswahl
    int volumeIndex = -1;  // Index in disks_[diskIndex].volumes, -1 = das Laufwerk selbst ist gewaehlt
};

class MainWindow {
public:
    explicit MainWindow(std::unique_ptr<IDiskProvider> provider);
    ~MainWindow();

    bool Create(HINSTANCE hInstance, int nCmdShow);
    int RunMessageLoop();

private:
    static LRESULT CALLBACK WndProcTrampoline(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    static LRESULT CALLBACK DetailPanelWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    void OnCreate(HWND hwnd);
    void OnSize(int width, int height);
    void OnCommand(int commandId);
    void OnTreeSelectionChanged(HTREEITEM item);
    void OnPaintDetailPanel(HDC hdc, const RECT& client);
    void OnDestroy();

    void BuildMenu();
    void BuildToolbar(HWND parent);
    void BuildTreeView(HWND parent);
    void BuildStatusBar(HWND parent);
    void BuildDetailPanel(HWND parent);

    void RefreshDisks();
    void RepopulateTree();
    void RebuildToolbarButtons();
    void ApplyLanguageToUi();
    void SetLanguage(Language lang);

    void HandleToolbarAction(int commandId);
    void RunSimulatedAction(Str titleKey, Str messageKey);
    void SetStatusText(const std::wstring& text);
    void ToggleFullScreen();

    const DiskDevice* SelectedDisk() const;
    const VolumeInfo* SelectedVolume() const;

    static LPARAM EncodeSelection(int diskIndex, int volumeIndex);
    static Selection DecodeSelection(LPARAM lparam);

    HWND hwnd_ = nullptr;
    HWND toolbar_ = nullptr;
    HWND treeView_ = nullptr;
    HWND statusBar_ = nullptr;
    HWND detailPanel_ = nullptr;
    HMENU menuBar_ = nullptr;
    HMENU languageMenu_ = nullptr;
    HIMAGELIST toolbarImageList_ = nullptr;

    std::unique_ptr<IDiskProvider> provider_;
    std::vector<DiskDevice> disks_;
    Selection selection_;

    bool showOnlyVolumes_ = false;
    bool isFullScreen_ = false;
    WINDOWPLACEMENT savedPlacement_ = {sizeof(WINDOWPLACEMENT)};

    static constexpr wchar_t kWindowClassName[] = L"DriveUtilityMainWindow";
    static constexpr wchar_t kDetailPanelClassName[] = L"DriveUtilityDetailPanel";
};

} // namespace du
