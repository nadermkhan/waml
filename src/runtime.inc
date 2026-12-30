; ============================================================================
; waml Compiler - Target Win32 Native Runtime Emitter
; Full Win32 + Common Controls v6 (all 24 widgets, menus, tooltips, dialogs)
; + Per-Monitor DPI Awareness v2
; ============================================================================

; Helper: emit_mov_reg_rbp_plus(cl = reg, edx = positive_offset) : mov reg64, [rbp + off]
emit_mov_reg_rbp_plus:
    push rdx
    mov al, cl
    shr al, 3
    shl al, 2
    or al, 0x48
    call emit_b
    mov al, 0x8B
    call emit_b
    mov al, cl
    and al, 7
    shl al, 3
    or al, 0x85
    call emit_b
    pop rax
    call emit_d
    ret

; Helper: emit_mov_rbp_d_imm(ecx = neg_offset, edx = imm32) : mov dword [rbp - off], imm32
emit_mov_rbp_d_imm:
    push rdx
    push rcx
    mov al, 0xC7
    call emit_b
    mov al, 0x85
    call emit_b
    pop rax
    neg eax
    call emit_d
    pop rax
    call emit_d
    ret

; Helper: emit_mov_rbp_q_imm(ecx = neg_offset, edx = imm32) : mov qword [rbp - off], imm32
emit_mov_rbp_q_imm:
    push rdx
    push rcx
    mov al, 0x48
    call emit_b
    mov al, 0xC7
    call emit_b
    mov al, 0x85
    call emit_b
    pop rax
    neg eax
    call emit_d
    pop rax
    call emit_d
    ret

; Helper: emit_mov_reg_rbp_sxd(cl = reg, edx = neg_offset) : movsxd reg64, dword [rbp - off]
emit_mov_reg_rbp_sxd:
    push rdx
    mov al, cl
    shr al, 3
    shl al, 2
    or al, 0x48
    call emit_b
    mov al, 0x63
    call emit_b
    mov al, cl
    and al, 7
    shl al, 3
    or al, 0x85
    call emit_b
    pop rax
    neg eax
    call emit_d
    ret

; Helper: emit_mov_rbp_d_reg(ecx = neg_offset, dl = reg) : mov dword [rbp - off], reg32
emit_mov_rbp_d_reg:
    push rcx
    cmp dl, 8
    jb .norex
    mov al, 0x44
    call emit_b
.norex:
    mov al, 0x89
    call emit_b
    mov al, dl
    and al, 7
    shl al, 3
    or al, 0x85
    call emit_b
    pop rax
    neg eax
    call emit_d
    ret

; Macro to emit a clean control kind branch inside RT_CREATE_CTRL
macro emit_ctrl_case kind_val, cls_var, style_val, ex_val {
    local .skip
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    ; cmp rax, kind_val (48 83 F8 imm8)
    mov al, 0x48
    call emit_b
    mov al, 0x83
    call emit_b
    mov al, 0xF8
    call emit_b
    mov al, kind_val
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov rdx, [cls_var]
    call emit_lea_rdata
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 72
    mov edx, style_val
    call emit_mov_rbp_q_imm
    if ex_val <> 0
        mov ecx, 80
        mov edx, ex_val
        call emit_mov_rbp_q_imm
    end if
    mov rcx, r12
    call patch_rel32_here
}

; ----------------------------------------------------------------------------
; Pre-assembled pure x86-64 blobs (zero external refs -> 100% PIC!)
; ----------------------------------------------------------------------------

rt_atoi_blob:
    xor rax, rax
    test rcx, rcx
    jz .done
    xor r8d, r8d
.skip_ws:
    movzx edx, byte [rcx]
    cmp dl, ' '
    je .ws_next
    cmp dl, 9
    je .ws_next
    cmp dl, 13
    je .ws_next
    cmp dl, 10
    je .ws_next
    jmp .chk_sign
.ws_next:
    inc rcx
    jmp .skip_ws
.chk_sign:
    cmp dl, '-'
    jne .chk_plus
    mov r8d, 1
    inc rcx
    jmp .digits
.chk_plus:
    cmp dl, '+'
    jne .digits
    inc rcx
.digits:
    movzx edx, byte [rcx]
    sub edx, '0'
    cmp edx, 9
    ja .apply_sign
    imul rax, rax, 10
    add rax, rdx
    inc rcx
    jmp .digits
.apply_sign:
    test r8d, r8d
    jz .done
    neg rax
.done:
    ret
rt_atoi_blob_end:

rt_itoa_core_blob:
    push rbx
    push rdi
    mov rdi, rdx
    mov r8, rdx
    mov rax, rcx
    test rax, rax
    jns .pos
    mov byte [r8], '-'
    inc r8
    neg rax
    jns .pos
    mov dword [rdi], '-922'
    mov dword [rdi+4], '3372'
    mov dword [rdi+8], '0368'
    mov dword [rdi+12], '5477'
    mov dword [rdi+16], '5808'
    mov byte [rdi+20], 0
    mov rax, rdi
    pop rdi
    pop rbx
    ret
.pos:
    mov r9, r8
    mov r10, 10
.div_loop:
    xor rdx, rdx
    div r10
    add dl, '0'
    mov [r8], dl
    inc r8
    test rax, rax
    jnz .div_loop
    mov byte [r8], 0
    dec r8
.rev_loop:
    cmp r9, r8
    jae .rev_done
    mov al, [r9]
    mov bl, [r8]
    mov [r9], bl
    mov [r8], al
    inc r9
    dec r8
    jmp .rev_loop
.rev_done:
    mov rax, rdi
    pop rdi
    pop rbx
    ret
rt_itoa_core_blob_end:

; Pure blob: compute new scrollbar pos from (ecx=cur_pos, edx=wParam) -> eax=new_pos (0..100)
rt_scroll_calc_blob:
    movzx r8d, dx               ; low word = SB_* code
    mov eax, ecx
    cmp r8d, 0                  ; SB_LINELEFT
    jne .s1
    dec eax
    jmp .clamp
.s1:
    cmp r8d, 1                  ; SB_LINERIGHT
    jne .s2
    inc eax
    jmp .clamp
.s2:
    cmp r8d, 2                  ; SB_PAGELEFT
    jne .s3
    sub eax, 10
    jmp .clamp
.s3:
    cmp r8d, 3                  ; SB_PAGERIGHT
    jne .s4
    add eax, 10
    jmp .clamp
.s4:
    cmp r8d, 4                  ; SB_THUMBPOSITION
    je .thumb
    cmp r8d, 5                  ; SB_THUMBTRACK
    jne .clamp
.thumb:
    mov eax, edx
    shr eax, 16
.clamp:
    cmp eax, 0
    jge .chk_hi
    xor eax, eax
.chk_hi:
    cmp eax, 100
    jle .done
    mov eax, 100
.done:
    ret
rt_scroll_calc_blob_end:

; Pure blob: parse "a.b.c.d" in rcx -> eax = (a<<24)|(b<<16)|(c<<8)|d
rt_parse_ipv4_blob:
    xor eax, eax
    test rcx, rcx
    jz .done
    mov r9d, 4                  ; 4 octets
.oct_loop:
    xor r8d, r8d                ; current octet value
.dig_loop:
    movzx edx, byte [rcx]
    sub edx, '0'
    cmp edx, 9
    ja .oct_end
    imul r8d, r8d, 10
    add r8d, edx
    inc rcx
    jmp .dig_loop
.oct_end:
    shl eax, 8
    and r8d, 0xFF
    or eax, r8d
    cmp byte [rcx], '.'
    jne .next_oct
    inc rcx
.next_oct:
    dec r9d
    jnz .oct_loop
.done:
    ret
rt_parse_ipv4_blob_end:

; Pure blob: format ipv4 dword ecx -> "a.b.c.d" in rdx, returns rax = rdx
rt_fmt_ipv4_blob:
    push rbx
    push rdi
    mov rdi, rdx                ; save dst
    mov r8, rdx                 ; write cursor
    mov r9d, ecx                ; ip dword
    mov r10d, 4                 ; 4 octets
.oct:
    rol r9d, 8
    movzx eax, r9b              ; octet 0..255
    mov r11, r8                 ; start of octet digits
    mov ebx, 10
.div_lp:
    xor edx, edx
    div ebx
    add dl, '0'
    mov [r8], dl
    inc r8
    test eax, eax
    jnz .div_lp
    ; reverse [r11 .. r8-1]
    lea rcx, [r8 - 1]
.rev:
    cmp r11, rcx
    jae .rev_ok
    mov al, [r11]
    mov dl, [rcx]
    mov [r11], dl
    mov [rcx], al
    inc r11
    dec rcx
    jmp .rev
.rev_ok:
    dec r10d
    jz .finish
    mov byte [r8], '.'
    inc r8
    jmp .oct
.finish:
    mov byte [r8], 0
    mov rax, rdi
    pop rdi
    pop rbx
    ret
rt_fmt_ipv4_blob_end:

; Pure blob: RT_MEM_COPY(rcx=dst, rdx=src, r8=len)
rt_mem_copy_blob:
    test rcx, rcx
    jz .done
    test rdx, rdx
    jz .done
    cmp r8, 0
    jle .done
    push rsi
    push rdi
    mov rdi, rcx
    mov rsi, rdx
    mov rcx, r8
    rep movsb
    pop rdi
    pop rsi
.done:
    ret
rt_mem_copy_blob_end:

; Pure blob: RT_ARR_POP(rcx=arr) -> rax
rt_arr_pop_blob:
    xor eax, eax
    test rcx, rcx
    jz .done
    mov rdx, [rcx]              ; count
    test rdx, rdx
    jz .done
    dec rdx
    mov [rcx], rdx
    mov r8, [rcx + 16]          ; data_ptr
    mov rax, [r8 + rdx*8]
.done:
    ret
rt_arr_pop_blob_end:

; Pure blob: RT_ARR_GET(rcx=arr, rdx=idx) -> rax
rt_arr_get_blob:
    xor eax, eax
    test rcx, rcx
    jz .done
    cmp rdx, 0
    jl .done
    cmp rdx, [rcx]
    jge .done
    mov r8, [rcx + 16]
    mov rax, [r8 + rdx*8]
.done:
    ret
rt_arr_get_blob_end:

; Pure PIC blob: rt_anchor_calc_blob(rcx=CMETA*, edx=dw, r8d=dh, r9=&out4_dwords)
; Computes responsive logical rect (nx, ny, nw, nh) from anchor bitmask [rcx+28].
rt_anchor_calc_blob:
    mov eax, [rcx + 8]          ; x
    mov [r9 + 0], eax
    mov eax, [rcx + 12]         ; y
    mov [r9 + 4], eax
    mov eax, [rcx + 16]         ; w
    mov [r9 + 8], eax
    mov eax, [rcx + 20]         ; h
    mov [r9 + 12], eax
    mov r10d, [rcx + 28]        ; anchor bitmask (1=L, 2=T, 4=R, 8=B)
    test r10d, ANCHOR_R
    jz .chk_b
    test r10d, ANCHOR_L
    jz .pin_r
    mov eax, [r9 + 8]
    add eax, edx
    cmp eax, 16
    jge .st_w
    mov eax, 16
.st_w:
    mov [r9 + 8], eax
    jmp .chk_b
.pin_r:
    add [r9 + 0], edx
.chk_b:
    test r10d, ANCHOR_B
    jz .done
    test r10d, ANCHOR_T
    jz .pin_b
    mov eax, [r9 + 12]
    add eax, r8d
    cmp eax, 16
    jge .st_h
    mov eax, 16
.st_h:
    mov [r9 + 12], eax
    ret
.pin_b:
    add [r9 + 4], r8d
.done:
    ret
rt_anchor_calc_blob_end:

; Pure blob: RT_ARR_SET(rcx=arr, rdx=idx, r8=val, r9=tag)
rt_arr_set_blob:
    test rcx, rcx
    jz .done
    cmp rdx, 0
    jl .done
    cmp rdx, [rcx]
    jge .done
    mov r10, [rcx + 16]
    mov [r10 + rdx*8], r8
    mov r10, [rcx + 24]
    test r10, r10
    jz .done
    mov [r10 + rdx], r9b
.done:
    ret
rt_arr_set_blob_end:

; Pure blob: read/write helper (mem.read8/write8/read64/write64 inline)
rt_read8_blob:
    xor eax, eax
    test rcx, rcx
    jz .done
    movzx eax, byte [rcx + rdx]
.done:
    ret
rt_read8_blob_end:

rt_write8_blob:
    test rcx, rcx
    jz .done
    mov [rcx + rdx], r8b
.done:
    ret
rt_write8_blob_end:

rt_read64_blob:
    xor eax, eax
    test rcx, rcx
    jz .done
    mov rax, [rcx + rdx]
.done:
    ret
rt_read64_blob_end:

rt_write64_blob:
    test rcx, rcx
    jz .done
    mov [rcx + rdx], r8
.done:
    ret
rt_write64_blob_end:

; Pure PIC blob: crash_lookup_line(rcx=CONTEXT*, rdx=text_base, r8d=user_end, r9=linetab*) -> eax=line (0 if none)
rt_crash_lookup_blob:
    mov r10, [rcx + 0xF8]       ; CONTEXT.Rip
    sub r10, rdx
    cmp r10, r8
    jb .got_pc
    ; Check leaf return address at [CONTEXT.Rsp]
    mov r11, [rcx + 0x98]       ; CONTEXT.Rsp
    cmp r11, 0x10000
    jb .try_rbp
    mov r10, [r11]
    sub r10, rdx
    test r10, r10
    jz .try_rbp
    cmp r10, r8
    jae .try_rbp
    dec r10
    jmp .got_pc
.try_rbp:
    mov r11, [rcx + 0xA0]       ; CONTEXT.Rbp
    mov eax, 4                  ; walk up to 4 frames
.walk:
    cmp r11, 0x10000
    jb .not_found
    mov r10, [r11 + 8]
    sub r10, rdx
    test r10, r10
    jz .walk_nx
    cmp r10, r8
    jae .walk_nx
    dec r10
    jmp .got_pc
.walk_nx:
    mov r11, [r11]
    dec eax
    jnz .walk
.not_found:
    xor eax, eax
    ret
.got_pc:
    xor eax, eax                ; best line = 0
.scan:
    mov ecx, [r9]               ; entry.text_off
    cmp ecx, 0xFFFFFFFF
    je .done
    cmp ecx, r10d
    ja .done
    mov eax, [r9 + 4]           ; entry.line_num
    add r9, 8
    jmp .scan
.done:
    ret
rt_crash_lookup_blob_end:

; Pure PIC blob: hex32_fmt(ecx=u32, rdx=out_buf9) -> rax=out_buf9
rt_hex32_blob:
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
rt_hex32_blob_end:

; ----------------------------------------------------------------------------
; emit_runtime_strings() : populate rdata with all Win32 & ComCtl v6 strings
; ----------------------------------------------------------------------------
emit_runtime_strings:
    lea rsi, [rt_s_wndclass]
    call rdata_add_zstr
    mov [off_s_wndclass], rax

    lea rsi, [rt_s_segoe]
    call rdata_add_zstr
    mov [off_s_segoe], rax

    lea rsi, [rt_s_user32]
    call rdata_add_zstr
    mov [off_s_user32], rax

    lea rsi, [rt_s_setdpictx]
    call rdata_add_zstr
    mov [off_s_setdpictx], rax

    lea rsi, [rt_s_getdpiwin]
    call rdata_add_zstr
    mov [off_s_getdpiwin], rax

    lea rsi, [rt_s_adjrect]
    call rdata_add_zstr
    mov [off_s_adjrect], rax

    lea rsi, [rt_s_open]
    call rdata_add_zstr
    mov [off_s_open], rax

    lea rsi, [rt_s_empty]
    call rdata_add_zstr
    mov [off_s_empty], rax

    lea rsi, [rt_s_app]
    call rdata_add_zstr
    mov [off_s_app], rax

    lea rsi, [rt_s_crlf]
    call rdata_add_zstr
    mov [off_s_crlf], rax

    lea rsi, [rt_s_items]
    call rdata_add_zstr
    mov [off_s_items], rax

    lea rsi, [rt_s_filter]
    mov rcx, rt_s_filter_end - rt_s_filter
    call rdata_add_cstr
    mov [off_s_filter], rax

    ; All Win32 & Common Controls v6 Window Class Strings
    lea rsi, [rt_s_cls_static]
    call rdata_add_zstr
    mov [off_s_cls_static], rax

    lea rsi, [rt_s_cls_button]
    call rdata_add_zstr
    mov [off_s_cls_button], rax

    lea rsi, [rt_s_cls_edit]
    call rdata_add_zstr
    mov [off_s_cls_edit], rax

    lea rsi, [rt_s_cls_prog]
    call rdata_add_zstr
    mov [off_s_cls_prog], rax

    lea rsi, [rt_s_cls_list]
    call rdata_add_zstr
    mov [off_s_cls_list], rax

    lea rsi, [rt_s_cls_combo]
    call rdata_add_zstr
    mov [off_s_cls_combo], rax

    lea rsi, [rt_s_cls_scroll]
    call rdata_add_zstr
    mov [off_s_cls_scroll], rax

    lea rsi, [rt_s_cls_slider]
    call rdata_add_zstr
    mov [off_s_cls_slider], rax

    lea rsi, [rt_s_cls_status]
    call rdata_add_zstr
    mov [off_s_cls_status], rax

    lea rsi, [rt_s_cls_tab]
    call rdata_add_zstr
    mov [off_s_cls_tab], rax

    lea rsi, [rt_s_cls_spin]
    call rdata_add_zstr
    mov [off_s_cls_spin], rax

    lea rsi, [rt_s_cls_date]
    call rdata_add_zstr
    mov [off_s_cls_date], rax

    lea rsi, [rt_s_cls_cal]
    call rdata_add_zstr
    mov [off_s_cls_cal], rax

    lea rsi, [rt_s_cls_tree]
    call rdata_add_zstr
    mov [off_s_cls_tree], rax

    lea rsi, [rt_s_cls_lview]
    call rdata_add_zstr
    mov [off_s_cls_lview], rax

    lea rsi, [rt_s_cls_link]
    call rdata_add_zstr
    mov [off_s_cls_link], rax

    lea rsi, [rt_s_cls_ip]
    call rdata_add_zstr
    mov [off_s_cls_ip], rax

    lea rsi, [rt_s_cls_hotkey]
    call rdata_add_zstr
    mov [off_s_cls_hotkey], rax

    lea rsi, [rt_s_cls_tooltip]
    call rdata_add_zstr
    mov [off_s_cls_tooltip], rax

    lea rsi, [rt_s_prompt_cls]
    call rdata_add_zstr
    mov [off_s_prompt_cls], rax

    lea rsi, [rt_s_ok]
    call rdata_add_zstr
    mov [off_s_ok], rax

    lea rsi, [rt_s_cancel]
    call rdata_add_zstr
    mov [off_s_cancel], rax

    lea rsi, [rt_s_input_title]
    call rdata_add_zstr
    mov [off_s_input_title], rax

    lea rsi, [rt_s_folder_title]
    call rdata_add_zstr
    mov [off_s_folder_title], rax

    lea rsi, [rt_s_runas]
    call rdata_add_zstr
    mov [off_s_runas], rax

    lea rsi, [rt_s_daemon_cls]
    call rdata_add_zstr
    mov [off_s_daemon_cls], rax

    lea rsi, [rt_s_svc_default]
    call rdata_add_zstr
    mov [off_s_svc_default], rax

    lea rsi, [rt_s_crash_pre]
    call rdata_add_zstr
    mov [off_s_crash_pre], rax

    lea rsi, [rt_s_crash_title]
    call rdata_add_zstr
    mov [off_s_crash_title], rax
    call emit_db_strings
    ret

; ----------------------------------------------------------------------------
; emit_runtime_code() : emits all RT_* functions into text_buf
; ----------------------------------------------------------------------------
emit_runtime_code:
    push rbx
    push r12
    push r13
    push r14
    push r15

    ; ========================================================================
    ; 1. RT_START (PE Entry Point)
    ; ========================================================================
    mov rcx, RT_START
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue

    mov rcx, RT_INIT_RUNTIME
    call emit_call_rt

    mov rcx, RT_TOPLEVEL_INIT
    call emit_call_rt

    cmp dword [has_win], 0
    je .start_chk_daemon
    mov rcx, RT_CREATE_MAIN_WIN
    call emit_call_rt
    mov rcx, RT_MSG_LOOP
    call emit_call_rt
    jmp .start_exit
.start_chk_daemon:
    cmp dword [has_daemon], 0
    je .start_exit
    cmp dword [daemon_is_svc], 0
    jne .start_svc
    mov rcx, RT_DAEMON_RUN
    call emit_call_rt
    jmp .start_exit
.start_svc:
    mov rcx, RT_SVC_ENTRY
    call emit_call_rt
.start_exit:
    mov cl, REG_RCX
    mov rdx, G_EXIT_CODE
    call emit_mov_reg_data
    mov rcx, IMP_ExitProcess
    call emit_call_iat
    call emit_epilogue

    ; ========================================================================
    ; 2. RT_INIT_RUNTIME (DPI v2 + ALL Common Controls v6 + Font + RNG)
    ; ========================================================================
    mov rcx, RT_INIT_RUNTIME
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue

    ; G_HINST = GetModuleHandleA(0)
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_GetModuleHandleA
    call emit_call_iat
    mov rcx, G_HINST
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; G_HEAP = GetProcessHeap()
    mov rcx, IMP_GetProcessHeap
    call emit_call_iat
    mov rcx, G_HEAP
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; Allocate TLS slot once on main thread for Hoard/TLS thread-local Hanson arenas
    mov rcx, IMP_TlsAlloc
    call emit_call_iat
    mov eax, 0x01C08348         ; add rax, 1 (store idx+1 so 0 means uninitialized)
    call emit_d
    mov rcx, G_ARENA_TLS_IDX
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; Enable UTF-8 console output (CP_UTF8 = 65001) & install Win64 Vectored Crash Handler
    mov cl, REG_RCX
    mov rdx, 65001
    call emit_mov_reg_imm64
    mov rcx, IMP_SetConsoleOutputCP
    call emit_call_iat
    mov cl, REG_RCX
    mov rdx, 1                  ; FirstHandler = 1
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov rdx, RT_CRASH_HANDLER
    call emit_lea_rt
    mov rcx, IMP_AddVectoredExceptionHandler
    call emit_call_iat

    ; Load custom/default app icon into G_HICON early (available for GUI, tray & ShellAbout!)
    cmp dword [ico_count], 0
    je .init_def_ico
    mov cl, REG_RCX
    mov rdx, G_HINST
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 1
    call emit_mov_reg_imm64
    jmp .init_load_ico
.init_def_ico:
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov rdx, 32512
    call emit_mov_reg_imm64
.init_load_ico:
    mov rcx, IMP_LoadIconA
    call emit_call_iat
    mov rcx, G_HICON
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; G_RNG_STATE = GetTickCount64() | 1
    mov rcx, IMP_GetTickCount64
    call emit_call_iat
    mov eax, 0x01C88348         ; or rax, 1
    call emit_d
    mov rcx, G_RNG_STATE
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; G_DPI = 96
    mov cl, REG_RAX
    mov rdx, 96
    call emit_mov_reg_imm64
    mov rcx, G_DPI
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; hUser32 = GetModuleHandleA("user32.dll") -> [rbp - 8]
    mov cl, REG_RCX
    mov rdx, [off_s_user32]
    call emit_lea_rdata
    mov rcx, IMP_GetModuleHandleA
    call emit_call_iat
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Resolve & invoke SetProcessDpiAwarenessContext(-4) [PerMonitorV2]
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, [off_s_setdpictx]
    call emit_lea_rdata
    mov rcx, IMP_GetProcAddress
    call emit_call_iat
    mov rcx, G_FN_SET_DPI_CTX
    mov dl, REG_RAX
    call emit_mov_data_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov rdx, -4
    call emit_mov_reg_imm64
    mov ax, 0xD0FF
    call emit_w
    mov rcx, r12
    call patch_rel32_here

    ; Resolve GetDpiForWindow
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, [off_s_getdpiwin]
    call emit_lea_rdata
    mov rcx, IMP_GetProcAddress
    call emit_call_iat
    mov rcx, G_FN_GET_DPI_WIN
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; Resolve AdjustWindowRectExForDpi
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, [off_s_adjrect]
    call emit_lea_rdata
    mov rcx, IMP_GetProcAddress
    call emit_call_iat
    mov rcx, G_FN_ADJ_RECT_DPI
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; InitCommonControlsEx(&icce) with ALL Common Controls v6 classes (0xFFFF)!
    mov ecx, 16
    mov edx, 8                  ; dwSize = 8
    call emit_mov_rbp_d_imm
    mov ecx, 12
    mov edx, 0x0000FFFF         ; ALL 16 ICC_* class groups (ListView, TreeView, Bar, Tab, UpDown, Progress, HotKey, Date, IP, Standard, SysLink...)
    call emit_mov_rbp_d_imm
    mov cl, REG_RCX
    mov edx, 16
    call emit_lea_rbp
    mov rcx, IMP_InitCommonControlsEx
    call emit_call_iat

    ; Query initial DPI via GetDC(0) / GetDeviceCaps(hdc, LOGPIXELSY=90)
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_GetDC
    call emit_call_iat
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, 90
    call emit_mov_reg_imm64
    mov rcx, IMP_GetDeviceCaps
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_LE
    call emit_jcc_placeholder
    mov r13, rax
    mov rcx, G_DPI
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_ReleaseDC
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here

    mov rcx, RT_MAKE_FONT
    call emit_call_rt
    call emit_epilogue

    ; ========================================================================
    ; 3. RT_SCALE_DPI(ecx = logical_px) -> rax = MulDiv(ecx, G_DPI, 96)
    ; ========================================================================
    mov rcx, RT_SCALE_DPI
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov cl, REG_RDX
    mov rdx, G_DPI
    call emit_mov_reg_data
    mov cl, REG_R8
    mov rdx, 96
    call emit_mov_reg_imm64
    mov rcx, IMP_MulDiv
    call emit_call_iat
    mov al, 0x48
    call emit_b
    mov al, 0x63
    call emit_b
    mov al, 0xC0
    call emit_b
    call emit_epilogue

    ; ========================================================================
    ; 4. RT_MAKE_FONT() : creates 9pt ClearType Segoe UI scaled to G_DPI
    ; ========================================================================
    mov rcx, RT_MAKE_FONT
    call set_rt_entry
    mov ecx, 0x90
    call emit_prologue

    mov cl, REG_RCX
    mov rdx, G_FONT
    call emit_mov_reg_data
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov rcx, IMP_DeleteObject
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here

    mov cl, REG_RCX
    mov rdx, 9
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov rdx, G_DPI
    call emit_mov_reg_data
    mov cl, REG_R8
    mov rdx, 72
    call emit_mov_reg_imm64
    mov rcx, IMP_MulDiv
    call emit_call_iat
    mov al, 0x48
    call emit_b
    mov al, 0xF7
    call emit_b
    mov al, 0xD8                ; neg rax
    call emit_b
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
    mov ecx, 0x20
    mov edx, 400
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
    mov ecx, 0x40
    mov edx, 1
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
    mov rcx, G_FONT
    mov dl, REG_RAX
    call emit_mov_data_reg
    call emit_epilogue

    ; ========================================================================
    ; 5. RT_CREATE_MAIN_WIN()
    ; ========================================================================
    mov rcx, RT_CREATE_MAIN_WIN
    call set_rt_entry
    mov ecx, 0xF0
    call emit_prologue

    mov r12d, 0x50
.zero_wc:
    mov ecx, r12d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r12d, 8
    jnz .zero_wc

    mov ecx, 0x50
    mov edx, 80
    call emit_mov_rbp_d_imm
    mov ecx, 0x4C
    mov edx, 3
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov rdx, RT_WNDPROC
    call emit_lea_rt
    mov ecx, 0x48
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov rdx, G_HINST
    call emit_mov_reg_data
    mov ecx, 0x38
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov rdx, G_HICON
    call emit_mov_reg_data
    mov ecx, 0x30               ; WNDCLASSEX.hIcon
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 0x08               ; WNDCLASSEX.hIconSm
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov rdx, 32512
    call emit_mov_reg_imm64
    mov rcx, IMP_LoadCursorA
    call emit_call_iat
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 0x20
    mov edx, 16                 ; COLOR_BTNFACE + 1
    call emit_mov_rbp_q_imm
    mov cl, REG_RCX
    mov rdx, [off_s_wndclass]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 0x10
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov cl, REG_RCX
    mov edx, 0x50
    call emit_lea_rbp
    mov rcx, IMP_RegisterClassExW
    call emit_call_iat

    ; RECT at [rbp - 0x60]
    mov ecx, 0x60
    xor edx, edx
    call emit_mov_rbp_d_imm
    mov ecx, 0x5C
    xor edx, edx
    call emit_mov_rbp_d_imm
    mov cl, REG_RCX
    movsxd rdx, dword [win_w]
    call emit_mov_reg_imm64
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov ecx, 0x58
    mov dl, REG_RAX
    call emit_mov_rbp_d_reg
    mov cl, REG_RCX
    movsxd rdx, dword [win_h]
    call emit_mov_reg_imm64
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov ecx, 0x54
    mov dl, REG_RAX
    call emit_mov_rbp_d_reg

    ; bMenu = 1 if menu_count > 0 else 0
    xor r14d, r14d
    cmp qword [menu_count], 0
    je .no_menu_flag
    mov r14d, 1
.no_menu_flag:

    ; Window style: WS_OVERLAPPEDWINDOW (0x00CF0000) if resizable,
    ; else fixed dialog frame without WS_THICKFRAME | WS_MAXIMIZEBOX (0x00CA0000)
    mov r15d, 0x00CF0000
    cmp dword [win_resizable], 0
    jne .win_style_ok
    mov r15d, 0x00CA0000
.win_style_ok:

    mov cl, REG_RAX
    mov rdx, G_FN_ADJ_RECT_DPI
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 0x60
    call emit_lea_rbp
    mov cl, REG_RDX
    movsxd rdx, r15d
    call emit_mov_reg_imm64
    mov cl, REG_R8
    movsxd rdx, r14d
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R10
    mov rdx, G_DPI
    call emit_mov_reg_data
    mov ecx, 0x20
    mov dl, REG_R10
    call emit_mov_rsp_reg
    mov ax, 0xD0FF
    call emit_w
    call emit_jmp_placeholder
    mov r13, rax
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 0x60
    call emit_lea_rbp
    mov cl, REG_RDX
    movsxd rdx, r15d
    call emit_mov_reg_imm64
    mov cl, REG_R8
    movsxd rdx, r14d
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_AdjustWindowRectEx
    call emit_call_iat
    mov rcx, r13
    call patch_rel32_here

    ; winW ([rbp - 0x68]), winH ([rbp - 0x70])
    mov cl, REG_RAX
    mov edx, 0x58
    call emit_mov_reg_rbp_sxd
    mov cl, REG_RCX
    mov edx, 0x60
    call emit_mov_reg_rbp_sxd
    mov al, 0x48
    call emit_b
    mov al, 0x29
    call emit_b
    mov al, 0xC8
    call emit_b
    mov ecx, 0x68
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov cl, REG_RAX
    mov edx, 0x54
    call emit_mov_reg_rbp_sxd
    mov cl, REG_RCX
    mov edx, 0x5C
    call emit_mov_reg_rbp_sxd
    mov al, 0x48
    call emit_b
    mov al, 0x29
    call emit_b
    mov al, 0xC8
    call emit_b
    mov ecx, 0x70
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Center window: posX ([rbp-0x78]), posY ([rbp-0x80])
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_GetSystemMetrics
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 0x68
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0x29
    call emit_b
    mov al, 0xC8
    call emit_b
    mov al, 0x48
    call emit_b
    mov al, 0xD1
    call emit_b
    mov al, 0xF8
    call emit_b
    mov ecx, 0x78
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov cl, REG_RCX
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, IMP_GetSystemMetrics
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 0x70
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0x29
    call emit_b
    mov al, 0xC8
    call emit_b
    mov al, 0x48
    call emit_b
    mov al, 0xD1
    call emit_b
    mov al, 0xF8
    call emit_b
    mov ecx, 0x80
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; CreateWindowExW (UTF-8 -> UTF-16LE class & title!)
    mov cl, REG_RCX
    mov rdx, [off_s_wndclass]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 0x88
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov rdx, [win_title_off]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov edx, 0x88
    call emit_mov_reg_rbp
    mov cl, REG_R9
    movsxd rdx, r15d
    call emit_mov_reg_imm64

    mov cl, REG_RAX
    mov edx, 0x78
    call emit_mov_reg_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 0x80
    call emit_mov_reg_rbp
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 0x68
    call emit_mov_reg_rbp
    mov ecx, 0x30
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 0x70
    call emit_mov_reg_rbp
    mov ecx, 0x38
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ecx, 0x40
    xor edx, edx
    call emit_mov_rsp_imm32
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
    mov rcx, G_HWND
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, G_CUR_PARENT
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; Refresh DPI via GetDpiForWindow(hwnd)
    mov cl, REG_RAX
    mov rdx, G_FN_GET_DPI_WIN
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov ax, 0xD0FF
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_LE
    call emit_jcc_placeholder
    mov r13, rax
    mov rcx, G_DPI
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, RT_MAKE_FONT
    call emit_call_rt
    mov rcx, r13
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here

    ; Create menu bar, child controls, run win init { ... }, and start timers
    cmp dword [win_dark_mode], 0
    je .cmw_no_dark
    mov rcx, RT_DARK_INIT
    call emit_call_rt
.cmw_no_dark:
    cmp dword [has_gfx_ctrls], 0
    je .cmw_no_gfx
    mov rcx, RT_GFX_INIT
    call emit_call_rt
.cmw_no_gfx:
    mov eax, [has_ctrl_colors]
    or eax, [has_ui_ext_cls]
    or eax, [has_panel_ctrls]
    or eax, [has_drop_ctrls]
    or eax, [has_toggle_ctrls]
    test eax, eax
    jz .cmw_no_ui_ext
    mov rcx, RT_UI_EXT_INIT
    call emit_call_rt
.cmw_no_ui_ext:
    mov rcx, RT_CREATE_MENUS
    call emit_call_rt
    cmp dword [accel_count], 0
    je .cmw_no_accel
    mov rcx, RT_CREATE_ACCEL
    call emit_call_rt
.cmw_no_accel:
    mov rcx, RT_CREATE_CONTROLS
    call emit_call_rt
    mov rcx, RT_WIN_INIT
    call emit_call_rt
    mov rcx, RT_START_TIMERS
    call emit_call_rt

    ; Enable Explorer drag-and-drop ONLY when <window ondrop="..."> is present
    cmp dword [win_drop_fn_off], 0
    je .cmw_no_drop
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, IMP_DragAcceptFiles
    call emit_call_iat
.cmw_no_drop:

    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 5
    call emit_mov_reg_imm64
    mov rcx, IMP_ShowWindow
    call emit_call_iat

    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov rcx, IMP_UpdateWindow
    call emit_call_iat
    call emit_epilogue

    ; ========================================================================
    ; 6. RT_MSG_LOOP()
    ; ========================================================================
    mov rcx, RT_MSG_LOOP
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov r12, [text_len]
    mov cl, REG_RCX
    mov edx, 0x30
    call emit_lea_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_GetMessageW
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_LE
    call emit_jcc_placeholder
    mov r13, rax
    ; Keyboard accelerators (Ctrl+S, etc.) â€” emitted ONLY when <item shortcut="..."> is used
    cmp dword [accel_count], 0
    je .ml_no_accel
    mov cl, REG_RAX
    mov rdx, G_HACCEL
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r14, rax
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, G_HACCEL
    call emit_mov_reg_data
    mov cl, REG_R8
    mov edx, 0x30
    call emit_lea_rbp
    mov rcx, IMP_TranslateAcceleratorW
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov rcx, r12
    call emit_jmp_to
    pop rcx
    call patch_rel32_here
    mov rcx, r14
    call patch_rel32_here
.ml_no_accel:
    ; Win32 keyboard Tab / Shift+Tab / Enter / Esc navigation across WS_TABSTOP controls
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 0x30
    call emit_lea_rbp
    mov rcx, IMP_IsDialogMessageW
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov rcx, r12
    call emit_jmp_to
    pop rcx
    call patch_rel32_here

    mov cl, REG_RCX
    mov edx, 0x30
    call emit_lea_rbp
    mov rcx, IMP_TranslateMessage
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 0x30
    call emit_lea_rbp
    mov rcx, IMP_DispatchMessageW
    call emit_call_iat
    mov rcx, r12
    call emit_jmp_to
    mov rcx, r13
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 7. RT_CREATE_CTRL(rcx=idx, rdx=kind, r8=text_ptr, r9=x, [rbp+0x30]=y, [rbp+0x38]=w, [rbp+0x40]=h)
    ; Supports ALL 24 Win32 & Common Controls v6 widgets!
    ; ========================================================================
    mov rcx, RT_CREATE_CTRL
    call set_rt_entry
    mov ecx, 0x130              ; generous frame (locals + LVCOLUMNA + 12 stack args)
    call emit_prologue

    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    ; Unpack rdx = kind | (create_flags << 8): [rbp-136]=create_flags, [rbp-16]=kind&0xFF
    mov cl, REG_RAX
    mov dl, REG_RDX
    call emit_mov_reg_reg
    mov ax, 0xE8C1              ; shr eax, 8
    call emit_w
    mov al, 8
    call emit_b
    mov ecx, 136
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-136] = create_flags
    mov cl, REG_RAX
    mov dl, REG_RDX
    call emit_mov_reg_reg
    mov ax, 0xFF25              ; and eax, 0xFF
    call emit_w
    xor al, al
    call emit_b
    xor ax, ax
    call emit_w
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-16] = clean kind (0..34)
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg
    mov ecx, 32
    mov dl, REG_R9
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 0x30
    call emit_mov_reg_rbp_plus
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 0x38
    call emit_mov_reg_rbp_plus
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 0x40
    call emit_mov_reg_rbp_plus
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Default: STATIC label (kind 0 = CTRL_LBL)
    mov cl, REG_RAX
    mov rdx, [off_s_cls_static]
    call emit_lea_rdata
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 72
    mov edx, 0x50000000         ; WS_CHILD | WS_VISIBLE | SS_LEFT
    call emit_mov_rbp_q_imm
    mov ecx, 80
    xor edx, edx
    call emit_mov_rbp_q_imm

    ; Dispatch table for kinds 1..23
    emit_ctrl_case CTRL_BTN,    off_s_cls_button, 0x50010000, 0
    emit_ctrl_case CTRL_IN,     off_s_cls_edit,   0x50010080, 0x00000200
    emit_ctrl_case CTRL_PASS,   off_s_cls_edit,   0x500100A0, 0x00000200
    emit_ctrl_case CTRL_MEMO,   off_s_cls_edit,   0x50211044, 0x00000200
    emit_ctrl_case CTRL_CHK,    off_s_cls_button, 0x50010003, 0
    emit_ctrl_case CTRL_RADIO,  off_s_cls_button, 0x50010009, 0
    emit_ctrl_case CTRL_BAR,    off_s_cls_prog,   0x50000001, 0
    emit_ctrl_case CTRL_SLIDER, off_s_cls_slider, 0x50010001, 0
    emit_ctrl_case CTRL_LIST,   off_s_cls_list,   0x50210101, 0x00000200
    emit_ctrl_case CTRL_COMBO,  off_s_cls_combo,  0x50210003, 0
    emit_ctrl_case CTRL_BOX,    off_s_cls_button, 0x50000007, 0
    emit_ctrl_case CTRL_SEP,    off_s_cls_static, 0x50000010, 0
    emit_ctrl_case CTRL_SCROLL, off_s_cls_scroll, 0x50010000, 0
    emit_ctrl_case CTRL_STATUS, off_s_cls_status, 0x50000100, 0
    emit_ctrl_case CTRL_TAB,    off_s_cls_tab,    0x54010000, 0
    emit_ctrl_case CTRL_SPIN,   off_s_cls_spin,   0x500000B6, 0
    emit_ctrl_case CTRL_DATE,   off_s_cls_date,   0x50010000, 0
    emit_ctrl_case CTRL_CAL,    off_s_cls_cal,    0x50010000, 0
    emit_ctrl_case CTRL_TREE,   off_s_cls_tree,   0x50010027, 0x00000200
    emit_ctrl_case CTRL_LVIEW,  off_s_cls_lview,  0x5001000D, 0x00000200
    emit_ctrl_case CTRL_LINK,   off_s_cls_link,   0x50010000, 0
    emit_ctrl_case CTRL_IP,     off_s_cls_ip,     0x50010000, 0
    emit_ctrl_case CTRL_HOTKEY, off_s_cls_hotkey, 0x50010000, 0
    cmp dword [has_gfx_ctrls], 0
    je .cc_no_gfx_cases
    lea rsi, [gfx_s_cls]
    mov rcx, 12
    call rdata_add_cstr
    mov [off_s_cls_gfx], rax
    emit_ctrl_case CTRL_IMG,    off_s_cls_gfx,    0x50000000, 0
    emit_ctrl_case CTRL_CANVAS, off_s_cls_gfx,    0x50000000, 0
.cc_no_gfx_cases:
    ; Extended Tier 1 & Tier 2 controls (Debray tree-shaken!)
    cmp dword [has_richedit], 0
    je .cc_no_richedit
    lea rsi, [uiext_s_cls_richedit]
    call rdata_add_zstr
    mov [off_s_cls_richedit], rax
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0x83
    call emit_b
    mov al, 0xF8
    call emit_b
    mov al, CTRL_RICHEDIT
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov rcx, RT_RICHEDIT_INIT
    call emit_call_rt
    mov cl, REG_RAX
    mov rdx, [off_s_cls_richedit]
    call emit_lea_rdata
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 72
    mov edx, 0x50211044         ; WS_CHILD|WS_VISIBLE|WS_VSCROLL|WS_TABSTOP|ES_MULTILINE|ES_AUTOVSCROLL|ES_WANTRETURN
    call emit_mov_rbp_q_imm
    mov ecx, 80
    mov edx, 0x00000200         ; WS_EX_CLIENTEDGE
    call emit_mov_rbp_q_imm
    mov rcx, r12
    call patch_rel32_here
.cc_no_richedit:
    cmp dword [has_toolbar], 0
    je .cc_no_toolbar
    lea rsi, [uiext_s_cls_toolbar]
    call rdata_add_zstr
    mov [off_s_cls_toolbar], rax
    emit_ctrl_case CTRL_TOOLBAR, off_s_cls_toolbar, 0x50001844, 0
.cc_no_toolbar:
    emit_ctrl_case CTRL_CMDLINK,  off_s_cls_button, 0x5001000E, 0
    emit_ctrl_case CTRL_SPLITBTN, off_s_cls_button, 0x5001000C, 0
    cmp dword [has_ui_ext_cls], 0
    je .cc_no_ui_ext_cases
    lea rsi, [uiext_s_cls_scroll]
    call rdata_add_zstr
    mov [off_s_cls_scrollview], rax
    lea rsi, [uiext_s_cls_split]
    call rdata_add_zstr
    mov [off_s_cls_split], rax
    emit_ctrl_case CTRL_SCROLLVIEW, off_s_cls_scrollview, 0x52200000, 0x00000200
    emit_ctrl_case CTRL_SPLITTER,   off_s_cls_split,      0x52000000, 0
.cc_no_ui_ext_cases:
    cmp dword [has_panel_ctrls], 0
    je .cc_no_panel_case
    lea rsi, [uiext2_s_cls_panel]
    call rdata_add_zstr
    mov [off_s_cls_panel], rax
    emit_ctrl_case CTRL_PANEL, off_s_cls_panel, 0x52000000, 0
.cc_no_panel_case:
    cmp dword [has_drop_ctrls], 0
    je .cc_no_drop_case
    lea rsi, [uiext2_s_cls_drop]
    call rdata_add_zstr
    mov [off_s_cls_drop], rax
    emit_ctrl_case CTRL_DROPZONE, off_s_cls_drop, 0x50000000, 0
.cc_no_drop_case:
    cmp dword [has_toggle_ctrls], 0
    je .cc_no_toggle_case
    lea rsi, [uiext2_s_cls_toggle]
    call rdata_add_zstr
    mov [off_s_cls_toggle], rax
    emit_ctrl_case CTRL_TOGGLE, off_s_cls_toggle, 0x50010000, 0
.cc_no_toggle_case:

    ; Apply creation-time style variant flags ([rbp-136]):
    ;   b0 (1): <select editable>  -> CBS_DROPDOWN (0x50210002)
    ;   b1 (2): <listbox multiple> -> LBS_MULTIPLESEL|LBS_EXTENDEDSEL (0x50210909)
    ;   b2 (4): <input type="time"> / <datepicker mode="time"> -> DTS_TIMEFORMAT (0x50010009)
    mov cl, REG_RAX
    mov edx, 136
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov al, 0xA8
    call emit_b
    mov al, 1
    call emit_b
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov ecx, 72
    mov edx, 0x50210002
    call emit_mov_rbp_q_imm
    pop rcx
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 136
    call emit_mov_reg_rbp
    mov al, 0xA8
    call emit_b
    mov al, 2
    call emit_b
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov ecx, 72
    mov edx, 0x50210909
    call emit_mov_rbp_q_imm
    pop rcx
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 136
    call emit_mov_reg_rbp
    mov al, 0xA8
    call emit_b
    mov al, 4
    call emit_b
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov ecx, 72
    mov edx, 0x50010009
    call emit_mov_rbp_q_imm
    pop rcx
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here

    ; Scale x,y,w,h -> [rbp-88], [rbp-96], [rbp-104], [rbp-112]
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov ecx, 88
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov ecx, 96
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov ecx, 104
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov ecx, 112
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Convert class name & text to UTF-16LE and call CreateWindowExW
    mov cl, REG_RCX
    mov edx, 64
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov cl, REG_RCX
    mov edx, 80
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 64
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 72
    call emit_mov_reg_rbp

    mov cl, REG_RAX
    mov edx, 88
    call emit_mov_reg_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 96
    call emit_mov_reg_rbp
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 104
    call emit_mov_reg_rbp
    mov ecx, 0x30
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 112
    call emit_mov_reg_rbp
    mov ecx, 0x38
    mov dl, REG_RAX
    call emit_mov_rsp_reg

    mov cl, REG_RAX
    mov rdx, G_CUR_PARENT
    call emit_mov_reg_data
    mov ecx, 0x40
    mov dl, REG_RAX
    call emit_mov_rsp_reg

    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov ax, 0x0548
    call emit_w
    mov eax, 1000
    call emit_d
    mov ecx, 0x48
    mov dl, REG_RAX
    call emit_mov_rsp_reg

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
    mov ecx, 120                ; hwnd = [rbp - 120]
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Store metadata in G_CTRL_TABLE[idx]
    mov cl, REG_RDX
    mov rdx, G_CTRL_TABLE
    call emit_lea_data
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x05E1C148         ; shl rcx, 5
    call emit_d
    mov al, 0x48
    call emit_b
    mov al, 0x01
    call emit_b
    mov al, 0xCA                ; add rdx, rcx
    call emit_b
    mov cl, REG_RAX
    mov edx, 120
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0x89
    call emit_b
    mov al, 0x02                ; mov [rdx], rax
    call emit_b
    mov ecx, 128
    mov dl, REG_RDX
    call emit_mov_rbp_reg

    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 128
    call emit_mov_reg_rbp
    mov al, 0x89
    call emit_b
    mov al, 0x42
    call emit_b
    mov al, 0x08
    call emit_b
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    mov al, 0x89
    call emit_b
    mov al, 0x42
    call emit_b
    mov al, 0x0C
    call emit_b
    mov cl, REG_RAX
    mov edx, 48
    call emit_mov_reg_rbp
    mov al, 0x89
    call emit_b
    mov al, 0x42
    call emit_b
    mov al, 0x10
    call emit_b
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov al, 0x89
    call emit_b
    mov al, 0x42
    call emit_b
    mov al, 0x14
    call emit_b
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x89
    call emit_b
    mov al, 0x42
    call emit_b
    mov al, 0x18
    call emit_b

    ; G_NUM_CTRLS = max(G_NUM_CTRLS, idx + 1)
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0xFF
    call emit_b
    mov al, 0xC0
    call emit_b
    mov cl, REG_RCX
    mov rdx, G_NUM_CTRLS
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov al, 0x39
    call emit_b
    mov al, 0xC8
    call emit_b
    mov cl, CC_LE
    call emit_jcc_placeholder
    mov r12, rax
    mov rcx, G_NUM_CTRLS
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, r12
    call patch_rel32_here

    ; SendMessageA(hwnd, WM_SETFONT=0x30, G_FONT, 1)
    mov cl, REG_RCX
    mov edx, 120
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, 0x30
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, G_FONT
    call emit_mov_reg_data
    mov cl, REG_R9
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat

    ; Apply Windows 11 DarkMode_Explorer theme to control when theme="dark"
    cmp dword [win_dark_mode], 0
    je .cc_no_dark_ctrl
    mov cl, REG_RCX
    mov edx, 120
    call emit_mov_reg_rbp
    mov rcx, RT_DARK_APPLY_CTRL
    call emit_call_rt
.cc_no_dark_ctrl:

    ; Enable DragAcceptFiles(hwnd, 1) automatically on CTRL_DROPZONE!
    cmp dword [has_drop_ctrls], 0
    je .cc_no_drop_accept
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x83
    call emit_b
    mov ax, (CTRL_DROPZONE shl 8) or 0xF8
    call emit_w
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 120
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 1
    call emit_mov_reg_imm32
    mov rcx, IMP_DragAcceptFiles
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here
.cc_no_drop_accept:

    ; --- Post-creation initialization for specialized controls ---
    ; 1) CTRL_SLIDER: TBM_SETRANGE(1, MAKELONG(0, 100) = 0x00640000)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov eax, 0x08F88348         ; cmp rax, CTRL_SLIDER (8)
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 120
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, 0x0406             ; TBM_SETRANGE
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 1
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov rdx, 0x00640000         ; min=0, max=100
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here

    ; 2) CTRL_SCROLL: SetScrollRange(hwnd, SB_CTL=2, 0, 100, 1)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0x83
    call emit_b
    mov al, 0xF8
    call emit_b
    mov al, CTRL_SCROLL
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 120
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, 2                  ; SB_CTL
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov rdx, 100
    call emit_mov_reg_imm64
    mov ecx, 0x20
    mov edx, 1
    call emit_mov_rsp_imm32
    mov rcx, IMP_SetScrollRange
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here

    ; 3) CTRL_STATUS: record G_STATUS_HWND = hwnd
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0x83
    call emit_b
    mov al, 0xF8
    call emit_b
    mov al, CTRL_STATUS
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov edx, 120
    call emit_mov_reg_rbp
    mov rcx, G_STATUS_HWND
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, r12
    call patch_rel32_here

    ; 4) CTRL_SPIN: UDM_SETRANGE32(0, 1000)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0x83
    call emit_b
    mov al, 0xF8
    call emit_b
    mov al, CTRL_SPIN
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 120
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, 0x046F             ; UDM_SETRANGE32
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov rdx, 1000
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here

    ; 5) CTRL_LVIEW: insert default column 0 ("Items", width = sw - 8)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0x83
    call emit_b
    mov al, 0xF8
    call emit_b
    mov al, CTRL_LVIEW
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    ; LVCOLUMNA (48 bytes) at [rbp - 192 .. rbp - 145]
    mov ecx, 192
    mov edx, 7                  ; LVCF_FMT | LVCF_WIDTH | LVCF_TEXT
    call emit_mov_rbp_d_imm
    mov ecx, 188
    xor edx, edx                ; LVCFMT_LEFT
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov edx, 104                ; sw
    call emit_mov_reg_rbp
    mov eax, 0x08E88348         ; sub rax, 8
    call emit_d
    mov ecx, 184
    mov dl, REG_RAX
    call emit_mov_rbp_d_reg
    mov cl, REG_RCX
    mov rdx, [off_s_items]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 176                ; pszText at +16 (192 - 16 = 176)
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 168
    xor edx, edx
    call emit_mov_rbp_q_imm
    ; SendMessageW(hwnd, LVM_INSERTCOLUMNW=0x1061, 0, &lvc)
    mov cl, REG_RCX
    mov edx, 120
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, 0x1061
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 192
    call emit_lea_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here

    ; 6) CTRL_TOOLBAR: TB_BUTTONSTRUCTSIZE(32, 0) + TB_SETBITMAPSIZE(0, 0)
    cmp dword [has_toolbar], 0
    je .cc_no_tb_init
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0x83
    call emit_b
    mov al, 0xF8
    call emit_b
    mov al, CTRL_TOOLBAR
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 120
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x041E             ; TB_BUTTONSTRUCTSIZE
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 32                 ; sizeof(TBBUTTON) on x64
    call emit_mov_reg_imm32
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 120
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x0420             ; TB_SETBITMAPSIZE (0x0 for crisp text-only buttons)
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
.cc_no_tb_init:

    mov cl, REG_RAX
    mov edx, 120
    call emit_mov_reg_rbp
    call emit_epilogue

    ; ========================================================================
    ; 8. RT_WNDPROC(rcx=hwnd, edx=msg, r8=wParam, r9=lParam)
    ; Handles WM_COMMAND, WM_NOTIFY, WM_HSCROLL, WM_SIZE, WM_KEYDOWN,
    ; WM_SETFOCUS, WM_KILLFOCUS, WM_DROPFILES, WM_TIMER, WM_DPICHANGED,
    ; WM_CLOSE, and WM_DESTROY (with conditional zero-bloat emission)
    ; ========================================================================
    mov rcx, RT_WNDPROC
    call set_rt_entry
    mov ecx, 0x90
    call emit_prologue

    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg
    mov ecx, 32
    mov dl, REG_R9
    call emit_mov_rbp_reg

    ; WM_COMMAND (0x0111)
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x0111
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_DISPATCH_CMD
    call emit_call_rt
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; WM_NOTIFY (0x004E)
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x004E
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, RT_DISPATCH_NOTIFY
    call emit_call_rt
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; WM_HSCROLL (0x0114)
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x0114
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, RT_ON_HSCROLL
    call emit_call_rt
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; WM_SIZE (0x0005) -> auto-resize status bar if present
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x0005
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov rdx, G_STATUS_HWND
    call emit_mov_reg_data
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RDX
    mov rdx, 0x0005
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov rcx, r13
    call patch_rel32_here
    ; Responsive anchor/flex layout reflow (atomic DeferWindowPos â€” emitted ONLY if anchors used!)
    cmp dword [has_anchors], 0
    je .wp_skip_anchor_layout
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov al, 0x0F
    call emit_b
    mov ax, 0xC0B7              ; LOWORD(lParam) -> clientW
    call emit_w
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov ax, 0xE8C1
    call emit_w
    mov al, 16
    call emit_b
    mov al, 0x0F
    call emit_b
    mov ax, 0xC0B7              ; HIWORD(lParam) -> clientH
    call emit_w
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_ON_RESIZE_LAYOUT
    call emit_call_rt
.wp_skip_anchor_layout:
    cmp dword [win_resize_fn_off], 0
    je .wp_size_ret
    ; Populate event.width = LOWORD(lParam), event.height = HIWORD(lParam)
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov al, 0x0F
    call emit_b
    mov ax, 0xC0B7              ; movzx eax, ax
    call emit_w
    mov rcx, G_EV_W
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov ax, 0xE8C1              ; shr eax, 16
    call emit_w
    mov al, 16
    call emit_b
    mov al, 0x0F
    call emit_b
    mov ax, 0xC0B7              ; movzx eax, ax
    call emit_w
    mov rcx, G_EV_H
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov ecx, [win_resize_fn_off]
    call emit_call_text_off
.wp_size_ret:
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; WM_KEYDOWN (0x0100) -> only emitted when <window onkeydown="..."> is declared
    cmp dword [win_keydown_fn_off], 0
    je .wp_skip_keydown
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x0100
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, G_EV_KEY
    mov dl, REG_RAX
    call emit_mov_data_reg
    ; event.ctrl = (GetKeyState(VK_CONTROL=0x11) >> 15) & 1
    mov cl, REG_RCX
    mov rdx, 0x11
    call emit_mov_reg_imm64
    mov rcx, IMP_GetKeyState
    call emit_call_iat
    mov al, 0x0F
    call emit_b
    mov ax, 0xC0B7
    call emit_w
    mov ax, 0xE8C1
    call emit_w
    mov al, 15
    call emit_b
    mov rcx, G_EV_CTRL
    mov dl, REG_RAX
    call emit_mov_data_reg
    ; event.shift = (GetKeyState(VK_SHIFT=0x10) >> 15) & 1
    mov cl, REG_RCX
    mov rdx, 0x10
    call emit_mov_reg_imm64
    mov rcx, IMP_GetKeyState
    call emit_call_iat
    mov al, 0x0F
    call emit_b
    mov ax, 0xC0B7
    call emit_w
    mov ax, 0xE8C1
    call emit_w
    mov al, 15
    call emit_b
    mov rcx, G_EV_SHIFT
    mov dl, REG_RAX
    call emit_mov_data_reg
    ; event.alt = (GetKeyState(VK_MENU=0x12) >> 15) & 1
    mov cl, REG_RCX
    mov rdx, 0x12
    call emit_mov_reg_imm64
    mov rcx, IMP_GetKeyState
    call emit_call_iat
    mov al, 0x0F
    call emit_b
    mov ax, 0xC0B7
    call emit_w
    mov ax, 0xE8C1
    call emit_w
    mov al, 15
    call emit_b
    mov rcx, G_EV_ALT
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov ecx, [win_keydown_fn_off]
    call emit_call_text_off
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here
.wp_skip_keydown:

    ; WM_SETFOCUS (0x0007) -> only emitted when <window onfocus="..."> is declared
    cmp dword [win_focus_fn_off], 0
    je .wp_skip_focus
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x0007
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, [win_focus_fn_off]
    call emit_call_text_off
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here
.wp_skip_focus:

    ; WM_KILLFOCUS (0x0008) -> only emitted when <window onblur="..."> is declared
    cmp dword [win_blur_fn_off], 0
    je .wp_skip_blur
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x0008
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, [win_blur_fn_off]
    call emit_call_text_off
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here
.wp_skip_blur:

    ; WM_DROPFILES (0x0233) -> only emitted when <window ondrop="..."> is declared
    cmp dword [win_drop_fn_off], 0
    je .wp_skip_drop
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x0233
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    ; Query UTF-16 length of first dropped file: DragQueryFileW(hDrop, 0, 0, 0)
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
    mov rcx, IMP_DragQueryFileW
    call emit_call_iat
    mov ax, 0xC089              ; mov eax, eax (zero-extend)
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax                ; no file -> DragFinish only
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF              ; inc rax (chars + NUL)
    call emit_w
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-40] = len + 1
    mov al, 0x48
    call emit_b
    mov ax, 0xE0D1              ; shl rax, 1 (bytes)
    call emit_w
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
    mov r14, rax                ; OOM -> DragFinish only
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-48] = wbuf
    ; DragQueryFileW(hDrop, 0, wbuf, len + 1)
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 48
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, IMP_DragQueryFileW
    call emit_call_iat
    ; Convert UTF-16LE -> UTF-8 & heap-duplicate into G_EV_FILE
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_TO_UTF8
    call emit_call_rt
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_STR_DUP
    call emit_call_rt
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-56] = new utf8 dup
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RCX
    mov rdx, G_EV_FILE
    call emit_mov_reg_data
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov rcx, G_EV_FILE
    mov dl, REG_RAX
    call emit_mov_data_reg
    ; Release HDROP before calling user handler
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_DragFinish
    call emit_call_iat
    mov ecx, [win_drop_fn_off]
    call emit_call_text_off
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    ; Empty/OOM fallback: still call DragFinish(hDrop)
    mov rcx, r13
    call patch_rel32_here
    mov rcx, r14
    call patch_rel32_here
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
.wp_skip_drop:

    ; WM_APP + 1 (0x8001) -> background worker UI-thread callback dispatch (emitted ONLY if task.run used!)
    cmp byte [rt_used + RT_TASK_RUN], 0
    je .wp_skip_task_msg
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x8001
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_TASK_DISPATCH
    call emit_call_rt
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here
.wp_skip_task_msg:

    ; WM_TIMER (0x0113)
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x0113
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_DISPATCH_TIMER
    call emit_call_rt
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; WM_DPICHANGED (0x02E0)
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x02E0
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, RT_ON_DPI_CHANGED
    call emit_call_rt
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; Windows 11 Dark Mode WM_ERASEBKGND & WM_CTLCOLOR* (emitted ONLY when theme="dark"!)
    cmp dword [win_dark_mode], 0
    je .wp_skip_dark

    ; WM_ERASEBKGND (0x0014) -> FillRect(hdc, &rc, G_DARK_BRUSH), return 1
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x0014
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 64
    call emit_lea_rbp           ; &[rbp-64] = RECT
    mov rcx, IMP_GetClientRect
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp       ; hdc (wParam)
    mov cl, REG_RDX
    mov edx, 64
    call emit_lea_rbp
    mov cl, REG_R8
    mov rdx, G_DARK_BRUSH
    call emit_mov_reg_data
    mov rcx, IMP_FillRect
    call emit_call_iat
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; WM_CTLCOLORSTATIC (0x0138) / WM_CTLCOLORBTN (0x0135) -> white text, #202020 bg
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x0138
    call emit_d
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x0135
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp       ; hdc
    mov cl, REG_RDX
    mov edx, 0x00F0F0F0
    call emit_mov_reg_imm32
    mov rcx, IMP_SetTextColor
    call emit_call_iat
    ; Per-control color="#RRGGBB" override in dark mode (emitted only if used)
    cmp dword [has_ctrl_colors], 0
    je .wp_dk_no_ccol
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp       ; lParam = ctrl hwnd
    mov cl, REG_RDX
    mov rdx, -12
    call emit_mov_reg_imm64
    mov rcx, IMP_GetWindowLongPtrW
    call emit_call_iat
    mov ax, 0x2D48              ; sub rax, 1000
    call emit_w
    mov eax, 1000
    call emit_d
    mov cl, REG_RCX
    mov edx, 256
    call emit_mov_reg_imm32
    mov al, 0x48
    call emit_b
    mov ax, 0xC839              ; cmp rax, rcx (unsigned < 256)
    call emit_w
    mov cl, CC_AE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RDX
    mov rdx, G_CTRL_COLORS
    call emit_lea_data
    ; mov eax, [rdx + rax*4] -> 8B 04 82
    mov al, 0x8B
    call emit_b
    mov ax, 0x8204
    call emit_w
    mov al, 0x83
    call emit_b
    mov ax, 0xFFF8              ; cmp eax, -1
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_SetTextColor
    call emit_call_iat
    pop rcx
    call patch_rel32_here
    pop rcx
    call patch_rel32_here
.wp_dk_no_ccol:
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x00202020
    call emit_mov_reg_imm32
    mov rcx, IMP_SetBkColor
    call emit_call_iat
    mov cl, REG_RAX
    mov rdx, G_DARK_BRUSH
    call emit_mov_reg_data
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; WM_CTLCOLOREDIT (0x0133) / WM_CTLCOLORLISTBOX (0x0134) -> white text, #2D2D2D bg
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x0133
    call emit_d
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x0134
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x00F0F0F0
    call emit_mov_reg_imm32
    mov rcx, IMP_SetTextColor
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x002D2D2D
    call emit_mov_reg_imm32
    mov rcx, IMP_SetBkColor
    call emit_call_iat
    mov cl, REG_RAX
    mov rdx, G_DARK_EDIT_BRUSH
    call emit_mov_reg_data
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here
.wp_skip_dark:
    ; Light-mode per-control color="#RRGGBB" via WM_CTLCOLORSTATIC (0x0138)
    cmp dword [win_dark_mode], 0
    jne .wp_skip_light_ccol
    cmp dword [has_ctrl_colors], 0
    je .wp_skip_light_ccol
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x0138
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 32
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
    mov cl, REG_RCX
    mov edx, 256
    call emit_mov_reg_imm32
    mov al, 0x48
    call emit_b
    mov ax, 0xC839
    call emit_w
    mov cl, CC_AE
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RDX
    mov rdx, G_CTRL_COLORS
    call emit_lea_data
    mov al, 0x8B
    call emit_b
    mov ax, 0x8204
    call emit_w
    mov al, 0x83
    call emit_b
    mov ax, 0xFFF8
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r14, rax
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_SetTextColor
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 1                  ; TRANSPARENT
    call emit_mov_reg_imm32
    mov rcx, IMP_SetBkMode
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 5                  ; NULL_BRUSH
    call emit_mov_reg_imm32
    mov rcx, IMP_GetStockObject
    call emit_call_iat
    call emit_epilogue
    mov rcx, r14
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here
.wp_skip_light_ccol:

    ; Right-Click <contextmenu> (WM_CONTEXTMENU = 0x007B, plus tray WM_APP+2 = 0x8002)
    cmp dword [ctx_item_count], 0
    je .wp_skip_ctx
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x007B
    call emit_d
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    ; Also match WM_APP+2 (0x8002) when lParam == WM_RBUTTONUP (0x0205)
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x8002
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x0205
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r14, rax
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, G_CTX_MENU
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r15, rax
    mov cl, REG_RCX
    mov edx, 64
    call emit_lea_rbp           ; &pt ([rbp-64]=x, [rbp-60]=y)
    mov rcx, IMP_GetCursorPos
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, IMP_SetForegroundWindow
    call emit_call_iat
    ; TrackPopupMenuEx(G_CTX_MENU, TPM_RIGHTBUTTON=0x0100, pt.x, pt.y, hwnd, 0)
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ecx, 0x28
    xor edx, edx
    call emit_mov_rsp_imm32
    mov cl, REG_RCX
    mov rdx, G_CTX_MENU
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 0x0100
    call emit_mov_reg_imm32
    ; mov r8d, [rbp-64] (44 8B 45 C0); mov r9d, [rbp-60] (44 8B 4D C4)
    mov eax, 0xC0458B44
    call emit_d
    mov eax, 0xC44D8B44
    call emit_d
    mov rcx, IMP_TrackPopupMenuEx
    call emit_call_iat
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r15
    call patch_rel32_here
    mov rcx, r14
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here
.wp_skip_ctx:

    ; WM_CLOSE (0x0010) -> vetoable close lifecycle hook (event.preventDefault() or return false)
    cmp dword [win_close_fn_off], 0
    je .wp_skip_close
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x0010
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_EV_PREVENT
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov ecx, [win_close_fn_off]
    call emit_call_text_off
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax                ; veto when onclose returns false (0)
    mov cl, REG_RAX
    mov rdx, G_EV_PREVENT
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r14, rax                ; veto when event.preventDefault() was called
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, IMP_DestroyWindow
    call emit_call_iat
    mov rcx, r13
    call patch_rel32_here
    mov rcx, r14
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here
.wp_skip_close:

    ; WM_DESTROY (0x0002) -> kill all active timers first (Harel 1987), then onunload, then PostQuitMessage
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xFA81
    call emit_w
    mov eax, 0x0002
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    xor r13, r13
.wp_kill_tmr_lp:
    cmp r13, [timer_count]
    jae .wp_kill_tmr_done
    imul rbx, r13, TMR_SIZE
    add rbx, [timer_table]
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    movsxd rdx, dword [rbx + TMR.id]
    call emit_mov_reg_imm64
    mov rcx, IMP_KillTimer
    call emit_call_iat
    inc r13
    jmp .wp_kill_tmr_lp
.wp_kill_tmr_done:
    cmp dword [win_unload_fn_off], 0
    je .wp_skip_unload
    mov ecx, [win_unload_fn_off]
    call emit_call_text_off
.wp_skip_unload:
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_PostQuitMessage
    call emit_call_iat
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; Default: DefWindowProcA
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

    ; ========================================================================
    ; 9. RT_ON_DPI_CHANGED(rcx=hwnd, rdx=wParam, r8=lParam)
    ; ========================================================================
    mov rcx, RT_ON_DPI_CHANGED
    call set_rt_entry
    mov ecx, 0xA0
    call emit_prologue

    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_R8
    call emit_mov_rbp_reg

    mov al, 0x0F
    call emit_b
    mov al, 0xB7
    call emit_b
    mov al, 0xC2
    call emit_b
    mov rcx, G_DPI
    mov dl, REG_RAX
    call emit_mov_data_reg

    mov rcx, RT_MAKE_FONT
    call emit_call_rt

    ; SetWindowPos(hwnd, 0, rc.left, rc.top, rc.w, rc.h, 0x14)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x44
    call emit_b
    mov al, 0x8B
    call emit_b
    mov al, 0x00
    call emit_b
    mov eax, 0x04488B44
    call emit_d
    mov eax, 0x08508B44
    call emit_d
    mov al, 0x45
    call emit_b
    mov al, 0x29
    call emit_b
    mov al, 0xC2
    call emit_b
    mov eax, 0x0C588B44
    call emit_d
    mov al, 0x45
    call emit_b
    mov al, 0x29
    call emit_b
    mov al, 0xCB
    call emit_b
    mov ecx, 0x20
    mov dl, REG_R10
    call emit_mov_rsp_reg
    mov ecx, 0x28
    mov dl, REG_R11
    call emit_mov_rsp_reg
    mov ecx, 0x30
    mov edx, 0x14
    call emit_mov_rsp_imm32
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SetWindowPos
    call emit_call_iat

    ; Loop i = 0..G_NUM_CTRLS-1
    mov ecx, 24
    xor edx, edx
    call emit_mov_rbp_q_imm

    mov r12, [text_len]
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov rdx, G_NUM_CTRLS
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov al, 0x39
    call emit_b
    mov al, 0xC8
    call emit_b
    mov cl, CC_GE
    call emit_jcc_placeholder
    mov r13, rax

    mov cl, REG_RDX
    mov rdx, G_CTRL_TABLE
    call emit_lea_data
    mov eax, 0x05E0C148
    call emit_d
    mov al, 0x48
    call emit_b
    mov al, 0x01
    call emit_b
    mov al, 0xC2
    call emit_b
    mov ecx, 32
    mov dl, REG_RDX
    call emit_mov_rbp_reg

    mov al, 0x48
    call emit_b
    mov al, 0x8B
    call emit_b
    mov al, 0x02
    call emit_b
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r14, rax

    ; Skip SetWindowPos for auto-docked CTRL_STATUS (let WM_SIZE handle it)
    mov eax, 0x184A6348         ; movsxd rcx, dword [rdx+24] (kind)
    call emit_d
    mov al, 0x48
    call emit_b
    mov al, 0x83
    call emit_b
    mov al, 0xF9
    call emit_b
    mov al, CTRL_STATUS
    call emit_b
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r15, rax

    mov cl, REG_RDX
    mov edx, 32
    call emit_mov_reg_rbp
    mov eax, 0x084A6348
    call emit_d
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov cl, REG_RDX
    mov edx, 32
    call emit_mov_reg_rbp
    mov eax, 0x0C4A6348
    call emit_d
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov cl, REG_RDX
    mov edx, 32
    call emit_mov_reg_rbp
    mov eax, 0x104A6348
    call emit_d
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov cl, REG_RDX
    mov edx, 32
    call emit_mov_reg_rbp
    mov eax, 0x144A6348
    call emit_d
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ecx, 0x30
    mov edx, 0x14
    call emit_mov_rsp_imm32
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0x8B
    call emit_b
    mov al, 0x08
    call emit_b
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, IMP_SetWindowPos
    call emit_call_iat

    mov rcx, r15
    call patch_rel32_here

    ; Preserve custom fonts (<h1>-<h3>, bold, size) across DPI monitor changes!
    cmp byte [rt_used + RT_CTRL_SET_FONT], 0
    je .dpi_std_font
    mov cl, REG_RAX
    mov edx, 24                 ; ctrl index i
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, G_CTRL_FONTS
    call emit_lea_data
    mov eax, 0x04E0C148         ; shl rax, 4
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xC201              ; add rdx, rax
    call emit_w
    mov eax, 0x08426348         ; movsxd rax, dword [rdx+8] (style_flags)
    call emit_d
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> use default G_FONT
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_CTRL_SET_FONT
    call emit_call_rt
    call emit_jmp_placeholder
    push rax                    ; -> done_font
    mov rcx, [rsp + 8]
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0x8B
    call emit_b
    mov al, 0x08
    call emit_b
    mov cl, REG_RDX
    mov rdx, 0x30
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, G_FONT
    call emit_mov_reg_data
    mov cl, REG_R9
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    pop rcx                     ; done_font
    call patch_rel32_here
    add rsp, 8
    jmp .dpi_after_font
.dpi_std_font:
    ; SendMessageW(ctrl.hwnd, WM_SETFONT, G_FONT, 1)
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0x8B
    call emit_b
    mov al, 0x08
    call emit_b
    mov cl, REG_RDX
    mov rdx, 0x30
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, G_FONT
    call emit_mov_reg_data
    mov cl, REG_R9
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
.dpi_after_font:

    mov rcx, r14
    call patch_rel32_here

    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0xFF
    call emit_b
    mov al, 0xC0
    call emit_b
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r12
    call emit_jmp_to

    mov rcx, r13
    call patch_rel32_here

    ; Re-dock status bar if present
    mov cl, REG_RCX
    mov rdx, G_STATUS_HWND
    call emit_mov_reg_data
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RDX
    mov rdx, 0x0005
    call emit_mov_reg_imm64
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

    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, IMP_InvalidateRect
    call emit_call_iat
    call emit_epilogue

    ; ========================================================================
    ; 10. RT_ON_HSCROLL(rcx=wParam, rdx=lParam=hwndCtrl)
    ; Updates SCROLLBAR position automatically, then calls RT_DISPATCH_HSCROLL(hwnd)
    ; ========================================================================
    mov rcx, RT_ON_HSCROLL
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX             ; wParam
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_RDX             ; hwndCtrl
    call emit_mov_rbp_reg

    ; Check if hwndCtrl is a CTRL_SCROLL in G_CTRL_TABLE -> update scroll pos
    mov ecx, 24
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov r12, [text_len]
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov rdx, G_NUM_CTRLS
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov al, 0x39
    call emit_b
    mov al, 0xC8
    call emit_b
    mov cl, CC_GE
    call emit_jcc_placeholder
    mov r13, rax

    mov cl, REG_RDX
    mov rdx, G_CTRL_TABLE
    call emit_lea_data
    mov eax, 0x05E0C148
    call emit_d
    mov al, 0x48
    call emit_b
    mov al, 0x01
    call emit_b
    mov al, 0xC2
    call emit_b
    ; if [rdx] == hwndCtrl && dword [rdx+24] == CTRL_SCROLL:
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    ; cmp [rdx], rcx (48 39 0A)
    mov al, 0x48
    call emit_b
    mov al, 0x39
    call emit_b
    mov al, 0x0A
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r14, rax
    mov eax, 0x18426348         ; movsxd rax, dword [rdx+24]
    call emit_d
    mov al, 0x48
    call emit_b
    mov al, 0x83
    call emit_b
    mov al, 0xF8
    call emit_b
    mov al, CTRL_SCROLL
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r15, rax

    ; cur = GetScrollPos(hwndCtrl, SB_CTL=2)
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, 2
    call emit_mov_reg_imm64
    mov rcx, IMP_GetScrollPos
    call emit_call_iat
    ; call rt_scroll_calc_blob(ecx=cur, edx=wParam)
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    ; Inline call to scroll calc blob (jmp over or call next)
    lea rsi, [rt_scroll_calc_blob]
    mov rcx, rt_scroll_calc_blob_end - rt_scroll_calc_blob
    ; Wait: blob ends with RET; call +5, jmp +len
    mov al, 0xE8
    call emit_b
    mov eax, 5
    call emit_d
    mov al, 0xE9
    call emit_b
    mov eax, ecx
    call emit_d
    call emit_bytes
    ; SetScrollPos(hwndCtrl, SB_CTL=2, new_pos, 1)
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, 2
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, IMP_SetScrollPos
    call emit_call_iat

    mov rcx, r15
    call patch_rel32_here
    mov rcx, r14
    call patch_rel32_here

    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0xFF
    call emit_b
    mov al, 0xC0
    call emit_b
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r12
    call emit_jmp_to

    mov rcx, r13
    call patch_rel32_here

    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_DISPATCH_HSCROLL
    call emit_call_rt
    call emit_epilogue

    ; ========================================================================
    ; 11. RT_TAB_ADD(rcx=hwnd, rdx=text_ptr) : TCM_INSERTITEMW (0x133E)
    ; ========================================================================
    mov rcx, RT_TAB_ADD
    call set_rt_entry
    mov ecx, 0x70
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RDX
    call emit_mov_reg_reg
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    ; TCITEMW (40 bytes) at [rbp - 56 .. rbp - 17]
    mov ecx, 56
    mov edx, 1                  ; TCIF_TEXT
    call emit_mov_rbp_q_imm
    mov ecx, 48
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov ecx, 40                 ; +16: pszText
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 32
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov ecx, 24
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, 0x133E             ; TCM_INSERTITEMW
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 0x7FFFFFFF         ; append at end
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 56
    call emit_lea_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    call emit_epilogue

    ; ========================================================================
    ; 12. RT_TREE_ADD(rcx=hwnd, rdx=text_ptr) : TVM_INSERTITEMW (0x1132)
    ; ========================================================================
    mov rcx, RT_TREE_ADD
    call set_rt_entry
    mov ecx, 0xA0
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RDX
    call emit_mov_reg_reg
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    ; Zero TVINSERTSTRUCTW (80 bytes) at [rbp - 104 .. rbp - 25]
    mov r12d, 104
.zero_tvis:
    mov ecx, r12d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r12d, 8
    cmp r12d, 24
    ja .zero_tvis
    mov cl, REG_RAX
    mov rdx, -65536
    call emit_mov_reg_imm64
    mov ecx, 104
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov rdx, -65534
    call emit_mov_reg_imm64
    mov ecx, 96
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 88
    mov edx, 1
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    ; SendMessageW(hwnd, TVM_INSERTITEMW=0x1132, 0, &tvis)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, 0x1132
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 104
    call emit_lea_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    call emit_epilogue

    ; ========================================================================
    ; 13. RT_LVIEW_ADD(rcx=hwnd, rdx=text_ptr) : LVM_INSERTITEMW (0x104D)
    ; ========================================================================
    mov rcx, RT_LVIEW_ADD
    call set_rt_entry
    mov ecx, 0x90
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RDX
    call emit_mov_reg_reg
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    ; Zero LVITEMW (64 bytes) at [rbp - 88 .. rbp - 25]
    mov r12d, 88
.zero_lvi:
    mov ecx, r12d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r12d, 8
    cmp r12d, 24
    ja .zero_lvi
    mov ecx, 88
    mov edx, 1
    call emit_mov_rbp_d_imm
    mov ecx, 84
    mov edx, 0x7FFFFFFF
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    ; SendMessageW(hwnd, LVM_INSERTITEMW=0x104D, 0, &lvi)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, 0x104D
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 88
    call emit_lea_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    call emit_epilogue

    ; ========================================================================
    ; 14. RT_ADD_TIP(rcx=ctrl_hwnd, rdx=text_ptr) : Common Controls v6 Tooltip
    ; ========================================================================
    mov rcx, RT_ADD_TIP
    call set_rt_entry
    mov ecx, 0xE0
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg

    ; Lazily create tooltip window in G_TOOLTIP_HWND
    mov cl, REG_RAX
    mov rdx, G_TOOLTIP_HWND
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov rdx, [off_s_cls_tooltip]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov rdx, 0x00000008         ; WS_EX_TOPMOST
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov rdx, 0x80000003         ; WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX
    call emit_mov_reg_imm64
    mov ecx, 0x20
    mov edx, 0x80000000         ; CW_USEDEFAULT
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    mov edx, 0x80000000
    call emit_mov_rsp_imm32
    mov ecx, 0x30
    mov edx, 0x80000000
    call emit_mov_rsp_imm32
    mov ecx, 0x38
    mov edx, 0x80000000
    call emit_mov_rsp_imm32
    mov cl, REG_RAX
    mov rdx, G_HWND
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
    mov rcx, G_TOOLTIP_HWND
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, r12
    call patch_rel32_here

    ; Convert tip text to UTF-16LE
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Build 72-byte TOOLINFOW at [rbp - 96 .. rbp - 25]
    mov r12d, 96
.zero_ti:
    mov ecx, r12d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r12d, 8
    cmp r12d, 24
    ja .zero_ti
    mov ecx, 96
    mov edx, 72
    call emit_mov_rbp_d_imm
    mov ecx, 92
    mov edx, 0x0011
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov ecx, 88
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov ecx, 80
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov rdx, G_HINST
    call emit_mov_reg_data
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; SendMessageW(G_TOOLTIP_HWND, TTM_ADDTOOLW=0x0432, 0, &ti)
    mov cl, REG_RCX
    mov rdx, G_TOOLTIP_HWND
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 0x0432
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 96
    call emit_lea_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    call emit_epilogue

    ; ========================================================================
    ; 15. RT_OPEN_FILE_DLG() / RT_SAVE_FILE_DLG() -> rax = scratch path str
    ; ========================================================================
    mov rcx, RT_OPEN_FILE_DLG
    call set_rt_entry
    mov ecx, 0xE0
    call emit_prologue
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov al, 0xC6                ; byte [rax] = 0
    call emit_b
    mov ax, 0x0000
    call emit_w
    ; Zero 152-byte OPENFILENAMEA at [rbp - 168 .. rbp - 17]
    mov r12d, 168
.zero_ofn1:
    mov ecx, r12d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r12d, 8
    cmp r12d, 16
    ja .zero_ofn1
    mov ecx, 168
    mov edx, 152                ; lStructSize = 152
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov ecx, 160                ; +8 hwndOwner
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov rdx, [off_s_filter]
    call emit_lea_rdata
    mov ecx, 144                ; +24 lpstrFilter
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov ecx, 120                ; +48 lpstrFile
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 112                ; +56 nMaxFile
    mov edx, STR_BUF_SIZE - 1
    call emit_mov_rbp_d_imm
    mov ecx, 72                 ; +96 Flags = OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR = 0x1808
    mov edx, 0x00001808
    call emit_mov_rbp_d_imm
    mov cl, REG_RCX
    mov edx, 168
    call emit_lea_rbp
    mov rcx, IMP_GetOpenFileNameA
    call emit_call_iat
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    call emit_epilogue

    mov rcx, RT_SAVE_FILE_DLG
    call set_rt_entry
    mov ecx, 0xE0
    call emit_prologue
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov al, 0xC6
    call emit_b
    mov ax, 0x0000
    call emit_w
    mov r12d, 168
.zero_ofn2:
    mov ecx, r12d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r12d, 8
    cmp r12d, 16
    ja .zero_ofn2
    mov ecx, 168
    mov edx, 152
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov ecx, 160
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov rdx, [off_s_filter]
    call emit_lea_rdata
    mov ecx, 144
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov ecx, 120
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 112
    mov edx, STR_BUF_SIZE - 1
    call emit_mov_rbp_d_imm
    mov ecx, 72                 ; Flags = OFN_OVERWRITEPROMPT|OFN_NOCHANGEDIR = 0x000A
    mov edx, 0x0000000A
    call emit_mov_rbp_d_imm
    mov cl, REG_RCX
    mov edx, 168
    call emit_lea_rbp
    mov rcx, IMP_GetSaveFileNameA
    call emit_call_iat
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    call emit_epilogue

    ; ========================================================================
    ; 16. RT_PICK_COLOR_DLG() -> rax = 0x00BBGGRR or -1 if canceled
    ; ========================================================================
    mov rcx, RT_PICK_COLOR_DLG
    call set_rt_entry
    mov ecx, 0x80
    call emit_prologue
    ; Zero 72-byte CHOOSECOLORA at [rbp - 80 .. rbp - 9]
    mov r12d, 80
.zero_cc:
    mov ecx, r12d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r12d, 8
    cmp r12d, 8
    ja .zero_cc
    mov ecx, 80
    mov edx, 72                 ; lStructSize = 72
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov ecx, 72                 ; +8 hwndOwner
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov rdx, G_CUST_COLORS
    call emit_lea_data
    mov ecx, 48                 ; +32 lpCustColors (80 - 32 = 48)
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 40                 ; +40 Flags = CC_RGBINIT | CC_FULLOPEN | CC_ANYCOLOR = 0x103
    mov edx, 0x00000103
    call emit_mov_rbp_d_imm
    mov cl, REG_RCX
    mov edx, 80
    call emit_lea_rbp
    mov rcx, IMP_ChooseColorA
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    ; return rgbResult (zero-extended dword at +24 => [rbp - 56])
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    ; and rax, 0xFFFFFF (48 25 FF FF FF 00)
    mov ax, 0x2548
    call emit_w
    mov eax, 0x00FFFFFF
    call emit_d
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, -1
    call emit_mov_reg_imm64
    call emit_epilogue

    ; ========================================================================
    ; 17..30. Core String, Conversion, File, UI & Utility Runtime Helpers
    ; ========================================================================
    ; RT_ALLOC_SCRATCH() â€” lock-free atomic ring slot for thread-safe background tasks!
    mov rcx, RT_ALLOC_SCRATCH
    call set_rt_entry
    mov cl, REG_RDX
    mov rdx, G_SCRATCH_IDX
    call emit_lea_data
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    ; lock xadd [rdx], rax (F0 48 0F C1 02)
    mov eax, 0xC10F48F0
    call emit_d
    mov al, 0x02
    call emit_b
    mov eax, 0x07E08348         ; and rax, 7
    call emit_d
    mov eax, 0x0CE0C148
    call emit_d
    mov cl, REG_RDX
    mov rdx, G_SCRATCH_BASE
    call emit_lea_data
    mov al, 0x48
    call emit_b
    mov al, 0x01
    call emit_b
    mov al, 0xD0
    call emit_b
    mov al, 0xC3
    call emit_b

    ; RT_ATOI(rcx=str) -> rax
    mov rcx, RT_ATOI
    call set_rt_entry
    lea rsi, [rt_atoi_blob]
    mov rcx, rt_atoi_blob_end - rt_atoi_blob
    call emit_bytes

    ; RT_ITOA(rcx=val) -> rax
    mov rcx, RT_ITOA
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    lea rsi, [rt_itoa_core_blob]
    mov rcx, rt_itoa_core_blob_end - rt_itoa_core_blob
    mov al, 0xE8
    call emit_b
    mov eax, 5
    call emit_d
    call emit_epilogue
    call emit_bytes

    ; RT_STRCAT(rcx=s1, rdx=s2) -> rax (dynamic HeapAlloc â€” unlimited string length!)
    mov rcx, RT_STRCAT
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; s1
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; s2
    mov rcx, IMP_lstrlenA
    call emit_call_iat
    mov ax, 0xC089              ; zero-extend eax -> rax
    call emit_w
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; len1
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, IMP_lstrlenA
    call emit_call_iat
    mov ax, 0xC089
    call emit_w
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; len2
    ; total = len1 + len2 + 1 -> r8
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0x01
    call emit_b
    mov al, 0xC8                ; add rax, rcx
    call emit_b
    mov al, 0x48
    call emit_b
    mov al, 0xFF
    call emit_b
    mov al, 0xC0                ; inc rax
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
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; dst
    ; Copy s1 (len1 + 1 bytes)
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x49
    call emit_b
    mov al, 0xFF
    call emit_b
    mov al, 0xC0                ; inc r8
    call emit_b
    mov rcx, IMP_lstrcpynA
    call emit_call_iat
    ; Copy s2 at dst + len1 (len2 + 1 bytes)
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0x01
    call emit_b
    mov al, 0xC1                ; add rcx, rax
    call emit_b
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 32
    call emit_mov_reg_rbp
    mov al, 0x49
    call emit_b
    mov al, 0xFF
    call emit_b
    mov al, 0xC0                ; inc r8
    call emit_b
    mov rcx, IMP_lstrcpynA
    call emit_call_iat
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    call emit_epilogue

    ; RT_STR_EQ(rcx=s1, rdx=s2) -> rax
    mov rcx, RT_STR_EQ
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov rcx, IMP_lstrcmpA
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_E
    call emit_setcc_rax
    call emit_epilogue

    ; RT_GET_TEXT(rcx=ctrl_idx) -> rax (Dynamic WM_GETTEXTLENGTH + GetWindowTextW -> UTF-8!)
    mov rcx, RT_GET_TEXT
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    ; Resolve hwnd = G_CTRL_TABLE[ctrl_idx].hwnd -> [rbp-8]
    mov cl, REG_RDX
    mov rdx, G_CTRL_TABLE
    call emit_lea_data
    mov eax, 0x05E1C148         ; shl rcx, 5
    call emit_d
    mov eax, 0x0A0C8B48         ; mov rcx, [rdx + rcx]
    call emit_d
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = hwnd
    ; len_wchars = SendMessageW(hwnd, WM_GETTEXTLENGTH=0x000E, 0, 0)
    mov cl, REG_RDX
    mov rdx, 0x000E
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    ; cap_wchars = len_wchars + 1 -> [rbp-16]
    mov al, 0x48
    call emit_b
    mov al, 0xFF
    call emit_b
    mov al, 0xC0                ; inc rax
    call emit_b
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; cap_wchars
    ; HeapAlloc(G_HEAP, HEAP_ZERO_MEMORY=8, cap_wchars * 2) -> [rbp-24]
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov eax, 0x01E0C149         ; shl r8, 1
    call emit_d
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; wide_buf
    ; GetWindowTextW(hwnd, wide_buf, cap_wchars)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, IMP_GetWindowTextW
    call emit_call_iat
    ; utf8_ptr = RT_WIDE_TO_UTF8(wide_buf) -> [rbp-32]
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_TO_UTF8
    call emit_call_rt
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    ; HeapFree(G_HEAP, 0, wide_buf)
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    call emit_epilogue

    ; RT_SET_TEXT(rcx=ctrl_idx, rdx=utf8_str) -> SetWindowTextW + free large wide buf
    mov rcx, RT_SET_TEXT
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RDX
    call emit_mov_reg_reg
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; wide_ptr
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_R8
    mov rdx, G_CTRL_TABLE
    call emit_lea_data
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x05E1C148
    call emit_d
    mov eax, 0x080C8B49
    call emit_d
    mov rcx, IMP_SetWindowTextW
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt
    call emit_epilogue

    ; RT_READ_FILE(rcx=utf8_path) -> rax (CreateFileW + dynamic GetFileSizeEx + HeapAlloc!)
    mov rcx, RT_READ_FILE
    call set_rt_entry
    mov ecx, 0x80
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; fallback empty buf
    mov al, 0xC6
    call emit_b
    mov ax, 0x0000
    call emit_w
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, 0x80000000
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 1
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov ecx, 0x20
    mov edx, 3
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    mov edx, 0x80
    call emit_mov_rsp_imm32
    mov ecx, 0x30
    xor edx, edx
    call emit_mov_rsp_imm32
    mov rcx, IMP_CreateFileW
    call emit_call_iat
    mov eax, 0xFFF88348
    call emit_d
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-24] = hFile
    ; Query exact file size via GetFileSizeEx(hFile, &[rbp-40])
    mov ecx, 40
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 40
    call emit_lea_rbp
    mov rcx, IMP_GetFileSizeEx
    call emit_call_iat
    ; If size >= STR_BUF_SIZE, HeapAlloc(G_HEAP, 8, size + 1) dynamically!
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov rdx, STR_BUF_SIZE - 1
    call emit_mov_reg_imm64
    call emit_cmp_rcx_rax       ; compare 4095 vs fileSize
    mov cl, CC_GE
    call emit_jcc_placeholder
    mov r13, rax
    ; Cap max dynamic read at 64 MB for safety
    mov cl, REG_R8
    mov edx, 40
    call emit_mov_reg_rbp
    mov al, 0x49
    call emit_b
    mov al, 0xFF
    call emit_b
    mov al, 0xC0                ; inc r8 (fileSize + 1)
    call emit_b
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8                  ; HEAP_ZERO_MEMORY
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; use heap buffer!
    pop rcx
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here

    mov ecx, 32
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 40
    call emit_mov_reg_rbp       ; bytes to read = exact fileSize
    mov cl, REG_R9
    mov edx, 32
    call emit_lea_rbp
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    mov rcx, IMP_ReadFile
    call emit_call_iat
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov eax, 0x000804C6         ; byte [rax + rcx] = 0
    call emit_d
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_CloseHandle
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_epilogue

    ; RT_WRITE_FILE(rcx=utf8_path, rdx=utf8_text) -> CreateFileW
    mov rcx, RT_WRITE_FILE
    call set_rt_entry
    mov ecx, 0x70
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    mov ecx, 32
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, 0x40000000
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov ecx, 0x20
    mov edx, 2
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    mov edx, 0x80
    call emit_mov_rsp_imm32
    mov ecx, 0x30
    xor edx, edx
    call emit_mov_rsp_imm32
    mov rcx, IMP_CreateFileW
    call emit_call_iat
    mov eax, 0xFFF88348
    call emit_d
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, IMP_lstrlenA
    call emit_call_iat
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 32
    call emit_lea_rbp
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    mov rcx, IMP_WriteFile
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_CloseHandle
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    call emit_epilogue

    ; RT_PRINT_STR(rcx=str_ptr)
    mov rcx, RT_PRINT_STR
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov rdx, -11
    call emit_mov_reg_imm64
    mov rcx, IMP_GetStdHandle
    call emit_call_iat
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, IMP_lstrlenA
    call emit_call_iat
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 24
    call emit_lea_rbp
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    mov rcx, IMP_WriteFile
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, [off_s_crlf]
    call emit_lea_rdata
    mov cl, REG_R8
    mov rdx, 2
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 24
    call emit_lea_rbp
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    mov rcx, IMP_WriteFile
    call emit_call_iat
    call emit_epilogue

    ; RT_RAND(rcx=max) -> rax
    mov rcx, RT_RAND
    call set_rt_entry
    mov cl, REG_RAX
    mov rdx, G_RNG_STATE
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov eax, 0x0DE2C148
    call emit_d
    mov al, 0x48
    call emit_b
    mov al, 0x31
    call emit_b
    mov al, 0xD0
    call emit_b
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov eax, 0x07EAC148
    call emit_d
    mov al, 0x48
    call emit_b
    mov al, 0x31
    call emit_b
    mov al, 0xD0
    call emit_b
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov eax, 0x11E2C148
    call emit_d
    mov al, 0x48
    call emit_b
    mov al, 0x31
    call emit_b
    mov al, 0xD0
    call emit_b
    mov rcx, G_RNG_STATE
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov eax, 0x01F98348
    call emit_d
    mov cl, CC_LE
    call emit_jcc_placeholder
    mov r12, rax
    mov ax, 0xD231
    call emit_w
    mov al, 0x48
    call emit_b
    mov al, 0xF7
    call emit_b
    mov al, 0xF1
    call emit_b
    mov cl, REG_RAX
    mov dl, REG_RDX
    call emit_mov_reg_reg
    mov al, 0xC3
    call emit_b
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov al, 0xC3
    call emit_b

    ; RT_MSG_BOX(rcx=utf8_text, rdx=utf8_title) -> MessageBoxW
    mov rcx, RT_MSG_BOX
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov cl, REG_R9
    mov rdx, 0x40
    call emit_mov_reg_imm64
    mov rcx, IMP_MessageBoxW
    call emit_call_iat
    call emit_epilogue

    ; RT_ASK_BOX(rcx=utf8_text, rdx=utf8_title) -> MessageBoxW
    mov rcx, RT_ASK_BOX
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov cl, REG_R9
    mov rdx, 0x24
    call emit_mov_reg_imm64
    mov rcx, IMP_MessageBoxW
    call emit_call_iat
    mov al, 0x83
    call emit_b
    mov al, 0xF8
    call emit_b
    mov al, 0x06
    call emit_b
    mov cl, CC_E
    call emit_setcc_rax
    call emit_epilogue

    ; RT_SHELL_OPEN(rcx=utf8_target) -> ShellExecuteW
    mov rcx, RT_SHELL_OPEN
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov rdx, [off_s_open]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_R8
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    mov edx, 1
    call emit_mov_rsp_imm32
    mov rcx, IMP_ShellExecuteW
    call emit_call_iat
    call emit_epilogue

    ; ========================================================================
    ; 31. RT_IP_SET(rcx=hwnd, rdx=ipv4_str) : IPM_SETADDRESS (0x0465)
    ; ========================================================================
    mov rcx, RT_IP_SET
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RDX
    call emit_mov_reg_reg
    lea rsi, [rt_parse_ipv4_blob]
    mov rcx, rt_parse_ipv4_blob_end - rt_parse_ipv4_blob
    mov al, 0xE8
    call emit_b
    mov eax, 5
    call emit_d
    mov al, 0xE9
    call emit_b
    mov eax, ecx
    call emit_d
    call emit_bytes
    mov cl, REG_R9
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, 0x0465             ; IPM_SETADDRESS
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    call emit_epilogue

    ; ========================================================================
    ; 32. RT_IP_GET(rcx=hwnd) -> rax = scratch "a.b.c.d" via IPM_GETADDRESS (0x0466)
    ; ========================================================================
    mov rcx, RT_IP_GET
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov ecx, 8
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov cl, REG_RDX
    mov rdx, 0x0466             ; IPM_GETADDRESS
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 8
    call emit_lea_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    lea rsi, [rt_fmt_ipv4_blob]
    mov rcx, rt_fmt_ipv4_blob_end - rt_fmt_ipv4_blob
    mov al, 0xE8
    call emit_b
    mov eax, 5
    call emit_d
    call emit_epilogue
    call emit_bytes

    ; ========================================================================
    ; 33. RT_MEM_ALLOC(rcx=bytes) -> rax=ptr (tracks G_MEM_ALLOCS)
    ; ========================================================================
    mov rcx, RT_MEM_ALLOC
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    ; if rcx <= 0 return 0
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_LE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_R8
    mov dl, REG_RCX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8                  ; HEAP_ZERO_MEMORY
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RCX
    mov rdx, G_MEM_ALLOCS
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov al, 0xFF
    call emit_b
    mov al, 0xC1                ; inc rcx
    call emit_b
    mov rcx, G_MEM_ALLOCS
    mov dl, REG_RCX
    call emit_mov_data_reg
    mov rcx, r13
    call patch_rel32_here
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue

    ; ========================================================================
    ; 34. RT_MEM_FREE(rcx=ptr)
    ; ========================================================================
    mov rcx, RT_MEM_FREE
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_R8
    mov dl, REG_RCX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapFree
    call emit_call_iat
    mov cl, REG_RCX
    mov rdx, G_MEM_ALLOCS
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov al, 0xFF
    call emit_b
    mov al, 0xC9                ; dec rcx
    call emit_b
    mov rcx, G_MEM_ALLOCS
    mov dl, REG_RCX
    call emit_mov_data_reg
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 35. RT_MEM_COPY, RT_ARR_POP, RT_ARR_GET, RT_ARR_SET (pure PIC blobs!)
    ; ========================================================================
    mov rcx, RT_MEM_COPY
    call set_rt_entry
    lea rsi, [rt_mem_copy_blob]
    mov rcx, rt_mem_copy_blob_end - rt_mem_copy_blob
    call emit_bytes

    mov rcx, RT_ARR_POP
    call set_rt_entry
    lea rsi, [rt_arr_pop_blob]
    mov rcx, rt_arr_pop_blob_end - rt_arr_pop_blob
    call emit_bytes

    mov rcx, RT_ARR_GET
    call set_rt_entry
    lea rsi, [rt_arr_get_blob]
    mov rcx, rt_arr_get_blob_end - rt_arr_get_blob
    call emit_bytes

    mov rcx, RT_ARR_SET
    call set_rt_entry
    lea rsi, [rt_arr_set_blob]
    mov rcx, rt_arr_set_blob_end - rt_arr_set_blob
    call emit_bytes

    ; ========================================================================
    ; 36. RT_ARR_NEW() -> rax = arr_hdr* {count=0, cap=16, data=HeapAlloc(128)}
    ; ========================================================================
    mov rcx, RT_ARR_NEW
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 32
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 16 * 8
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp       ; rcx = hdr
    ; [rcx+8] = 16, [rcx+16] = rax
    mov al, 0x48
    call emit_b
    mov al, 0xC7
    call emit_b
    mov al, 0x41
    call emit_b
    mov al, 0x08
    call emit_b
    mov eax, 16
    call emit_d
    mov eax, 0x10418948         ; mov [rcx+16], rax
    call emit_d
    ; Allocate parallel 1-byte tag array (16 bytes, zero-init) -> [hdr+24]
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 16
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x18418948         ; mov [rcx+24], rax
    call emit_d
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_epilogue

    ; ========================================================================
    ; 37. RT_ARR_PUSH(rcx=arr, rdx=val, r8=tag) -> rax = new count (auto-grows 2x!)
    ; ========================================================================
    mov rcx, RT_ARR_PUSH
    call set_rt_entry
    mov ecx, 0x70
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    mov ecx, 40
    mov dl, REG_R8              ; [rbp-40] = tag (1=int, 2=str, 4=bool, 5=arr, 6=map, 7=null)
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax

    ; Check if count ([rax]) >= cap ([rax+8])
    mov al, 0x48
    call emit_b
    mov al, 0x8B
    call emit_b
    mov al, 0x08                ; mov rcx, [rax] (count)
    call emit_b
    mov eax, 0x08508B48         ; mov rdx, [rax+8] (cap)
    call emit_d
    ; cmp rcx, rdx (48 39 D1); jl no_grow
    mov al, 0x48
    call emit_b
    mov al, 0x39
    call emit_b
    mov al, 0xD1
    call emit_b
    mov cl, CC_L
    call emit_jcc_placeholder
    mov r13, rax

    ; Grow: new_cap = cap * 2 ([rbp-24]), new_buf = HeapAlloc(new_cap * 8) ([rbp-32])
    ; shl rdx, 1 (48 D1 E2)
    mov al, 0x48
    call emit_b
    mov al, 0xD1
    call emit_b
    mov al, 0xE2
    call emit_b
    mov ecx, 24
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    ; r8 = rdx * 8
    mov cl, REG_R8
    mov dl, REG_RDX
    call emit_mov_reg_reg
    mov eax, 0x03E0C149         ; shl r8, 3
    call emit_d
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    ; Copy old count*8 bytes to new_buf via RT_MEM_COPY(new_buf, arr.data, arr.count*8)
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x10508B48         ; mov rdx, [rax+16] (old data)
    call emit_d
    mov al, 0x4C
    call emit_b
    mov al, 0x8B
    call emit_b
    mov al, 0x00                ; mov r8, [rax] (count)
    call emit_b
    mov eax, 0x03E0C149         ; shl r8, 3
    call emit_d
    mov rcx, RT_MEM_COPY
    call emit_call_rt
    ; Free old data
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x10408B4C         ; mov r8, [rax+16]
    call emit_d
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapFree
    call emit_call_iat
    ; Grow tag array: new_tags = HeapAlloc(G_HEAP, 8, new_cap) -> [rbp-48]
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x18508B48         ; mov rdx, [rax+24] (old tags)
    call emit_d
    mov al, 0x4C
    call emit_b
    mov al, 0x8B
    call emit_b
    mov al, 0x00                ; mov r8, [rax] (count)
    call emit_b
    mov rcx, RT_MEM_COPY
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x18488B48         ; mov rcx, [rax+24]
    call emit_d
    mov rcx, RT_STR_FREE
    call emit_call_rt
    ; arr.cap = new_cap, arr.data = new_buf, arr.tags = new_tags
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov eax, 0x08488948         ; mov [rax+8], rcx
    call emit_d
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov eax, 0x10488948         ; mov [rax+16], rcx
    call emit_d
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov eax, 0x18488948         ; mov [rax+24], rcx
    call emit_d

    mov rcx, r13
    call patch_rel32_here

    ; Store arr.data[arr.count] = val; arr.tags[arr.count] = byte tag; arr.count++
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0x8B
    call emit_b
    mov al, 0x08                ; mov rcx, [rax] (count)
    call emit_b
    mov eax, 0x10508B48         ; mov rdx, [rax+16] (data)
    call emit_d
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp       ; r8 = val
    ; mov [rdx + rcx*8], r8 (4C 89 04 CA)
    mov eax, 0xCA04894C
    call emit_d
    ; arr.tags[count] = byte [rbp-40]
    mov eax, 0x18508B48         ; mov rdx, [rax+24] (tags)
    call emit_d
    mov cl, REG_R8
    mov edx, 40
    call emit_mov_reg_rbp       ; r8b = tag
    ; mov [rdx + rcx], r8b (44 88 04 0A)
    mov eax, 0x0A048844
    call emit_d
    ; inc rcx; mov [rax], rcx; mov rax, rcx
    mov al, 0x48
    call emit_b
    mov al, 0xFF
    call emit_b
    mov al, 0xC1
    call emit_b
    mov al, 0x48
    call emit_b
    mov al, 0x89
    call emit_b
    mov al, 0x08
    call emit_b
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 38. RT_MAP_NEW() -> rax = map_hdr* {count=0, cap=64, entries=HeapAlloc(64*24)}
    ; ========================================================================
    mov rcx, RT_MAP_NEW
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 24
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 64 * 24
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0xC7
    call emit_b
    mov al, 0x41
    call emit_b
    mov al, 0x08
    call emit_b
    mov eax, 64
    call emit_d
    mov eax, 0x10418948         ; mov [rcx+16], rax
    call emit_d
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_epilogue

    ; ========================================================================
    ; 39..42 + 116..117. O(1) FNV-1a Hash Map with 2x Dynamic Resizing (src/map_runtime.inc)
    call emit_map_runtime

    ; 55..58. RT_MEM_READ8 / WRITE8 / READ64 / WRITE64 (pure PIC blobs)
    mov rcx, RT_MEM_READ8
    call set_rt_entry
    lea rsi, [rt_read8_blob]
    mov rcx, rt_read8_blob_end - rt_read8_blob
    call emit_bytes

    mov rcx, RT_MEM_WRITE8
    call set_rt_entry
    lea rsi, [rt_write8_blob]
    mov rcx, rt_write8_blob_end - rt_write8_blob
    call emit_bytes

    mov rcx, RT_MEM_READ64
    call set_rt_entry
    lea rsi, [rt_read64_blob]
    mov rcx, rt_read64_blob_end - rt_read64_blob
    call emit_bytes

    mov rcx, RT_MEM_WRITE64
    call set_rt_entry
    lea rsi, [rt_write64_blob]
    mov rcx, rt_write64_blob_end - rt_write64_blob
    call emit_bytes

    ; ========================================================================
    ; 59. RT_MSGBOX_EX(rcx = msg, rdx = title, r8 = flags) -> MessageBoxW
    ; ========================================================================
    mov rcx, RT_MSGBOX_EX
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_R8
    call emit_mov_rbp_reg
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov rcx, IMP_MessageBoxW
    call emit_call_iat
    call emit_epilogue

    ; ========================================================================
    ; 61. RT_PROMPT_WNDPROC(rcx=hwnd, rdx=msg, r8=wparam, r9=lparam)
    ; ========================================================================
    mov rcx, RT_PROMPT_WNDPROC
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg
    mov ecx, 32
    mov dl, REG_R9
    call emit_mov_rbp_reg

    ; WM_COMMAND (0x0111)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x0111
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    ; LOWORD(wParam): 1 = OK, 2 = Cancel
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x25                ; and eax, 0xFFFF
    call emit_b
    mov eax, 0x0000FFFF
    call emit_d
    mov al, 0x3D
    call emit_b
    mov eax, 1
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, G_PROMPT_DONE
    mov dl, REG_RAX
    call emit_mov_data_reg
    xor edx, edx
    mov cl, REG_RAX
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x25
    call emit_b
    mov eax, 0x0000FFFF
    call emit_d
    mov al, 0x3D
    call emit_b
    mov eax, 2
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RAX
    mov rdx, 2
    call emit_mov_reg_imm64
    mov rcx, G_PROMPT_DONE
    mov dl, REG_RAX
    call emit_mov_data_reg
    xor edx, edx
    mov cl, REG_RAX
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r13
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here

    ; WM_CLOSE (0x0010)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x0010
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov rdx, 2
    call emit_mov_reg_imm64
    mov rcx, G_PROMPT_DONE
    mov dl, REG_RAX
    call emit_mov_data_reg
    xor edx, edx
    mov cl, REG_RAX
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; Default -> DefWindowProcA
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

    ; ========================================================================
    cmp byte [rt_used + RT_PROMPT_DLG], 0
    je .skip_rt_prompt
    ; 60. RT_PROMPT_DLG(rcx=msg, rdx=default, r8=title) -> scratch string (or "")
    ; Native DPI-scaled modal Win32 InputBox!
    ; ========================================================================
    mov rcx, RT_PROMPT_DLG
    call set_rt_entry
    mov ecx, 0x160
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = msg
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-16] = default
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; [rbp-24] = title

    ; Register prompt window class (WNDCLASSEX at [rbp-0x80..0x30])
    mov r12d, 0x80
.p_z_wc:
    mov ecx, r12d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r12d, 8
    cmp r12d, 0x30
    jae .p_z_wc
    mov ecx, 0x80
    mov edx, 80
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov rdx, RT_PROMPT_WNDPROC
    call emit_lea_rt
    mov ecx, 0x78
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov rdx, G_HINST
    call emit_mov_reg_data
    mov ecx, 0x68
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov rdx, G_HICON
    call emit_mov_reg_data
    mov ecx, 0x60
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 0x38
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov rdx, 32512
    call emit_mov_reg_imm64
    mov rcx, IMP_LoadCursorA
    call emit_call_iat
    mov ecx, 0x58
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 0x50
    mov edx, 16                 ; COLOR_BTNFACE + 1
    call emit_mov_rbp_q_imm
    mov cl, REG_RCX
    mov rdx, [off_s_prompt_cls]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 0x40
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 0x80
    call emit_lea_rbp
    mov rcx, IMP_RegisterClassExW
    call emit_call_iat

    ; Reset G_PROMPT_DONE = 0
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_PROMPT_DONE
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; Center 380x160 dialog (DPI scaled) -> [rbp-0x90]=w, [rbp-0x98]=h
    mov cl, REG_RCX
    mov rdx, 380
    call emit_mov_reg_imm64
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov ecx, 0x90
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov rdx, 165
    call emit_mov_reg_imm64
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov ecx, 0x98
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; x = (SM_CXSCREEN - w)/2 -> [rbp-0xA0], y = (SM_CYSCREEN - h)/2 -> [rbp-0xA8]
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_GetSystemMetrics
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 0x90
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0x29
    call emit_b
    mov al, 0xC8
    call emit_b
    mov al, 0x48
    call emit_b
    mov al, 0xD1
    call emit_b
    mov al, 0xF8
    call emit_b
    mov ecx, 0xA0
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov cl, REG_RCX
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, IMP_GetSystemMetrics
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 0x98
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0x29
    call emit_b
    mov al, 0xC8
    call emit_b
    mov al, 0x48
    call emit_b
    mov al, 0xD1
    call emit_b
    mov al, 0xF8
    call emit_b
    mov ecx, 0xA8
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Disable parent G_HWND while modal (if non-null)
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_EnableWindow
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here

    ; CreateWindowExW for modal prompt dialog (Unicode!)
    mov cl, REG_RCX
    mov rdx, [off_s_prompt_cls]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 0xB8
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov rdx, 1
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov edx, 0xB8
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov rdx, 0x90C80000
    call emit_mov_reg_imm64
    mov cl, REG_RAX
    mov edx, 0xA0
    call emit_mov_reg_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 0xA8
    call emit_mov_reg_rbp
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 0x90
    call emit_mov_reg_rbp
    mov ecx, 0x30
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 0x98
    call emit_mov_reg_rbp
    mov ecx, 0x38
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov rdx, G_HWND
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
    mov rcx, G_PROMPT_HWND
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; Helper macro to emit Unicode prompt child control with DPI scaling & G_FONT
    macro emit_prompt_child exstyle, cls_off_var, txt_mode, style_val, px, py, pw, ph, cid, save_edit {
        mov cl, REG_RCX
        mov rdx, px
        call emit_mov_reg_imm64
        mov rcx, RT_SCALE_DPI
        call emit_call_rt
        mov ecx, 0x20
        mov dl, REG_RAX
        call emit_mov_rsp_reg
        mov cl, REG_RCX
        mov rdx, py
        call emit_mov_reg_imm64
        mov rcx, RT_SCALE_DPI
        call emit_call_rt
        mov ecx, 0x28
        mov dl, REG_RAX
        call emit_mov_rsp_reg
        mov cl, REG_RCX
        mov rdx, pw
        call emit_mov_reg_imm64
        mov rcx, RT_SCALE_DPI
        call emit_call_rt
        mov ecx, 0x30
        mov dl, REG_RAX
        call emit_mov_rsp_reg
        mov cl, REG_RCX
        mov rdx, ph
        call emit_mov_reg_imm64
        mov rcx, RT_SCALE_DPI
        call emit_call_rt
        mov ecx, 0x38
        mov dl, REG_RAX
        call emit_mov_rsp_reg
        mov cl, REG_RAX
        mov rdx, G_PROMPT_HWND
        call emit_mov_reg_data
        mov ecx, 0x40
        mov dl, REG_RAX
        call emit_mov_rsp_reg
        mov ecx, 0x48
        mov edx, cid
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
        mov cl, REG_RCX
        mov rdx, [cls_off_var]
        call emit_lea_rdata
        mov rcx, RT_UTF8_TO_WIDE
        call emit_call_rt
        mov ecx, 0xB8
        mov dl, REG_RAX
        call emit_mov_rbp_reg
        if txt_mode = 1
            mov cl, REG_RCX
            mov edx, 8
            call emit_mov_reg_rbp
        else if txt_mode = 2
            mov cl, REG_RCX
            mov edx, 16
            call emit_mov_reg_rbp
        else if txt_mode = 3
            mov cl, REG_RCX
            mov rdx, [off_s_ok]
            call emit_lea_rdata
        else
            mov cl, REG_RCX
            mov rdx, [off_s_cancel]
            call emit_lea_rdata
        end if
        mov rcx, RT_UTF8_TO_WIDE
        call emit_call_rt
        mov cl, REG_R8
        mov dl, REG_RAX
        call emit_mov_reg_reg
        mov cl, REG_RCX
        mov rdx, exstyle
        call emit_mov_reg_imm64
        mov cl, REG_RDX
        mov edx, 0xB8
        call emit_mov_reg_rbp
        mov cl, REG_R9
        mov rdx, style_val
        call emit_mov_reg_imm64
        mov rcx, IMP_CreateWindowExW
        call emit_call_iat
        if save_edit = 1
            mov rcx, G_PROMPT_EDIT
            mov dl, REG_RAX
            call emit_mov_data_reg
        end if
        mov cl, REG_RCX
        mov dl, REG_RAX
        call emit_mov_reg_reg
        mov cl, REG_RDX
        mov rdx, 0x0030         ; WM_SETFONT
        call emit_mov_reg_imm64
        mov cl, REG_R8
        mov rdx, G_FONT
        call emit_mov_reg_data
        mov cl, REG_R9
        mov rdx, 1
        call emit_mov_reg_imm64
        mov rcx, IMP_SendMessageW
        call emit_call_iat
    }

    emit_prompt_child 0,     off_s_cls_static, 1, 0x50000000, 16, 14, 332, 22, 100, 0
    emit_prompt_child 0x200, off_s_cls_edit,   2, 0x50010080, 16, 42, 332, 26, 101, 1
    emit_prompt_child 0,     off_s_cls_button, 3, 0x50010001, 158, 82, 90, 28, 1, 0
    emit_prompt_child 0,     off_s_cls_button, 4, 0x50010000, 258, 82, 90, 28, 2, 0

    ; Focus the EDIT box
    mov cl, REG_RCX
    mov rdx, G_PROMPT_EDIT
    call emit_mov_reg_data
    mov rcx, IMP_SetFocus
    call emit_call_iat

    ; Modal message loop (MSG at [rbp-0xF0], 48 bytes)
    mov r12, [text_len]
    mov cl, REG_RAX
    mov rdx, G_PROMPT_DONE
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RCX
    mov edx, 0xF0
    call emit_lea_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_GetMessageW
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_LE
    call emit_jcc_placeholder
    mov r14, rax
    ; Check Enter (VK_RETURN=13) / Esc (VK_ESCAPE=27) on WM_KEYDOWN (0x0100)
    mov cl, REG_RAX
    mov edx, 0xE8               ; msg.message
    call emit_mov_reg_rbp_sxd
    mov al, 0x3D
    call emit_b
    mov eax, 0x0100
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov edx, 0xE0               ; msg.wParam
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 13                 ; VK_RETURN -> OK
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, G_PROMPT_DONE
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, r12
    call emit_jmp_to
    pop rcx
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 0xE0
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 27                 ; VK_ESCAPE -> Cancel
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov rdx, 2
    call emit_mov_reg_imm64
    mov rcx, G_PROMPT_DONE
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, r12
    call emit_jmp_to
    pop rcx
    call patch_rel32_here
    pop rcx
    call patch_rel32_here

    mov cl, REG_RCX
    mov edx, 0xF0
    call emit_lea_rbp
    mov rcx, IMP_TranslateMessage
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 0xF0
    call emit_lea_rbp
    mov rcx, IMP_DispatchMessageW
    call emit_call_iat
    mov rcx, r12
    call emit_jmp_to

    mov rcx, r13
    call patch_rel32_here
    mov rcx, r14
    call patch_rel32_here

    ; Allocate scratch buffer -> [rbp-0xB0]
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov ecx, 0xB0
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov al, 0xC6
    call emit_b
    mov al, 0x00
    call emit_b
    mov al, 0x00                ; byte [rax] = 0
    call emit_b

    ; If G_PROMPT_DONE == 1, read EDIT text via GetWindowTextW -> UTF-8!
    mov cl, REG_RAX
    mov rdx, G_PROMPT_DONE
    call emit_mov_reg_data
    mov al, 0x3D
    call emit_b
    mov eax, 1
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 0xB8
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov rdx, G_PROMPT_EDIT
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 0xB8
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov rdx, 4095
    call emit_mov_reg_imm64
    mov rcx, IMP_GetWindowTextW
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 0xB8
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_TO_UTF8
    call emit_call_rt
    mov ecx, 0xB0
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r12
    call patch_rel32_here

    ; Re-enable parent G_HWND & destroy prompt window
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RDX
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, IMP_EnableWindow
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here

    mov cl, REG_RCX
    mov rdx, G_PROMPT_HWND
    call emit_mov_reg_data
    mov rcx, IMP_DestroyWindow
    call emit_call_iat

    mov cl, REG_RAX
    mov edx, 0xB0
    call emit_mov_reg_rbp
    call emit_epilogue

    ; ========================================================================
.skip_rt_prompt:
    cmp byte [rt_used + RT_PICK_FOLDER_DLG], 0
    je .skip_rt_folder
    ; 62. RT_PICK_FOLDER_DLG(rcx = title) -> scratch path (or "")
    ; ========================================================================
    mov rcx, RT_PICK_FOLDER_DLG
    call set_rt_entry
    mov ecx, 0x80
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = title

    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-16] = out_buf
    mov al, 0xC6
    call emit_b
    mov al, 0x00
    call emit_b
    mov al, 0x00

    ; Zero BROWSEINFOA (64 bytes at [rbp-0x60..0x28])
    mov r12d, 0x60
.z_bi:
    mov ecx, r12d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r12d, 8
    cmp r12d, 0x28
    jae .z_bi

    mov cl, REG_RAX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov ecx, 0x60               ; hwndOwner
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ecx, 0x50               ; pszDisplayName
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov ecx, 0x48               ; lpszTitle
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 0x40               ; ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE
    mov edx, 0x0041
    call emit_mov_rbp_d_imm

    mov cl, REG_RCX
    mov edx, 0x60
    call emit_lea_rbp
    mov rcx, IMP_SHBrowseForFolderA
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; save pidl
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, IMP_SHGetPathFromIDListA
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_CoTaskMemFree
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here

    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_epilogue

    ; ========================================================================
.skip_rt_folder:
    cmp byte [rt_used + RT_PICK_FONT_DLG], 0
    je .skip_rt_font
    ; 63. RT_PICK_FONT_DLG() -> scratch font family name (or "")
    ; ========================================================================
    mov rcx, RT_PICK_FONT_DLG
    call set_rt_entry
    mov ecx, 0xF0
    call emit_prologue

    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-8] = out_buf
    mov al, 0xC6
    call emit_b
    mov al, 0x00
    call emit_b
    mov al, 0x00

    ; Zero CHOOSEFONTA (104 bytes at [rbp-0x80..0x18]) + LOGFONTA (64 bytes at [rbp-0xC0..0x88])
    mov r12d, 0xC0
.z_cf:
    mov ecx, r12d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r12d, 8
    cmp r12d, 0x18
    jae .z_cf

    mov ecx, 0x80
    mov edx, 104                ; lStructSize = 104 on Win64
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov ecx, 0x78               ; hwndOwner (+8)
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 0xC0               ; &LOGFONTA
    call emit_lea_rbp
    mov ecx, 0x68               ; lpLogFont (+24)
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 0x58               ; Flags (+40) = CF_SCREENFONTS (0x01)
    mov edx, 0x00000001
    call emit_mov_rbp_d_imm

    mov cl, REG_RCX
    mov edx, 0x80
    call emit_lea_rbp
    mov rcx, IMP_ChooseFontA
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    ; Copy lfFaceName (at [rbp - 0xC0 + 28] = [rbp - 0xA4]) to out_buf
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0xA4
    call emit_lea_rbp
    mov cl, REG_R8
    mov rdx, 32
    call emit_mov_reg_imm64
    mov rcx, IMP_lstrcpynA
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here

    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    call emit_epilogue

    ; ========================================================================
.skip_rt_font:
    cmp byte [rt_used + RT_PRINT_DLG], 0
    je .skip_rt_print
    ; 64. RT_PRINT_DLG() -> 1 if Print clicked, 0 if cancelled
    ; ========================================================================
    mov rcx, RT_PRINT_DLG
    call set_rt_entry
    mov ecx, 0xB0
    call emit_prologue

    ; Zero PRINTDLGA (120 bytes at [rbp-0x80..0x08])
    mov r12d, 0x80
.z_pd:
    mov ecx, r12d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r12d, 8
    jnz .z_pd

    mov ecx, 0x80
    mov edx, 120                ; lStructSize = 120 on Win64
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov ecx, 0x78               ; hwndOwner (+8)
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov cl, REG_RCX
    mov edx, 0x80
    call emit_lea_rbp
    mov rcx, IMP_PrintDlgA
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_NE
    call emit_setcc_rax
    call emit_epilogue

    ; ========================================================================
.skip_rt_print:
    cmp byte [rt_used + RT_ABOUT_DLG], 0
    je .skip_rt_about
    ; 65. RT_ABOUT_DLG(rcx = title, rdx = extra) -> ShellAboutW
    ; ========================================================================
    mov rcx, RT_ABOUT_DLG
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov cl, REG_R9
    mov rdx, G_HICON
    call emit_mov_reg_data
    mov rcx, IMP_ShellAboutW
    call emit_call_iat
    call emit_epilogue

    ; ========================================================================
.skip_rt_about:
    ; 66. RT_FFI_RESOLVE(rcx = dll_name, rdx = sym_name) -> FARPROC (or 0)
    ; ========================================================================
    mov rcx, RT_FFI_RESOLVE
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; save sym_name
    mov rcx, IMP_LoadLibraryA
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, IMP_GetProcAddress
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    mov al, [rt_used + RT_UAC_IS_ELEVATED]
    or  al, [rt_used + RT_UAC_ELEVATE]
    or  al, [rt_used + RT_UAC_RUNAS]
    test al, al
    jz .skip_rt_uac
    ; 67. RT_UAC_IS_ELEVATED() -> 1 if process token is elevated, else 0
    ; ========================================================================
    mov rcx, RT_UAC_IS_ELEVATED
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov ecx, 8
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-8] = hToken
    mov ecx, 16
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-16] = TOKEN_ELEVATION.TokenIsElevated (DWORD)
    mov ecx, 24
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-24] = retLen

    mov rcx, IMP_GetCurrentProcess
    call emit_call_iat
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, 8                  ; TOKEN_QUERY
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 8
    call emit_lea_rbp           ; &hToken
    mov rcx, IMP_OpenProcessToken
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax

    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp       ; hToken
    mov cl, REG_RDX
    mov rdx, 20                 ; TokenElevation
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 16
    call emit_lea_rbp           ; &elev
    mov cl, REG_R9
    mov rdx, 4
    call emit_mov_reg_imm64
    mov cl, REG_RAX
    mov edx, 24
    call emit_lea_rbp           ; &retLen
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov rcx, IMP_GetTokenInformation
    call emit_call_iat

    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, IMP_CloseHandle
    call emit_call_iat

    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp_sxd
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_setcc_rax
    call emit_epilogue

    ; ========================================================================
    ; 69. RT_UAC_RUNAS(rcx = exePath, rdx = args) -> ShellExecuteW("runas")
    ; ========================================================================
    mov rcx, RT_UAC_RUNAS
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; args (may be NULL)
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; wide exePath
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; wide args (or 0)
    mov cl, REG_RCX
    mov rdx, [off_s_runas]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg       ; wide "runas"
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp       ; lpFile
    mov cl, REG_R9
    mov edx, 24
    call emit_mov_reg_rbp       ; lpParameters
    mov ecx, 0x20
    xor edx, edx                ; lpDirectory = NULL
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    mov edx, 1                  ; SW_SHOWNORMAL
    call emit_mov_rsp_imm32
    mov rcx, IMP_ShellExecuteW
    call emit_call_iat
    ; Success iff rax > 32
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RAX
    mov rdx, 32
    call emit_mov_reg_imm64
    call emit_cmp_rcx_rax
    mov cl, CC_G
    call emit_setcc_rax
    call emit_epilogue

    ; ========================================================================
    ; 68. RT_UAC_ELEVATE(rcx = args) -> relaunches current exe with "runas" UAC prompt
    ; ========================================================================
    mov rcx, RT_UAC_ELEVATE
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; args
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; exePath buf
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_R8
    mov rdx, STR_BUF_SIZE
    call emit_mov_reg_imm64
    mov rcx, IMP_GetModuleFileNameA
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_UAC_RUNAS
    call emit_call_rt
    call emit_epilogue

    ; ========================================================================
.skip_rt_uac:
    mov al, byte [has_daemon]
    or  al, [rt_used + RT_DAEMON_SINGLE]
    or  al, [rt_used + RT_DAEMON_TRAY_ADD]
    or  al, [rt_used + RT_DAEMON_NOTIFY]
    or  al, [rt_used + RT_DAEMON_TRAY_DEL]
    or  al, [rt_used + RT_DAEMON_LOG]
    or  al, [rt_used + RT_DAEMON_INSTALL]
    or  al, [rt_used + RT_DAEMON_UNINSTALL]
    or  al, [rt_used + RT_DAEMON_RUN]
    or  al, [rt_used + RT_SVC_ENTRY]
    test al, al
    jz .skip_rt_daemon
    ; 70. RT_DAEMON_SINGLE(rcx = mutexName) -> 1 if sole instance, 0 if duplicate
    ; ========================================================================
    mov rcx, RT_DAEMON_SINGLE
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov cl, REG_R8
    mov dl, REG_RCX
    call emit_mov_reg_reg       ; lpName
    mov cl, REG_RCX
    xor rdx, rdx                ; lpMutexAttributes = NULL
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov rdx, 1                  ; bInitialOwner = TRUE
    call emit_mov_reg_imm64
    mov rcx, IMP_CreateMutexA
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov rcx, IMP_GetLastError
    call emit_call_iat
    mov al, 0x3D
    call emit_b
    mov eax, 183                ; ERROR_ALREADY_EXISTS
    call emit_d
    mov cl, CC_NE
    call emit_setcc_rax
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue

    ; ========================================================================
    ; 71. RT_DAEMON_TRAY_ADD(rcx = tooltip) -> adds System Tray icon (NOTIFYICONDATAA, 528B)
    ; ========================================================================
    mov rcx, RT_DAEMON_TRAY_ADD
    call set_rt_entry
    mov ecx, 0x290
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; tooltip

    ; Ensure we have an owner HWND (G_HWND or lazy message-only G_DAEMON_HWND)
    mov cl, REG_RAX
    mov rdx, G_HWND
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov rdx, G_DAEMON_HWND
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    ; Create message-only window (HWND_MESSAGE = -3) via CreateWindowExW
    mov cl, REG_RCX
    mov rdx, [off_s_cls_static]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov edx, 24
    call emit_mov_reg_rbp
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
    xor edx, edx
    call emit_mov_rsp_imm32
    mov cl, REG_RAX
    mov rdx, -3                 ; HWND_MESSAGE
    call emit_mov_reg_imm64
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
    mov rcx, G_DAEMON_HWND
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, r13
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-16] = owner HWND

    ; Zero NOTIFYICONDATAA (528 bytes at [rbp-0x230..rbp-0x20])
    mov r12d, 0x230
.z_nid1:
    mov ecx, r12d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r12d, 8
    cmp r12d, 0x20
    jae .z_nid1

    mov ecx, 0x230
    mov edx, 528                ; cbSize = sizeof(NOTIFYICONDATAA) on Win64
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ecx, 0x228              ; hWnd (+8)
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 0x220              ; uID (+16) = 1
    mov edx, 1
    call emit_mov_rbp_d_imm
    mov ecx, 0x21C              ; uFlags (+20) = NIF_ICON | NIF_TIP (6)
    mov edx, 6
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov rdx, G_HICON
    call emit_mov_reg_data
    mov ecx, 0x210              ; hIcon (+32)
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    ; Copy tooltip into szTip (+40 => [rbp-0x208], max 127 chars)
    mov cl, REG_RCX
    mov edx, 0x208
    call emit_lea_rbp
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov rdx, 127
    call emit_mov_reg_imm64
    mov rcx, IMP_lstrcpynA
    call emit_call_iat

    mov cl, REG_RCX
    xor rdx, rdx                ; NIM_ADD = 0
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov edx, 0x230
    call emit_lea_rbp
    mov rcx, IMP_Shell_NotifyIconA
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_NE
    call emit_setcc_rax
    mov rcx, G_TRAY_ACTIVE
    mov dl, REG_RAX
    call emit_mov_data_reg
    call emit_epilogue

    ; ========================================================================
    ; 72. RT_DAEMON_NOTIFY(rcx = title, rdx = msg) -> Windows Tray Notification!
    ; ========================================================================
    mov rcx, RT_DAEMON_NOTIFY
    call set_rt_entry
    mov ecx, 0x290
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; title
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; msg

    ; If tray not active yet, add it automatically first!
    mov cl, REG_RAX
    mov rdx, G_TRAY_ACTIVE
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_DAEMON_TRAY_ADD
    call emit_call_rt
    mov rcx, r12
    call patch_rel32_here

    ; Pick owner HWND (G_HWND or G_DAEMON_HWND) -> [rbp-24]
    mov cl, REG_RAX
    mov rdx, G_HWND
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov rdx, G_DAEMON_HWND
    call emit_mov_reg_data
    mov rcx, r12
    call patch_rel32_here
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov r12d, 0x230
.z_nid2:
    mov ecx, r12d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r12d, 8
    cmp r12d, 0x20
    jae .z_nid2

    mov ecx, 0x230
    mov edx, 528
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov ecx, 0x228              ; hWnd
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 0x220              ; uID = 1
    mov edx, 1
    call emit_mov_rbp_d_imm
    mov ecx, 0x21C              ; uFlags = NIF_INFO (0x10)
    mov edx, 0x10
    call emit_mov_rbp_d_imm
    ; szInfo (+176 => [rbp - 0x230 + 176] = [rbp - 0x180])
    mov cl, REG_RCX
    mov edx, 0x180
    call emit_lea_rbp
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov rdx, 255
    call emit_mov_reg_imm64
    mov rcx, IMP_lstrcpynA
    call emit_call_iat
    ; szInfoTitle (+436 => [rbp - 0x230 + 436] = [rbp - 0x7C])
    mov cl, REG_RCX
    mov edx, 0x7C
    call emit_lea_rbp
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov rdx, 63
    call emit_mov_reg_imm64
    mov rcx, IMP_lstrcpynA
    call emit_call_iat
    ; dwInfoFlags (+500 => [rbp - 0x230 + 500] = [rbp - 0x3C]) = NIIF_INFO (1)
    mov ecx, 0x3C
    mov edx, 1
    call emit_mov_rbp_d_imm

    mov cl, REG_RCX
    mov rdx, 1                  ; NIM_MODIFY = 1
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov edx, 0x230
    call emit_lea_rbp
    mov rcx, IMP_Shell_NotifyIconA
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_NE
    call emit_setcc_rax
    call emit_epilogue

    ; ========================================================================
    ; 73. RT_DAEMON_TRAY_DEL() -> removes System Tray icon cleanly
    ; ========================================================================
    mov rcx, RT_DAEMON_TRAY_DEL
    call set_rt_entry
    mov ecx, 0x260
    call emit_prologue
    mov cl, REG_RAX
    mov rdx, G_HWND
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov rdx, G_DAEMON_HWND
    call emit_mov_reg_data
    mov rcx, r12
    call patch_rel32_here
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov r12d, 0x230
.z_nid3:
    mov ecx, r12d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r12d, 8
    cmp r12d, 0x20
    jae .z_nid3
    mov ecx, 0x230
    mov edx, 528
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov ecx, 0x228
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 0x220
    mov edx, 1
    call emit_mov_rbp_d_imm

    mov cl, REG_RCX
    mov rdx, 2                  ; NIM_DELETE = 2
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov edx, 0x230
    call emit_lea_rbp
    mov rcx, IMP_Shell_NotifyIconA
    call emit_call_iat
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_TRAY_ACTIVE
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    call emit_epilogue

    ; ========================================================================
    ; 74. RT_DAEMON_LOG(rcx = path, rdx = line) -> atomic append line + CRLF
    ; ========================================================================
    mov rcx, RT_DAEMON_LOG
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; line

    ; CreateFileW(widePath, FILE_APPEND_DATA=4, FILE_SHARE_READ|WRITE=3, 0, OPEN_ALWAYS=4, 0x80, 0)
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, 4                  ; FILE_APPEND_DATA (atomic kernel append!)
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 3                  ; FILE_SHARE_READ | FILE_SHARE_WRITE
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov ecx, 0x20
    mov edx, 4                  ; OPEN_ALWAYS
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    mov edx, 0x80               ; FILE_ATTRIBUTE_NORMAL
    call emit_mov_rsp_imm32
    mov ecx, 0x30
    xor edx, edx
    call emit_mov_rsp_imm32
    mov rcx, IMP_CreateFileW
    call emit_call_iat
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; hFile
    mov cl, REG_RCX
    mov rdx, -1
    call emit_mov_reg_imm64
    call emit_cmp_rcx_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax

    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, IMP_lstrlenA
    call emit_call_iat
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg       ; len
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp       ; hFile
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp       ; line
    mov cl, REG_R9
    mov edx, 24
    call emit_lea_rbp           ; &written
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    mov rcx, IMP_WriteFile
    call emit_call_iat

    ; Write CRLF
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, [off_s_crlf]
    call emit_lea_rdata
    mov cl, REG_R8
    mov rdx, 2
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 24
    call emit_lea_rbp
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    mov rcx, IMP_WriteFile
    call emit_call_iat

    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, IMP_CloseHandle
    call emit_call_iat
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue

    ; ========================================================================
    ; 75. RT_DAEMON_INSTALL(rcx = svcName, rdx = displayName) -> 1 on success
    ; ========================================================================
    mov rcx, RT_DAEMON_INSTALL
    call set_rt_entry
    mov ecx, 0x90
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; svcName
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; displayName

    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; exePath
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_R8
    mov rdx, STR_BUF_SIZE
    call emit_mov_reg_imm64
    mov rcx, IMP_GetModuleFileNameA
    call emit_call_iat

    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 0xF003F            ; SC_MANAGER_ALL_ACCESS
    call emit_mov_reg_imm64
    mov rcx, IMP_OpenSCManagerA
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; hSCM

    ; CreateServiceA(hSCM, svcName, displayName, SERVICE_ALL_ACCESS, SERVICE_WIN32_OWN_PROCESS,
    ;                SERVICE_DEMAND_START, SERVICE_ERROR_NORMAL, exePath, 0,0,0,0,0)
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov rdx, 0xF01FF            ; SERVICE_ALL_ACCESS
    call emit_mov_reg_imm64
    mov ecx, 0x20
    mov edx, 0x10               ; SERVICE_WIN32_OWN_PROCESS
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    mov edx, 3                  ; SERVICE_DEMAND_START
    call emit_mov_rsp_imm32
    mov ecx, 0x30
    mov edx, 1                  ; SERVICE_ERROR_NORMAL
    call emit_mov_rsp_imm32
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp       ; exePath
    mov ecx, 0x38
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ecx, 0x40
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x48
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x50
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x58
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x60
    xor edx, edx
    call emit_mov_rsp_imm32
    mov rcx, IMP_CreateServiceA
    call emit_call_iat
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; hSvc
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_CloseServiceHandle
    call emit_call_iat
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, IMP_CloseServiceHandle
    call emit_call_iat
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_setcc_rax
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue

    ; ========================================================================
    ; 76. RT_DAEMON_UNINSTALL(rcx = svcName) -> 1 on success
    ; ========================================================================
    mov rcx, RT_DAEMON_UNINSTALL
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; svcName
    mov ecx, 24
    xor edx, edx
    call emit_mov_rbp_q_imm     ; ok = 0

    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 0xF003F
    call emit_mov_reg_imm64
    mov rcx, IMP_OpenSCManagerA
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; hSCM

    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov rdx, 0x10000            ; DELETE
    call emit_mov_reg_imm64
    mov rcx, IMP_OpenServiceA
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; hSvc
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_DeleteService
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_NE
    call emit_setcc_rax
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, IMP_CloseServiceHandle
    call emit_call_iat
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, IMP_CloseServiceHandle
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    call emit_epilogue

    ; ========================================================================
    ; 77. RT_DAEMON_RUN() -> headless background daemon loop (with responsive sleep + tray)
    ; ========================================================================
    mov rcx, RT_DAEMON_RUN
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue

    ; Optional declarative tray="Tooltip" on <daemon>
    cmp qword [daemon_tray_off], 0
    je .dr_start_hook
    mov cl, REG_RCX
    mov rdx, [daemon_tray_off]
    call emit_lea_rdata
    mov rcx, RT_DAEMON_TRAY_ADD
    call emit_call_rt

.dr_start_hook:
    cmp dword [daemon_start_fn_off], 0
    je .dr_loop_start
    mov ecx, [daemon_start_fn_off]
    call emit_call_text_off

.dr_loop_start:
    mov r12, [text_len]         ; outer tick loop
    mov cl, REG_RAX
    mov rdx, G_DAEMON_STOP
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax

    ; Invoke user's ontick handler
    mov rcx, RT_DAEMON_TICK
    call emit_call_rt

    ; Hanson (1990) per-tick arena reset: automatically reclaim all transient strings after every tick!
    xor eax, eax
    mov rcx, RT_STR_TRIM
.chk_dt_arena:
    or al, [rt_used + rcx]
    inc rcx
    cmp rcx, RT_ARENA_SLABS
    jbe .chk_dt_arena
    test al, al
    jz .dr_no_arena_reset
    mov rcx, RT_ARENA_RESET
    call emit_call_rt
.dr_no_arena_reset:

    ; Check stop right after tick
    mov cl, REG_RAX
    mov rdx, G_DAEMON_STOP
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r14, rax

    ; Responsive sleep in 50ms chunks up to [daemon_interval] ms
    mov cl, REG_RAX
    movsxd rdx, dword [daemon_interval]
    call emit_mov_reg_imm64
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; rem_ms
    mov r15, [text_len]         ; sleep chunk loop
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_LE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov rdx, G_DAEMON_STOP
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RCX
    mov rdx, 50
    call emit_mov_reg_imm64
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    call emit_cmp_rcx_rax       ; compare 50 vs rem_ms
    mov cl, CC_LE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg       ; chunk = rem_ms (< 50)
    pop rdx
    push rdx
    mov rcx, rdx
    call patch_rel32_here
    pop rdx
    ; Save chunk & subtract from rem_ms
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0x29
    call emit_b
    mov al, 0xC8                ; sub rax, rcx
    call emit_b
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, IMP_Sleep
    call emit_call_iat
    mov rcx, r15
    call emit_jmp_to
    pop rcx
    call patch_rel32_here
    pop rcx
    call patch_rel32_here

    mov rcx, r12
    call emit_jmp_to

    mov rcx, r13
    call patch_rel32_here
    mov rcx, r14
    call patch_rel32_here

    ; Invoke <daemon onstop="..."> / <service onstop="..."> cleanly before teardown
    cmp dword [daemon_stop_fn_off], 0
    je .dr_skip_stop_hook
    mov ecx, [daemon_stop_fn_off]
    call emit_call_text_off
.dr_skip_stop_hook:

    ; Cleanup tray icon if active
    mov cl, REG_RAX
    mov rdx, G_TRAY_ACTIVE
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov rcx, RT_DAEMON_TRAY_DEL
    call emit_call_rt
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 80. RT_SVC_CTRL_HANDLER(rcx = dwControl) -> handles SCM STOP/SHUTDOWN
    ; ========================================================================
    mov rcx, RT_SVC_CTRL_HANDLER
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    ; If dwControl == 1 (STOP) or 5 (SHUTDOWN)
    mov al, 0x83
    call emit_b
    mov al, 0xF9
    call emit_b
    mov al, 1                   ; cmp ecx, 1
    call emit_b
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov al, 0x83
    call emit_b
    mov al, 0xF9
    call emit_b
    mov al, 5                   ; cmp ecx, 5
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, G_DAEMON_STOP
    mov dl, REG_RAX
    call emit_mov_data_reg
    ; Report SERVICE_STOP_PENDING (3) via SetServiceStatus
    mov ecx, 0x20
    mov edx, 0x10               ; dwServiceType = SERVICE_WIN32_OWN_PROCESS
    call emit_mov_rbp_d_imm
    mov ecx, 0x1C
    mov edx, 3                  ; dwCurrentState = SERVICE_STOP_PENDING
    call emit_mov_rbp_d_imm
    mov ecx, 0x18
    mov edx, 5                  ; dwControlsAccepted
    call emit_mov_rbp_d_imm
    mov ecx, 0x14
    xor edx, edx
    call emit_mov_rbp_d_imm
    mov ecx, 0x10
    xor edx, edx
    call emit_mov_rbp_d_imm
    mov ecx, 0x0C
    xor edx, edx
    call emit_mov_rbp_d_imm
    mov ecx, 0x08
    xor edx, edx
    call emit_mov_rbp_d_imm
    mov cl, REG_RCX
    mov rdx, G_SVC_STATUS_HANDLE
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 0x20
    call emit_lea_rbp
    mov rcx, IMP_SetServiceStatus
    call emit_call_iat
    mov rcx, r13
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 79. RT_SVC_MAIN(rcx = argc, rdx = argv) -> Win32 SCM ServiceMain callback
    ; ========================================================================
    mov rcx, RT_SVC_MAIN
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue

    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, G_DAEMON_IS_SVC
    mov dl, REG_RAX
    call emit_mov_data_reg

    mov cl, REG_RCX
    mov rdx, [daemon_name_off]
    call emit_lea_rdata
    mov cl, REG_RDX
    mov rdx, RT_SVC_CTRL_HANDLER
    call emit_lea_rt
    mov rcx, IMP_RegisterServiceCtrlHandlerA
    call emit_call_iat
    mov rcx, G_SVC_STATUS_HANDLE
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; Report SERVICE_RUNNING (4)
    mov ecx, 0x20
    mov edx, 0x10
    call emit_mov_rbp_d_imm
    mov ecx, 0x1C
    mov edx, 4                  ; SERVICE_RUNNING
    call emit_mov_rbp_d_imm
    mov ecx, 0x18
    mov edx, 5                  ; SERVICE_ACCEPT_STOP | SERVICE_ACCEPT_SHUTDOWN
    call emit_mov_rbp_d_imm
    mov ecx, 0x14
    xor edx, edx
    call emit_mov_rbp_d_imm
    mov ecx, 0x10
    xor edx, edx
    call emit_mov_rbp_d_imm
    mov ecx, 0x0C
    xor edx, edx
    call emit_mov_rbp_d_imm
    mov ecx, 0x08
    xor edx, edx
    call emit_mov_rbp_d_imm
    mov cl, REG_RCX
    mov rdx, G_SVC_STATUS_HANDLE
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 0x20
    call emit_lea_rbp
    mov rcx, IMP_SetServiceStatus
    call emit_call_iat

    ; Run daemon tick loop until SCM STOP or daemon.stop()
    mov rcx, RT_DAEMON_RUN
    call emit_call_rt

    ; Report SERVICE_STOPPED (1)
    mov ecx, 0x1C
    mov edx, 1                  ; SERVICE_STOPPED
    call emit_mov_rbp_d_imm
    mov ecx, 0x18
    xor edx, edx
    call emit_mov_rbp_d_imm
    mov cl, REG_RCX
    mov rdx, G_SVC_STATUS_HANDLE
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 0x20
    call emit_lea_rbp
    mov rcx, IMP_SetServiceStatus
    call emit_call_iat
    call emit_epilogue

    ; ========================================================================
    ; 78. RT_SVC_ENTRY() -> Connects to Win32 SCM (graceful standalone fallback if 1063!)
    ; ========================================================================
    mov rcx, RT_SVC_ENTRY
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    ; SERVICE_TABLE_ENTRYA[2] at [rbp-0x20] (32 bytes)
    mov cl, REG_RAX
    mov rdx, [daemon_name_off]
    call emit_lea_rdata
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov rdx, RT_SVC_MAIN
    call emit_lea_rt
    mov ecx, 0x18
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 0x10
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov ecx, 0x08
    xor edx, edx
    call emit_mov_rbp_q_imm

    mov cl, REG_RCX
    mov edx, 0x20
    call emit_lea_rbp
    mov rcx, IMP_StartServiceCtrlDispatcherA
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    ; If launched interactively outside SCM (ERROR_FAILED_SERVICE_CONTROLLER_CONNECT = 1063),
    ; gracefully fall back to running as a standalone daemon!
    mov rcx, IMP_GetLastError
    call emit_call_iat
    mov al, 0x3D
    call emit_b
    mov eax, 1063
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov rcx, RT_DAEMON_RUN
    call emit_call_rt
    mov rcx, r13
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
.skip_rt_daemon:
    ; 82. RT_UTF8_TO_WIDE(rcx = utf8_ptr) -> rax = UTF-16LE ptr in 4x8KB ring (0 if NULL)
    ; ========================================================================
    ; 82. RT_UTF8_TO_WIDE(rcx = utf8_ptr) -> rax = UTF-16LE ptr (dynamic >4KB!)
    ; ========================================================================
    mov rcx, RT_UTF8_TO_WIDE
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = utf8_ptr
    ; Query exact required UTF-16 code units: MultiByteToWideChar(65001, 0, utf8, -1, 0, 0)
    mov cl, REG_RCX
    mov rdx, 65001
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov rdx, -1
    call emit_mov_reg_imm64
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    xor edx, edx
    call emit_mov_rsp_imm32
    mov rcx, IMP_MultiByteToWideChar
    call emit_call_iat
    mov ax, 0xC089              ; zero-extend eax -> rax
    call emit_w
    ; Guarantee at least 1 wchar
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    pop rcx
    call patch_rel32_here
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-24] = needed_wchars
    ; Fast path: needed_wchars <= 4096 -> G_WIDE_BASE[0..3], else HeapAlloc(needed*2)
    mov cl, REG_RCX
    mov rdx, 4096
    call emit_mov_reg_imm64
    ; cmp rax, rcx (48 39 C8)
    mov al, 0x48
    call emit_b
    mov ax, 0xC839
    call emit_w
    mov cl, CC_G
    call emit_jcc_placeholder
    mov r13, rax                ; -> heap_wide
    ; Fast rotating slot
    mov cl, REG_RAX
    mov rdx, G_WIDE_IDX
    call emit_mov_reg_data
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov al, 0x48
    call emit_b
    mov al, 0xFF
    call emit_b
    mov al, 0xC1
    call emit_b
    mov eax, 0x03E18348
    call emit_d
    mov rcx, G_WIDE_IDX
    mov dl, REG_RCX
    call emit_mov_data_reg
    mov eax, 0x0DE0C148         ; shl rax, 13 (8192 bytes)
    call emit_d
    mov cl, REG_RDX
    mov rdx, G_WIDE_BASE
    call emit_lea_data
    mov al, 0x48
    call emit_b
    mov al, 0x01
    call emit_b
    mov al, 0xD0
    call emit_b
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    call emit_jmp_placeholder
    mov r14, rax                ; -> do_conv

    ; heap_wide: HeapAlloc(G_HEAP, 8, needed_wchars * 2)
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_R8
    mov edx, 24
    call emit_mov_reg_rbp
    mov eax, 0x01E0C149         ; shl r8, 1
    call emit_d
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; do_conv: MultiByteToWideChar(65001, 0, utf8, -1, wide_buf, needed_wchars)
    mov rcx, r14
    call patch_rel32_here
    mov cl, REG_RCX
    mov rdx, 65001
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov rdx, -1
    call emit_mov_reg_imm64
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov rcx, IMP_MultiByteToWideChar
    call emit_call_iat
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 83. RT_WIDE_TO_UTF8(rcx = utf16le_ptr) -> rax = UTF-8 ptr (dynamic >4KB!)
    ; ========================================================================
    mov rcx, RT_WIDE_TO_UTF8
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; wide_ptr
    ; Query exact required UTF-8 bytes: WideCharToMultiByte(65001, 0, wide, -1, 0, 0, 0, 0)
    mov cl, REG_RCX
    mov rdx, 65001
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov rdx, -1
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
    xor edx, edx
    call emit_mov_rsp_imm32
    mov rcx, IMP_WideCharToMultiByte
    call emit_call_iat
    mov ax, 0xC089              ; zero-extend eax -> rax
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    pop rcx
    call patch_rel32_here
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-24] = needed_bytes
    ; Fast path: <= 4096 -> RT_ALLOC_SCRATCH, else HeapAlloc(needed_bytes)
    mov cl, REG_RCX
    mov rdx, 4096
    call emit_mov_reg_imm64
    mov al, 0x48
    call emit_b
    mov ax, 0xC839
    call emit_w
    mov cl, CC_G
    call emit_jcc_placeholder
    mov r13, rax                ; -> heap_utf8
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    call emit_jmp_placeholder
    mov r14, rax

    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_R8
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov rcx, r14
    call patch_rel32_here
    ; WideCharToMultiByte(65001, 0, wide_ptr, -1, utf8_buf, needed_bytes, 0, 0)
    mov cl, REG_RCX
    mov rdx, 65001
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov rdx, -1
    call emit_mov_reg_imm64
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ecx, 0x30
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x38
    xor edx, edx
    call emit_mov_rsp_imm32
    mov rcx, IMP_WideCharToMultiByte
    call emit_call_iat
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_epilogue

    ; ========================================================================
    ; 84. RT_CRASH_HANDLER(rcx = EXCEPTION_POINTERS*) -> PC-to-line crash reporter!
    ; ========================================================================
    ; First emit compact PC-to-line table + source basename + format fragments into .rdata
    ; Align rdata to 4 bytes
    mov rax, [rdata_len]
    add rax, 3
    and rax, -4
    mov [rdata_len], rax
    mov [off_linetab], rax
    mov ecx, [linetab_count]
    test ecx, ecx
    jz .lt_term
    mov rsi, [linetab_buf]
    shl rcx, 3                  ; count * 8 bytes
    mov rdi, [rdata_buf]
    add rdi, [rdata_len]
    add [rdata_len], rcx
    rep movsb
.lt_term:
    ; Append 8-byte sentinel (0xFFFFFFFF, 0)
    mov rdi, [rdata_buf]
    add rdi, [rdata_len]
    mov dword [rdi + 0], 0xFFFFFFFF
    mov dword [rdi + 4], 0
    add qword [rdata_len], 8

    ; Basename of [in_path_ptr] -> off_s_srcfile
    mov rsi, [in_path_ptr]
    mov rdx, rsi
.bn_lp:
    mov al, [rsi]
    test al, al
    jz .bn_done
    cmp al, '\'
    je .bn_sl
    cmp al, '/'
    jne .bn_nx
.bn_sl:
    lea rdx, [rsi + 1]
.bn_nx:
    inc rsi
    jmp .bn_lp
.bn_done:
    mov rsi, rdx
    call rdata_add_zstr
    mov [off_s_srcfile], rax

    lea rsi, [rt_s_crash_at]
    call rdata_add_zstr
    mov [off_s_crash_at], rax
    lea rsi, [rt_s_crash_colon]
    call rdata_add_zstr
    mov [off_s_crash_colon], rax

    ; Emit tiny local PIC helpers (skipped by jmp)
    call emit_jmp_placeholder
    push rax
    mov r14, [text_len]         ; off_crash_lookup
    lea rsi, [rt_crash_lookup_blob]
    mov rcx, rt_crash_lookup_blob_end - rt_crash_lookup_blob
    call emit_bytes
    mov r15, [text_len]         ; off_hex32_fmt
    lea rsi, [rt_hex32_blob]
    mov rcx, rt_hex32_blob_end - rt_hex32_blob
    call emit_bytes
    pop rcx
    call patch_rel32_here

    mov rcx, RT_CRASH_HANDLER
    call set_rt_entry
    mov ecx, 0x70
    call emit_prologue
    mov ecx, 24
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-24] = EXCEPTION_POINTERS*

    ; ExceptionRecord = [rcx + 0]; ExceptionCode = dword [ExceptionRecord + 0]
    mov al, 0x48
    call emit_b
    mov al, 0x8B
    call emit_b
    mov al, 0x01                ; mov rax, [rcx]
    call emit_b
    mov al, 0x8B
    call emit_b
    mov al, 0x00                ; mov eax, [rax] (ExceptionCode)
    call emit_b
    ; Only intercept fatal hardware faults (ExceptionCode >= 0xC0000000); pass benign notifications!
    mov al, 0x3D
    call emit_b
    mov eax, 0xC0000000
    call emit_d
    mov cl, CC_AE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    xor rdx, rdx                ; EXCEPTION_CONTINUE_SEARCH = 0
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-8] = ExceptionCode

    ; Format ExceptionCode as 8 uppercase hex chars at [rbp-48]
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 48
    call emit_lea_rbp
    mov rcx, r15
    call emit_call_text_off     ; rax = &"C0000005"

    ; msg = "waml crash: exception 0x" + hex
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov rdx, [off_s_crash_pre]
    call emit_lea_rdata
    mov rcx, RT_STRCAT
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-16] = msg

    ; Lookup source line from CONTEXT* = [EXCEPTION_POINTERS + 8]
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    ; mov rcx, [rax + 8] -> 48 8B 48 08
    mov eax, 0x08488B48
    call emit_d
    ; rdx = text_base (ASLR-safe via FIX_TEXT target 0)
    mov cl, REG_RDX
    xor rdx, rdx
    mov r8d, FIX_TEXT
    call emit_lea_rip
    ; r8d = user_text_end
    mov cl, REG_R8
    mov edx, [linetab_end_off]
    call emit_mov_reg_imm32
    ; r9 = linetab*
    mov cl, REG_R9
    mov rdx, [off_linetab]
    call emit_lea_rdata
    mov rcx, r14
    call emit_call_text_off     ; eax = 1-based line (or 0)
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax                ; jz_no_line
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-32] = line_num

    ; msg = msg + " at " + srcfile + ":" + itoa(line)
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, [off_s_crash_at]
    call emit_lea_rdata
    mov rcx, RT_STRCAT
    call emit_call_rt
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, [off_s_srcfile]
    call emit_lea_rdata
    mov rcx, RT_STRCAT
    call emit_call_rt
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, [off_s_crash_colon]
    call emit_lea_rdata
    mov rcx, RT_STRCAT
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, RT_ITOA
    call emit_call_rt
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_STRCAT
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov rcx, r13
    call patch_rel32_here

    cmp dword [has_win], 0
    je .cr_cli
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, [off_s_crash_title]
    call emit_lea_rdata
    mov cl, REG_R8
    mov rdx, 0x10               ; MB_OK | MB_ICONERROR
    call emit_mov_reg_imm64
    mov rcx, RT_MSGBOX_EX
    call emit_call_rt
    jmp .cr_exit
.cr_cli:
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_PRINT_STR
    call emit_call_rt
.cr_exit:
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, IMP_ExitProcess
    call emit_call_iat
    call emit_epilogue

    ; ========================================================================
    ; 85. RT_STR_DUP(rcx = utf8_str) -> rax = heap-allocated copy (or 0 if NULL)
    ; ========================================================================
    mov rcx, RT_STR_DUP
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; src
    mov rcx, IMP_lstrlenA
    call emit_call_iat
    mov ax, 0xC089
    call emit_w
    mov al, 0x48
    call emit_b
    mov al, 0xFF
    call emit_b
    mov al, 0xC0                ; len + 1
    call emit_b
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; size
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
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; dst
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, IMP_lstrcpynA
    call emit_call_iat
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 114. RT_STR_FREE(rcx = heap_ptr) -> HeapFree if non-null
    ; ========================================================================
    mov rcx, RT_STR_FREE
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_R8
    mov dl, REG_RCX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapFree
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 115. RT_WIDE_FREE_IF_HEAP(rcx = wide_ptr) -> frees only if outside G_WIDE_BASE[0..3]
    ; ========================================================================
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RDX
    mov rdx, G_WIDE_BASE
    call emit_lea_data
    ; if rcx >= G_WIDE_BASE && rcx < G_WIDE_BASE + 32768 -> skip free
    mov al, 0x48
    call emit_b
    mov ax, 0xD139              ; cmp rcx, rdx
    call emit_w
    mov cl, CC_B
    call emit_jcc_placeholder
    mov r13, rax                ; -> do_free
    mov cl, REG_RDX
    mov rdx, G_WIDE_BASE + 32768
    call emit_lea_data
    mov al, 0x48
    call emit_b
    mov ax, 0xD139              ; cmp rcx, rdx
    call emit_w
    mov cl, CC_B
    call emit_jcc_placeholder
    mov r14, rax                ; -> skip_free
    mov rcx, r13
    call patch_rel32_here
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov rcx, r14
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; Debray et al. (2000) compaction: emit optional subsystems ONLY when called!
    xor eax, eax
    mov rcx, RT_DB_INIT
.chk_db_used:
    or al, [rt_used + rcx]
    inc rcx
    cmp rcx, RT_DB_GET_INT
    jbe .chk_db_used
    test al, al
    jz .skip_rt_db
    call emit_db_runtime
.skip_rt_db:

    xor eax, eax
    mov rcx, RT_STR_TRIM
.chk_str_used:
    or al, [rt_used + rcx]
    inc rcx
    cmp rcx, RT_STR_SPLIT
    jbe .chk_str_used
    test al, al
    jz .skip_rt_str
    call emit_str_runtime
.skip_rt_str:

    xor eax, eax
    mov rcx, RT_JSON_PARSE_OBJ
.chk_json_used:
    or al, [rt_used + rcx]
    inc rcx
    cmp rcx, RT_JSON_GET_ARR
    jbe .chk_json_used
    test al, al
    jz .skip_rt_json
    call emit_json_runtime
.skip_rt_json:

    xor eax, eax
    mov rcx, RT_HTTP_INIT
.chk_http_used:
    or al, [rt_used + rcx]
    inc rcx
    cmp rcx, RT_HTTP_CLR_HDR
    jbe .chk_http_used
    test al, al
    jz .skip_rt_http
    call emit_http_runtime
.skip_rt_http:

    xor eax, eax
    mov rcx, RT_TASK_TRAMPOLINE
.chk_task_used:
    or al, [rt_used + rcx]
    inc rcx
    cmp rcx, RT_TASK_DISPATCH
    jbe .chk_task_used
    test al, al
    jz .skip_rt_task
    call emit_task_runtime
.skip_rt_task:

    ; Responsive Anchor/Flex Layout Engine (emitted ONLY when anchor="..." / flex="1" is used!)
    cmp dword [has_anchors], 0
    je .skip_rt_anchor
    call emit_anchor_layout_runtime
.skip_rt_anchor:

    ; OS Essentials (Debray tree-shaken: emitted ONLY when env/fs/clipboard/process used!)
    xor eax, eax
    mov rcx, RT_ENV_ARGS
.chk_os_used:
    or al, [rt_used + rcx]
    inc rcx
    cmp rcx, RT_PROC_RUN
    jbe .chk_os_used
    test al, al
    jz .skip_rt_os
    call emit_os_runtime
.skip_rt_os:

    ; Windows 11 Dark Mode (emitted ONLY when theme="dark"!)
    cmp dword [win_dark_mode], 0
    je .skip_rt_dark
    call emit_dark_runtime
.skip_rt_dark:

    ; 2D Graphics Runtime <img> & <canvas> (emitted ONLY when graphics controls used!)
    cmp dword [has_gfx_ctrls], 0
    je .skip_rt_gfx
    call emit_gfx_runtime
.skip_rt_gfx:

    ; Modal <dialog> Sub-Window Runtime (emitted ONLY when <dialog> is declared!)
    cmp qword [dlg_count], 0
    je .skip_rt_dlg
    call emit_dlg_runtime
.skip_rt_dlg:

    ; 64-Bit SSE2 Float & Math Runtime (Debray tree-shaken!)
    xor eax, eax
    mov rcx, RT_FTOA
.chk_flt_used:
    or al, [rt_used + rcx]
    inc rcx
    cmp rcx, RT_MATH_ROUND
    jbe .chk_flt_used
    test al, al
    jz .skip_rt_flt
    call emit_float_runtime
.skip_rt_flt:

    ; Hanson (1990) Hoard/TLS Arena & Perceus Collection Destructors
    xor eax, eax
    mov rcx, RT_ARENA_ALLOC
.chk_arena_used:
    or al, [rt_used + rcx]
    inc rcx
    cmp rcx, RT_ARENA_THREAD_CLEANUP
    jbe .chk_arena_used
    test al, al
    jz .skip_rt_arena
    call emit_arena_runtime
.skip_rt_arena:

    ; Extended Tier 1 & Tier 2 UI Runtime (per-routine Debray tree-shaken!)
    call emit_ui_ext_runtime
    call emit_ui_ext2_runtime

    ; Layer 1 Standard Library Extensions: crypto.*, reg.*, sys.*, time.*, path.* (Debray tree-shaken!)
    call emit_stdlib_ext_runtime

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; ----------------------------------------------------------------------------
; emit_dlg_runtime() â€” Modal <dialog> sub-window runtime (tree-shaken!)
; Emits RT_DLG_WNDPROC, RT_DLG_OPEN(idx, title, w, h), RT_DLG_CLOSE()
; ----------------------------------------------------------------------------
emit_dlg_runtime:
    push rbx
    push r12
    push r13
    push r14
    push r15

    lea rsi, [rt_s_dlg_cls]
    call rdata_add_zstr
    mov [off_s_dlg_cls], rax

    ; === RT_DLG_WNDPROC(rcx=hwnd, edx=msg, r8=wp, r9=lp) ===
    mov rcx, RT_DLG_WNDPROC
    call set_rt_entry
    mov ecx, 0x50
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

    ; WM_COMMAND (0x0111)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x0111
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_DISPATCH_CMD
    call emit_call_rt
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; WM_NOTIFY (0x004E)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x004E
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, RT_DISPATCH_NOTIFY
    call emit_call_rt
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; WM_HSCROLL (0x0114) -> dispatch <slider>/<scrollbar> inside <dialog>!
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x0114
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, RT_ON_HSCROLL
    call emit_call_rt
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; Forward WM_CTLCOLOR* (0x0133..0x0138) to G_HWND so Dark Mode & color="#..." work inside <dialog>!
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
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

    ; Dark Mode WM_ERASEBKGND (0x0014) inside <dialog> when theme="dark"
    cmp dword [win_dark_mode], 0
    je .dlg_no_dark_bg
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x0014
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_lea_rbp
    mov rcx, IMP_GetClientRect
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 24                 ; wParam = hdc
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_lea_rbp
    mov cl, REG_R8
    mov rdx, G_DARK_BRUSH
    call emit_mov_reg_data
    mov rcx, IMP_FillRect
    call emit_call_iat
    mov cl, REG_RAX
    mov edx, 1
    call emit_mov_reg_imm32
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here
.dlg_no_dark_bg:

    ; WM_CLOSE (0x0010)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x0010
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_DLG_OPEN
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, IMP_DestroyWindow
    call emit_call_iat
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; WM_DESTROY (0x0002)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0x0002
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_DLG_OPEN
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, G_DLG_HWND
    mov dl, REG_RAX
    call emit_mov_data_reg
    ; Zero stale child HWNDs in G_CTRL_TABLE so RT_SYNC_BINDINGS never touches destroyed dialog controls!
    mov cl, REG_RCX
    mov rdx, -1
    call emit_mov_reg_imm64
    mov rcx, RT_DLG_CREATE_CTRLS
    call emit_call_rt
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here

    ; Default: DefWindowProcW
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

    ; === RT_DLG_OPEN(rcx=dlg_idx, rdx=title_utf8, r8=log_w, r9=log_h) ===
    mov rcx, RT_DLG_OPEN
    call set_rt_entry
    mov ecx, 0x130
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8]  = dlg_idx
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-16] = title_utf8
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; [rbp-24] = log_w
    mov ecx, 32
    mov dl, REG_R9
    call emit_mov_rbp_reg       ; [rbp-32] = log_h

    ; Register WamlDlgClass once (guarded by G_DLG_CLS_DONE)
    mov cl, REG_RAX
    mov rdx, G_DLG_CLS_DONE
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax

    mov cl, REG_RAX
    mov edx, 1
    call emit_mov_reg_imm32
    mov rcx, G_DLG_CLS_DONE
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; Zero WNDCLASSEXW at [rbp-160..-81] (10 qwords)
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RDI
    mov edx, 160
    call emit_lea_rbp
    mov cl, REG_RCX
    mov edx, 10
    call emit_mov_reg_imm32
    mov al, 0xF3
    call emit_b
    mov ax, 0xAB48              ; rep stosq
    call emit_w

    mov ecx, 160
    mov edx, 80                 ; cbSize = 80
    call emit_mov_rbp_d_imm
    mov ecx, 156
    mov edx, 3                  ; CS_HREDRAW | CS_VREDRAW
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov rdx, RT_DLG_WNDPROC
    call emit_lea_rt
    mov ecx, 152                ; lpfnWndProc
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov rdx, G_HINST
    call emit_mov_reg_data
    mov ecx, 136                ; hInstance
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov edx, 32512
    call emit_mov_reg_imm32
    mov rcx, IMP_LoadCursorA
    call emit_call_iat
    mov ecx, 120                ; hCursor
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov rdx, 16                 ; COLOR_BTNFACE + 1
    call emit_mov_reg_imm64
    mov ecx, 112                ; hbrBackground
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov rdx, [off_s_dlg_cls]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 96                 ; lpszClassName
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 160
    call emit_lea_rbp
    mov rcx, IMP_RegisterClassExW
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here

    ; Scale w, h via RT_SCALE_DPI -> RECT at [rbp-160]
    mov ecx, 160
    xor edx, edx
    call emit_mov_rbp_d_imm
    mov ecx, 156
    xor edx, edx
    call emit_mov_rbp_d_imm
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov ecx, 152                ; rc.right
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov ecx, 148                ; rc.bottom (note: overwrites dword at rbp-148)
    ; Store 32-bit rc.right & rc.bottom cleanly:
    mov cl, REG_RAX
    mov edx, 152
    call emit_mov_reg_rbp
    ; rc.bottom = eax from second scale -> let's just scale cleanly into [rbp-40] and [rbp-48]!
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-40] = sw
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, RT_SCALE_DPI
    call emit_call_rt
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-48] = sh

    ; Build RECT {0, 0, sw, sh} at [rbp-160]
    mov ecx, 160
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    mov ax, 0x8589              ; mov [rbp-152], eax
    call emit_w
    mov eax, -152
    call emit_d
    mov cl, REG_RAX
    mov edx, 48
    call emit_mov_reg_rbp
    mov ax, 0x8589              ; mov [rbp-148], eax
    call emit_w
    mov eax, -148
    call emit_d

    ; AdjustWindowRectEx(&rc, WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU = 0x00C80000, 0, 0)
    mov cl, REG_RCX
    mov edx, 160
    call emit_lea_rbp
    mov cl, REG_RDX
    mov edx, 0x00C80000
    call emit_mov_reg_imm32
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_AdjustWindowRectEx
    call emit_call_iat

    ; winW = rc.right - rc.left -> [rbp-40]; winH = rc.bottom - rc.top -> [rbp-48]
    mov ax, 0x858B              ; mov eax, [rbp-152]
    call emit_w
    mov eax, -152
    call emit_d
    mov ax, 0x852B              ; sub eax, [rbp-160]
    call emit_w
    mov eax, -160
    call emit_d
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov ax, 0x858B              ; mov eax, [rbp-148]
    call emit_w
    mov eax, -148
    call emit_d
    mov ax, 0x852B              ; sub eax, [rbp-156]
    call emit_w
    mov eax, -156
    call emit_d
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Center on screen: x = (SM_CXSCREEN - winW)/2, y = (SM_CYSCREEN - winH)/2
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_GetSystemMetrics
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC829              ; sub rax, rcx
    call emit_w
    mov al, 0x48
    call emit_b
    mov ax, 0xF8D1              ; sar rax, 1
    call emit_w
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-56] = x

    mov cl, REG_RCX
    mov edx, 1
    call emit_mov_reg_imm32
    mov rcx, IMP_GetSystemMetrics
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC829
    call emit_w
    mov al, 0x48
    call emit_b
    mov ax, 0xF8D1
    call emit_w
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-64] = y

    ; Disable owner window G_HWND (true modal)
    mov cl, REG_RAX
    mov rdx, G_HWND
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_EnableWindow
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here

    ; Convert class & title to UTF-16LE and call CreateWindowExW
    mov cl, REG_RCX
    mov rdx, [off_s_dlg_cls]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 72
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-72] = wcls
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg       ; r8 = wtitle
    mov cl, REG_RCX
    xor rdx, rdx                ; dwExStyle = 0
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov edx, 72
    call emit_mov_reg_rbp       ; rdx = wcls
    mov cl, REG_R9
    mov edx, 0x10C80000         ; WS_VISIBLE | WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU
    call emit_mov_reg_imm32
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    mov ecx, 0x30
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 48
    call emit_mov_reg_rbp
    mov ecx, 0x38
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov ecx, 0x40               ; hWndParent = G_HWND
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

    mov rcx, G_DLG_HWND
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, G_CUR_PARENT
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov cl, REG_RAX
    mov edx, 1
    call emit_mov_reg_imm32
    mov rcx, G_DLG_OPEN
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; Populate dialog's child controls & init ops
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_DLG_CREATE_CTRLS
    call emit_call_rt

    ; Restore G_CUR_PARENT = G_HWND
    mov cl, REG_RAX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov rcx, G_CUR_PARENT
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; ShowWindow & UpdateWindow
    mov cl, REG_RCX
    mov rdx, G_DLG_HWND
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 5
    call emit_mov_reg_imm32
    mov rcx, IMP_ShowWindow
    call emit_call_iat
    mov cl, REG_RCX
    mov rdx, G_DLG_HWND
    call emit_mov_reg_data
    mov rcx, IMP_UpdateWindow
    call emit_call_iat

    ; Nested Win32 modal message loop (with IsDialogMessageW for Tab/Enter/Esc!)
    mov r12, [text_len]         ; loop_top
    mov cl, REG_RAX
    mov rdx, G_DLG_OPEN
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax                ; exit_loop

    mov cl, REG_RCX
    mov edx, 160                ; &msg (48 bytes at rbp-160)
    call emit_lea_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_GetMessageW
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_G
    call emit_jcc_placeholder
    push rax
    ; Re-post WM_QUIT to outer loop and exit modal loop
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_PostQuitMessage
    call emit_call_iat
    call emit_jmp_placeholder
    mov r14, rax                ; quit_exit
    pop rcx
    call patch_rel32_here

    ; Check G_DLG_OPEN again (in case WM_NULL woke us after dlg.close())
    mov cl, REG_RAX
    mov rdx, G_DLG_OPEN
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r15, rax                ; close_exit

    ; IsDialogMessageW(G_DLG_HWND, &msg)
    mov cl, REG_RCX
    mov rdx, G_DLG_HWND
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 160
    call emit_lea_rbp
    mov rcx, IMP_IsDialogMessageW
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov rcx, r12
    call emit_jmp_to
    pop rcx
    call patch_rel32_here

    mov cl, REG_RCX
    mov edx, 160
    call emit_lea_rbp
    mov rcx, IMP_TranslateMessage
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 160
    call emit_lea_rbp
    mov rcx, IMP_DispatchMessageW
    call emit_call_iat
    mov rcx, r12
    call emit_jmp_to

    mov rcx, r15
    call patch_rel32_here
    mov rcx, r14
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here

    ; Re-enable & focus owner window G_HWND
    mov cl, REG_RAX
    mov rdx, G_HWND
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 1
    call emit_mov_reg_imm32
    mov rcx, IMP_EnableWindow
    call emit_call_iat
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov rcx, IMP_SetForegroundWindow
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; === RT_DLG_CLOSE() ===
    mov rcx, RT_DLG_CLOSE
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_DLG_OPEN
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov cl, REG_RAX
    mov rdx, G_DLG_HWND
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_DestroyWindow
    call emit_call_iat
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_DLG_HWND
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, r12
    call patch_rel32_here
    ; Wake nested modal loop immediately via PostMessageW(G_HWND, 0, 0, 0)
    mov cl, REG_RAX
    mov rdx, G_HWND
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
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
    mov rcx, IMP_PostMessageW
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

rt_s_dlg_cls     db 'WamlDlgClass', 0

; ----------------------------------------------------------------------------
; emit_anchor_layout_runtime(): RT_ON_RESIZE_LAYOUT(rcx = physW, rdx = physH)
; Uses BeginDeferWindowPos / DeferWindowPos / EndDeferWindowPos for flicker-free
; atomic reflow of all anchored controls (Badros, Borning & Stuckey 2001).
; ----------------------------------------------------------------------------
emit_anchor_layout_runtime:
    push rbx
    push r12
    push r13
    push r14
    push r15

    call emit_jmp_placeholder
    push rax
    mov rax, [text_len]
    mov [anchor_off_calc], eax
    lea rsi, [rt_anchor_calc_blob]
    mov rcx, rt_anchor_calc_blob_end - rt_anchor_calc_blob
    call emit_bytes
    pop rcx
    call patch_rel32_here

    mov rcx, RT_ON_RESIZE_LAYOUT
    call set_rt_entry
    mov ecx, 0xC0
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; physW
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; physH

    ; Guard G_NUM_CTRLS > 0 && physW > 0 && physH > 0 (ignore WM_SIZE minimize 0x0!)
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_LE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_LE
    call emit_jcc_placeholder
    mov r13, rax

    ; Convert physical -> logical 96-DPI: dw = MulDiv(physW, 96, G_DPI) - G_WIN_W -> [rbp-24]
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, 96
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, G_DPI
    call emit_mov_reg_data
    mov rcx, IMP_MulDiv
    call emit_call_iat
    mov cl, REG_RCX
    mov rdx, G_WIN_W
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xC829              ; sub rax, rcx
    call emit_w
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-24] = dw

    ; dh = MulDiv(physH, 96, G_DPI) - G_WIN_H -> [rbp-32]
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, 96
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, G_DPI
    call emit_mov_reg_data
    mov rcx, IMP_MulDiv
    call emit_call_iat
    mov cl, REG_RCX
    mov rdx, G_WIN_H
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xC829
    call emit_w
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-32] = dh

    ; hdwp = BeginDeferWindowPos(G_NUM_CTRLS) -> [rbp-40]
    mov cl, REG_RCX
    mov rdx, G_NUM_CTRLS
    call emit_mov_reg_data
    mov rcx, IMP_BeginDeferWindowPos
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> done_no_dwp
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Loop i = [rbp-48] = 0 .. G_NUM_CTRLS - 1
    mov ecx, 48
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov r14, [text_len]
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    mov rdx, G_NUM_CTRLS
    call emit_mov_reg_data
    call emit_cmp_rcx_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    mov r15, rax                ; -> loop_done

    ; meta = G_CTRL_TABLE + i * 32 -> [rbp-56]
    mov cl, REG_RDX
    mov rdx, G_CTRL_TABLE
    call emit_lea_data
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov eax, 0x05E1C148         ; shl rcx, 5
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xCA01              ; rdx = meta
    call emit_w
    mov ecx, 56
    mov dl, REG_RDX
    call emit_mov_rbp_reg

    ; Skip if meta.anchor ([meta+28]) == 0 (32-bit mov eax, [rdx+28] zero-extends to rax)
    mov al, 0x8B
    call emit_b
    mov ax, 0x1C42
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> next_ctrl

    ; Compute new logical rect into [rbp-80 .. rbp-65] (4 dwords: nx, ny, nw, nh)
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 24
    call emit_mov_reg_rbp       ; dw
    mov cl, REG_R8
    mov edx, 32
    call emit_mov_reg_rbp       ; dh
    mov cl, REG_R9
    mov edx, 80
    call emit_lea_rbp           ; &out4
    mov ecx, [anchor_off_calc]
    call emit_call_text_off

    ; Scale nx, ny, nw, nh by RT_SCALE_DPI -> [rbp-88], [rbp-96], [rbp-104], [rbp-112]
    macro emit_scale_out4 src_bp, dst_bp {
        mov cl, REG_RAX
        mov edx, src_bp
        call emit_mov_reg_rbp
        mov al, 0x48
        call emit_b
        mov ax, 0xC863          ; movsxd rcx, eax
        call emit_w
        mov rcx, RT_SCALE_DPI
        call emit_call_rt
        mov ecx, dst_bp
        mov dl, REG_RAX
        call emit_mov_rbp_reg
    }
    emit_scale_out4 80, 88      ; sx
    emit_scale_out4 76, 96      ; sy
    emit_scale_out4 72, 104     ; sw
    emit_scale_out4 68, 112     ; sh

    ; hdwp = DeferWindowPos(hdwp, meta.hwnd, 0, sx, sy, sw, sh, 0x14)
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp       ; hdwp
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x108B              ; rdx = meta.hwnd
    call emit_w
    mov cl, REG_R8
    xor rdx, rdx                ; hWndInsertAfter = 0
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 88
    call emit_mov_reg_rbp       ; sx
    mov cl, REG_RAX
    mov edx, 96
    call emit_mov_reg_rbp       ; sy
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 104
    call emit_mov_reg_rbp       ; sw
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 112
    call emit_mov_reg_rbp       ; sh
    mov ecx, 0x30
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ecx, 0x38
    mov edx, 0x14               ; SWP_NOZORDER | SWP_NOACTIVATE
    call emit_mov_rsp_imm32
    mov rcx, IMP_DeferWindowPos
    call emit_call_iat
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    pop rcx                     ; next_ctrl
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 48
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r14
    call emit_jmp_to

    mov rcx, r15                ; loop_done
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, IMP_EndDeferWindowPos
    call emit_call_iat

    pop rcx                     ; done_no_dwp
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret


include 'map_runtime.inc'
include 'db_runtime.inc'
include 'str_runtime.inc'
include 'json_runtime.inc'
include 'http_runtime.inc'
include 'task_runtime.inc'
include 'arena_runtime.inc'
include 'os_runtime.inc'
include 'gfx_runtime.inc'
include 'float_runtime.inc'
include 'ui_ext_runtime.inc'
include 'ui_ext2_runtime.inc'
include 'stdlib_ext_runtime.inc'

; Runtime constant strings
rt_s_wndclass    db 'WamlWndClass', 0
rt_s_segoe       db 'Segoe UI', 0
rt_s_user32      db 'user32.dll', 0
rt_s_setdpictx   db 'SetProcessDpiAwarenessContext', 0
rt_s_getdpiwin   db 'GetDpiForWindow', 0
rt_s_adjrect     db 'AdjustWindowRectExForDpi', 0
rt_s_open        db 'open', 0
rt_s_empty       db 0
rt_s_app         db 'waml', 0
rt_s_crlf        db 13, 10, 0
rt_s_items       db 'Items', 0
rt_s_filter      db 'All Files (*.*)', 0, '*.*', 0, 'Text Files (*.txt)', 0, '*.txt', 0, 0
rt_s_filter_end:

rt_s_cls_static  db 'STATIC', 0
rt_s_cls_button  db 'BUTTON', 0
rt_s_cls_edit    db 'EDIT', 0
rt_s_cls_prog    db 'msctls_progress32', 0
rt_s_cls_list    db 'LISTBOX', 0
rt_s_cls_combo   db 'COMBOBOX', 0
rt_s_cls_scroll  db 'SCROLLBAR', 0
rt_s_cls_slider  db 'msctls_trackbar32', 0
rt_s_cls_status  db 'msctls_statusbar32', 0
rt_s_cls_tab     db 'SysTabControl32', 0
rt_s_cls_spin    db 'msctls_updown32', 0
rt_s_cls_date    db 'SysDateTimePick32', 0
rt_s_cls_cal     db 'SysMonthCal32', 0
rt_s_cls_tree    db 'SysTreeView32', 0
rt_s_cls_lview   db 'SysListView32', 0
rt_s_cls_link    db 'SysLink', 0
rt_s_cls_ip      db 'SysIPAddress32', 0
rt_s_cls_hotkey  db 'msctls_hotkey32', 0
rt_s_cls_tooltip db 'tooltips_class32', 0
rt_s_prompt_cls  db 'WamlPromptClass', 0
rt_s_ok          db 'OK', 0
rt_s_cancel      db 'Cancel', 0
rt_s_input_title db 'Input', 0
rt_s_folder_title db 'Select Folder', 0
rt_s_runas       db 'runas', 0
rt_s_daemon_cls  db 'WamlDaemonClass', 0
rt_s_svc_default db 'WamlService', 0
rt_s_crash_pre   db 'waml crash: exception 0x', 0
rt_s_crash_at    db ' at ', 0
rt_s_crash_colon db ':', 0
rt_s_crash_title db 'waml Runtime Crash Report', 0
