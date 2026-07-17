#pragma once

// Kleines Key/Value-Persistenz-Interface fuer Einstellungen (aktuell nur die
// gewaehlte Sprache). Auf Windows/ReactOS ueber die Registry implementiert;
// ein kuenftiges Linux-Backend kann stattdessen z.B. eine INI-Datei unter
// ~/.config/drive-utility nutzen, ohne dass der Aufrufer sich aendert.

#include <string>

namespace du {

class ISettingsStore {
public:
    virtual ~ISettingsStore() = default;
    virtual bool GetString(const std::wstring& key, std::wstring& outValue) = 0;
    virtual void SetString(const std::wstring& key, const std::wstring& value) = 0;
};

// Liefert die auf der aktuellen Plattform passende Implementierung.
ISettingsStore& GetSettingsStore();

} // namespace du