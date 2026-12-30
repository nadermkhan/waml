; ============================================================================
; waml Compiler - Constants, Limits, and Structure Offsets (HTML + JS Syntax)
; Target: Native Windows x86-64 PE64 (Common Controls v6 + Per-Monitor DPI v2)
; ============================================================================

; Compiler buffer capacities
SRC_CAP         = 4194304       ; 4 MB source buffer
TOK_CAP         = 32768         ; 32768 tokens * 32 bytes = 1 MB
TEXT_CAP        = 524288        ; 512 KB emitted .text
RDATA_CAP       = 524288        ; 512 KB emitted .rdata
RSRC_CAP        = 2097152       ; 2 MB emitted .rsrc (icons + embedded assets + version + manifest)
PE_CAP          = 4194304       ; 4 MB final PE buffer
EMBED_CAP       = 16            ; max 16 embedded RT_RCDATA assets (IDs 101..116)
EMBED_BUF_CAP   = 2097152       ; 2 MB embedded asset staging buffer
FIXUP_CAP       = 16384         ; 16384 fixups * 24 bytes
SYM_CAP         = 1024          ; 1024 variables (global + local)
CTRL_CAP        = 256           ; 256 UI controls
FN_CAP          = 256           ; 256 user functions
TIMER_CAP       = 16            ; 16 timers
MENU_CAP        = 16            ; 16 top-level menus
MITEM_CAP       = 128           ; 128 menu items
INITOP_CAP      = 512           ; 512 declarative HTML init ops (options, tips, values)
SCRIPT_CAP      = 128           ; 128 <script> / imported module blocks
STRUCT_CAP      = 64            ; 64 user struct definitions
FIELD_CAP       = 512           ; 512 total struct fields
DEFER_CAP       = 16            ; max 16 deferred cleanups per function/handler
LINETAB_CAP     = 4096          ; max 4096 compact PC-to-line entries (8 bytes each)
JDIAG_CAP       = 64            ; max 64 structured JSON diagnostics for --check --json
JDIAG_SIZE      = 128           ; 128 bytes per recorded JSON diagnostic
DLG_CAP         = 16            ; max 16 modal <dialog> sub-windows
DLG_SIZE        = 64            ; 64 bytes per <dialog> descriptor
BIND_CAP        = 64            ; max 64 reactive {{...}} UI bindings
BIND_SIZE       = 48            ; 48 bytes per reactive binding descriptor
IALIAS_CAP      = 128           ; max 128 ES6 named import aliases (`import { a [as b] } from ...`)
IALIAS_SIZE     = 48            ; 48 bytes per named import alias
NSALIAS_CAP     = 32            ; max 32 ES6 namespace aliases (`import * as c from std.crypto`)
NSALIAS_SIZE    = 32            ; 32 bytes per namespace alias
RT_MAX          = 256           ; 256 runtime entry points

IALIAS.local_ptr = 0            ; dq
IALIAS.local_len = 8            ; dq
IALIAS.orig_ptr  = 16           ; dq
IALIAS.orig_len  = 24           ; dq
IALIAS.ns_ptr    = 32           ; dq
IALIAS.ns_len    = 40           ; dq

NSALIAS.alias_ptr  = 0          ; dq
NSALIAS.alias_len  = 8          ; dq
NSALIAS.target_ptr = 16         ; dq
NSALIAS.target_len = 24         ; dq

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

; Symbol structure (72 bytes)
SYM_SIZE        = 72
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
SYM.is_param    = 52            ; dd (1 if function parameter, 0 if local/global)
SYM.elem_type   = 56            ; dd (element VAL_* for T[] or struct_idx for VAL_STRUCT, 255=untyped)
SYM.elem_sub    = 60            ; dd (element struct_idx for Task[] typed struct arrays, 255=none)
SYM.is_state    = 64            ; dd (1 if declared with reactive `state`)
SYM.str_buf_off = 56            ; dq (compat alias)

; Struct definition (32 bytes)
STRUCT_SIZE     = 32
STRUCT.name_ptr = 0             ; dq
STRUCT.name_len = 8             ; dq
STRUCT.first_f  = 16            ; dd (starting index in field_table)
STRUCT.f_count  = 20            ; dd (number of fields)
STRUCT.decl_off = 24            ; dd

; Struct field definition (32 bytes)
FIELD_SIZE      = 32
FIELD.name_ptr  = 0             ; dq
FIELD.name_len  = 8             ; dq
FIELD.vtype     = 16            ; dd (VAL_*)
FIELD.offset    = 20            ; dd (byte offset = idx * 8)
FIELD.elem_type = 24            ; dd (sub-type if array/struct)

; Control structure (160 bytes)
CTRL_SIZE       = 160
CTRL.name_ptr   = 0             ; dq (id="..." name, or 0 if anonymous)
CTRL.name_len   = 8             ; dq
CTRL.kind       = 16            ; dd (CTRL_LBL..CTRL_SPLITTER)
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
CTRL.ev2_ptr    = 88            ; dq (secondary handler: ondblclick)
CTRL.ev2_len    = 96            ; dq
CTRL.ev2_src_off = 104          ; dd
CTRL.ev2_handler_off = 108      ; dd
CTRL.has_ev2    = 112           ; dd (1 if ondblclick present)
CTRL.ev_is_input = 116          ; dd (1 if oninput present on edit/textarea)
CTRL.anchor     = 120           ; dd (bitmask: 1=L, 2=T, 4=R, 8=B)
CTRL.owner_dlg  = 124           ; dd (0 = main <window>, 1..16 = <dialog> index + 1)
CTRL.style_flags = 128          ; dd (b0=bold, b1=center, b2=right, b3=WS_GROUP, b4=marquee, b5=num, b6=custom_cols, b8..15=font_pt)
CTRL.fg_color   = 132           ; dd (0x00BBGGRR COLORREF, -1 = default)
CTRL.parent_ctrl = 136          ; dd (-1 = main/dlg, >=0 = <scrollview>/<splitter> ctrl idx)
CTRL.tab_owner  = 140           ; dd (-1 = none, >=0 = <tabs> ctrl idx)
CTRL.tab_page   = 144           ; dd (0..N tab page index)
CTRL.extra_val  = 148           ; dd (split pos / number min / scroll content_h)
CTRL.extra_val2 = 152           ; dd (number max / splitter pane_side / item_count)
CTRL.first_item = 156           ; dd (first mitem_table idx for <toolbar>/<splitbutton>, -1 if none)

; Modal <dialog> structure (64 bytes)
DLG.name_ptr    = 0             ; dq
DLG.name_len    = 8             ; dq
DLG.title_off   = 16            ; dq (.rdata offset)
DLG.w           = 24            ; dd
DLG.h           = 28            ; dd
DLG.index       = 32            ; dd
DLG.src_off     = 36            ; dd

; Reactive {{...}} UI binding structure (48 bytes)
BIND.ctrl_idx   = 0             ; dd
BIND.ctrl_kind  = 4             ; dd
BIND.is_value   = 8             ; dd (0=text/caption, 1=value, 2=checked, 3=disabled, 4=visible)
BIND.src_off    = 12            ; dd
BIND.tpl_ptr    = 16            ; dq
BIND.tpl_len    = 24            ; dq

ANCHOR_L        = 1
ANCHOR_T        = 2
ANCHOR_R        = 4
ANCHOR_B        = 8

; Function structure (96 bytes — supports typed parameters, return types & struct/T[] sub-types!)
FN_SIZE         = 96
FN.name_ptr     = 0             ; dq
FN.name_len     = 8             ; dq
FN.text_off     = 16            ; dd (offset in text_buf)
FN.param_count  = 20            ; dd
FN.ret_type     = 24            ; dd (VAL_INT..VAL_STRUCT)
FN.defined      = 28            ; dd (0=forward ref, 1=defined)
FN.call_count   = 32            ; dd (number of calls; 0 => W0104 unused)
FN.decl_off     = 36            ; dd (byte offset in src_buf of def or first call)
FN.has_ret_type = 40            ; dd (1 if explicit `: type` annotation)
FN.ret_nullable = 44            ; dd (1 if return type is nullable `T?`)
FN.param_types  = 48            ; 8 * db (VAL_* or 0xFF if untyped)
FN.param_null   = 56            ; 8 * db (0 or 1 if param is nullable)
FN.ns_ptr       = 64            ; dq (module namespace alias ptr, or 0 for global)
FN.ns_len       = 72            ; dq (module namespace alias len)
FN.ret_sub_type = 80            ; dd (struct_idx / elem_type if returning struct/T[])
FN.param_sub    = 84            ; 8 * db (struct_idx / elem_type per param)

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
MITEM.accel_fvirt = 44          ; dw (Win32 ACCEL fVirt flags, 0 = none)
MITEM.accel_key   = 46          ; dw (Win32 ACCEL virtual key code)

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
INIT_SHIELD     = 5             ; show native UAC shield icon on button (BCM_SETSHIELD)
INIT_PLACEHOLDER = 6            ; set Win32 cue banner (EM_SETCUEBANNER) on input/password
INIT_DISABLED   = 7             ; disable control initially (EnableWindow(hwnd, 0))
INIT_READONLY   = 8             ; set EM_SETREADONLY on input/password/textarea
INIT_FONT       = 9             ; create & apply custom font (ival = style_flags: b0=bold, b8..15=pt)
INIT_COLOR      = 10            ; store foreground COLORREF (ival = 0x00BBGGRR) in G_CTRL_COLORS
INIT_STYLE_OR   = 11            ; OR window style bits (ival = style bits: SS_CENTER/SS_RIGHT/WS_GROUP)
INIT_MARQUEE    = 12            ; enable PBS_MARQUEE + PBM_SETMARQUEE on <progress>
INIT_LVIEW_COL  = 13            ; insert column on <table> (rdata_off = title, ival = col_idx | (w<<32))
INIT_LVIEW_ROW  = 14            ; insert TSV row on <table> (rdata_off = "c0\tc1\tc2")
INIT_NOTE       = 15            ; set BCM_SETNOTE on <commandlink> (rdata_off = note)
INIT_NUM_BUDDY  = 16            ; attach updown buddy to <input type="number"> (ival = min | (max<<32))
INIT_RANGE      = 17            ; set min/max range on <slider>, <progress>, <spinner> (ival = min | (max<<32))
INIT_DATE_VAL   = 18            ; set initial ISO date/time string on <datepicker>/<calendar>
INIT_LV_CHECK   = 19            ; enable LVS_EX_CHECKBOXES on <table checkboxes>
INIT_STATUS_PARTS = 20          ; set multi-part pane widths on <statusbar parts="...">
INIT_PANEL_STYLE = 21           ; set bg COLORREF & border flag on <panel>

; UAC Execution Levels (RT_MANIFEST <trustInfo>)
UAC_AS_INVOKER  = 0             ; asInvoker (default, least privilege)
UAC_HIGHEST     = 1             ; highestAvailable
UAC_ADMIN       = 2             ; requireAdministrator

; Script slice (64 bytes — supports module namespaces + per-module diagnostic source)
SLICE_SIZE      = 64
SLICE.ptr       = 0             ; dq
SLICE.len       = 8             ; dq
SLICE.src_off   = 16            ; dd (byte offset within file_buf / src_buf)
SLICE.ns_ptr    = 24            ; dq (optional namespace alias ptr, 0 if global)
SLICE.ns_len    = 32            ; dq (optional namespace alias len)
SLICE.file_buf  = 40            ; dq (module buffer start, or 0 for main file)
SLICE.file_len  = 48            ; dq (module byte length)
SLICE.file_path = 56            ; dq (module path zstr ptr)

; Value types
VAL_INT         = 0
VAL_STR         = 1
VAL_BOOL        = 2
VAL_ARRAY       = 3
VAL_MAP         = 4
VAL_PTR         = 5
VAL_NULL        = 6
VAL_FLOAT       = 7             ; 64-bit IEEE-754 double (SSE2)
VAL_STRUCT      = 8             ; compile-time typed struct record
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
CTRL_IMG        = 24            ; <img>                   -> WamlGfxClass (GDI+ PNG/JPEG/BMP)
CTRL_CANVAS     = 25            ; <canvas>                -> WamlGfxClass (double-buffered 2D GDI/GDI+)
CTRL_RICHEDIT   = 26            ; <richedit> / <codeedit> -> RICHEDIT50W (msftedit.dll)
CTRL_TOOLBAR    = 27            ; <toolbar>               -> ToolbarWindow32
CTRL_CMDLINK    = 28            ; <commandlink>           -> BUTTON (BS_COMMANDLINK)
CTRL_SPLITBTN   = 29            ; <splitbutton>           -> BUTTON (BS_SPLITBUTTON)
CTRL_SCROLLVIEW = 30            ; <scrollview> / <div scrollable> -> WamlScrollClass
CTRL_SPLITTER   = 31            ; <splitter> / <split>    -> WamlSplitClass
CTRL_PANEL      = 32            ; <panel> / <card>        -> WamlPanelClass (styled container)
CTRL_DROPZONE   = 33            ; <dropzone>              -> WamlDropClass (native WM_DROPFILES target)
CTRL_TOGGLE     = 34            ; <toggle> / <switch>     -> WamlToggleClass (owner-drawn pill switch)
CTRL_KIND_COUNT = 35

; Per-control HTML attribute capability bitmask (Visser 2008 / WebDSL static schema checking)
ATTR_BIT_ID       = 0
ATTR_BIT_GEOM     = 1           ; x/left, y/top, w/width, h/height
ATTR_BIT_LAYOUT   = 2           ; anchor, flex
ATTR_BIT_TIP      = 3           ; tip/tooltip
ATTR_BIT_TEXT     = 4           ; text/title/label
ATTR_BIT_VALUE    = 5           ; value
ATTR_BIT_CHECKED  = 6           ; checked
ATTR_BIT_SHIELD   = 7           ; shield (UAC button icon)
ATTR_BIT_SRC      = 8           ; src (image path)
ATTR_BIT_TYPE     = 9           ; type (<input> only)
ATTR_BIT_ONCLICK  = 10          ; onclick
ATTR_BIT_ONCHANGE = 11          ; onchange / onselect
ATTR_BIT_ONINPUT  = 12          ; oninput (EN_CHANGE)
ATTR_BIT_ONDBL    = 13          ; ondblclick
ATTR_BIT_PLACEHOLDER = 14       ; placeholder (EM_SETCUEBANNER)
ATTR_BIT_DISABLED = 15          ; disabled (EnableWindow 0)
ATTR_BIT_READONLY = 16          ; readonly (EM_SETREADONLY)
ATTR_BIT_STYLE    = 17          ; bold, size, color, align
ATTR_BIT_INDET    = 18          ; indeterminate (<progress>)
ATTR_BIT_COLS     = 19          ; columns (<table>)
ATTR_BIT_NOTE     = 20          ; note (<commandlink>)
ATTR_BIT_MINMAX   = 21          ; min, max (<input type="number">, <slider>, <progress>, <spinner>)
ATTR_BIT_SPLIT    = 22          ; split (<splitter>)
ATTR_BIT_SCROLLABLE = 23        ; scrollable (<scrollview> / <div scrollable>)
ATTR_BIT_VISIBLE  = 24          ; visible (all controls, static or reactive {{flag}})
ATTR_BIT_EDITABLE = 25          ; editable (<select editable> -> CBS_DROPDOWN)
ATTR_BIT_MULTIPLE = 26          ; multiple (<listbox multiple> -> LBS_MULTIPLESEL)
ATTR_BIT_CHECKBOXES = 27        ; checkboxes (<table checkboxes> -> LVS_EX_CHECKBOXES)
ATTR_BIT_BG       = 28          ; bg, border (<panel bg="#..." border>)
ATTR_BIT_PARTS    = 29          ; parts (<statusbar parts="200,120,-1">)
ATTR_BIT_ONDROP   = 30          ; ondrop (<dropzone ondrop="...">)
ATTR_BIT_MODE     = 31          ; mode (<datepicker mode="time">)
ATTR_CAP_COUNT    = 32

ATTR_ID           = 0x00000001
ATTR_GEOM         = 0x00000002
ATTR_LAYOUT       = 0x00000004
ATTR_TIP          = 0x00000008
ATTR_TEXT         = 0x00000010
ATTR_VALUE        = 0x00000020
ATTR_CHECKED      = 0x00000040
ATTR_SHIELD       = 0x00000080
ATTR_SRC          = 0x00000100
ATTR_TYPE         = 0x00000200
ATTR_ONCLICK      = 0x00000400
ATTR_ONCHANGE     = 0x00000800
ATTR_ONINPUT      = 0x00001000
ATTR_ONDBL        = 0x00002000
ATTR_PLACEHOLDER  = 0x00004000
ATTR_DISABLED     = 0x00008000
ATTR_READONLY     = 0x00010000
ATTR_STYLE        = 0x00020000
ATTR_INDET        = 0x00040000
ATTR_COLS         = 0x00080000
ATTR_NOTE         = 0x00100000
ATTR_MINMAX       = 0x00200000
ATTR_SPLIT        = 0x00400000
ATTR_SCROLLABLE   = 0x00800000
ATTR_VISIBLE      = 0x01000000
ATTR_EDITABLE     = 0x02000000
ATTR_MULTIPLE     = 0x04000000
ATTR_CHECKBOXES   = 0x08000000
ATTR_BG           = 0x10000000
ATTR_PARTS        = 0x20000000
ATTR_ONDROP       = 0x40000000
ATTR_MODE         = 0x80000000

; JS Token types
TOK_EOF         = 0
TOK_SEMI        = 1
TOK_INT         = 2
TOK_STR         = 3
TOK_IDENT       = 4
TOK_FLOAT       = 5             ; 64-bit IEEE-754 float literal (bit pattern in TOK.ival)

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
KW_STRUCT       = 65
KW_NEW          = 66
KW_BREAK        = 67
KW_CONTINUE     = 68
KW_OF           = 69
KW_DEFER        = 70
KW_STATE        = 71

; Target PE Import indices (90 APIs across 8 DLLs — Full UTF-16LE Unicode *W GUI + Crash Filter!)
; kernel32.dll (0..28)
IMP_ExitProcess                 = 0
IMP_GetModuleHandleA            = 1
IMP_GetProcAddress              = 2
IMP_GetTickCount64              = 3
IMP_CreateFileW                 = 4
IMP_ReadFile                    = 5
IMP_WriteFile                   = 6
IMP_CloseHandle                 = 7
IMP_lstrlenA                    = 8
IMP_lstrcpynA                   = 9
IMP_lstrcatA                    = 10
IMP_lstrcmpA                    = 11
IMP_MulDiv                      = 12
IMP_GetStdHandle                = 13
IMP_Sleep                       = 14
IMP_GetProcessHeap              = 15
IMP_HeapAlloc                   = 16
IMP_HeapFree                    = 17
IMP_LoadLibraryA                = 18
IMP_FreeLibrary                 = 19
IMP_GetModuleFileNameA          = 20
IMP_CreateMutexA                = 21
IMP_GetLastError                = 22
IMP_GetCurrentProcess           = 23
IMP_MultiByteToWideChar         = 24
IMP_WideCharToMultiByte         = 25
IMP_SetConsoleOutputCP          = 26
IMP_AddVectoredExceptionHandler = 27
IMP_GetFileSizeEx               = 28
IMP_CreateThread                = 29
IMP_WaitForSingleObject         = 30
IMP_TlsAlloc                    = 31
IMP_TlsGetValue                 = 32
IMP_TlsSetValue                 = 33
IMP_GetCommandLineW             = 34
IMP_LocalFree                   = 35
IMP_GetEnvironmentVariableW     = 36
IMP_GetFileAttributesW          = 37
IMP_CreateDirectoryW            = 38
IMP_DeleteFileW                 = 39
IMP_RemoveDirectoryW            = 40
IMP_FindFirstFileW              = 41
IMP_FindNextFileW               = 42
IMP_FindClose                   = 43
IMP_CreatePipe                  = 44
IMP_SetHandleInformation        = 45
IMP_CreateProcessW              = 46
IMP_GetExitCodeProcess          = 47
IMP_GlobalAlloc                 = 48
IMP_GlobalLock                  = 49
IMP_GlobalUnlock                = 50
IMP_FindResourceA               = 51
IMP_LoadResource                = 52
IMP_LockResource                = 53
IMP_SizeofResource              = 54

; user32.dll (55..109)
IMP_RegisterClassExW        = 55
IMP_CreateWindowExW         = 56
IMP_ShowWindow              = 57
IMP_UpdateWindow            = 58
IMP_GetMessageW             = 59
IMP_TranslateMessage        = 60
IMP_DispatchMessageW        = 61
IMP_DefWindowProcW          = 62
IMP_PostQuitMessage         = 63
IMP_DestroyWindow           = 64
IMP_MessageBoxW             = 65
IMP_SetWindowTextW          = 66
IMP_GetWindowTextW          = 67
IMP_SendMessageW            = 68
IMP_EnableWindow            = 69
IMP_SetFocus                = 70
IMP_SetTimer                = 71
IMP_KillTimer               = 72
IMP_MessageBeep             = 73
IMP_LoadCursorA             = 74
IMP_LoadIconA               = 75
IMP_GetSystemMetrics        = 76
IMP_AdjustWindowRectEx      = 77
IMP_SetWindowPos            = 78
IMP_GetDC                   = 79
IMP_ReleaseDC               = 80
IMP_InvalidateRect          = 81
IMP_CreateMenu              = 82
IMP_CreatePopupMenu         = 83
IMP_AppendMenuW             = 84
IMP_SetMenu                 = 85
IMP_GetScrollPos            = 86
IMP_SetScrollPos            = 87
IMP_SetScrollRange          = 88
IMP_GetKeyState             = 89
IMP_CreateAcceleratorTableW = 90
IMP_TranslateAcceleratorW   = 91
IMP_PostMessageW            = 92
IMP_BeginDeferWindowPos     = 93
IMP_DeferWindowPos          = 94
IMP_EndDeferWindowPos       = 95
IMP_OpenClipboard           = 96
IMP_CloseClipboard          = 97
IMP_EmptyClipboard          = 98
IMP_GetClipboardData        = 99
IMP_SetClipboardData        = 100
IMP_GetCursorPos            = 101
IMP_TrackPopupMenuEx        = 102
IMP_SetForegroundWindow     = 103
IMP_BeginPaint              = 104
IMP_EndPaint                = 105
IMP_GetClientRect           = 106
IMP_FillRect                = 107
IMP_DrawTextW               = 108
IMP_IsDialogMessageW        = 109
IMP_GetWindowLongPtrW       = 110
IMP_SetWindowLongPtrW       = 111
IMP_ScrollWindowEx          = 112
IMP_SetCapture              = 113
IMP_ReleaseCapture          = 114
IMP_GetFocus                = 115

; gdi32.dll (116..134)
IMP_CreateFontA            = 116
IMP_DeleteObject           = 117
IMP_GetDeviceCaps          = 118
IMP_SetBkMode              = 119
IMP_GetStockObject         = 120
IMP_CreateSolidBrush       = 121
IMP_SetTextColor           = 122
IMP_SetBkColor             = 123
IMP_CreateCompatibleDC     = 124
IMP_CreateCompatibleBitmap = 125
IMP_SelectObject           = 126
IMP_DeleteDC               = 127
IMP_BitBlt                 = 128
IMP_CreatePen              = 129
IMP_MoveToEx               = 130
IMP_LineTo                 = 131
IMP_Rectangle              = 132
IMP_Ellipse                = 133
IMP_RoundRect              = 134

; comctl32.dll (135)
IMP_InitCommonControlsEx = 135

; shell32.dll (136..144)
IMP_ShellExecuteW        = 136
IMP_SHBrowseForFolderA   = 137
IMP_SHGetPathFromIDListA = 138
IMP_ShellAboutW          = 139
IMP_Shell_NotifyIconA    = 140
IMP_DragAcceptFiles      = 141
IMP_DragQueryFileW       = 142
IMP_DragFinish           = 143
IMP_CommandLineToArgvW   = 144

; comdlg32.dll (145..149)
IMP_GetOpenFileNameA     = 145
IMP_GetSaveFileNameA     = 146
IMP_ChooseColorA         = 147
IMP_ChooseFontA          = 148
IMP_PrintDlgA            = 149

; ole32.dll (150..151)
IMP_CoTaskMemFree        = 150
IMP_CreateStreamOnHGlobal = 151

; advapi32.dll (152..161) - UAC Token Inspection & Windows Service Control Manager (SCM)
IMP_OpenProcessToken            = 152
IMP_GetTokenInformation         = 153
IMP_StartServiceCtrlDispatcherA = 154
IMP_RegisterServiceCtrlHandlerA = 155
IMP_SetServiceStatus            = 156
IMP_OpenSCManagerA              = 157
IMP_CreateServiceA              = 158
IMP_OpenServiceA                = 159
IMP_DeleteService               = 160
IMP_CloseServiceHandle          = 161

IMP_COUNT                = 162
PE_DLL_COUNT             = 8
PE_IAT_QWORDS            = IMP_COUNT + PE_DLL_COUNT  ; 168 qwords = 1344 bytes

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
RT_UAC_IS_ELEVATED       = 67
RT_UAC_ELEVATE           = 68
RT_UAC_RUNAS             = 69
RT_DAEMON_SINGLE         = 70
RT_DAEMON_TRAY_ADD       = 71
RT_DAEMON_NOTIFY         = 72
RT_DAEMON_TRAY_DEL       = 73
RT_DAEMON_LOG            = 74
RT_DAEMON_INSTALL        = 75
RT_DAEMON_UNINSTALL      = 76
RT_DAEMON_RUN            = 77
RT_SVC_ENTRY             = 78
RT_SVC_MAIN              = 79
RT_SVC_CTRL_HANDLER      = 80
RT_DAEMON_TICK           = 81
RT_UTF8_TO_WIDE          = 82
RT_WIDE_TO_UTF8          = 83
RT_CRASH_HANDLER         = 84
RT_STR_DUP               = 85
RT_DB_INIT               = 86
RT_DB_OPEN               = 87
RT_DB_CLOSE              = 88
RT_DB_EXEC               = 89
RT_DB_TABLE              = 90
RT_DB_QUERY              = 91
RT_DB_QUERY_INT          = 92
RT_DB_QUERY_TEXT         = 93
RT_DB_INSERT             = 94
RT_DB_FIND_ALL           = 95
RT_DB_FIND_BY_ID         = 96
RT_DB_DELETE_BY_ID       = 97
RT_DB_COUNT              = 98
RT_DB_PREPARE            = 99
RT_DB_BIND_INT           = 100
RT_DB_BIND_TEXT          = 101
RT_DB_BIND_NULL          = 102
RT_DB_STEP               = 103
RT_DB_COL_INT            = 104
RT_DB_COL_TEXT           = 105
RT_DB_COL_COUNT          = 106
RT_DB_FINALIZE           = 107
RT_DB_LAST_ID            = 108
RT_DB_CHANGES            = 109
RT_DB_ERROR              = 110
RT_DB_SET_VER            = 111
RT_DB_GET_TEXT           = 112
RT_DB_GET_INT            = 113
RT_STR_FREE              = 114
RT_WIDE_FREE_IF_HEAP     = 115
RT_HASH_STR              = 116
RT_MAP_GROW              = 117
RT_STR_TRIM              = 118
RT_STR_LOWER             = 119
RT_STR_UPPER             = 120
RT_STR_INDEXOF           = 121
RT_STR_CONTAINS          = 122
RT_STR_STARTS            = 123
RT_STR_ENDS              = 124
RT_STR_SLICE             = 125
RT_STR_REPLACE           = 126
RT_STR_SPLIT             = 127
RT_JSON_PARSE_OBJ        = 128
RT_JSON_PARSE_ARR        = 129
RT_JSON_PARSE_VAL        = 130
RT_JSON_STRINGIFY        = 131
RT_JSON_STR_VAL          = 132
RT_JSON_SB_APPEND        = 133
RT_JSON_SB_ESC           = 134
RT_JSON_GET_STR          = 135
RT_JSON_GET_INT          = 136
RT_JSON_GET_BOOL         = 137
RT_JSON_GET_OBJ          = 138
RT_JSON_GET_ARR          = 139
RT_HTTP_INIT             = 140
RT_HTTP_REQUEST          = 141
RT_HTTP_SET_HDR          = 142
RT_HTTP_CLR_HDR          = 143
RT_CREATE_ACCEL          = 144
RT_TASK_TRAMPOLINE       = 145
RT_TASK_RUN              = 146
RT_TASK_SPAWN            = 147
RT_TASK_JOIN             = 148
RT_TASK_JOIN_STR         = 149
RT_TASK_DISPATCH         = 150
RT_ON_RESIZE_LAYOUT      = 151
RT_ARENA_ALLOC           = 152
RT_ARENA_RESET           = 153
RT_ARENA_USED            = 154
RT_ARENA_SLABS           = 155
RT_ARR_FREE              = 156
RT_MAP_FREE              = 157
RT_ARENA_GET_CTX         = 158
RT_ARENA_RESETS_GET      = 159
RT_ARENA_THREAD_CLEANUP  = 160
RT_ENV_ARGS              = 161
RT_ENV_GET               = 162
RT_FS_EXISTS             = 163
RT_FS_IS_DIR             = 164
RT_FS_MKDIR              = 165
RT_FS_REMOVE             = 166
RT_FS_LIST_DIR           = 167
RT_CLIP_SET              = 168
RT_CLIP_GET              = 169
RT_PROC_RUN              = 170
RT_DARK_INIT             = 171
RT_DARK_APPLY_CTRL       = 172
RT_GFX_INIT              = 173
RT_GFX_WNDPROC           = 174
RT_IMG_SET_SRC           = 175
RT_CANVAS_INIT           = 176
RT_CANVAS_CLEAR          = 177
RT_CANVAS_RECT           = 178
RT_CANVAS_LINE           = 179
RT_CANVAS_CIRCLE         = 180
RT_CANVAS_TEXT           = 181
RT_CANVAS_IMAGE          = 182
RT_FTOA                  = 183
RT_ATOF                  = 184
RT_MATH_SIN              = 185
RT_MATH_COS              = 186
RT_MATH_FLOOR            = 187
RT_MATH_CEIL             = 188
RT_MATH_ROUND            = 189
RT_JSON_GET_FLOAT        = 190
RT_GDIP_LOAD_IMG         = 191
RT_DLG_WNDPROC           = 192
RT_DLG_OPEN              = 193
RT_DLG_CLOSE             = 194
RT_DLG_CREATE_CTRLS      = 195
RT_SYNC_BINDINGS         = 196
RT_CTRL_SET_FONT         = 197
RT_CTRL_SET_STYLE_OR     = 198
RT_PROG_MARQUEE          = 199
RT_LVIEW_ADD_COL         = 200
RT_LVIEW_ADD_ROW         = 201
RT_LVIEW_ADD_ROW_TSV     = 202
RT_LVIEW_SET_CELL        = 203
RT_LVIEW_GET_CELL        = 204
RT_TAB_SYNC_PANELS       = 205
RT_TREE_ADD_CHILD        = 206
RT_TREE_EXPAND           = 207
RT_RICHEDIT_INIT         = 208
RT_RICHEDIT_APPEND       = 209
RT_TOOLBAR_ADD_BTN       = 210
RT_SPLITBTN_DROPDOWN     = 211
RT_SCROLL_WNDPROC        = 212
RT_SPLIT_WNDPROC         = 213
RT_TASK_DIALOG           = 214
RT_NUM_BUDDY_INIT        = 215
RT_UI_EXT_INIT           = 216
RT_CRYPTO_HASH           = 217
RT_CRYPTO_RANDHEX        = 218
RT_CRYPTO_PROTECT        = 219
RT_CRYPTO_UNPROTECT      = 220
RT_REG_GET_STR           = 221
RT_REG_SET_STR           = 222
RT_REG_GET_INT           = 223
RT_REG_SET_INT           = 224
RT_REG_DEL               = 225
RT_SYS_INFO              = 226
RT_SYS_NAME              = 227
RT_SYS_KNOWN_FOLDER      = 228
RT_TIME_UNIX             = 229
RT_TIME_ISO              = 230
RT_TIME_PART             = 231
RT_PATH_JOIN             = 232
RT_PATH_PART             = 233
RT_DATE_GET              = 234
RT_DATE_SET              = 235
RT_TREE_GET_SEL          = 236
RT_LIST_GET_TEXT         = 237
RT_SPLIT_APPLY           = 238
RT_PANEL_WNDPROC         = 239
RT_DROPZONE_WNDPROC      = 240
RT_TOGGLE_WNDPROC        = 241
RT_STATUS_SET_PARTS      = 242
RT_STATUS_SET_PART       = 243
RT_LVIEW_GET_CHECK       = 244
RT_LVIEW_SET_CHECK       = 245
RT_LIST_GET_SEL_ARR      = 246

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
G_DAEMON_STOP            = 168          ; 1 when daemon/service stop requested
G_DAEMON_IS_SVC          = 176          ; 1 when running under Windows SCM
G_SVC_STATUS_HANDLE      = 184          ; SERVICE_STATUS_HANDLE from SCM
G_DAEMON_HWND            = 192          ; Message-only window HWND for tray/daemon
G_TRAY_ACTIVE            = 200          ; 1 when system tray icon is registered
G_WIDE_IDX               = 208          ; UTF-16LE scratch ring index (0..3)
G_CUST_COLORS            = 216          ; 16 * 4 = 64 bytes (216..279)
G_CTRL_TABLE             = 280          ; 256 * 32 = 8192 bytes (280..8472)
G_SCRATCH_BASE           = 8472         ; 8 * 4096 = 32768 bytes (8472..41240)
G_WIDE_BASE              = 41240        ; 4 * 8192 = 32768 bytes (41240..74008)
G_DB_HANDLE              = 74008        ; sqlite3* active db handle (0 = closed)
G_DB_DLL                 = 74016        ; HMODULE of winsqlite3.dll
G_DB_FN_OPEN             = 74024        ; sqlite3_open_v2
G_DB_FN_CLOSE            = 74032        ; sqlite3_close
G_DB_FN_EXEC             = 74040        ; sqlite3_exec
G_DB_FN_PREPARE          = 74048        ; sqlite3_prepare_v2
G_DB_FN_BIND_INT         = 74056        ; sqlite3_bind_int64
G_DB_FN_BIND_TEXT        = 74064        ; sqlite3_bind_text
G_DB_FN_BIND_NULL        = 74072        ; sqlite3_bind_null
G_DB_FN_STEP             = 74080        ; sqlite3_step
G_DB_FN_COL_COUNT        = 74088        ; sqlite3_column_count
G_DB_FN_COL_NAME         = 74096        ; sqlite3_column_name
G_DB_FN_COL_INT          = 74104        ; sqlite3_column_int64
G_DB_FN_COL_TEXT         = 74112        ; sqlite3_column_text
G_DB_FN_FINALIZE         = 74120        ; sqlite3_finalize
G_DB_FN_LAST_ID          = 74128        ; sqlite3_last_insert_rowid
G_DB_FN_CHANGES          = 74136        ; sqlite3_changes
G_DB_FN_ERRMSG           = 74144        ; sqlite3_errmsg
G_DB_STMT_TMP            = 74152        ; temp dq for out ptr (open/prepare)
G_EV_KEY                 = 74168        ; WM_KEYDOWN virtual-key code (event.key)
G_EV_CTRL                = 74176        ; WM_KEYDOWN Ctrl state 0/1 (event.ctrl)
G_EV_SHIFT               = 74184        ; WM_KEYDOWN Shift state 0/1 (event.shift)
G_EV_ALT                 = 74192        ; WM_KEYDOWN Alt state 0/1 (event.alt)
G_EV_W                   = 74200        ; WM_SIZE client width (event.width)
G_EV_H                   = 74208        ; WM_SIZE client height (event.height)
G_EV_FILE                = 74216        ; WM_DROPFILES UTF-8 file path (event.file)
G_EV_PREVENT             = 74224        ; WM_CLOSE veto flag 0/1 (event.preventDefault())
G_HACCEL                 = 74232        ; Win32 HACCEL keyboard accelerator table handle
G_JSON_OK                = 74240        ; 1 if last json.parse succeeded, 0 on error
G_JSON_CUR               = 74248        ; JSON recursive-descent cursor ptr
G_JSON_DEPTH             = 74256        ; JSON nesting depth guard (max 64)
G_HTTP_DLL               = 74264        ; HMODULE of winhttp.dll
G_HTTP_FN_OPEN           = 74272        ; WinHttpOpen
G_HTTP_FN_CRACK          = 74280        ; WinHttpCrackUrl
G_HTTP_FN_CONNECT        = 74288        ; WinHttpConnect
G_HTTP_FN_OPENREQ        = 74296        ; WinHttpOpenRequest
G_HTTP_FN_ADDHDR         = 74304        ; WinHttpAddRequestHeaders
G_HTTP_FN_SEND           = 74312        ; WinHttpSendRequest
G_HTTP_FN_RECV           = 74320        ; WinHttpReceiveResponse
G_HTTP_FN_QHDR           = 74328        ; WinHttpQueryHeaders
G_HTTP_FN_QDATA          = 74336        ; WinHttpQueryDataAvailable
G_HTTP_FN_READ           = 74344        ; WinHttpReadData
G_HTTP_FN_CLOSE          = 74352        ; WinHttpCloseHandle
G_HTTP_STATUS            = 74360        ; last HTTP response status code (e.g. 200)
G_HTTP_ERR               = 74368        ; last WinHTTP/Win32 error code
G_HTTP_HDRS              = 74376        ; heap ptr to custom "Name: Value\r\n" headers
G_TASK_ACTIVE            = 74384        ; atomic count of active background worker threads
G_ARENA_HEAD             = 74392        ; Hanson lifetime arena head slab ptr
G_ARENA_CUR              = 74400        ; Hanson lifetime arena current slab ptr
G_ARENA_RESETS           = 74408        ; Hanson lifetime arena reset count
G_STR_LIVE               = 74416        ; live heap string variable count (Perceus drop verification)
G_ARENA_TLS_IDX          = 74424        ; TLS index + 1 (0 = uninitialized) for Hoard/TLS per-thread arenas
G_PROC_EXIT              = 74432        ; last process.run() exit code
G_DARK_BRUSH             = 74440        ; dark window background HBRUSH (#202020)
G_DARK_EDIT_BRUSH        = 74448        ; dark edit/list HBRUSH (#2D2D2D)
G_CTX_MENU               = 74456        ; popup HMENU from <contextmenu>
G_GDIP_DLL               = 74464        ; HMODULE of gdiplus.dll
G_GDIP_TOKEN             = 74472        ; GdiplusStartup token
G_GDIP_FN_LOAD           = 74480        ; GdipLoadImageFromFile
G_GDIP_FN_FROMHDC        = 74488        ; GdipCreateFromHDC
G_GDIP_FN_DRAW           = 74496        ; GdipDrawImageRectI
G_GDIP_FN_DELG           = 74504        ; GdipDeleteGraphics
G_GDIP_FN_DISPOSE        = 74512        ; GdipDisposeImage
G_GDIP_FN_LOADSTREAM     = 74520        ; GdipLoadImageFromStream
G_GFX_INIT_DONE          = 74528        ; 1 once WamlGfxClass registered
G_GFX_AUX_TABLE          = 74536        ; 256 * 16 = 4096 bytes (74536..78632): [0]=img_or_memdc, [8]=bmp_or_flags
G_CUR_PARENT             = 78632        ; current parent HWND for RT_CREATE_CTRL (G_HWND or G_DLG_HWND)
G_DLG_HWND               = 78640        ; active modal <dialog> HWND (0 if none)
G_DLG_OPEN               = 78648        ; 1 while modal <dialog> loop is active
G_DLG_CLS_DONE           = 78656        ; 1 once WamlDlgClass is registered
G_CTRL_COLORS            = 78664        ; 256 * 4 = 1024 bytes (78664..79688): COLORREF or 0xFFFFFFFF
G_CTRL_TAB_INFO          = 79688        ; 256 * 8 = 2048 bytes (79688..81736): [0]=tab_owner, [4]=tab_page
G_SPLIT_INFO             = 81736        ; 256 * 16 = 4096 bytes (81736..85832): [0]=split/scroll_pos, [4]=pane0/max_scroll, [8]=pane1, [12]=flags
G_SPLITBTN_MENUS         = 85832        ; 256 * 8 = 2048 bytes (85832..87880): popup HMENU per <splitbutton>
G_RICHEDIT_DLL           = 87880        ; HMODULE of msftedit.dll (lazy)
G_TD_FN                  = 87888        ; TaskDialog proc ptr from comctl32.dll (lazy)
G_SPLIT_DRAG_IDX         = 87896        ; active dragged splitter ctrl idx (-1 = none)
G_UI_EXT_CLS_DONE        = 87904        ; 1 once WamlScrollClass / WamlSplitClass / WamlPanelClass / WamlDropClass / WamlToggleClass registered
G_CTRL_FONTS             = 87912        ; 256 * 16 = 4096 bytes (87912..92008): [0]=HFONT, [8]=dd style_flags
G_PANEL_BG               = 92008        ; 256 * 8 = 2048 bytes (92008..94056): [0]=dd bg_colorref (-1=none), [4]=dd border_flag
G_VARS_BASE              = 94056        ; dynamic user globals start here

; Target ControlMeta entry (32 bytes each in G_CTRL_TABLE)
CMETA_SIZE               = 32
CMETA.hwnd               = 0            ; dq
CMETA.x                  = 8            ; dd
CMETA.y                  = 12           ; dd
CMETA.w                  = 16           ; dd
CMETA.h                  = 20           ; dd
CMETA.kind               = 24           ; dd
CMETA.anchor             = 28           ; dd (ANCHOR_L/T/R/B bitmask)

; Scratch / string variable buffer size in target app
STR_BUF_SIZE             = 4096

; Target PE constants
PE_IMAGE_BASE            = 0x0000000140000000
PE_FILE_ALIGN            = 0x200
PE_SECT_ALIGN            = 0x1000
PE_HEADER_SIZE           = 0x400
PE_SUBSYS_GUI            = 2
PE_SUBSYS_CLI            = 3
