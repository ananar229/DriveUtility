#pragma once

// Uebersetzungssystem: enum-basierte String-Tabelle fuer DE/EN/FR/IT/ES.
// Enthaelt keine Windows-Header und ist damit fuer eine spaetere Linux-GUI
// unveraendert weiterverwendbar.

#include <functional>
#include <string>
#include <vector>

namespace du {

enum class Language {
    German,
    English,
    French,
    Italian,
    Spanish
};

constexpr int kLanguageCount = 5;

enum class Str {
    AppTitle,
    ToolbarView,
    ToolbarFirstAid,
    ToolbarPartition,
    ToolbarErase,
    ToolbarRestore,
    ToolbarMount,
    ToolbarUnmount,
    ToolbarInfo,

    GroupInternal,
    GroupExternal,

    FieldLocation,
    FieldConnection,
    FieldPartitionMap,
    FieldSmartStatus,
    FieldCapacity,
    FieldChildCount,
    FieldType,
    FieldDevice,
    FieldFileSystem,
    FieldVolumeLabel,
    FieldFreeSpace,
    FieldUsedSpace,

    TypeDisk,
    TypeVolume,

    LocationInternal,
    LocationExternal,

    ConnectionUsb,
    ConnectionFireWire,
    ConnectionThunderbolt,
    ConnectionSdCard,
    ConnectionInternal,
    ConnectionNetwork,
    ConnectionVirtual,
    ConnectionUnknown,

    PartitionMapMbr,
    PartitionMapGpt,
    PartitionMapUnknown,

    SmartVerified,
    SmartFailing,
    SmartNotSupported,
    SmartUnknown,

    // Menu: Datei
    MenuFile,
    MenuFileNewImage,
    MenuFileNewImageBlank,
    MenuFileOpenImage,
    MenuFileClose,
    MenuFileGetInfo,
    MenuFileShowInExplorer,
    MenuFileRunFirstAid,
    MenuFileRename,

    // Menu: Bearbeiten
    MenuEdit,
    MenuEditUndo,
    MenuEditRedo,
    MenuEditCut,
    MenuEditCopy,
    MenuEditPaste,
    MenuEditDelete,
    MenuEditSelectAll,

    // Menu: Images
    MenuImages,
    MenuImagesVerify,
    MenuImagesAddChecksum,
    MenuImagesConvert,
    MenuImagesResize,
    MenuImagesScanForRestore,

    // Menu: View
    MenuViewOnlyVolumes,
    MenuViewAllDevices,
    MenuViewHideSidebar,
    MenuViewHideToolbar,
    MenuViewCustomizeToolbar,
    MenuViewFullScreen,

    // Menu: Hilfe
    MenuLanguageGerman,
    MenuLanguageEnglish,
    MenuLanguageFrench,
    MenuLanguageItalian,
    MenuLanguageSpanish,
    MenuHelp,
    MenuHelpSettings,
    MenuHelpAbout,

    AboutTitle,
    AboutText,

    ConfirmEraseTitle,
    ConfirmEraseMessage,
    ConfirmPartitionTitle,
    ConfirmPartitionMessage,
    ConfirmFirstAidTitle,
    ConfirmFirstAidMessage,
    ConfirmRestoreTitle,
    ConfirmRestoreMessage,

    ActionSimulatedNotice,
    StatusReady,
    StatusRunning,
    StatusDone,
    NoSelection,

    ButtonYes,
    ButtonNo,
    ButtonCancel,
    ButtonOk,

    // Sentinel, muss immer der letzte Eintrag bleiben.
    Count
};

class Localization {
public:
    static Localization& Instance();

    void SetLanguage(Language lang);
    Language GetLanguage() const { return current_; }

    const wchar_t* Tr(Str key) const;

    // Wird nach jedem Sprachwechsel aufgerufen, damit die GUI ihre Texte neu setzen kann.
    void AddChangeListener(std::function<void()> listener);

    static const wchar_t* LanguageToCode(Language lang);
    static Language CodeToLanguage(const std::wstring& code, Language fallback = Language::English);

private:
    Localization() = default;
    Language current_ = Language::English;
    std::vector<std::function<void()>> listeners_;
};

inline const wchar_t* Tr(Str key) { return Localization::Instance().Tr(key); }

} // namespace du