#pragma once

// Ressourcen- und Steuerelement-IDs. Wird sowohl von der .rc-Datei als auch
// von den C++-Quellen eingebunden, daher rein praeprozessorbasiert.

#define IDI_APPICON 100

#define IDC_TREEVIEW    1001
#define IDC_TOOLBAR     1002
#define IDC_STATUSBAR   1003
#define IDC_DETAILPANEL 1004

// Toolbar-Befehle
#define IDC_TB_VIEW      2001
#define IDC_TB_FIRSTAID  2002
#define IDC_TB_PARTITION 2003
#define IDC_TB_ERASE     2004
#define IDC_TB_RESTORE   2005
#define IDC_TB_MOUNT     2006
#define IDC_TB_INFO      2007

// Menuepunkte
#define IDM_LANG_DE     3010
#define IDM_LANG_EN     3011
#define IDM_LANG_FR     3012
#define IDM_LANG_IT     3013
#define IDM_LANG_ES     3014
#define IDM_HELP_ABOUT  3020

// Menu: Datei
#define IDM_FILE_NEW_IMAGE_BLANK   3101
#define IDM_FILE_OPEN_IMAGE        3102
#define IDM_FILE_CLOSE             3103
#define IDM_FILE_GET_INFO          3104
#define IDM_FILE_SHOW_IN_EXPLORER  3105
#define IDM_FILE_RUN_FIRST_AID     3106
#define IDM_FILE_RENAME            3107
#define IDM_FILE_EJECT             3108

// Menu: Bearbeiten
#define IDM_EDIT_RESTORE           3110
#define IDM_EDIT_PARTITION         3111
#define IDM_EDIT_ERASE             3112
#define IDM_EDIT_UNDO              3113
#define IDM_EDIT_REDO              3114
#define IDM_EDIT_CUT               3115
#define IDM_EDIT_COPY              3116
#define IDM_EDIT_PASTE             3117
#define IDM_EDIT_DELETE            3118
#define IDM_EDIT_SELECT_ALL        3119

// Menu: Images
#define IDM_IMG_VERIFY             3120
#define IDM_IMG_ADD_CHECKSUM       3121
#define IDM_IMG_CONVERT            3122
#define IDM_IMG_RESIZE             3123
#define IDM_IMG_SCAN_RESTORE       3124

// Menu: View
#define IDM_VIEW_ONLY_VOLUMES      3130
#define IDM_VIEW_ALL_DEVICES       3131
#define IDM_VIEW_HIDE_SIDEBAR      3132
#define IDM_VIEW_HIDE_TOOLBAR      3133
#define IDM_VIEW_CUSTOMIZE_TOOLBAR 3134
#define IDM_VIEW_FULLSCREEN        3135