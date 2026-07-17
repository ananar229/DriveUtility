#pragma once

// Win32/ReactOS-Implementierung von IDiskProvider. Nutzt ausschliesslich
// klassische Win32-APIs (CreateFileW, DeviceIoControl, GetVolumeInformationW),
// keine SetupAPI, um die Kompatibilitaet mit ReactOS moeglichst hoch zu halten.

#include "IDiskProvider.h"

namespace du {

class Win32DiskProvider final : public IDiskProvider {
public:
    std::vector<DiskDevice> EnumerateDisks() override;
    ActionResult EjectVolume(const std::wstring& volumeId) override;
    ActionResult MountVolume(const std::wstring& volumeId) override;
};

} // namespace du
