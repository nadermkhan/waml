; ============================================================================
; Waml Compiler - Native RFC 8259 JSON Parser & Serializer (Debray Tree-Shaken)
; Maps JSON objects <-> Waml map (tag 6), arrays <-> Waml array (tag 5),
; strings <-> UTF-8 zstr (tag 2), numbers <-> int64 (tag 1), bool <-> tag 4,
; null <-> tag 7. Emitted ONLY when json.* is called.
; ============================================================================

; Pure PIC blob: rt_json_skip_ws_blob(rcx = cursor) -> rax = next non-ws ptr
rt_json_skip_ws_blob:
    mov rax, rcx
    test rax, rax
    jz .done
.lp:
    mov dl, [rax]
    cmp dl, ' '
    je .adv
    cmp dl, 9
    je .adv
    cmp dl, 10
    je .adv
    cmp dl, 13
    je .adv
    jmp .done
.adv:
    inc rax
    jmp .lp
.done:
    ret
rt_json_skip_ws_blob_end:

; Pure PIC blob: rt_json_parse_str_blob(rcx = ptr_after_open_quote, rdx = dst_or_0, r8 = &out_end_or_0)
;   -> rax = decoded byte length (or -1 on syntax error / unterminated string)
; Handles \", \\, \/, \b, \f, \n, \r, \t, and \uXXXX (UTF-8 1/2/3-byte encoding).
rt_json_parse_str_blob:
    push rbx
    push r12
    xor rax, rax                ; out_len = 0
.lp:
    movzx r9d, byte [rcx]
    test r9b, r9b
    jz .err                     ; unterminated string
    cmp r9b, 0x20
    jb .err                     ; unescaped control char < 0x20 forbidden by RFC 8259
    cmp r9b, '"'
    je .ok
    cmp r9b, '\'
    je .esc
    ; Literal byte
    test rdx, rdx
    jz .lit_cnt
    mov [rdx + rax], r9b
.lit_cnt:
    inc rax
    inc rcx
    jmp .lp
.esc:
    inc rcx
    movzx r9d, byte [rcx]
    test r9b, r9b
    jz .err
    cmp r9b, '"'
    je .emit_r9
    cmp r9b, '\'
    je .emit_r9
    cmp r9b, '/'
    je .emit_r9
    cmp r9b, 'b'
    jne .e_f
    mov r9d, 8
    jmp .emit_r9
.e_f:
    cmp r9b, 'f'
    jne .e_n
    mov r9d, 12
    jmp .emit_r9
.e_n:
    cmp r9b, 'n'
    jne .e_r
    mov r9d, 10
    jmp .emit_r9
.e_r:
    cmp r9b, 'r'
    jne .e_t
    mov r9d, 13
    jmp .emit_r9
.e_t:
    cmp r9b, 't'
    jne .e_u
    mov r9d, 9
    jmp .emit_r9
.e_u:
    cmp r9b, 'u'
    jne .err
    ; Decode 4 hex digits into r10d (BMP code point U+0000..U+FFFF -> UTF-8)
    xor r10d, r10d
    mov r11d, 4
.hex_lp:
    inc rcx
    movzx ebx, byte [rcx]
    shl r10d, 4
    cmp bl, '0'
    jb .err
    cmp bl, '9'
    jbe .h_dig
    cmp bl, 'a'
    jb .h_up
    cmp bl, 'f'
    ja .err
    sub bl, 'a' - 10
    jmp .h_add
.h_up:
    cmp bl, 'A'
    jb .err
    cmp bl, 'F'
    ja .err
    sub bl, 'A' - 10
    jmp .h_add
.h_dig:
    sub bl, '0'
.h_add:
    or r10d, ebx
    dec r11d
    jnz .hex_lp
    inc rcx                     ; advance past 4th hex digit
    ; Encode r10d to UTF-8
    cmp r10d, 0x80
    jae .u_2b
    test rdx, rdx
    jz .u1_c
    mov [rdx + rax], r10b
.u1_c:
    inc rax
    jmp .lp
.u_2b:
    cmp r10d, 0x800
    jae .u_3b
    test rdx, rdx
    jz .u2_c
    mov r12d, r10d
    shr r12d, 6
    or r12d, 0xC0
    mov [rdx + rax], r12b
    mov r12d, r10d
    and r12d, 0x3F
    or r12d, 0x80
    mov [rdx + rax + 1], r12b
.u2_c:
    add rax, 2
    jmp .lp
.u_3b:
    test rdx, rdx
    jz .u3_c
    mov r12d, r10d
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
.u3_c:
    add rax, 3
    jmp .lp
.emit_r9:
    test rdx, rdx
    jz .er9_c
    mov [rdx + rax], r9b
.er9_c:
    inc rax
    inc rcx
    jmp .lp
.ok:
    test rdx, rdx
    jz .no_nul
    mov byte [rdx + rax], 0
.no_nul:
    inc rcx                     ; advance past closing '"'
    test r8, r8
    jz .ret
    mov [r8], rcx
    jmp .ret
.err:
    mov rax, -1
.ret:
    pop r12
    pop rbx
    ret
rt_json_parse_str_blob_end:

; Pure PIC blob: rt_json_parse_num_blob(rcx = cursor, rdx = &out_end, r8 = &out_ok, r9 = &out_is_float)
; Returns int64 (with [r9]=0) for integer literals, or IEEE-754 double bits (with [r9]=1) for fractional/exp numbers!
rt_json_parse_num_blob:
    push rbx
    push r12
    xor rax, rax
    xor ebx, ebx                ; neg = 0
    xor r10d, r10d              ; digit count = 0
    mov qword [r9], 0           ; is_float = 0
    cmp byte [rcx], '-'
    jne .digs
    mov ebx, 1
    inc rcx
.digs:
    movzx r11d, byte [rcx]
    sub r11d, '0'
    cmp r11d, 9
    ja .after_int
    imul rax, rax, 10
    add rax, r11
    inc r10d
    inc rcx
    jmp .digs
.after_int:
    test r10d, r10d
    jz .bad
    ; Check if fractional '.' or exponent 'e'/'E' -> switch to SSE2 float!
    cmp byte [rcx], '.'
    je .to_float
    cmp byte [rcx], 'e'
    je .to_float
    cmp byte [rcx], 'E'
    je .to_float
    ; Pure integer
    test ebx, ebx
    jz .pos_int
    neg rax
.pos_int:
    mov [rdx], rcx
    mov qword [r8], 1
    pop r12
    pop rbx
    ret

.to_float:
    mov qword [r9], 1           ; is_float = 1
    cvtsi2sd xmm0, rax
    mov r12, 0x4024000000000000 ; 10.0
    movq xmm3, r12
    mov r12, 0x3FF0000000000000 ; 1.0
    movq xmm4, r12
    cmp byte [rcx], '.'
    jne .chk_exp
    inc rcx
    xor r10d, r10d
    xorpd xmm1, xmm1            ; frac = 0.0
    movapd xmm2, xmm4           ; pow10 = 1.0
.frac:
    movzx r11d, byte [rcx]
    sub r11d, '0'
    cmp r11d, 9
    ja .frac_done
    mulsd xmm1, xmm3
    cvtsi2sd xmm5, r11d
    addsd xmm1, xmm5
    mulsd xmm2, xmm3
    inc r10d
    inc rcx
    jmp .frac
.frac_done:
    test r10d, r10d
    jz .bad
    divsd xmm1, xmm2
    addsd xmm0, xmm1
.chk_exp:
    mov r11b, [rcx]
    cmp r11b, 'e'
    je .do_exp
    cmp r11b, 'E'
    jne .fin_fl
.do_exp:
    inc rcx
    xor r12d, r12d              ; exp_neg = 0
    mov r11b, [rcx]
    cmp r11b, '+'
    je .exp_s
    cmp r11b, '-'
    jne .exp_d
    mov r12d, 1
.exp_s:
    inc rcx
.exp_d:
    xor r10d, r10d
    xor eax, eax                ; exp_val
.exp_lp:
    movzx r11d, byte [rcx]
    sub r11d, '0'
    cmp r11d, 9
    ja .exp_done
    cmp eax, 308
    jae .exp_sk
    imul eax, eax, 10
    add eax, r11d
.exp_sk:
    inc r10d
    inc rcx
    jmp .exp_lp
.exp_done:
    test r10d, r10d
    jz .bad
    test eax, eax
    jz .fin_fl
    test r12d, r12d
    jnz .exp_div
.exp_mul:
    mulsd xmm0, xmm3
    dec eax
    jnz .exp_mul
    jmp .fin_fl
.exp_div:
    divsd xmm0, xmm3
    dec eax
    jnz .exp_div
.fin_fl:
    movq rax, xmm0
    test ebx, ebx
    jz .pos_fl
    mov r12, 0x8000000000000000
    xor rax, r12
.pos_fl:
    mov [rdx], rcx
    mov qword [r8], 1
    pop r12
    pop rbx
    ret
.bad:
    mov qword [r8], 0
    xor eax, eax
    pop r12
    pop rbx
    ret
rt_json_parse_num_blob_end:

; Pure PIC blob: rt_json_match_lit_blob(rcx = cursor, rdx = lit_zstr) -> rax = new_cursor or 0
rt_json_match_lit_blob:
.lp:
    mov r8b, [rdx]
    test r8b, r8b
    jz .ok
    cmp byte [rcx], r8b
    jne .no
    inc rcx
    inc rdx
    jmp .lp
.ok:
    mov rax, rcx
    ret
.no:
    xor eax, eax
    ret
rt_json_match_lit_blob_end:

; ----------------------------------------------------------------------------
; emit_json_runtime() : Emits full JSON parser, serializer & typed getters
; ----------------------------------------------------------------------------
emit_json_runtime:
    push rbx
    push r12
    push r13
    push r14
    push r15

    ; Emit JSON literal strings lazily only when json.* is used
    lea rsi, [rt_s_json_true]
    call rdata_add_zstr
    mov [off_s_json_true], rax
    lea rsi, [rt_s_json_false]
    call rdata_add_zstr
    mov [off_s_json_false], rax
    lea rsi, [rt_s_json_null]
    call rdata_add_zstr
    mov [off_s_json_null], rax

    ; Emit local PIC helper blobs at known text offsets (behind an unconditional jump)
    call emit_jmp_placeholder
    push rax                    ; skip_blobs patch

    mov rax, [text_len]
    mov [json_off_skip_ws], eax
    lea rsi, [rt_json_skip_ws_blob]
    mov rcx, rt_json_skip_ws_blob_end - rt_json_skip_ws_blob
    call emit_bytes

    mov rax, [text_len]
    mov [json_off_parse_str], eax
    lea rsi, [rt_json_parse_str_blob]
    mov rcx, rt_json_parse_str_blob_end - rt_json_parse_str_blob
    call emit_bytes

    mov rax, [text_len]
    mov [json_off_parse_num], eax
    lea rsi, [rt_json_parse_num_blob]
    mov rcx, rt_json_parse_num_blob_end - rt_json_parse_num_blob
    call emit_bytes

    mov rax, [text_len]
    mov [json_off_match_lit], eax
    lea rsi, [rt_json_match_lit_blob]
    mov rcx, rt_json_match_lit_blob_end - rt_json_match_lit_blob
    call emit_bytes

    pop rcx
    call patch_rel32_here

    ; ========================================================================
    ; 133. RT_JSON_SB_APPEND(rcx = sb* [buf,len,cap], rdx = src, r8 = slen)
    ; ========================================================================
    mov rcx, RT_JSON_SB_APPEND
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8]  = sb
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-16] = src
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; [rbp-24] = slen
    mov cl, REG_RAX
    mov dl, REG_R8
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_LE
    call emit_jcc_placeholder
    mov r12, rax                ; -> done

    ; needed = sb.len + slen + 1 -> [rbp-32]
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x08408B48         ; mov rax, [rax+8] (len)
    call emit_d
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC801              ; add rax, rcx
    call emit_w
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF              ; inc rax
    call emit_w
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; needed

    ; Compare needed <= sb.cap?
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x10498B48         ; mov rcx, [rcx+16] (cap)
    call emit_d
    call emit_cmp_rcx_rax       ; cmp cap, needed
    mov cl, CC_GE
    call emit_jcc_placeholder
    mov r13, rax                ; -> no_grow

    ; Grow loop: new_cap = max(cap * 2, needed)
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x10408B48
    call emit_d
    mov r14, [text_len]
    mov al, 0x48
    call emit_b
    mov ax, 0xE0D1              ; shl rax, 1
    call emit_w
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp       ; needed
    call emit_cmp_rcx_rax       ; cmp needed, new_cap
    mov cl, CC_G
    call emit_jcc_placeholder
    push rax
    call emit_jmp_placeholder
    mov r15, rax
    pop rcx
    call patch_rel32_here
    mov rcx, r14
    call emit_jmp_to
    mov rcx, r15
    call patch_rel32_here
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-40] = new_cap
    ; HeapAlloc(G_HEAP, 8, new_cap)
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
    call emit_mov_rbp_reg       ; new_buf
    ; Copy old bytes
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x108B              ; mov rdx, [rax] (old buf)
    call emit_w
    mov eax, 0x08408B4C         ; mov r8, [rax+8] (len)
    call emit_d
    mov rcx, RT_MEM_COPY
    call emit_call_rt
    ; Free old buf
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x088B              ; mov rcx, [rax]
    call emit_w
    mov rcx, RT_STR_FREE
    call emit_call_rt
    ; Update sb.buf = new_buf, sb.cap = new_cap
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x0889              ; mov [rax], rcx
    call emit_w
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov eax, 0x10488948         ; mov [rax+16], rcx
    call emit_d

    ; no_grow: copy src into sb.buf + sb.len, update sb.len, write NUL
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x088B              ; rcx = sb.buf
    call emit_w
    mov eax, 0x08508B48         ; rdx = sb.len
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xD101              ; add rcx, rdx
    call emit_w
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp       ; src
    mov cl, REG_R8
    mov edx, 24
    call emit_mov_reg_rbp       ; slen
    mov rcx, RT_MEM_COPY
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x08488B48         ; rcx = sb.len
    call emit_d
    mov cl, REG_RDX
    mov edx, 24
    call emit_mov_reg_rbp       ; slen
    mov al, 0x48
    call emit_b
    mov ax, 0xD101              ; rcx += slen
    call emit_w
    mov eax, 0x08488948         ; sb.len = rcx
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0x108B              ; rdx = sb.buf
    call emit_w
    mov eax, 0x000A04C6         ; mov byte [rdx + rcx], 0 (C6 04 0A 00)
    call emit_d

    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 134. RT_JSON_SB_ESC(rcx = sb*, rdx = utf8_zstr) -> appends `"escaped"`
    ; ========================================================================
    mov rcx, RT_JSON_SB_ESC
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; sb
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; cur

    ; Append opening '"'
    mov ecx, 24
    mov edx, '"'
    call emit_mov_rbp_d_imm
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 24
    call emit_lea_rbp
    mov cl, REG_R8
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, RT_JSON_SB_APPEND
    call emit_call_rt

    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax                ; -> close_quote

    mov r13, [text_len]         ; esc_lp
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x0F
    call emit_b
    mov ax, 0x00B6              ; movzx eax, byte [rax]
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r14, rax                ; -> close_quote
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; ch

    ; Helper macro for 2-byte escape emission
    macro emit_esc_case ch_val, esc_ch {
        mov cl, REG_RAX
        mov edx, 24
        call emit_mov_reg_rbp
        mov al, 0x3D
        call emit_b
        mov eax, ch_val
        call emit_d
        mov cl, CC_NE
        call emit_jcc_placeholder
        push rax
        mov ecx, 28
        mov edx, ('\' or (esc_ch shl 8))
        call emit_mov_rbp_d_imm
        mov cl, REG_RCX
        mov edx, 8
        call emit_mov_reg_rbp
        mov cl, REG_RDX
        mov edx, 28
        call emit_lea_rbp
        mov cl, REG_R8
        mov rdx, 2
        call emit_mov_reg_imm64
        mov rcx, RT_JSON_SB_APPEND
        call emit_call_rt
        call emit_jmp_placeholder
        pop rcx
        push rax
        call patch_rel32_here
    }
    emit_esc_case '"', '"'
    emit_esc_case '\', '\'
    emit_esc_case 10,  'n'
    emit_esc_case 13,  'r'
    emit_esc_case 9,   't'
    emit_esc_case 8,   'b'
    emit_esc_case 12,  'f'

    ; Default: append 1 raw byte at [rbp-24]
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 24
    call emit_lea_rbp
    mov cl, REG_R8
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, RT_JSON_SB_APPEND
    call emit_call_rt

    ; Patch all 7 escape jumps here -> next_ch
    rept 7 {
        pop rcx
        call patch_rel32_here
    }
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r13
    call emit_jmp_to

    ; close_quote:
    mov rcx, r12
    call patch_rel32_here
    mov rcx, r14
    call patch_rel32_here
    mov ecx, 24
    mov edx, '"'
    call emit_mov_rbp_d_imm
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 24
    call emit_lea_rbp
    mov cl, REG_R8
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, RT_JSON_SB_APPEND
    call emit_call_rt
    call emit_epilogue

    ; ========================================================================
    ; 132. RT_JSON_STR_VAL(rcx = sb*, rdx = val, r8 = tag)
    ; ========================================================================
    mov rcx, RT_JSON_STR_VAL
    call set_rt_entry
    mov ecx, 0x70
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; sb
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; val
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; tag

    ; Depth guard: if G_JSON_DEPTH > 64 -> emit "null"
    mov cl, REG_RAX
    mov rdx, G_JSON_DEPTH
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 64
    call emit_b
    mov cl, CC_LE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, [off_s_json_null]
    call emit_lea_rdata
    mov cl, REG_R8
    mov rdx, 4
    call emit_mov_reg_imm64
    mov rcx, RT_JSON_SB_APPEND
    call emit_call_rt
    call emit_epilogue
    pop rcx
    call patch_rel32_here
    ; G_JSON_DEPTH++
    mov cl, REG_RAX
    mov rdx, G_JSON_DEPTH
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov rcx, G_JSON_DEPTH
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; tag == 2 (string)
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 2
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_JSON_SB_ESC
    call emit_call_rt
    call emit_jmp_placeholder
    push rax                    ; -> sv_done
    mov rcx, r12
    call patch_rel32_here

    ; tag == 4 (bool)
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 4
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RDX
    mov rdx, [off_s_json_true]
    call emit_lea_rdata
    mov cl, REG_R8
    mov rdx, 4
    call emit_mov_reg_imm64
    call emit_jmp_placeholder
    mov r14, rax
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RDX
    mov rdx, [off_s_json_false]
    call emit_lea_rdata
    mov cl, REG_R8
    mov rdx, 5
    call emit_mov_reg_imm64
    mov rcx, r14
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_JSON_SB_APPEND
    call emit_call_rt
    call emit_jmp_placeholder
    push rax                    ; -> sv_done
    mov rcx, r12
    call patch_rel32_here

    ; tag == 7 (null)
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 7
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, [off_s_json_null]
    call emit_lea_rdata
    mov cl, REG_R8
    mov rdx, 4
    call emit_mov_reg_imm64
    mov rcx, RT_JSON_SB_APPEND
    call emit_call_rt
    call emit_jmp_placeholder
    push rax                    ; -> sv_done
    mov rcx, r12
    call patch_rel32_here

    ; tag == 5 (array)
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 5
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    ; Append '['
    mov ecx, 48
    mov edx, '['
    call emit_mov_rbp_d_imm
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_lea_rbp
    mov cl, REG_R8
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, RT_JSON_SB_APPEND
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax                ; -> arr_close
    mov ecx, 32
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-32] = i = 0
    mov r14, [text_len]         ; arr_lp
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x008B              ; count = [arr]
    call emit_w
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp       ; i
    call emit_cmp_rcx_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    mov r15, rax                ; -> arr_close2
    ; If i > 0 append ','
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov ecx, 48
    mov edx, ','
    call emit_mov_rbp_d_imm
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_lea_rbp
    mov cl, REG_R8
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, RT_JSON_SB_APPEND
    call emit_call_rt
    pop rcx
    call patch_rel32_here
    ; Load elem = arr.data[i], etag = arr.tags[i] (default 1 if 0)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov eax, 0x10508B48         ; rdx = arr.data
    call emit_d
    mov eax, 0xCA148B48         ; rdx = [rdx + rcx*8] (48 8B 14 CA)
    call emit_d
    mov eax, 0x18408B4C         ; r8 = arr.tags
    call emit_d
    ; movzx r8d, byte [r8 + rcx] (45 0F B6 04 08 -> wait: r8 is REX.B+REX.R=0x45, SIB base=r8(0), idx=rcx(1) -> 0x08!)
    mov al, 0x45
    call emit_b
    mov al, 0x0F
    call emit_b
    mov al, 0xB6
    call emit_b
    mov ax, 0x0804
    call emit_w
    ; If r8 == 0 -> r8 = 1
    mov al, 0x4D
    call emit_b
    mov ax, 0xC085              ; test r8, r8
    call emit_w
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_R8
    mov rdx, 1
    call emit_mov_reg_imm64
    pop rcx
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp       ; sb
    mov rcx, RT_JSON_STR_VAL
    call emit_call_rt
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
    mov rcx, r13
    call patch_rel32_here
    mov rcx, r15
    call patch_rel32_here
    mov ecx, 48
    mov edx, ']'
    call emit_mov_rbp_d_imm
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_lea_rbp
    mov cl, REG_R8
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, RT_JSON_SB_APPEND
    call emit_call_rt
    call emit_jmp_placeholder
    push rax                    ; -> sv_done
    mov rcx, r12
    call patch_rel32_here

    ; tag == 6 (map / object)
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 6
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, 48
    mov edx, '{'
    call emit_mov_rbp_d_imm
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_lea_rbp
    mov cl, REG_R8
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, RT_JSON_SB_APPEND
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax                ; -> map_close
    mov ecx, 32
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-32] = slot = 0
    mov ecx, 40
    mov edx, 1
    call emit_mov_rbp_q_imm     ; [rbp-40] = first = 1
    mov r14, [text_len]         ; map_lp
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov eax, 0x08408B48         ; cap = [map+8]
    call emit_d
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp       ; slot
    call emit_cmp_rcx_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    mov r15, rax                ; -> map_close2
    ; entry = entries + slot * 24 -> [rbp-56]
    mov eax, 0x18C96B48
    call emit_d
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov eax, 0x10508B48         ; entries
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xCA01              ; rdx = entry
    call emit_w
    mov ecx, 56
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    mov eax, 0x10428B48         ; tag = [entry+16]
    call emit_d
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> map_next_1
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 3
    call emit_b
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> map_next_2
    ; If first == 0 append ',' else first = 0
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov ecx, 48
    mov edx, ','
    call emit_mov_rbp_d_imm
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_lea_rbp
    mov cl, REG_R8
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, RT_JSON_SB_APPEND
    call emit_call_rt
    pop rcx
    call patch_rel32_here
    mov ecx, 40
    xor edx, edx
    call emit_mov_rbp_q_imm
    ; Append escaped key
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x108B              ; rdx = [entry+0] (key)
    call emit_w
    mov rcx, RT_JSON_SB_ESC
    call emit_call_rt
    ; Append ':'
    mov ecx, 48
    mov edx, ':'
    call emit_mov_rbp_d_imm
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_lea_rbp
    mov cl, REG_R8
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, RT_JSON_SB_APPEND
    call emit_call_rt
    ; Recurse: RT_JSON_STR_VAL(sb, entry.val, entry.tag)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov eax, 0x08508B48         ; rdx = [entry+8]
    call emit_d
    mov eax, 0x10408B4C         ; r8  = [entry+16]
    call emit_d
    mov rcx, RT_JSON_STR_VAL
    call emit_call_rt
    pop rcx                     ; map_next_2
    call patch_rel32_here
    pop rcx                     ; map_next_1
    call patch_rel32_here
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
    mov rcx, r13
    call patch_rel32_here
    mov rcx, r15
    call patch_rel32_here
    mov ecx, 48
    mov edx, '}'
    call emit_mov_rbp_d_imm
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_lea_rbp
    mov cl, REG_R8
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, RT_JSON_SB_APPEND
    call emit_call_rt
    call emit_jmp_placeholder
    push rax                    ; -> sv_done
    mov rcx, r12
    call patch_rel32_here

    ; Default (tag == 8 float -> RT_FTOA, else tag == 1 int -> RT_ITOA)
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 8
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_FTOA
    call emit_call_rt
    call emit_jmp_placeholder
    mov r13, rax
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_ITOA
    call emit_call_rt
    mov rcx, r13
    call patch_rel32_here
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_lstrlenA
    call emit_call_iat
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, RT_JSON_SB_APPEND
    call emit_call_rt

    ; sv_done: patch 5 branch exits, decrement G_JSON_DEPTH
    rept 5 {
        pop rcx
        call patch_rel32_here
    }
    mov cl, REG_RAX
    mov rdx, G_JSON_DEPTH
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xC8FF
    call emit_w
    mov rcx, G_JSON_DEPTH
    mov dl, REG_RAX
    call emit_mov_data_reg
    call emit_epilogue

    ; ========================================================================
    ; 131. RT_JSON_STRINGIFY(rcx = val, rdx = tag) -> rax = heap JSON string
    ; ========================================================================
    mov rcx, RT_JSON_STRINGIFY
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; val
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; tag
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_JSON_DEPTH
    mov dl, REG_RAX
    call emit_mov_data_reg
    ; Init SB at [rbp-48] (buf=[rbp-48], len=[rbp-40], cap=[rbp-32])
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 256
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; buf
    mov ecx, 40
    xor edx, edx
    call emit_mov_rbp_q_imm     ; len = 0
    mov ecx, 32
    mov edx, 256
    call emit_mov_rbp_q_imm     ; cap = 256
    mov cl, REG_RCX
    mov edx, 48
    call emit_lea_rbp           ; &sb
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp       ; val
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp       ; tag
    mov rcx, RT_JSON_STR_VAL
    call emit_call_rt
    ; Move final JSON string into Hanson arena and free temporary growable SB buffer!
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp       ; sb.len
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF              ; len + 1
    call emit_w
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_ARENA_ALLOC
    call emit_call_rt
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; arena_copy
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp       ; sb.buf
    mov cl, REG_R8
    mov edx, 40
    call emit_mov_reg_rbp       ; sb.len
    mov rcx, RT_MEM_COPY
    call emit_call_rt
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp       ; return arena_copy
    call emit_epilogue

    ; ========================================================================
    ; 130. RT_JSON_PARSE_VAL(rcx = &out_tag) -> rax = parsed value
    ; ========================================================================
    mov rcx, RT_JSON_PARSE_VAL
    call set_rt_entry
    mov ecx, 0x80
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = &out_tag
    ; Default *out_tag = 7 (null)
    mov cl, REG_RAX
    mov rdx, 7
    call emit_mov_reg_imm64
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x0189              ; mov [rcx], rax
    call emit_w

    ; Depth guard <= 64
    mov cl, REG_RAX
    mov rdx, G_JSON_DEPTH
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 64
    call emit_b
    mov cl, CC_L
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_JSON_OK
    mov dl, REG_RAX
    call emit_mov_data_reg
    call emit_epilogue
    pop rcx
    call patch_rel32_here
    ; G_JSON_DEPTH++
    mov cl, REG_RAX
    mov rdx, G_JSON_DEPTH
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov rcx, G_JSON_DEPTH
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; Skip whitespace on G_JSON_CUR
    mov cl, REG_RCX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov ecx, [json_off_skip_ws]
    call emit_call_text_off
    mov rcx, G_JSON_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg
    ; Peek byte [rax] -> [rbp-16]
    mov al, 0x0F
    call emit_b
    mov ax, 0x00B6
    call emit_w
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; --- Case 1: '"' (string) ---
    mov al, 0x3D
    call emit_b
    mov eax, '"'
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    ; Dry-run parse_str_blob(G_JSON_CUR + 1, 0, 0) -> len
    mov cl, REG_RCX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xC1FF
    call emit_w
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov ecx, [json_off_parse_str]
    call emit_call_text_off
    call emit_test_rax_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    push rax
    ; Invalid string -> G_JSON_OK = 0
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_JSON_OK
    mov dl, REG_RAX
    call emit_mov_data_reg
    call emit_jmp_placeholder
    pop rcx
    push rax                    ; -> pv_err_str
    call patch_rel32_here
    ; HeapAlloc(len + 1)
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
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; dst
    mov cl, REG_RCX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xC1FF
    call emit_w
    mov cl, REG_RDX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov rdx, G_JSON_CUR
    call emit_lea_data
    mov ecx, [json_off_parse_str]
    call emit_call_text_off
    mov cl, REG_RAX
    mov rdx, 2                  ; tag = 2 (string)
    call emit_mov_reg_imm64
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x0189
    call emit_w
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    pop rcx                     ; pv_err_str
    call patch_rel32_here
    call emit_jmp_placeholder
    push rax                    ; -> pv_exit [1]
    mov rcx, r12
    call patch_rel32_here

    ; --- Case 2: '{' (object -> Waml map) ---
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, '{'
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    ; Advance past '{'
    mov cl, REG_RAX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov rcx, G_JSON_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, RT_MAP_NEW
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-24] = map
    ; *out_tag = 6 (map)
    mov cl, REG_RAX
    mov rdx, 6
    call emit_mov_reg_imm64
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x0189
    call emit_w
    ; Skip ws; if '}' advance & done!
    mov cl, REG_RCX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov ecx, [json_off_skip_ws]
    call emit_call_text_off
    mov rcx, G_JSON_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov al, 0x0F
    call emit_b
    mov ax, 0x00B6
    call emit_w
    mov al, 0x3D
    call emit_b
    mov eax, '}'
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax                ; -> obj_pair_lp
    mov cl, REG_RAX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov rcx, G_JSON_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg
    call emit_jmp_placeholder
    push rax                    ; -> obj_done_empty

    mov rcx, r13
    call patch_rel32_here
    mov r14, [text_len]         ; obj_pair_lp
    mov cl, REG_RCX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov ecx, [json_off_skip_ws]
    call emit_call_text_off
    mov rcx, G_JSON_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg
    ; Must start with '"'
    mov al, 0x0F
    call emit_b
    mov ax, 0x00B6
    call emit_w
    mov al, 0x3D
    call emit_b
    mov eax, '"'
    call emit_d
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_JSON_OK
    mov dl, REG_RAX
    call emit_mov_data_reg
    call emit_jmp_placeholder
    pop rcx
    push rax                    ; -> obj_err_1
    call patch_rel32_here
    ; Parse key via recursive RT_JSON_PARSE_VAL(&ktag)
    mov cl, REG_RCX
    mov edx, 32
    call emit_lea_rbp           ; [rbp-32] = ktag
    mov rcx, RT_JSON_PARSE_VAL
    call emit_call_rt
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-40] = key
    mov cl, REG_RAX
    mov rdx, G_JSON_OK
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> obj_err_2
    ; Skip ws & expect ':'
    mov cl, REG_RCX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov ecx, [json_off_skip_ws]
    call emit_call_text_off
    mov rcx, G_JSON_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov al, 0x0F
    call emit_b
    mov ax, 0x00B6
    call emit_w
    mov al, 0x3D
    call emit_b
    mov eax, ':'
    call emit_d
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_JSON_OK
    mov dl, REG_RAX
    call emit_mov_data_reg
    call emit_jmp_placeholder
    pop rcx
    push rax                    ; -> obj_err_3
    call patch_rel32_here
    ; Advance past ':'
    mov cl, REG_RAX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov rcx, G_JSON_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg
    ; Parse value: RT_JSON_PARSE_VAL(&vtag)
    mov cl, REG_RCX
    mov edx, 48
    call emit_lea_rbp           ; [rbp-48] = vtag
    mov rcx, RT_JSON_PARSE_VAL
    call emit_call_rt
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-56] = val
    ; RT_MAP_SET(map, key, val, vtag)
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, RT_MAP_SET
    call emit_call_rt
    ; Free temporary key (RT_MAP_SET duped it) and temporary string val if vtag == 2
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 48
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 2
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    pop rcx
    call patch_rel32_here
    ; Check G_JSON_OK
    mov cl, REG_RAX
    mov rdx, G_JSON_OK
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> obj_err_4
    ; Skip ws: ',' -> next pair; '}' -> done; else error!
    mov cl, REG_RCX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov ecx, [json_off_skip_ws]
    call emit_call_text_off
    mov rcx, G_JSON_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov al, 0x0F
    call emit_b
    mov ax, 0x00B6
    call emit_w
    mov al, 0x3D
    call emit_b
    mov eax, ','
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov rcx, G_JSON_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, r14
    call emit_jmp_to
    pop rcx
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov al, 0x0F
    call emit_b
    mov ax, 0x00B6
    call emit_w
    mov al, 0x3D
    call emit_b
    mov eax, '}'
    call emit_d
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_JSON_OK
    mov dl, REG_RAX
    call emit_mov_data_reg
    call emit_jmp_placeholder
    pop rcx
    push rax                    ; -> obj_err_5
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov rcx, G_JSON_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg
    ; Patch obj_err_5..obj_err_1 & obj_done_empty
    rept 6 {
        pop rcx
        call patch_rel32_here
    }
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp       ; return map
    call emit_jmp_placeholder
    push rax                    ; -> pv_exit [2]
    mov rcx, r12
    call patch_rel32_here

    ; --- Case 3: '[' (array -> Waml array) ---
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, '['
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov rcx, G_JSON_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, RT_ARR_NEW
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; arr
    mov cl, REG_RAX
    mov rdx, 5                  ; tag = 5 (array)
    call emit_mov_reg_imm64
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x0189
    call emit_w
    mov cl, REG_RCX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov ecx, [json_off_skip_ws]
    call emit_call_text_off
    mov rcx, G_JSON_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov al, 0x0F
    call emit_b
    mov ax, 0x00B6
    call emit_w
    mov al, 0x3D
    call emit_b
    mov eax, ']'
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RAX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov rcx, G_JSON_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg
    call emit_jmp_placeholder
    push rax                    ; -> arr_done_empty

    mov rcx, r13
    call patch_rel32_here
    mov r14, [text_len]         ; arr_elem_lp
    mov cl, REG_RCX
    mov edx, 48
    call emit_lea_rbp           ; &vtag
    mov rcx, RT_JSON_PARSE_VAL
    call emit_call_rt
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp       ; arr
    mov cl, REG_RDX
    mov edx, 56
    call emit_mov_reg_rbp       ; val
    mov cl, REG_R8
    mov edx, 48
    call emit_mov_reg_rbp       ; vtag
    mov rcx, RT_ARR_PUSH
    call emit_call_rt
    mov cl, REG_RAX
    mov rdx, G_JSON_OK
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> arr_err_1
    mov cl, REG_RCX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov ecx, [json_off_skip_ws]
    call emit_call_text_off
    mov rcx, G_JSON_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov al, 0x0F
    call emit_b
    mov ax, 0x00B6
    call emit_w
    mov al, 0x3D
    call emit_b
    mov eax, ','
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov rcx, G_JSON_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, r14
    call emit_jmp_to
    pop rcx
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov al, 0x0F
    call emit_b
    mov ax, 0x00B6
    call emit_w
    mov al, 0x3D
    call emit_b
    mov eax, ']'
    call emit_d
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_JSON_OK
    mov dl, REG_RAX
    call emit_mov_data_reg
    call emit_jmp_placeholder
    pop rcx
    push rax                    ; -> arr_err_2
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov rcx, G_JSON_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg
    rept 3 {
        pop rcx
        call patch_rel32_here
    }
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    call emit_jmp_placeholder
    push rax                    ; -> pv_exit [3]
    mov rcx, r12
    call patch_rel32_here

    ; --- Case 4: 't' (true) ---
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 't'
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, [off_s_json_true]
    call emit_lea_rdata
    mov ecx, [json_off_match_lit]
    call emit_call_text_off
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_JSON_OK
    mov dl, REG_RAX
    call emit_mov_data_reg
    call emit_jmp_placeholder
    pop rcx
    push rax
    call patch_rel32_here
    mov rcx, G_JSON_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov cl, REG_RAX
    mov rdx, 4                  ; tag = 4 (bool)
    call emit_mov_reg_imm64
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x0189
    call emit_w
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    pop rcx
    call patch_rel32_here
    call emit_jmp_placeholder
    push rax                    ; -> pv_exit [4]
    mov rcx, r12
    call patch_rel32_here

    ; --- Case 5: 'f' (false) ---
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 'f'
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, [off_s_json_false]
    call emit_lea_rdata
    mov ecx, [json_off_match_lit]
    call emit_call_text_off
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_JSON_OK
    mov dl, REG_RAX
    call emit_mov_data_reg
    call emit_jmp_placeholder
    pop rcx
    push rax
    call patch_rel32_here
    mov rcx, G_JSON_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov cl, REG_RAX
    mov rdx, 4
    call emit_mov_reg_imm64
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x0189
    call emit_w
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    pop rcx
    call patch_rel32_here
    call emit_jmp_placeholder
    push rax                    ; -> pv_exit [5]
    mov rcx, r12
    call patch_rel32_here

    ; --- Case 6: 'n' (null) ---
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 'n'
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, [off_s_json_null]
    call emit_lea_rdata
    mov ecx, [json_off_match_lit]
    call emit_call_text_off
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_JSON_OK
    mov dl, REG_RAX
    call emit_mov_data_reg
    call emit_jmp_placeholder
    pop rcx
    push rax
    call patch_rel32_here
    mov rcx, G_JSON_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    pop rcx
    call patch_rel32_here
    call emit_jmp_placeholder
    push rax                    ; -> pv_exit [6]
    mov rcx, r12
    call patch_rel32_here

    ; --- Case 7: number (int tag=1 or float tag=8, or syntax error!) ---
    mov cl, REG_RCX
    mov rdx, G_JSON_CUR
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, G_JSON_CUR
    call emit_lea_data
    mov cl, REG_R8
    mov edx, 32
    call emit_lea_rbp           ; [rbp-32] = ok
    mov cl, REG_R9
    mov edx, 40
    call emit_lea_rbp           ; [rbp-40] = is_float
    mov ecx, [json_off_parse_num]
    call emit_call_text_off
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; num
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_JSON_OK
    mov dl, REG_RAX
    call emit_mov_data_reg
    call emit_jmp_placeholder
    pop rcx
    push rax
    call patch_rel32_here
    ; tag = is_float ? 8 : 1
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    call emit_test_reg_reg
    mov ax, 0x0574              ; jz +5
    call emit_w
    mov al, 0xB8                ; mov eax, 8
    call emit_b
    mov eax, 8
    call emit_d
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x0189
    call emit_w
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    pop rcx
    call patch_rel32_here

    ; pv_exit: patch 6 jumps, decrement G_JSON_DEPTH, return rax
    rept 6 {
        pop rcx
        call patch_rel32_here
    }
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov rdx, G_JSON_DEPTH
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xC8FF
    call emit_w
    mov rcx, G_JSON_DEPTH
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    call emit_epilogue

    ; ========================================================================
    ; 128. RT_JSON_PARSE_OBJ(rcx = str) -> rax = map (always non-null; G_JSON_OK=0 on error)
    ; 129. RT_JSON_PARSE_ARR(rcx = str) -> rax = arr (always non-null; G_JSON_OK=0 on error)
    ; ========================================================================
    macro emit_json_parse_root rt_id, expect_tag, fallback_rt {
        mov rcx, rt_id
        call set_rt_entry
        mov ecx, 0x50
        call emit_prologue
        mov ecx, 8
        mov dl, REG_RCX
        call emit_mov_rbp_reg
        mov cl, REG_RAX
        xor rdx, rdx
        call emit_mov_reg_imm64
        mov rcx, G_JSON_OK
        mov dl, REG_RAX
        call emit_mov_data_reg
        mov rcx, G_JSON_DEPTH
        mov dl, REG_RAX
        call emit_mov_data_reg
        mov cl, REG_RAX
        mov edx, 8
        call emit_mov_reg_rbp
        call emit_test_rax_rax
        mov cl, CC_E
        call emit_jcc_placeholder
        mov r12, rax
        mov rcx, G_JSON_CUR
        mov dl, REG_RAX
        call emit_mov_data_reg
        mov cl, REG_RAX
        mov rdx, 1
        call emit_mov_reg_imm64
        mov rcx, G_JSON_OK
        mov dl, REG_RAX
        call emit_mov_data_reg
        mov cl, REG_RCX
        mov edx, 16
        call emit_lea_rbp       ; [rbp-16] = root_tag
        mov rcx, RT_JSON_PARSE_VAL
        call emit_call_rt
        mov ecx, 24
        mov dl, REG_RAX
        call emit_mov_rbp_reg   ; root_val
        ; Check trailing garbage!
        mov cl, REG_RCX
        mov rdx, G_JSON_CUR
        call emit_mov_reg_data
        mov ecx, [json_off_skip_ws]
        call emit_call_text_off
        mov al, 0x0F
        call emit_b
        mov ax, 0x00B6
        call emit_w
        call emit_test_rax_rax
        mov cl, CC_E
        call emit_jcc_placeholder
        push rax
        mov cl, REG_RAX
        xor rdx, rdx
        call emit_mov_reg_imm64
        mov rcx, G_JSON_OK
        mov dl, REG_RAX
        call emit_mov_data_reg
        pop rcx
        call patch_rel32_here
        ; Verify root_tag == expect_tag && G_JSON_OK != 0
        mov cl, REG_RAX
        mov edx, 16
        call emit_mov_reg_rbp
        mov al, 0x48
        call emit_b
        mov ax, 0xF883
        call emit_w
        mov al, expect_tag
        call emit_b
        mov cl, CC_NE
        call emit_jcc_placeholder
        mov r13, rax
        mov cl, REG_RAX
        mov rdx, G_JSON_OK
        call emit_mov_reg_data
        call emit_test_rax_rax
        mov cl, CC_E
        call emit_jcc_placeholder
        mov r14, rax
        mov cl, REG_RAX
        mov edx, 24
        call emit_mov_reg_rbp
        call emit_epilogue
        ; Error fallback: G_JSON_OK = 0, return empty map/array
        mov rcx, r12
        call patch_rel32_here
        mov rcx, r13
        call patch_rel32_here
        mov rcx, r14
        call patch_rel32_here
        mov cl, REG_RAX
        xor rdx, rdx
        call emit_mov_reg_imm64
        mov rcx, G_JSON_OK
        mov dl, REG_RAX
        call emit_mov_data_reg
        mov rcx, fallback_rt
        call emit_call_rt
        call emit_epilogue
    }
    emit_json_parse_root RT_JSON_PARSE_OBJ, 6, RT_MAP_NEW
    emit_json_parse_root RT_JSON_PARSE_ARR, 5, RT_ARR_NEW

    ; ========================================================================
    ; 135..139. Typed JSON Map Getters (safe defaults on missing keys)
    ; ========================================================================
    ; 135. RT_JSON_GET_STR(rcx=map, rdx=key) -> rax (zstr or "")
    mov rcx, RT_JSON_GET_STR
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov rcx, RT_MAP_GET
    call emit_call_rt
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; 136. RT_JSON_GET_INT(rcx=map, rdx=key) -> rax (int64; truncates float tag 8)
    mov rcx, RT_JSON_GET_INT
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov rcx, RT_MAP_GET
    call emit_call_rt
    ; If tag (rdx) == 8 (float) -> cvttsd2si rax, xmm0
    mov eax, 0x08FA8348         ; cmp rdx, 8
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov eax, 0x6E0F4866         ; movq xmm0, rax
    call emit_d
    mov al, 0xC0
    call emit_b
    mov eax, 0x2C0F48F2         ; cvttsd2si rax, xmm0
    call emit_d
    mov al, 0xC0
    call emit_b
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; 190. RT_JSON_GET_FLOAT(rcx=map, rdx=key) -> rax (double bits; promotes int tag 1)
    mov rcx, RT_JSON_GET_FLOAT
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov rcx, RT_MAP_GET
    call emit_call_rt
    ; If tag (rdx) == 8 -> already float; else cvtsi2sd xmm0, rax; movq rax, xmm0
    mov eax, 0x08FA8348         ; cmp rdx, 8
    call emit_d
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov eax, 0x2A0F48F2         ; cvtsi2sd xmm0, rax
    call emit_d
    mov al, 0xC0
    call emit_b
    mov eax, 0x7E0F4866         ; movq rax, xmm0
    call emit_d
    mov al, 0xC0
    call emit_b
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; 137. RT_JSON_GET_BOOL(rcx=map, rdx=key) -> rax (0 or 1)
    mov rcx, RT_JSON_GET_BOOL
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov rcx, RT_MAP_GET
    call emit_call_rt
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_setcc_rax
    call emit_epilogue

    ; 138. RT_JSON_GET_OBJ(rcx=map, rdx=key) -> rax (map, empty map if missing)
    mov rcx, RT_JSON_GET_OBJ
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov rcx, RT_MAP_GET
    call emit_call_rt
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov rcx, RT_MAP_NEW
    call emit_call_rt
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; 139. RT_JSON_GET_ARR(rcx=map, rdx=key) -> rax (array, empty array if missing)
    mov rcx, RT_JSON_GET_ARR
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov rcx, RT_MAP_GET
    call emit_call_rt
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov rcx, RT_ARR_NEW
    call emit_call_rt
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

rt_s_json_true      db 'true', 0
rt_s_json_false     db 'false', 0
rt_s_json_null      db 'null', 0
