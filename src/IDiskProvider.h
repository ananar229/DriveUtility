#pragma once

// Abstraktes Backend-Interface fuer die Laufwerkserkennung.
// Die GUI-Schicht (MainWindow) spricht ausschliesslich mit diesem Interface,
// nie direkt mit Win32- oder Linux-APIs. Das haelt die Portierung auf ein
// zweites Betriebssystem auf eine neue Implementierung dieser Klasse begrenzt.

#include "DiskInfo.h"

namespace du {

enum class ActionResult {
    Success,
    Failed,
    NotSupported
};

class IDiskProvider {
public:
    virtual ~IDiskProvider() = default;

    // Liest den aktuellen Zustand aller physischen Laufwerke inkl. ihrer Volumes ein.
    virtual std::vector<DiskDevice> EnumerateDisks() = 0;

    // Haengt ein Volume aus (Auswurf bei Wechseldatentraegern, Unmount sonst).
    virtual ActionResult EjectVolume(const std::wstring& volumeId) = 0;

    // Bindet ein zuvor ausgehaengtes Volume wieder ein.
    virtual ActionResult MountVolume(const std::wstring& volumeId) = 0;
};

} // namespace du