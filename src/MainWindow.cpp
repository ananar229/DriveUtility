#include "MainWindow.h"

#include <commctrl.h>
#include <shellapi.h>

#include <algorithm>
#include <cwchar>

#include "Settings.h"
#include "resource.h"

namespace du {

namespace {

constexpr int kSidebarWidth = 260;
constexpr int kToolbarIconSize = 22;
constexpr COLORREF kMaskColor = RGB(255, 0, 255);
constexpr COLORREF kColorUsed = RGB(74, 144, 226);
constexpr COLORREF kColorFree = RGB(216, 220, 226);
constexpr COLORREF kColorLabel = RGB(110, 114, 122);
constexpr COLORREF kColorDivider = RGB(224, 224, 228);

std::wstring FormatBytesDecimal(std::uint64_t bytes) {
    static const wchar_t* kUnits[] = {L"Bytes", L"KB", L"MB", L"GB", L"TB", L"PB"};
    double value = static_cast<double>(bytes);
    int unitIndex = 0;
    while (value >= 1000.0 && unitIndex < 5) {
        value /= 1000.0;
        ++unitIndex;
    }
    wchar_t buffer[64];
    if (unitIndex == 0) {
        swprintf(buffer, 64, L"%.0f %s", value, kUnits[unitIndex]);
    } else {
        swprintf(buffer, 64, L"%.2f %s", value, kUnits[unitIndex]);
    }
    return buffer;
}

const wchar_t* ConnectionToStr(ConnectionType connection) {
    switch (connection) {
        case ConnectionType::Usb: return Tr(Str::ConnectionUsb);
        case ConnectionType::FireWire: return Tr(Str::ConnectionFireWire);
        case ConnectionType::Thunderbolt: return Tr(Str::ConnectionThunderbolt);
        case ConnectionType::SdCard: return Tr(Str::ConnectionSdCard);
        case ConnectionType::Internal: return Tr(Str::ConnectionInternal);
        case ConnectionType::Network: return Tr(Str::ConnectionNetwork);
        case ConnectionType::Virtual: return Tr(Str::ConnectionVirtual);
        default: return Tr(Str::ConnectionUnknown);
    }
}

const wchar_t* PartitionStyleToStr(PartitionStyle style) {
    switch (style) {
        case PartitionStyle::Mbr: return Tr(Str::PartitionMapMbr);
        case PartitionStyle::Gpt: return Tr(Str::PartitionMapGpt);
        default: return Tr(Str::PartitionMapUnknown);
    }
}

const wchar_t* SmartStatusToStr(SmartStatus status) {
    switch (status) {
        case SmartStatus::Verified: return Tr(Str::SmartVerified);
        case SmartStatus::Failing: return Tr(Str::SmartFailing);
        case SmartStatus::NotSupported: return Tr(Str::SmartNotSupported);
        default: return Tr(Str::SmartUnknown);
    }
}

// Zeichnet ein einfaches, selbst generiertes Symbol fuer ein Toolbar-Icon.
// Es werden bewusst nur elementare GDI-Primitiven verwendet, damit dies
// identisch unter Windows und ReactOS funktioniert.
void DrawToolbarGlyph(HDC hdc, const RECT& r, int glyphIndex) {
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(60, 63, 68));
    HGDIOBJ oldPen = SelectObject(hdc, pen);
    HBRUSH brush = CreateSolidBrush(RGB(60, 63, 68));
    HGDIOBJ oldBrush = SelectObject(hdc, brush);
    SetBkMode(hdc, TRANSPARENT);

    const int cx = (r.left + r.right) / 2;
    const int cy = (r.top + r.bottom) / 2;

    switch (glyphIndex) {
        case 0: // View: drei horizontale Linien
            for (int i = -1; i <= 1; ++i) {
                MoveToEx(hdc, r.left + 2, cy + i * 6, nullptr);
                LineTo(hdc, r.right - 2, cy + i * 6);
            }
            break;
        case 1: { // First Aid: rotes Kreuz
            HBRUSH red = CreateSolidBrush(RGB(214, 69, 65));
            SelectObject(hdc, red);
            Rectangle(hdc, cx - 2, r.top + 2, cx + 2, r.bottom - 2);
            Rectangle(hdc, r.left + 2, cy - 2, r.right - 2, cy + 2);
            DeleteObject(red);
            break;
        }
        case 2: { // Partition: zweigeteiltes Rechteck
            Rectangle(hdc, r.left + 1, r.top + 4, cx, r.bottom - 4);
            HBRUSH gray = CreateSolidBrush(RGB(180, 184, 190));
            SelectObject(hdc, gray);
            Rectangle(hdc, cx, r.top + 4, r.right - 1, r.bottom - 4);
            DeleteObject(gray);
            break;
        }
        case 3: // Erase: Kreis mit Diagonale
            SelectObject(hdc, GetStockObject(NULL_BRUSH));
            Ellipse(hdc, r.left + 2, r.top + 2, r.right - 2, r.bottom - 2);
            MoveToEx(hdc, r.left + 4, r.bottom - 4, nullptr);
            LineTo(hdc, r.right - 4, r.top + 4);
            break;
        case 4: // Restore: kreisfoermiger Pfeil
            SelectObject(hdc, GetStockObject(NULL_BRUSH));
            Arc(hdc, r.left + 2, r.top + 2, r.right - 2, r.bottom - 2, cx, r.top + 2, r.left + 2, cy);
            {
                POINT arrow[3] = {{r.left + 2, cy - 4}, {r.left + 6, cy}, {r.left - 1 + 3, cy + 4}};
                SelectObject(hdc, brush);
                Polygon(hdc, arrow, 3);
            }
            break;
        case 5: { // Mount/Unmount: Dreieck ueber Linie (Auswurf-Symbol)
            POINT triangle[3] = {{cx - 6, cy - 2}, {cx + 6, cy - 2}, {cx, cy - 9}};
            Polygon(hdc, triangle, 3);
            MoveToEx(hdc, cx - 7, cy + 4, nullptr);
            LineTo(hdc, cx + 7, cy + 4);
            MoveToEx(hdc, cx + 7, cy + 4, nullptr);
            LineTo(hdc, cx + 7, cy + 2);
            MoveToEx(hdc, cx - 7, cy + 4, nullptr);
            LineTo(hdc, cx - 7, cy + 2);
            break;
        }
        case 6: { // Info: Kreis mit "i"
            SelectObject(hdc, GetStockObject(NULL_BRUSH));
            Ellipse(hdc, r.left + 2, r.top + 2, r.right - 2, r.bottom - 2);
            RECT textRect = r;
            HFONT font = CreateFontW(14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                      OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                      DEFAULT_PITCH, L"Segoe UI");
            HGDIOBJ oldFont = SelectObject(hdc, font);
            SetTextColor(hdc, RGB(60, 63, 68));
            DrawTextW(hdc, L"i", 1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            SelectObject(hdc, oldFont);
            DeleteObject(font);
            break;
        }
        default:
            break;
    }

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

HBITMAP CreateGlyphBitmap(int glyphIndex) {
    HDC screenDc = GetDC(nullptr);
    HDC memDc = CreateCompatibleDC(screenDc);
    HBITMAP bitmap = CreateCompatibleBitmap(screenDc, kToolbarIconSize, kToolbarIconSize);
    HGDIOBJ oldBitmap = SelectObject(memDc, bitmap);

    RECT full = {0, 0, kToolbarIconSize, kToolbarIconSize};
    HBRUSH maskBrush = CreateSolidBrush(kMaskColor);
    FillRect(memDc, &full, maskBrush);
    DeleteObject(maskBrush);

    DrawToolbarGlyph(memDc, full, glyphIndex);

    SelectObject(memDc, oldBitmap);
    DeleteDC(memDc);
    ReleaseDC(nullptr, screenDc);
    return bitmap;
}

// Zeichnet das grosse Laufwerkssymbol im Detailbereich.
void DrawDiskIcon(HDC hdc, const RECT& r, bool internal) {
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(150, 154, 160));
    HGDIOBJ oldPen = SelectObject(hdc, pen);
    HBRUSH bodyBrush = CreateSolidBrush(internal ? RGB(58, 63, 71) : RGB(90, 96, 105));
    HGDIOBJ oldBrush = SelectObject(hdc, bodyBrush);

    RoundRect(hdc, r.left, r.top, r.right, r.bottom, 10, 10);

    HBRUSH stripeBrush = CreateSolidBrush(RGB(142, 151, 163));
    SelectObject(hdc, stripeBrush);
    const int stripeTop = r.top + (r.bottom - r.top) / 3;
    RoundRect(hdc, r.left, r.top, r.right, stripeTop + 4, 10, 10);
    DeleteObject(stripeBrush);

    HBRUSH dotBrush = CreateSolidBrush(RGB(91, 147, 245));
    SelectObject(hdc, dotBrush);
    const int dotSize = (r.bottom - r.top) / 6;
    Ellipse(hdc, r.right - dotSize * 2, r.bottom - dotSize * 2, r.right - dotSize / 2,
            r.bottom - dotSize / 2);
    DeleteObject(dotBrush);

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(bodyBrush);
    DeleteObject(pen);
}

} // namespace

constexpr wchar_t MainWindow::kWindowClassName[];
constexpr wchar_t MainWindow::kDetailPanelClassName[];

MainWindow::MainWindow(std::unique_ptr<IDiskProvider> provider) : provider_(std::move(provider)) {}

MainWindow::~MainWindow() {
    if (toolbarImageList_) {
        ImageList_Destroy(toolbarImageList_);
    }
}

LPARAM MainWindow::EncodeSelection(int diskIndex, int volumeIndex) {
    return (static_cast<LPARAM>(diskIndex + 1) << 16) | static_cast<LPARAM>(volumeIndex + 1);
}

Selection MainWindow::DecodeSelection(LPARAM lparam) {
    Selection selection;
    selection.diskIndex = static_cast<int>((lparam >> 16) & 0xFFFF) - 1;
    selection.volumeIndex = static_cast<int>(lparam & 0xFFFF) - 1;
    return selection;
}

const DiskDevice* MainWindow::SelectedDisk() const {
    if (selection_.diskIndex < 0 || selection_.diskIndex >= static_cast<int>(disks_.size())) {
        return nullptr;
    }
    return &disks_[static_cast<size_t>(selection_.diskIndex)];
}

const VolumeInfo* MainWindow::SelectedVolume() const {
    const DiskDevice* disk = SelectedDisk();
    if (!disk || selection_.volumeIndex < 0 ||
        selection_.volumeIndex >= static_cast<int>(disk->volumes.size())) {
        return nullptr;
    }
    return &disk->volumes[static_cast<size_t>(selection_.volumeIndex)];
}

LRESULT CALLBACK MainWindow::WndProcTrampoline(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    MainWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto* createStruct = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<MainWindow*>(createStruct->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = hwnd;
    } else {
        self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (self) {
        return self->WndProc(hwnd, msg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT MainWindow::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            OnCreate(hwnd);
            return 0;
        case WM_SIZE:
            OnSize(LOWORD(lParam), HIWORD(lParam));
            return 0;
        case WM_COMMAND:
            OnCommand(LOWORD(wParam));
            return 0;
        case WM_NOTIFY: {
            auto* header = reinterpret_cast<LPNMHDR>(lParam);
            if (header->hwndFrom == treeView_ && header->code == TVN_SELCHANGEDW) {
                auto* changeInfo = reinterpret_cast<LPNMTREEVIEWW>(lParam);
                OnTreeSelectionChanged(changeInfo->itemNew.hItem);
            }
            return 0;
        }
        case WM_DESTROY:
            OnDestroy();
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

LRESULT CALLBACK MainWindow::DetailPanelWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_NCCREATE) {
        auto* createStruct = reinterpret_cast<CREATESTRUCTW*>(lParam);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(createStruct->lpCreateParams));
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }

    auto* self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    if (msg == WM_ERASEBKGND) {
        return 1;
    }
    if (msg == WM_PAINT && self) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT client;
        GetClientRect(hwnd, &client);
        self->OnPaintDetailPanel(hdc, client);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

bool MainWindow::Create(HINSTANCE hInstance, int nCmdShow) {
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = &MainWindow::WndProcTrampoline;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_3DFACE + 1);
    wc.lpszClassName = kWindowClassName;
    wc.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_APPICON));
    wc.hIconSm = wc.hIcon;
    if (!RegisterClassExW(&wc)) {
        return false;
    }

    WNDCLASSEXW detailClass = {};
    detailClass.cbSize = sizeof(detailClass);
    detailClass.style = CS_HREDRAW | CS_VREDRAW;
    detailClass.lpfnWndProc = &MainWindow::DetailPanelWndProc;
    detailClass.hInstance = hInstance;
    detailClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    detailClass.hbrBackground = nullptr;
    detailClass.lpszClassName = kDetailPanelClassName;
    RegisterClassExW(&detailClass);

    hwnd_ = CreateWindowExW(0, kWindowClassName, Tr(Str::AppTitle), WS_OVERLAPPEDWINDOW,
                             CW_USEDEFAULT, CW_USEDEFAULT, 980, 620, nullptr, nullptr, hInstance, this);
    if (!hwnd_) {
        return false;
    }

    ShowWindow(hwnd_, nCmdShow);
    UpdateWindow(hwnd_);
    return true;
}

int MainWindow::RunMessageLoop() {
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

void MainWindow::OnCreate(HWND hwnd) {
    std::wstring savedCode;
    if (GetSettingsStore().GetString(L"Language", savedCode)) {
        Localization::Instance().SetLanguage(Localization::CodeToLanguage(savedCode));
    }

    BuildMenu();
    BuildToolbar(hwnd);
    BuildTreeView(hwnd);
    BuildStatusBar(hwnd);
    BuildDetailPanel(hwnd);

    RefreshDisks();
    SetStatusText(Tr(Str::StatusReady));

    // CreateWindowEx/ShowWindow senden nicht zuverlaessig ein initiales WM_SIZE,
    // daher hier einmalig manuell layouten (sonst bleiben TreeView/Statusleiste/
    // Detailbereich auf ihrer 0x0-Erstellungsgroesse stehen).
    RECT client;
    GetClientRect(hwnd, &client);
    OnSize(client.right, client.bottom);
}

void MainWindow::BuildMenu() {
    HMENU oldMenu = menuBar_;

    menuBar_ = CreateMenu();

    // Datei
    HMENU newImageMenu = CreatePopupMenu();
    AppendMenuW(newImageMenu, MF_STRING, IDM_FILE_NEW_IMAGE_BLANK, Tr(Str::MenuFileNewImageBlank));

    HMENU fileMenu = CreatePopupMenu();
    AppendMenuW(fileMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(newImageMenu), Tr(Str::MenuFileNewImage));
    AppendMenuW(fileMenu, MF_STRING, IDM_FILE_OPEN_IMAGE, Tr(Str::MenuFileOpenImage));
    AppendMenuW(fileMenu, MF_STRING, IDM_FILE_CLOSE, Tr(Str::MenuFileClose));
    AppendMenuW(fileMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(fileMenu, MF_STRING, IDM_FILE_GET_INFO, Tr(Str::MenuFileGetInfo));
    AppendMenuW(fileMenu, MF_STRING, IDM_FILE_SHOW_IN_EXPLORER, Tr(Str::MenuFileShowInExplorer));
    AppendMenuW(fileMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(fileMenu, MF_STRING, IDM_FILE_RUN_FIRST_AID, Tr(Str::MenuFileRunFirstAid));
    AppendMenuW(fileMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(fileMenu, MF_STRING, IDM_FILE_RENAME, Tr(Str::MenuFileRename));
    AppendMenuW(fileMenu, MF_STRING, IDM_FILE_EJECT, Tr(Str::ToolbarUnmount));
    AppendMenuW(menuBar_, MF_POPUP, reinterpret_cast<UINT_PTR>(fileMenu), Tr(Str::MenuFile));

    // Bearbeiten
    HMENU editMenu = CreatePopupMenu();
    AppendMenuW(editMenu, MF_STRING, IDM_EDIT_RESTORE, Tr(Str::ToolbarRestore));
    AppendMenuW(editMenu, MF_STRING, IDM_EDIT_PARTITION, Tr(Str::ToolbarPartition));
    AppendMenuW(editMenu, MF_STRING, IDM_EDIT_ERASE, Tr(Str::ToolbarErase));
    AppendMenuW(editMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(editMenu, MF_STRING | MF_GRAYED, IDM_EDIT_UNDO, Tr(Str::MenuEditUndo));
    AppendMenuW(editMenu, MF_STRING | MF_GRAYED, IDM_EDIT_REDO, Tr(Str::MenuEditRedo));
    AppendMenuW(editMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(editMenu, MF_STRING | MF_GRAYED, IDM_EDIT_CUT, Tr(Str::MenuEditCut));
    AppendMenuW(editMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(editMenu, MF_STRING | MF_GRAYED, IDM_EDIT_COPY, Tr(Str::MenuEditCopy));
    AppendMenuW(editMenu, MF_STRING | MF_GRAYED, IDM_EDIT_PASTE, Tr(Str::MenuEditPaste));
    AppendMenuW(editMenu, MF_STRING | MF_GRAYED, IDM_EDIT_DELETE, Tr(Str::MenuEditDelete));
    AppendMenuW(editMenu, MF_STRING | MF_GRAYED, IDM_EDIT_SELECT_ALL, Tr(Str::MenuEditSelectAll));
    AppendMenuW(menuBar_, MF_POPUP, reinterpret_cast<UINT_PTR>(editMenu), Tr(Str::MenuEdit));

    // Images
    HMENU imagesMenu = CreatePopupMenu();
    AppendMenuW(imagesMenu, MF_STRING, IDM_IMG_VERIFY, Tr(Str::MenuImagesVerify));
    AppendMenuW(imagesMenu, MF_STRING, IDM_IMG_ADD_CHECKSUM, Tr(Str::MenuImagesAddChecksum));
    AppendMenuW(imagesMenu, MF_STRING, IDM_IMG_CONVERT, Tr(Str::MenuImagesConvert));
    AppendMenuW(imagesMenu, MF_STRING, IDM_IMG_RESIZE, Tr(Str::MenuImagesResize));
    AppendMenuW(imagesMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(imagesMenu, MF_STRING, IDM_IMG_SCAN_RESTORE, Tr(Str::MenuImagesScanForRestore));
    AppendMenuW(menuBar_, MF_POPUP, reinterpret_cast<UINT_PTR>(imagesMenu), Tr(Str::MenuImages));

    // View
    HMENU viewMenu = CreatePopupMenu();
    AppendMenuW(viewMenu, MF_STRING | (showOnlyVolumes_ ? MF_CHECKED : MF_UNCHECKED), IDM_VIEW_ONLY_VOLUMES,
                Tr(Str::MenuViewOnlyVolumes));
    AppendMenuW(viewMenu, MF_STRING | (!showOnlyVolumes_ ? MF_CHECKED : MF_UNCHECKED), IDM_VIEW_ALL_DEVICES,
                Tr(Str::MenuViewAllDevices));
    AppendMenuW(viewMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(viewMenu, MF_STRING, IDM_VIEW_HIDE_SIDEBAR, Tr(Str::MenuViewHideSidebar));
    AppendMenuW(viewMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(viewMenu, MF_STRING, IDM_VIEW_HIDE_TOOLBAR, Tr(Str::MenuViewHideToolbar));
    AppendMenuW(viewMenu, MF_STRING | MF_GRAYED, IDM_VIEW_CUSTOMIZE_TOOLBAR, Tr(Str::MenuViewCustomizeToolbar));
    AppendMenuW(viewMenu, MF_STRING, IDM_VIEW_FULLSCREEN, Tr(Str::MenuViewFullScreen));
    AppendMenuW(menuBar_, MF_POPUP, reinterpret_cast<UINT_PTR>(viewMenu), Tr(Str::ToolbarView));

    // Hilfe
    languageMenu_ = CreatePopupMenu();
    const Language current = Localization::Instance().GetLanguage();
    struct LangEntry { int id; Str label; Language lang; };
    const LangEntry entries[] = {
        {IDM_LANG_DE, Str::MenuLanguageGerman, Language::German},
        {IDM_LANG_EN, Str::MenuLanguageEnglish, Language::English},
        {IDM_LANG_FR, Str::MenuLanguageFrench, Language::French},
        {IDM_LANG_IT, Str::MenuLanguageItalian, Language::Italian},
        {IDM_LANG_ES, Str::MenuLanguageSpanish, Language::Spanish},
    };
    for (const auto& entry : entries) {
        UINT flags = MF_STRING | (entry.lang == current ? MF_CHECKED : MF_UNCHECKED);
        AppendMenuW(languageMenu_, flags, entry.id, Tr(entry.label));
    }

    HMENU helpMenu = CreatePopupMenu();
    AppendMenuW(helpMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(languageMenu_), Tr(Str::MenuHelpSettings));
    AppendMenuW(helpMenu, MF_STRING, IDM_HELP_ABOUT, Tr(Str::MenuHelpAbout));
    AppendMenuW(menuBar_, MF_POPUP, reinterpret_cast<UINT_PTR>(helpMenu), Tr(Str::MenuHelp));

    if (hwnd_) {
        SetMenu(hwnd_, menuBar_);
        DrawMenuBar(hwnd_);
    }
    if (oldMenu) {
        DestroyMenu(oldMenu);
    }
}

void MainWindow::BuildToolbar(HWND parent) {
    toolbar_ = CreateWindowExW(0, TOOLBARCLASSNAMEW, nullptr,
                                WS_CHILD | WS_VISIBLE | TBSTYLE_FLAT | TBSTYLE_TOOLTIPS | TBSTYLE_LIST,
                                0, 0, 0, 0, parent, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(IDC_TOOLBAR)),
                                reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(parent, GWLP_HINSTANCE)), nullptr);
    SendMessageW(toolbar_, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);

    toolbarImageList_ = ImageList_Create(kToolbarIconSize, kToolbarIconSize, ILC_COLOR32 | ILC_MASK, 7, 0);
    for (int i = 0; i < 7; ++i) {
        HBITMAP bmp = CreateGlyphBitmap(i);
        ImageList_AddMasked(toolbarImageList_, bmp, kMaskColor);
        DeleteObject(bmp);
    }
    SendMessageW(toolbar_, TB_SETIMAGELIST, 0, reinterpret_cast<LPARAM>(toolbarImageList_));
    SendMessageW(toolbar_, TB_SETEXTENDEDSTYLE, 0, TBSTYLE_EX_MIXEDBUTTONS);

    RebuildToolbarButtons();
}

void MainWindow::BuildTreeView(HWND parent) {
    treeView_ = CreateWindowExW(WS_EX_CLIENTEDGE, WC_TREEVIEWW, nullptr,
                                 WS_CHILD | WS_VISIBLE | WS_TABSTOP | TVS_HASLINES | TVS_HASBUTTONS |
                                     TVS_LINESATROOT | TVS_SHOWSELALWAYS,
                                 0, 0, kSidebarWidth, 0, parent,
                                 reinterpret_cast<HMENU>(static_cast<UINT_PTR>(IDC_TREEVIEW)),
                                 reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(parent, GWLP_HINSTANCE)), nullptr);
}

void MainWindow::BuildStatusBar(HWND parent) {
    statusBar_ = CreateWindowExW(0, STATUSCLASSNAMEW, nullptr, WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP, 0, 0, 0, 0,
                                  parent, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(IDC_STATUSBAR)),
                                  reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(parent, GWLP_HINSTANCE)), nullptr);
}

void MainWindow::BuildDetailPanel(HWND parent) {
    detailPanel_ = CreateWindowExW(WS_EX_CLIENTEDGE, kDetailPanelClassName, nullptr, WS_CHILD | WS_VISIBLE, 0, 0, 0,
                                    0, parent, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(IDC_DETAILPANEL)),
                                    reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(parent, GWLP_HINSTANCE)), this);
}

void MainWindow::OnSize(int width, int height) {
    if (!toolbar_) {
        return;
    }
    SendMessageW(toolbar_, TB_AUTOSIZE, 0, 0);
    RECT toolbarRect;
    GetWindowRect(toolbar_, &toolbarRect);
    const int toolbarHeight = IsWindowVisible(toolbar_) ? (toolbarRect.bottom - toolbarRect.top) : 0;

    SendMessageW(statusBar_, WM_SIZE, 0, 0);
    RECT statusRect;
    GetWindowRect(statusBar_, &statusRect);
    const int statusHeight = statusRect.bottom - statusRect.top;

    const int contentHeight = std::max(0, height - toolbarHeight - statusHeight);

    MoveWindow(treeView_, 0, toolbarHeight, kSidebarWidth, contentHeight, TRUE);
    MoveWindow(detailPanel_, kSidebarWidth, toolbarHeight, std::max(0, width - kSidebarWidth), contentHeight, TRUE);
}

void MainWindow::OnCommand(int commandId) {
    switch (commandId) {
        case IDM_LANG_DE: SetLanguage(Language::German); return;
        case IDM_LANG_EN: SetLanguage(Language::English); return;
        case IDM_LANG_FR: SetLanguage(Language::French); return;
        case IDM_LANG_IT: SetLanguage(Language::Italian); return;
        case IDM_LANG_ES: SetLanguage(Language::Spanish); return;
        case IDM_HELP_ABOUT:
            MessageBoxW(hwnd_, Tr(Str::AboutText), Tr(Str::AboutTitle), MB_OK | MB_ICONINFORMATION);
            return;

        // Datei
        case IDM_FILE_CLOSE:
            PostMessageW(hwnd_, WM_CLOSE, 0, 0);
            return;
        case IDM_FILE_NEW_IMAGE_BLANK:
        case IDM_FILE_OPEN_IMAGE:
            SetStatusText(Tr(Str::ActionSimulatedNotice));
            return;
        case IDM_FILE_GET_INFO:
            HandleToolbarAction(IDC_TB_INFO);
            return;
        case IDM_FILE_SHOW_IN_EXPLORER: {
            const VolumeInfo* volume = SelectedVolume();
            if (!volume || volume->mountPoint.empty()) {
                SetStatusText(Tr(Str::NoSelection));
                return;
            }
            ShellExecuteW(hwnd_, L"open", volume->mountPoint.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            return;
        }
        case IDM_FILE_RUN_FIRST_AID:
            HandleToolbarAction(IDC_TB_FIRSTAID);
            return;
        case IDM_FILE_RENAME:
            if (!SelectedDisk() && !SelectedVolume()) {
                SetStatusText(Tr(Str::NoSelection));
                return;
            }
            SetStatusText(Tr(Str::ActionSimulatedNotice));
            return;
        case IDM_FILE_EJECT: {
            const VolumeInfo* volume = SelectedVolume();
            if (!volume) {
                SetStatusText(Tr(Str::NoSelection));
                return;
            }
            if (!volume->isMounted) {
                SetStatusText(Tr(Str::StatusReady));
                return;
            }
            SetStatusText(Tr(Str::StatusRunning));
            const ActionResult result = provider_->EjectVolume(volume->id);
            RefreshDisks();
            SetStatusText(result == ActionResult::Success ? Tr(Str::StatusDone) : Tr(Str::StatusReady));
            return;
        }

        // Bearbeiten
        case IDM_EDIT_RESTORE:
            HandleToolbarAction(IDC_TB_RESTORE);
            return;
        case IDM_EDIT_PARTITION:
            HandleToolbarAction(IDC_TB_PARTITION);
            return;
        case IDM_EDIT_ERASE:
            HandleToolbarAction(IDC_TB_ERASE);
            return;

        // Images
        case IDM_IMG_VERIFY:
        case IDM_IMG_ADD_CHECKSUM:
        case IDM_IMG_CONVERT:
        case IDM_IMG_RESIZE:
        case IDM_IMG_SCAN_RESTORE:
            SetStatusText(Tr(Str::ActionSimulatedNotice));
            return;

        // View
        case IDM_VIEW_ONLY_VOLUMES:
            showOnlyVolumes_ = true;
            RepopulateTree();
            return;
        case IDM_VIEW_ALL_DEVICES:
            showOnlyVolumes_ = false;
            RepopulateTree();
            return;
        case IDM_VIEW_HIDE_SIDEBAR:
            HandleToolbarAction(IDC_TB_VIEW);
            return;
        case IDM_VIEW_HIDE_TOOLBAR: {
            const BOOL visible = IsWindowVisible(toolbar_);
            ShowWindow(toolbar_, visible ? SW_HIDE : SW_SHOW);
            RECT client;
            GetClientRect(hwnd_, &client);
            OnSize(client.right, client.bottom);
            return;
        }
        case IDM_VIEW_FULLSCREEN:
            ToggleFullScreen();
            return;

        default:
            break;
    }
    HandleToolbarAction(commandId);
}

void MainWindow::OnTreeSelectionChanged(HTREEITEM item) {
    TVITEMW tvItem = {};
    tvItem.mask = TVIF_PARAM;
    tvItem.hItem = item;
    TreeView_GetItem(treeView_, &tvItem);

    if (tvItem.lParam == 0) {
        selection_ = Selection{};
    } else {
        selection_ = DecodeSelection(tvItem.lParam);
    }
    InvalidateRect(detailPanel_, nullptr, TRUE);
}

void MainWindow::SetLanguage(Language lang) {
    Localization::Instance().SetLanguage(lang);
    GetSettingsStore().SetString(L"Language", Localization::LanguageToCode(lang));
    ApplyLanguageToUi();
}

void MainWindow::ToggleFullScreen() {
    const LONG style = GetWindowLongW(hwnd_, GWL_STYLE);
    if (!isFullScreen_) {
        MONITORINFO monitorInfo = {sizeof(MONITORINFO)};
        if (GetWindowPlacement(hwnd_, &savedPlacement_) &&
            GetMonitorInfoW(MonitorFromWindow(hwnd_, MONITOR_DEFAULTTOPRIMARY), &monitorInfo)) {
            SetWindowLongW(hwnd_, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
            SetWindowPos(hwnd_, HWND_TOP, monitorInfo.rcMonitor.left, monitorInfo.rcMonitor.top,
                         monitorInfo.rcMonitor.right - monitorInfo.rcMonitor.left,
                         monitorInfo.rcMonitor.bottom - monitorInfo.rcMonitor.top,
                         SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
            isFullScreen_ = true;
        }
    } else {
        SetWindowLongW(hwnd_, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(hwnd_, &savedPlacement_);
        SetWindowPos(hwnd_, nullptr, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        isFullScreen_ = false;
    }
}

void MainWindow::RebuildToolbarButtons() {
    // Alle vorhandenen Buttons entfernen (beim ersten Aufbau ist die Liste bereits leer).
    const int count = static_cast<int>(SendMessageW(toolbar_, TB_BUTTONCOUNT, 0, 0));
    for (int i = count - 1; i >= 0; --i) {
        SendMessageW(toolbar_, TB_DELETEBUTTON, i, 0);
    }

    // 'static', damit die Zeiger in TBBUTTON::iString bis zum naechsten Aufruf gueltig bleiben.
    static std::wstring labels[7];
    labels[0] = Tr(Str::ToolbarView);
    labels[1] = Tr(Str::ToolbarFirstAid);
    labels[2] = Tr(Str::ToolbarPartition);
    labels[3] = Tr(Str::ToolbarErase);
    labels[4] = Tr(Str::ToolbarRestore);
    labels[5] = Tr(Str::ToolbarMount);
    labels[6] = Tr(Str::ToolbarInfo);

    // 7 Buttons + 4 Separatoren = 11 Eintraege.
    TBBUTTON buttons[11] = {};
    int idx = 0;
    auto addButton = [&](int image, int commandId, const std::wstring& text) {
        buttons[idx].iBitmap = image;
        buttons[idx].idCommand = commandId;
        buttons[idx].fsState = TBSTATE_ENABLED;
        buttons[idx].fsStyle = BTNS_AUTOSIZE | BTNS_SHOWTEXT;
        buttons[idx].iString = reinterpret_cast<INT_PTR>(text.c_str());
        ++idx;
    };
    auto addSeparator = [&]() {
        buttons[idx].fsStyle = BTNS_SEP;
        ++idx;
    };

    addButton(0, IDC_TB_VIEW, labels[0]);
    addSeparator();
    addButton(1, IDC_TB_FIRSTAID, labels[1]);
    addButton(2, IDC_TB_PARTITION, labels[2]);
    addSeparator();
    addButton(3, IDC_TB_ERASE, labels[3]);
    addButton(4, IDC_TB_RESTORE, labels[4]);
    addSeparator();
    addButton(5, IDC_TB_MOUNT, labels[5]);
    addSeparator();
    addButton(6, IDC_TB_INFO, labels[6]);

    SendMessageW(toolbar_, TB_ADDBUTTONSW, idx, reinterpret_cast<LPARAM>(buttons));
    SendMessageW(toolbar_, TB_AUTOSIZE, 0, 0);
}

void MainWindow::ApplyLanguageToUi() {
    SetWindowTextW(hwnd_, Tr(Str::AppTitle));
    BuildMenu();
    RebuildToolbarButtons();
    RepopulateTree();
    InvalidateRect(detailPanel_, nullptr, TRUE);
    SetStatusText(Tr(Str::StatusReady));

    RECT client;
    GetClientRect(hwnd_, &client);
    OnSize(client.right, client.bottom);
}

void MainWindow::RefreshDisks() {
    disks_ = provider_->EnumerateDisks();
    RepopulateTree();
}

void MainWindow::RepopulateTree() {
    TreeView_DeleteAllItems(treeView_);

    TVINSERTSTRUCTW groupInsert = {};
    groupInsert.hParent = TVI_ROOT;
    groupInsert.hInsertAfter = TVI_LAST;
    groupInsert.item.mask = TVIF_TEXT | TVIF_PARAM | TVIF_STATE;
    groupInsert.item.stateMask = TVIS_BOLD;
    groupInsert.item.state = TVIS_BOLD;
    groupInsert.item.lParam = 0;

    groupInsert.item.pszText = const_cast<LPWSTR>(Tr(Str::GroupInternal));
    HTREEITEM internalRoot = TreeView_InsertItem(treeView_, &groupInsert);

    groupInsert.item.pszText = const_cast<LPWSTR>(Tr(Str::GroupExternal));
    HTREEITEM externalRoot = TreeView_InsertItem(treeView_, &groupInsert);

    HTREEITEM selectedItem = nullptr;

    for (int diskIndex = 0; diskIndex < static_cast<int>(disks_.size()); ++diskIndex) {
        const DiskDevice& disk = disks_[static_cast<size_t>(diskIndex)];
        HTREEITEM groupRoot = disk.isInternal ? internalRoot : externalRoot;
        HTREEITEM volumeParent = groupRoot;

        if (!showOnlyVolumes_) {
            TVINSERTSTRUCTW diskInsert = {};
            diskInsert.hParent = groupRoot;
            diskInsert.hInsertAfter = TVI_LAST;
            diskInsert.item.mask = TVIF_TEXT | TVIF_PARAM;
            diskInsert.item.pszText = const_cast<LPWSTR>(disk.model.c_str());
            diskInsert.item.lParam = EncodeSelection(diskIndex, -1);
            HTREEITEM diskItem = TreeView_InsertItem(treeView_, &diskInsert);
            volumeParent = diskItem;

            if (selection_.diskIndex == diskIndex && selection_.volumeIndex == -1) {
                selectedItem = diskItem;
            }
        }

        for (int volumeIndex = 0; volumeIndex < static_cast<int>(disk.volumes.size()); ++volumeIndex) {
            const VolumeInfo& volume = disk.volumes[static_cast<size_t>(volumeIndex)];
            std::wstring text = volume.label.empty() ? volume.mountPoint : volume.label;

            TVINSERTSTRUCTW volumeInsert = {};
            volumeInsert.hParent = volumeParent;
            volumeInsert.hInsertAfter = TVI_LAST;
            volumeInsert.item.mask = TVIF_TEXT | TVIF_PARAM;
            volumeInsert.item.pszText = const_cast<LPWSTR>(text.c_str());
            volumeInsert.item.lParam = EncodeSelection(diskIndex, volumeIndex);
            HTREEITEM volumeItem = TreeView_InsertItem(treeView_, &volumeInsert);

            if (selection_.diskIndex == diskIndex && selection_.volumeIndex == volumeIndex) {
                selectedItem = volumeItem;
            }
        }
    }

    TreeView_Expand(treeView_, internalRoot, TVE_EXPAND);
    TreeView_Expand(treeView_, externalRoot, TVE_EXPAND);

    if (selectedItem) {
        TreeView_SelectItem(treeView_, selectedItem);
    } else {
        selection_ = Selection{};
    }
}

void MainWindow::SetStatusText(const std::wstring& text) {
    if (statusBar_) {
        SendMessageW(statusBar_, SB_SETTEXTW, 0, reinterpret_cast<LPARAM>(text.c_str()));
    }
}

void MainWindow::HandleToolbarAction(int commandId) {
    switch (commandId) {
        case IDC_TB_VIEW: {
            const BOOL visible = IsWindowVisible(treeView_);
            ShowWindow(treeView_, visible ? SW_HIDE : SW_SHOW);
            RECT client;
            GetClientRect(hwnd_, &client);
            OnSize(client.right, client.bottom);
            return;
        }
        case IDC_TB_FIRSTAID:
            if (!SelectedDisk() && !SelectedVolume()) {
                SetStatusText(Tr(Str::NoSelection));
                return;
            }
            RunSimulatedAction(Str::ConfirmFirstAidTitle, Str::ConfirmFirstAidMessage);
            return;
        case IDC_TB_PARTITION:
            if (!SelectedDisk()) {
                SetStatusText(Tr(Str::NoSelection));
                return;
            }
            RunSimulatedAction(Str::ConfirmPartitionTitle, Str::ConfirmPartitionMessage);
            return;
        case IDC_TB_ERASE:
            if (!SelectedDisk() && !SelectedVolume()) {
                SetStatusText(Tr(Str::NoSelection));
                return;
            }
            RunSimulatedAction(Str::ConfirmEraseTitle, Str::ConfirmEraseMessage);
            return;
        case IDC_TB_RESTORE:
            if (!SelectedVolume()) {
                SetStatusText(Tr(Str::NoSelection));
                return;
            }
            RunSimulatedAction(Str::ConfirmRestoreTitle, Str::ConfirmRestoreMessage);
            return;
        case IDC_TB_MOUNT: {
            const VolumeInfo* volume = SelectedVolume();
            if (!volume) {
                SetStatusText(Tr(Str::NoSelection));
                return;
            }
            SetStatusText(Tr(Str::StatusRunning));
            const ActionResult result =
                volume->isMounted ? provider_->EjectVolume(volume->id) : provider_->MountVolume(volume->id);
            RefreshDisks();
            SetStatusText(result == ActionResult::Success ? Tr(Str::StatusDone) : Tr(Str::StatusReady));
            return;
        }
        case IDC_TB_INFO: {
            const VolumeInfo* volume = SelectedVolume();
            const DiskDevice* disk = SelectedDisk();
            if (!disk && !volume) {
                SetStatusText(Tr(Str::NoSelection));
                return;
            }
            std::wstring info;
            if (volume) {
                info = volume->label.empty() ? volume->mountPoint : volume->label;
                info += L"\r\n" + std::wstring(Tr(Str::FieldFileSystem)) + L" " + volume->fileSystem;
                info += L"\r\n" + std::wstring(Tr(Str::FieldCapacity)) + L" " + FormatBytesDecimal(volume->totalBytes);
                info += L"\r\n" + std::wstring(Tr(Str::FieldFreeSpace)) + L" " + FormatBytesDecimal(volume->freeBytes);
            } else if (disk) {
                info = disk->model;
                info += L"\r\n" + std::wstring(Tr(Str::FieldConnection)) + L" " + ConnectionToStr(disk->connection);
                info += L"\r\n" + std::wstring(Tr(Str::FieldCapacity)) + L" " + FormatBytesDecimal(disk->sizeBytes);
                info += L"\r\n" + std::wstring(Tr(Str::FieldSmartStatus)) + L" " + SmartStatusToStr(disk->smartStatus);
            }
            MessageBoxW(hwnd_, info.c_str(), Tr(Str::ToolbarInfo), MB_OK | MB_ICONINFORMATION);
            return;
        }
        default:
            return;
    }
}

void MainWindow::RunSimulatedAction(Str titleKey, Str messageKey) {
    const int result = MessageBoxW(hwnd_, Tr(messageKey), Tr(titleKey), MB_YESNO | MB_ICONWARNING);
    if (result != IDYES) {
        return;
    }
    SetStatusText(Tr(Str::StatusRunning));
    SetStatusText(Tr(Str::ActionSimulatedNotice));
}

void MainWindow::OnPaintDetailPanel(HDC hdc, const RECT& client) {
    HBRUSH background = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(hdc, &client, background);
    DeleteObject(background);
    SetBkMode(hdc, TRANSPARENT);

    const DiskDevice* disk = SelectedDisk();
    const VolumeInfo* volume = SelectedVolume();

    if (!disk && !volume) {
        RECT area = client;
        HFONT font = CreateFontW(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                  OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH,
                                  L"Segoe UI");
        HGDIOBJ oldFont = SelectObject(hdc, font);
        SetTextColor(hdc, kColorLabel);
        DrawTextW(hdc, Tr(Str::NoSelection), -1, &area, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(hdc, oldFont);
        DeleteObject(font);
        return;
    }

    const int margin = 24;
    const int iconSize = 64;
    RECT iconRect = {margin, margin, margin + iconSize, margin + iconSize};
    DrawDiskIcon(hdc, iconRect, disk != nullptr && disk->isInternal);

    HFONT titleFont = CreateFontW(-20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH,
                                   L"Segoe UI");
    HFONT normalFont = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                    OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH,
                                    L"Segoe UI");

    const std::wstring title = volume ? (volume->label.empty() ? volume->mountPoint : volume->label) : disk->model;

    std::uint64_t totalBytes = 0;
    std::uint64_t freeBytes = 0;
    bool hasUsageBreakdown = false;
    if (volume) {
        totalBytes = volume->totalBytes;
        freeBytes = volume->freeBytes;
        hasUsageBreakdown = totalBytes > 0;
    } else if (disk) {
        totalBytes = disk->sizeBytes;
        std::uint64_t volumesTotal = 0;
        std::uint64_t volumesFree = 0;
        for (const auto& v : disk->volumes) {
            volumesTotal += v.totalBytes;
            volumesFree += v.freeBytes;
        }
        if (volumesTotal > 0) {
            freeBytes = volumesFree;
            hasUsageBreakdown = true;
        }
    }

    RECT titleRect = {iconRect.right + 16, margin, client.right - margin - 140, margin + iconSize};
    HGDIOBJ oldFont = SelectObject(hdc, titleFont);
    SetTextColor(hdc, RGB(30, 30, 32));
    DrawTextW(hdc, title.c_str(), -1, &titleRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(hdc, oldFont);

    if (totalBytes > 0) {
        RECT badgeRect = {client.right - margin - 140, margin + 8, client.right - margin, margin + 40};
        HPEN badgePen = CreatePen(PS_SOLID, 1, kColorDivider);
        HGDIOBJ oldPen = SelectObject(hdc, badgePen);
        SelectObject(hdc, GetStockObject(NULL_BRUSH));
        RoundRect(hdc, badgeRect.left, badgeRect.top, badgeRect.right, badgeRect.bottom, 6, 6);
        SelectObject(hdc, oldPen);
        DeleteObject(badgePen);

        SelectObject(hdc, normalFont);
        SetTextColor(hdc, RGB(30, 30, 32));
        const std::wstring capacityText = FormatBytesDecimal(totalBytes);
        DrawTextW(hdc, capacityText.c_str(), -1, &badgeRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    int y = margin + iconSize + 24;

    HPEN dividerPen = CreatePen(PS_SOLID, 1, kColorDivider);
    HGDIOBJ oldPen = SelectObject(hdc, dividerPen);
    MoveToEx(hdc, margin, y, nullptr);
    LineTo(hdc, client.right - margin, y);
    SelectObject(hdc, oldPen);
    DeleteObject(dividerPen);
    y += 20;

    if (totalBytes > 0) {
        const int barHeight = 14;
        RECT barRect = {margin, y, client.right - margin, y + barHeight};
        const int barWidth = barRect.right - barRect.left;

        if (hasUsageBreakdown) {
            const std::uint64_t usedBytes = totalBytes > freeBytes ? totalBytes - freeBytes : 0;
            const int usedWidth = static_cast<int>((static_cast<double>(usedBytes) / totalBytes) * barWidth);

            HBRUSH usedBrush = CreateSolidBrush(kColorUsed);
            RECT usedRect = {barRect.left, barRect.top, barRect.left + usedWidth, barRect.bottom};
            FillRect(hdc, &usedRect, usedBrush);
            DeleteObject(usedBrush);

            if (usedWidth < barWidth) {
                HBRUSH freeBrush = CreateSolidBrush(kColorFree);
                RECT freeRect = {barRect.left + usedWidth, barRect.top, barRect.right, barRect.bottom};
                FillRect(hdc, &freeRect, freeBrush);
                DeleteObject(freeBrush);
            }
            y += barHeight + 14;

            SelectObject(hdc, normalFont);
            auto drawLegend = [&](int x, COLORREF color, const std::wstring& label, const std::wstring& value) {
                HBRUSH dotBrush = CreateSolidBrush(color);
                RECT dotRect = {x, y + 2, x + 10, y + 12};
                FillRect(hdc, &dotRect, dotBrush);
                DeleteObject(dotBrush);

                RECT textRect = {x + 16, y, x + 220, y + 20};
                SetTextColor(hdc, RGB(30, 30, 32));
                std::wstring text = label + L" " + value;
                DrawTextW(hdc, text.c_str(), -1, &textRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            };
            drawLegend(margin, kColorUsed, Tr(Str::FieldUsedSpace), FormatBytesDecimal(usedBytes));
            drawLegend(margin + 240, kColorFree, Tr(Str::FieldFreeSpace), FormatBytesDecimal(freeBytes));
            y += 32;
        } else {
            HBRUSH neutralBrush = CreateSolidBrush(kColorFree);
            FillRect(hdc, &barRect, neutralBrush);
            DeleteObject(neutralBrush);
            y += barHeight + 14;
        }
    }

    oldPen = SelectObject(hdc, dividerPen = CreatePen(PS_SOLID, 1, kColorDivider));
    MoveToEx(hdc, margin, y, nullptr);
    LineTo(hdc, client.right - margin, y);
    SelectObject(hdc, oldPen);
    DeleteObject(dividerPen);
    y += 16;

    std::vector<std::pair<std::wstring, std::wstring>> leftColumn;
    std::vector<std::pair<std::wstring, std::wstring>> rightColumn;

    if (disk && !volume) {
        leftColumn.emplace_back(Tr(Str::FieldLocation), disk->isInternal ? Tr(Str::LocationInternal) : Tr(Str::LocationExternal));
        leftColumn.emplace_back(Tr(Str::FieldConnection), ConnectionToStr(disk->connection));
        leftColumn.emplace_back(Tr(Str::FieldPartitionMap), PartitionStyleToStr(disk->partitionStyle));
        leftColumn.emplace_back(Tr(Str::FieldSmartStatus), SmartStatusToStr(disk->smartStatus));

        rightColumn.emplace_back(Tr(Str::FieldCapacity), FormatBytesDecimal(disk->sizeBytes));
        rightColumn.emplace_back(Tr(Str::FieldChildCount), std::to_wstring(disk->volumes.size()));
        rightColumn.emplace_back(Tr(Str::FieldType), Tr(Str::TypeDisk));
        rightColumn.emplace_back(Tr(Str::FieldDevice), disk->devicePath);
    } else if (volume) {
        leftColumn.emplace_back(Tr(Str::FieldFileSystem), volume->fileSystem);
        leftColumn.emplace_back(Tr(Str::FieldFreeSpace), FormatBytesDecimal(volume->freeBytes));
        leftColumn.emplace_back(Tr(Str::FieldType), Tr(Str::TypeVolume));

        rightColumn.emplace_back(Tr(Str::FieldCapacity), FormatBytesDecimal(volume->totalBytes));
        rightColumn.emplace_back(Tr(Str::FieldUsedSpace),
                                  FormatBytesDecimal(volume->totalBytes > volume->freeBytes
                                                          ? volume->totalBytes - volume->freeBytes
                                                          : 0));
        rightColumn.emplace_back(Tr(Str::FieldDevice), volume->mountPoint);
    }

    const int columnWidth = (client.right - 2 * margin) / 2;
    const int rowHeight = 26;
    const size_t rowCount = std::max(leftColumn.size(), rightColumn.size());

    for (size_t row = 0; row < rowCount; ++row) {
        const int rowY = y + static_cast<int>(row) * rowHeight;
        if (row < leftColumn.size()) {
            RECT labelRect = {margin, rowY, margin + columnWidth / 2, rowY + rowHeight};
            RECT valueRect = {margin + columnWidth / 2, rowY, margin + columnWidth - 12, rowY + rowHeight};
            SetTextColor(hdc, kColorLabel);
            DrawTextW(hdc, leftColumn[row].first.c_str(), -1, &labelRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            SetTextColor(hdc, RGB(30, 30, 32));
            DrawTextW(hdc, leftColumn[row].second.c_str(), -1, &valueRect,
                      DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        }
        if (row < rightColumn.size()) {
            const int rightBase = margin + columnWidth + 24;
            RECT labelRect = {rightBase, rowY, rightBase + columnWidth / 2, rowY + rowHeight};
            RECT valueRect = {rightBase + columnWidth / 2, rowY, rightBase + columnWidth - 12, rowY + rowHeight};
            SetTextColor(hdc, kColorLabel);
            DrawTextW(hdc, rightColumn[row].first.c_str(), -1, &labelRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            SetTextColor(hdc, RGB(30, 30, 32));
            DrawTextW(hdc, rightColumn[row].second.c_str(), -1, &valueRect,
                      DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        }
    }

    DeleteObject(titleFont);
    DeleteObject(normalFont);
}

void MainWindow::OnDestroy() {
    if (menuBar_) {
        DestroyMenu(menuBar_);
        menuBar_ = nullptr;
    }
}

} // namespace du
