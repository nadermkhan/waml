; ============================================================================
; Waml Compiler - Compile-Time Structs (`struct`, `new`, `.field`) & SSE2 Helpers
; Grounded in Cardelli (1997) / Pierce (2002) nominal record type checking:
; zero runtime field-name lookup — every `s.field` lowers to a single x86-64
; `[reg + offset]` load/store after compile-time name & type verification.
; ============================================================================

; find_struct(rsi = ptr, rcx = len) -> eax = struct_idx (0..N-1) or -1
find_struct:
    push rbx
    push r12
    xor r12, r12
.lp:
    cmp r12, [struct_count]
    jae .none
    imul rbx, r12, STRUCT_SIZE
    add rbx, [struct_table]
    mov rdi, [rbx + STRUCT.name_ptr]
    mov rdx, [rbx + STRUCT.name_len]
    call str_eq
    test eax, eax
    jnz .found
    inc r12
    jmp .lp
.found:
    mov eax, r12d
    pop r12
    pop rbx
    ret
.none:
    mov eax, -1
    pop r12
    pop rbx
    ret

; find_struct_field(ecx = struct_idx, rsi = name_ptr, rdx = name_len) -> rax = FIELD* or 0
find_struct_field:
    push rbx
    push r12
    push r13
    push r14
    cmp ecx, 0
    jl .none
    movsxd r12, ecx
    cmp r12, [struct_count]
    jae .none
    imul rbx, r12, STRUCT_SIZE
    add rbx, [struct_table]
    mov r13d, [rbx + STRUCT.first_f]
    mov r14d, [rbx + STRUCT.f_count]
    mov rcx, rdx                ; rcx = name_len for str_eq
.lp:
    test r14d, r14d
    jz .none
    imul rbx, r13, FIELD_SIZE
    add rbx, [field_table]
    mov rdi, [rbx + FIELD.name_ptr]
    mov rdx, [rbx + FIELD.name_len]
    call str_eq
    test eax, eax
    jnz .found
    inc r13d
    dec r14d
    jmp .lp
.found:
    mov rax, rbx
    pop r14
    pop r13
    pop r12
    pop rbx
    ret
.none:
    xor eax, eax
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; emit_sse2_load_pair(ecx = lhs_type, edx = rhs_type)
; Given LHS in RCX and RHS in RAX, loads double(LHS) -> XMM0 and double(RHS) -> XMM1
emit_sse2_load_pair:
    push rdx
    cmp ecx, VAL_FLOAT
    je .lhs_f
    ; cvtsi2sd xmm0, rcx -> F2 48 0F 2A C1
    mov eax, 0x2A0F48F2
    call emit_d
    mov al, 0xC1
    call emit_b
    jmp .do_rhs
.lhs_f:
    ; movq xmm0, rcx -> 66 48 0F 6E C1
    mov eax, 0x6E0F4866
    call emit_d
    mov al, 0xC1
    call emit_b
.do_rhs:
    pop rdx
    cmp edx, VAL_FLOAT
    je .rhs_f
    ; cvtsi2sd xmm1, rax -> F2 48 0F 2A C8
    mov eax, 0x2A0F48F2
    call emit_d
    mov al, 0xC8
    call emit_b
    ret
.rhs_f:
    ; movq xmm1, rax -> 66 48 0F 6E C8
    mov eax, 0x6E0F4866
    call emit_d
    mov al, 0xC8
    call emit_b
    ret

; emit_xmm0_to_rax(): movq rax, xmm0 (66 48 0F 7E C0)
emit_xmm0_to_rax:
    mov eax, 0x7E0F4866
    call emit_d
    mov al, 0xC0
    call emit_b
    ret

; parse_struct_def(): struct Name { field1: type; field2: type; ... }
parse_struct_def:
    push rbx
    push r12
    push r13
    push r14
    push r15

    call advance_tok            ; consume 'struct'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_s
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    mov rbx, [struct_count]
    cmp rbx, STRUCT_CAP - 1
    jae .bad_s
    imul rbx, rbx, STRUCT_SIZE
    add rbx, [struct_table]
    mov [rbx + STRUCT.name_ptr], r12
    mov [rbx + STRUCT.name_len], r13
    mov eax, dword [field_count]
    mov [rbx + STRUCT.first_f], eax
    mov dword [rbx + STRUCT.f_count], 0
    mov [rbx + STRUCT.decl_off], r14d
    inc qword [struct_count]

    mov ecx, TOK_LBRACE
    call expect_tok
    xor r15d, r15d              ; field index within struct
.flp:
    call skip_semi
    call peek_tok
    cmp edx, TOK_RBRACE
    je .fdone
    cmp edx, TOK_EOF
    je .bad_s
    cmp edx, TOK_IDENT
    jne .bad_s
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    call advance_tok
    mov ecx, TOK_COLON
    call expect_tok
    call parse_type_annot       ; eax = VAL_*, [cur_decl_elem_type] = sub_type

    mov r8, [field_count]
    cmp r8, FIELD_CAP - 1
    jae .bad_s
    imul r8, r8, FIELD_SIZE
    add r8, [field_table]
    mov [r8 + FIELD.name_ptr], r12
    mov [r8 + FIELD.name_len], r13
    mov [r8 + FIELD.vtype], eax
    mov ecx, r15d
    shl ecx, 3
    mov [r8 + FIELD.offset], ecx
    mov ecx, [cur_decl_elem_type]
    mov [r8 + FIELD.elem_type], ecx
    inc qword [field_count]
    inc r15d
    inc dword [rbx + STRUCT.f_count]

    ; Allow optional ',' or ';' between fields
    call peek_type
    cmp eax, TOK_COMMA
    jne .flp
    call advance_tok
    jmp .flp
.fdone:
    call advance_tok            ; consume '}'
    call skip_semi
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret
.bad_s:
    call peek_tok
    call diag_syntax_fatal
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; parse_new_expr(): new StructName(arg1, arg2, ...) -> rax = ptr, VAL_STRUCT
parse_new_expr:
    push rbx
    push r12
    push r13
    push r14
    push r15

    call advance_tok            ; consume 'new'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_n
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    mov rsi, r12
    mov rcx, r13
    call find_struct
    cmp eax, -1
    jne .found_s
    ; Unknown struct name -> E0301
    call emit_err_undef_var
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_elem_type], VAL_ANY
    jmp .ret

.found_s:
    mov r15d, eax               ; r15d = struct_idx
    imul rbx, rax, STRUCT_SIZE
    add rbx, [struct_table]

    ; Allocate struct heap block: RT_MEM_ALLOC(max(1, f_count) * 8)
    mov eax, [rbx + STRUCT.f_count]
    test eax, eax
    jnz .sz_ok
    mov eax, 1
.sz_ok:
    shl eax, 3
    mov cl, REG_RCX
    mov edx, eax
    call emit_mov_reg_imm32
    mov rcx, RT_MEM_ALLOC
    call emit_call_rt
    call emit_save_rax_temp
    push rax                    ; [rsp] = ptr_temp_slot

    mov ecx, TOK_LPAREN
    call expect_tok

    ; Parse constructor arguments matching fields 0..f_count-1
    xor r12d, r12d              ; arg_idx = 0
    call peek_type
    cmp eax, TOK_RPAREN
    je .args_end
.arg_lp:
    push rbx
    push r12
    push r14
    push r15
    call parse_expr
    pop r15
    pop r14
    pop r12
    pop rbx

    cmp r12d, [rbx + STRUCT.f_count]
    jae .arg_next

    ; Check field type compatibility & convert/dup as needed
    mov ecx, [rbx + STRUCT.first_f]
    add ecx, r12d
    imul r8, rcx, FIELD_SIZE
    add r8, [field_table]
    mov ecx, [r8 + FIELD.vtype]
    mov edx, [last_expr_type]
    push r8
    call types_compatible
    pop r8
    test eax, eax
    jnz .arg_t_ok
    push r8
    mov edx, r14d
    mov ecx, dword [rbx + STRUCT.name_len]
    call emit_err_arg_type
    pop r8
.arg_t_ok:
    cmp dword [r8 + FIELD.vtype], VAL_FLOAT
    jne .arg_chk_s
    push r8
    call ensure_float
    pop r8
    jmp .arg_store
.arg_chk_s:
    cmp dword [r8 + FIELD.vtype], VAL_STR
    jne .arg_store
    push r8
    call ensure_str
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_STR_DUP
    call emit_call_rt
    pop r8
.arg_store:
    ; mov rcx, [rbp - ptr_temp]; mov [rcx + field_off], rax
    mov cl, REG_RCX
    mov edx, [rsp]
    call emit_mov_reg_rbp
    ; 48 89 81 disp32 (mov [rcx + disp32], rax)
    mov al, 0x48
    call emit_b
    mov ax, 0x8189
    call emit_w
    mov eax, [r8 + FIELD.offset]
    call emit_d

.arg_next:
    inc r12d
    call peek_type
    cmp eax, TOK_COMMA
    jne .args_end
    call advance_tok
    jmp .arg_lp

.args_end:
    mov ecx, TOK_RPAREN
    call expect_tok

    ; Verify exact constructor argument count (E0304)!
    cmp r12d, [rbx + STRUCT.f_count]
    je .cnt_ok
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0304]
    mov [diag_req_code], rax
    lea rax, [em_arg_count]
    mov [diag_req_msg], rax
    mov rax, [rbx + STRUCT.name_ptr]
    mov [diag_req_subj_ptr], rax
    mov rax, [rbx + STRUCT.name_len]
    mov [diag_req_subj_len], rax
    mov [diag_req_off], r14d
    mov eax, dword [rbx + STRUCT.name_len]
    mov [diag_req_span], eax
    lea rax, [el_arg_count]
    mov [diag_req_label], rax
    lea rax, [eh_arg_count]
    mov [diag_req_help], rax
    call diag_emit
.cnt_ok:
    pop rdx                     ; ptr_temp_slot
    mov cl, REG_RAX
    call emit_mov_reg_rbp
    call pop_temp
    mov dword [last_expr_type], VAL_STRUCT
    mov [last_expr_elem_type], r15d
    mov dword [last_expr_nullable], 0
.ret:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret
.bad_n:
    call peek_tok
    call diag_syntax_fatal
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret
