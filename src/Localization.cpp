#include "Localization.h"

#include <cstddef>

namespace du {

namespace {

// Spaltenreihenfolge muss exakt der Reihenfolge des Language-Enums entsprechen:
// German, English, French, Italian, Spanish
struct Entry {
    const wchar_t* text[kLanguageCount];
};

// Reihenfolge der Zeilen muss exakt der Reihenfolge des Str-Enums entsprechen (ohne Count).
const Entry kTable[] = {
    // AppTitle
    { L"Laufwerksdienstprogramm", L"Drive Utility", L"Utilitaire de disque", L"Utility disco", L"Utilidad de discos" },
    // ToolbarView
    { L"Ansicht", L"View", L"Présentation", L"Vista", L"Vista" },
    // ToolbarFirstAid
    { L"Erste Hilfe", L"First Aid", L"SOS", L"Pronto soccorso", L"Primeros auxilios" },
    // ToolbarPartition
    { L"Partition", L"Partition", L"Partition", L"Partizione", L"Partición" },
    // ToolbarErase
    { L"Löschen", L"Erase", L"Effacer", L"Inizializza", L"Borrar" },
    // ToolbarRestore
    { L"Wiederherstellen", L"Restore", L"Restaurer", L"Ripristina", L"Restaurar" },
    // ToolbarMount
    { L"Einbinden", L"Mount", L"Monter", L"Monta", L"Montar" },
    // ToolbarUnmount
    { L"Auswerfen", L"Unmount", L"Éjecter", L"Espelli", L"Expulsar" },
    // ToolbarInfo
    { L"Info", L"Info", L"Infos", L"Informazioni", L"Información" },

    // GroupInternal
    { L"Intern", L"Internal", L"Interne", L"Interno", L"Interno" },
    // GroupExternal
    { L"Extern", L"External", L"Externe", L"Esterno", L"Externo" },

    // FieldLocation
    { L"Ort:", L"Location:", L"Emplacement :", L"Posizione:", L"Ubicación:" },
    // FieldConnection
    { L"Verbindung:", L"Connection:", L"Connexion :", L"Connessione:", L"Conexión:" },
    // FieldPartitionMap
    { L"Partitionstabelle:", L"Partition Map:", L"Table de partitions :", L"Mappa partizioni:", L"Mapa de particiones:" },
    // FieldSmartStatus
    { L"S.M.A.R.T.-Status:", L"S.M.A.R.T. status:", L"État S.M.A.R.T. :", L"Stato S.M.A.R.T.:", L"Estado S.M.A.R.T.:" },
    // FieldCapacity
    { L"Kapazität:", L"Capacity:", L"Capacité :", L"Capacità:", L"Capacidad:" },
    // FieldChildCount
    { L"Anzahl Kindobjekte:", L"Child count:", L"Nombre d'éléments enfants :", L"Numero di elementi figlio:", L"Elementos secundarios:" },
    // FieldType
    { L"Typ:", L"Type:", L"Type :", L"Tipo:", L"Tipo:" },
    // FieldDevice
    { L"Gerät:", L"Device:", L"Périphérique :", L"Dispositivo:", L"Dispositivo:" },
    // FieldFileSystem
    { L"Dateisystem:", L"File system:", L"Système de fichiers :", L"File system:", L"Sistema de archivos:" },
    // FieldVolumeLabel
    { L"Name:", L"Name:", L"Nom :", L"Nome:", L"Nombre:" },
    // FieldFreeSpace
    { L"Frei:", L"Free:", L"Libre :", L"Libero:", L"Libre:" },
    // FieldUsedSpace
    { L"Belegt:", L"Used:", L"Utilisé :", L"Utilizzato:", L"Usado:" },

    // TypeDisk
    { L"Laufwerk", L"Disk", L"Disque", L"Disco", L"Disco" },
    // TypeVolume
    { L"Volume", L"Volume", L"Volume", L"Volume", L"Volumen" },

    // LocationInternal
    { L"Intern", L"Internal", L"Interne", L"Interno", L"Interno" },
    // LocationExternal
    { L"Extern", L"External", L"Externe", L"Esterno", L"Externo" },

    // ConnectionUsb
    { L"USB", L"USB", L"USB", L"USB", L"USB" },
    // ConnectionFireWire
    { L"FireWire", L"FireWire", L"FireWire", L"FireWire", L"FireWire" },
    // ConnectionThunderbolt
    { L"Thunderbolt", L"Thunderbolt", L"Thunderbolt", L"Thunderbolt", L"Thunderbolt" },
    // ConnectionSdCard
    { L"SD-Karte", L"SD Card", L"Carte SD", L"Scheda SD", L"Tarjeta SD" },
    // ConnectionInternal
    { L"Intern (SATA/NVMe)", L"Internal (SATA/NVMe)", L"Interne (SATA/NVMe)", L"Interno (SATA/NVMe)", L"Interno (SATA/NVMe)" },
    // ConnectionNetwork
    { L"Netzwerk", L"Network", L"Réseau", L"Rete", L"Red" },
    // ConnectionVirtual
    { L"Virtuell", L"Virtual", L"Virtuel", L"Virtuale", L"Virtual" },
    // ConnectionUnknown
    { L"Unbekannt", L"Unknown", L"Inconnu", L"Sconosciuto", L"Desconocido" },

    // PartitionMapMbr
    { L"Master Boot Record", L"Master Boot Record", L"Master Boot Record", L"Master Boot Record", L"Master Boot Record" },
    // PartitionMapGpt
    { L"GUID-Partitionstabelle", L"GUID Partition Map", L"Table de partition GUID", L"Tabella delle partizioni GUID", L"Tabla de particiones GUID" },
    // PartitionMapUnknown
    { L"Unbekannt", L"Unknown", L"Inconnue", L"Sconosciuta", L"Desconocido" },

    // SmartVerified
    { L"Verifiziert", L"Verified", L"Vérifié", L"Verificato", L"Verificado" },
    // SmartFailing
    { L"Fehlerhaft", L"Failing", L"Défaillant", L"In errore", L"Con errores" },
    // SmartNotSupported
    { L"Nicht unterstützt", L"Not Supported", L"Non pris en charge", L"Non supportato", L"No compatible" },
    // SmartUnknown
    { L"Unbekannt", L"Unknown", L"Inconnu", L"Sconosciuto", L"Desconocido" },

    // MenuFile
    { L"Datei", L"File", L"Fichier", L"File", L"Archivo" },
    // MenuFileNewImage
    { L"Neues Abbild", L"New Image", L"Nouvelle image", L"Nuova immagine", L"Nueva imagen" },
    // MenuFileNewImageBlank
    { L"Leeres Abbild…", L"Blank Image…", L"Image vide…", L"Immagine vuota…", L"Imagen en blanco…" },
    // MenuFileOpenImage
    { L"Disk-Abbild öffnen…", L"Open Disk Image…", L"Ouvrir une image disque…", L"Apri immagine disco…", L"Abrir imagen de disco…" },
    // MenuFileClose
    { L"Schließen", L"Close", L"Fermer", L"Chiudi", L"Cerrar" },
    // MenuFileGetInfo
    { L"Informationen", L"Get Info", L"Obtenir des informations", L"Informazioni", L"Obtener información" },
    // MenuFileShowInExplorer
    { L"Im Explorer anzeigen", L"Show in File Manager", L"Afficher dans l'explorateur", L"Mostra in Esplora file", L"Mostrar en el Explorador" },
    // MenuFileRunFirstAid
    { L"Erste Hilfe ausführen…", L"Run First Aid…", L"Exécuter SOS…", L"Esegui Pronto soccorso…", L"Ejecutar primeros auxilios…" },
    // MenuFileRename
    { L"Umbenennen", L"Rename", L"Renommer", L"Rinomina", L"Cambiar nombre" },

    // MenuEdit
    { L"Bearbeiten", L"Edit", L"Édition", L"Modifica", L"Editar" },
    // MenuEditUndo
    { L"Widerrufen", L"Undo", L"Annuler", L"Annulla", L"Deshacer" },
    // MenuEditRedo
    { L"Wiederholen", L"Redo", L"Rétablir", L"Ripeti", L"Rehacer" },
    // MenuEditCut
    { L"Ausschneiden", L"Cut", L"Couper", L"Taglia", L"Cortar" },
    // MenuEditCopy
    { L"Kopieren", L"Copy", L"Copier", L"Copia", L"Copiar" },
    // MenuEditPaste
    { L"Einfügen", L"Paste", L"Coller", L"Incolla", L"Pegar" },
    // MenuEditDelete
    { L"Löschen", L"Delete", L"Supprimer", L"Elimina", L"Eliminar" },
    // MenuEditSelectAll
    { L"Alles auswählen", L"Select All", L"Tout sélectionner", L"Seleziona tutto", L"Seleccionar todo" },

    // MenuImages
    { L"Abbilder", L"Images", L"Images", L"Immagini", L"Imágenes" },
    // MenuImagesVerify
    { L"Überprüfen", L"Verify", L"Vérifier", L"Verifica", L"Verificar" },
    // MenuImagesAddChecksum
    { L"Prüfsumme hinzufügen", L"Add Checksum", L"Ajouter une somme de contrôle", L"Aggiungi checksum", L"Añadir suma de comprobación" },
    // MenuImagesConvert
    { L"Konvertieren…", L"Convert…", L"Convertir…", L"Converti…", L"Convertir…" },
    // MenuImagesResize
    { L"Größe ändern…", L"Resize…", L"Redimensionner…", L"Ridimensiona…", L"Cambiar tamaño…" },
    // MenuImagesScanForRestore
    { L"Abbild für Wiederherstellung überprüfen", L"Scan Image for Restore", L"Analyser l'image pour la restauration", L"Analizza immagine per il ripristino", L"Analizar imagen para restaurar" },

    // MenuViewOnlyVolumes
    { L"Nur Volumes anzeigen", L"Show Only Volumes", L"Afficher uniquement les volumes", L"Mostra solo i volumi", L"Mostrar solo volúmenes" },
    // MenuViewAllDevices
    { L"Alle Geräte anzeigen", L"Show All Devices", L"Afficher tous les périphériques", L"Mostra tutti i dispositivi", L"Mostrar todos los dispositivos" },
    // MenuViewHideSidebar
    { L"Seitenleiste ausblenden", L"Hide Sidebar", L"Masquer la barre latérale", L"Nascondi barra laterale", L"Ocultar barra lateral" },
    // MenuViewHideToolbar
    { L"Symbolleiste ausblenden", L"Hide Toolbar", L"Masquer la barre d'outils", L"Nascondi barra degli strumenti", L"Ocultar barra de herramientas" },
    // MenuViewCustomizeToolbar
    { L"Symbolleiste anpassen…", L"Customize Toolbar…", L"Personnaliser la barre d'outils…", L"Personalizza barra degli strumenti…", L"Personalizar barra de herramientas…" },
    // MenuViewFullScreen
    { L"Vollbild", L"Enter Full Screen", L"Plein écran", L"Schermo intero", L"Pantalla completa" },

    // MenuLanguageGerman
    { L"Deutsch", L"German", L"Allemand", L"Tedesco", L"Alemán" },
    // MenuLanguageEnglish
    { L"Englisch", L"English", L"Anglais", L"Inglese", L"Inglés" },
    // MenuLanguageFrench
    { L"Französisch", L"French", L"Français", L"Francese", L"Francés" },
    // MenuLanguageItalian
    { L"Italienisch", L"Italian", L"Italien", L"Italiano", L"Italiano" },
    // MenuLanguageSpanish
    { L"Spanisch", L"Spanish", L"Espagnol", L"Spagnolo", L"Español" },
    // MenuHelp
    { L"Hilfe", L"Help", L"Aide", L"Aiuto", L"Ayuda" },
    // MenuHelpSettings
    { L"Einstellungen…", L"Preferences…", L"Préférences…", L"Preferenze…", L"Preferencias…" },
    // MenuHelpAbout
    { L"Über Laufwerksdienstprogramm", L"About Drive Utility", L"À propos de Utilitaire de disque", L"Informazioni su Utility disco", L"Acerca de Utilidad de discos" },

    // AboutTitle
    { L"Über", L"About", L"À propos", L"Informazioni", L"Acerca de" },
    // AboutText
    { L"Laufwerksdienstprogramm\nEin Werkzeug zur Verwaltung von Laufwerken und Volumes.",
      L"Drive Utility\nA tool for managing disks and volumes.",
      L"Utilitaire de disque\nUn outil pour gérer les disques et les volumes.",
      L"Utility disco\nUno strumento per gestire dischi e volumi.",
      L"Utilidad de discos\nUna herramienta para administrar discos y volúmenes." },

    // ConfirmEraseTitle
    { L"Volume löschen?", L"Erase Volume?", L"Effacer le volume ?", L"Inizializzare il volume?", L"¿Borrar el volumen?" },
    // ConfirmEraseMessage
    { L"Dadurch werden alle Daten auf diesem Volume unwiderruflich gelöscht. Diese Aktion wird in dieser Version nur simuliert und nimmt keine echten Änderungen vor.",
      L"This will permanently erase all data on this volume. In this version the action is only simulated and makes no real changes.",
      L"Cela effacera définitivement toutes les données de ce volume. Dans cette version, l'action est simulée et n'apporte aucune modification réelle.",
      L"Questa operazione cancellerà definitivamente tutti i dati su questo volume. In questa versione l'azione viene solo simulata e non apporta modifiche reali.",
      L"Esto borrará permanentemente todos los datos de este volumen. En esta versión, la acción solo se simula y no realiza cambios reales." },
    // ConfirmPartitionTitle
    { L"Partitionierung ändern?", L"Change Partitioning?", L"Modifier le partitionnement ?", L"Modificare la partizione?", L"¿Cambiar la partición?" },
    // ConfirmPartitionMessage
    { L"Dadurch wird das Partitionsschema dieses Laufwerks geändert. Diese Aktion wird in dieser Version nur simuliert und nimmt keine echten Änderungen vor.",
      L"This will change the partition scheme of this disk. In this version the action is only simulated and makes no real changes.",
      L"Cela modifiera le schéma de partitionnement de ce disque. Dans cette version, l'action est simulée et n'apporte aucune modification réelle.",
      L"Questa operazione modificherà lo schema delle partizioni di questo disco. In questa versione l'azione viene solo simulata e non apporta modifiche reali.",
      L"Esto cambiará el esquema de particiones de este disco. En esta versión, la acción solo se simula y no realiza cambios reales." },
    // ConfirmFirstAidTitle
    { L"Datenträgerprüfung ausführen?", L"Run First Aid?", L"Exécuter SOS ?", L"Eseguire Pronto soccorso?", L"¿Ejecutar primeros auxilios?" },
    // ConfirmFirstAidMessage
    { L"Dies prüft das Volume auf Fehler und repariert es bei Bedarf. Diese Aktion wird in dieser Version nur simuliert und nimmt keine echten Änderungen vor.",
      L"This checks the volume for errors and repairs it if needed. In this version the action is only simulated and makes no real changes.",
      L"Ceci vérifie le volume à la recherche d'erreurs et le répare si nécessaire. Dans cette version, l'action est simulée et n'apporte aucune modification réelle.",
      L"Questa operazione controlla il volume alla ricerca di errori e lo ripara se necessario. In questa versione l'azione viene solo simulata e non apporta modifiche reali.",
      L"Esto comprueba si el volumen tiene errores y lo repara si es necesario. En esta versión, la acción solo se simula y no realiza cambios reales." },
    // ConfirmRestoreTitle
    { L"Wiederherstellung starten?", L"Start Restore?", L"Démarrer la restauration ?", L"Avviare il ripristino?", L"¿Iniciar restauración?" },
    // ConfirmRestoreMessage
    { L"Dadurch wird der Inhalt dieses Volumes durch ein Abbild ersetzt. Diese Aktion wird in dieser Version nur simuliert und nimmt keine echten Änderungen vor.",
      L"This will replace the contents of this volume with an image. In this version the action is only simulated and makes no real changes.",
      L"Cela remplacera le contenu de ce volume par une image. Dans cette version, l'action est simulée et n'apporte aucune modification réelle.",
      L"Questa operazione sostituirà il contenuto di questo volume con un'immagine. In questa versione l'azione viene solo simulata e non apporta modifiche reali.",
      L"Esto reemplazará el contenido de este volumen con una imagen. En esta versión, la acción solo se simula y no realiza cambios reales." },

    // ActionSimulatedNotice
    { L"Aktion simuliert (es wurden keine Daten verändert).",
      L"Action simulated (no data was changed).",
      L"Action simulée (aucune donnée n'a été modifiée).",
      L"Azione simulata (nessun dato è stato modificato).",
      L"Acción simulada (no se modificaron datos)." },
    // StatusReady
    { L"Bereit", L"Ready", L"Prêt", L"Pronto", L"Listo" },
    // StatusRunning
    { L"Wird ausgeführt…", L"Running…", L"En cours d'exécution…", L"In esecuzione…", L"En ejecución…" },
    // StatusDone
    { L"Fertig", L"Done", L"Terminé", L"Completato", L"Completado" },
    // NoSelection
    { L"Kein Laufwerk ausgewählt.", L"No disk selected.", L"Aucun disque sélectionné.", L"Nessun disco selezionato.", L"Ningún disco seleccionado." },

    // ButtonYes
    { L"Ja", L"Yes", L"Oui", L"Sì", L"Sí" },
    // ButtonNo
    { L"Nein", L"No", L"Non", L"No", L"No" },
    // ButtonCancel
    { L"Abbrechen", L"Cancel", L"Annuler", L"Annulla", L"Cancelar" },
    // ButtonOk
    { L"OK", L"OK", L"OK", L"OK", L"OK" },
};

constexpr std::size_t kTableSize = sizeof(kTable) / sizeof(kTable[0]);
static_assert(kTableSize == static_cast<std::size_t>(Str::Count),
              "Localization::kTable ist nicht synchron mit dem Str-Enum");

} // namespace

Localization& Localization::Instance() {
    static Localization instance;
    return instance;
}

void Localization::SetLanguage(Language lang) {
    if (current_ == lang) {
        return;
    }
    current_ = lang;
    for (const auto& listener : listeners_) {
        listener();
    }
}

const wchar_t* Localization::Tr(Str key) const {
    const auto index = static_cast<std::size_t>(key);
    if (index >= kTableSize) {
        return L"?";
    }
    return kTable[index].text[static_cast<int>(current_)];
}

void Localization::AddChangeListener(std::function<void()> listener) {
    listeners_.push_back(std::move(listener));
}

const wchar_t* Localization::LanguageToCode(Language lang) {
    switch (lang) {
        case Language::German: return L"de";
        case Language::English: return L"en";
        case Language::French: return L"fr";
        case Language::Italian: return L"it";
        case Language::Spanish: return L"es";
    }
    return L"en";
}

Language Localization::CodeToLanguage(const std::wstring& code, Language fallback) {
    if (code == L"de") return Language::German;
    if (code == L"en") return Language::English;
    if (code == L"fr") return Language::French;
    if (code == L"it") return Language::Italian;
    if (code == L"es") return Language::Spanish;
    return fallback;
}

} // namespace du