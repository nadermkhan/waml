; ============================================================================
; waml Compiler - wascript Lexer
; Tokenizes any JS slice (rsi=ptr, rcx=len) into tok_buf[0..tok_count]
; Supports // and /* */ comments, "..." and '...' strings, ===/!==, ++/--, +=/-=/*=
; ============================================================================

macro kw_entry str, id {
    local s_start, s_end
    db s_end - s_start
s_start:
    db str
s_end:
    db id
}

kw_table:
    kw_entry 'let',      KW_LET
    kw_entry 'var',      KW_VAR
    kw_entry 'const',    KW_CONST
    kw_entry 'function', KW_FUNCTION
    kw_entry 'fn',       KW_FUNCTION
    kw_entry 'return',   KW_RETURN
    kw_entry 'ret',      KW_RETURN
    kw_entry 'if',       KW_IF
    kw_entry 'else',     KW_ELSE
    kw_entry 'while',    KW_WHILE
    kw_entry 'for',      KW_FOR
    kw_entry 'true',     KW_TRUE
    kw_entry 'false',    KW_FALSE
    kw_entry 'null',     KW_NULL
    kw_entry 'import',   KW_IMPORT
    kw_entry 'extern',   KW_EXTERN
    kw_entry 'as',       KW_AS
    kw_entry 'struct',   KW_STRUCT
    kw_entry 'new',      KW_NEW
    kw_entry 'break',    KW_BREAK
    kw_entry 'continue', KW_CONTINUE
    kw_entry 'of',       KW_OF
    kw_entry 'defer',    KW_DEFER
    kw_entry 'state',    KW_STATE
    db 0

; lookup_keyword(rsi = ptr, rcx = len) -> eax = KW_* or TOK_IDENT
lookup_keyword:
    push rbx
    push rdi
    push r8
    lea rbx, [kw_table]
.next_kw:
    movzx r8d, byte [rbx]
    test r8d, r8d
    jz .not_found
    cmp r8, rcx
    jne .skip_kw
    xor rdi, rdi
.cmp_loop:
    cmp rdi, rcx
    je .matched
    mov al, [rsi + rdi]
    cmp al, [rbx + 1 + rdi]
    jne .skip_kw
    inc rdi
    jmp .cmp_loop
.matched:
    movzx eax, byte [rbx + 1 + r8]
    jmp .done
.skip_kw:
    lea rbx, [rbx + r8 + 2]
    jmp .next_kw
.not_found:
    mov eax, TOK_IDENT
.done:
    pop r8
    pop rdi
    pop rbx
    ret

; lex_push_tok(eax=type, edx=src_off, r8=ptr, r9=len, r10=ival, r11d=span_len)
lex_push_tok:
    push rbx
    push rax
    mov rbx, [tok_count]
    cmp rbx, TOK_CAP - 1
    jae .overflow
    imul rbx, rbx, TOK_SIZE
    add rbx, [tok_buf]
    pop rax
    mov [rbx + TOK.type], eax
    mov [rbx + TOK.src_off], edx
    mov [rbx + TOK.ptr], r8
    mov [rbx + TOK.len], r9
    mov [rbx + TOK.ival], r10
    mov eax, r11d
    test eax, eax
    jnz .sp_ok
    mov eax, r9d
    test eax, eax
    jnz .sp_ok
    mov eax, 1
.sp_ok:
    mov [rbx + TOK.span], eax
    inc qword [tok_count]
    pop rbx
    ret
.overflow:
    pop rax
    lea rcx, [err_too_many_toks]
    call fatal_error

is_ident_start:
    cmp al, '_'
    je .yes
    cmp al, '$'
    je .yes
    cmp al, 'a'
    jb .chk_upper
    cmp al, 'z'
    jbe .yes
.chk_upper:
    cmp al, 'A'
    jb .no
    cmp al, 'Z'
    jbe .yes
.no:
    xor eax, eax
    ret
.yes:
    mov eax, 1
    ret

is_ident_cont:
    cmp al, '0'
    jb is_ident_start
    cmp al, '9'
    jbe .yes
    jmp is_ident_start
.yes:
    mov eax, 1
    ret

; ----------------------------------------------------------------------------
; lex_js_range(rsi = ptr, rcx = len, edx = base_src_off)
; Tokenizes JS code into tok_buf with exact byte offsets into src_buf!
; ----------------------------------------------------------------------------
lex_js_range:
    push rbx
    push rbp
    push rsi
    push rdi
    push r12
    push r13
    push r14
    push r15

    mov qword [tok_count], 0
    mov qword [tok_cur], 0
    mov [lex_slice_base], rsi
    mov [lex_base_off], edx
    mov r12, rsi
    add r12, rcx                ; end ptr
    mov r13d, 1                 ; local line counter (not used for offset)

.loop:
    cmp rsi, r12
    jae .eof

    movzx eax, byte [rsi]

    ; Whitespace
    cmp al, ' '
    je .skip1
    cmp al, 9
    je .skip1
    cmp al, 13
    je .skip1
    cmp al, 10
    je .newline

    ; '//' or '/*' comments
    cmp al, '/'
    jne .not_comment
    lea rbx, [rsi + 1]
    cmp rbx, r12
    jae .not_comment
    cmp byte [rbx], '/'
    je .line_comment
    cmp byte [rbx], '*'
    je .block_comment
.not_comment:

    ; String literal ("..." or '...')
    cmp al, '"'
    je .lex_string
    cmp al, "'"
    je .lex_string

    ; Number (0..9)
    cmp al, '0'
    jb .not_num
    cmp al, '9'
    jbe .lex_number
.not_num:

    ; Identifier / Keyword
    push rax
    call is_ident_start
    test eax, eax
    pop rax
    jnz .lex_ident

    ; Three-character operators: ===, !==
    lea rbx, [rsi + 2]
    cmp rbx, r12
    jae .chk_2char
    cmp al, '='
    jne .chk_3ne
    cmp byte [rsi + 1], '='
    jne .chk_2char
    cmp byte [rsi + 2], '='
    jne .chk_2char
    mov eax, TOK_EQ
    mov rdx, rsi
    sub rdx, [lex_slice_base]
    add edx, [lex_base_off]
    mov r8, rsi
    mov r9, 3
    xor r10, r10
    mov r11d, 3
    call lex_push_tok
    add rsi, 3
    jmp .loop
.chk_3ne:
    cmp al, '!'
    jne .chk_2char
    cmp byte [rsi + 1], '='
    jne .chk_2char
    cmp byte [rsi + 2], '='
    jne .chk_2char
    mov eax, TOK_NE
    mov rdx, rsi
    sub rdx, [lex_slice_base]
    add edx, [lex_base_off]
    mov r8, rsi
    mov r9, 3
    xor r10, r10
    mov r11d, 3
    call lex_push_tok
    add rsi, 3
    jmp .loop

.chk_2char:
    lea rbx, [rsi + 1]
    cmp rbx, r12
    jae .single_char
    movzx ecx, byte [rbx]

    cmp al, '='
    jne .c2_ne
    cmp cl, '='
    jne .single_char
    mov eax, TOK_EQ
    jmp .emit_2char
.c2_ne:
    cmp al, '!'
    jne .c2_le
    cmp cl, '='
    jne .single_char
    mov eax, TOK_NE
    jmp .emit_2char
.c2_le:
    cmp al, '<'
    jne .c2_ge
    cmp cl, '='
    jne .single_char
    mov eax, TOK_LE
    jmp .emit_2char
.c2_ge:
    cmp al, '>'
    jne .c2_land
    cmp cl, '='
    jne .single_char
    mov eax, TOK_GE
    jmp .emit_2char
.c2_land:
    cmp al, '&'
    jne .c2_lor
    cmp cl, '&'
    jne .single_char
    mov eax, TOK_LAND
    jmp .emit_2char
.c2_lor:
    cmp al, '|'
    jne .c2_plus
    cmp cl, '|'
    jne .single_char
    mov eax, TOK_LOR
    jmp .emit_2char
.c2_plus:
    cmp al, '+'
    jne .c2_minus
    cmp cl, '+'
    je .c2_pp
    cmp cl, '='
    jne .single_char
    mov eax, TOK_PLUSEQ
    jmp .emit_2char
.c2_pp:
    mov eax, TOK_PLUSPLUS
    jmp .emit_2char
.c2_minus:
    cmp al, '-'
    jne .c2_star
    cmp cl, '-'
    je .c2_mm
    cmp cl, '='
    jne .single_char
    mov eax, TOK_MINUSEQ
    jmp .emit_2char
.c2_mm:
    mov eax, TOK_MINUSMINUS
    jmp .emit_2char
.c2_star:
    cmp al, '*'
    jne .c2_qq
    cmp cl, '='
    jne .single_char
    mov eax, TOK_STAREQ
    jmp .emit_2char
.c2_qq:
    cmp al, '?'
    jne .single_char
    cmp cl, '?'
    jne .single_char
    mov eax, TOK_QQ

.emit_2char:
    mov rdx, rsi
    sub rdx, [lex_slice_base]
    add edx, [lex_base_off]
    mov r8, rsi
    mov r9, 2
    xor r10, r10
    mov r11d, 2
    call lex_push_tok
    add rsi, 2
    jmp .loop

.single_char:
    movzx eax, byte [rsi]
    cmp al, ';'
    je .s_semi
    cmp al, '{'
    je .s_lbrace
    cmp al, '}'
    je .s_rbrace
    cmp al, '('
    je .s_lparen
    cmp al, ')'
    je .s_rparen
    cmp al, ','
    je .s_comma
    cmp al, '.'
    je .s_dot
    cmp al, ':'
    je .s_colon
    cmp al, '?'
    je .s_question
    cmp al, '['
    je .s_lbrack
    cmp al, ']'
    je .s_rbrack
    cmp al, '='
    je .s_assign
    cmp al, '+'
    je .s_plus
    cmp al, '-'
    je .s_minus
    cmp al, '*'
    je .s_star
    cmp al, '/'
    je .s_slash
    cmp al, '%'
    je .s_percent
    cmp al, '<'
    je .s_lt
    cmp al, '>'
    je .s_gt
    cmp al, '&'
    je .s_and
    cmp al, '|'
    je .s_or
    cmp al, '^'
    je .s_xor
    cmp al, '!'
    je .s_bang

    ; E0101: Unexpected character (emit vivid diagnostic & skip char to continue!)
    push rsi
    mov rdx, rsi
    sub rdx, [lex_slice_base]
    add edx, [lex_base_off]
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0101]
    mov [diag_req_code], rax
    lea rax, [em_lex_char]
    mov [diag_req_msg], rax
    mov [diag_req_off], edx
    mov dword [diag_req_span], 1
    lea rax, [el_lex_char]
    mov [diag_req_label], rax
    lea rax, [eh_lex_char]
    mov [diag_req_help], rax
    call diag_emit
    pop rsi
    inc rsi
    jmp .loop

.s_semi:    mov eax, TOK_SEMI
            jmp .emit_1char
.s_lbrace:  mov eax, TOK_LBRACE
            jmp .emit_1char
.s_rbrace:  mov eax, TOK_RBRACE
            jmp .emit_1char
.s_lparen:  mov eax, TOK_LPAREN
            jmp .emit_1char
.s_rparen:  mov eax, TOK_RPAREN
            jmp .emit_1char
.s_comma:   mov eax, TOK_COMMA
            jmp .emit_1char
.s_dot:     mov eax, TOK_DOT
            jmp .emit_1char
.s_colon:   mov eax, TOK_COLON
            jmp .emit_1char
.s_question: mov eax, TOK_QUESTION
            jmp .emit_1char
.s_lbrack:  mov eax, TOK_LBRACK
            jmp .emit_1char
.s_rbrack:  mov eax, TOK_RBRACK
            jmp .emit_1char
.s_assign:  mov eax, TOK_ASSIGN
            jmp .emit_1char
.s_plus:    mov eax, TOK_PLUS
            jmp .emit_1char
.s_minus:   mov eax, TOK_MINUS
            jmp .emit_1char
.s_star:    mov eax, TOK_STAR
            jmp .emit_1char
.s_slash:   mov eax, TOK_SLASH
            jmp .emit_1char
.s_percent: mov eax, TOK_PERCENT
            jmp .emit_1char
.s_lt:      mov eax, TOK_LT
            jmp .emit_1char
.s_gt:      mov eax, TOK_GT
            jmp .emit_1char
.s_and:     mov eax, TOK_AND
            jmp .emit_1char
.s_or:      mov eax, TOK_OR
            jmp .emit_1char
.s_xor:     mov eax, TOK_XOR
            jmp .emit_1char
.s_bang:    mov eax, TOK_BANG

.emit_1char:
    mov rdx, rsi
    sub rdx, [lex_slice_base]
    add edx, [lex_base_off]
    mov r8, rsi
    mov r9, 1
    xor r10, r10
    mov r11d, 1
    call lex_push_tok
    inc rsi
    jmp .loop

.skip1:
    inc rsi
    jmp .loop

.newline:
    inc r13d
    inc rsi
    jmp .loop

.line_comment:
    inc rsi
    cmp rsi, r12
    jae .eof
    cmp byte [rsi], 10
    jne .line_comment
    jmp .loop

.block_comment:
    mov r15, rsi                ; save comment start for E0103
    add rsi, 2
.bc_lp:
    lea rbx, [rsi + 1]
    cmp rbx, r12
    jae .unterm_cmt
    cmp byte [rsi], 10
    jne .bc_chk
    inc r13d
.bc_chk:
    cmp byte [rsi], '*'
    jne .bc_adv
    cmp byte [rsi + 1], '/'
    jne .bc_adv
    add rsi, 2
    jmp .loop
.bc_adv:
    inc rsi
    jmp .bc_lp
.unterm_cmt:
    mov rdx, r15
    sub rdx, [lex_slice_base]
    add edx, [lex_base_off]
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0103]
    mov [diag_req_code], rax
    lea rax, [em_lex_cmt]
    mov [diag_req_msg], rax
    mov [diag_req_off], edx
    mov dword [diag_req_span], 2
    lea rax, [el_lex_cmt]
    mov [diag_req_label], rax
    lea rax, [eh_lex_cmt]
    mov [diag_req_help], rax
    call diag_emit
    jmp .eof

; --- String literal ("..." or '...') ---
.lex_string:
    mov r15, rsi                ; save opening quote ptr
    mov bl, al                  ; quote char
    inc rsi
    mov r14, [str_pool_buf]
    add r14, [str_pool_len]
    mov rdi, r14
.str_loop:
    cmp rsi, r12
    jae .unterminated_str
    movzx eax, byte [rsi]
    cmp al, bl
    je .str_done
    cmp al, 10
    je .unterminated_str
    cmp al, '\'
    jne .str_store
    inc rsi
    cmp rsi, r12
    jae .unterminated_str
    movzx eax, byte [rsi]
    cmp al, 'n'
    je .esc_n
    cmp al, 'r'
    je .esc_r
    cmp al, 't'
    je .esc_t
    cmp al, '"'
    je .esc_q
    cmp al, "'"
    je .esc_sq
    cmp al, '\'
    je .esc_bs
    cmp al, '0'
    je .esc_0
    jmp .str_store
.esc_n:  mov al, 10
         jmp .str_store
.esc_r:  mov al, 13
         jmp .str_store
.esc_t:  mov al, 9
         jmp .str_store
.esc_q:  mov al, '"'
         jmp .str_store
.esc_sq: mov al, "'"
         jmp .str_store
.esc_bs: mov al, '\'
         jmp .str_store
.esc_0:  mov al, 0
.str_store:
    mov [rdi], al
    inc rdi
    inc rsi
    jmp .str_loop
.str_done:
    inc rsi
    mov byte [rdi], 0
    mov r9, rdi
    sub r9, r14
    lea rax, [r9 + 1]
    add [str_pool_len], rax
    mov rdx, r15
    sub rdx, [lex_slice_base]
    add edx, [lex_base_off]
    mov r11, rsi
    sub r11, r15                ; span = full quoted width
    mov eax, TOK_STR
    mov r8, r14
    xor r10, r10
    call lex_push_tok
    jmp .loop

.unterminated_str:
    mov rdx, r15
    sub rdx, [lex_slice_base]
    add edx, [lex_base_off]
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0102]
    mov [diag_req_code], rax
    lea rax, [em_lex_str]
    mov [diag_req_msg], rax
    mov [diag_req_off], edx
    mov dword [diag_req_span], 1
    lea rax, [el_lex_str]
    mov [diag_req_label], rax
    lea rax, [eh_lex_str]
    mov [diag_req_help], rax
    call diag_emit
    ; Skip to newline to recover cleanly
    cmp rsi, r12
    jae .eof
    inc rsi
    jmp .loop

; --- Integer literal ---
.lex_number:
    mov r14, rsi
    xor r10, r10
    cmp byte [rsi], '0'
    jne .dec_loop
    lea rbx, [rsi + 1]
    cmp rbx, r12
    jae .dec_loop
    mov al, [rbx]
    cmp al, 'x'
    je .hex_start
    cmp al, 'X'
    je .hex_start
.dec_loop:
    cmp rsi, r12
    jae .num_done
    movzx eax, byte [rsi]
    cmp al, '0'
    jb .chk_float_dot
    cmp al, '9'
    ja .chk_float_dot
    imul r10, r10, 10
    sub eax, '0'
    add r10, rax
    inc rsi
    jmp .dec_loop
.chk_float_dot:
    cmp al, '.'
    jne .num_done
    lea rbx, [rsi + 1]
    cmp rbx, r12
    jae .num_done
    mov al, [rbx]
    cmp al, '0'
    jb .num_done
    cmp al, '9'
    ja .num_done
    ; Float literal! Convert integer part r10 -> xmm0, then scan fractional digits
    cvtsi2sd xmm0, r10
    mov rax, 0x4024000000000000 ; 10.0
    movq xmm3, rax
    mov rax, 0x3FF0000000000000 ; 1.0
    movq xmm2, rax              ; pow10 = 1.0
    xorpd xmm1, xmm1            ; frac = 0.0
    inc rsi                     ; skip '.'
.fl_frac:
    cmp rsi, r12
    jae .fl_exp
    movzx eax, byte [rsi]
    sub eax, '0'
    cmp eax, 9
    ja .fl_exp
    mulsd xmm1, xmm3
    cvtsi2sd xmm4, eax
    addsd xmm1, xmm4
    mulsd xmm2, xmm3
    inc rsi
    jmp .fl_frac
.fl_exp:
    divsd xmm1, xmm2
    addsd xmm0, xmm1
    ; Optional scientific exponent [eE][+-]digits
    cmp rsi, r12
    jae .fl_emit
    mov al, [rsi]
    cmp al, 'e'
    je .fl_do_exp
    cmp al, 'E'
    jne .fl_emit
.fl_do_exp:
    inc rsi
    xor ecx, ecx                ; exp_neg = 0
    cmp rsi, r12
    jae .fl_emit
    cmp byte [rsi], '-'
    jne .fl_ep
    mov ecx, 1
    inc rsi
    jmp .fl_ed
.fl_ep:
    cmp byte [rsi], '+'
    jne .fl_ed
    inc rsi
.fl_ed:
    xor edx, edx
.fl_elp:
    cmp rsi, r12
    jae .fl_eapply
    movzx eax, byte [rsi]
    sub eax, '0'
    cmp eax, 9
    ja .fl_eapply
    cmp edx, 308
    jae .fl_esk
    imul edx, edx, 10
    add edx, eax
.fl_esk:
    inc rsi
    jmp .fl_elp
.fl_eapply:
    test edx, edx
    jz .fl_emit
    test ecx, ecx
    jnz .fl_ediv
.fl_emul:
    mulsd xmm0, xmm3
    dec edx
    jnz .fl_emul
    jmp .fl_emit
.fl_ediv:
    divsd xmm0, xmm3
    dec edx
    jnz .fl_ediv
.fl_emit:
    movq r10, xmm0              ; store raw IEEE-754 double bits in TOK.ival
    mov r9, rsi
    sub r9, r14
    mov rdx, r14
    sub rdx, [lex_slice_base]
    add edx, [lex_base_off]
    mov r11d, r9d
    mov eax, TOK_FLOAT
    mov r8, r14
    call lex_push_tok
    jmp .loop
.hex_start:
    add rsi, 2
.hex_loop:
    cmp rsi, r12
    jae .num_done
    movzx eax, byte [rsi]
    cmp al, '0'
    jb .num_done
    cmp al, '9'
    jbe .hex_dig
    cmp al, 'a'
    jb .hex_chk_up
    cmp al, 'f'
    jbe .hex_low
.hex_chk_up:
    cmp al, 'A'
    jb .num_done
    cmp al, 'F'
    ja .num_done
    sub eax, 'A' - 10
    jmp .hex_acc
.hex_low:
    sub eax, 'a' - 10
    jmp .hex_acc
.hex_dig:
    sub eax, '0'
.hex_acc:
    shl r10, 4
    add r10, rax
    inc rsi
    jmp .hex_loop
.num_done:
    mov r9, rsi
    sub r9, r14
    mov rdx, r14
    sub rdx, [lex_slice_base]
    add edx, [lex_base_off]
    mov r11d, r9d
    mov eax, TOK_INT
    mov r8, r14
    call lex_push_tok
    jmp .loop

; --- Identifier / Keyword ---
.lex_ident:
    mov r14, rsi
.ident_loop:
    inc rsi
    cmp rsi, r12
    jae .ident_done
    movzx eax, byte [rsi]
    call is_ident_cont
    test eax, eax
    jnz .ident_loop
.ident_done:
    mov r9, rsi
    sub r9, r14
    push rsi
    mov rsi, r14
    mov rcx, r9
    call lookup_keyword
    pop rsi
    mov rdx, r14
    sub rdx, [lex_slice_base]
    add edx, [lex_base_off]
    mov r11d, r9d
    mov r8, r14
    xor r10, r10
    call lex_push_tok
    jmp .loop

.eof:
    mov rdx, rsi
    sub rdx, [lex_slice_base]
    add edx, [lex_base_off]
    mov eax, TOK_EOF
    mov r8, rsi
    xor r9, r9
    xor r10, r10
    mov r11d, 1
    call lex_push_tok
    call expand_import_aliases

    pop r15
    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbp
    pop rbx
    ret
