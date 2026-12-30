; ============================================================================
; Waml Compiler - Extended HTML-Aligned Win32 UI Runtime (Tier 1 & Tier 2)
; Grounded in:
;   - Debray et al. (TOPLAS 2000): Per-routine dead-code elimination — every
;     RT_* helper below is emitted ONLY when actually referenced by the app!
;   - Nielsen (1993): Indeterminate marquee progress feedback for >1s tasks
;   - Shneiderman (1992, 1998): Multi-column tables, hierarchical trees,
;     command links, toolbars, and direct-manipulation splitters
;   - Furnas & Bederson (CHI 1995): Scrollable viewports for large content
;   - Tufte (1983): Typographic hierarchy (<h1>-<h3>, bold, size, color, align)
; ============================================================================

; Pure PIC helper blob: split_tsv_next(rcx = ptr) -> rax = next ptr (0 if end)
; Replaces first '\t' (9) with 0 and returns pointer after it; returns 0 if none.
uiext_tsv_next_blob:
.lp:
    movzx eax, byte [rcx]
    test al, al
    jz .none
    cmp al, 9
    je .found
    inc rcx
    jmp .lp
.found:
    mov byte [rcx], 0
    lea rax, [rcx + 1]
    ret
.none:
    xor eax, eax
    ret
uiext_tsv_next_blob_end:

; Pure PIC helper blob: rgb_to_cr(ecx = 0x00RRGGBB) -> eax = 0x00BBGGRR
uiext_rgb_to_cr_blob:
    mov eax, ecx
    and eax, 0x00FF00           ; keep G
    mov edx, ecx
    shr edx, 16
    and edx, 0xFF               ; R -> low byte
    or eax, edx
    mov edx, ecx
    and edx, 0xFF
    shl edx, 16                 ; B -> high byte
    or eax, edx
    ret
uiext_rgb_to_cr_blob_end:

; Helper: emit_get_ctrl_hwnd_from_rbp(ecx = rbp_neg_off_idx) -> RAX = G_CTRL_TABLE[idx].hwnd
uiext_emit_load_hwnd:
    push rcx
    mov cl, REG_RDX
    mov rdx, G_CTRL_TABLE
    call emit_lea_data
    pop rdx                     ; rbp neg off
    mov cl, REG_RCX
    call emit_mov_reg_rbp
    mov eax, 0x05E1C148         ; shl rcx, 5
    call emit_d
    ; mov rax, [rdx + rcx] -> 48 8B 04 0A
    mov eax, 0x0A048B48
    call emit_d
    ret

; ----------------------------------------------------------------------------
; emit_ui_ext_runtime() : Debray tree-shaken emitter for RT_CTRL_SET_FONT..RT_UI_EXT_INIT
; ----------------------------------------------------------------------------
emit_ui_ext_runtime:
    push rbx
    push r12
    push r13
    push r14
    push r15

    ; ========================================================================
    ; 197. RT_CTRL_SET_FONT(rcx=ctrl_idx, rdx=style_flags)
    ; style_flags: b0 = bold (FW_BOLD=700 else 400), b8..15 = pt (0 => 9pt)
    ; ========================================================================
    cmp byte [rt_used + RT_CTRL_SET_FONT], 0
    je .skip_set_font
    mov rcx, RT_CTRL_SET_FONT
    call set_rt_entry
    mov ecx, 0x90
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = ctrl_idx
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-16] = style_flags

    ; pt = (style_flags >> 8) & 0xFF; if pt == 0 -> pt = 9
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xE8C1              ; shr eax, 8
    call emit_w
    mov al, 8
    call emit_b
    mov ax, 0xFF25              ; and eax, 0xFF -> 25 FF 00 00 00
    call emit_w
    xor al, al
    call emit_b
    xor ax, ax
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov edx, 9
    call emit_mov_reg_imm32
    mov rcx, r12
    call patch_rel32_here

    ; height = -MulDiv(pt, G_DPI, 72)
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, G_DPI
    call emit_mov_reg_data
    mov cl, REG_R8
    mov edx, 72
    call emit_mov_reg_imm32
    mov rcx, IMP_MulDiv
    call emit_call_iat
    mov al, 0xF7
    call emit_b
    mov al, 0xD8                ; neg eax
    call emit_b
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-24] = height

    ; weight = (style_flags & 1) ? 700 : 400
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0xA8
    call emit_b
    mov al, 1                   ; test al, 1
    call emit_b
    mov cl, REG_RDX
    mov edx, 400
    call emit_mov_reg_imm32
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RDX
    mov edx, 700
    call emit_mov_reg_imm32
    mov rcx, r12
    call patch_rel32_here
    mov ecx, 32
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-32] = weight

    ; CreateFontA(height, 0, 0, 0, weight, 0, 0, 0, 1, 0, 0, 5, 0, "Segoe UI")
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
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
    mov edx, 32
    call emit_mov_reg_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg       ; weight
    mov ecx, 0x28
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x30
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x38
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x40
    mov edx, 1                  ; DEFAULT_CHARSET
    call emit_mov_rsp_imm32
    mov ecx, 0x48
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x50
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x58
    mov edx, 5                  ; CLEARTYPE_QUALITY
    call emit_mov_rsp_imm32
    mov ecx, 0x60
    xor edx, edx
    call emit_mov_rsp_imm32
    mov cl, REG_RAX
    mov rdx, [off_s_segoe]
    call emit_lea_rdata
    mov ecx, 0x68
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov rcx, IMP_CreateFontA
    call emit_call_iat
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-40] = hFont

    ; Persist HFONT & style_flags in G_CTRL_FONTS[ctrl_idx] (freeing previous HFONT to avoid GDI leak on DPI changes!)
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, G_CTRL_FONTS
    call emit_lea_data
    mov eax, 0x04E0C148         ; shl rax, 4 (16 bytes per entry)
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xC201              ; add rdx, rax
    call emit_w
    mov ecx, 48
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-48] = &G_CTRL_FONTS[idx]
    ; oldHFont = [rdx]; if oldHFont != 0 -> DeleteObject(oldHFont)
    mov al, 0x48
    call emit_b
    mov ax, 0x028B              ; mov rax, [rdx]
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_DeleteObject
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here
    ; Store new HFONT at [entry+0] and style_flags at [entry+8]
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x0289              ; mov [rdx], rax
    call emit_w
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x89
    call emit_b
    mov ax, 0x0842              ; mov [rdx+8], eax
    call emit_w

    ; SendMessageW(hwnd, WM_SETFONT=0x30, hFont, 1)
    mov ecx, 8
    call uiext_emit_load_hwnd
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 0x30
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 1
    call emit_mov_reg_imm32
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    call emit_epilogue
.skip_set_font:

    ; ========================================================================
    ; 198. RT_CTRL_SET_STYLE_OR(rcx=ctrl_idx, rdx=extra_style_bits)
    ; ========================================================================
    mov al, [rt_used + RT_CTRL_SET_STYLE_OR]
    or al, [rt_used + RT_NUM_BUDDY_INIT]
    test al, al
    jz .skip_set_style
    mov rcx, RT_CTRL_SET_STYLE_OR
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg

    mov ecx, 8
    call uiext_emit_load_hwnd
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-24] = hwnd

    ; cur = GetWindowLongPtrW(hwnd, GWL_STYLE = -16)
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, -16
    call emit_mov_reg_imm64
    mov rcx, IMP_GetWindowLongPtrW
    call emit_call_iat
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp
    ; or r8, rax -> 49 09 C0
    mov al, 0x49
    call emit_b
    mov ax, 0xC009
    call emit_w
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, -16
    call emit_mov_reg_imm64
    mov rcx, IMP_SetWindowLongPtrW
    call emit_call_iat
    ; SetWindowPos(hwnd, 0, 0, 0, 0, 0, 0x27)
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x30
    mov edx, 0x27               ; SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_FRAMECHANGED
    call emit_mov_rsp_imm32
    mov rcx, IMP_SetWindowPos
    call emit_call_iat
    call emit_epilogue
.skip_set_style:

    ; ========================================================================
    ; 199. RT_PROG_MARQUEE(rcx=ctrl_idx, rdx=enable_bool)
    ; Toggles PBS_MARQUEE (0x08) and sends PBM_SETMARQUEE (0x040A)
    ; ========================================================================
    cmp byte [rt_used + RT_PROG_MARQUEE], 0
    je .skip_marquee
    mov rcx, RT_PROG_MARQUEE
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg

    mov ecx, 8
    call uiext_emit_load_hwnd
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-24] = hwnd

    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, -16
    call emit_mov_reg_imm64
    mov rcx, IMP_GetWindowLongPtrW
    call emit_call_iat
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    ; enable: or r8, 8 (49 83 C8 08)
    mov eax, 0x08C88349
    call emit_d
    call emit_jmp_placeholder
    mov r13, rax
    mov rcx, r12
    call patch_rel32_here
    ; disable: and r8, -9 (49 83 E0 F7)
    mov eax, 0xF7E08349
    call emit_d
    mov rcx, r13
    call patch_rel32_here

    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, -16
    call emit_mov_reg_imm64
    mov rcx, IMP_SetWindowLongPtrW
    call emit_call_iat

    ; SendMessageW(hwnd, PBM_SETMARQUEE=0x040A, enable!=0 ? 1 : 0, 30)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_setcc_rax
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x040A
    call emit_mov_reg_imm32
    mov cl, REG_R9
    mov edx, 30
    call emit_mov_reg_imm32
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    call emit_epilogue
.skip_marquee:

    ; ========================================================================
    ; 200. RT_LVIEW_ADD_COL(rcx=hwnd, rdx=col_idx, r8=title_utf8, r9=width_px)
    ; ========================================================================
    cmp byte [rt_used + RT_LVIEW_ADD_COL], 0
    je .skip_lv_col
    mov rcx, RT_LVIEW_ADD_COL
    call set_rt_entry
    mov ecx, 0xA0
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = hwnd
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-16] = col_idx
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; [rbp-24] = title_utf8
    mov ecx, 32
    mov dl, REG_R9
    call emit_mov_rbp_reg       ; [rbp-32] = width_px

    ; If col_idx < 0 (dynamic script tbl.addColumn): check G_SPLIT_INFO[ctrl_idx]+12 bit 0;
    ; if 0 -> mark bit 0 and set col_idx=0 (deletes default "Items"); else query HDM_GETITEMCOUNT!
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    mov r12, rax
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
    mov eax, 0x04E0C148         ; shl rax, 4
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xC201              ; add rdx, rax
    call emit_w
    ; test byte [rdx+12], 1 -> F6 42 0C 01
    mov eax, 0x010C42F6
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    ; First custom column: set flag=1, col_idx=0
    mov eax, 0x010C42C7
    call emit_d
    xor al, al
    call emit_b
    xor ax, ax
    call emit_w
    mov ecx, 16
    xor edx, edx
    call emit_mov_rbp_q_imm
    call emit_jmp_placeholder
    push rax
    mov rcx, [rsp + 8]
    call patch_rel32_here
    ; Subsequent column: hdr = SendMessageW(hwnd, LVM_GETHEADER=0x101F, 0, 0); n = SendMessageW(hdr, HDM_GETITEMCOUNT=0x1200, 0, 0)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x101F
    call emit_mov_reg_imm32
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 0x1200
    call emit_mov_reg_imm32
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    pop rcx
    call patch_rel32_here
    add rsp, 8
    mov rcx, r12
    call patch_rel32_here

    ; If col_idx == 0: mark custom_cols bit 0, set LVS_EX_FULLROWSELECT|LVS_EX_GRIDLINES (0x21) and delete default col 0
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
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
    mov eax, 0x010C42C7
    call emit_d
    xor al, al
    call emit_b
    xor ax, ax
    call emit_w
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x1036             ; LVM_SETEXTENDEDLISTVIEWSTYLE
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 0x21               ; LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT
    call emit_mov_reg_imm32
    mov cl, REG_R9
    mov edx, 0x21
    call emit_mov_reg_imm32
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x101C             ; LVM_DELETECOLUMN
    call emit_mov_reg_imm32
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here

    ; Default width to 120 if width_px <= 0, then scale by DPI
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_G
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov edx, 120
    call emit_mov_reg_imm32
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-32] = scaled width

    ; wide_title = RT_UTF8_TO_WIDE(title_utf8) -> [rbp-40]
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Build LVCOLUMNW (48 bytes) at [rbp-104 .. rbp-57]
    mov ecx, 104
    mov edx, 7                  ; LVCF_FMT | LVCF_WIDTH | LVCF_TEXT
    call emit_mov_rbp_d_imm
    mov ecx, 100
    xor edx, edx                ; LVCFMT_LEFT
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov ecx, 96
    mov dl, REG_RAX
    call emit_mov_rbp_d_reg
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    mov ecx, 88                 ; +16: pszText
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 80
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov ecx, 72
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov ecx, 64
    xor edx, edx
    call emit_mov_rbp_q_imm

    ; SendMessageW(hwnd, LVM_INSERTCOLUMNW=0x1061, col_idx, &lvc)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x1061
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 104
    call emit_lea_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 48
    call emit_mov_reg_rbp
    call emit_epilogue
.skip_lv_col:

    ; ========================================================================
    ; 203. RT_LVIEW_SET_CELL(rcx=hwnd, rdx=row, r8=col, r9=text_utf8)
    ; (Emitted if RT_LVIEW_SET_CELL, RT_LVIEW_ADD_ROW, or RT_LVIEW_ADD_ROW_TSV used)
    ; ========================================================================
    mov al, [rt_used + RT_LVIEW_SET_CELL]
    or al, [rt_used + RT_LVIEW_ADD_ROW]
    or al, [rt_used + RT_LVIEW_ADD_ROW_TSV]
    test al, al
    jz .skip_lv_setcell
    mov rcx, RT_LVIEW_SET_CELL
    call set_rt_entry
    mov ecx, 0xA0
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = hwnd
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-16] = row
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; [rbp-24] = col
    mov ecx, 32
    mov dl, REG_R9
    call emit_mov_rbp_reg       ; [rbp-32] = text_utf8

    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-40] = wide_txt

    ; Zero LVITEMW (64 bytes) at [rbp-112 .. rbp-49]
    mov r12d, 112
.lvsc_z:
    mov ecx, r12d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r12d, 8
    cmp r12d, 48
    ja .lvsc_z
    mov ecx, 112
    mov edx, 1                  ; LVIF_TEXT
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ecx, 108                ; +4: iItem
    mov dl, REG_RAX
    call emit_mov_rbp_d_reg
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov ecx, 104                ; +8: iSubItem
    mov dl, REG_RAX
    call emit_mov_rbp_d_reg
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    mov ecx, 88                 ; +24: pszText
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; SendMessageW(hwnd, LVM_SETITEMTEXTW=0x1074, row, &lvi)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x1074
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 112
    call emit_lea_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat

    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt
    call emit_epilogue
.skip_lv_setcell:

    ; ========================================================================
    ; 201. RT_LVIEW_ADD_ROW(rcx=hwnd, rdx=arr_ptr) -> rax = row_idx
    ; ========================================================================
    cmp byte [rt_used + RT_LVIEW_ADD_ROW], 0
    je .skip_lv_addrow
    mov rcx, RT_LVIEW_ADD_ROW
    call set_rt_entry
    mov ecx, 0x70
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = hwnd
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-16] = arr_ptr

    mov cl, REG_RAX
    mov dl, REG_RDX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    ; count = [arr_ptr] -> [rbp-24]
    mov al, 0x48
    call emit_b
    mov ax, 0x008B              ; mov rax, [rax]
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_LE
    call emit_jcc_placeholder
    mov r13, rax
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Loop i = [rbp-32] = 0 .. count - 1
    mov ecx, 32
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov ecx, 40
    mov edx, -1
    call emit_mov_rbp_q_imm     ; [rbp-40] = row_idx

    mov r14, [text_len]
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    call emit_cmp_rcx_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    mov r15, rax

    ; val = arr.data[i], tag = arr.tags[i]
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov eax, 0x10508B48         ; mov rdx, [rax+16] (data)
    call emit_d
    ; mov r8, [rdx + rcx*8] -> 4C 8B 04 CA
    mov eax, 0xCA048B4C
    call emit_d
    mov ecx, 48
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; [rbp-48] = cell val (raw)
    ; Check tag == 1 (int) -> convert via RT_ITOA
    mov eax, 0x18508B48         ; mov rdx, [rax+24] (tags)
    call emit_d
    ; movzx eax, byte [rdx + rcx] -> 0F B6 04 0A
    mov eax, 0x0A04B60F
    call emit_d
    mov al, 0x3C
    call emit_b
    mov al, 1                   ; cmp al, 1 (int tag)
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, RT_ITOA
    call emit_call_rt
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    pop rcx
    call patch_rel32_here

    ; If i == 0: row_idx = RT_LVIEW_ADD(hwnd, str); else RT_LVIEW_SET_CELL(hwnd, row_idx, i, str)
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, RT_LVIEW_ADD
    call emit_call_rt
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    call emit_jmp_placeholder
    push rax
    mov rcx, [rsp + 8]
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 32
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, RT_LVIEW_SET_CELL
    call emit_call_rt
    pop rcx
    call patch_rel32_here
    add rsp, 8

    ; i++
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r14
    call emit_jmp_to

    mov rcx, r15
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    call emit_epilogue

    mov rcx, r12
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, -1
    call emit_mov_reg_imm64
    call emit_epilogue
.skip_lv_addrow:

    ; ========================================================================
    ; 202. RT_LVIEW_ADD_ROW_TSV(rcx=hwnd, rdx=tsv_utf8) -> rax = row_idx
    ; Splits "c0\tc1\tc2" in-place on a heap copy and populates row cells
    ; ========================================================================
    cmp byte [rt_used + RT_LVIEW_ADD_ROW_TSV], 0
    je .skip_lv_tsv
    mov rcx, RT_LVIEW_ADD_ROW_TSV
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = hwnd
    mov cl, REG_RCX
    mov dl, REG_RDX
    call emit_mov_reg_reg
    mov rcx, RT_STR_DUP
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-16] = dup_base (to free)
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-24] = cur_ptr
    mov ecx, 32
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-32] = col_idx = 0
    mov ecx, 40
    mov edx, -1
    call emit_mov_rbp_q_imm     ; [rbp-40] = row_idx

    mov r14, [text_len]         ; loop start
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r15, rax

    ; Inline call to uiext_tsv_next_blob(rcx = cur_ptr) -> rax = next_ptr ([rbp-48])
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    lea rsi, [uiext_tsv_next_blob]
    mov rcx, uiext_tsv_next_blob_end - uiext_tsv_next_blob
    mov al, 0xE8
    call emit_b
    mov eax, 5
    call emit_d
    mov al, 0xE9
    call emit_b
    mov eax, ecx
    call emit_d
    call emit_bytes
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-48] = next_ptr

    ; If col_idx == 0: row_idx = RT_LVIEW_ADD(hwnd, cur_ptr); else RT_LVIEW_SET_CELL
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_LVIEW_ADD
    call emit_call_rt
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    call emit_jmp_placeholder
    mov r13, rax
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 32
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_LVIEW_SET_CELL
    call emit_call_rt
    mov rcx, r13
    call patch_rel32_here

    ; cur_ptr = next_ptr; col_idx++
    mov cl, REG_RAX
    mov edx, 48
    call emit_mov_reg_rbp
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r14
    call emit_jmp_to

    mov rcx, r15
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    call emit_epilogue
.skip_lv_tsv:

    ; ========================================================================
    ; 204. RT_LVIEW_GET_CELL(rcx=hwnd, rdx=row, r8=col) -> rax = utf8 scratch
    ; ========================================================================
    cmp byte [rt_used + RT_LVIEW_GET_CELL], 0
    je .skip_lv_getcell
    mov rcx, RT_LVIEW_GET_CELL
    call set_rt_entry
    mov ecx, 0xA0
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = hwnd
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-16] = row
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; [rbp-24] = col

    ; wbuf = HeapAlloc(G_HEAP, 8, 2048) -> [rbp-32]
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 2048
    call emit_mov_reg_imm32
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Zero LVITEMW (64 bytes) at [rbp-112 .. rbp-49]
    mov r12d, 112
.lvgc_z:
    mov ecx, r12d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r12d, 8
    cmp r12d, 48
    ja .lvgc_z
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov ecx, 104                ; +8: iSubItem
    mov dl, REG_RAX
    call emit_mov_rbp_d_reg
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov ecx, 88                 ; +24: pszText
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 80                 ; +32: cchTextMax
    mov edx, 1023
    call emit_mov_rbp_d_imm

    ; SendMessageW(hwnd, LVM_GETITEMTEXTW=0x1073, row, &lvi)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x1073
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 112
    call emit_lea_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat

    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_TO_UTF8
    call emit_call_rt
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    call emit_epilogue
.skip_lv_getcell:

    ; ========================================================================
    ; 205. RT_TAB_SYNC_PANELS(rcx=tabs_ctrl_idx)
    ; Shows child controls on active tab page and hides all other tab pages
    ; ========================================================================
    cmp dword [has_tab_panels], 0
    je .skip_tab_sync
    mov rcx, RT_TAB_SYNC_PANELS
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = tabs_ctrl_idx

    ; sel = SendMessageW(tab_hwnd, TCM_GETCURSEL=0x130B, 0, 0) -> [rbp-16]
    mov ecx, 8
    call uiext_emit_load_hwnd
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 0x130B
    call emit_mov_reg_imm32
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-16] = active_page

    ; Loop i = [rbp-24] = 0 .. G_NUM_CTRLS - 1
    mov ecx, 24
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov r14, [text_len]
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    mov rdx, G_NUM_CTRLS
    call emit_mov_reg_data
    call emit_cmp_rcx_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    mov r15, rax

    ; Read G_CTRL_TAB_INFO[i]: [0]=owner_plus_1, [4]=page_idx
    mov cl, REG_RDX
    mov rdx, G_CTRL_TAB_INFO
    call emit_lea_data
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    ; mov eax, [rdx + rcx*8] -> 8B 04 CA
    mov al, 0x8B
    call emit_b
    mov ax, 0xCA04
    call emit_w
    ; compare eax with tabs_ctrl_idx + 1
    mov cl, REG_R8
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x49
    call emit_b
    mov ax, 0xC0FF              ; inc r8
    call emit_w
    ; cmp eax, r8d -> 44 39 C0
    mov al, 0x44
    call emit_b
    mov ax, 0xC039
    call emit_w
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax

    ; Match! Check page == active_page -> SW_SHOW (5) else SW_HIDE (0)
    ; mov eax, [rdx + rcx*8 + 4] -> 8B 44 CA 04
    mov eax, 0x04CA448B
    call emit_d
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x44
    call emit_b
    mov ax, 0xC039              ; cmp eax, r8d
    call emit_w
    mov cl, REG_RDX
    xor rdx, rdx                ; SW_HIDE = 0
    call emit_mov_reg_imm64
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RDX
    mov edx, 5                  ; SW_SHOW = 5
    call emit_mov_reg_imm32
    mov rcx, r13
    call patch_rel32_here
    mov ecx, 32
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-32] = nCmdShow

    mov ecx, 24
    call uiext_emit_load_hwnd
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, IMP_ShowWindow
    call emit_call_iat

    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r14
    call emit_jmp_to

    mov rcx, r15
    call patch_rel32_here
    call emit_epilogue
.skip_tab_sync:

    ; ========================================================================
    ; 206. RT_TREE_ADD_CHILD(rcx=hwnd, rdx=hParent, r8=text_utf8) -> rax = HTREEITEM
    ; ========================================================================
    cmp byte [rt_used + RT_TREE_ADD_CHILD], 0
    je .skip_tree_child
    mov rcx, RT_TREE_ADD_CHILD
    call set_rt_entry
    mov ecx, 0xB0
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = hwnd
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-16] = hParent
    mov cl, REG_RCX
    mov dl, REG_R8
    call emit_mov_reg_reg
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-24] = wide_txt

    ; Zero TVINSERTSTRUCTW (80 bytes) at [rbp-112 .. rbp-33]
    mov r12d, 112
.tc_z:
    mov ecx, r12d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r12d, 8
    cmp r12d, 32
    ja .tc_z

    ; hParent = [rbp-16] (if 0 -> TVI_ROOT = -65536)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov rdx, -65536
    call emit_mov_reg_imm64
    mov rcx, r12
    call patch_rel32_here
    mov ecx, 112                ; +0: hParent
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov rdx, -65534             ; TVI_LAST
    call emit_mov_reg_imm64
    mov ecx, 104                ; +8: hInsertAfter
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 96                 ; +16: item.mask = TVIF_TEXT (1)
    mov edx, 1
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov ecx, 72                 ; +40: item.pszText
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x1132             ; TVM_INSERTITEMW
    call emit_mov_reg_imm32
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 112
    call emit_lea_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    call emit_epilogue
.skip_tree_child:

    ; ========================================================================
    ; 207. RT_TREE_EXPAND(rcx=hwnd, rdx=hItem) -> TVM_EXPAND(TVE_EXPAND=2, hItem)
    ; ========================================================================
    cmp byte [rt_used + RT_TREE_EXPAND], 0
    je .skip_tree_exp
    mov rcx, RT_TREE_EXPAND
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov cl, REG_R9
    mov dl, REG_RDX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 0x1102             ; TVM_EXPAND
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 2                  ; TVE_EXPAND
    call emit_mov_reg_imm32
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    call emit_epilogue
.skip_tree_exp:

    ; ========================================================================
    ; 208. RT_RICHEDIT_INIT() — lazy LoadLibraryA("msftedit.dll")
    ; ========================================================================
    cmp dword [has_richedit], 0
    je .skip_richedit
    lea rsi, [uiext_s_msftedit]
    call rdata_add_zstr
    mov [off_s_msftedit], rax

    mov rcx, RT_RICHEDIT_INIT
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov cl, REG_RAX
    mov rdx, G_RICHEDIT_DLL
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov rdx, [off_s_msftedit]
    call emit_lea_rdata
    mov rcx, IMP_LoadLibraryA
    call emit_call_iat
    mov rcx, G_RICHEDIT_DLL
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 209. RT_RICHEDIT_APPEND(rcx=hwnd, rdx=text_utf8, r8=rgb_or_neg1)
    ; ========================================================================
    cmp byte [rt_used + RT_RICHEDIT_APPEND], 0
    je .skip_re_append
    mov rcx, RT_RICHEDIT_APPEND
    call set_rt_entry
    mov ecx, 0xB0
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = hwnd
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-16] = text_utf8
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; [rbp-24] = rgb (-1 = default)

    ; Move caret to end: SendMessageW(hwnd, EM_SETSEL=0xB1, -1, -1)
    mov cl, REG_RDX
    mov edx, 0x00B1
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov rdx, -1
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov rdx, -1
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat

    ; If rgb >= 0: set CHARFORMATW color via EM_SETCHARFORMAT (0x0444)
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_L
    call emit_jcc_placeholder
    mov r12, rax

    ; Zero 96 bytes at [rbp-128 .. rbp-33] (sizeof CHARFORMATW = 92)
    mov r13d, 128
.re_cf_z:
    mov ecx, r13d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r13d, 8
    cmp r13d, 32
    ja .re_cf_z
    mov ecx, 128                ; +0: cbSize = 92
    mov edx, 92
    call emit_mov_rbp_d_imm
    mov ecx, 124                ; +4: dwMask = CFM_COLOR (0x40000000)
    mov edx, 0x40000000
    call emit_mov_rbp_d_imm
    ; Convert rgb -> COLORREF via uiext_rgb_to_cr_blob
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    lea rsi, [uiext_rgb_to_cr_blob]
    mov rcx, uiext_rgb_to_cr_blob_end - uiext_rgb_to_cr_blob
    mov al, 0xE8
    call emit_b
    mov eax, 5
    call emit_d
    mov al, 0xE9
    call emit_b
    mov eax, ecx
    call emit_d
    call emit_bytes
    mov ecx, 108                ; +20: crTextColor
    mov dl, REG_RAX
    call emit_mov_rbp_d_reg

    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x0444             ; EM_SETCHARFORMAT
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 1                  ; SCF_SELECTION
    call emit_mov_reg_imm32
    mov cl, REG_R9
    mov edx, 128
    call emit_lea_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here

    ; Convert text_utf8 -> wide and EM_REPLACESEL (0x00C2)
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x00C2             ; EM_REPLACESEL
    call emit_mov_reg_imm32
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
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
.skip_re_append:
.skip_richedit:

    ; ========================================================================
    ; 210. RT_TOOLBAR_ADD_BTN(rcx=hwnd, rdx=cmd_id, r8=text_utf8, r9=is_sep)
    ; ========================================================================
    cmp dword [has_toolbar], 0
    je .skip_toolbar
    mov rcx, RT_TOOLBAR_ADD_BTN
    call set_rt_entry
    mov ecx, 0x90
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = hwnd
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-16] = cmd_id
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; [rbp-24] = text_utf8
    mov ecx, 32
    mov dl, REG_R9
    call emit_mov_rbp_reg       ; [rbp-32] = is_sep

    ; Zero TBBUTTON (32 bytes) at [rbp-72 .. rbp-41]
    mov ecx, 72
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov ecx, 64
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov ecx, 56
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov ecx, 48
    xor edx, edx
    call emit_mov_rbp_q_imm

    mov ecx, 72                 ; +0: iBitmap = I_IMAGENONE (-2)
    mov edx, -2
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ecx, 68                 ; +4: idCommand
    mov dl, REG_RAX
    call emit_mov_rbp_d_reg

    ; If is_sep != 0: fsState=0, fsStyle=BTNS_SEP(1), iString=0
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, 64                 ; +8: fsState=0, fsStyle=1 (0x0100)
    mov edx, 0x00000100
    call emit_mov_rbp_d_imm
    call emit_jmp_placeholder
    mov r13, rax

    ; Normal button: fsState=TBSTATE_ENABLED(4), fsStyle=BTNS_AUTOSIZE(0x10) => 0x1004
    mov rcx, r12
    call patch_rel32_here
    mov ecx, 64
    mov edx, 0x00001004
    call emit_mov_rbp_d_imm
    ; Convert text to double-NUL-terminated UTF-16LE for TB_ADDSTRINGW (0x044D)
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_lstrlenA
    call emit_call_iat
    ; bytes = (len + 2) * 2
    mov eax, 0x02C08348         ; add rax, 2
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xE0D1              ; shl rax, 1
    call emit_w
    mov ecx, 88
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 8                  ; HEAP_ZERO_MEMORY (guarantees double NUL!)
    call emit_mov_reg_imm32
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 96
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-96] = dblnul_wbuf
    ; MultiByteToWideChar(CP_UTF8=65001, 0, text_utf8, -1, dblnul_wbuf, maxchars)
    mov cl, REG_RCX
    mov edx, 65001
    call emit_mov_reg_imm32
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov rdx, -1
    call emit_mov_reg_imm64
    mov cl, REG_RAX
    mov edx, 96
    call emit_mov_reg_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 88
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xE8D1              ; shr rax, 1 (wchar count)
    call emit_w
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov rcx, IMP_MultiByteToWideChar
    call emit_call_iat
    ; str_idx = SendMessageW(hwnd, TB_ADDSTRINGW=0x044D, 0, dblnul_wbuf)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x044D
    call emit_mov_reg_imm32
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 96
    call emit_mov_reg_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov ecx, 48                 ; +24: TBBUTTON.iString = str_idx
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    ; Free dblnul_wbuf
    mov cl, REG_RCX
    mov edx, 96
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt

    mov rcx, r13
    call patch_rel32_here

    ; SendMessageW(hwnd, TB_ADDBUTTONSW=0x0444, 1, &tbb)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x0444
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 1
    call emit_mov_reg_imm32
    mov cl, REG_R9
    mov edx, 72
    call emit_lea_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    ; SendMessageW(hwnd, TB_AUTOSIZE=0x0421, 0, 0)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x0421
    call emit_mov_reg_imm32
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    call emit_epilogue
.skip_toolbar:

    ; ========================================================================
    ; 211. RT_SPLITBTN_DROPDOWN(rcx=ctrl_idx) — popup menu for <splitbutton>
    ; ========================================================================
    cmp dword [has_splitbtn], 0
    je .skip_splitbtn
    mov rcx, RT_SPLITBTN_DROPDOWN
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov cl, REG_RDX
    mov rdx, G_SPLITBTN_MENUS
    call emit_lea_data
    ; mov rax, [rdx + rcx*8] -> 48 8B 04 CA
    mov eax, 0xCA048B48
    call emit_d
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-8] = hMenu

    mov cl, REG_RCX
    mov edx, 24
    call emit_lea_rbp           ; &pt ([rbp-24]=x, [rbp-20]=y)
    mov rcx, IMP_GetCursorPos
    call emit_call_iat
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov rcx, IMP_SetForegroundWindow
    call emit_call_iat
    mov cl, REG_RAX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ecx, 0x28
    xor edx, edx
    call emit_mov_rsp_imm32
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    xor rdx, rdx                ; TPM_LEFTALIGN | TPM_TOPALIGN
    call emit_mov_reg_imm64
    ; mov r8d, [rbp-24] (44 8B 45 E8); mov r9d, [rbp-20] (44 8B 4D EC)
    mov eax, 0xE8458B44
    call emit_d
    mov eax, 0xEC4D8B44
    call emit_d
    mov rcx, IMP_TrackPopupMenuEx
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue
.skip_splitbtn:

    ; ========================================================================
    ; 212 & 213. RT_SCROLL_WNDPROC & RT_SPLIT_WNDPROC (only when used!)
    ; ========================================================================
    cmp dword [has_ui_ext_cls], 0
    je .skip_ui_ext_wprocs

    ; --- 212. RT_SCROLL_WNDPROC(rcx=hwnd, edx=msg, r8=wp, r9=lp) ---
    mov rcx, RT_SCROLL_WNDPROC
    call set_rt_entry
    mov ecx, 0x80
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

    ; Forward WM_COMMAND(0x111), WM_NOTIFY(0x4E), WM_HSCROLL(0x114), WM_CTLCOLOR*(0x133..0x138) to G_HWND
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
    ; Check 0x0133 <= eax <= 0x0138
    mov al, 0x2D                ; sub eax, 0x0133
    call emit_b
    mov eax, 0x0133
    call emit_d
    mov al, 0x83
    call emit_b
    mov ax, 0x05F8              ; cmp eax, 5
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

    ; Handle WM_VSCROLL (0x0115) & WM_MOUSEWHEEL (0x020A)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x0115
    call emit_d
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov al, 0x3D
    call emit_b
    mov eax, 0x020A
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov rcx, r12
    call patch_rel32_here

    ; Load ctrl_idx = GetWindowLongPtrW(hwnd, GWLP_ID=-12) - 1000 -> [rbp-40]
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, -12
    call emit_mov_reg_imm64
    mov rcx, IMP_GetWindowLongPtrW
    call emit_call_iat
    mov ax, 0x2D48              ; sub rax, 1000
    call emit_w
    mov eax, 1000
    call emit_d
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    ; entry = G_SPLIT_INFO + ctrl_idx*16 -> [rbp-48]; [entry+0]=cur_pos, [entry+4]=max_scroll
    mov cl, REG_RDX
    mov rdx, G_SPLIT_INFO
    call emit_lea_data
    mov eax, 0x04E0C148         ; shl rax, 4
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xC201              ; add rdx, rax
    call emit_w
    mov ecx, 48
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    ; old_pos = [rdx+0] -> [rbp-56], new_pos = old_pos -> [rbp-64]
    mov eax, 0x00426348         ; movsxd rax, dword [rdx+0]
    call emit_d
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Distinguish WM_MOUSEWHEEL vs WM_VSCROLL
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x020A
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r14, rax
    ; WM_MOUSEWHEEL: delta = (signed short)(wp >> 16); if delta > 0 sub 36 else add 36
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov ax, 0xF8C1              ; sar eax, 16
    call emit_w
    mov al, 16
    call emit_b
    call emit_test_rax_rax
    mov cl, CC_LE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    mov eax, 0x24E88348         ; sub rax, 36
    call emit_d
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    call emit_jmp_placeholder
    push rax
    mov rcx, [rsp + 8]
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    mov eax, 0x24C08348         ; add rax, 36
    call emit_d
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    pop rcx
    call patch_rel32_here
    add rsp, 8
    call emit_jmp_placeholder
    mov r15, rax

    ; WM_VSCROLL: code = LOWORD(wp)
    mov rcx, r14
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x0F
    call emit_b
    mov ax, 0xC0B7              ; movzx eax, ax
    call emit_w
    ; 0=LINEUP(-24), 1=LINEDOWN(+24), 2=PAGEUP(-100), 3=PAGEDOWN(+100), 4/5=THUMB(HIWORD(wp))
    mov cl, REG_RCX
    mov edx, 64
    call emit_mov_reg_rbp       ; rcx = new_pos
    ; Check 0..5 cleanly
    mov al, 0x83
    call emit_b
    mov ax, 0x00F8
    call emit_w
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov eax, 0x18E98348         ; sub rcx, 24
    call emit_d
    mov rcx, r12
    call patch_rel32_here
    ; code == 1: +24
    mov al, 0x83
    call emit_b
    mov ax, 0x01F8
    call emit_w
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov eax, 0x18C18348         ; add rcx, 24
    call emit_d
    mov rcx, r12
    call patch_rel32_here
    ; code == 2: -100
    mov al, 0x83
    call emit_b
    mov ax, 0x02F8
    call emit_w
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov eax, 0x64E98348         ; sub rcx, 100
    call emit_d
    mov rcx, r12
    call patch_rel32_here
    ; code == 3: +100
    mov al, 0x83
    call emit_b
    mov ax, 0x03F8
    call emit_w
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov eax, 0x64C18348         ; add rcx, 100
    call emit_d
    mov rcx, r12
    call patch_rel32_here
    ; code == 4 or 5: thumb pos = HIWORD(wp)
    mov al, 0x83
    call emit_b
    mov ax, 0x04F8
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov al, 0x83
    call emit_b
    mov ax, 0x05F8
    call emit_w
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    pop rcx
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov ax, 0xE9C1              ; shr ecx, 16
    call emit_w
    mov al, 16
    call emit_b
    mov rcx, r12
    call patch_rel32_here
    mov ecx, 64
    mov dl, REG_RCX
    call emit_mov_rbp_reg

    mov rcx, r15
    call patch_rel32_here

    ; Clamp new_pos ([rbp-64]) to [0, max_scroll ([entry+4])]
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp
    mov eax, 0x044A6348         ; movsxd rcx, dword [rdx+4] (max_scroll)
    call emit_d
    ; cmp rax, rcx -> 48 39 C8; jle ok
    mov al, 0x48
    call emit_b
    mov ax, 0xC839
    call emit_w
    mov cl, CC_LE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    mov rcx, r12
    call patch_rel32_here
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Store new_pos into [entry+0], call SetScrollPos & ScrollWindowEx(hwnd, 0, old-new, 0, 0, 0, 0, 7)
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp
    mov al, 0x89
    call emit_b
    mov al, 0x02                ; mov [rdx], eax
    call emit_b
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 1                  ; SB_VERT
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 64
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 1
    call emit_mov_reg_imm32
    mov rcx, IMP_SetScrollPos
    call emit_call_iat
    ; dy = old_pos - new_pos
    mov cl, REG_R8
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    mov al, 0x49
    call emit_b
    mov ax, 0xC029              ; sub r8, rax
    call emit_w
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x30
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x38
    mov edx, 7                  ; SW_SCROLLCHILDREN | SW_INVALIDATE | SW_ERASE
    call emit_mov_rsp_imm32
    mov rcx, IMP_ScrollWindowEx
    call emit_call_iat
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue

    mov rcx, r13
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

    ; --- 213. RT_SPLIT_WNDPROC(rcx=hwnd, edx=msg, r8=wp, r9=lp) ---
    mov rcx, RT_SPLIT_WNDPROC
    call set_rt_entry
    mov ecx, 0xB0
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

    ; Forward WM_COMMAND / WM_NOTIFY / WM_HSCROLL / WM_CTLCOLOR* to G_HWND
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

    ; WM_LBUTTONDOWN (0x0201): start drag + SetCapture
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x0201
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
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
    ; mov dword [rdx+12], 1 -> C7 42 0C 01 00 00 00
    mov eax, 0x010C42C7
    call emit_d
    xor al, al
    call emit_b
    xor ax, ax
    call emit_w
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, IMP_SetCapture
    call emit_call_iat
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; WM_LBUTTONUP (0x0202): stop drag + ReleaseCapture
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x0202
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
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
    mov eax, 0x000C42C7
    call emit_d
    xor al, al
    call emit_b
    xor ax, ax
    call emit_w
    mov rcx, IMP_ReleaseCapture
    call emit_call_iat
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; WM_MOUSEMOVE (0x0200): live resize pane0 & pane1 if dragging
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x0200
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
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
    mov ecx, 40
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-40] = entry
    ; check [entry+12] != 0
    mov al, 0x8B
    call emit_b
    mov ax, 0x0C42
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax

    ; GetClientRect(hwnd, &[rbp-64]) -> clientW=[rbp-56], clientH=[rbp-52]
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 64
    call emit_lea_rbp
    mov rcx, IMP_GetClientRect
    call emit_call_iat
    ; mx = (signed short)LOWORD(lp) -> clamp [48, clientW - 54] -> [rbp-72]
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov al, 0x0F
    call emit_b
    mov ax, 0xC0BF              ; movsx eax, ax
    call emit_w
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
    mov ax, 0x4D8B              ; mov ecx, [rbp-56] (clientW)
    call emit_w
    mov al, -56
    call emit_b
    mov al, 0x83
    call emit_b
    mov ax, 0x36E9              ; sub ecx, 54
    call emit_w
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
    mov ecx, 72
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-72] = clamped phys split x

    ; Store logical split pos into [entry+0] = MulDiv(mx, 96, G_DPI)
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 96
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov rdx, G_DPI
    call emit_mov_reg_data
    mov rcx, IMP_MulDiv
    call emit_call_iat
    mov cl, REG_RDX
    mov edx, 40
    call emit_mov_reg_rbp
    mov al, 0x89
    call emit_b
    mov al, 0x02                ; mov [rdx], eax
    call emit_b

    ; Reposition pane0 ([entry+4]) if >= 0: SetWindowPos(hwnd0, 0, 0, 0, mx, clientH, 0x14)
    mov eax, 0x04426348         ; movsxd rax, dword [rdx+4]
    call emit_d
    call emit_test_rax_rax
    mov cl, CC_L
    call emit_jcc_placeholder
    push rax
    mov ecx, 80
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 80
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
    mov edx, 72
    call emit_mov_reg_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg       ; w = mx
    mov ax, 0x458B              ; mov eax, [rbp-52] (clientH)
    call emit_w
    mov al, -52
    call emit_b
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg       ; h = clientH
    mov ecx, 0x30
    mov edx, 0x14
    call emit_mov_rsp_imm32
    mov rcx, IMP_SetWindowPos
    call emit_call_iat
    pop rcx
    call patch_rel32_here

    ; Reposition pane1 ([entry+8]) if >= 0: x=mx+6, y=0, w=clientW-mx-6, h=clientH
    mov cl, REG_RDX
    mov edx, 40
    call emit_mov_reg_rbp
    mov eax, 0x08426348         ; movsxd rax, dword [rdx+8]
    call emit_d
    call emit_test_rax_rax
    mov cl, CC_L
    call emit_jcc_placeholder
    push rax
    mov ecx, 80
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 80
    call uiext_emit_load_hwnd
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 72
    call emit_mov_reg_rbp
    mov eax, 0x06C08349         ; add r8, 6
    call emit_d
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov ax, 0x458B              ; mov eax, [rbp-56] (clientW)
    call emit_w
    mov al, -56
    call emit_b
    mov al, 0x4C
    call emit_b
    mov ax, 0xC029              ; sub rax, r8 (clientW - (mx+6))
    call emit_w
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ax, 0x458B              ; mov eax, [rbp-52] (clientH)
    call emit_w
    mov al, -52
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

    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; WM_SIZE (0x0005): re-fit pane0 & pane1 cleanly when splitter resizes!
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x0005
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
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
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_SPLIT_APPLY
    call emit_call_rt
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; WM_PAINT (0x000F): draw visible 6px native splitter bar + subtle center grip!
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
    ; Use [rbp-136] for PAINTSTRUCT(72B) & [rbp-64] for RECT(16B) — wait: frame is 0x90 (144B),
    ; so [rbp-144..rbp-73] = PAINTSTRUCT(72B) and [rbp-64..rbp-49] = RECT(16B), [rbp-40]=hdc, [rbp-48]=hBr!
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 144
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
    mov edx, 64
    call emit_lea_rbp
    mov rcx, IMP_GetClientRect
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 0x00D8D8D8
    cmp dword [win_dark_mode], 0
    je .sp_bar_l
    mov edx, 0x003C3C3C
.sp_bar_l:
    call emit_mov_reg_imm32
    mov rcx, IMP_CreateSolidBrush
    call emit_call_iat
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; hBr
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 64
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
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 144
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
.skip_ui_ext_wprocs:

    ; ========================================================================
    ; 214. RT_TASK_DIALOG(rcx=title, rdx=header, r8=body, r9=buttons, [rbp+0x30]=icon)
    ; -> rax = clicked button ID (1=OK, 2=Cancel, 6=Yes, 7=No, 4=Retry, 8=Close)
    ; ========================================================================
    cmp byte [rt_used + RT_TASK_DIALOG], 0
    je .skip_task_dialog
    lea rsi, [uiext_s_comctl32]
    call rdata_add_zstr
    mov [off_s_comctl32], rax
    lea rsi, [uiext_s_taskdialog]
    call rdata_add_zstr
    mov [off_s_taskdialog], rax

    mov rcx, RT_TASK_DIALOG
    call set_rt_entry
    mov ecx, 0x90
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = title
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-16] = header
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; [rbp-24] = body
    mov ecx, 32
    mov dl, REG_R9
    call emit_mov_rbp_reg       ; [rbp-32] = buttons_mask
    mov cl, REG_RAX
    mov edx, 0x30
    call emit_mov_reg_rbp_plus
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-40] = icon_id

    ; Lazy resolve TaskDialog from comctl32.dll
    mov cl, REG_RAX
    mov rdx, G_TD_FN
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov rdx, [off_s_comctl32]
    call emit_lea_rdata
    mov rcx, IMP_LoadLibraryA
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, [off_s_taskdialog]
    call emit_lea_rdata
    mov rcx, IMP_GetProcAddress
    call emit_call_iat
    mov rcx, G_TD_FN
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, r13
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here

    mov cl, REG_RAX
    mov rdx, G_TD_FN
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax

    ; Convert title, header, body to UTF-16LE (note: 3 distinct ring slots!)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov ecx, 72
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-72] = pnButton out

    ; TaskDialog(G_HWND, G_HINST, wTitle, wHeader, wBody, buttons, icon, &pnButton)
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg       ; arg5: pszContent
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg       ; arg6: dwCommonButtons
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    mov ecx, 0x30
    mov dl, REG_RAX
    call emit_mov_rsp_reg       ; arg7: pszIcon (MAKEINTRESOURCEW)
    mov cl, REG_RAX
    mov edx, 72
    call emit_lea_rbp
    mov ecx, 0x38
    mov dl, REG_RAX
    call emit_mov_rsp_reg       ; arg8: pnButton
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, G_HINST
    call emit_mov_reg_data
    mov cl, REG_R8
    mov edx, 48
    call emit_mov_reg_rbp       ; wTitle
    mov cl, REG_R9
    mov edx, 56
    call emit_mov_reg_rbp       ; wHeader
    mov cl, REG_RAX
    mov rdx, G_TD_FN
    call emit_mov_reg_data
    mov ax, 0xD0FF              ; call rax
    call emit_w

    ; Free any heap-allocated wide buffers
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt
    mov cl, REG_RCX
    mov edx, 64
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt

    mov cl, REG_RAX
    mov edx, 72
    call emit_mov_reg_rbp_sxd
    call emit_epilogue

    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
.skip_task_dialog:

    ; ========================================================================
    ; 215. RT_NUM_BUDDY_INIT(rcx=edit_ctrl_idx, rdx=min_val, r8=max_val)
    ; Attaches native msctls_updown32 buddy to <input type="number">
    ; ========================================================================
    cmp byte [rt_used + RT_NUM_BUDDY_INIT], 0
    je .skip_num_buddy
    mov rcx, RT_NUM_BUDDY_INIT
    call set_rt_entry
    mov ecx, 0x80
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = edit_ctrl_idx
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-16] = min_val
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; [rbp-24] = max_val

    ; Add ES_NUMBER (0x2000) to the edit control
    mov cl, REG_RDX
    mov edx, 0x2000
    call emit_mov_reg_imm32
    mov rcx, RT_CTRL_SET_STYLE_OR
    call emit_call_rt

    mov ecx, 8
    call uiext_emit_load_hwnd
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-32] = edit_hwnd

    ; Create msctls_updown32 buddy control
    mov cl, REG_RCX
    mov rdx, [off_s_cls_spin]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 0x500000B6         ; WS_CHILD|WS_VISIBLE|UDS_SETBUDDYINT|UDS_ALIGNRIGHT|UDS_ARROWKEYS|UDS_NOTHOUSANDS
    call emit_mov_reg_imm32
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x30
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x38
    xor edx, edx
    call emit_mov_rsp_imm32
    mov cl, REG_RAX
    mov rdx, G_CUR_PARENT
    call emit_mov_reg_data
    mov ecx, 0x40
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ecx, 0x48
    xor edx, edx
    call emit_mov_rsp_imm32
    mov cl, REG_RAX
    mov rdx, G_HINST
    call emit_mov_reg_data
    mov ecx, 0x50
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ecx, 0x58
    xor edx, edx
    call emit_mov_rsp_imm32
    mov rcx, IMP_CreateWindowExW
    call emit_call_iat
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-40] = updown_hwnd

    ; UDM_SETBUDDY (0x0469, edit_hwnd, 0)
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 0x0469
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 32
    call emit_mov_reg_rbp
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat

    ; UDM_SETRANGE32 (0x046F, min_val, max_val)
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x046F
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    call emit_epilogue
.skip_num_buddy:

    ; ========================================================================
    ; 216. RT_UI_EXT_INIT() — init G_CTRL_COLORS / G_PANEL_BG & register custom classes
    ; ========================================================================
    mov eax, [has_ctrl_colors]
    or eax, [has_ui_ext_cls]
    or eax, [has_panel_ctrls]
    or eax, [has_drop_ctrls]
    or eax, [has_toggle_ctrls]
    test eax, eax
    jz .skip_ui_ext_init

    mov rcx, RT_UI_EXT_INIT
    call set_rt_entry
    mov ecx, 0xA0
    call emit_prologue

    cmp dword [has_ctrl_colors], 0
    je .uei_no_colors
    ; Fill G_CTRL_COLORS (256 dwords = 128 qwords) with -1
    mov cl, REG_RDI
    mov rdx, G_CTRL_COLORS
    call emit_lea_data
    mov cl, REG_RAX
    mov rdx, -1
    call emit_mov_reg_imm64
    mov al, 0xB9                ; mov ecx, 128
    call emit_b
    mov eax, 128
    call emit_d
    mov al, 0xF3
    call emit_b
    mov ax, 0xAB48              ; rep stosq
    call emit_w
.uei_no_colors:

    cmp dword [has_panel_ctrls], 0
    je .uei_no_pbg
    ; Fill G_PANEL_BG (256 qwords) with low32=-1 (default bg), high32=0 (no border)
    mov cl, REG_RDI
    mov rdx, G_PANEL_BG
    call emit_lea_data
    mov cl, REG_RAX
    mov rdx, 0x00000000FFFFFFFF
    call emit_mov_reg_imm64
    mov al, 0xB9                ; mov ecx, 256
    call emit_b
    mov eax, 256
    call emit_d
    mov al, 0xF3
    call emit_b
    mov ax, 0xAB48              ; rep stosq
    call emit_w
.uei_no_pbg:

    mov eax, [has_ui_ext_cls]
    or eax, [has_panel_ctrls]
    or eax, [has_drop_ctrls]
    or eax, [has_toggle_ctrls]
    test eax, eax
    jz .uei_no_cls
    mov cl, REG_RAX
    mov rdx, G_UI_EXT_CLS_DONE
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov edx, 1
    call emit_mov_reg_imm32
    mov rcx, G_UI_EXT_CLS_DONE
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; Helper macro to register a WNDCLASSEXW at [rbp-80]
    macro uiext_reg_cls wproc_rt, cursor_id, cls_off_var {
        mov cl, REG_RAX
        xor rdx, rdx
        call emit_mov_reg_imm64
        mov eax, 0xB07D8D48     ; lea rdi, [rbp-80]
        call emit_d
        mov al, 0xB9
        call emit_b
        mov eax, 10
        call emit_d
        mov al, 0xF3
        call emit_b
        mov ax, 0xAB48          ; rep stosq
        call emit_w
        mov ecx, 80
        mov edx, 80             ; cbSize
        call emit_mov_rbp_d_imm
        mov ecx, 76
        mov edx, 3              ; CS_HREDRAW | CS_VREDRAW
        call emit_mov_rbp_d_imm
        mov cl, REG_RAX
        mov rdx, wproc_rt
        call emit_lea_rt
        mov ecx, 72
        mov dl, REG_RAX
        call emit_mov_rbp_reg
        mov cl, REG_RAX
        mov rdx, G_HINST
        call emit_mov_reg_data
        mov ecx, 56
        mov dl, REG_RAX
        call emit_mov_rbp_reg
        mov cl, REG_RCX
        xor rdx, rdx
        call emit_mov_reg_imm64
        mov cl, REG_RDX
        mov edx, cursor_id
        call emit_mov_reg_imm32
        mov rcx, IMP_LoadCursorA
        call emit_call_iat
        mov ecx, 40
        mov dl, REG_RAX
        call emit_mov_rbp_reg
        mov cl, REG_RAX
        mov edx, 16             ; COLOR_BTNFACE + 1
        call emit_mov_reg_imm32
        mov ecx, 32
        mov dl, REG_RAX
        call emit_mov_rbp_reg
        mov cl, REG_RCX
        mov rdx, [cls_off_var]
        call emit_lea_rdata
        mov rcx, RT_UTF8_TO_WIDE
        call emit_call_rt
        mov ecx, 16
        mov dl, REG_RAX
        call emit_mov_rbp_reg
        mov cl, REG_RCX
        mov edx, 80
        call emit_lea_rbp
        mov rcx, IMP_RegisterClassExW
        call emit_call_iat
    }
    cmp dword [has_ui_ext_cls], 0
    je .uei_no_scsp
    uiext_reg_cls RT_SCROLL_WNDPROC, 32512, off_s_cls_scrollview
    uiext_reg_cls RT_SPLIT_WNDPROC,  32644, off_s_cls_split
.uei_no_scsp:
    cmp dword [has_panel_ctrls], 0
    je .uei_no_pn
    uiext_reg_cls RT_PANEL_WNDPROC,  32512, off_s_cls_panel
.uei_no_pn:
    cmp dword [has_drop_ctrls], 0
    je .uei_no_dz
    uiext_reg_cls RT_DROPZONE_WNDPROC, 32512, off_s_cls_drop
.uei_no_dz:
    cmp dword [has_toggle_ctrls], 0
    je .uei_no_tg
    uiext_reg_cls RT_TOGGLE_WNDPROC, 32649, off_s_cls_toggle
.uei_no_tg:
    mov rcx, r12
    call patch_rel32_here
.uei_no_cls:
    call emit_epilogue
.skip_ui_ext_init:

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; Lazy strings for UI extensions
uiext_s_cls_richedit  db 'RICHEDIT50W', 0
uiext_s_cls_toolbar   db 'ToolbarWindow32', 0
uiext_s_cls_scroll    db 'WamlScrollClass', 0
uiext_s_cls_split     db 'WamlSplitClass', 0
uiext_s_msftedit      db 'msftedit.dll', 0
uiext_s_comctl32      db 'comctl32.dll', 0
uiext_s_taskdialog    db 'TaskDialog', 0
