#include "Win32DiskProvider.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>

#include <algorithm>
#include <cstdio>
#include <cwchar>
#include <vector>

namespace du {

namespace {

constexpr int kMaxPhysicalDrives = 32;

std::wstring TrimCopy(const std::wstring& s) {
    const auto begin = s.find_first_not_of(L" \t\r\n");
    if (begin == std::wstring::npos) {
        return L"";
    }
    const auto end = s.find_last_not_of(L" \t\r\n");
    return s.substr(begin, end - begin + 1);
}

// Wandelt einen ANSI-String innerhalb von [buffer, buffer+bufferSize) an Position `offset`
// um, ohne ueber das Pufferende hinauszulesen. Manche (insbesondere emulierte/unvollstaendige)
// Storage-Treiber liefern bei IOCTL_STORAGE_QUERY_PROPERTY Offsets, die nicht garantiert
// innerhalb des Puffers liegen oder keinen Nullterminator enthalten - ungeprueftes Folgen
// dieser Offsets fuehrt sonst zu einer Zugriffsverletzung.
std::wstring AnsiToWideBounded(const BYTE* buffer, std::size_t bufferSize, DWORD offset) {
    if (offset == 0 || offset >= bufferSize) {
        return L"";
    }
    const char* start = reinterpret_cast<const char*>(buffer) + offset;
    const std::size_t maxLen = bufferSize - offset;
    std::size_t actualLen = 0;
    while (actualLen < maxLen && start[actualLen] != '\0') {
        ++actualLen;
    }
    if (actualLen == 0) {
        return L"";
    }
    const int wideLen = MultiByteToWideChar(CP_ACP, 0, start, static_cast<int>(actualLen), nullptr, 0);
    if (wideLen <= 0) {
        return L"";
    }
    std::wstring result(static_cast<std::size_t>(wideLen), L'\0');
    MultiByteToWideChar(CP_ACP, 0, start, static_cast<int>(actualLen), result.data(), wideLen);
    return result;
}

ConnectionType BusTypeToConnection(int busType) {
    switch (busType) {
        case BusTypeUsb: return ConnectionType::Usb;
        case BusType1394: return ConnectionType::FireWire;
        case BusTypeSd: return ConnectionType::SdCard;
        case BusTypeMmc: return ConnectionType::SdCard;
        case BusTypeVirtual: return ConnectionType::Virtual;
        case BusTypeFileBackedVirtual: return ConnectionType::Virtual;
        case BusTypeUnknown: return ConnectionType::Unknown;
        default: return ConnectionType::Internal;
    }
}

// Liest Hersteller-/Produktbezeichnung und Bustyp eines physischen Laufwerks aus.
bool QueryDeviceDescriptor(HANDLE hDevice, std::wstring& outModel, ConnectionType& outConnection,
                            bool& outRemovable) {
    BYTE buffer[1024] = {};
    auto* descriptor = reinterpret_cast<STORAGE_DEVICE_DESCRIPTOR*>(buffer);

    STORAGE_PROPERTY_QUERY query = {};
    query.PropertyId = StorageDeviceProperty;
    query.QueryType = PropertyStandardQuery;

    DWORD bytesReturned = 0;
    const BOOL ok = DeviceIoControl(hDevice, IOCTL_STORAGE_QUERY_PROPERTY, &query, sizeof(query),
                                     buffer, sizeof(buffer), &bytesReturned, nullptr);
    if (!ok) {
        outConnection = ConnectionType::Unknown;
        return false;
    }

    outRemovable = descriptor->RemovableMedia != FALSE;
    outConnection = BusTypeToConnection(static_cast<int>(descriptor->BusType));

    const std::wstring vendor = TrimCopy(AnsiToWideBounded(buffer, sizeof(buffer), descriptor->VendorIdOffset));
    const std::wstring product = TrimCopy(AnsiToWideBounded(buffer, sizeof(buffer), descriptor->ProductIdOffset));

    if (!vendor.empty() && !product.empty()) {
        outModel = vendor + L" " + product;
    } else if (!product.empty()) {
        outModel = product;
    } else {
        outModel = vendor;
    }
    return true;
}

std::uint64_t QueryDiskSize(HANDLE hDevice) {
    BYTE buffer[sizeof(DISK_GEOMETRY_EX) + 128] = {};
    auto* geometry = reinterpret_cast<DISK_GEOMETRY_EX*>(buffer);
    DWORD bytesReturned = 0;
    if (!DeviceIoControl(hDevice, IOCTL_DISK_GET_DRIVE_GEOMETRY_EX, nullptr, 0, buffer, sizeof(buffer),
                          &bytesReturned, nullptr)) {
        return 0;
    }
    return static_cast<std::uint64_t>(geometry->DiskSize.QuadPart);
}

PartitionStyle QueryPartitionStyle(HANDLE hDevice) {
    std::vector<BYTE> buffer(sizeof(DRIVE_LAYOUT_INFORMATION_EX) + 16 * sizeof(PARTITION_INFORMATION_EX));
    DWORD bytesReturned = 0;

    for (int attempt = 0; attempt < 4; ++attempt) {
        const BOOL ok = DeviceIoControl(hDevice, IOCTL_DISK_GET_DRIVE_LAYOUT_EX, nullptr, 0, buffer.data(),
                                         static_cast<DWORD>(buffer.size()), &bytesReturned, nullptr);
        if (ok) {
            auto* layout = reinterpret_cast<DRIVE_LAYOUT_INFORMATION_EX*>(buffer.data());
            switch (layout->PartitionStyle) {
                case PARTITION_STYLE_MBR: return PartitionStyle::Mbr;
                case PARTITION_STYLE_GPT: return PartitionStyle::Gpt;
                default: return PartitionStyle::Unknown;
            }
        }
        if (GetLastError() != ERROR_INSUFFICIENT_BUFFER) {
            break;
        }
        buffer.resize(buffer.size() * 2);
    }
    return PartitionStyle::Unknown;
}

SmartStatus QuerySmartStatus(HANDLE hDevice) {
    struct StoragePredictFailure {
        ULONG PredictFailure;
        UCHAR VendorSpecific[512];
    } spf = {};

    DWORD bytesReturned = 0;
    const BOOL ok = DeviceIoControl(hDevice, IOCTL_STORAGE_PREDICT_FAILURE, nullptr, 0, &spf, sizeof(spf),
                                     &bytesReturned, nullptr);
    if (!ok) {
        return SmartStatus::NotSupported;
    }
    return spf.PredictFailure != 0 ? SmartStatus::Failing : SmartStatus::Verified;
}

// Ermittelt zu welcher physischen Laufwerksnummer ein gemountetes Volume (Laufwerksbuchstabe) gehoert.
bool QueryOwningDiskIndex(const std::wstring& driveRoot, int& outIndex) {
    std::wstring devicePath = L"\\\\.\\" + driveRoot.substr(0, 2); // "C:" ohne Backslash
    HANDLE hVolume = CreateFileW(devicePath.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                  OPEN_EXISTING, 0, nullptr);
    if (hVolume == INVALID_HANDLE_VALUE) {
        return false;
    }

    STORAGE_DEVICE_NUMBER deviceNumber = {};
    DWORD bytesReturned = 0;
    const BOOL ok = DeviceIoControl(hVolume, IOCTL_STORAGE_GET_DEVICE_NUMBER, nullptr, 0, &deviceNumber,
                                     sizeof(deviceNumber), &bytesReturned, nullptr);
    CloseHandle(hVolume);

    if (!ok) {
        return false;
    }
    outIndex = static_cast<int>(deviceNumber.DeviceNumber);
    return true;
}

std::vector<VolumeInfo> EnumerateVolumes() {
    std::vector<VolumeInfo> volumes;

    for (wchar_t letter = L'A'; letter <= L'Z'; ++letter) {
        const std::wstring root = std::wstring(1, letter) + L":\\";
        const UINT driveType = GetDriveTypeW(root.c_str());
        if (driveType == DRIVE_NO_ROOT_DIR || driveType == DRIVE_UNKNOWN) {
            continue;
        }

        VolumeInfo volume;
        volume.id = root;
        volume.mountPoint = root;
        volume.isMounted = true;

        wchar_t label[MAX_PATH + 1] = {};
        wchar_t fileSystem[MAX_PATH + 1] = {};
        DWORD serialNumber = 0;
        DWORD maxComponentLen = 0;
        DWORD fsFlags = 0;
        if (GetVolumeInformationW(root.c_str(), label, MAX_PATH, &serialNumber, &maxComponentLen, &fsFlags,
                                   fileSystem, MAX_PATH)) {
            volume.label = label;
            volume.fileSystem = fileSystem;
        }

        ULARGE_INTEGER freeAvailable = {};
        ULARGE_INTEGER totalBytes = {};
        ULARGE_INTEGER freeBytes = {};
        if (GetDiskFreeSpaceExW(root.c_str(), &freeAvailable, &totalBytes, &freeBytes)) {
            volume.totalBytes = totalBytes.QuadPart;
            volume.freeBytes = freeBytes.QuadPart;
        }

        if (driveType == DRIVE_FIXED || driveType == DRIVE_REMOVABLE || driveType == DRIVE_CDROM) {
            int diskIndex = -1;
            if (QueryOwningDiskIndex(root, diskIndex)) {
                volume.ownerDiskIndex = diskIndex;
            }
        }

        volumes.push_back(std::move(volume));
    }

    return volumes;
}

} // namespace

std::vector<DiskDevice> Win32DiskProvider::EnumerateDisks() {
    std::vector<DiskDevice> disks;
    const std::vector<VolumeInfo> volumes = EnumerateVolumes();

    for (int index = 0; index < kMaxPhysicalDrives; ++index) {
        wchar_t path[64];
        swprintf(path, 64, L"\\\\.\\PhysicalDrive%d", index);

        HANDLE hDevice = CreateFileW(path, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0,
                                      nullptr);
        if (hDevice == INVALID_HANDLE_VALUE) {
            continue;
        }

        DiskDevice disk;
        disk.index = index;
        disk.devicePath = path;
        disk.id = path;

        bool removable = false;
        QueryDeviceDescriptor(hDevice, disk.model, disk.connection, removable);
        disk.isRemovable = removable;
        disk.sizeBytes = QueryDiskSize(hDevice);
        disk.partitionStyle = QueryPartitionStyle(hDevice);
        disk.smartStatus = QuerySmartStatus(hDevice);
        disk.isInternal = !removable && disk.connection != ConnectionType::Usb &&
                           disk.connection != ConnectionType::FireWire &&
                           disk.connection != ConnectionType::SdCard;

        CloseHandle(hDevice);

        if (disk.model.empty()) {
            wchar_t fallback[64];
            swprintf(fallback, 64, L"PhysicalDrive%d", index);
            disk.model = fallback;
        }

        for (const auto& volume : volumes) {
            if (volume.ownerDiskIndex == index) {
                disk.volumes.push_back(volume);
            }
        }

        disks.push_back(std::move(disk));
    }

    // Volumes, deren physisches Laufwerk nicht ueber PhysicalDriveN erreichbar war
    // (z.B. weil die IOCTLs vom Treiber/Hypervisor nicht unterstuetzt werden, wie
    // es unter Wine oder auf manchen ReactOS-Treibern vorkommen kann), duerfen nicht
    // stillschweigend verschwinden: sie bekommen ein eigenes, synthetisches Laufwerk.
    for (const auto& volume : volumes) {
        const bool attached = volume.ownerDiskIndex >= 0 &&
                               std::any_of(disks.begin(), disks.end(), [&](const DiskDevice& d) {
                                   return d.index == volume.ownerDiskIndex;
                               });
        if (attached) {
            continue;
        }

        DiskDevice synthetic;
        synthetic.index = -1;
        synthetic.id = L"volume:" + volume.mountPoint;
        synthetic.devicePath = volume.mountPoint;
        synthetic.model = volume.label.empty() ? volume.mountPoint : volume.label;
        synthetic.sizeBytes = volume.totalBytes;
        synthetic.connection = ConnectionType::Unknown;
        synthetic.partitionStyle = PartitionStyle::Unknown;
        synthetic.smartStatus = SmartStatus::NotSupported;
        synthetic.isInternal = true;
        synthetic.volumes.push_back(volume);
        disks.push_back(std::move(synthetic));
    }

    return disks;
}

ActionResult Win32DiskProvider::EjectVolume(const std::wstring& volumeId) {
    if (volumeId.size() < 2 || volumeId[1] != L':') {
        return ActionResult::NotSupported;
    }
    const std::wstring devicePath = L"\\\\.\\" + volumeId.substr(0, 2);

    HANDLE hVolume = CreateFileW(devicePath.c_str(), GENERIC_READ | GENERIC_WRITE,
                                  FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (hVolume == INVALID_HANDLE_VALUE) {
        return ActionResult::Failed;
    }

    DWORD bytesReturned = 0;
    const BOOL locked = DeviceIoControl(hVolume, FSCTL_LOCK_VOLUME, nullptr, 0, nullptr, 0, &bytesReturned,
                                         nullptr);
    if (!locked) {
        CloseHandle(hVolume);
        return ActionResult::Failed;
    }

    const BOOL dismounted = DeviceIoControl(hVolume, FSCTL_DISMOUNT_VOLUME, nullptr, 0, nullptr, 0,
                                             &bytesReturned, nullptr);

    // Nur bei Wechseldatentraegern sinnvoll; auf internen Laufwerken schlaegt dieser Aufruf
    // erwartungsgemaess fehl und wird ignoriert.
    DeviceIoControl(hVolume, IOCTL_STORAGE_EJECT_MEDIA, nullptr, 0, nullptr, 0, &bytesReturned, nullptr);

    DeviceIoControl(hVolume, FSCTL_UNLOCK_VOLUME, nullptr, 0, nullptr, 0, &bytesReturned, nullptr);
    CloseHandle(hVolume);

    return dismounted ? ActionResult::Success : ActionResult::Failed;
}

ActionResult Win32DiskProvider::MountVolume(const std::wstring& volumeId) {
    // Windows/ReactOS bieten keine allgemeine API, um ein zuvor ausgehaengtes
    // Volume ohne physisches Neueinstecken zwangsweise wieder einzubinden.
    // Wir pruefen daher nur, ob das Volume aktuell wieder erreichbar ist.
    if (volumeId.size() < 3) {
        return ActionResult::NotSupported;
    }
    wchar_t label[MAX_PATH + 1] = {};
    if (GetVolumeInformationW(volumeId.c_str(), label, MAX_PATH, nullptr, nullptr, nullptr, nullptr, 0)) {
        return ActionResult::Success;
    }
    return ActionResult::NotSupported;
}

} // namespace du
