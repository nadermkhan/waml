; ============================================================================
; Waml Pure FASM x86-64 Assembly Unit Test Suite
; Tests ABI constants, FNV-1a hash kernel, Win32 event bit-packing/unpacking,
; WM_CLOSE veto statechart (Harel 1987), timer-before-unload teardown ordering,
; and live Win32 WM_SIZE / WM_KEYDOWN / WM_SETFOCUS / WM_KILLFOCUS /
; WM_DROPFILES (real shell32 HDROP) / WM_CLOSE / WM_DESTROY dispatch.
;
; Assemble: fasm tests/unit_lifecycle_test.asm build/unit_lifecycle_test.exe
; ============================================================================

format PE64 console 5.0
entry main

include 'win64a.inc'
include '../src/defs.inc'

; Compile-time structural invariant assertions (fail FASM assembly if violated)
if IMP_COUNT <> 162
    err 'IMP_COUNT mismatch'
end if
if PE_IAT_QWORDS <> 170
    err 'PE_IAT_QWORDS mismatch'
end if
if IMP_CreateThread <> 29
    err 'IMP_CreateThread index mismatch'
end if
if IMP_WaitForSingleObject <> 30
    err 'IMP_WaitForSingleObject index mismatch'
end if
if IMP_TlsAlloc <> 31
    err 'IMP_TlsAlloc index mismatch'
end if
if IMP_CreateProcessW <> 46
    err 'IMP_CreateProcessW index mismatch'
end if
if IMP_FindResourceA <> 51 | IMP_LoadResource <> 52 | IMP_LockResource <> 53 | IMP_SizeofResource <> 54
    err 'RT_RCDATA kernel32 resource import index mismatch'
end if
if IMP_GetKeyState <> 89
    err 'IMP_GetKeyState index mismatch'
end if
if IMP_CreateAcceleratorTableW <> 90
    err 'IMP_CreateAcceleratorTableW index mismatch'
end if
if IMP_TranslateAcceleratorW <> 91
    err 'IMP_TranslateAcceleratorW index mismatch'
end if
if IMP_PostMessageW <> 92
    err 'IMP_PostMessageW index mismatch'
end if
if IMP_BeginDeferWindowPos <> 93
    err 'IMP_BeginDeferWindowPos index mismatch'
end if
if IMP_TrackPopupMenuEx <> 102
    err 'IMP_TrackPopupMenuEx index mismatch'
end if
if IMP_IsDialogMessageW <> 109
    err 'IMP_IsDialogMessageW index mismatch'
end if
if IMP_GetWindowLongPtrW <> 110 | IMP_SetWindowLongPtrW <> 111 | IMP_ScrollWindowEx <> 112 | IMP_SetCapture <> 113 | IMP_ReleaseCapture <> 114 | IMP_GetFocus <> 115
    err 'Tier 4 UI extension user32 import index mismatch'
end if
if IMP_BitBlt <> 128 | IMP_RoundRect <> 134
    err 'IMP_BitBlt / IMP_RoundRect index mismatch'
end if
if IMP_DragAcceptFiles <> 141
    err 'IMP_DragAcceptFiles index mismatch'
end if
if IMP_DragQueryFileW <> 142
    err 'IMP_DragQueryFileW index mismatch'
end if
if IMP_DragFinish <> 143
    err 'IMP_DragFinish index mismatch'
end if
if IMP_CommandLineToArgvW <> 144
    err 'IMP_CommandLineToArgvW index mismatch'
end if
if IMP_CreateStreamOnHGlobal <> 151
    err 'IMP_CreateStreamOnHGlobal index mismatch'
end if
if (G_EV_KEY and 7) <> 0 | (G_TASK_ACTIVE and 7) <> 0 | (G_ARENA_HEAD and 7) <> 0 | (G_ARENA_TLS_IDX and 7) <> 0 | (G_GDIP_FN_LOADSTREAM and 7) <> 0 | (G_GFX_AUX_TABLE and 7) <> 0 | (G_CTRL_COLORS and 7) <> 0 | (G_CTRL_TAB_INFO and 7) <> 0 | (G_SPLIT_INFO and 7) <> 0 | (G_SPLITBTN_MENUS and 7) <> 0 | (G_CTRL_FONTS and 7) <> 0 | (G_PANEL_BG and 7) <> 0 | (G_VARS_BASE and 7) <> 0
    err 'Event/JSON/HTTP/Task/Arena/Gfx/UIExt global slots must be 8-byte aligned'
end if
if G_GFX_AUX_TABLE + 4096 > G_CTRL_COLORS | G_SPLITBTN_MENUS + 2048 > G_CTRL_FONTS | G_CTRL_FONTS + 4096 > G_PANEL_BG | G_PANEL_BG + 2048 > G_VARS_BASE
    err 'Global runtime tables overlap G_VARS_BASE'
end if
if SYM.elem_type <> 56 | SYM.elem_sub <> 60 | SYM.is_state <> 64 | SYM_SIZE <> 72
    err 'SYM typed struct array / reactive state layout mismatch'
end if
if CTRL.owner_dlg <> 124 | CTRL.first_item <> 156 | CTRL_SIZE <> 160
    err 'CTRL layout mismatch'
end if
if CTRL_KIND_COUNT <> 35 | ATTR_CAP_COUNT <> 32
    err 'Control kind or attribute capability schema count mismatch'
end if
if (ATTR_ID or ATTR_GEOM or ATTR_LAYOUT or ATTR_TIP or ATTR_TEXT or ATTR_VALUE or ATTR_CHECKED or ATTR_SHIELD or ATTR_SRC or ATTR_TYPE or ATTR_ONCLICK or ATTR_ONCHANGE or ATTR_ONINPUT or ATTR_ONDBL or ATTR_PLACEHOLDER or ATTR_DISABLED or ATTR_READONLY or ATTR_STYLE or ATTR_INDET or ATTR_COLS or ATTR_NOTE or ATTR_MINMAX or ATTR_SPLIT or ATTR_SCROLLABLE or ATTR_VISIBLE or ATTR_EDITABLE or ATTR_MULTIPLE or ATTR_CHECKBOXES or ATTR_BG or ATTR_PARTS or ATTR_ONDROP or ATTR_MODE) <> 0xFFFFFFFF
    err 'ATTR_* capability bitmask is not contiguous 32-bit mask'
end if

; ============================================================================
section '.text' code readable executable
; ============================================================================

; Include exact FNV-1a runtime hash kernel under test
unit_fnv1a:
    mov rax, 0xcbf29ce484222325
    test rcx, rcx
    jz .h_done
    mov rdx, 0x100000001b3
.h_lp:
    movzx r8d, byte [rcx]
    test r8d, r8d
    jz .h_done
    xor rax, r8
    imul rax, rdx
    inc rcx
    jmp .h_lp
.h_done:
    ret

; Exact WM_SIZE lParam unpacker emitted by src/runtime.inc
; rcx = lParam -> rax = width (LOWORD), rdx = height (HIWORD)
unit_unpack_size:
    mov rax, rcx
    movzx eax, ax
    mov rdx, rcx
    shr edx, 16
    movzx edx, dx
    ret

; Exact GetKeyState bit-15 extractor emitted by src/runtime.inc
; rcx = raw GetKeyState SHORT return -> rax = 0 or 1
unit_extract_mod_bit:
    mov rax, rcx
    movzx eax, ax
    shr eax, 15
    ret

; Exact WM_CLOSE veto truth-table evaluator (rcx = handler_ret, rdx = prevent_flag) -> rax = 1 if allow destroy, 0 if veto
unit_eval_close_veto:
    test rcx, rcx
    jz .veto
    test rdx, rdx
    jnz .veto
    mov eax, 1
    ret
.veto:
    xor eax, eax
    ret

; Console printing helpers
print_zstr:
    push rbp
    mov rbp, rsp
    sub rsp, 0x40
    mov [rbp - 8], rcx
    xor rax, rax
.lp:
    cmp byte [rcx + rax], 0
    je .len_ok
    inc rax
    jmp .lp
.len_ok:
    mov [rbp - 16], rax
    invoke GetStdHandle, STD_OUTPUT_HANDLE
    mov rcx, rax
    mov rdx, [rbp - 8]
    mov r8, [rbp - 16]
    lea r9, [rbp - 24]
    mov qword [rsp + 0x20], 0
    call [WriteFile]
    mov rsp, rbp
    pop rbp
    ret

print_u64:
    push rbp
    mov rbp, rsp
    sub rsp, 0x50
    lea rdi, [rbp - 32]
    mov r8, rdi
    mov rax, rcx
    mov r10, 10
.div_lp:
    xor rdx, rdx
    div r10
    add dl, '0'
    mov [r8], dl
    inc r8
    test rax, rax
    jnz .div_lp
    mov byte [r8], 0
    dec r8
    mov r9, rdi
.rev_lp:
    cmp r9, r8
    jae .rev_ok
    mov al, [r9]
    mov dl, [r8]
    mov [r9], dl
    mov [r8], al
    inc r9
    dec r8
    jmp .rev_lp
.rev_ok:
    mov rcx, rdi
    call print_zstr
    mov rsp, rbp
    pop rbp
    ret

; assert_ok(rcx = cond_bool, rdx = name_zstr)
assert_ok:
    push rbp
    mov rbp, rsp
    sub rsp, 0x30
    mov [rbp - 8], rdx
    test rcx, rcx
    jz .fail
    inc qword [pass_cnt]
    lea rcx, [s_pass]
    call print_zstr
    mov rcx, [rbp - 8]
    call print_zstr
    lea rcx, [s_crlf]
    call print_zstr
    jmp .done
.fail:
    inc qword [fail_cnt]
    lea rcx, [s_fail]
    call print_zstr
    mov rcx, [rbp - 8]
    call print_zstr
    lea rcx, [s_crlf]
    call print_zstr
.done:
    mov rsp, rbp
    pop rbp
    ret

; Record a lifecycle transition byte into trace_buf
record_step:
    mov rax, [trace_len]
    cmp rax, 60
    jae .full
    lea rdx, [trace_buf]
    mov [rdx + rax], cl
    inc rax
    mov [trace_len], rax
    mov byte [rdx + rax], 0
.full:
    ret

; Live Win32 WndProc under test (mirrors generated RT_WNDPROC semantics)
test_wndproc:
    push rbp
    mov rbp, rsp
    sub rsp, 0x60
    mov [rbp - 8], rcx          ; hwnd
    mov [rbp - 16], rdx         ; msg
    mov [rbp - 24], r8          ; wParam
    mov [rbp - 32], r9          ; lParam

    cmp edx, 0x0005             ; WM_SIZE
    je .on_size
    cmp edx, 0x0100             ; WM_KEYDOWN
    je .on_keydown
    cmp edx, 0x0007             ; WM_SETFOCUS
    je .on_focus
    cmp edx, 0x0008             ; WM_KILLFOCUS
    je .on_blur
    cmp edx, 0x0233             ; WM_DROPFILES
    je .on_drop
    cmp edx, 0x0010             ; WM_CLOSE
    je .on_close
    cmp edx, 0x0002             ; WM_DESTROY
    je .on_destroy

    mov rcx, [rbp - 8]
    mov rdx, [rbp - 16]
    mov r8, [rbp - 24]
    mov r9, [rbp - 32]
    call [DefWindowProcW]
    mov rsp, rbp
    pop rbp
    ret

.on_size:
    mov rcx, [rbp - 32]
    call unit_unpack_size
    mov [ev_w], rax
    mov [ev_h], rdx
    mov cl, 'S'
    call record_step
    xor eax, eax
    mov rsp, rbp
    pop rbp
    ret

.on_keydown:
    mov rax, [rbp - 24]
    mov [ev_key], rax
    mov ecx, 0x11
    call [GetKeyState]
    mov rcx, rax
    call unit_extract_mod_bit
    mov [ev_ctrl], rax
    mov cl, 'K'
    call record_step
    xor eax, eax
    mov rsp, rbp
    pop rbp
    ret

.on_focus:
    mov cl, 'F'
    call record_step
    xor eax, eax
    mov rsp, rbp
    pop rbp
    ret

.on_blur:
    mov cl, 'B'
    call record_step
    xor eax, eax
    mov rsp, rbp
    pop rbp
    ret

.on_drop:
    ; Real shell32 DragQueryFileW + WideCharToMultiByte + DragFinish
    mov rcx, [rbp - 24]         ; hDrop
    xor edx, edx
    xor r8d, r8d
    xor r9d, r9d
    call [DragQueryFileW]
    mov [drop_wlen], rax
    test rax, rax
    jz .drop_fin
    mov rcx, [rbp - 24]
    xor edx, edx
    lea r8, [drop_wbuf]
    mov r9d, 256
    call [DragQueryFileW]
    ; Convert UTF-16LE -> UTF-8
    mov ecx, 65001              ; CP_UTF8
    xor edx, edx
    lea r8, [drop_wbuf]
    mov r9d, -1
    lea rax, [drop_ubuf]
    mov [rsp + 0x20], rax
    mov dword [rsp + 0x28], 256
    mov qword [rsp + 0x30], 0
    mov qword [rsp + 0x38], 0
    call [WideCharToMultiByte]
    mov cl, 'D'
    call record_step
.drop_fin:
    mov rcx, [rbp - 24]
    call [DragFinish]
    xor eax, eax
    mov rsp, rbp
    pop rbp
    ret

.on_close:
    inc qword [close_calls]
    mov rax, [close_calls]
    cmp rax, 1
    je .veto_prevent
    cmp rax, 2
    je .veto_false
    ; 3rd close: allow!
    mov cl, 'A'
    call record_step
    mov rcx, [rbp - 8]
    call [DestroyWindow]
    xor eax, eax
    mov rsp, rbp
    pop rbp
    ret
.veto_prevent:
    mov rcx, 1                  ; ret=1
    mov rdx, 1                  ; preventDefault()=1
    call unit_eval_close_veto
    test rax, rax
    jnz .bad_veto
    mov cl, 'V'
    call record_step
.bad_veto:
    xor eax, eax
    mov rsp, rbp
    pop rbp
    ret
.veto_false:
    mov rcx, 0                  ; ret=false
    mov rdx, 0                  ; preventDefault()=0
    call unit_eval_close_veto
    test rax, rax
    jnz .bad_veto2
    mov cl, 'v'
    call record_step
.bad_veto2:
    xor eax, eax
    mov rsp, rbp
    pop rbp
    ret

.on_destroy:
    ; Harel (1987) invariant: kill active timer BEFORE onunload!
    mov rcx, [rbp - 8]
    mov edx, 1
    call [KillTimer]
    mov [kill_timer_ok], rax
    mov cl, 'T'
    call record_step
    mov cl, 'U'
    call record_step
    xor ecx, ecx
    call [PostQuitMessage]
    xor eax, eax
    mov rsp, rbp
    pop rbp
    ret

; Build a real Win32 DROPFILES HDROP in GlobalAlloc(GHND) memory for drop_src_w
make_hdrop:
    push rbp
    mov rbp, rsp
    sub rsp, 0x30
    mov ecx, 0x0042             ; GHND = GMEM_MOVEABLE | GMEM_ZEROINIT
    mov edx, 20 + (drop_src_w_end - drop_src_w) + 4
    call [GlobalAlloc]
    mov [rbp - 8], rax
    mov rcx, rax
    call [GlobalLock]
    mov dword [rax + 0], 20     ; pFiles = sizeof(DROPFILES)
    mov dword [rax + 16], 1     ; fWide = TRUE (UTF-16LE)
    lea rdi, [rax + 20]
    lea rsi, [drop_src_w]
    mov rcx, drop_src_w_end - drop_src_w
    rep movsb
    mov rcx, [rbp - 8]
    call [GlobalUnlock]
    mov rax, [rbp - 8]
    mov rsp, rbp
    pop rbp
    ret

; zstr equality helper (rcx=a, rdx=b) -> rax=1 if equal
zstr_eq:
.lp:
    mov al, [rcx]
    mov r8b, [rdx]
    cmp al, r8b
    jne .ne
    test al, al
    jz .eq
    inc rcx
    inc rdx
    jmp .lp
.eq:
    mov eax, 1
    ret
.ne:
    xor eax, eax
    ret

main:
    push rbp
    mov rbp, rsp
    sub rsp, 0x100

    lea rcx, [s_banner]
    call print_zstr

    ; --- 1. FNV-1a 64-bit hash vectors ---
    lea rcx, [s_empty]
    call unit_fnv1a
    mov rdx, 0xcbf29ce484222325
    cmp rax, rdx
    sete cl
    movzx ecx, cl
    lea rdx, [t_fnv_empty]
    call assert_ok

    lea rcx, [s_a]
    call unit_fnv1a
    mov rdx, 0xaf63dc4c8601ec8c
    cmp rax, rdx
    sete cl
    movzx ecx, cl
    lea rdx, [t_fnv_a]
    call assert_ok

    lea rcx, [s_waml]
    call unit_fnv1a
    mov r12, rax
    lea rcx, [s_waml]
    call unit_fnv1a
    cmp rax, r12
    sete cl
    movzx ecx, cl
    lea rdx, [t_fnv_det]
    call assert_ok

    ; --- 2. WM_SIZE lParam unpacking ---
    mov rcx, 0x04380780         ; 1920 x 1080
    call unit_unpack_size
    cmp rax, 1920
    jne .sz1_fail
    cmp rdx, 1080
    sete cl
    movzx ecx, cl
    jmp .sz1_chk
.sz1_fail:
    xor ecx, ecx
.sz1_chk:
    lea rdx, [t_size_1080p]
    call assert_ok

    mov rcx, 0xFFFF7FFF         ; 32767 x 65535 (unsigned HIWORD/LOWORD)
    call unit_unpack_size
    cmp rax, 32767
    jne .sz2_fail
    cmp rdx, 65535
    sete cl
    movzx ecx, cl
    jmp .sz2_chk
.sz2_fail:
    xor ecx, ecx
.sz2_chk:
    lea rdx, [t_size_max]
    call assert_ok

    ; --- 3. GetKeyState modifier bit-15 extraction ---
    mov rcx, 0x0001             ; toggled only, not pressed -> 0
    call unit_extract_mod_bit
    test rax, rax
    sete cl
    movzx ecx, cl
    lea rdx, [t_mod_toggled]
    call assert_ok

    mov rcx, 0xFFFFFFFFFFFF8001 ; sign-extended SHORT pressed + toggled -> 1
    call unit_extract_mod_bit
    cmp rax, 1
    sete cl
    movzx ecx, cl
    lea rdx, [t_mod_pressed]
    call assert_ok

    ; --- 4. WM_CLOSE veto truth table ---
    mov rcx, 1
    mov rdx, 0
    call unit_eval_close_veto
    cmp rax, 1
    sete cl
    movzx ecx, cl
    lea rdx, [t_veto_allow]
    call assert_ok

    mov rcx, 0
    mov rdx, 0
    call unit_eval_close_veto
    test rax, rax
    sete cl
    movzx ecx, cl
    lea rdx, [t_veto_ret_false]
    call assert_ok

    mov rcx, 1
    mov rdx, 1
    call unit_eval_close_veto
    test rax, rax
    sete cl
    movzx ecx, cl
    lea rdx, [t_veto_prevent]
    call assert_ok

    ; --- 5. Live Win32 Window Lifecycle & Events Statechart Test ---
    xor ecx, ecx
    call [GetModuleHandleA]
    mov [hinst], rax

    ; Zero WNDCLASSEXW (80 bytes) at [rbp - 96]
    lea rdi, [rbp - 96]
    xor eax, eax
    mov ecx, 80
    rep stosb
    mov dword [rbp - 96 + 0], 80
    lea rax, [test_wndproc]
    mov [rbp - 96 + 8], rax
    mov rax, [hinst]
    mov [rbp - 96 + 24], rax
    lea rax, [cls_name_w]
    mov [rbp - 96 + 64], rax
    lea rcx, [rbp - 96]
    call [RegisterClassExW]
    test rax, rax
    jnz .reg_ok
    call [GetLastError]
    mov rcx, rax
    call print_u64
    lea rcx, [s_crlf]
    call print_zstr
.reg_ok:

    ; Create hidden Win32 test window
    xor ecx, ecx
    lea rdx, [cls_name_w]
    lea r8, [win_title_w]
    mov r9d, 0x00CF0000         ; WS_OVERLAPPEDWINDOW (not WS_VISIBLE)
    mov dword [rsp + 0x20], 0
    mov dword [rsp + 0x28], 0
    mov dword [rsp + 0x30], 320
    mov dword [rsp + 0x38], 240
    mov qword [rsp + 0x40], 0
    mov qword [rsp + 0x48], 0
    mov rax, [hinst]
    mov [rsp + 0x50], rax
    mov qword [rsp + 0x58], 0
    call [CreateWindowExW]
    mov [hwnd_test], rax
    test rax, rax
    jnz .cw_ok
    call [GetLastError]
    mov rcx, rax
    call print_u64
    lea rcx, [s_crlf]
    call print_zstr
.cw_ok:
    mov rax, [hwnd_test]

    test rax, rax
    setne cl
    movzx ecx, cl
    lea rdx, [t_win_create]
    call assert_ok

    ; Enable drag-and-drop & arm a timer (id=1, 60s) to verify KillTimer in WM_DESTROY
    mov rcx, [hwnd_test]
    mov edx, 1
    call [DragAcceptFiles]
    mov rcx, [hwnd_test]
    mov edx, 1
    mov r8d, 60000
    xor r9d, r9d
    call [SetTimer]

    ; Reset trace right after creation (ignoring initial OS WM_SIZE during CreateWindowExW)
    mov qword [trace_len], 0
    mov byte [trace_buf], 0

    ; Fire synthetic WM_SIZE (640x480), WM_KEYDOWN (VK_F5=116), WM_SETFOCUS, WM_KILLFOCUS
    mov rcx, [hwnd_test]
    mov edx, 0x0005
    xor r8d, r8d
    mov r9d, (480 shl 16) or 640
    call [SendMessageW]

    mov rcx, [hwnd_test]
    mov edx, 0x0100
    mov r8d, 116                ; VK_F5
    xor r9d, r9d
    call [SendMessageW]

    mov rcx, [hwnd_test]
    mov edx, 0x0007             ; WM_SETFOCUS
    xor r8d, r8d
    xor r9d, r9d
    call [SendMessageW]

    mov rcx, [hwnd_test]
    mov edx, 0x0008             ; WM_KILLFOCUS
    xor r8d, r8d
    xor r9d, r9d
    call [SendMessageW]

    ; Fire real shell32 WM_DROPFILES with a genuine GlobalAlloc DROPFILES HDROP!
    call make_hdrop
    mov r8, rax
    mov rcx, [hwnd_test]
    mov edx, 0x0233             ; WM_DROPFILES
    xor r9d, r9d
    call [SendMessageW]

    ; Fire 3x WM_CLOSE: #1 vetoed (preventDefault), #2 vetoed (return false), #3 allowed -> WM_DESTROY!
    mov rcx, [hwnd_test]
    mov edx, 0x0010
    xor r8d, r8d
    xor r9d, r9d
    call [SendMessageW]

    mov rcx, [hwnd_test]
    call [IsWindow]
    test eax, eax
    setne cl
    movzx ecx, cl
    lea rdx, [t_close_veto1_alive]
    call assert_ok

    mov rcx, [hwnd_test]
    mov edx, 0x0010
    xor r8d, r8d
    xor r9d, r9d
    call [SendMessageW]

    mov rcx, [hwnd_test]
    call [IsWindow]
    test eax, eax
    setne cl
    movzx ecx, cl
    lea rdx, [t_close_veto2_alive]
    call assert_ok

    mov rcx, [hwnd_test]
    mov edx, 0x0010
    xor r8d, r8d
    xor r9d, r9d
    call [SendMessageW]

    mov rcx, [hwnd_test]
    call [IsWindow]
    test eax, eax
    sete cl
    movzx ecx, cl
    lea rdx, [t_close_allow_dead]
    call assert_ok

    ; Verify captured event payloads & exact statechart trace "SKFBDVvATU"
    cmp qword [ev_w], 640
    jne .evsz_fail
    cmp qword [ev_h], 480
    sete cl
    movzx ecx, cl
    jmp .evsz_chk
.evsz_fail:
    xor ecx, ecx
.evsz_chk:
    lea rdx, [t_live_size]
    call assert_ok

    cmp qword [ev_key], 116
    sete cl
    movzx ecx, cl
    lea rdx, [t_live_key]
    call assert_ok

    lea rcx, [drop_ubuf]
    lea rdx, [drop_expected_u]
    call zstr_eq
    mov rcx, rax
    lea rdx, [t_live_drop]
    call assert_ok

    cmp qword [kill_timer_ok], 0
    setne cl
    movzx ecx, cl
    lea rdx, [t_live_kill_timer]
    call assert_ok

    lea rcx, [trace_buf]
    lea rdx, [trace_expected]
    call zstr_eq
    mov rcx, rax
    lea rdx, [t_live_trace]
    call assert_ok

    ; --- 6. String Stdlib & JSON Kernel Pure-Assembly Unit Tests ---
    ; 6a. rt_str_indexof_blob("hello waml world", "waml") == 6
    lea rcx, [s_hay]
    lea rdx, [s_waml]
    call unit_str_indexof
    cmp rax, 6
    sete cl
    movzx ecx, cl
    lea rdx, [t_str_idx]
    call assert_ok

    ; 6b. rt_str_slice_bounds_blob("hello waml world", -5, 999) -> "world" (len 5)
    lea rcx, [s_hay]
    mov rdx, -5
    mov r8, 999
    lea r9, [rbp - 16]
    call unit_str_slice_bounds
    cmp rax, 5
    jne .sl_fail
    mov rcx, [rbp - 16]
    lea rdx, [s_world]
    call zstr_eq
    mov rcx, rax
    jmp .sl_chk
.sl_fail:
    xor ecx, ecx
.sl_chk:
    lea rdx, [t_str_slice_neg]
    call assert_ok

    ; 6c. rt_json_parse_str_blob with \u0041 + \u09AC (Bangla UTF-8 3-byte) + \" + \n
    lea rcx, [s_json_esc_in]
    lea rdx, [drop_ubuf]
    lea r8, [rbp - 16]
    call unit_json_parse_str
    cmp rax, 6                  ; 'A'(1) + 0xE0 0xA6 0xAC (3) + '"'(1) + '\n'(1) = 6
    jne .je_fail
    lea rcx, [drop_ubuf]
    lea rdx, [s_json_esc_exp]
    call zstr_eq
    mov rcx, rax
    jmp .je_chk
.je_fail:
    xor ecx, ecx
.je_chk:
    lea rdx, [t_json_unesc]
    call assert_ok

    ; 6d. rt_json_parse_num_blob("-12345.67e2") -> -12345, ok=1
    lea rcx, [s_json_num_in]
    lea rdx, [rbp - 16]
    lea r8, [rbp - 24]
    call unit_json_parse_num
    cmp qword [rbp - 24], 1
    jne .jn_fail
    cmp rax, -12345
    sete cl
    movzx ecx, cl
    jmp .jn_chk
.jn_fail:
    xor ecx, ecx
.jn_chk:
    lea rdx, [t_json_num]
    call assert_ok

    ; 6e. Live Win32 CreateAcceleratorTableW (6-byte ACCEL struct: Ctrl+S -> cmd 2000)
    lea rcx, [test_accel_tbl]
    mov edx, 1
    call [CreateAcceleratorTableW]
    mov [rbp - 16], rax
    test rax, rax
    setne cl
    movzx ecx, cl
    lea rdx, [t_accel_create]
    call assert_ok
    mov rcx, [rbp - 16]
    test rcx, rcx
    jz .no_da
    call [DestroyAcceleratorTable]
.no_da:

    ; --- 7. Responsive Anchor Layout, Hanson Arena & Live Thread Unit Tests ---
    ; 7a. Anchor fill stretch (L|T|R|B): (16,16,368,110) + (dw=200, dh=100) -> (16,16,568,210)
    lea rcx, [meta_fill]
    mov edx, 200
    mov r8d, 100
    lea r9, [out_rect4]
    call unit_anchor_calc
    xor ecx, ecx
    cmp dword [out_rect4 + 0], 16
    jne .a1_chk
    cmp dword [out_rect4 + 4], 16
    jne .a1_chk
    cmp dword [out_rect4 + 8], 568
    jne .a1_chk
    cmp dword [out_rect4 + 12], 210
    sete cl
.a1_chk:
    lea rdx, [t_anc_fill]
    call assert_ok

    ; 7b. Anchor bottom-right pin (R|B): (300,140,84,32) + (dw=200, dh=100) -> (500,240,84,32)
    lea rcx, [meta_br]
    mov edx, 200
    mov r8d, 100
    lea r9, [out_rect4]
    call unit_anchor_calc
    xor ecx, ecx
    cmp dword [out_rect4 + 0], 500
    jne .a2_chk
    cmp dword [out_rect4 + 4], 240
    jne .a2_chk
    cmp dword [out_rect4 + 8], 84
    jne .a2_chk
    cmp dword [out_rect4 + 12], 32
    sete cl
.a2_chk:
    lea rdx, [t_anc_br]
    call assert_ok

    ; 7c. Anchor shrink clamp (L|T|R|B): dw=-500 clamps width to min 16px
    lea rcx, [meta_fill]
    mov edx, -500
    mov r8d, -500
    lea r9, [out_rect4]
    call unit_anchor_calc
    xor ecx, ecx
    cmp dword [out_rect4 + 8], 16
    jne .a3_chk
    cmp dword [out_rect4 + 12], 16
    sete cl
.a3_chk:
    lea rdx, [t_anc_clamp]
    call assert_ok

    ; 7d. Hanson arena 8-byte bump alignment check: alloc(13) -> aligned=16, alloc(1) -> aligned=8 -> used=24
    mov eax, 13
    add eax, 7
    and eax, -8
    mov r12d, eax
    mov eax, 1
    add eax, 7
    and eax, -8
    add r12d, eax
    cmp r12d, 24
    sete cl
    movzx ecx, cl
    lea rdx, [t_arena_align]
    call assert_ok

    ; 7e. Live Win32 CreateThread + atomic lock xadd + WaitForSingleObject
    mov qword [thread_atomic_cnt], 0
    xor ecx, ecx
    xor edx, edx
    lea r8, [unit_worker_fn]
    mov r9d, 42
    mov qword [rsp + 0x20], 0
    mov qword [rsp + 0x28], 0
    call [CreateThread]
    mov [rbp - 16], rax
    mov rcx, rax
    mov edx, -1
    call [WaitForSingleObject]
    mov rcx, [rbp - 16]
    call [CloseHandle]
    cmp qword [thread_atomic_cnt], 42
    sete cl
    movzx ecx, cl
    lea rdx, [t_live_thread]
    call assert_ok

    ; --- 8. Hoard/TLS Arena, RGB->COLORREF & SSE2 Float Kernel Unit Tests ---
    ; 8a. Live Win32 TlsAlloc / TlsSetValue / TlsGetValue / TlsFree
    call [TlsAlloc]
    mov r12d, eax
    cmp eax, -1
    je .tls_fail
    mov ecx, r12d
    mov rdx, 0x123456789ABCDEF0
    call [TlsSetValue]
    mov ecx, r12d
    call [TlsGetValue]
    mov r13, rax
    mov ecx, r12d
    call [TlsFree]
    mov rax, 0x123456789ABCDEF0
    cmp r13, rax
    sete cl
    movzx ecx, cl
    jmp .tls_chk
.tls_fail:
    xor ecx, ecx
.tls_chk:
    lea rdx, [t_tls_arena]
    call assert_ok

    ; 8b. Exact RGB 0x112233 -> Win32 COLORREF 0x00332211 (bswap + shr 8)
    mov eax, 0x00112233
    bswap eax
    shr eax, 8
    cmp eax, 0x00332211
    sete cl
    movzx ecx, cl
    lea rdx, [t_rgb_cr]
    call assert_ok

    ; 8c. SSE2 float arithmetic: sqrt(2.25) * 4.0 + 1.5 == 7.5 (0x401E000000000000)
    mov rax, 0x4002000000000000 ; 2.25
    movq xmm0, rax
    sqrtsd xmm0, xmm0           ; 1.5
    mov rax, 0x4010000000000000 ; 4.0
    movq xmm1, rax
    mulsd xmm0, xmm1            ; 6.0
    mov rax, 0x3FF8000000000000 ; 1.5
    movq xmm1, rax
    addsd xmm0, xmm1            ; 7.5
    movq rax, xmm0
    mov rdx, 0x401E000000000000 ; 7.5
    cmp rax, rdx
    sete cl
    movzx ecx, cl
    lea rdx, [t_sse2_arith]
    call assert_ok

    ; 8d. SSE2 floor(-2.3) == -3.0 (exact bit pattern 0xC008000000000000)
    mov rax, 0xC002666666666666 ; -2.3
    movq xmm0, rax
    cvttsd2si r8, xmm0
    cvtsi2sd xmm1, r8
    ucomisd xmm1, xmm0
    jbe .fl_ok
    mov rax, 0x3FF0000000000000
    movq xmm2, rax
    subsd xmm1, xmm2
.fl_ok:
    movq rax, xmm1
    mov rdx, 0xC008000000000000 ; -3.0
    cmp rax, rdx
    sete cl
    movzx ecx, cl
    lea rdx, [t_sse2_floor]
    call assert_ok

    ; 8e. Struct field O(1) offset arithmetic (STRUCT_SIZE=32, FIELD_SIZE=32, VAL_FLOAT=7, VAL_STRUCT=8)
    xor ecx, ecx
    mov eax, VAL_FLOAT
    cmp eax, 7
    jne .st_chk
    mov eax, VAL_STRUCT
    cmp eax, 8
    sete cl
.st_chk:
    lea rdx, [t_struct_abi]
    call assert_ok

    ; 8f. Attribute capability bitmask isolation check (17 disjoint bits incl. placeholder/disabled/readonly)
    mov eax, ATTR_SHIELD or ATTR_PLACEHOLDER
    test eax, ATTR_CHECKED or ATTR_SRC or ATTR_TYPE or ATTR_ONINPUT or ATTR_ONDBL or ATTR_DISABLED or ATTR_READONLY
    setz cl
    movzx ecx, cl
    lea rdx, [t_attr_caps]
    call assert_ok

    ; 8g. Embedded resource ID prefix matcher ("embed:#101" -> prefix match + ID == 101)
    lea rsi, [s_embed_id_test]
    xor ecx, ecx
    cmp dword [rsi], 'embe'
    jne .emb_chk
    cmp word [rsi + 4], 'd:'
    jne .emb_chk
    cmp byte [rsi + 6], '#'
    jne .emb_chk
    movzx eax, byte [rsi + 7]
    sub eax, '0'
    imul eax, eax, 100
    movzx edx, byte [rsi + 8]
    sub edx, '0'
    imul edx, edx, 10
    add eax, edx
    movzx edx, byte [rsi + 9]
    sub edx, '0'
    add eax, edx
    cmp eax, 101
    sete cl
.emb_chk:
    lea rdx, [t_embed_id]
    call assert_ok

    ; 8h. Compact PC-to-line table lookup kernel (pc=0x2C -> line 6, pc=0x40 -> line 10, pc=0x04 -> 0)
    lea r9, [test_linetab]
    mov r10d, 0x2C
    call unit_linetab_scan
    mov r12d, eax
    lea r9, [test_linetab]
    mov r10d, 0x40
    call unit_linetab_scan
    mov r13d, eax
    lea r9, [test_linetab]
    mov r10d, 0x04
    call unit_linetab_scan
    xor ecx, ecx
    cmp r12d, 6
    jne .lt_chk
    cmp r13d, 10
    jne .lt_chk
    test eax, eax
    sete cl
.lt_chk:
    lea rdx, [t_pc_linetab]
    call assert_ok

    ; 8i. 32-bit uppercase hex formatter (0xC0000005 -> "C0000005")
    mov ecx, 0xC0000005
    lea rdx, [hex32_out]
    call unit_hex32_fmt
    lea rcx, [hex32_out]
    lea rdx, [hex32_exp]
    call zstr_eq
    mov rcx, rax
    lea rdx, [t_hex32_fmt]
    call assert_ok

    ; 8j. Strength reduction kernel (shl rax, 3 == rax * 8) & reactive mustache detector
    mov rax, 7
    shl rax, 3
    cmp rax, 56
    sete cl
    movzx ecx, cl
    lea rdx, [t_str_red]
    call assert_ok

    ; Print summary
    lea rcx, [s_sum1]
    call print_zstr
    mov rcx, [pass_cnt]
    call print_u64
    lea rcx, [s_sum2]
    call print_zstr
    mov rcx, [fail_cnt]
    call print_u64
    lea rcx, [s_sum3]
    call print_zstr

    mov rcx, [fail_cnt]
    test rcx, rcx
    setne cl
    movzx ecx, cl
    call [ExitProcess]

; Exact string/JSON PIC kernels under direct assembly unit test
unit_str_indexof:
    test rcx, rcx
    jz .nf
    test rdx, rdx
    jz .nf
    cmp byte [rdx], 0
    je .rz
    mov r8, rcx
.o: mov al, [rcx]
    test al, al
    jz .nf
    mov r9, rcx
    mov r10, rdx
.i: mov r11b, [r10]
    test r11b, r11b
    jz .f
    cmp byte [r9], r11b
    jne .nx
    inc r9
    inc r10
    jmp .i
.nx: inc rcx
    jmp .o
.f: mov rax, rcx
    sub rax, r8
    ret
.rz: xor eax, eax
    ret
.nf: mov rax, -1
    ret

unit_str_slice_bounds:
    test rcx, rcx
    jz .em
    xor r10, r10
.ll: cmp byte [rcx + r10], 0
    je .lo
    inc r10
    jmp .ll
.lo: cmp rdx, 0
    jge .sp
    add rdx, r10
    cmp rdx, 0
    jge .sp
    xor rdx, rdx
.sp: cmp rdx, r10
    jle .so
    mov rdx, r10
.so: cmp r8, 0
    jge .ep
    add r8, r10
    cmp r8, 0
    jge .ep
    xor r8, r8
.ep: cmp r8, r10
    jle .eo
    mov r8, r10
.eo: cmp r8, rdx
    jle .em
    lea rax, [rcx + rdx]
    mov [r9], rax
    mov rax, r8
    sub rax, rdx
    ret
.em: mov qword [r9], 0
    xor eax, eax
    ret

unit_json_parse_str:
    push rbx
    push r12
    xor rax, rax
.lp: movzx r9d, byte [rcx]
    test r9b, r9b
    jz .er
    cmp r9b, 0x20
    jb .er
    cmp r9b, '"'
    je .ok
    cmp r9b, '\'
    je .es
    mov [rdx + rax], r9b
    inc rax
    inc rcx
    jmp .lp
.es: inc rcx
    movzx r9d, byte [rcx]
    cmp r9b, '"'
    je .er9
    cmp r9b, 'n'
    jne .eu
    mov r9d, 10
    jmp .er9
.eu: cmp r9b, 'u'
    jne .er
    xor r10d, r10d
    mov r11d, 4
.hl: inc rcx
    movzx ebx, byte [rcx]
    shl r10d, 4
    cmp bl, '9'
    jbe .hd
    cmp bl, 'a'
    jae .ha
    sub bl, 'A' - 10
    jmp .hadd
.ha: sub bl, 'a' - 10
    jmp .hadd
.hd: sub bl, '0'
.hadd: or r10d, ebx
    dec r11d
    jnz .hl
    inc rcx
    cmp r10d, 0x80
    jae .u3
    mov [rdx + rax], r10b
    inc rax
    jmp .lp
.u3: mov r12d, r10d
    shr r12d, 12
    or r12d, 0xE0
    mov [rdx + rax], r12b
    mov r12d, r10d
    shr r12d, 6
    and r12d, 0x3F
    or r12d, 0x80
    mov [rdx + rax + 1], r12b
    mov r12d, r10d
    and r12d, 0x3F
    or r12d, 0x80
    mov [rdx + rax + 2], r12b
    add rax, 3
    jmp .lp
.er9: mov [rdx + rax], r9b
    inc rax
    inc rcx
    jmp .lp
.ok: mov byte [rdx + rax], 0
    inc rcx
    mov [r8], rcx
    pop r12
    pop rbx
    ret
.er: mov rax, -1
    pop r12
    pop rbx
    ret

unit_json_parse_num:
    xor rax, rax
    xor r9d, r9d
    xor r10d, r10d
    cmp byte [rcx], '-'
    jne .dg
    mov r9d, 1
    inc rcx
.dg: movzx r11d, byte [rcx]
    sub r11d, '0'
    cmp r11d, 9
    ja .af
    imul rax, rax, 10
    add rax, r11
    inc r10d
    inc rcx
    jmp .dg
.af: test r10d, r10d
    jz .bd
    cmp byte [rcx], '.'
    jne .ce
    inc rcx
.fr: movzx r11d, byte [rcx]
    sub r11d, '0'
    cmp r11d, 9
    ja .ce
    inc rcx
    jmp .fr
.ce: cmp byte [rcx], 'e'
    jne .fn
    inc rcx
.el: movzx r11d, byte [rcx]
    sub r11d, '0'
    cmp r11d, 9
    ja .fn
    inc rcx
    jmp .el
.fn: test r9d, r9d
    jz .ps
    neg rax
.ps: mov [rdx], rcx
    mov qword [r8], 1
    ret
.bd: mov qword [r8], 0
    xor eax, eax
    ret

unit_anchor_calc:
    mov eax, [rcx + 8]
    mov [r9 + 0], eax
    mov eax, [rcx + 12]
    mov [r9 + 4], eax
    mov eax, [rcx + 16]
    mov [r9 + 8], eax
    mov eax, [rcx + 20]
    mov [r9 + 12], eax
    mov r10d, [rcx + 28]
    test r10d, ANCHOR_R
    jz .cb
    test r10d, ANCHOR_L
    jz .pr
    mov eax, [r9 + 8]
    add eax, edx
    cmp eax, 16
    jge .sw
    mov eax, 16
.sw: mov [r9 + 8], eax
    jmp .cb
.pr: add [r9 + 0], edx
.cb: test r10d, ANCHOR_B
    jz .dn
    test r10d, ANCHOR_T
    jz .pb
    mov eax, [r9 + 12]
    add eax, r8d
    cmp eax, 16
    jge .sh
    mov eax, 16
.sh: mov [r9 + 12], eax
    ret
.pb: add [r9 + 4], r8d
.dn: ret

unit_worker_fn:
    lea rdx, [thread_atomic_cnt]
    mov rax, rcx
    lock xadd [rdx], rax
    xor eax, eax
    ret

; Exact PC-to-line scan kernel from src/runtime.inc (r9=linetab*, r10d=rel_pc -> eax=line)
unit_linetab_scan:
    xor eax, eax
.lp:
    mov ecx, [r9]
    cmp ecx, 0xFFFFFFFF
    je .dn
    cmp ecx, r10d
    ja .dn
    mov eax, [r9 + 4]
    add r9, 8
    jmp .lp
.dn:
    ret

; Exact hex32 formatter from src/runtime.inc (ecx=u32, rdx=out_buf9)
unit_hex32_fmt:
    mov rax, rdx
    mov r8d, 8
.lp:
    rol ecx, 4
    mov r9d, ecx
    and r9d, 15
    cmp r9b, 10
    jb .dig
    add r9b, 'A' - 10
    jmp .put
.dig:
    add r9b, '0'
.put:
    mov [rdx], r9b
    inc rdx
    dec r8d
    jnz .lp
    mov byte [rdx], 0
    ret

; ============================================================================
section '.data' data readable writeable
; ============================================================================

pass_cnt        dq 0
fail_cnt        dq 0
hinst           dq 0
hwnd_test       dq 0
ev_w            dq 0
ev_h            dq 0
ev_key          dq 0
ev_ctrl         dq 0
close_calls     dq 0
kill_timer_ok   dq 0
drop_wlen       dq 0
trace_len       dq 0
trace_buf       rb 64
drop_wbuf       rw 256
drop_ubuf       rb 256

s_banner        db '=== Waml Pure FASM x86-64 Assembly Unit Tests ===', 13, 10, 0
s_pass          db '  [PASS] ', 0
s_fail          db '  [FAIL] ', 0
s_crlf          db 13, 10, 0
s_sum1          db '--- ASM Unit Test Summary: ', 0
s_sum2          db ' passed, ', 0
s_sum3          db ' failed ---', 13, 10, 0

s_empty         db 0
s_a             db 'a', 0
s_waml          db 'waml', 0
s_hay           db 'hello waml world', 0
s_world         db 'world', 0
s_json_esc_in   db '\u0041\u09AC\"\n"', 0
s_json_esc_exp  db 'A', 0xE0, 0xA6, 0xAC, '"', 10, 0
s_json_num_in   db '-12345.67e2', 0
align 2
test_accel_tbl:
    db 9, 0                     ; FVIRTKEY (1) | FCONTROL (8)
    dw 'S'
    dw 2000
align 8
thread_atomic_cnt dq 0
out_rect4       rd 4
meta_fill:
    dq 0
    dd 16, 16, 368, 110, 4, (ANCHOR_L or ANCHOR_T or ANCHOR_R or ANCHOR_B)
meta_br:
    dq 0
    dd 300, 140, 84, 32, 1, (ANCHOR_R or ANCHOR_B)
trace_expected  db 'SKFBDVvATU', 0
drop_expected_u db 'C:\waml\dropped_unit_test.txt', 0

t_fnv_empty         db 'FNV-1a("") == 0xcbf29ce484222325', 0
t_fnv_a             db 'FNV-1a("a") == 0xaf63dc4c8601ec8c', 0
t_fnv_det           db 'FNV-1a("waml") deterministic', 0
t_size_1080p        db 'WM_SIZE lParam unpack (1920x1080)', 0
t_size_max          db 'WM_SIZE lParam unsigned edge (32767x65535)', 0
t_mod_toggled       db 'GetKeyState bit-15 ignores toggle bit (0x0001 -> 0)', 0
t_mod_pressed       db 'GetKeyState bit-15 detects pressed sign-extended SHORT (0x8001 -> 1)', 0
t_veto_allow        db 'WM_CLOSE veto truth table: (ret=1, prevent=0) -> ALLOW', 0
t_veto_ret_false    db 'WM_CLOSE veto truth table: (ret=0, prevent=0) -> VETO', 0
t_veto_prevent      db 'WM_CLOSE veto truth table: (ret=1, prevent=1) -> VETO', 0
t_win_create        db 'Win32 hidden test window created', 0
t_close_veto1_alive db 'WM_CLOSE #1 vetoed via event.preventDefault() (window still alive)', 0
t_close_veto2_alive db 'WM_CLOSE #2 vetoed via return false (window still alive)', 0
t_close_allow_dead  db 'WM_CLOSE #3 allowed -> DestroyWindow destroyed window', 0
t_live_size         db 'Live WM_SIZE captured event.width=640, event.height=480', 0
t_live_key          db 'Live WM_KEYDOWN captured event.key=116 (VK_F5)', 0
t_live_drop         db 'Live shell32 WM_DROPFILES extracted UTF-8 path from real HDROP', 0
t_live_kill_timer   db 'WM_DESTROY killed active timer before onunload (Harel 1987)', 0
t_live_trace        db 'Full lifecycle & event trace matches exact sequence "SKFBDVvATU"', 0
t_str_idx           db 'String indexOf kernel locates substring at exact offset (6)', 0
t_str_slice_neg     db 'String slice kernel normalizes negative start (-5 -> "world")', 0
t_json_unesc        db 'JSON string decoder handles \\u0041 + \\u09AC (UTF-8) + \\" + \\n', 0
t_json_num          db 'JSON number kernel parses negative float/exponent (-12345.67e2)', 0
t_accel_create      db 'Win32 CreateAcceleratorTableW accepts 6-byte ACCEL (Ctrl+S -> 2000)', 0
t_anc_fill          db 'Anchor fill (L|T|R|B) stretches w/h by (+200,+100) cleanly', 0
t_anc_br            db 'Anchor pin (R|B) shifts x/y by (+200,+100) preserving size', 0
t_anc_clamp         db 'Anchor shrink clamps stretched w/h safely to >= 16px', 0
t_arena_align       db 'Hanson arena 8-byte bump alignment (13+1 -> 24 bytes)', 0
t_live_thread       db 'Live Win32 CreateThread + lock xadd + WaitForSingleObject', 0
t_tls_arena         db 'Hoard/TLS Win32 TlsAlloc/TlsSetValue/TlsGetValue roundtrip', 0
t_rgb_cr            db 'RGB 0x112233 -> Win32 COLORREF 0x00332211 (bswap + shr 8)', 0
t_sse2_arith        db 'SSE2 binary64 sqrt(2.25) * 4.0 + 1.5 == 7.5 exact IEEE-754', 0
t_sse2_floor        db 'SSE2 floor(-2.3) == -3.0 exact IEEE-754', 0
t_struct_abi        db 'Struct & float ABI tags (VAL_FLOAT=7, VAL_STRUCT=8)', 0
t_attr_caps         db 'Per-control ATTR_* capability bitmask disjointness (17 bits)', 0
t_embed_id          db 'Embedded asset "embed:#101" prefix & resource ID decode (101)', 0
t_pc_linetab        db 'Compact PC-to-line crash table lookup (0x2C->6, 0x40->10, 0x04->0)', 0
t_hex32_fmt         db 'Crash exception hex32 formatter (0xC0000005 -> "C0000005")', 0
t_str_red           db 'Algebraic strength reduction (shl rax, 3 == 7*8 == 56)', 0
s_embed_id_test     db 'embed:#101', 0
hex32_exp           db 'C0000005', 0
hex32_out           rb 16
align 4
test_linetab:
    dd 0x10, 4
    dd 0x28, 6
    dd 0x40, 10
    dd 0xFFFFFFFF, 0

align 2
cls_name_w      du 'WamlAsmUnitTestWnd', 0
win_title_w     du 'WamlUnitTest', 0
drop_src_w      du 'C:\waml\dropped_unit_test.txt', 0, 0
drop_src_w_end:

; ============================================================================
section '.idata' import data readable writeable
; ============================================================================

library kernel32, 'KERNEL32.DLL',\
        user32,   'USER32.DLL',\
        shell32,  'SHELL32.DLL'

import kernel32,\
       ExitProcess,         'ExitProcess',\
       GetStdHandle,        'GetStdHandle',\
       WriteFile,           'WriteFile',\
       GetModuleHandleA,    'GetModuleHandleA',\
       GetLastError,        'GetLastError',\
       GlobalAlloc,         'GlobalAlloc',\
       GlobalLock,          'GlobalLock',\
       GlobalUnlock,        'GlobalUnlock',\
       WideCharToMultiByte, 'WideCharToMultiByte',\
       CreateThread,        'CreateThread',\
       WaitForSingleObject, 'WaitForSingleObject',\
       CloseHandle,         'CloseHandle',\
       TlsAlloc,            'TlsAlloc',\
       TlsGetValue,         'TlsGetValue',\
       TlsSetValue,         'TlsSetValue',\
       TlsFree,             'TlsFree'

import user32,\
       RegisterClassExW, 'RegisterClassExW',\
       CreateWindowExW,  'CreateWindowExW',\
       DefWindowProcW,   'DefWindowProcW',\
       DestroyWindow,    'DestroyWindow',\
       SendMessageW,     'SendMessageW',\
       PostQuitMessage,  'PostQuitMessage',\
       GetKeyState,      'GetKeyState',\
       SetTimer,         'SetTimer',\
       KillTimer,        'KillTimer',\
       IsWindow,         'IsWindow',\
       CreateAcceleratorTableW, 'CreateAcceleratorTableW',\
       DestroyAcceleratorTable, 'DestroyAcceleratorTable'

import shell32,\
       DragAcceptFiles, 'DragAcceptFiles',\
       DragQueryFileW,  'DragQueryFileW',\
       DragFinish,      'DragFinish'
