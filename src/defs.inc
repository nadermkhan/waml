; ============================================================================
; Wintape Compiler - Constants, Limits, and Structure Offsets (HTML + JS Syntax)
; Target: Native Windows x86-64 PE64 (Common Controls v6 + Per-Monitor DPI v2)
; ============================================================================

; Compiler buffer capacities
SRC_CAP         = 1048576       ; 1 MB source buffer
TOK_CAP         = 32768         ; 32768 tokens * 32 bytes = 1 MB
TEXT_CAP        = 524288        ; 512 KB emitted .text
RDATA_CAP       = 524288        ; 512 KB emitted .rdata
RSRC_CAP        = 524288        ; 512 KB emitted .rsrc (icons + version + manifest)
PE_CAP          = 2097152       ; 2 MB final PE buffer
FIXUP_CAP       = 16384         ; 16384 fixups * 24 bytes
SYM_CAP         = 1024          ; 1024 variables (global + local)
CTRL_CAP        = 256           ; 256 UI controls
FN_CAP          = 256           ; 256 user functions
TIMER_CAP       = 16            ; 16 timers
MENU_CAP        = 16            ; 16 top-level menus
MITEM_CAP       = 128           ; 128 menu items
INITOP_CAP      = 512           ; 512 declarative HTML init ops (options, tips, values)
SCRIPT_CAP      = 64            ; 64 <script> / imported module blocks
RT_MAX          = 80            ; 80 runtime entry points

; Token structure (40 bytes -> exact source span tracking!)
TOK_SIZE        = 40
TOK.type        = 0             ; dd
TOK.src_off     = 4             ; dd (byte offset in src_buf)
TOK.ptr         = 8             ; dq
TOK.len         = 16            ; dq
TOK.ival        = 24            ; dq
TOK.span        = 32            ; dd (byte width in src_buf)
TOK.line        = 36            ; dd (compat/fallback)

; Fixup structure (24 bytes)
FIX_SIZE        = 24
FIX.kind        = 0             ; dd
FIX.patch_off   = 4             ; dd (offset in text_buf of rel32/disp32)
FIX.target      = 8             ; dq (index or section offset)
FIX.extra       = 16            ; dq

; Fixup kinds
FIX_IAT         = 1             ; disp32 -> IAT[target]
FIX_RDATA       = 2             ; disp32 -> RDATA + target
FIX_DATA        = 3             ; disp32 -> DATA + target
FIX_TEXT        = 4             ; rel32  -> TEXT + target
FIX_FUNC        = 5             ; rel32  -> TEXT + fn_table[target].text_off
FIX_RT          = 6             ; rel32  -> TEXT + rt_offsets[target]

; Symbol structure (64 bytes)
SYM_SIZE        = 64
SYM.name_ptr    = 0             ; dq
SYM.name_len    = 8             ; dq
SYM.vtype       = 16            ; dd (VAL_INT..VAL_PTR)
SYM.is_local    = 20            ; dd (0=global in .data, 1=local on stack [rbp-off])
SYM.offset      = 24            ; dq (.data offset or positive stack offset from rbp)
SYM.scope       = 32            ; dd (0=global, >0=current fn/handler id)
SYM.is_const    = 36            ; dd (1 if declared with `const`)
SYM.read_count  = 40            ; dd (number of times read; 0 => W0103 unused)
SYM.decl_off    = 44            ; dd (byte offset in src_buf of declaration)
SYM.is_nullable = 48            ; dd (1 if declared T?, can hold null)
SYM.str_buf_off = 56            ; dq (backing 4KB buffer offset for nullable string?)

; Control structure (112 bytes)
CTRL_SIZE       = 112
CTRL.name_ptr   = 0             ; dq (id="..." name, or 0 if anonymous)
CTRL.name_len   = 8             ; dq
CTRL.kind       = 16            ; dd (CTRL_LBL..CTRL_HOTKEY)
CTRL.id         = 20            ; dd (1000 + index)
CTRL.x          = 24            ; dd
CTRL.y          = 28            ; dd
CTRL.w          = 32            ; dd
CTRL.h          = 36            ; dd
CTRL.text_off   = 40            ; dq (offset in rdata_buf of initial text)
CTRL.has_handler = 48           ; dd (0 or 1)
CTRL.handler_off = 52           ; dd (offset in text_buf of handler fn)
CTRL.index      = 56            ; dd
CTRL.src_off    = 60            ; dd (byte offset in src_buf of tag)
CTRL.ev_ptr     = 64            ; dq (inline JS event handler string)
CTRL.ev_len     = 72            ; dq
CTRL.ev_src_off = 80            ; dd (byte offset in src_buf of event attr value)
CTRL.src_span   = 84            ; dd (byte length of tag name)

; Function structure (80 bytes — supports typed parameters & return types!)
FN_SIZE         = 80
FN.name_ptr     = 0             ; dq
FN.name_len     = 8             ; dq
FN.text_off     = 16            ; dd (offset in text_buf)
FN.param_count  = 20            ; dd
FN.ret_type     = 24            ; dd (VAL_INT..VAL_PTR)
FN.defined      = 28            ; dd (0=forward ref, 1=defined)
FN.call_count   = 32            ; dd (number of calls; 0 => W0104 unused)
FN.decl_off     = 36            ; dd (byte offset in src_buf of def or first call)
FN.has_ret_type = 40            ; dd (1 if explicit `: type` annotation)
FN.ret_nullable = 44            ; dd (1 if return type is nullable `T?`)
FN.param_types  = 48            ; 8 * db (VAL_* or 0xFF if untyped)
FN.param_null   = 56            ; 8 * db (0 or 1 if param is nullable)

; Timer structure (40 bytes)
TMR_SIZE        = 40
TMR.id          = 0             ; dd (1..16)
TMR.ms          = 4             ; dd
TMR.handler_off = 8             ; dd
TMR.has_handler = 12            ; dd
TMR.ev_ptr      = 16            ; dq
TMR.ev_len      = 24            ; dq
TMR.ev_src_off  = 32            ; dd

; Menu structure (24 bytes)
MENU_SIZE       = 24
MENU.title_off  = 0             ; dq (rdata offset)
MENU.first_item = 8             ; dd
MENU.item_count = 12            ; dd

; Menu Item structure (48 bytes)
MITEM_SIZE        = 48
MITEM.title_off   = 0           ; dq
MITEM.id          = 8           ; dd (2000 + idx)
MITEM.is_sep      = 12          ; dd
MITEM.handler_off = 16          ; dd
MITEM.has_handler = 20          ; dd
MITEM.ev_ptr      = 24          ; dq
MITEM.ev_len      = 32          ; dq
MITEM.ev_src_off  = 40          ; dd

; Declarative HTML InitOp structure (32 bytes)
INITOP_SIZE     = 32
INITOP.op       = 0             ; dd
INITOP.ctrl_idx = 4             ; dd
INITOP.kind     = 8             ; dd
INITOP.rdata_off = 16           ; dq
INITOP.ival     = 24            ; dq

INIT_OPTION     = 1             ; add option string to list/combo/tab/tree/lview
INIT_TIP        = 2             ; attach tooltip string to ctrl
INIT_INT_VAL    = 3             ; set numeric value/checked/selected on ctrl
INIT_IP_VAL     = 4             ; set IPv4 string on ip ctrl

; Script slice (24 bytes)
SLICE_SIZE      = 24
SLICE.ptr       = 0             ; dq
SLICE.len       = 8             ; dq
SLICE.src_off   = 16            ; dd (byte offset in src_buf)

; Value types
VAL_INT         = 0
VAL_STR         = 1
VAL_BOOL        = 2
VAL_ARRAY       = 3
VAL_MAP         = 4
VAL_PTR         = 5
VAL_NULL        = 6
VAL_ANY         = 255           ; untyped parameter wildcard

; Control kinds (24 Win32 & Common Controls v6 widgets)
CTRL_LBL        = 0             ; <label> / <p> / <span>  -> STATIC
CTRL_BTN        = 1             ; <button>                -> BUTTON
CTRL_IN         = 2             ; <input>                 -> EDIT
CTRL_PASS       = 3             ; <password> / input[password] -> EDIT (ES_PASSWORD)
CTRL_MEMO       = 4             ; <textarea>              -> EDIT (multiline)
CTRL_CHK        = 5             ; <checkbox> / input[checkbox] -> BUTTON (BS_AUTOCHECKBOX)
CTRL_RADIO      = 6             ; <radio> / input[radio]  -> BUTTON (BS_AUTORADIOBUTTON)
CTRL_BAR        = 7             ; <progress>              -> msctls_progress32
CTRL_SLIDER     = 8             ; <slider> / <range>      -> msctls_trackbar32
CTRL_LIST       = 9             ; <listbox>               -> LISTBOX
CTRL_COMBO      = 10            ; <select> / <dropdown>   -> COMBOBOX
CTRL_BOX        = 11            ; <group> / <fieldset>    -> BUTTON (BS_GROUPBOX)
CTRL_SEP        = 12            ; <hr> / <divider>        -> STATIC (SS_ETCHEDHORZ)
CTRL_SCROLL     = 13            ; <scrollbar>             -> SCROLLBAR
CTRL_STATUS     = 14            ; <statusbar>             -> msctls_statusbar32
CTRL_TAB        = 15            ; <tabs>                  -> SysTabControl32
CTRL_SPIN       = 16            ; <spinner>               -> msctls_updown32
CTRL_DATE       = 17            ; <datepicker> / input[date] -> SysDateTimePick32
CTRL_CAL        = 18            ; <calendar>              -> SysMonthCal32
CTRL_TREE       = 19            ; <tree>                  -> SysTreeView32
CTRL_LVIEW      = 20            ; <table> / <listview>    -> SysListView32
CTRL_LINK       = 21            ; <a> / <link>            -> SysLink
CTRL_IP         = 22            ; <ip>                    -> SysIPAddress32
CTRL_HOTKEY     = 23            ; <hotkey> / <shortcut>   -> msctls_hotkey32

; JS Token types
TOK_EOF         = 0
TOK_SEMI        = 1
TOK_INT         = 2
TOK_STR         = 3
TOK_IDENT       = 4

TOK_LBRACE      = 10
TOK_RBRACE      = 11
TOK_LPAREN      = 12
TOK_RPAREN      = 13
TOK_COMMA       = 14
TOK_DOT         = 15
TOK_COLON       = 16
TOK_QUESTION    = 17
TOK_LBRACK      = 18
TOK_RBRACK      = 19

TOK_ASSIGN      = 20
TOK_PLUSEQ      = 21
TOK_MINUSEQ     = 22
TOK_STAREQ      = 23
TOK_PLUSPLUS    = 24
TOK_MINUSMINUS  = 25
TOK_PLUS        = 26
TOK_MINUS       = 27
TOK_STAR        = 28
TOK_SLASH       = 29
TOK_PERCENT     = 30
TOK_EQ          = 31
TOK_NE          = 32
TOK_LT          = 33
TOK_LE          = 34
TOK_GT          = 35
TOK_GE          = 36
TOK_AND         = 37
TOK_OR          = 38
TOK_XOR         = 39
TOK_BANG        = 40
TOK_LAND        = 41
TOK_LOR         = 42
TOK_QQ          = 43            ; ?? null-coalescing operator

; JS Keywords
KW_LET          = 50
KW_VAR          = 51
KW_CONST        = 52
KW_FUNCTION     = 53
KW_RETURN       = 54
KW_IF           = 55
KW_ELSE         = 56
KW_WHILE        = 57
KW_FOR          = 58
KW_TRUE         = 59
KW_FALSE        = 60
KW_NULL         = 61
KW_IMPORT       = 62
KW_EXTERN       = 63
KW_AS           = 64

; Target PE Import indices (69 APIs across 7 DLLs)
; kernel32.dll (0..19)
IMP_ExitProcess          = 0
IMP_GetModuleHandleA     = 1
IMP_GetProcAddress       = 2
IMP_GetTickCount64       = 3
IMP_CreateFileA          = 4
IMP_ReadFile             = 5
IMP_WriteFile            = 6
IMP_CloseHandle          = 7
IMP_lstrlenA             = 8
IMP_lstrcpynA            = 9
IMP_lstrcatA             = 10
IMP_lstrcmpA             = 11
IMP_MulDiv               = 12
IMP_GetStdHandle         = 13
IMP_Sleep                = 14
IMP_GetProcessHeap       = 15
IMP_HeapAlloc            = 16
IMP_HeapFree             = 17
IMP_LoadLibraryA         = 18
IMP_FreeLibrary          = 19

; user32.dll (20..53)
IMP_RegisterClassExA     = 20
IMP_CreateWindowExA      = 21
IMP_ShowWindow           = 22
IMP_UpdateWindow         = 23
IMP_GetMessageA          = 24
IMP_TranslateMessage     = 25
IMP_DispatchMessageA     = 26
IMP_DefWindowProcA       = 27
IMP_PostQuitMessage      = 28
IMP_DestroyWindow        = 29
IMP_MessageBoxA          = 30
IMP_SetWindowTextA       = 31
IMP_GetWindowTextA       = 32
IMP_SendMessageA         = 33
IMP_EnableWindow         = 34
IMP_SetFocus             = 35
IMP_SetTimer             = 36
IMP_KillTimer            = 37
IMP_MessageBeep          = 38
IMP_LoadCursorA          = 39
IMP_LoadIconA            = 40
IMP_GetSystemMetrics     = 41
IMP_AdjustWindowRectEx   = 42
IMP_SetWindowPos         = 43
IMP_GetDC                = 44
IMP_ReleaseDC            = 45
IMP_InvalidateRect       = 46
IMP_CreateMenu           = 47
IMP_CreatePopupMenu      = 48
IMP_AppendMenuA          = 49
IMP_SetMenu              = 50
IMP_GetScrollPos         = 51
IMP_SetScrollPos         = 52
IMP_SetScrollRange       = 53

; gdi32.dll (54..58)
IMP_CreateFontA          = 54
IMP_DeleteObject         = 55
IMP_GetDeviceCaps        = 56
IMP_SetBkMode            = 57
IMP_GetStockObject       = 58

; comctl32.dll (59)
IMP_InitCommonControlsEx = 59

; shell32.dll (60..63)
IMP_ShellExecuteA        = 60
IMP_SHBrowseForFolderA   = 61
IMP_SHGetPathFromIDListA = 62
IMP_ShellAboutA          = 63

; comdlg32.dll (64..68)
IMP_GetOpenFileNameA     = 64
IMP_GetSaveFileNameA     = 65
IMP_ChooseColorA         = 66
IMP_ChooseFontA          = 67
IMP_PrintDlgA            = 68

; ole32.dll (69)
IMP_CoTaskMemFree        = 69

IMP_COUNT                = 70
PE_DLL_COUNT             = 7
PE_IAT_QWORDS            = IMP_COUNT + PE_DLL_COUNT  ; 77 qwords = 616 bytes

; Runtime helper table indices (RT_*)
RT_START                 = 0
RT_WNDPROC               = 1
RT_INIT_RUNTIME          = 2
RT_SCALE_DPI             = 3
RT_MAKE_FONT             = 4
RT_CREATE_MAIN_WIN       = 5
RT_MSG_LOOP              = 6
RT_CREATE_CTRL           = 7
RT_ON_DPI_CHANGED        = 8
RT_ALLOC_SCRATCH         = 9
RT_ITOA                  = 10
RT_ATOI                  = 11
RT_STRCAT                = 12
RT_GET_TEXT              = 13
RT_SET_TEXT              = 14
RT_READ_FILE             = 15
RT_WRITE_FILE            = 16
RT_PRINT_STR             = 17
RT_RAND                  = 18
RT_MSG_BOX               = 19
RT_ASK_BOX               = 20
RT_SHELL_OPEN            = 21
RT_STR_EQ                = 22
RT_TOPLEVEL_INIT         = 23
RT_CREATE_CONTROLS       = 24
RT_DISPATCH_CMD          = 25
RT_DISPATCH_TIMER        = 26
RT_START_TIMERS          = 27
RT_CREATE_MENUS          = 28
RT_DISPATCH_NOTIFY       = 29
RT_DISPATCH_HSCROLL      = 30
RT_ON_HSCROLL            = 31
RT_TAB_ADD               = 32
RT_TREE_ADD              = 33
RT_LVIEW_ADD             = 34
RT_ADD_TIP               = 35
RT_OPEN_FILE_DLG         = 36
RT_SAVE_FILE_DLG         = 37
RT_PICK_COLOR_DLG        = 38
RT_WIN_INIT              = 39
RT_IP_SET                = 40
RT_IP_GET                = 41
RT_MEM_ALLOC             = 42
RT_MEM_FREE              = 43
RT_MEM_COPY              = 44
RT_ARR_NEW               = 45
RT_ARR_PUSH              = 46
RT_ARR_POP               = 47
RT_ARR_GET               = 48
RT_ARR_SET               = 49
RT_MAP_NEW               = 50
RT_MAP_SET               = 51
RT_MAP_GET               = 52
RT_MAP_HAS               = 53
RT_MAP_DEL               = 54
RT_MEM_READ8             = 55
RT_MEM_WRITE8            = 56
RT_MEM_READ64            = 57
RT_MEM_WRITE64           = 58
RT_MSGBOX_EX             = 59
RT_PROMPT_DLG            = 60
RT_PROMPT_WNDPROC        = 61
RT_PICK_FOLDER_DLG       = 62
RT_PICK_FONT_DLG         = 63
RT_PRINT_DLG             = 64
RT_ABOUT_DLG             = 65
RT_FFI_RESOLVE           = 66

; Target .data fixed layout
G_HINST                  = 0
G_HWND                   = 8
G_FONT                   = 16
G_DPI                    = 24
G_SCRATCH_IDX            = 32
G_RNG_STATE              = 40
G_NUM_CTRLS              = 48
G_FN_SET_DPI_CTX         = 56
G_FN_GET_DPI_WIN         = 64
G_FN_ADJ_RECT_DPI        = 72
G_WIN_W                  = 80
G_WIN_H                  = 88
G_EXIT_CODE              = 96
G_STATUS_HWND            = 104
G_TOOLTIP_HWND           = 112
G_HEAP                   = 120          ; Process heap handle
G_MEM_ALLOCS             = 128          ; Live allocation counter
G_HICON                  = 136          ; Loaded custom/default app icon handle
G_PROMPT_DONE            = 144          ; Modal prompt state (0=open, 1=OK, 2=Cancel)
G_PROMPT_EDIT            = 152          ; Modal prompt EDIT HWND
G_PROMPT_HWND            = 160          ; Modal prompt dialog HWND
G_CUST_COLORS            = 168          ; 16 * 4 = 64 bytes (168..231)
G_CTRL_TABLE             = 240          ; 256 * 32 = 8192 bytes (240..8432)
G_SCRATCH_BASE           = 8432         ; 8 * 4096 = 32768 bytes (8432..41200)
G_VARS_BASE              = 41200        ; dynamic user globals start here

; Target ControlMeta entry (32 bytes each in G_CTRL_TABLE)
CMETA_SIZE               = 32
CMETA.hwnd               = 0            ; dq
CMETA.x                  = 8            ; dd
CMETA.y                  = 12           ; dd
CMETA.w                  = 16           ; dd
CMETA.h                  = 20           ; dd
CMETA.kind               = 24           ; dd
CMETA.id                 = 28           ; dd

; Scratch / string variable buffer size in target app
STR_BUF_SIZE             = 4096

; Target PE constants
PE_IMAGE_BASE            = 0x0000000140000000
PE_FILE_ALIGN            = 0x200
PE_SECT_ALIGN            = 0x1000
PE_HEADER_SIZE           = 0x400
PE_SUBSYS_GUI            = 2
PE_SUBSYS_CLI            = 3
