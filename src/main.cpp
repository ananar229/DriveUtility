#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>

#include <memory>

#include "MainWindow.h"
#include "Win32DiskProvider.h"

int APIENTRY wWinMain(HINSTANCE hInstance, HINSTANCE /*hPrevInstance*/, LPWSTR /*lpCmdLine*/, int nCmdShow) {
    INITCOMMONCONTROLSEX icc = {};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_TREEVIEW_CLASSES | ICC_BAR_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);

    auto provider = std::make_unique<du::Win32DiskProvider>();
    du::MainWindow window(std::move(provider));

    if (!window.Create(hInstance, nCmdShow)) {
        return 1;
    }

    return window.RunMessageLoop();
}
