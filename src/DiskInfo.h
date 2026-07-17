#pragma once

// Plattformneutrale Datenstrukturen fuer Laufwerke und Volumes.
// Diese Datei darf KEINE Windows- oder Linux-spezifischen Header einbinden,
// damit sie unveraendert von jedem Backend (Win32DiskProvider, kuenftiges
// LinuxDiskProvider) und von der GUI-Schicht genutzt werden kann.

#include <cstdint>
#include <string>
#include <vector>

namespace du {

enum class ConnectionType {
    Internal,
    Usb,
    FireWire,
    Thunderbolt,
    SdCard,
    Network,
    Virtual,
    Unknown
};

enum class PartitionStyle {
    Mbr,
    Gpt,
    Unknown
};

enum class SmartStatus {
    Verified,
    Failing,
    NotSupported,
    Unknown
};

struct VolumeInfo {
    std::wstring id;            // eindeutiger Schluessel (z.B. "C:\\" oder Volume-GUID-Pfad)
    std::wstring label;         // Datenträgername
    std::wstring fileSystem;    // NTFS, FAT32, exFAT, ext4, ...
    std::wstring mountPoint;    // z.B. "C:\\" oder "/mnt/data"
    std::uint64_t totalBytes = 0;
    std::uint64_t freeBytes = 0;
    bool isMounted = false;
    int ownerDiskIndex = -1;    // Index des zugehoerigen DiskDevice, -1 = unbekannt
};

struct DiskDevice {
    int index = -1;                    // physische Laufwerksnummer
    std::wstring id;                   // eindeutiger Schluessel, z.B. "\\\\.\\PhysicalDrive0"
    std::wstring model;                // Anzeigename / Modellbezeichnung
    std::wstring devicePath;           // Systempfad zum Geraet
    std::uint64_t sizeBytes = 0;
    ConnectionType connection = ConnectionType::Unknown;
    PartitionStyle partitionStyle = PartitionStyle::Unknown;
    bool isRemovable = false;
    bool isInternal = true;
    SmartStatus smartStatus = SmartStatus::Unknown;
    std::vector<VolumeInfo> volumes;
};

} // namespace du