#include "Settings.h"

#if defined(_WIN32)
#include <windows.h>
#else
#error "Fuer diese Plattform ist noch kein ISettingsStore implementiert (siehe Settings.h)."
#endif

namespace du {

namespace {

#if defined(_WIN32)

constexpr wchar_t kRegistryPath[] = L"Software\\DriveUtility";

class Win32RegistrySettingsStore final : public ISettingsStore {
public:
    bool GetString(const std::wstring& key, std::wstring& outValue) override {
        HKEY hKey;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, kRegistryPath, 0, KEY_READ, &hKey) != ERROR_SUCCESS) {
            return false;
        }

        wchar_t buffer[256] = {};
        DWORD size = sizeof(buffer);
        DWORD type = 0;
        const LONG result = RegQueryValueExW(hKey, key.c_str(), nullptr, &type,
                                              reinterpret_cast<LPBYTE>(buffer), &size);
        RegCloseKey(hKey);

        if (result != ERROR_SUCCESS || type != REG_SZ) {
            return false;
        }
        outValue.assign(buffer);
        return true;
    }

    void SetString(const std::wstring& key, const std::wstring& value) override {
        HKEY hKey;
        if (RegCreateKeyExW(HKEY_CURRENT_USER, kRegistryPath, 0, nullptr, 0, KEY_WRITE,
                             nullptr, &hKey, nullptr) != ERROR_SUCCESS) {
            return;
        }
        RegSetValueExW(hKey, key.c_str(), 0, REG_SZ,
                        reinterpret_cast<const BYTE*>(value.c_str()),
                        static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t)));
        RegCloseKey(hKey);
    }
};

#endif // _WIN32

} // namespace

ISettingsStore& GetSettingsStore() {
#if defined(_WIN32)
    static Win32RegistrySettingsStore instance;
    return instance;
#endif
}

} // namespace du