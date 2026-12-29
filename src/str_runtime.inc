; ============================================================================
; Waml Compiler - String Standard Library Runtime (Debray Tree-Shaken)
; Emitted ONLY when any string method (.trim, .toLowerCase, .toUpperCase,
; .contains, .startsWith, .endsWith, .indexOf, .slice, .replace, .split)
; is called in the program.
; ============================================================================

; Pure PIC blob: rt_str_indexof_blob(rcx = hay, rdx = needle) -> rax (index or -1)
rt_str_indexof_blob:
    test rcx, rcx
    jz .not_found
    test rdx, rdx
    jz .not_found
    cmp byte [rdx], 0
    je .ret_zero                ; empty needle always matches at 0
    mov r8, rcx                 ; base
.outer:
    mov al, [rcx]
    test al, al
    jz .not_found
    mov r9, rcx
    mov r10, rdx
.inner:
    mov r11b, [r10]
    test r11b, r11b
    jz .found
    cmp byte [r9], r11b
    jne .next
    inc r9
    inc r10
    jmp .inner
.next:
    inc rcx
    jmp .outer
.found:
    mov rax, rcx
    sub rax, r8
    ret
.ret_zero:
    xor eax, eax
    ret
.not_found:
    mov rax, -1
    ret
rt_str_indexof_blob_end:

; Pure PIC blob: rt_str_contains_blob(rcx = hay, rdx = needle) -> rax (0 or 1)
rt_str_contains_blob:
    test rcx, rcx
    jz .no
    test rdx, rdx
    jz .no
    cmp byte [rdx], 0
    je .yes
.outer:
    mov al, [rcx]
    test al, al
    jz .no
    mov r9, rcx
    mov r10, rdx
.inner:
    mov r11b, [r10]
    test r11b, r11b
    jz .yes
    cmp byte [r9], r11b
    jne .next
    inc r9
    inc r10
    jmp .inner
.next:
    inc rcx
    jmp .outer
.yes:
    mov eax, 1
    ret
.no:
    xor eax, eax
    ret
rt_str_contains_blob_end:

; Pure PIC blob: rt_str_starts_blob(rcx = str, rdx = prefix) -> rax (0 or 1)
rt_str_starts_blob:
    test rcx, rcx
    jz .no
    test rdx, rdx
    jz .no
.lp:
    mov al, [rdx]
    test al, al
    jz .yes
    cmp [rcx], al
    jne .no
    inc rcx
    inc rdx
    jmp .lp
.yes:
    mov eax, 1
    ret
.no:
    xor eax, eax
    ret
rt_str_starts_blob_end:

; Pure PIC blob: rt_str_ends_blob(rcx = str, rdx = suffix) -> rax (0 or 1)
rt_str_ends_blob:
    test rcx, rcx
    jz .no
    test rdx, rdx
    jz .no
    xor r8, r8
.l1:
    cmp byte [rcx + r8], 0
    je .l1_done
    inc r8
    jmp .l1
.l1_done:
    xor r9, r9
.l2:
    cmp byte [rdx + r9], 0
    je .l2_done
    inc r9
    jmp .l2
.l2_done:
    cmp r9, r8
    ja .no
    sub r8, r9
    add rcx, r8
.cmp_lp:
    test r9, r9
    jz .yes
    mov al, [rcx]
    cmp al, [rdx]
    jne .no
    inc rcx
    inc rdx
    dec r9
    jmp .cmp_lp
.yes:
    mov eax, 1
    ret
.no:
    xor eax, eax
    ret
rt_str_ends_blob_end:

; Pure PIC blob: rt_str_trim_bounds_blob(rcx = str, rdx = &out_start) -> rax = trimmed_len
rt_str_trim_bounds_blob:
    test rcx, rcx
    jz .empty
.skip_lead:
    mov al, [rcx]
    cmp al, ' '
    je .adv_l
    cmp al, 9
    je .adv_l
    cmp al, 10
    je .adv_l
    cmp al, 13
    je .adv_l
    jmp .lead_done
.adv_l:
    inc rcx
    jmp .skip_lead
.lead_done:
    mov [rdx], rcx
    xor rax, rax
.len_lp:
    cmp byte [rcx + rax], 0
    je .trim_tail
    inc rax
    jmp .len_lp
.trim_tail:
    test rax, rax
    jz .done
    mov r8b, [rcx + rax - 1]
    cmp r8b, ' '
    je .dec_t
    cmp r8b, 9
    je .dec_t
    cmp r8b, 10
    je .dec_t
    cmp r8b, 13
    je .dec_t
    jmp .done
.dec_t:
    dec rax
    jmp .trim_tail
.empty:
    mov qword [rdx], 0
    xor eax, eax
.done:
    ret
rt_str_trim_bounds_blob_end:

; Pure PIC blob: rt_str_lower_inplace_blob(rcx = str) -> rax = str
rt_str_lower_inplace_blob:
    mov rax, rcx
    test rcx, rcx
    jz .done
.lp:
    mov dl, [rcx]
    test dl, dl
    jz .done
    cmp dl, 'A'
    jb .nx
    cmp dl, 'Z'
    ja .nx
    add dl, 32
    mov [rcx], dl
.nx:
    inc rcx
    jmp .lp
.done:
    ret
rt_str_lower_inplace_blob_end:

; Pure PIC blob: rt_str_upper_inplace_blob(rcx = str) -> rax = str
rt_str_upper_inplace_blob:
    mov rax, rcx
    test rcx, rcx
    jz .done
.lp:
    mov dl, [rcx]
    test dl, dl
    jz .done
    cmp dl, 'a'
    jb .nx
    cmp dl, 'z'
    ja .nx
    sub dl, 32
    mov [rcx], dl
.nx:
    inc rcx
    jmp .lp
.done:
    ret
rt_str_upper_inplace_blob_end:

; Pure PIC blob: rt_str_slice_bounds_blob(rcx=str, rdx=start, r8=end, r9=&out_start) -> rax=len
rt_str_slice_bounds_blob:
    test rcx, rcx
    jz .empty
    xor r10, r10
.len_lp:
    cmp byte [rcx + r10], 0
    je .len_ok
    inc r10
    jmp .len_lp
.len_ok:
    ; Normalize negative start/end
    cmp rdx, 0
    jge .s_pos
    add rdx, r10
    cmp rdx, 0
    jge .s_pos
    xor rdx, rdx
.s_pos:
    cmp rdx, r10
    jle .s_ok
    mov rdx, r10
.s_ok:
    cmp r8, 0
    jge .e_pos
    add r8, r10
    cmp r8, 0
    jge .e_pos
    xor r8, r8
.e_pos:
    cmp r8, r10
    jle .e_ok
    mov r8, r10
.e_ok:
    cmp r8, rdx
    jle .empty
    lea rax, [rcx + rdx]
    mov [r9], rax
    mov rax, r8
    sub rax, rdx
    ret
.empty:
    mov qword [r9], 0
    xor eax, eax
    ret
rt_str_slice_bounds_blob_end:

; Pure PIC blob: rt_str_rep_calc_blob(rcx=str, rdx=old, r8=new) -> rax=needed_bytes (or -1 if no match/empty old)
rt_str_rep_calc_blob:
    test rcx, rcx
    jz .no_op
    test rdx, rdx
    jz .no_op
    cmp byte [rdx], 0
    je .no_op
    ; Compute old_len -> r9, new_len -> r10, str_len -> r11
    xor r9, r9
.ol:
    cmp byte [rdx + r9], 0
    je .ol_ok
    inc r9
    jmp .ol
.ol_ok:
    xor r10, r10
    test r8, r8
    jz .nl_ok
.nl:
    cmp byte [r8 + r10], 0
    je .nl_ok
    inc r10
    jmp .nl
.nl_ok:
    xor r11, r11
.sl:
    cmp byte [rcx + r11], 0
    je .sl_ok
    inc r11
    jmp .sl
.sl_ok:
    ; Count non-overlapping occurrences in rax
    push rbx
    xor rax, rax
    mov rbx, rcx
.cnt_lp:
    cmp byte [rbx], 0
    je .cnt_done
    ; Check match at rbx
    push rcx
    xor rcx, rcx
.m_lp:
    cmp rcx, r9
    jae .m_yes
    mov r8b, [rbx + rcx]
    cmp r8b, [rdx + rcx]
    jne .m_no
    inc rcx
    jmp .m_lp
.m_yes:
    pop rcx
    inc rax
    add rbx, r9
    jmp .cnt_lp
.m_no:
    pop rcx
    inc rbx
    jmp .cnt_lp
.cnt_done:
    pop rbx
    test rax, rax
    jz .no_op
    ; needed = str_len + count * (new_len - old_len)
    sub r10, r9
    imul rax, r10
    add rax, r11
    ret
.no_op:
    mov rax, -1
    ret
rt_str_rep_calc_blob_end:

; Pure PIC blob: rt_str_rep_fill_blob(rcx=dst, rdx=str, r8=old, r9=new) -> rax=dst
rt_str_rep_fill_blob:
    push rbx
    push rsi
    push rdi
    mov rdi, rcx                ; dst cursor
    mov rax, rcx                ; return original dst
    mov rsi, rdx                ; src cursor
    ; old_len -> r10
    xor r10, r10
.ol:
    cmp byte [r8 + r10], 0
    je .ol_ok
    inc r10
    jmp .ol
.ol_ok:
.lp:
    mov bl, [rsi]
    test bl, bl
    jz .fin
    ; Match old at rsi?
    xor rcx, rcx
.m_lp:
    cmp rcx, r10
    jae .do_rep
    mov r11b, [rsi + rcx]
    cmp r11b, [r8 + rcx]
    jne .copy_one
    inc rcx
    jmp .m_lp
.do_rep:
    ; Copy new (r9) into rdi
    test r9, r9
    jz .skip_new
    xor rcx, rcx
.cn_lp:
    mov r11b, [r9 + rcx]
    test r11b, r11b
    jz .skip_new
    mov [rdi], r11b
    inc rdi
    inc rcx
    jmp .cn_lp
.skip_new:
    add rsi, r10
    jmp .lp
.copy_one:
    mov [rdi], bl
    inc rdi
    inc rsi
    jmp .lp
.fin:
    mov byte [rdi], 0
    pop rdi
    pop rsi
    pop rbx
    ret
rt_str_rep_fill_blob_end:

; ----------------------------------------------------------------------------
; emit_str_runtime() : Emits all 10 String stdlib runtime helpers
; ----------------------------------------------------------------------------
emit_str_runtime:
    push rbx
    push r12
    push r13
    push r14
    push r15

    ; 121. RT_STR_INDEXOF(rcx=hay, rdx=needle) -> rax
    mov rcx, RT_STR_INDEXOF
    call set_rt_entry
    lea rsi, [rt_str_indexof_blob]
    mov rcx, rt_str_indexof_blob_end - rt_str_indexof_blob
    call emit_bytes

    ; 122. RT_STR_CONTAINS(rcx=hay, rdx=needle) -> rax (0/1)
    mov rcx, RT_STR_CONTAINS
    call set_rt_entry
    lea rsi, [rt_str_contains_blob]
    mov rcx, rt_str_contains_blob_end - rt_str_contains_blob
    call emit_bytes

    ; 123. RT_STR_STARTS(rcx=str, rdx=prefix) -> rax (0/1)
    mov rcx, RT_STR_STARTS
    call set_rt_entry
    lea rsi, [rt_str_starts_blob]
    mov rcx, rt_str_starts_blob_end - rt_str_starts_blob
    call emit_bytes

    ; 124. RT_STR_ENDS(rcx=str, rdx=suffix) -> rax (0/1)
    mov rcx, RT_STR_ENDS
    call set_rt_entry
    lea rsi, [rt_str_ends_blob]
    mov rcx, rt_str_ends_blob_end - rt_str_ends_blob
    call emit_bytes

    ; 118. RT_STR_TRIM(rcx=str) -> rax = heap-allocated trimmed UTF-8 string
    mov rcx, RT_STR_TRIM
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    ; Inline trim_bounds: call local blob right after epilogue? Even cleaner: emit inline!
    mov cl, REG_RDX
    mov edx, 8
    call emit_lea_rbp           ; [rbp-8] = out_start
    call emit_jmp_placeholder
    mov r12, rax
    mov r13, [text_len]         ; trim_bounds helper offset
    lea rsi, [rt_str_trim_bounds_blob]
    mov rcx, rt_str_trim_bounds_blob_end - rt_str_trim_bounds_blob
    call emit_bytes
    mov rcx, r12
    call patch_rel32_here
    mov ecx, r13d
    call emit_call_text_off     ; rax = trimmed_len
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-16] = len
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF              ; inc rax (len + 1)
    call emit_w
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_ARENA_ALLOC
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-24] = dst
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp       ; src
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp       ; len
    mov rcx, RT_MEM_COPY
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    call emit_epilogue

    ; 119. RT_STR_LOWER(rcx=str) -> rax = arena-allocated lowercase copy
    mov rcx, RT_STR_LOWER
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov rcx, IMP_lstrlenA
    call emit_call_iat
    mov ax, 0xC089
    call emit_w
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_ARENA_ALLOC
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_MEM_COPY
    call emit_call_rt
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    call emit_jmp_placeholder
    mov r12, rax
    mov r13, [text_len]
    lea rsi, [rt_str_lower_inplace_blob]
    mov rcx, rt_str_lower_inplace_blob_end - rt_str_lower_inplace_blob
    call emit_bytes
    mov rcx, r12
    call patch_rel32_here
    mov ecx, r13d
    call emit_call_text_off
    call emit_epilogue

    ; 120. RT_STR_UPPER(rcx=str) -> rax = arena-allocated uppercase copy
    mov rcx, RT_STR_UPPER
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov rcx, IMP_lstrlenA
    call emit_call_iat
    mov ax, 0xC089
    call emit_w
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_ARENA_ALLOC
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_MEM_COPY
    call emit_call_rt
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    call emit_jmp_placeholder
    mov r12, rax
    mov r13, [text_len]
    lea rsi, [rt_str_upper_inplace_blob]
    mov rcx, rt_str_upper_inplace_blob_end - rt_str_upper_inplace_blob
    call emit_bytes
    mov rcx, r12
    call patch_rel32_here
    mov ecx, r13d
    call emit_call_text_off
    call emit_epilogue

    ; 125. RT_STR_SLICE(rcx=str, rdx=start, r8=end) -> rax = heap-allocated slice
    mov rcx, RT_STR_SLICE
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov cl, REG_R9
    mov edx, 8
    call emit_lea_rbp           ; [rbp-8] = out_start
    call emit_jmp_placeholder
    mov r12, rax
    mov r13, [text_len]
    lea rsi, [rt_str_slice_bounds_blob]
    mov rcx, rt_str_slice_bounds_blob_end - rt_str_slice_bounds_blob
    call emit_bytes
    mov rcx, r12
    call patch_rel32_here
    mov ecx, r13d
    call emit_call_text_off     ; rax = slice_len
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-16] = len
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_ARENA_ALLOC
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_MEM_COPY
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    call emit_epilogue

    ; 126. RT_STR_REPLACE(rcx=str, rdx=old, r8=new) -> rax = heap-allocated replaced string
    mov rcx, RT_STR_REPLACE
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; str
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; old
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; new

    ; Emit calc & fill helpers behind a jump
    call emit_jmp_placeholder
    mov r12, rax
    mov r13, [text_len]         ; calc helper
    lea rsi, [rt_str_rep_calc_blob]
    mov rcx, rt_str_rep_calc_blob_end - rt_str_rep_calc_blob
    call emit_bytes
    mov r14, [text_len]         ; fill helper
    lea rsi, [rt_str_rep_fill_blob]
    mov rcx, rt_str_rep_fill_blob_end - rt_str_rep_fill_blob
    call emit_bytes
    mov rcx, r12
    call patch_rel32_here

    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 24
    call emit_mov_reg_rbp
    mov ecx, r13d
    call emit_call_text_off     ; rax = out_len or -1
    ; If rax < 0 -> no match: return original str directly (zero heap leak!)
    call emit_test_rax_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    mov r15, rax
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    call emit_epilogue

    mov rcx, r15
    call patch_rel32_here
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF              ; out_len + 1
    call emit_w
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_ARENA_ALLOC
    call emit_call_rt
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg       ; dst
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp       ; str
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp       ; old
    mov cl, REG_R9
    mov edx, 24
    call emit_mov_reg_rbp       ; new
    mov ecx, r14d
    call emit_call_text_off     ; returns dst in rax
    call emit_epilogue

    ; 127. RT_STR_SPLIT(rcx=str, rdx=sep) -> rax = array of heap-allocated strings (tag 2)
    mov rcx, RT_STR_SPLIT
    call set_rt_entry
    mov ecx, 0x70
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8]  = cur_ptr
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-16] = sep
    mov rcx, RT_ARR_NEW
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-24] = arr
    ; Guard cur_ptr != 0
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax                ; -> done_ret

    ; sep_len = lstrlenA(sep) -> [rbp-32]
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, IMP_lstrlenA
    call emit_call_iat
    mov ax, 0xC089
    call emit_w
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-32] = sep_len
    ; If sep_len == 0 -> push single-char strings until NUL
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax                ; -> split_nonempty

    ; Empty separator loop: each byte -> 1-byte string
    mov r14, [text_len]
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x0F
    call emit_b
    mov ax, 0x00B6              ; movzx eax, byte [rax]
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> done_empty_sep
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; byte
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 2
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov ax, 0x0888              ; mov [rax], cl
    call emit_w
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov rdx, 2                  ; tag 2 = string
    call emit_mov_reg_imm64
    mov rcx, RT_ARR_PUSH
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r14
    call emit_jmp_to

    pop rcx                     ; done_empty_sep
    call patch_rel32_here
    call emit_jmp_placeholder
    push rax                    ; -> jump to done_ret

    ; split_nonempty:
    mov rcx, r13
    call patch_rel32_here
    mov r14, [text_len]         ; loop_top
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp       ; cur
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp       ; sep
    mov rcx, RT_STR_INDEXOF
    call emit_call_rt           ; rax = idx or -1
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-40] = idx
    call emit_test_rax_rax
    mov cl, CC_L
    call emit_jcc_placeholder
    mov r15, rax                ; -> last_piece

    ; Found at idx >= 0: allocate idx+1, copy cur[0..idx], push, cur += idx + sep_len
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; piece
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, RT_MEM_COPY
    call emit_call_rt
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp       ; arr
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp       ; piece
    mov cl, REG_R8
    mov rdx, 2                  ; tag 2 = string
    call emit_mov_reg_imm64
    mov rcx, RT_ARR_PUSH
    call emit_call_rt
    ; cur += idx + sep_len
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC801              ; add rax, rcx
    call emit_w
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC801              ; add rax, rcx
    call emit_w
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r14
    call emit_jmp_to

    ; last_piece: push RT_STR_DUP(cur)
    mov rcx, r15
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_STR_DUP
    call emit_call_rt
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov rdx, 2
    call emit_mov_reg_imm64
    mov rcx, RT_ARR_PUSH
    call emit_call_rt

    pop rcx                     ; from done_empty_sep
    call patch_rel32_here
    mov rcx, r12                ; done_ret
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    call emit_epilogue

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret
