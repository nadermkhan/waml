; ============================================================================
; Waml Compiler - Extended Control Runtime Part 2 (Debray Tree-Shaken)
; Fixes & New Native Win32 Controls:
;   - RT_DATE_GET / RT_DATE_SET     : Real DTM_*/MCM_* ISO date & time values
;   - RT_TREE_GET_SEL               : <tree> selected node text (TVM_GETITEMW)
;   - RT_LIST_GET_TEXT              : <listbox>/<select> .selectedText
;   - RT_LIST_GET_SEL_ARR           : <listbox multiple> .selectedItems()
;   - RT_LVIEW_GET_CHECK / SET_CHECK: <table checkboxes> .isChecked/.setChecked
;   - RT_STATUS_SET_PARTS / PART    : Multi-part <statusbar> (SB_SETPARTS/SETTEXTW)
;   - RT_SPLIT_APPLY                : <splitter> live pane layout (WM_SIZE & .value=)
;   - RT_PANEL_WNDPROC              : <panel bg="#..." border> container
;   - RT_DROPZONE_WNDPROC           : <dropzone ondrop="..."> WM_DROPFILES target
;   - RT_TOGGLE_WNDPROC             : <toggle> owner-drawn DPI-aware pill switch
; ============================================================================

; Pure PIC helper: format_st_iso(rcx = SYSTEMTIME*, rdx = out_buf, r8d = is_time)
uiext2_fmt_st_blob:
    push rbx
    mov rbx, rdx                ; rbx = out_buf
    mov r10d, 10
    test r8d, r8d
    jnz .time
    ; YYYY
    movzx eax, word [rcx]
    xor edx, edx
    div r10d
    add dl, '0'
    mov [rbx + 3], dl
    xor edx, edx
    div r10d
    add dl, '0'
    mov [rbx + 2], dl
    xor edx, edx
    div r10d
    add dl, '0'
    mov [rbx + 1], dl
    add al, '0'
    mov [rbx], al
    mov byte [rbx + 4], '-'
    ; MM
    movzx eax, word [rcx + 2]
    xor edx, edx
    div r10d
    add al, '0'
    add dl, '0'
    mov [rbx + 5], al
    mov [rbx + 6], dl
    mov byte [rbx + 7], '-'
    ; DD
    movzx eax, word [rcx + 6]
    xor edx, edx
    div r10d
    add al, '0'
    add dl, '0'
    mov [rbx + 8], al
    mov [rbx + 9], dl
    mov byte [rbx + 10], 0
    pop rbx
    ret
.time:
    ; HH
    movzx eax, word [rcx + 8]
    xor edx, edx
    div r10d
    add al, '0'
    add dl, '0'
    mov [rbx], al
    mov [rbx + 1], dl
    mov byte [rbx + 2], ':'
    ; MM
    movzx eax, word [rcx + 10]
    xor edx, edx
    div r10d
    add al, '0'
    add dl, '0'
    mov [rbx + 3], al
    mov [rbx + 4], dl
    mov byte [rbx + 5], ':'
    ; SS
    movzx eax, word [rcx + 12]
    xor edx, edx
    div r10d
    add al, '0'
    add dl, '0'
    mov [rbx + 6], al
    mov [rbx + 7], dl
    mov byte [rbx + 8], 0
    pop rbx
    ret
uiext2_fmt_st_blob_end:

; Pure PIC helper: parse_iso_to_st(rcx = utf8_str, rdx = SYSTEMTIME*, r8d = is_time)
; Parses "YYYY-MM-DD" or "HH:MM:SS" into SYSTEMTIME fields (caller zeroes SYSTEMTIME first!)
uiext2_parse_st_blob:
    push rbx
    push rsi
    mov rsi, rcx
    mov rbx, rdx
    test rsi, rsi
    jz .done
    ; Helper inline parse 3 unsigned integers separated by non-digits -> r9d, r10d, r11d
    xor r9d, r9d
    xor r10d, r10d
    xor r11d, r11d
.p1:
    movzx eax, byte [rsi]
    sub eax, '0'
    cmp eax, 9
    ja .s1
    imul r9d, r9d, 10
    add r9d, eax
    inc rsi
    jmp .p1
.s1:
    cmp byte [rsi], 0
    je .store
    inc rsi
.p2:
    movzx eax, byte [rsi]
    sub eax, '0'
    cmp eax, 9
    ja .s2
    imul r10d, r10d, 10
    add r10d, eax
    inc rsi
    jmp .p2
.s2:
    cmp byte [rsi], 0
    je .store
    inc rsi
.p3:
    movzx eax, byte [rsi]
    sub eax, '0'
    cmp eax, 9
    ja .store
    imul r11d, r11d, 10
    add r11d, eax
    inc rsi
    jmp .p3
.store:
    test r8d, r8d
    jnz .st_time
    ; Date: clamp sane defaults if 0
    cmp r9d, 1601
    jae .y_ok
    mov r9d, 2026
.y_ok:
    test r10d, r10d
    jnz .m_ok
    mov r10d, 1
.m_ok:
    test r11d, r11d
    jnz .d_ok
    mov r11d, 1
.d_ok:
    mov [rbx], r9w              ; wYear
    mov [rbx + 2], r10w         ; wMonth
    mov [rbx + 6], r11w         ; wDay
    jmp .done
.st_time:
    mov word [rbx], 2026        ; valid dummy date required by DTM_SETSYSTEMTIME
    mov word [rbx + 2], 1
    mov word [rbx + 6], 1
    mov [rbx + 8], r9w          ; wHour
    mov [rbx + 10], r10w        ; wMinute
    mov [rbx + 12], r11w        ; wSecond
.done:
    pop rsi
    pop rbx
    ret
uiext2_parse_st_blob_end:

; Pure PIC helper: parse_csv_parts(rcx = csv_str, rdx = int32 out[16], r8d = dpi) -> eax = count (1..16)
; Parses "200,120,-1" into cumulative DPI-scaled right-edge coordinates (-1 kept as -1)
uiext2_parse_parts_blob:
    push rbx
    push rsi
    push rdi
    mov rsi, rcx
    mov rdi, rdx
    xor ebx, ebx                ; count = 0
    xor r11d, r11d              ; running cumulative right edge
.lp:
    cmp ebx, 16
    jae .done
.ws:
    movzx eax, byte [rsi]
    test al, al
    jz .done
    cmp al, ' '
    je .ws_n
    cmp al, ','
    je .ws_n
    jmp .num
.ws_n:
    inc rsi
    jmp .ws
.num:
    xor r9d, r9d                ; neg flag
    cmp byte [rsi], '-'
    jne .digs
    mov r9d, 1
    inc rsi
.digs:
    xor r10d, r10d
.dlp:
    movzx eax, byte [rsi]
    sub eax, '0'
    cmp eax, 9
    ja .dend
    imul r10d, r10d, 10
    add r10d, eax
    inc rsi
    jmp .dlp
.dend:
    test r9d, r9d
    jz .pos
    mov dword [rdi + rbx*4], -1
    inc ebx
    jmp .lp
.pos:
    ; Scale width by dpi / 96: (w * r8d + 48) / 96
    mov eax, r10d
    imul eax, r8d
    add eax, 48
    xor edx, edx
    mov ecx, 96
    div ecx
    add r11d, eax
    mov [rdi + rbx*4], r11d
    inc ebx
    jmp .lp
.done:
    mov eax, ebx
    pop rdi
    pop rsi
    pop rbx
    ret
uiext2_parse_parts_blob_end:

; ----------------------------------------------------------------------------
; emit_ui_ext2_runtime() — Debray tree-shaken emitter for RT_DATE_GET..RT_STATUS_SET_PART
; ----------------------------------------------------------------------------
emit_ui_ext2_runtime:
    push rbx
    push r12
    push r13
    push r14
    push r15

    ; ========================================================================
    ; 234. RT_DATE_GET(rcx=hwnd, rdx=mode: 0=date, 1=cal, 2=time) -> rax=utf8_str
    ; ========================================================================
    cmp byte [rt_used + RT_DATE_GET], 0
    je .skip_date_get
    mov rcx, RT_DATE_GET
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = hwnd
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-16] = mode
    mov ecx, 32
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov ecx, 24
    xor edx, edx
    call emit_mov_rbp_q_imm     ; SYSTEMTIME at [rbp-32..rbp-17]

    ; SendMessageW(hwnd, DTM_GETSYSTEMTIME / MCM_GETCURSEL = 0x1001, 0, &[rbp-32])
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x1001
    call emit_mov_reg_imm32
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 32
    call emit_lea_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat

    ; Allocate scratch buffer -> [rbp-40]
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Call inline PIC formatter: rcx=&st, rdx=buf, r8d=(mode==2 ? 1 : 0)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x83
    call emit_b
    mov ax, 0x02F8              ; cmp eax, 2
    call emit_w
    mov cl, CC_E
    call emit_setcc_rax
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 32
    call emit_lea_rbp
    mov cl, REG_RDX
    mov edx, 40
    call emit_mov_reg_rbp
    ; Call embedded PIC blob cleanly via short skip jmp + relative call
    call emit_jmp_placeholder
    mov r12, rax
    mov r13d, dword [text_len]
    lea rsi, [uiext2_fmt_st_blob]
    mov rcx, uiext2_fmt_st_blob_end - uiext2_fmt_st_blob
    call emit_bytes
    mov rcx, r12
    call patch_rel32_here
    mov ecx, r13d
    call emit_call_text_off

    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    call emit_epilogue
.skip_date_get:

    ; ========================================================================
    ; 235. RT_DATE_SET(rcx=hwnd, rdx=utf8_str, r8=mode: 0=date, 1=cal, 2=time)
    ; ========================================================================
    cmp byte [rt_used + RT_DATE_SET], 0
    je .skip_date_set
    mov rcx, RT_DATE_SET
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; hwnd
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; str
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; mode
    mov ecx, 40
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov ecx, 32
    xor edx, edx
    call emit_mov_rbp_q_imm     ; SYSTEMTIME at [rbp-40]

    ; Parse ISO string into SYSTEMTIME at [rbp-40]
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x83
    call emit_b
    mov ax, 0x02F8
    call emit_w
    mov cl, CC_E
    call emit_setcc_rax
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 40
    call emit_lea_rbp
    call emit_jmp_placeholder
    mov r12, rax
    mov r13d, dword [text_len]
    lea rsi, [uiext2_parse_st_blob]
    mov rcx, uiext2_parse_st_blob_end - uiext2_parse_st_blob
    call emit_bytes
    mov rcx, r12
    call patch_rel32_here
    mov ecx, r13d
    call emit_call_text_off

    ; SendMessageW(hwnd, DTM_SETSYSTEMTIME / MCM_SETCURSEL = 0x1002, 0, &[rbp-40])
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x1002
    call emit_mov_reg_imm32
    mov cl, REG_R8
    xor rdx, rdx                ; GDT_VALID = 0 (also wParam=0 for MCM_SETCURSEL)
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 40
    call emit_lea_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    call emit_epilogue
.skip_date_set:

    ; ========================================================================
    ; 236. RT_TREE_GET_SEL(rcx=hwnd) -> rax=utf8_str (empty "" if no selection)
    ; ========================================================================
    cmp byte [rt_used + RT_TREE_GET_SEL], 0
    je .skip_tree_sel
    mov rcx, RT_TREE_GET_SEL
    call set_rt_entry
    mov ecx, 0x290              ; locals + TVITEMW (56B) + wide_buf[256] (512B)
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; hwnd

    ; hItem = SendMessageW(hwnd, TVM_GETNEXTITEM=0x110A, TVGN_CARET=9, 0)
    mov cl, REG_RDX
    mov edx, 0x110A
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 9
    call emit_mov_reg_imm32
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; hItem

    ; Zero TVITEMW at [rbp-80..rbp-24] (7 qwords)
    mov r13d, 80
.tgs_z:
    mov ecx, r13d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r13d, 8
    cmp r13d, 24
    jae .tgs_z
    mov ecx, 80
    mov edx, 1                  ; TVIF_TEXT = 1
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ecx, 72                 ; hItem (+8)
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 0x280              ; wide_buf at [rbp-0x280]
    call emit_lea_rbp
    mov ecx, 56                 ; pszText (+24)
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 48                 ; cchTextMax (+32) = 255
    mov edx, 255
    call emit_mov_rbp_d_imm

    ; SendMessageW(hwnd, TVM_GETITEMW=0x113E, 0, &[rbp-80])
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x113E
    call emit_mov_reg_imm32
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 80
    call emit_lea_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat

    mov cl, REG_RCX
    mov edx, 0x280
    call emit_lea_rbp
    mov rcx, RT_WIDE_TO_UTF8
    call emit_call_rt
    call emit_epilogue

    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    call emit_epilogue
.skip_tree_sel:

    ; ========================================================================
    ; 237. RT_LIST_GET_TEXT(rcx=hwnd, rdx=is_combo: 0=LISTBOX, 1=COMBOBOX) -> rax=utf8_str
    ; ========================================================================
    cmp byte [rt_used + RT_LIST_GET_TEXT], 0
    je .skip_list_text
    mov rcx, RT_LIST_GET_TEXT
    call set_rt_entry
    mov ecx, 0x250              ; wide_buf[256] at [rbp-0x240]
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; hwnd
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; is_combo

    ; msg_getsel = is_combo ? CB_GETCURSEL(0x0147) : LB_GETCURSEL(0x0188)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RDX
    mov edx, 0x0188
    call emit_mov_reg_imm32
    call emit_jmp_placeholder
    mov r13, rax
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RDX
    mov edx, 0x0147
    call emit_mov_reg_imm32
    mov rcx, r13
    call patch_rel32_here

    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    lea rsi, [blob_sxd_eax]
    mov rcx, blob_sxd_eax_end - blob_sxd_eax
    call emit_bytes
    call emit_test_rax_rax
    mov cl, CC_L
    call emit_jcc_placeholder
    mov r14, rax                ; no selection -> check combo editable text or ""
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; sel_idx

    ; msg_gettext = is_combo ? CB_GETLBTEXT(0x0148) : LB_GETTEXT(0x0189)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RDX
    mov edx, 0x0189
    call emit_mov_reg_imm32
    call emit_jmp_placeholder
    mov r13, rax
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RDX
    mov edx, 0x0148
    call emit_mov_reg_imm32
    mov rcx, r13
    call patch_rel32_here

    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 0x240
    call emit_lea_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat

    mov cl, REG_RCX
    mov edx, 0x240
    call emit_lea_rbp
    mov rcx, RT_WIDE_TO_UTF8
    call emit_call_rt
    call emit_epilogue

    ; Fallback when sel_idx < 0: if combo (possibly editable), try GetWindowTextW!
    mov rcx, r14
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x240
    call emit_lea_rbp
    mov cl, REG_R8
    mov edx, 255
    call emit_mov_reg_imm32
    mov rcx, IMP_GetWindowTextW
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 0x240
    call emit_lea_rbp
    mov rcx, RT_WIDE_TO_UTF8
    call emit_call_rt
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    call emit_epilogue
.skip_list_text:

    ; ========================================================================
    ; 238. RT_SPLIT_APPLY(rcx = ctrl_idx) — Applies G_SPLIT_INFO[idx] to pane0/pane1
    ; Used by programmatic sp.value = N and WM_SIZE on WamlSplitClass!
    ; ========================================================================
    mov eax, [has_ui_ext_cls]
    test eax, eax
    jz .skip_split_apply
    mov rcx, RT_SPLIT_APPLY
    call set_rt_entry
    mov ecx, 0x80
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = ctrl_idx

    mov ecx, 8
    call uiext_emit_load_hwnd
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r15, rax                ; skip if hwnd == 0
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-16] = split_hwnd

    ; GetClientRect(split_hwnd, &[rbp-48]) -> clientW=[rbp-40], clientH=[rbp-36]
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 48
    call emit_lea_rbp
    mov rcx, IMP_GetClientRect
    call emit_call_iat

    ; entry = &G_SPLIT_INFO[idx] -> [rbp-24]
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, G_SPLIT_INFO
    call emit_lea_data
    mov eax, 0x04E0C148         ; shl rax, 4
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xC201              ; add rdx, rax
    call emit_w
    mov ecx, 24
    mov dl, REG_RDX
    call emit_mov_rbp_reg

    ; mx = RT_SCALE_DPI([entry+0]) -> clamp [48, clientW-54] -> [rbp-56]
    mov eax, 0x004A6348         ; movsxd rcx, dword [rdx]
    call emit_d
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov al, 0x83
    call emit_b
    mov ax, 0x30F8              ; cmp eax, 48
    call emit_w
    mov cl, CC_GE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov edx, 48
    call emit_mov_reg_imm32
    pop rcx
    call patch_rel32_here
    mov ax, 0x4D8B              ; mov ecx, [rbp-40] (clientW)
    call emit_w
    mov al, -40
    call emit_b
    mov al, 0x83
    call emit_b
    mov ax, 0x36E9              ; sub ecx, 54
    call emit_w
    mov al, 0x83
    call emit_b
    mov ax, 0x30F9              ; cmp ecx, 48
    call emit_w
    mov cl, CC_GE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_imm32
    pop rcx
    call patch_rel32_here
    mov ax, 0xC839              ; cmp eax, ecx
    call emit_w
    mov cl, CC_LE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    pop rcx
    call patch_rel32_here
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-56] = mx

    ; pane0 ([entry+4])
    mov cl, REG_RDX
    mov edx, 24
    call emit_mov_reg_rbp
    mov eax, 0x04426348
    call emit_d
    call emit_test_rax_rax
    mov cl, CC_L
    call emit_jcc_placeholder
    push rax
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 64
    call uiext_emit_load_hwnd
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ax, 0x458B              ; mov eax, [rbp-36] (clientH)
    call emit_w
    mov al, -36
    call emit_b
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ecx, 0x30
    mov edx, 0x14
    call emit_mov_rsp_imm32
    mov rcx, IMP_SetWindowPos
    call emit_call_iat
    pop rcx
    call patch_rel32_here

    ; pane1 ([entry+8])
    mov cl, REG_RDX
    mov edx, 24
    call emit_mov_reg_rbp
    mov eax, 0x08426348
    call emit_d
    call emit_test_rax_rax
    mov cl, CC_L
    call emit_jcc_placeholder
    push rax
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 64
    call uiext_emit_load_hwnd
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 56
    call emit_mov_reg_rbp
    mov eax, 0x06C08349         ; add r8, 6
    call emit_d
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov ax, 0x458B              ; mov eax, [rbp-40] (clientW)
    call emit_w
    mov al, -40
    call emit_b
    mov al, 0x4C
    call emit_b
    mov ax, 0xC029              ; sub rax, r8
    call emit_w
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ax, 0x458B              ; mov eax, [rbp-36] (clientH)
    call emit_w
    mov al, -36
    call emit_b
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ecx, 0x30
    mov edx, 0x14
    call emit_mov_rsp_imm32
    mov rcx, IMP_SetWindowPos
    call emit_call_iat
    pop rcx
    call patch_rel32_here

    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 1
    call emit_mov_reg_imm32
    mov rcx, IMP_InvalidateRect
    call emit_call_iat

    mov rcx, r15
    call patch_rel32_here
    call emit_epilogue
.skip_split_apply:

    ; ========================================================================
    ; 239. RT_PANEL_WNDPROC(rcx=hwnd, edx=msg, r8=wp, r9=lp) — <panel bg border>
    ; ========================================================================
    cmp dword [has_panel_ctrls], 0
    je .skip_panel_wproc
    mov rcx, RT_PANEL_WNDPROC
    call set_rt_entry
    mov ecx, 0xC0               ; locals + PAINTSTRUCT(72) + RECT(16)
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; hwnd
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; msg
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; wp
    mov ecx, 32
    mov dl, REG_R9
    call emit_mov_rbp_reg       ; lp

    ; WM_CTLCOLORSTATIC (0x0138): transparent background over <panel>'s custom surface + per-control color!
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x0138
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax

    ; SetBkMode(hdc=wp, TRANSPARENT=1)
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 1
    call emit_mov_reg_imm32
    mov rcx, IMP_SetBkMode
    call emit_call_iat

    ; Default text color: white in dark mode, #1A1A1A in light mode -> [rbp-40]
    mov cl, REG_RAX
    mov edx, 0x001A1A1A
    cmp dword [win_dark_mode], 0
    je .pn_def_txl
    mov edx, 0x00FFFFFF
.pn_def_txl:
    call emit_mov_reg_imm32
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; If has_ctrl_colors: override with G_CTRL_COLORS[child_ctrl_idx] when != -1
    cmp dword [has_ctrl_colors], 0
    je .pn_apply_tx
    mov cl, REG_RCX
    mov edx, 32                 ; lParam = child HWND
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, -12                ; GWL_ID
    call emit_mov_reg_imm64
    mov rcx, IMP_GetWindowLongPtrW
    call emit_call_iat
    mov ax, 0x2D48              ; sub rax, 1000
    call emit_w
    mov eax, 1000
    call emit_d
    mov eax, 0x100              ; bounds check 0 <= idx < 256
    mov cl, REG_RCX
    mov edx, 256
    call emit_mov_reg_imm32
    mov al, 0x48
    call emit_b
    mov ax, 0xC839              ; cmp rax, rcx
    call emit_w
    mov cl, CC_AE
    call emit_jcc_placeholder
    mov r14, rax
    mov cl, REG_RDX
    mov rdx, G_CTRL_COLORS
    call emit_lea_data
    ; eax = idx; movsxd rax, dword [rdx + rax*4] -> 48 63 04 82
    mov eax, 0x82046348
    call emit_d
    mov eax, 0xFFF88348         ; cmp rax, -1
    call emit_d
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r13
    call patch_rel32_here
    mov rcx, r14
    call patch_rel32_here
.pn_apply_tx:
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, IMP_SetTextColor
    call emit_call_iat
    ; Return GetStockObject(NULL_BRUSH = 5) -> zero-leak transparent label bg!
    mov cl, REG_RCX
    mov edx, 5
    call emit_mov_reg_imm32
    mov rcx, IMP_GetStockObject
    call emit_call_iat
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; Forward WM_COMMAND(0x0111), WM_NOTIFY(0x004E), WM_HSCROLL(0x0114), WM_CTLCOLOR*(0x0133..0x0137) to G_HWND
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x0111
    call emit_d
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov al, 0x3D
    call emit_b
    mov eax, 0x004E
    call emit_d
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov al, 0x3D
    call emit_b
    mov eax, 0x0114
    call emit_d
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov al, 0x2D
    call emit_b
    mov eax, 0x0133
    call emit_d
    mov al, 0x83
    call emit_b
    mov ax, 0x05F8
    call emit_w
    mov cl, CC_A
    call emit_jcc_placeholder
    mov r12, rax
    pop rcx
    call patch_rel32_here
    pop rcx
    call patch_rel32_here
    pop rcx
    call patch_rel32_here
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; WM_PAINT (0x000F): fill custom bg color (or subtle card surface) + optional 1px border
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x000F
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax

    ; BeginPaint(hwnd, &[rbp-120]) -> hdc at [rbp-40]
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 120
    call emit_lea_rbp
    mov rcx, IMP_BeginPaint
    call emit_call_iat
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; hdc

    ; GetClientRect(hwnd, &[rbp-144])
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 144
    call emit_lea_rbp
    mov rcx, IMP_GetClientRect
    call emit_call_iat

    ; Look up G_PANEL_BG[ctrl_idx]: [0]=bg (-1=default), [4]=border
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, -12                ; GWL_ID
    call emit_mov_reg_imm64
    mov rcx, IMP_GetWindowLongPtrW
    call emit_call_iat
    mov ax, 0x2D48
    call emit_w
    mov eax, 1000
    call emit_d
    mov cl, REG_RDX
    mov rdx, G_PANEL_BG
    call emit_lea_data
    mov eax, 0x03E0C148         ; shl rax, 3
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xC201              ; add rdx, rax
    call emit_w
    mov ecx, 48
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-48] = &G_PANEL_BG[idx]

    ; Pick bg color: if [entry+0] != -1 use it, else dark=#2B2B2B / light=#F9F9F9
    mov eax, 0x00426348         ; movsxd rax, dword [rdx]
    call emit_d
    mov eax, 0xFFF88348         ; cmp rax, -1
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RAX
    mov edx, 0x00F9F9F9
    cmp dword [win_dark_mode], 0
    je .pn_bg_lit
    mov edx, 0x002B2B2B
.pn_bg_lit:
    call emit_mov_reg_imm32
    mov rcx, r13
    call patch_rel32_here

    ; hBr = CreateSolidBrush(bg) -> [rbp-56]
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_CreateSolidBrush
    call emit_call_iat
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; FillRect(hdc, &[rbp-144], hBr)
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 144
    call emit_lea_rbp
    mov cl, REG_R8
    mov edx, 56
    call emit_mov_reg_rbp
    mov rcx, IMP_FillRect
    call emit_call_iat

    ; DeleteObject(hBr)
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov rcx, IMP_DeleteObject
    call emit_call_iat

    ; Optional 1px border if [entry+4] != 0
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp
    mov eax, 0x04426348         ; movsxd rax, dword [rdx+4]
    call emit_d
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    ; hPen = CreatePen(PS_SOLID=0, 1, dark ? 0x00454545 : 0x00D6D6D6)
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov edx, 1
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 0x00D6D6D6
    cmp dword [win_dark_mode], 0
    je .pn_bd_lit
    mov edx, 0x00454545
.pn_bd_lit:
    call emit_mov_reg_imm32
    mov rcx, IMP_CreatePen
    call emit_call_iat
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; hPen
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 56
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_iat
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; oldPen
    mov cl, REG_RCX
    mov edx, 5                  ; NULL_BRUSH
    call emit_mov_reg_imm32
    mov rcx, IMP_GetStockObject
    call emit_call_iat
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_iat
    mov ecx, 72
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; oldBrush
    ; Rectangle(hdc, 0, 0, rc.right, rc.bottom)
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    ; r9d = [rbp-136] (rc.right), [rsp+0x20] = [rbp-132] (rc.bottom)
    mov ax, 0x8B44
    call emit_w
    mov al, 0x8D
    call emit_b
    mov eax, -136
    call emit_d
    mov ax, 0x858B              ; mov eax, [rbp-132] -> 8B 85 7C FF FF FF
    call emit_w
    mov eax, -132
    call emit_d
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov rcx, IMP_Rectangle
    call emit_call_iat
    ; Restore & delete GDI objects
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 64
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 72
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov rcx, IMP_DeleteObject
    call emit_call_iat
    mov rcx, r13
    call patch_rel32_here

    ; EndPaint(hwnd, &[rbp-120])
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 120
    call emit_lea_rbp
    mov rcx, IMP_EndPaint
    call emit_call_iat
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; Default DefWindowProcW
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, IMP_DefWindowProcW
    call emit_call_iat
    call emit_epilogue
.skip_panel_wproc:

    ; ========================================================================
    ; 240. RT_DROPZONE_WNDPROC(rcx=hwnd, edx=msg, r8=wp, r9=lp) — <dropzone>
    ; Paints dashed rounded drop target card + handles WM_DROPFILES (0x0233)!
    ; ========================================================================
    cmp dword [has_drop_ctrls], 0
    je .skip_drop_wproc
    mov rcx, RT_DROPZONE_WNDPROC
    call set_rt_entry
    mov ecx, 0x360              ; locals + PAINTSTRUCT(72) + RECT(16) + wide_text(512) + stack args(0x70)
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; hwnd
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; msg
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; wp
    mov ecx, 32
    mov dl, REG_R9
    call emit_mov_rbp_reg       ; lp

    ; WM_DROPFILES (0x0233): read dropped file -> store in G_EV_FILE -> dispatch via WM_COMMAND(0x0400, id)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x0233
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax

    ; DragQueryFileW(hDrop, 0, &[rbp-0x2E0], 255)
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 0x2E0
    call emit_lea_rbp
    mov cl, REG_R9
    mov edx, 255
    call emit_mov_reg_imm32
    mov rcx, IMP_DragQueryFileW
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax

    mov cl, REG_RCX
    mov edx, 0x2E0
    call emit_lea_rbp
    mov rcx, RT_WIDE_TO_UTF8
    call emit_call_rt
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_STR_DUP
    call emit_call_rt
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; new_path
    ; Free previous G_EV_FILE if non-zero, store new_path
    mov cl, REG_RCX
    mov rdx, G_EV_FILE
    call emit_mov_reg_data
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, G_EV_FILE
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; Notify parent via WM_COMMAND with HIWORD = 0x0400 (custom DROP notify) and LOWORD = ctrl_id
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, -12                ; GWL_ID
    call emit_mov_reg_imm64
    mov rcx, IMP_GetWindowLongPtrW
    call emit_call_iat
    ; or rax, 0x04000000
    mov al, 0x48
    call emit_b
    mov al, 0x0D
    call emit_b
    mov eax, 0x04000000
    call emit_d
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 0x0111             ; WM_COMMAND
    call emit_mov_reg_imm32
    mov cl, REG_R9
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat

    mov rcx, r13
    call patch_rel32_here
    ; DragFinish(hDrop)
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_DragFinish
    call emit_call_iat
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; WM_PAINT (0x000F): dashed rounded drop zone + centered caption
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x000F
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax

    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 120
    call emit_lea_rbp
    mov rcx, IMP_BeginPaint
    call emit_call_iat
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; hdc

    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 144
    call emit_lea_rbp
    mov rcx, IMP_GetClientRect
    call emit_call_iat

    ; Fill soft surface + dashed border via RoundRect(hdc, 2, 2, w-2, h-2, 10, 10)
    mov cl, REG_RCX
    mov edx, 0x00F6F8FA
    cmp dword [win_dark_mode], 0
    je .dz_bg_l
    mov edx, 0x002A2A2A
.dz_bg_l:
    call emit_mov_reg_imm32
    mov rcx, IMP_CreateSolidBrush
    call emit_call_iat
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; hBr
    mov cl, REG_RCX
    mov edx, 1                  ; PS_DASH = 1
    call emit_mov_reg_imm32
    mov cl, REG_RDX
    mov edx, 1
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 0x00D47800         ; #0078D4 accent blue border (COLORREF 0xBBGGRR)
    call emit_mov_reg_imm32
    mov rcx, IMP_CreatePen
    call emit_call_iat
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; hPen

    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_iat
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; oldBr
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 56
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_iat
    mov ecx, 72
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; oldPen

    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 1                  ; TRANSPARENT
    call emit_mov_reg_imm32
    mov rcx, IMP_SetBkMode
    call emit_call_iat

    ; RoundRect(hdc, 2, 2, rc.right-2, rc.bottom-2, 10, 10)
    mov ax, 0x858B              ; eax = [rbp-136] (rc.right)
    call emit_w
    mov eax, -136
    call emit_d
    mov al, 0x83
    call emit_b
    mov ax, 0x02E8              ; sub eax, 2
    call emit_w
    mov cl, REG_R9
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov ax, 0x858B              ; eax = [rbp-132] (rc.bottom)
    call emit_w
    mov eax, -132
    call emit_d
    mov al, 0x83
    call emit_b
    mov ax, 0x02E8              ; sub eax, 2
    call emit_w
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ecx, 0x28
    mov edx, 10
    call emit_mov_rsp_imm32
    mov ecx, 0x30
    mov edx, 10
    call emit_mov_rsp_imm32
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 2
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 2
    call emit_mov_reg_imm32
    mov rcx, IMP_RoundRect
    call emit_call_iat

    ; Draw centered window text using G_FONT
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, G_FONT
    call emit_mov_reg_data
    mov rcx, IMP_SelectObject
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x00444444
    cmp dword [win_dark_mode], 0
    je .dz_tx_l
    mov edx, 0x00E0E0E0
.dz_tx_l:
    call emit_mov_reg_imm32
    mov rcx, IMP_SetTextColor
    call emit_call_iat

    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x2E0
    call emit_lea_rbp
    mov cl, REG_R8
    mov edx, 255
    call emit_mov_reg_imm32
    mov rcx, IMP_GetWindowTextW
    call emit_call_iat
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg       ; len
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x2E0
    call emit_lea_rbp
    mov cl, REG_R9
    mov edx, 144
    call emit_lea_rbp
    mov ecx, 0x20
    mov edx, 0x25               ; DT_CENTER | DT_VCENTER | DT_SINGLELINE
    call emit_mov_rsp_imm32
    mov rcx, IMP_DrawTextW
    call emit_call_iat

    ; Cleanup GDI objects
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 64
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 72
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, IMP_DeleteObject
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov rcx, IMP_DeleteObject
    call emit_call_iat

    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 120
    call emit_lea_rbp
    mov rcx, IMP_EndPaint
    call emit_call_iat
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; Default DefWindowProcW
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, IMP_DefWindowProcW
    call emit_call_iat
    call emit_epilogue
.skip_drop_wproc:

    ; ========================================================================
    ; 241. RT_TOGGLE_WNDPROC(rcx=hwnd, edx=msg, r8=wp, r9=lp) — <toggle>
    ; Owner-drawn DPI-aware pill switch (state stored in G_SPLIT_INFO[idx]+0)
    ; ========================================================================
    cmp dword [has_toggle_ctrls], 0
    je .skip_toggle_wproc
    mov rcx, RT_TOGGLE_WNDPROC
    call set_rt_entry
    mov ecx, 0x380              ; locals + PAINTSTRUCT(72) + RECT(16) + wide_text(512) + stack args(0x70)
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; hwnd
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; msg
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; wp
    mov ecx, 32
    mov dl, REG_R9
    call emit_mov_rbp_reg       ; lp

    ; WM_LBUTTONDOWN (0x0201) or WM_KEYDOWN (0x0100) with VK_SPACE (0x20) -> toggle state!
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x0201
    call emit_d
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax                ; -> do_toggle
    mov al, 0x3D
    call emit_b
    mov eax, 0x0100
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x83
    call emit_b
    mov ax, 0x20F8              ; cmp eax, 0x20 (VK_SPACE)
    call emit_w
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r14, rax
    mov rcx, r13
    call patch_rel32_here

    ; Flip G_SPLIT_INFO[ctrl_idx]+0 between 0 and 1
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, -12                ; GWL_ID
    call emit_mov_reg_imm64
    mov rcx, IMP_GetWindowLongPtrW
    call emit_call_iat
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; ctrl_id
    mov ax, 0x2D48
    call emit_w
    mov eax, 1000
    call emit_d
    mov cl, REG_RDX
    mov rdx, G_SPLIT_INFO
    call emit_lea_data
    mov eax, 0x04E0C148         ; shl rax, 4
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xC201              ; add rdx, rax
    call emit_w
    ; xor dword [rdx], 1 -> 83 32 01
    mov al, 0x83
    call emit_b
    mov ax, 0x0132
    call emit_w

    ; InvalidateRect(hwnd, 0, 1)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 1
    call emit_mov_reg_imm32
    mov rcx, IMP_InvalidateRect
    call emit_call_iat

    ; Notify G_HWND via WM_COMMAND(BN_CLICKED=0, ctrl_id)
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 0x0111
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r14
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here

    ; WM_PAINT (0x000F): draw pill track + thumb + caption text (DPI-scaled!)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x000F
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax

    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 120
    call emit_lea_rbp
    mov rcx, IMP_BeginPaint
    call emit_call_iat
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; hdc

    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 144
    call emit_lea_rbp
    mov rcx, IMP_GetClientRect
    call emit_call_iat

    ; Clear background cleanly (Dark #202020 vs Light #F0F0F0)
    mov cl, REG_RCX
    mov edx, 0x00F0F0F0
    cmp dword [win_dark_mode], 0
    je .tg_bg_l
    mov edx, 0x00202020
.tg_bg_l:
    call emit_mov_reg_imm32
    mov rcx, IMP_CreateSolidBrush
    call emit_call_iat
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 144
    call emit_lea_rbp
    mov cl, REG_R8
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, IMP_FillRect
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, IMP_DeleteObject
    call emit_call_iat

    ; Read state = G_SPLIT_INFO[idx]+0 -> [rbp-56]
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, -12
    call emit_mov_reg_imm64
    mov rcx, IMP_GetWindowLongPtrW
    call emit_call_iat
    mov ax, 0x2D48
    call emit_w
    mov eax, 1000
    call emit_d
    mov cl, REG_RDX
    mov rdx, G_SPLIT_INFO
    call emit_lea_data
    mov eax, 0x04E0C148
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xC201
    call emit_w
    mov eax, 0x00426348         ; movsxd rax, dword [rdx]
    call emit_d
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; state (0/1)

    ; DPI-scaled pill metrics: pillW = scale(40), pillH = scale(20), pad = scale(3)
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_imm32
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-64] = pillW
    mov cl, REG_RCX
    mov edx, 20
    call emit_mov_reg_imm32
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov ecx, 72
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-72] = pillH
    mov cl, REG_RCX
    mov edx, 3
    call emit_mov_reg_imm32
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov ecx, 80
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-80] = pad

    ; pillY = (rc.bottom - pillH) / 2 -> [rbp-88]
    mov ax, 0x858B
    call emit_w
    mov eax, -132               ; rc.bottom
    call emit_d
    mov cl, REG_RCX
    mov edx, 72
    call emit_mov_reg_rbp
    mov al, 0x29
    call emit_b
    mov al, 0xC8                ; sub eax, ecx
    call emit_b
    mov al, 0xD1
    call emit_b
    mov al, 0xF8                ; sar eax, 1
    call emit_b
    mov ecx, 88
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-88] = pillY

    ; Track brush: ON = #0078D4 (0x00D47800), OFF = #767676 (0x00767676)
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, REG_RCX
    mov edx, 0x00767676
    call emit_mov_reg_imm32
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RCX
    mov edx, 0x00D47800
    call emit_mov_reg_imm32
    mov rcx, r13
    call patch_rel32_here
    mov rcx, IMP_CreateSolidBrush
    call emit_call_iat
    mov ecx, 96
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; trackBr

    mov cl, REG_RCX
    mov edx, 8                  ; NULL_PEN
    call emit_mov_reg_imm32
    mov rcx, IMP_GetStockObject
    call emit_call_iat
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_iat
    mov ecx, 104
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; oldPen

    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 96
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_iat
    mov ecx, 112
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; oldBr

    ; RoundRect(hdc, 0, pillY, pillW, pillY + pillH, pillH, pillH)
    mov cl, REG_RAX
    mov edx, 88
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, 72
    call emit_mov_reg_rbp
    mov al, 0x01
    call emit_b
    mov al, 0xC8                ; add eax, ecx
    call emit_b
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg       ; bottom
    mov cl, REG_RAX
    mov edx, 72
    call emit_mov_reg_rbp
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg       ; rx = pillH
    mov ecx, 0x30
    mov dl, REG_RAX
    call emit_mov_rsp_reg       ; ry = pillH
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 88
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 64
    call emit_mov_reg_rbp
    mov rcx, IMP_RoundRect
    call emit_call_iat

    ; Thumb white circle: d = pillH - 2*pad; thumbX = state ? (pillW - pad - d) : pad
    mov cl, REG_RCX
    mov edx, 0x00FFFFFF
    call emit_mov_reg_imm32
    mov rcx, IMP_CreateSolidBrush
    call emit_call_iat
    mov ecx, 152
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; thumbBr
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 152
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_iat

    ; d = pillH - 2*pad -> [rbp-160]
    mov cl, REG_RAX
    mov edx, 72
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, 80
    call emit_mov_reg_rbp
    mov al, 0x29
    call emit_b
    mov al, 0xC8
    call emit_b
    mov al, 0x29
    call emit_b
    mov al, 0xC8
    call emit_b
    mov ecx, 160
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; d

    ; thumbX -> [rbp-168]
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RAX
    mov edx, 80
    call emit_mov_reg_rbp       ; OFF: pad
    call emit_jmp_placeholder
    mov r14, rax
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp       ; pillW
    mov cl, REG_RCX
    mov edx, 80
    call emit_mov_reg_rbp       ; pad
    mov al, 0x29
    call emit_b
    mov al, 0xC8
    call emit_b
    mov cl, REG_RCX
    mov edx, 160
    call emit_mov_reg_rbp       ; d
    mov al, 0x29
    call emit_b
    mov al, 0xC8
    call emit_b
    mov rcx, r14
    call patch_rel32_here
    mov ecx, 168
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; thumbX

    ; Ellipse(hdc, thumbX, pillY+pad, thumbX+d, pillY+pad+d)
    mov cl, REG_RAX
    mov edx, 88
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, 80
    call emit_mov_reg_rbp
    mov al, 0x01
    call emit_b
    mov al, 0xC8                ; top = pillY + pad
    call emit_b
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 160
    call emit_mov_reg_rbp
    mov al, 0x01
    call emit_b
    mov al, 0xC8                ; bottom = top + d
    call emit_b
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 168
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg       ; left = thumbX
    mov cl, REG_RCX
    mov edx, 160
    call emit_mov_reg_rbp
    mov al, 0x01
    call emit_b
    mov al, 0xC8                ; right = thumbX + d
    call emit_b
    mov cl, REG_R9
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, IMP_Ellipse
    call emit_call_iat

    ; Draw label text to the right of the pill: rc.left = pillW + 2*pad
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, 80
    call emit_mov_reg_rbp
    mov al, 0x01
    call emit_b
    mov al, 0xC8
    call emit_b
    mov al, 0x01
    call emit_b
    mov al, 0xC8
    call emit_b
    mov ax, 0x8589              ; mov [rbp-144], eax (rc.left)
    call emit_w
    mov eax, -144
    call emit_d

    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, G_FONT
    call emit_mov_reg_data
    mov rcx, IMP_SelectObject
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 1
    call emit_mov_reg_imm32
    mov rcx, IMP_SetBkMode
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x001A1A1A
    cmp dword [win_dark_mode], 0
    je .tg_tx_l
    mov edx, 0x00FFFFFF
.tg_tx_l:
    call emit_mov_reg_imm32
    mov rcx, IMP_SetTextColor
    call emit_call_iat

    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x300
    call emit_lea_rbp
    mov cl, REG_R8
    mov edx, 255
    call emit_mov_reg_imm32
    mov rcx, IMP_GetWindowTextW
    call emit_call_iat
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x300
    call emit_lea_rbp
    mov cl, REG_R9
    mov edx, 144
    call emit_lea_rbp
    mov ecx, 0x20
    mov edx, 0x24               ; DT_LEFT | DT_VCENTER | DT_SINGLELINE
    call emit_mov_rsp_imm32
    mov rcx, IMP_DrawTextW
    call emit_call_iat

    ; Restore & delete GDI brushes
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 112
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 104
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 96
    call emit_mov_reg_rbp
    mov rcx, IMP_DeleteObject
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 152
    call emit_mov_reg_rbp
    mov rcx, IMP_DeleteObject
    call emit_call_iat

    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 120
    call emit_lea_rbp
    mov rcx, IMP_EndPaint
    call emit_call_iat
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; Default DefWindowProcW
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, IMP_DefWindowProcW
    call emit_call_iat
    call emit_epilogue
.skip_toggle_wproc:

    ; ========================================================================
    ; 242. RT_STATUS_SET_PARTS(rcx=hwnd, rdx=csv_str) — SB_SETPARTS
    ; ========================================================================
    cmp byte [rt_used + RT_STATUS_SET_PARTS], 0
    je .skip_status_parts
    mov rcx, RT_STATUS_SET_PARTS
    call set_rt_entry
    mov ecx, 0x80               ; int32 parts[16] at [rbp-80]
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; hwnd
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; csv_str

    ; Parse CSV parts via inline PIC blob: rcx=csv, rdx=&[rbp-80], r8d=G_DPI -> eax=count
    mov cl, REG_R8
    mov rdx, G_DPI
    call emit_mov_reg_data
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 80
    call emit_lea_rbp
    call emit_jmp_placeholder
    mov r12, rax
    mov r13d, dword [text_len]
    lea rsi, [uiext2_parse_parts_blob]
    mov rcx, uiext2_parse_parts_blob_end - uiext2_parse_parts_blob
    call emit_bytes
    mov rcx, r12
    call patch_rel32_here
    mov ecx, r13d
    call emit_call_text_off

    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    ; SendMessageW(hwnd, SB_SETPARTS=0x0404, count, &[rbp-80])
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x0404
    call emit_mov_reg_imm32
    mov cl, REG_R9
    mov edx, 80
    call emit_lea_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue
.skip_status_parts:

    ; ========================================================================
    ; 243. RT_STATUS_SET_PART(rcx=hwnd, rdx=part_idx, r8=utf8_str) — SB_SETTEXTW
    ; ========================================================================
    cmp byte [rt_used + RT_STATUS_SET_PART], 0
    je .skip_status_part
    mov rcx, RT_STATUS_SET_PART
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; hwnd
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; part_idx
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; utf8_str

    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; wtext

    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x040B             ; SB_SETTEXTW
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat

    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt
    call emit_epilogue
.skip_status_part:

    ; ========================================================================
    ; 244. RT_LVIEW_GET_CHECK(rcx=hwnd, rdx=row) -> rax = 0/1
    ; ========================================================================
    cmp byte [rt_used + RT_LVIEW_GET_CHECK], 0
    je .skip_lv_gchk
    mov rcx, RT_LVIEW_GET_CHECK
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    ; SendMessageW(hwnd, LVM_GETITEMSTATE=0x102C, row, LVIS_STATEIMAGEMASK=0xF000)
    mov cl, REG_R8
    mov dl, REG_RDX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 0x102C
    call emit_mov_reg_imm32
    mov cl, REG_R9
    mov edx, 0xF000
    call emit_mov_reg_imm32
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    ; checked iff (rax >> 12) == 2
    mov ax, 0xE8C1              ; shr eax, 12
    call emit_w
    mov al, 12
    call emit_b
    mov al, 0x83
    call emit_b
    mov ax, 0x02F8              ; cmp eax, 2
    call emit_w
    mov cl, CC_E
    call emit_setcc_rax
    call emit_epilogue
.skip_lv_gchk:

    ; ========================================================================
    ; 245. RT_LVIEW_SET_CHECK(rcx=hwnd, rdx=row, r8=bool_val)
    ; ========================================================================
    cmp byte [rt_used + RT_LVIEW_SET_CHECK], 0
    je .skip_lv_schk
    mov rcx, RT_LVIEW_SET_CHECK
    call set_rt_entry
    mov ecx, 0xA0               ; LVITEMW (88B) at [rbp-120]
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; hwnd
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; row
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; bool_val

    mov r12d, 120
.lsc_z:
    mov ecx, r12d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r12d, 8
    cmp r12d, 32
    jae .lsc_z

    ; stateMask (+16 => [rbp-104]) = 0xF000; state (+12 => [rbp-108]) = bool ? 0x2000 : 0x1000
    mov ecx, 104
    mov edx, 0xF000
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, REG_RDX
    mov edx, 0x1000
    call emit_mov_reg_imm32
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RDX
    mov edx, 0x2000
    call emit_mov_reg_imm32
    mov rcx, r12
    call patch_rel32_here
    ; mov [rbp-108], edx
    mov al, 0x89
    call emit_b
    mov ax, 0x9455              ; mov [rbp - 108], edx (89 55 94)
    call emit_w

    ; SendMessageW(hwnd, LVM_SETITEMSTATE=0x102B, row, &[rbp-120])
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x102B
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 120
    call emit_lea_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    call emit_epilogue
.skip_lv_schk:

    ; ========================================================================
    ; 246. RT_LIST_GET_SEL_ARR(rcx=hwnd) -> rax = Waml array of selected int indices
    ; ========================================================================
    cmp byte [rt_used + RT_LIST_GET_SEL_ARR], 0
    je .skip_list_sarr
    mov rcx, RT_LIST_GET_SEL_ARR
    call set_rt_entry
    mov ecx, 0x80
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; hwnd

    ; arr = RT_ARR_NEW() -> [rbp-16]
    mov rcx, RT_ARR_NEW
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; cnt = SendMessageW(hwnd, LB_GETSELCOUNT=0x0190, 0, 0)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x0190
    call emit_mov_reg_imm32
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    lea rsi, [blob_sxd_eax]
    mov rcx, blob_sxd_eax_end - blob_sxd_eax
    call emit_bytes
    call emit_test_rax_rax
    mov cl, CC_LE
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-24] = cnt

    ; Allocate int32[cnt] buffer on heap -> [rbp-32]
    mov al, 0x48
    call emit_b
    mov ax, 0xE0C1              ; shl rax, 2
    call emit_w
    mov al, 2
    call emit_b
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; buf

    ; SendMessageW(hwnd, LB_GETSELITEMS=0x0191, cnt, buf)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x0191
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat

    ; Loop i = 0..cnt-1 -> RT_ARR_PUSH(arr, buf[i], VAL_INT=0)
    mov ecx, 40
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov r14, [text_len]
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC839              ; cmp rax, rcx
    call emit_w
    mov cl, CC_GE
    call emit_jcc_placeholder
    mov r15, rax
    mov cl, REG_RDX
    mov edx, 32
    call emit_mov_reg_rbp
    ; movsxd rdx, dword [rdx + rax*4] -> 48 63 14 82
    mov eax, 0x82146348
    call emit_d
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, RT_ARR_PUSH
    call emit_call_rt
    ; inc qword [rbp-40] -> 48 FF 45 D8
    mov eax, 0xD845FF48
    call emit_d
    mov rcx, r14
    call emit_jmp_to
    mov rcx, r15
    call patch_rel32_here

    ; HeapFree(G_HEAP, 0, buf)
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, IMP_HeapFree
    call emit_call_iat

    mov rcx, r13
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_epilogue
.skip_list_sarr:

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; Lazy class name strings for new custom Win32 controls
uiext2_s_cls_panel    db 'WamlPanelClass', 0
uiext2_s_cls_drop     db 'WamlDropClass', 0
uiext2_s_cls_toggle   db 'WamlToggleClass', 0
