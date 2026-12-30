; ============================================================================
; waml Compiler - wascript Parser, DOM Control Codegen & Win32 Glue
; Compiles <script> blocks, inline HTML event handlers, and declarative HTML
; init operations directly into native x86-64 machine code.
; ============================================================================

; ----------------------------------------------------------------------------
; Pre-assembled Pure x86-64 Operator Blobs (lhs in RCX, rhs in RAX -> RAX)
; ----------------------------------------------------------------------------
blob_lor:
    test rcx, rcx
    setne cl
    test rax, rax
    setne al
    or al, cl
    movzx eax, al
blob_lor_end:

blob_land:
    test rcx, rcx
    setne cl
    test rax, rax
    setne al
    and al, cl
    movzx eax, al
blob_land_end:

blob_bitor:
    or rax, rcx
blob_bitor_end:

blob_bitxor:
    xor rax, rcx
blob_bitxor_end:

blob_bitand:
    and rax, rcx
blob_bitand_end:

blob_add:
    add rax, rcx
blob_add_end:

blob_sub:
    sub rcx, rax
    mov rax, rcx
blob_sub_end:

blob_mul:
    imul rax, rcx
blob_mul_end:

blob_div:
    test rax, rax
    jz .div_zero
    xchg rax, rcx
    cqo
    idiv rcx
    jmp .div_done
.div_zero:
    xor eax, eax
.div_done:
blob_div_end:

blob_mod:
    test rax, rax
    jz .mod_zero
    xchg rax, rcx
    cqo
    idiv rcx
    mov rax, rdx
    jmp .mod_done
.mod_zero:
    xor eax, eax
.mod_done:
blob_mod_end:

blob_neg:
    neg rax
blob_neg_end:

blob_not:
    test rax, rax
    sete al
    movzx eax, al
blob_not_end:

blob_xor1:
    xor rax, 1
blob_xor1_end:

blob_sxd_eax:
    movsxd rax, eax
blob_sxd_eax_end:

blob_inc_rax:
    inc rax
blob_inc_rax_end:

blob_dec_rax:
    dec rax
blob_dec_rax_end:

blob_split_wparam:
    movzx r10d, cx
    mov r11d, ecx
    shr r11d, 16
blob_split_wparam_end:

blob_read_nmhdr:
    mov r10, [rcx + 8]
    mov r11d, [rcx + 16]
blob_read_nmhdr_end:

blob_restore_args:
    mov rcx, [rsp + 0x20]
    mov rdx, [rsp + 0x28]
    mov r8,  [rsp + 0x30]
    mov r9,  [rsp + 0x38]
    add rsp, 0x48
blob_restore_args_end:

; ----------------------------------------------------------------------------
; Token Cursor & Utility Helpers (TOK_SIZE = 40)
; ----------------------------------------------------------------------------
peek_tok:
    mov rax, [tok_cur]
    imul rax, rax, TOK_SIZE
    add rax, [tok_buf]
    mov edx, [rax + TOK.type]
    ret

peek_type:
    mov rax, [tok_cur]
    imul rax, rax, TOK_SIZE
    add rax, [tok_buf]
    mov eax, [rax + TOK.type]
    ret

peek_next_type:
    mov rax, [tok_cur]
    inc rax
    cmp rax, [tok_count]
    jae .eof
    imul rax, rax, TOK_SIZE
    add rax, [tok_buf]
    mov eax, [rax + TOK.type]
    ret
.eof:
    xor eax, eax
    ret

advance_tok:
    mov rax, [tok_cur]
    inc rax
    cmp rax, [tok_count]
    jae .clamp
    mov [tok_cur], rax
.clamp:
    ret

skip_semi:
    call peek_type
    cmp eax, TOK_SEMI
    jne .done
    call advance_tok
    jmp skip_semi
.done:
    ret

; Helper: emit syntax error E0308 at token rax and abort cleanly
diag_syntax_fatal:
    push rax
    call diag_reset_req
    pop rax
    mov dword [diag_req_sev], 1
    lea rcx, [ec_E0308]
    mov [diag_req_code], rcx
    lea rcx, [em_syntax]
    mov [diag_req_msg], rcx
    mov ecx, [rax + TOK.src_off]
    mov [diag_req_off], ecx
    mov ecx, [rax + TOK.span]
    mov [diag_req_span], ecx
    lea rcx, [el_syntax]
    mov [diag_req_label], rcx
    lea rcx, [eh_syntax]
    mov [diag_req_help], rcx
    call diag_emit
    call diag_check_abort
    ret

expect_tok:
    call peek_tok
    cmp edx, ecx
    jne diag_syntax_fatal
    call advance_tok
    ret

; str_eq(rsi=p1, rcx=l1, rdi=p2, rdx=l2) -> eax=1 if equal
str_eq:
    cmp rcx, rdx
    jne .ne
    push rcx
    push rsi
    push rdi
    repe cmpsb
    pop rdi
    pop rsi
    pop rcx
    jne .ne
    mov eax, 1
    ret
.ne:
    xor eax, eax
    ret

; str_eq_z(rsi=p1, rcx=l1, rdi=zstr) -> eax=1 if equal (case-sensitive)
str_eq_z:
    push rsi
    push rdi
    push rcx
.lp:
    test rcx, rcx
    jz .end
    mov al, [rsi]
    cmp al, [rdi]
    jne .ne
    test al, al
    jz .ne
    inc rsi
    inc rdi
    dec rcx
    jmp .lp
.end:
    cmp byte [rdi], 0
    jne .ne
    mov eax, 1
    jmp .ret
.ne:
    xor eax, eax
.ret:
    pop rcx
    pop rdi
    pop rsi
    ret

; Macro for crisp identifier matching against a zstr
macro ident_is ptr_reg, len_reg, zlabel {
    push rsi
    push rcx
    mov rsi, ptr_reg
    mov rcx, len_reg
    lea rdi, [zlabel]
    call str_eq_z
    pop rcx
    pop rsi
    test eax, eax
}

; ----------------------------------------------------------------------------
; Temp Slots & Type Coercion
; ----------------------------------------------------------------------------
push_temp:
    mov eax, [temp_depth]
    cmp eax, 31
    jae .overflow
    inc dword [temp_depth]
    shl eax, 3
    add eax, 264
    ret
.overflow:
    lea rcx, [err_expr_deep]
    call fatal_error

pop_temp:
    dec dword [temp_depth]
    ret

emit_save_rax_temp:
    call push_temp
    push rax
    mov ecx, eax
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    pop rax
    ret

ensure_str:
    cmp dword [last_expr_type], VAL_STR
    je .ok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    cmp dword [last_expr_type], VAL_FLOAT
    je .from_float
    mov rcx, RT_ITOA
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    ret
.from_float:
    mov rcx, RT_FTOA
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
.ok:
    ret

ensure_int:
    cmp dword [last_expr_type], VAL_STR
    je .from_str
    cmp dword [last_expr_type], VAL_FLOAT
    jne .ok
    ; movq xmm0, rax; cvttsd2si rax, xmm0
    mov eax, 0x6E0F4866
    call emit_d
    mov al, 0xC0
    call emit_b
    mov eax, 0x2C0F48F2
    call emit_d
    mov al, 0xC0
    call emit_b
    mov dword [last_expr_type], VAL_INT
    ret
.from_str:
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_ATOI
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
.ok:
    ret

ensure_float:
    cmp dword [last_expr_type], VAL_FLOAT
    je .ok
    cmp dword [last_expr_type], VAL_STR
    je .from_str
    ; cvtsi2sd xmm0, rax; movq rax, xmm0
    mov eax, 0x2A0F48F2
    call emit_d
    mov al, 0xC0
    call emit_b
    mov eax, 0x7E0F4866
    call emit_d
    mov al, 0xC0
    call emit_b
    mov dword [last_expr_type], VAL_FLOAT
    ret
.from_str:
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_ATOF
    call emit_call_rt
    mov dword [last_expr_type], VAL_FLOAT
.ok:
    ret

; Map [last_expr_type] -> edx runtime value tag (1=int, 2=str, 4=bool, 5=arr, 6=map, 7=null, 8=float, 9=struct)
get_cur_val_tag:
    mov eax, [last_expr_type]
    mov edx, 2
    cmp eax, VAL_STR
    je .done
    mov edx, 4
    cmp eax, VAL_BOOL
    je .done
    mov edx, 5
    cmp eax, VAL_ARRAY
    je .done
    mov edx, 6
    cmp eax, VAL_MAP
    je .done
    mov edx, 7
    cmp eax, VAL_NULL
    je .done
    mov edx, 8
    cmp eax, VAL_FLOAT
    je .done
    mov edx, 9
    cmp eax, VAL_STRUCT
    je .done
    mov edx, 1
.done:
    ret

include 'struct_canvas_parser.inc'

; ----------------------------------------------------------------------------
; Static Type Checking & Null Safety Helpers (v2.0)
; ----------------------------------------------------------------------------

; parse_type_annot() -> eax = VAL_*, edx = is_nullable (0/1), [cur_decl_elem_type] = sub_type, [cur_decl_elem_sub] = struct_idx for Task[]
parse_type_annot:
    push r12
    push r13
    push r14
    mov dword [cur_decl_elem_type], VAL_ANY
    mov dword [cur_decl_elem_sub], VAL_ANY
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_type
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, ty_int
    jnz .t_int
    ident_is r12, r13, ty_number
    jnz .t_int
    ident_is r12, r13, ty_i64
    jnz .t_int
    ident_is r12, r13, ty_float
    jnz .t_float
    ident_is r12, r13, ty_f64
    jnz .t_float
    ident_is r12, r13, ty_double
    jnz .t_float
    ident_is r12, r13, ty_string
    jnz .t_str
    ident_is r12, r13, ty_str
    jnz .t_str
    ident_is r12, r13, ty_bool
    jnz .t_bool
    ident_is r12, r13, ty_boolean
    jnz .t_bool
    ident_is r12, r13, ty_array
    jnz .t_arr
    ident_is r12, r13, ty_arr
    jnz .t_arr
    ident_is r12, r13, ty_map
    jnz .t_map
    ident_is r12, r13, ty_dict
    jnz .t_map
    ident_is r12, r13, ty_ptr
    jnz .t_ptr

    ; Check declared struct name
    mov rsi, r12
    mov rcx, r13
    call find_struct
    cmp eax, -1
    je .unk_type
    mov [cur_decl_elem_type], eax
    mov eax, VAL_STRUCT
    jmp .chk_brack

.unk_type:
    ; Unknown type name -> E0312
    mov edx, r14d
    mov ecx, r13d
    call emit_err_type_mis
    mov eax, VAL_INT
    jmp .chk_q
.t_int:   mov eax, VAL_INT
          jmp .chk_brack
.t_float: mov eax, VAL_FLOAT
          jmp .chk_brack
.t_str:   mov eax, VAL_STR
          jmp .chk_brack
.t_bool:  mov eax, VAL_BOOL
          jmp .chk_brack
.t_arr:   mov eax, VAL_ARRAY
          jmp .chk_q
.t_map:   mov eax, VAL_MAP
          jmp .chk_q
.t_ptr:   mov eax, VAL_PTR
.chk_brack:
    ; Support typed arrays: T[] (e.g. string[], int[], float[], bool[], Task[])
    push rax
    call peek_type
    cmp eax, TOK_LBRACK
    pop rax
    jne .chk_q
    push rax
    call advance_tok            ; consume '['
    mov ecx, TOK_RBRACK
    call expect_tok             ; consume ']'
    pop rax
    cmp eax, VAL_STRUCT
    jne .cb_prim
    ; Task[] -> elem_type = VAL_STRUCT, elem_sub = struct_idx
    mov edx, [cur_decl_elem_type]
    mov [cur_decl_elem_sub], edx
.cb_prim:
    mov [cur_decl_elem_type], eax
    mov eax, VAL_ARRAY
.chk_q:
    push rax
    xor edx, edx
    call peek_type
    cmp eax, TOK_QUESTION
    jne .no_q
    call advance_tok
    mov edx, 1
.no_q:
    pop rax
    pop r14
    pop r13
    pop r12
    ret
.bad_type:
    call diag_syntax_fatal
    mov eax, VAL_INT
    xor edx, edx
    pop r14
    pop r13
    pop r12
    ret

; types_compatible(ecx = expected, edx = actual) -> eax = 1 if ok else 0
types_compatible:
    cmp ecx, VAL_ANY
    je .yes
    cmp ecx, edx
    je .yes
    cmp edx, VAL_NULL
    je .yes
    cmp ecx, VAL_FLOAT
    jne .chk_ib
    cmp edx, VAL_INT
    je .yes
    jmp .no
.chk_ib:
    cmp ecx, VAL_INT
    jne .chk_b
    cmp edx, VAL_BOOL
    je .yes
    jmp .no
.chk_b:
    cmp ecx, VAL_BOOL
    jne .no
    cmp edx, VAL_INT
    je .yes
.no:
    xor eax, eax
    ret
.yes:
    mov eax, 1
    ret

emit_err_type_mis:
    push rcx
    push rdx
    call diag_reset_req
    pop rdx
    pop rcx
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0312]
    mov [diag_req_code], rax
    lea rax, [em_type_mis]
    mov [diag_req_msg], rax
    mov [diag_req_off], edx
    mov [diag_req_span], ecx
    lea rax, [el_type_mis]
    mov [diag_req_label], rax
    lea rax, [eh_type_mis]
    mov [diag_req_help], rax
    call diag_emit
    ret

emit_err_arg_type:
    push rcx
    push rdx
    call diag_reset_req
    pop rdx
    pop rcx
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0313]
    mov [diag_req_code], rax
    lea rax, [em_arg_type]
    mov [diag_req_msg], rax
    mov [diag_req_off], edx
    mov [diag_req_span], ecx
    lea rax, [el_arg_type]
    mov [diag_req_label], rax
    lea rax, [eh_arg_type]
    mov [diag_req_help], rax
    call diag_emit
    ret

emit_err_ret_type:
    push rcx
    push rdx
    call diag_reset_req
    pop rdx
    pop rcx
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0314]
    mov [diag_req_code], rax
    lea rax, [em_ret_type]
    mov [diag_req_msg], rax
    mov [diag_req_off], edx
    mov [diag_req_span], ecx
    lea rax, [el_ret_type]
    mov [diag_req_label], rax
    lea rax, [eh_ret_type]
    mov [diag_req_help], rax
    call diag_emit
    ret

emit_err_null_nonnull:
    push rcx
    push rdx
    call diag_reset_req
    pop rdx
    pop rcx
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0315]
    mov [diag_req_code], rax
    lea rax, [em_null_nonnull]
    mov [diag_req_msg], rax
    mov [diag_req_off], edx
    mov [diag_req_span], ecx
    lea rax, [el_null_nonnull]
    mov [diag_req_label], rax
    lea rax, [eh_null_nonnull]
    mov [diag_req_help], rax
    call diag_emit
    ret

emit_err_null_deref:
    push rcx
    push rdx
    call diag_reset_req
    pop rdx
    pop rcx
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0316]
    mov [diag_req_code], rax
    lea rax, [em_null_deref]
    mov [diag_req_msg], rax
    mov [diag_req_off], edx
    mov [diag_req_span], ecx
    lea rax, [el_null_deref]
    mov [diag_req_label], rax
    lea rax, [eh_null_deref]
    mov [diag_req_help], rax
    call diag_emit
    ret

; ----------------------------------------------------------------------------
; Symbol, Control & Function Table Lookups
; ----------------------------------------------------------------------------
find_sym:
    push rbx
    push r12
    push r13
    mov r13d, [cur_scope]
    test r13d, r13d
    jz .search_global
    mov r12, [sym_count]
.loc_loop:
    test r12, r12
    jz .search_global
    dec r12
    imul rbx, r12, SYM_SIZE
    add rbx, [sym_table]
    cmp [rbx + SYM.scope], r13d
    jne .loc_loop
    mov rdi, [rbx + SYM.name_ptr]
    mov rdx, [rbx + SYM.name_len]
    call str_eq
    test eax, eax
    jnz .found
    jmp .loc_loop
.search_global:
    mov r12, [sym_count]
.glob_loop:
    test r12, r12
    jz .not_found
    dec r12
    imul rbx, r12, SYM_SIZE
    add rbx, [sym_table]
    cmp dword [rbx + SYM.scope], 0
    jne .glob_loop
    mov rdi, [rbx + SYM.name_ptr]
    mov rdx, [rbx + SYM.name_len]
    call str_eq
    test eax, eax
    jnz .found
    jmp .glob_loop
.found:
    mov rax, rbx
    pop r13
    pop r12
    pop rbx
    ret
.not_found:
    xor eax, eax
    pop r13
    pop r12
    pop rbx
    ret

find_sym_in_cur_scope:
    push rbx
    push r12
    push r13
    mov r13d, [cur_scope]
    mov r12, [sym_count]
.loop:
    test r12, r12
    jz .none
    dec r12
    imul rbx, r12, SYM_SIZE
    add rbx, [sym_table]
    cmp [rbx + SYM.scope], r13d
    jne .loop
    mov rdi, [rbx + SYM.name_ptr]
    mov rdx, [rbx + SYM.name_len]
    call str_eq
    test eax, eax
    jnz .hit
    jmp .loop
.hit:
    mov rax, rbx
    pop r13
    pop r12
    pop rbx
    ret
.none:
    xor eax, eax
    pop r13
    pop r12
    pop rbx
    ret

add_sym:
    push rbx
    push r12
    mov r12, [sym_count]
    cmp r12, SYM_CAP - 1
    jae .overflow
    imul rbx, r12, SYM_SIZE
    add rbx, [sym_table]
    mov [rbx + SYM.name_ptr], rsi
    mov [rbx + SYM.name_len], rcx
    mov [rbx + SYM.vtype], edx
    mov eax, [cur_scope]
    mov [rbx + SYM.scope], eax
    mov eax, [cur_decl_const]
    mov [rbx + SYM.is_const], eax
    mov dword [rbx + SYM.read_count], 0
    mov eax, [cur_decl_off]
    mov [rbx + SYM.decl_off], eax
    mov eax, [cur_decl_nullable]
    mov [rbx + SYM.is_nullable], eax
    mov eax, [cur_decl_is_param]
    mov [rbx + SYM.is_param], eax
    mov eax, [cur_decl_elem_type]
    mov [rbx + SYM.elem_type], eax
    mov eax, [cur_decl_elem_sub]
    mov [rbx + SYM.elem_sub], eax
    mov eax, [cur_decl_state]
    mov [rbx + SYM.is_state], eax
    mov dword [cur_decl_state], 0

    ; All variables (including dynamic heap strings!) use a clean 8-byte slot (local stack or .data)
.alloc_val64:
    cmp dword [cur_scope], 0
    je .alloc_glob_int
    mov dword [rbx + SYM.is_local], 1
    mov eax, [cur_local_off]
    add eax, 8
    cmp eax, 256
    ja .too_many_locals
    mov [cur_local_off], eax
    mov [rbx + SYM.offset], rax
    jmp .done
.alloc_glob_int:
    mov dword [rbx + SYM.is_local], 0
    push rcx
    mov rcx, 8
    call data_alloc
    pop rcx
    mov [rbx + SYM.offset], rax
.done:
    inc qword [sym_count]
    mov rax, rbx
    pop r12
    pop rbx
    ret
.overflow:
    lea rcx, [err_sym_full]
    call fatal_error
.too_many_locals:
    lea rcx, [err_locals_full]
    call fatal_error

emit_store_sym:
    cmp dword [rbx + SYM.vtype], VAL_STR
    je .store_str
    cmp dword [last_expr_type], VAL_NULL
    je .store_raw64
    cmp dword [rbx + SYM.vtype], VAL_FLOAT
    je .s_ef
    cmp dword [rbx + SYM.vtype], VAL_INT
    je .s_ei
    cmp dword [rbx + SYM.vtype], VAL_BOOL
    jne .store_raw64
.s_ei:
    call ensure_int
    jmp .store_raw64
.s_ef:
    call ensure_float
.store_raw64:
    cmp dword [rbx + SYM.is_local], 0
    je .store_glob_int
    mov ecx, dword [rbx + SYM.offset]
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    jmp emit_maybe_sync_state
.store_glob_int:
    mov rcx, [rbx + SYM.offset]
    mov dl, REG_RAX
    call emit_mov_data_reg
    jmp emit_maybe_sync_state
.store_str:
    ; Dynamic heap-backed string with old-value freeing (zero daemon leak!)
    push r12
    cmp dword [last_expr_type], VAL_NULL
    je .ss_have_new
    cmp dword [rbx + SYM.is_nullable], 0
    jne .ss_dup
    call ensure_str
.ss_dup:
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_STR_DUP
    call emit_call_rt
    ; Track live heap string variable allocation in G_STR_LIVE
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RDX
    mov rdx, G_STR_LIVE
    call emit_lea_data
    mov eax, 0x02FF48F0         ; lock inc qword [rdx]
    call emit_d
    pop rcx
    call patch_rel32_here
.ss_have_new:
    ; Save new_ptr in temp [rbp-r12d], load old_ptr -> RCX, store new_ptr, free old_ptr
    call emit_save_rax_temp
    mov r12d, eax
    cmp dword [rbx + SYM.is_local], 0
    je .ss_glob
    mov cl, REG_RCX
    mov edx, dword [rbx + SYM.offset]
    call emit_mov_reg_rbp       ; RCX = old_ptr
    mov cl, REG_RAX
    mov edx, r12d
    call emit_mov_reg_rbp       ; RAX = new_ptr
    mov ecx, dword [rbx + SYM.offset]
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; slot = new_ptr
    jmp .ss_free_old
.ss_glob:
    mov cl, REG_RCX
    mov rdx, [rbx + SYM.offset]
    call emit_mov_reg_data      ; RCX = old_ptr
    mov cl, REG_RAX
    mov edx, r12d
    call emit_mov_reg_rbp       ; RAX = new_ptr
    mov rcx, [rbx + SYM.offset]
    mov dl, REG_RAX
    call emit_mov_data_reg      ; global = new_ptr
.ss_free_old:
    call pop_temp
    pop r12
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RDX
    mov rdx, G_STR_LIVE
    call emit_lea_data
    mov eax, 0x0AFF48F0         ; lock dec qword [rdx]
    call emit_d
    mov rcx, RT_STR_FREE
    call emit_call_rt
    pop rcx
    call patch_rel32_here
    jmp emit_maybe_sync_state

; Reactive state hook: after any mutation to a `state` variable inside a function/handler,
; automatically sync dependent declarative {{...}} Win32 UI bindings (Meyerovich et al. OOPSLA 2009)!
emit_maybe_sync_state:
    cmp dword [rbx + SYM.is_state], 0
    je .emss_ret
    cmp qword [bind_count], 0
    je .emss_ret
    cmp dword [cur_scope], 0
    je .emss_ret
    mov cl, REG_RCX
    xor rdx, rdx
    cmp dword [rbx + SYM.is_local], 0
    jne .emss_call
    mov rdx, [rbx + SYM.offset]
.emss_call:
    call emit_mov_reg_imm64
    mov rcx, RT_SYNC_BINDINGS
    call emit_call_rt
.emss_ret:
    ret

; Sync all reactive bindings after a collection mutation (array.push/pop/clear, map.set/del/clear)
emit_sync_all_state:
    cmp qword [bind_count], 0
    je .esas_ret
    cmp dword [cur_scope], 0
    je .esas_ret
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, RT_SYNC_BINDINGS
    call emit_call_rt
.esas_ret:
    ret

; Perceus-style (Reinking et al. PLDI 2021) deterministic scope-exit local string drop!
; emit_drop_locals(edx = preserve_ret_str: 1 if returning VAL_STR in RAX, else 0)
; Emits ZERO bytes if the current scope has no non-param local VAL_STR variables.
emit_drop_locals:
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov r13d, edx               ; preserve_ret_str flag
    cmp dword [cur_scope], 0
    je .done

    ; Count matching local non-param VAL_STR symbols in cur_scope
    xor r12, r12
    xor r14d, r14d
.cnt_lp:
    cmp r12, [sym_count]
    jae .cnt_done
    imul rbx, r12, SYM_SIZE
    add rbx, [sym_table]
    mov eax, [rbx + SYM.scope]
    cmp eax, [cur_scope]
    jne .cnt_nx
    cmp dword [rbx + SYM.is_local], 0
    je .cnt_nx
    cmp dword [rbx + SYM.is_param], 0
    jne .cnt_nx
    cmp dword [rbx + SYM.vtype], VAL_STR
    jne .cnt_nx
    inc r14d
.cnt_nx:
    inc r12
    jmp .cnt_lp
.cnt_done:
    test r14d, r14d
    jz .done

    ; Save return value RAX in temp [rbp - r15d]
    call emit_save_rax_temp
    mov r15d, eax

    ; If returning a string, check if saved RAX aliases any local VAL_STR; if so, copy to Hanson arena first!
    test r13d, r13d
    jz .do_frees
    xor r12, r12
.ret_chk_lp:
    cmp r12, [sym_count]
    jae .do_frees
    imul rbx, r12, SYM_SIZE
    add rbx, [sym_table]
    mov eax, [rbx + SYM.scope]
    cmp eax, [cur_scope]
    jne .ret_chk_nx
    cmp dword [rbx + SYM.is_local], 0
    je .ret_chk_nx
    cmp dword [rbx + SYM.is_param], 0
    jne .ret_chk_nx
    cmp dword [rbx + SYM.vtype], VAL_STR
    jne .ret_chk_nx
    mov cl, REG_RAX
    mov edx, dword [rbx + SYM.offset]
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RCX
    mov edx, r15d
    call emit_mov_reg_rbp
    call emit_cmp_rcx_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    ; Alias match! Copy returned string into Hanson arena so local heap copy can be freed safely!
    mov rcx, IMP_lstrlenA
    call emit_call_iat
    mov ax, 0xC089
    call emit_w
    call emit_save_rax_temp
    push rax                    ; temp for len
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF              ; len + 1
    call emit_w
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_ARENA_ALLOC
    call emit_call_rt
    call emit_save_rax_temp
    push rax                    ; temp for arena_ptr
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, r15d
    call emit_mov_reg_rbp       ; src = old returned str
    pop r9                      ; arena_ptr slot
    pop r8                      ; len slot
    push r9
    mov cl, REG_R8
    mov edx, r8d
    call emit_mov_reg_rbp
    mov rcx, RT_MEM_COPY
    call emit_call_rt
    pop r9
    mov cl, REG_RAX
    mov edx, r9d
    call emit_mov_reg_rbp
    mov ecx, r15d
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; update saved return value to arena copy!
    call pop_temp               ; pop arena_ptr temp
    call pop_temp               ; pop len temp
    pop rcx
    call patch_rel32_here
    pop rcx
    call patch_rel32_here
.ret_chk_nx:
    inc r12
    jmp .ret_chk_lp

.do_frees:
    xor r12, r12
.fr_lp:
    cmp r12, [sym_count]
    jae .fr_done
    imul rbx, r12, SYM_SIZE
    add rbx, [sym_table]
    mov eax, [rbx + SYM.scope]
    cmp eax, [cur_scope]
    jne .fr_nx
    cmp dword [rbx + SYM.is_local], 0
    je .fr_nx
    cmp dword [rbx + SYM.is_param], 0
    jne .fr_nx
    cmp dword [rbx + SYM.vtype], VAL_STR
    jne .fr_nx
    mov cl, REG_RCX
    mov edx, dword [rbx + SYM.offset]
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RDX
    mov rdx, G_STR_LIVE
    call emit_lea_data
    mov eax, 0x0AFF48F0         ; lock dec qword [rdx]
    call emit_d
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov ecx, dword [rbx + SYM.offset]
    xor edx, edx
    call emit_mov_rbp_q_imm
    pop rcx
    call patch_rel32_here
.fr_nx:
    inc r12
    jmp .fr_lp

.fr_done:
    mov cl, REG_RAX
    mov edx, r15d
    call emit_mov_reg_rbp
    call pop_temp
.done:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

emit_load_sym:
    inc dword [rbx + SYM.read_count]
    mov eax, [rbx + SYM.vtype]
    mov [last_expr_type], eax
    mov eax, [rbx + SYM.is_nullable]
    mov [last_expr_nullable], eax
    mov eax, [rbx + SYM.elem_type]
    mov [last_expr_elem_type], eax
    mov eax, [rbx + SYM.elem_sub]
    mov [last_expr_elem_sub], eax
.load_raw64:
    cmp dword [rbx + SYM.is_local], 0
    je .load_glob_int
    mov cl, REG_RAX
    mov edx, dword [rbx + SYM.offset]
    call emit_mov_reg_rbp
    ret
.load_glob_int:
    mov cl, REG_RAX
    mov rdx, [rbx + SYM.offset]
    call emit_mov_reg_data
    ret

find_ctrl:
    push rbx
    push r12
    xor r12, r12
.loop:
    cmp r12, [ctrl_count]
    jae .none
    imul rbx, r12, CTRL_SIZE
    add rbx, [ctrl_table]
    mov rdi, [rbx + CTRL.name_ptr]
    test rdi, rdi
    jz .next
    mov rdx, [rbx + CTRL.name_len]
    call str_eq
    test eax, eax
    jnz .found
.next:
    inc r12
    jmp .loop
.found:
    mov rax, rbx
    pop r12
    pop rbx
    ret
.none:
    xor eax, eax
    pop r12
    pop rbx
    ret

find_dlg:
    push rbx
    push r12
    xor r12, r12
.loop:
    cmp r12, [dlg_count]
    jae .none
    imul rbx, r12, DLG_SIZE
    add rbx, [dlg_table]
    mov rdi, [rbx + DLG.name_ptr]
    test rdi, rdi
    jz .next
    mov rdx, [rbx + DLG.name_len]
    call str_eq
    test eax, eax
    jnz .found
.next:
    inc r12
    jmp .loop
.found:
    mov rax, rbx
    pop r12
    pop rbx
    ret
.none:
    xor eax, eax
    pop r12
    pop rbx
    ret

emit_load_ctrl_hwnd:
    mov eax, edx
    shl eax, 5
    add eax, G_CTRL_TABLE
    mov edx, eax
    call emit_mov_reg_data
    ret

; Helper: check const reassignment on rbx = SYM* at offset edx, span ecx -> E0302
check_const_assign:
    cmp dword [rbx + SYM.is_const], 0
    je .ok
    push rbx
    push rcx
    push rdx
    call diag_reset_req
    pop rdx
    pop rcx
    pop rbx
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0302]
    mov [diag_req_code], rax
    lea rax, [em_const_assign]
    mov [diag_req_msg], rax
    mov rax, [rbx + SYM.name_ptr]
    mov [diag_req_subj_ptr], rax
    mov rax, [rbx + SYM.name_len]
    mov [diag_req_subj_len], rax
    mov [diag_req_off], edx
    mov [diag_req_span], ecx
    lea rax, [el_const_assign]
    mov [diag_req_label], rax
    mov ecx, [rbx + SYM.decl_off]
    call offset_to_line
    mov [diag_req_note_line], eax
    lea rax, [en_const_decl]
    mov [diag_req_note], rax
    lea rax, [eh_const_assign]
    mov [diag_req_help], rax
    call diag_emit
.ok:
    ret

; Helper: emit E0301 undefined variable or control with Levenshtein suggestion
emit_err_undef_var:
    ; r12 = ptr, r13 = len, r14d = src_off
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0301]
    mov [diag_req_code], rax
    lea rax, [em_undef_var]
    mov [diag_req_msg], rax
    mov [diag_req_subj_ptr], r12
    mov [diag_req_subj_len], r13
    mov [diag_req_off], r14d
    mov [diag_req_span], r13d
    lea rax, [el_undef_var]
    mov [diag_req_label], rax
    lea rax, [en_undef_var]
    mov [diag_req_note], rax
    mov rsi, r12
    mov rcx, r13
    call suggest_var_or_ctrl
    call diag_emit
    ret

; Helper: emit E0305 unknown property/method with Levenshtein suggestion
emit_err_bad_member:
    ; r12 = ptr, r13 = len, r14d = src_off
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0305]
    mov [diag_req_code], rax
    lea rax, [em_bad_member]
    mov [diag_req_msg], rax
    mov [diag_req_subj_ptr], r12
    mov [diag_req_subj_len], r13
    mov [diag_req_off], r14d
    mov [diag_req_span], r13d
    lea rax, [el_bad_member]
    mov [diag_req_label], rax
    mov rsi, r12
    mov rcx, r13
    call suggest_member
    call diag_emit
    ret

; Helper: emit E0305 for unknown struct field (suggests ONLY from that struct's fields!)
; emit_err_struct_field(ecx = struct_idx, r12 = ptr, r13 = len, r14d = src_off)
emit_err_struct_field:
    push rbx
    push r15
    mov r15d, ecx
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0305]
    mov [diag_req_code], rax
    lea rax, [em_bad_field]
    mov [diag_req_msg], rax
    mov [diag_req_subj_ptr], r12
    mov [diag_req_subj_len], r13
    mov [diag_req_off], r14d
    mov [diag_req_span], r13d
    lea rax, [el_bad_field]
    mov [diag_req_label], rax
    mov ecx, r15d
    mov rsi, r12
    mov rdx, r13
    call suggest_struct_field
    call diag_emit
    pop r15
    pop rbx
    ret

; Helper: emit E0306 unsupported property/method on control (ecx = CTRL.kind, rdx = help_zstr)
emit_err_ctrl_op:
    push rbx
    push rdx
    push rcx
    call diag_reset_req
    pop rcx
    pop rdx
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0306]
    mov [diag_req_code], rax
    lea rax, [em_bad_ctrl_op]
    mov [diag_req_msg], rax
    mov [diag_req_subj_ptr], r12
    mov [diag_req_subj_len], r13
    mov [diag_req_off], r14d
    mov [diag_req_span], r13d
    lea rax, [el_not_on_ctrl]
    mov [diag_req_label], rax
    cmp ecx, CTRL_KIND_COUNT
    jae .no_sfx
    lea rbx, [ctrl_kind_names]
    mov rax, [rbx + rcx*8]
    mov [diag_req_label_sfx], rax
.no_sfx:
    mov [diag_req_help], rdx
    call diag_emit
    pop rbx
    ret

; Helper: emit E0310 string operand in numeric arithmetic at edx=src_off
emit_err_type_arith:
    push rdx
    call diag_reset_req
    pop rdx
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0310]
    mov [diag_req_code], rax
    lea rax, [em_type_arith]
    mov [diag_req_msg], rax
    mov [diag_req_off], edx
    mov dword [diag_req_span], 1
    lea rax, [el_type_arith]
    mov [diag_req_label], rax
    lea rax, [eh_type_arith]
    mov [diag_req_help], rax
    call diag_emit
    ret

find_or_add_fn:
    push rbx
    push r12
    xor r12, r12
.loop:
    cmp r12, [fn_count]
    jae .add_new
    imul rbx, r12, FN_SIZE
    add rbx, [fn_table]
    ; Match namespace (both 0 or equal strings)
    cmp qword [cur_ns_len], 0
    jne .chk_ns_eq
    cmp qword [rbx + FN.ns_len], 0
    jne .next_fn
    jmp .chk_name
.chk_ns_eq:
    cmp qword [rbx + FN.ns_len], 0
    je .next_fn
    push rsi
    push rcx
    mov rsi, [cur_ns_ptr]
    mov rcx, [cur_ns_len]
    mov rdi, [rbx + FN.ns_ptr]
    mov rdx, [rbx + FN.ns_len]
    call str_eq
    pop rcx
    pop rsi
    test eax, eax
    jz .next_fn
.chk_name:
    mov rdi, [rbx + FN.name_ptr]
    mov rdx, [rbx + FN.name_len]
    call str_eq
    test eax, eax
    jnz .found
.next_fn:
    inc r12
    jmp .loop
.found:
    mov rax, r12
    pop r12
    pop rbx
    ret
.add_new:
    cmp r12, FN_CAP - 1
    jae .overflow
    imul rbx, r12, FN_SIZE
    add rbx, [fn_table]
    mov [rbx + FN.name_ptr], rsi
    mov [rbx + FN.name_len], rcx
    mov dword [rbx + FN.text_off], 0
    mov dword [rbx + FN.param_count], 0
    mov dword [rbx + FN.ret_type], VAL_INT
    mov dword [rbx + FN.defined], 0
    mov dword [rbx + FN.call_count], 0
    mov dword [rbx + FN.decl_off], 0
    mov dword [rbx + FN.has_ret_type], 0
    mov dword [rbx + FN.ret_nullable], 0
    mov qword [rbx + FN.param_types], 0xFFFFFFFFFFFFFFFF
    mov qword [rbx + FN.param_null], 0
    mov rax, [cur_ns_ptr]
    mov [rbx + FN.ns_ptr], rax
    mov rax, [cur_ns_len]
    mov [rbx + FN.ns_len], rax
    inc qword [fn_count]
    mov rax, r12
    pop r12
    pop rbx
    ret
.overflow:
    lea rcx, [err_fn_full]
    call fatal_error

; has_namespace(rsi=ns_ptr, rcx=ns_len) -> eax=1 if any FN belongs to this namespace
has_namespace:
    push rbx
    push r12
    xor r12, r12
.lp:
    cmp r12, [fn_count]
    jae .no
    imul rbx, r12, FN_SIZE
    add rbx, [fn_table]
    cmp qword [rbx + FN.ns_len], 0
    je .nx
    mov rdi, [rbx + FN.ns_ptr]
    mov rdx, [rbx + FN.ns_len]
    call str_eq
    test eax, eax
    jnz .yes
.nx:
    inc r12
    jmp .lp
.yes:
    mov eax, 1
    pop r12
    pop rbx
    ret
.no:
    xor eax, eax
    pop r12
    pop rbx
    ret

; find_fn_in_ns(rsi=ns_ptr, rcx=ns_len, r8=fn_ptr, r9=fn_len) -> rax = fn_idx or -1
find_fn_in_ns:
    push rbx
    push r12
    xor r12, r12
.lp:
    cmp r12, [fn_count]
    jae .no
    imul rbx, r12, FN_SIZE
    add rbx, [fn_table]
    cmp qword [rbx + FN.ns_len], 0
    je .nx
    mov rdi, [rbx + FN.ns_ptr]
    mov rdx, [rbx + FN.ns_len]
    call str_eq
    test eax, eax
    jz .nx
    push rsi
    push rcx
    mov rsi, r8
    mov rcx, r9
    mov rdi, [rbx + FN.name_ptr]
    mov rdx, [rbx + FN.name_len]
    call str_eq
    pop rcx
    pop rsi
    test eax, eax
    jnz .hit
.nx:
    inc r12
    jmp .lp
.hit:
    mov rax, r12
    pop r12
    pop rbx
    ret
.no:
    mov rax, -1
    pop r12
    pop rbx
    ret

; ----------------------------------------------------------------------------
; Reusable Control Getter & Setter Emitters (rbx = CTRL*)
; ----------------------------------------------------------------------------

; emit_ctrl_get_prop(rbx = CTRL*, eax = mode: 0=value/text, 1=checked, 2=index/selected)
emit_ctrl_get_prop:
    cmp eax, 1
    je .g_chk
    cmp eax, 2
    je .g_sel
    mov eax, [rbx + CTRL.kind]
    cmp eax, CTRL_CHK
    je .g_chk
    cmp eax, CTRL_RADIO
    je .g_chk
    cmp eax, CTRL_TOGGLE
    je .g_toggle
    cmp eax, CTRL_BAR
    je .g_bar
    cmp eax, CTRL_SLIDER
    je .g_slider
    cmp eax, CTRL_SCROLL
    je .g_scroll
    cmp eax, CTRL_LIST
    je .g_list
    cmp eax, CTRL_COMBO
    je .g_combo
    cmp eax, CTRL_TAB
    je .g_tab
    cmp eax, CTRL_SPIN
    je .g_spin
    cmp eax, CTRL_DATE
    je .g_date
    cmp eax, CTRL_CAL
    je .g_cal
    cmp eax, CTRL_TREE
    je .g_tree
    cmp eax, CTRL_LVIEW
    je .g_lview
    cmp eax, CTRL_HOTKEY
    je .g_hotkey
    cmp eax, CTRL_IP
    je .g_ip
    cmp eax, CTRL_SPLITTER
    je .g_splitter
    ; Text controls
    mov cl, REG_RCX
    movsxd rdx, dword [rbx + CTRL.index]
    call emit_mov_reg_imm64
    mov rcx, RT_GET_TEXT
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    ret
.g_sel:
    mov eax, [rbx + CTRL.kind]
    cmp eax, CTRL_COMBO
    je .g_combo
    cmp eax, CTRL_TAB
    je .g_tab
    cmp eax, CTRL_LVIEW
    je .g_lview
    cmp eax, CTRL_TREE
    je .g_tree
    jmp .g_list
.g_chk:
    cmp dword [rbx + CTRL.kind], CTRL_TOGGLE
    je .g_toggle
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x00F0
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov dword [last_expr_type], VAL_INT
    ret
.g_toggle:
    mov cl, REG_RDX
    mov eax, [rbx + CTRL.index]
    shl eax, 4
    add eax, G_SPLIT_INFO
    mov edx, eax
    call emit_lea_data
    mov al, 0x48
    call emit_b
    mov ax, 0x0263              ; movsxd rax, dword [rdx]
    call emit_w
    mov dword [last_expr_type], VAL_BOOL
    ret
.g_date:
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    xor edx, edx
    test dword [rbx + CTRL.style_flags], 0x80
    jz .gd_not_time
    mov edx, 2
.gd_not_time:
    call emit_mov_reg_imm32
    mov rcx, RT_DATE_GET
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    ret
.g_cal:
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov edx, 1
    call emit_mov_reg_imm32
    mov rcx, RT_DATE_GET
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    ret
.g_tree:
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov rcx, RT_TREE_GET_SEL
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    ret
.g_bar:
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x0408
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov dword [last_expr_type], VAL_INT
    ret
.g_splitter:
    mov cl, REG_RDX
    mov eax, [rbx + CTRL.index]
    shl eax, 4
    add eax, G_SPLIT_INFO
    mov edx, eax
    call emit_lea_data
    ; movsxd rax, dword [rdx] -> 48 63 02
    mov al, 0x48
    call emit_b
    mov ax, 0x0263
    call emit_w
    mov dword [last_expr_type], VAL_INT
    ret
.g_slider:
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x0400
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov dword [last_expr_type], VAL_INT
    ret
.g_scroll:
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 2
    call emit_mov_reg_imm64
    mov rcx, IMP_GetScrollPos
    call emit_call_iat
    mov dword [last_expr_type], VAL_INT
    ret
.g_spin:
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x0472
    call emit_mov_reg_imm64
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
    mov dword [last_expr_type], VAL_INT
    ret
.g_hotkey:
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x0402
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov dword [last_expr_type], VAL_INT
    ret
.g_ip:
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov rcx, RT_IP_GET
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    ret
.g_combo:
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x0147
    call emit_mov_reg_imm64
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
    mov dword [last_expr_type], VAL_INT
    ret
.g_tab:
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x130B
    call emit_mov_reg_imm64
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
    mov dword [last_expr_type], VAL_INT
    ret
.g_lview:
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x100C
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, -1
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov rdx, 2
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    lea rsi, [blob_sxd_eax]
    mov rcx, blob_sxd_eax_end - blob_sxd_eax
    call emit_bytes
    mov dword [last_expr_type], VAL_INT
    ret
.g_list:
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x0188
    call emit_mov_reg_imm64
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
    mov dword [last_expr_type], VAL_INT
    ret

; emit_ctrl_set_val(ecx = ctrl_idx, edx = ctrl_kind) — target RAX holds value, [last_expr_type] set
emit_ctrl_set_val:
    push r12
    push r13
    mov r12d, ecx               ; idx
    mov r13d, edx               ; kind
    cmp r13d, CTRL_BAR
    je .s_bar
    cmp r13d, CTRL_CHK
    je .s_chk
    cmp r13d, CTRL_RADIO
    je .s_chk
    cmp r13d, CTRL_TOGGLE
    je .s_toggle
    cmp r13d, CTRL_SLIDER
    je .s_slider
    cmp r13d, CTRL_SCROLL
    je .s_scroll
    cmp r13d, CTRL_COMBO
    je .s_combo
    cmp r13d, CTRL_LIST
    je .s_list
    cmp r13d, CTRL_TAB
    je .s_tab
    cmp r13d, CTRL_SPIN
    je .s_spin
    cmp r13d, CTRL_DATE
    je .s_date
    cmp r13d, CTRL_CAL
    je .s_cal
    cmp r13d, CTRL_HOTKEY
    je .s_hotkey
    cmp r13d, CTRL_IP
    je .s_ip
    cmp r13d, CTRL_SPLITTER
    je .s_splitter
    ; Text control (lbl, btn, in, pass, memo, box, status, link, richedit, cmdlink, splitbtn)
    call ensure_str
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    movsxd rdx, r12d
    call emit_mov_reg_imm64
    mov rcx, RT_SET_TEXT
    call emit_call_rt
    jmp .s_done
.s_bar:
    call ensure_int
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x0402
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    jmp .s_done
.s_chk:
    call ensure_int
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x00F1
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    jmp .s_done
.s_slider:
    call ensure_int
    mov cl, REG_R9
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x0405
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    jmp .s_done
.s_scroll:
    call ensure_int
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 2
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, IMP_SetScrollPos
    call emit_call_iat
    jmp .s_done
.s_combo:
    call ensure_int
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x014E
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    jmp .s_done
.s_list:
    call ensure_int
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x0186
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    jmp .s_done
.s_tab:
    call ensure_int
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x130C
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    cmp dword [has_tab_panels], 0
    je .s_done
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_imm32
    mov rcx, RT_TAB_SYNC_PANELS
    call emit_call_rt
    jmp .s_done
.s_splitter:
    call ensure_int
    mov cl, REG_RDX
    mov eax, r12d
    shl eax, 4
    add eax, G_SPLIT_INFO
    mov edx, eax
    call emit_lea_data
    mov ax, 0x0289              ; mov dword [rdx], eax
    call emit_w
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_imm32
    mov rcx, RT_SPLIT_APPLY
    call emit_call_rt
    jmp .s_done
.s_toggle:
    call ensure_int
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_setcc_rax
    mov cl, REG_RDX
    mov eax, r12d
    shl eax, 4
    add eax, G_SPLIT_INFO
    mov edx, eax
    call emit_lea_data
    mov ax, 0x0289              ; mov dword [rdx], eax
    call emit_w
    mov cl, REG_RCX
    mov edx, r12d
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 1
    call emit_mov_reg_imm32
    mov rcx, IMP_InvalidateRect
    call emit_call_iat
    jmp .s_done
.s_date:
    call ensure_str
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_load_ctrl_hwnd
    ; Check if CTRL.style_flags bit 7 (time picker)
    movsxd rax, r12d
    imul rax, rax, CTRL_SIZE
    add rax, [ctrl_table]
    mov cl, REG_R8
    xor edx, edx
    test dword [rax + CTRL.style_flags], 0x80
    jz .sd_mode
    mov edx, 2
.sd_mode:
    call emit_mov_reg_imm32
    mov rcx, RT_DATE_SET
    call emit_call_rt
    jmp .s_done
.s_cal:
    call ensure_str
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_load_ctrl_hwnd
    mov cl, REG_R8
    mov edx, 1
    call emit_mov_reg_imm32
    mov rcx, RT_DATE_SET
    call emit_call_rt
    jmp .s_done
.s_spin:
    call ensure_int
    mov cl, REG_R9
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x0471
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    jmp .s_done
.s_hotkey:
    call ensure_int
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x0401
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    jmp .s_done
.s_ip:
    call ensure_str
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_load_ctrl_hwnd
    mov rcx, RT_IP_SET
    call emit_call_rt
.s_done:
    pop r13
    pop r12
    ret

; emit_ctrl_add_str(ecx = ctrl_idx, edx = ctrl_kind) — target RAX holds str ptr
emit_ctrl_add_str:
    push r12
    push r13
    mov r12d, ecx
    mov r13d, edx
    call ensure_str
    cmp r13d, CTRL_COMBO
    je .a_combo
    cmp r13d, CTRL_TAB
    je .a_tab
    cmp r13d, CTRL_TREE
    je .a_tree
    cmp r13d, CTRL_LVIEW
    je .a_lview
    ; LISTBOX (UTF-8 -> UTF-16LE via SendMessageW!)
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_R9
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x0180
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    jmp .a_done
.a_combo:
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_R9
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x0143
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    jmp .a_done
.a_tab:
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_load_ctrl_hwnd
    mov rcx, RT_TAB_ADD
    call emit_call_rt
    jmp .a_done
.a_tree:
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_load_ctrl_hwnd
    mov rcx, RT_TREE_ADD
    call emit_call_rt
    jmp .a_done
.a_lview:
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_load_ctrl_hwnd
    mov rcx, RT_LVIEW_ADD
    call emit_call_rt
.a_done:
    pop r13
    pop r12
    ret

; ----------------------------------------------------------------------------
; JS Expression Parser (Result in target RAX, type in [last_expr_type])
; ----------------------------------------------------------------------------
parse_expr:
    jmp parse_nullish

; Null-coalescing: lhs ?? rhs (unwraps T? safely to non-nullable T!)
parse_nullish:
    push r12
    push r14
    call parse_lor
.loop:
    call peek_type
    cmp eax, TOK_QQ
    jne .done
    mov r14d, [last_expr_type]
    call advance_tok
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    call parse_lor
    mov rcx, r12
    call patch_rel32_here
    cmp r14d, VAL_NULL
    je .keep_rhs_t
    mov [last_expr_type], r14d
.keep_rhs_t:
    mov dword [last_expr_nullable], 0
    mov dword [last_expr_is_const], 0
    jmp .loop
.done:
    pop r14
    pop r12
    ret

parse_lor:
    push r12
    call parse_land
.loop:
    call peek_type
    cmp eax, TOK_LOR
    jne .done
    call advance_tok
    call ensure_int
    call emit_save_rax_temp
    mov r12d, eax
    call parse_land
    call ensure_int
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    lea rsi, [blob_lor]
    mov rcx, blob_lor_end - blob_lor
    call emit_bytes
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_is_const], 0
    jmp .loop
.done:
    pop r12
    ret

parse_land:
    push r12
    call parse_bitor
.loop:
    call peek_type
    cmp eax, TOK_LAND
    jne .done
    call advance_tok
    call ensure_int
    call emit_save_rax_temp
    mov r12d, eax
    call parse_bitor
    call ensure_int
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    lea rsi, [blob_land]
    mov rcx, blob_land_end - blob_land
    call emit_bytes
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_is_const], 0
    jmp .loop
.done:
    pop r12
    ret

parse_bitor:
    push r12
    call parse_bitxor
.loop:
    call peek_type
    cmp eax, TOK_OR
    jne .done
    call advance_tok
    call ensure_int
    call emit_save_rax_temp
    mov r12d, eax
    call parse_bitxor
    call ensure_int
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    lea rsi, [blob_bitor]
    mov rcx, blob_bitor_end - blob_bitor
    call emit_bytes
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_is_const], 0
    jmp .loop
.done:
    pop r12
    ret

parse_bitxor:
    push r12
    call parse_bitand
.loop:
    call peek_type
    cmp eax, TOK_XOR
    jne .done
    call advance_tok
    call ensure_int
    call emit_save_rax_temp
    mov r12d, eax
    call parse_bitand
    call ensure_int
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    lea rsi, [blob_bitxor]
    mov rcx, blob_bitxor_end - blob_bitxor
    call emit_bytes
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_is_const], 0
    jmp .loop
.done:
    pop r12
    ret

parse_bitand:
    push r12
    call parse_eq
.loop:
    call peek_type
    cmp eax, TOK_AND
    jne .done
    call advance_tok
    call ensure_int
    call emit_save_rax_temp
    mov r12d, eax
    call parse_eq
    call ensure_int
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    lea rsi, [blob_bitand]
    mov rcx, blob_bitand_end - blob_bitand
    call emit_bytes
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_is_const], 0
    jmp .loop
.done:
    pop r12
    ret

parse_eq:
    push r12
    push r13
    push r14
    call parse_rel
.loop:
    call peek_type
    cmp eax, TOK_EQ
    je .op
    cmp eax, TOK_NE
    jne .done
.op:
    mov r13d, eax
    mov r14d, [last_expr_type]
    call advance_tok
    call emit_save_rax_temp
    mov r12d, eax
    call parse_rel
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    ; If either side is null, compare raw 64-bit pointers/values directly (never dereference null!)
    cmp r14d, VAL_NULL
    je .raw_eq
    cmp dword [last_expr_type], VAL_NULL
    je .raw_eq
    cmp r14d, VAL_STR
    je .str_cmp
    cmp dword [last_expr_type], VAL_STR
    je .str_cmp_lhs_int
    cmp r14d, VAL_FLOAT
    je .flt_eq
    cmp dword [last_expr_type], VAL_FLOAT
    je .flt_eq
.raw_eq:
    call emit_cmp_rcx_rax
    mov cl, CC_E
    cmp r13d, TOK_EQ
    je .setcc
    mov cl, CC_NE
.setcc:
    call emit_setcc_rax
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    mov dword [last_expr_is_const], 0
    jmp .loop
.flt_eq:
    mov ecx, r14d
    mov edx, [last_expr_type]
    call emit_sse2_load_pair
    ; ucomisd xmm0, xmm1 -> 66 0F 2E C1
    mov eax, 0xC12E0F66
    call emit_d
    mov cl, CC_E
    cmp r13d, TOK_EQ
    je .setcc
    mov cl, CC_NE
    jmp .setcc
.str_cmp_lhs_int:
    call emit_save_rax_temp
    mov r12d, eax
    mov rcx, RT_ITOA
    cmp r14d, VAL_FLOAT
    jne .scli_go
    mov rcx, RT_FTOA
.scli_go:
    call emit_call_rt
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    jmp .do_str_eq
.str_cmp:
    cmp dword [last_expr_type], VAL_STR
    je .both_str
    call push_temp
    mov r12d, eax
    mov ecx, eax
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_ITOA
    cmp dword [last_expr_type], VAL_FLOAT
    jne .scr_go
    mov rcx, RT_FTOA
.scr_go:
    call emit_call_rt
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    jmp .do_str_eq
.both_str:
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
.do_str_eq:
    mov rcx, RT_STR_EQ
    call emit_call_rt
    cmp r13d, TOK_NE
    jne .str_eq_done
    lea rsi, [blob_xor1]
    mov rcx, blob_xor1_end - blob_xor1
    call emit_bytes
.str_eq_done:
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    mov dword [last_expr_is_const], 0
    jmp .loop
.done:
    pop r14
    pop r13
    pop r12
    ret

parse_rel:
    push r12
    push r13
    push r14
    call parse_add
.loop:
    call peek_type
    cmp eax, TOK_LT
    je .op
    cmp eax, TOK_LE
    je .op
    cmp eax, TOK_GT
    je .op
    cmp eax, TOK_GE
    jne .done
.op:
    mov r13d, eax
    mov r14d, [last_expr_type]
    call advance_tok
    cmp r14d, VAL_FLOAT
    je .rel_lhs_ok
    call ensure_int
    mov r14d, VAL_INT
.rel_lhs_ok:
    call emit_save_rax_temp
    mov r12d, eax
    call parse_add
    cmp dword [last_expr_type], VAL_FLOAT
    je .rel_rhs_ok
    call ensure_int
.rel_rhs_ok:
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    cmp r14d, VAL_FLOAT
    je .flt_rel
    cmp dword [last_expr_type], VAL_FLOAT
    je .flt_rel
    call emit_cmp_rcx_rax
    cmp r13d, TOK_LT
    je .cc_l
    cmp r13d, TOK_LE
    je .cc_le
    cmp r13d, TOK_GT
    je .cc_g
    mov cl, CC_GE
    jmp .emit_cc
.cc_l:  mov cl, CC_L
        jmp .emit_cc
.cc_le: mov cl, CC_LE
        jmp .emit_cc
.cc_g:  mov cl, CC_G
.emit_cc:
    call emit_setcc_rax
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_is_const], 0
    jmp .loop
.flt_rel:
    mov ecx, r14d
    mov edx, [last_expr_type]
    call emit_sse2_load_pair
    ; ucomisd xmm0, xmm1 -> 66 0F 2E C1
    mov eax, 0xC12E0F66
    call emit_d
    cmp r13d, TOK_LT
    je .fcc_b
    cmp r13d, TOK_LE
    je .fcc_be
    cmp r13d, TOK_GT
    je .fcc_a
    mov cl, CC_AE
    jmp .emit_cc
.fcc_b:  mov cl, CC_B
         jmp .emit_cc
.fcc_be: mov cl, CC_BE
         jmp .emit_cc
.fcc_a:  mov cl, CC_A
         jmp .emit_cc
.done:
    pop r14
    pop r13
    pop r12
    ret

parse_add:
    push r12
    push r13
    push r14
    push r15
    call parse_mul
.loop:
    call peek_type
    cmp eax, TOK_PLUS
    je .do_plus
    cmp eax, TOK_MINUS
    je .do_minus
    jmp .done
.do_plus:
    mov r14d, [last_expr_type]
    call advance_tok
    ; Save constant-folding / strength-reduction state before temp spill
    push qword [text_len]               ; [rsp+24] = lhs_end
    push qword [last_expr_cstart]       ; [rsp+16] = lhs_cstart
    push qword [last_expr_cval]         ; [rsp+8]  = lhs_cval
    mov eax, [last_expr_is_const]
    push rax                            ; [rsp+0]  = lhs_is_const
    call emit_save_rax_temp
    mov r12d, eax
    call parse_mul
    cmp r14d, VAL_STR
    je .concat_pop
    cmp dword [last_expr_type], VAL_STR
    je .concat_lhs_int_pop
    cmp r14d, VAL_FLOAT
    je .add_no_opt
    cmp dword [last_expr_type], VAL_FLOAT
    je .add_no_opt
    cmp dword [last_expr_is_const], 1
    jne .add_no_opt
    ; RHS is an integer constant! Check constant fold vs immediate/identity add
    cmp qword [rsp + 0], 1
    jne .add_strength
    ; Both LHS & RHS are compile-time int constants -> fold completely!
    mov rax, [rsp + 8]
    add rax, [last_expr_cval]
    mov rdx, rax
    call pop_temp
    mov rax, [rsp + 16]                 ; lhs_cstart
    mov [text_len], rax
    mov qword [peep_rbp_end], -1
    mov [last_expr_cstart], rax
    mov [last_expr_cval], rdx
    mov dword [last_expr_is_const], 1
    mov cl, REG_RAX
    call emit_mov_reg_imm64
    inc dword [opt_folds_count]
    add rsp, 32
    mov dword [last_expr_type], VAL_INT
    jmp .loop
.add_strength:
    mov rax, [last_expr_cval]
    test rax, rax
    jnz .add_chk_imm32
    ; x + 0 -> identity (rewind to lhs_end, emit 0 bytes!)
    call pop_temp
    mov rax, [rsp + 24]
    mov [text_len], rax
    mov qword [peep_rbp_end], -1
    mov dword [last_expr_is_const], 0
    inc dword [opt_strength_count]
    add rsp, 32
    mov dword [last_expr_type], VAL_INT
    jmp .loop
.add_chk_imm32:
    movsxd rdx, eax
    cmp rdx, rax
    jne .add_no_opt
    ; x + imm32 -> rewind to lhs_end, emit `add rax, imm32` (48 05 imm32, no stack spill!)
    push rax
    call pop_temp
    mov rax, [rsp + 32]                 ; lhs_end (+8 for pushed rax)
    mov [text_len], rax
    mov qword [peep_rbp_end], -1
    mov ax, 0x0548                      ; add rax, imm32
    call emit_w
    pop rax
    call emit_d
    mov dword [last_expr_is_const], 0
    inc dword [opt_strength_count]
    add rsp, 32
    mov dword [last_expr_type], VAL_INT
    jmp .loop
.add_no_opt:
    add rsp, 32
    mov dword [last_expr_is_const], 0
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    cmp r14d, VAL_FLOAT
    je .flt_add
    cmp dword [last_expr_type], VAL_FLOAT
    je .flt_add
    lea rsi, [blob_add]
    mov rcx, blob_add_end - blob_add
    call emit_bytes
    mov dword [last_expr_type], VAL_INT
    jmp .loop
.concat_pop:
    add rsp, 32
    mov dword [last_expr_is_const], 0
    jmp .concat
.concat_lhs_int_pop:
    add rsp, 32
    mov dword [last_expr_is_const], 0
    jmp .concat_lhs_int
.flt_add:
    mov ecx, r14d
    mov edx, [last_expr_type]
    call emit_sse2_load_pair
    ; addsd xmm0, xmm1 -> F2 0F 58 C1
    mov eax, 0xC1580FF2
    call emit_d
    call emit_xmm0_to_rax
    mov dword [last_expr_type], VAL_FLOAT
    jmp .loop
.concat_lhs_int:
    call emit_save_rax_temp
    mov r13d, eax
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    mov rcx, RT_ITOA
    cmp r14d, VAL_FLOAT
    jne .cli_go
    mov rcx, RT_FTOA
.cli_go:
    call emit_call_rt
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, r13d
    call emit_mov_reg_rbp
    call pop_temp
    call pop_temp
    mov rcx, RT_STRCAT
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    jmp .loop
.concat:
    cmp dword [last_expr_type], VAL_STR
    je .concat_both_str
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_ITOA
    cmp dword [last_expr_type], VAL_FLOAT
    jne .cr_go
    mov rcx, RT_FTOA
.cr_go:
    call emit_call_rt
.concat_both_str:
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_STRCAT
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    jmp .loop
.do_minus:
    call peek_tok
    mov r14d, [rax + TOK.src_off]
    mov r15d, [last_expr_type]
    call advance_tok
    cmp dword [last_expr_nullable], 0
    je .sub_nn1
    mov edx, r14d
    mov ecx, 1
    call emit_err_null_deref
.sub_nn1:
    cmp r15d, VAL_STR
    jne .sub_lhs_ok
    mov edx, r14d
    call emit_err_type_arith
.sub_lhs_ok:
    cmp r15d, VAL_FLOAT
    je .sub_lhs_f
    call ensure_int
    mov r15d, VAL_INT
.sub_lhs_f:
    push qword [text_len]               ; [rsp+24] = lhs_end
    push qword [last_expr_cstart]       ; [rsp+16] = lhs_cstart
    push qword [last_expr_cval]         ; [rsp+8]  = lhs_cval
    mov eax, [last_expr_is_const]
    push rax                            ; [rsp+0]  = lhs_is_const
    call emit_save_rax_temp
    mov r12d, eax
    call parse_mul
    cmp dword [last_expr_nullable], 0
    je .sub_nn2
    mov edx, r14d
    mov ecx, 1
    call emit_err_null_deref
.sub_nn2:
    cmp dword [last_expr_type], VAL_STR
    jne .sub_rhs_ok
    mov edx, r14d
    call emit_err_type_arith
.sub_rhs_ok:
    cmp dword [last_expr_type], VAL_FLOAT
    je .sub_rhs_f
    call ensure_int
.sub_rhs_f:
    cmp r15d, VAL_FLOAT
    je .sub_no_opt
    cmp dword [last_expr_type], VAL_FLOAT
    je .sub_no_opt
    cmp dword [last_expr_is_const], 1
    jne .sub_no_opt
    cmp qword [rsp + 0], 1
    jne .sub_strength
    ; Constant fold: lhs - rhs
    mov rax, [rsp + 8]
    sub rax, [last_expr_cval]
    mov rdx, rax
    call pop_temp
    mov rax, [rsp + 16]
    mov [text_len], rax
    mov qword [peep_rbp_end], -1
    mov [last_expr_cstart], rax
    mov [last_expr_cval], rdx
    mov dword [last_expr_is_const], 1
    mov cl, REG_RAX
    call emit_mov_reg_imm64
    inc dword [opt_folds_count]
    add rsp, 32
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .loop
.sub_strength:
    mov rax, [last_expr_cval]
    test rax, rax
    jnz .sub_chk_imm32
    ; x - 0 -> identity
    call pop_temp
    mov rax, [rsp + 24]
    mov [text_len], rax
    mov qword [peep_rbp_end], -1
    mov dword [last_expr_is_const], 0
    inc dword [opt_strength_count]
    add rsp, 32
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .loop
.sub_chk_imm32:
    movsxd rdx, eax
    cmp rdx, rax
    jne .sub_no_opt
    ; x - imm32 -> `sub rax, imm32` (48 2D imm32)
    push rax
    call pop_temp
    mov rax, [rsp + 32]
    mov [text_len], rax
    mov qword [peep_rbp_end], -1
    mov ax, 0x2D48
    call emit_w
    pop rax
    call emit_d
    mov dword [last_expr_is_const], 0
    inc dword [opt_strength_count]
    add rsp, 32
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .loop
.sub_no_opt:
    add rsp, 32
    mov dword [last_expr_is_const], 0
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    cmp r15d, VAL_FLOAT
    je .flt_sub
    cmp dword [last_expr_type], VAL_FLOAT
    je .flt_sub
    lea rsi, [blob_sub]
    mov rcx, blob_sub_end - blob_sub
    call emit_bytes
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .loop
.flt_sub:
    mov ecx, r15d
    mov edx, [last_expr_type]
    call emit_sse2_load_pair
    ; subsd xmm0, xmm1 -> F2 0F 5C C1
    mov eax, 0xC15C0FF2
    call emit_d
    call emit_xmm0_to_rax
    mov dword [last_expr_type], VAL_FLOAT
    mov dword [last_expr_nullable], 0
    jmp .loop
.done:
    pop r15
    pop r14
    pop r13
    pop r12
    ret

parse_mul:
    push r12
    push r13
    push r14
    push r15
    call parse_unary
.loop:
    call peek_tok
    cmp edx, TOK_STAR
    je .op
    cmp edx, TOK_SLASH
    je .op
    cmp edx, TOK_PERCENT
    jne .done
.op:
    mov r13d, edx
    mov r14d, [rax + TOK.src_off]
    mov r15d, [last_expr_type]
    call advance_tok
    cmp dword [last_expr_nullable], 0
    je .mul_nn1
    mov edx, r14d
    mov ecx, 1
    call emit_err_null_deref
.mul_nn1:
    cmp r15d, VAL_STR
    jne .mul_lhs_ok
    mov edx, r14d
    call emit_err_type_arith
.mul_lhs_ok:
    cmp r15d, VAL_FLOAT
    je .mul_lhs_f
    call ensure_int
    mov r15d, VAL_INT
.mul_lhs_f:
    push qword [text_len]               ; [rsp+24] = lhs_end
    push qword [last_expr_cstart]       ; [rsp+16] = lhs_cstart
    push qword [last_expr_cval]         ; [rsp+8]  = lhs_cval
    mov eax, [last_expr_is_const]
    push rax                            ; [rsp+0]  = lhs_is_const
    call emit_save_rax_temp
    mov r12d, eax
    ; Compile-time check E0309: division or modulo by literal 0!
    cmp r13d, TOK_STAR
    je .mul_parse_rhs
    call peek_tok
    cmp edx, TOK_INT
    jne .mul_parse_rhs
    cmp qword [rax + TOK.ival], 0
    jne .mul_parse_rhs
    push rax
    call diag_reset_req
    pop rax
    mov dword [diag_req_sev], 1
    lea rcx, [ec_E0309]
    mov [diag_req_code], rcx
    lea rcx, [em_div_zero]
    mov [diag_req_msg], rcx
    mov ecx, [rax + TOK.src_off]
    mov [diag_req_off], ecx
    mov ecx, [rax + TOK.span]
    mov [diag_req_span], ecx
    lea rcx, [el_div_zero]
    mov [diag_req_label], rcx
    lea rcx, [eh_div_zero]
    mov [diag_req_help], rcx
    call diag_emit
.mul_parse_rhs:
    call parse_unary
    cmp dword [last_expr_nullable], 0
    je .mul_nn2
    mov edx, r14d
    mov ecx, 1
    call emit_err_null_deref
.mul_nn2:
    cmp dword [last_expr_type], VAL_STR
    jne .mul_rhs_ok
    mov edx, r14d
    call emit_err_type_arith
.mul_rhs_ok:
    cmp dword [last_expr_type], VAL_FLOAT
    je .mul_rhs_f
    call ensure_int
.mul_rhs_f:
    cmp r15d, VAL_FLOAT
    je .mul_no_opt
    cmp dword [last_expr_type], VAL_FLOAT
    je .mul_no_opt
    cmp dword [last_expr_is_const], 1
    jne .mul_no_opt
    cmp qword [rsp + 0], 1
    jne .mul_strength
    ; Both LHS & RHS are compile-time int constants -> fold *, /, %!
    mov rax, [rsp + 8]
    mov rcx, [last_expr_cval]
    cmp r13d, TOK_STAR
    je .mcf_mul
    test rcx, rcx
    jz .mcf_zero
    cqo
    idiv rcx
    cmp r13d, TOK_PERCENT
    jne .mcf_emit
    mov rax, rdx
    jmp .mcf_emit
.mcf_zero:
    xor eax, eax
    jmp .mcf_emit
.mcf_mul:
    imul rax, rcx
.mcf_emit:
    mov rdx, rax
    call pop_temp
    mov rax, [rsp + 16]                 ; lhs_cstart
    mov [text_len], rax
    mov qword [peep_rbp_end], -1
    mov [last_expr_cstart], rax
    mov [last_expr_cval], rdx
    mov dword [last_expr_is_const], 1
    mov cl, REG_RAX
    call emit_mov_reg_imm64
    inc dword [opt_folds_count]
    add rsp, 32
    mov dword [last_expr_type], VAL_INT
    jmp .loop
.mul_strength:
    cmp r13d, TOK_STAR
    jne .mul_no_opt
    mov rax, [last_expr_cval]
    cmp rax, 1
    je .ms_id
    test rax, rax
    jz .ms_zero
    ; Check power-of-2 multiplier in {2, 4, 8, 16, 32, 64} -> shl rax, k
    xor ecx, ecx
    cmp rax, 2
    je .ms_sh1
    cmp rax, 4
    je .ms_sh2
    cmp rax, 8
    je .ms_sh3
    cmp rax, 16
    je .ms_sh4
    cmp rax, 32
    je .ms_sh5
    cmp rax, 64
    jne .mul_no_opt
    mov cl, 6
    jmp .ms_shl
.ms_sh1: mov cl, 1
         jmp .ms_shl
.ms_sh2: mov cl, 2
         jmp .ms_shl
.ms_sh3: mov cl, 3
         jmp .ms_shl
.ms_sh4: mov cl, 4
         jmp .ms_shl
.ms_sh5: mov cl, 5
.ms_shl:
    push rcx
    call pop_temp
    mov rax, [rsp + 32]                 ; lhs_end
    mov [text_len], rax
    mov qword [peep_rbp_end], -1
    mov al, 0x48
    call emit_b
    mov ax, 0xE0C1                      ; shl rax, imm8
    call emit_w
    pop rax
    call emit_b
    mov dword [last_expr_is_const], 0
    inc dword [opt_strength_count]
    add rsp, 32
    mov dword [last_expr_type], VAL_INT
    jmp .loop
.ms_id:
    call pop_temp
    mov rax, [rsp + 24]
    mov [text_len], rax
    mov qword [peep_rbp_end], -1
    mov dword [last_expr_is_const], 0
    inc dword [opt_strength_count]
    add rsp, 32
    mov dword [last_expr_type], VAL_INT
    jmp .loop
.ms_zero:
    call pop_temp
    mov rax, [rsp + 24]
    mov [text_len], rax
    mov qword [peep_rbp_end], -1
    mov ax, 0xC031                      ; xor eax, eax
    call emit_w
    mov dword [last_expr_is_const], 0
    inc dword [opt_strength_count]
    add rsp, 32
    mov dword [last_expr_type], VAL_INT
    jmp .loop
.mul_no_opt:
    add rsp, 32
    mov dword [last_expr_is_const], 0
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    cmp r13d, TOK_PERCENT
    je .do_mod
    cmp r15d, VAL_FLOAT
    je .flt_muldiv
    cmp dword [last_expr_type], VAL_FLOAT
    je .flt_muldiv
    cmp r13d, TOK_STAR
    je .do_mul
    lea rsi, [blob_div]
    mov rcx, blob_div_end - blob_div
    call emit_bytes
    jmp .next
.do_mod:
    lea rsi, [blob_mod]
    mov rcx, blob_mod_end - blob_mod
    call emit_bytes
    jmp .next
.do_mul:
    lea rsi, [blob_mul]
    mov rcx, blob_mul_end - blob_mul
    call emit_bytes
.next:
    mov dword [last_expr_type], VAL_INT
    jmp .loop
.flt_muldiv:
    mov ecx, r15d
    mov edx, [last_expr_type]
    call emit_sse2_load_pair
    cmp r13d, TOK_STAR
    je .f_mul
    ; divsd xmm0, xmm1 -> F2 0F 5E C1
    mov eax, 0xC15E0FF2
    call emit_d
    jmp .f_md_fin
.f_mul:
    ; mulsd xmm0, xmm1 -> F2 0F 59 C1
    mov eax, 0xC1590FF2
    call emit_d
.f_md_fin:
    call emit_xmm0_to_rax
    mov dword [last_expr_type], VAL_FLOAT
    jmp .loop
.done:
    pop r15
    pop r14
    pop r13
    pop r12
    ret

parse_unary:
    call peek_type
    cmp eax, TOK_MINUS
    je .neg
    cmp eax, TOK_BANG
    je .not
    jmp parse_postfix
.neg:
    call advance_tok
    call parse_unary
    cmp dword [last_expr_type], VAL_FLOAT
    je .neg_float
    call ensure_int
    cmp dword [last_expr_is_const], 1
    jne .neg_rt
    mov rax, [last_expr_cstart]
    mov [text_len], rax
    mov qword [peep_rbp_end], -1
    neg qword [last_expr_cval]
    mov rdx, [last_expr_cval]
    mov cl, REG_RAX
    call emit_mov_reg_imm64
    inc dword [opt_folds_count]
    mov dword [last_expr_type], VAL_INT
    ret
.neg_rt:
    lea rsi, [blob_neg]
    mov rcx, blob_neg_end - blob_neg
    call emit_bytes
    mov dword [last_expr_type], VAL_INT
    ret
.neg_float:
    mov dword [last_expr_is_const], 0
    ; Flip IEEE-754 sign bit (bit 63)
    mov cl, REG_RCX
    mov rdx, 0x8000000000000000
    call emit_mov_reg_imm64
    mov al, 0x48
    call emit_b
    mov ax, 0xC831              ; xor rax, rcx
    call emit_w
    mov dword [last_expr_type], VAL_FLOAT
    ret
.not:
    call advance_tok
    call parse_unary
    call ensure_int
    cmp dword [last_expr_is_const], 1
    jne .not_rt
    mov rax, [last_expr_cstart]
    mov [text_len], rax
    mov qword [peep_rbp_end], -1
    xor edx, edx
    cmp qword [last_expr_cval], 0
    sete dl
    mov [last_expr_cval], rdx
    mov cl, REG_RAX
    call emit_mov_reg_imm64
    inc dword [opt_folds_count]
    mov dword [last_expr_type], VAL_INT
    ret
.not_rt:
    lea rsi, [blob_not]
    mov rcx, blob_not_end - blob_not
    call emit_bytes
    mov dword [last_expr_type], VAL_INT
    ret

; Postfix indexing [i] and properties/methods (.length, .size, .push, .pop, .get, .set, .has, .delete, .clear)
parse_postfix:
    push rbx
    push r12
    push r13
    push r14
    push r15
    call parse_primary
.pf_lp:
    call peek_tok
    cmp edx, TOK_LBRACK
    je .pf_index
    cmp edx, TOK_DOT
    jne .pf_done

    ; Member access on expr: reject nullable dereference at compile time (E0316)!
    mov r15d, [rax + TOK.src_off]
    cmp dword [last_expr_nullable], 0
    je .pf_dot_ok
    mov edx, r15d
    mov ecx, 1
    call emit_err_null_deref
.pf_dot_ok:
    mov dword [last_expr_is_const], 0
    call advance_tok
    call peek_tok
    cmp edx, TOK_IDENT
    jne .pf_syn
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ; Dispatch by receiver type: VAL_STRUCT, VAL_ARRAY, VAL_MAP, or string
    cmp dword [last_expr_type], VAL_STRUCT
    je .pf_struct
    cmp dword [last_expr_type], VAL_ARRAY
    je .pf_arr
    cmp dword [last_expr_type], VAL_MAP
    je .pf_map

    ; String properties & stdlib methods
    ident_is r12, r13, js_length
    jnz .pfs_len
    ident_is r12, r13, js_trim
    jnz .pfs_trim
    ident_is r12, r13, js_toLowerCase
    jnz .pfs_lower
    ident_is r12, r13, js_toLower
    jnz .pfs_lower
    ident_is r12, r13, js_toUpperCase
    jnz .pfs_upper
    ident_is r12, r13, js_toUpper
    jnz .pfs_upper
    ident_is r12, r13, js_contains
    jnz .pfs_contains
    ident_is r12, r13, js_startsWith
    jnz .pfs_starts
    ident_is r12, r13, js_endsWith
    jnz .pfs_ends
    ident_is r12, r13, js_indexOf
    jnz .pfs_indexof
    ident_is r12, r13, js_slice
    jnz .pfs_slice
    ident_is r12, r13, js_replace
    jnz .pfs_replace
    ident_is r12, r13, js_split
    jnz .pfs_split
    jmp .pf_bad_mem

.pfs_len:
    call ensure_str
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_lstrlenA
    call emit_call_iat
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

.pfs_trim:
    call ensure_str
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_STR_TRIM
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

.pfs_lower:
    call ensure_str
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_STR_LOWER
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

.pfs_upper:
    call ensure_str
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_STR_UPPER
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

.pfs_contains:
    call ensure_str
    mov ecx, TOK_LPAREN
    call expect_tok
    call emit_save_rax_temp
    mov r12d, eax
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_STR_CONTAINS
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

.pfs_starts:
    call ensure_str
    mov ecx, TOK_LPAREN
    call expect_tok
    call emit_save_rax_temp
    mov r12d, eax
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_STR_STARTS
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

.pfs_ends:
    call ensure_str
    mov ecx, TOK_LPAREN
    call expect_tok
    call emit_save_rax_temp
    mov r12d, eax
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_STR_ENDS
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

.pfs_indexof:
    call ensure_str
    mov ecx, TOK_LPAREN
    call expect_tok
    call emit_save_rax_temp
    mov r12d, eax
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_STR_INDEXOF
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

.pfs_slice:
    call ensure_str
    mov ecx, TOK_LPAREN
    call expect_tok
    call emit_save_rax_temp
    mov r12d, eax               ; str
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    mov r13d, eax               ; start
    call peek_type
    cmp eax, TOK_COMMA
    jne .pfs_slice_1arg
    call advance_tok
    call parse_expr
    call ensure_int
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    jmp .pfs_slice_go
.pfs_slice_1arg:
    mov cl, REG_R8
    mov rdx, 0x7FFFFFFF
    call emit_mov_reg_imm64
.pfs_slice_go:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov edx, r13d
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    call pop_temp
    mov rcx, RT_STR_SLICE
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

.pfs_replace:
    call ensure_str
    mov ecx, TOK_LPAREN
    call expect_tok
    call emit_save_rax_temp
    mov r12d, eax               ; str
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r13d, eax               ; old
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg       ; new
    mov cl, REG_RDX
    mov edx, r13d
    call emit_mov_reg_rbp       ; old
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp       ; str
    call pop_temp
    call pop_temp
    mov rcx, RT_STR_REPLACE
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

.pfs_split:
    call ensure_str
    mov ecx, TOK_LPAREN
    call expect_tok
    call emit_save_rax_temp
    mov r12d, eax
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_STR_SPLIT
    call emit_call_rt
    mov dword [last_expr_type], VAL_ARRAY
    mov dword [last_expr_elem_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

; --- Struct field read: expr.field (compile-time checked O(1) offset load!) ---
.pf_struct:
    mov ecx, [last_expr_elem_type]
    mov rsi, r12
    mov rdx, r13
    call find_struct_field
    test rax, rax
    jnz .pf_struct_ok
    mov ecx, [last_expr_elem_type]
    call emit_err_struct_field
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .pf_lp
.pf_struct_ok:
    mov rbx, rax                ; FIELD*
    ; mov rax, [rax + FIELD.offset] -> 48 8B 80 disp32
    mov al, 0x48
    call emit_b
    mov ax, 0x808B
    call emit_w
    mov eax, [rbx + FIELD.offset]
    call emit_d
    mov eax, [rbx + FIELD.vtype]
    mov [last_expr_type], eax
    mov eax, [rbx + FIELD.elem_type]
    mov [last_expr_elem_type], eax
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

; --- Array indexing: arr[idx] (propagates typed array element type T[] and Task[]!) ---
.pf_index:
    mov r15d, [rax + TOK.src_off]
    cmp dword [last_expr_nullable], 0
    je .pfi_nn
    mov edx, r15d
    mov ecx, 1
    call emit_err_null_deref
.pfi_nn:
    mov dword [last_expr_is_const], 0
    mov eax, [last_expr_elem_type]
    push rax                    ; preserve array element type across index expr
    mov eax, [last_expr_elem_sub]
    push rax                    ; preserve element struct_idx for Task[]
    call advance_tok            ; consume '['
    call emit_save_rax_temp
    mov r12d, eax               ; temp slot for array handle
    call parse_expr
    call ensure_int
    mov ecx, TOK_RBRACK
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_ARR_GET
    call emit_call_rt
    pop r8                      ; saved elem_sub (struct_idx if Task[])
    pop rdx                     ; saved elem_type
    cmp edx, VAL_ANY
    je .pfi_untyped
    mov [last_expr_type], edx
    cmp edx, VAL_STRUCT
    jne .pfi_chk_str
    mov [last_expr_elem_type], r8d
    mov dword [last_expr_elem_sub], VAL_ANY
    mov dword [last_expr_nullable], 0
    jmp .pf_lp
.pfi_chk_str:
    cmp edx, VAL_STR
    jne .pfi_done
    ; Guard empty/null string slot -> ""
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    pop rcx
    call patch_rel32_here
    jmp .pfi_done
.pfi_untyped:
    mov dword [last_expr_type], VAL_INT
.pfi_done:
    mov dword [last_expr_elem_type], VAL_ANY
    mov dword [last_expr_elem_sub], VAL_ANY
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

; --- Array members: .length, .push(v), .pop(), .clear() ---
.pf_arr:
    ident_is r12, r13, js_length
    jnz .pfa_len
    ident_is r12, r13, js_size
    jnz .pfa_len
    ident_is r12, r13, js_push
    jnz .pfa_push
    ident_is r12, r13, js_pop
    jnz .pfa_pop
    ident_is r12, r13, js_clear
    jnz .pfa_clear
    ident_is r12, r13, js_getStr
    jnz .pfa_get_str
    jmp .pf_bad_mem

.pfa_get_str:
    mov ecx, TOK_LPAREN
    call expect_tok
    call emit_save_rax_temp
    mov r12d, eax
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_ARR_GET
    call emit_call_rt
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    pop rcx
    call patch_rel32_here
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

.pfa_len:
    ; mov rax, [rax]  (len is at offset 0 of array/map header!)
    mov al, 0x48
    call emit_b
    mov al, 0x8B
    call emit_b
    mov al, 0x00
    call emit_b
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

.pfa_push:
    mov ecx, TOK_LPAREN
    call expect_tok
    call emit_save_rax_temp
    mov r12d, eax
    call parse_expr
    call get_cur_val_tag
    push rdx
    cmp dword [last_expr_type], VAL_STR
    jne .pfa_push_go
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_STR_DUP
    call emit_call_rt
.pfa_push_go:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    pop rdx
    mov cl, REG_R8
    call emit_mov_reg_imm64
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_ARR_PUSH
    call emit_call_rt
    call emit_sync_all_state
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

.pfa_pop:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_ARR_POP
    call emit_call_rt
    call emit_sync_all_state
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

.pfa_clear:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    ; mov qword [rax], 0  (48 C7 00 00 00 00 00)
    mov al, 0x48
    call emit_b
    mov al, 0xC7
    call emit_b
    mov al, 0x00
    call emit_b
    xor eax, eax
    call emit_d
    call emit_sync_all_state
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

; --- Map members: .size/.length, .set(k, v), .get(k), .has(k), .delete(k)/.remove(k), .clear() ---
.pf_map:
    ident_is r12, r13, js_size
    jnz .pfa_len
    ident_is r12, r13, js_length
    jnz .pfa_len
    ident_is r12, r13, js_set
    jnz .pfm_set
    ident_is r12, r13, js_get
    jnz .pfm_get
    ident_is r12, r13, js_has
    jnz .pfm_has
    ident_is r12, r13, js_delete
    jnz .pfm_del
    ident_is r12, r13, js_remove
    jnz .pfm_del
    ident_is r12, r13, js_clear
    jnz .pfa_clear
    jmp .pf_bad_mem

.pfm_set:
    mov ecx, TOK_LPAREN
    call expect_tok
    call emit_save_rax_temp
    mov r12d, eax               ; map
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r13d, eax               ; key
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    call get_cur_val_tag
    mov cl, REG_R9
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov edx, r13d
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    call pop_temp
    mov rcx, RT_MAP_SET
    call emit_call_rt
    call emit_sync_all_state
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

.pfm_get:
    mov ecx, TOK_LPAREN
    call expect_tok
    call emit_save_rax_temp
    mov r12d, eax
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_MAP_GET
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

.pfm_has:
    mov ecx, TOK_LPAREN
    call expect_tok
    call emit_save_rax_temp
    mov r12d, eax
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_MAP_HAS
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

.pfm_del:
    mov ecx, TOK_LPAREN
    call expect_tok
    call emit_save_rax_temp
    mov r12d, eax
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_MAP_DEL
    call emit_call_rt
    call emit_sync_all_state
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .pf_lp

.pf_bad_mem:
    call emit_err_bad_member
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .pf_lp
.pf_syn:
    call diag_syntax_fatal
.pf_done:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; Primary JS expressions: literals, parens, DOM properties, JS builtins, variables, calls
parse_primary:
    push rbx
    push r12
    push r13
    push r14
    push r15

    mov dword [last_expr_nullable], 0
    mov dword [last_expr_elem_type], VAL_ANY
    mov dword [last_expr_elem_sub], VAL_ANY
    mov dword [last_expr_is_const], 0
    call peek_tok
    cmp edx, TOK_INT
    je .lit_int
    cmp edx, TOK_FLOAT
    je .lit_float
    cmp edx, KW_NEW
    je .lit_new
    cmp edx, KW_TRUE
    je .lit_true
    cmp edx, KW_FALSE
    je .lit_false
    cmp edx, KW_NULL
    je .lit_null
    cmp edx, TOK_STR
    je .lit_str
    cmp edx, TOK_LBRACK
    je .lit_array
    cmp edx, TOK_LBRACE
    je .lit_map
    cmp edx, TOK_LPAREN
    je .paren
    cmp edx, TOK_IDENT
    je .ident_expr

    call diag_syntax_fatal
    jmp .done

.lit_int:
    mov rdx, [rax + TOK.ival]
    call advance_tok
    mov rax, [text_len]
    mov [last_expr_cstart], rax
    mov [last_expr_cval], rdx
    mov dword [last_expr_is_const], 1
    mov cl, REG_RAX
    call emit_mov_reg_imm64
    mov dword [last_expr_type], VAL_INT
    jmp .done_keep_const

.lit_float:
    mov rdx, [rax + TOK.ival]
    call advance_tok
    mov cl, REG_RAX
    call emit_mov_reg_imm64
    mov dword [last_expr_type], VAL_FLOAT
    jmp .done

.lit_new:
    call parse_new_expr
    jmp .done

.lit_true:
    call advance_tok
    mov rax, [text_len]
    mov [last_expr_cstart], rax
    mov qword [last_expr_cval], 1
    mov dword [last_expr_is_const], 1
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    mov dword [last_expr_type], VAL_BOOL
    jmp .done_keep_const

.lit_false:
    call advance_tok
    mov rax, [text_len]
    mov [last_expr_cstart], rax
    mov qword [last_expr_cval], 0
    mov dword [last_expr_is_const], 1
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov dword [last_expr_type], VAL_BOOL
    jmp .done_keep_const

.lit_null:
    call advance_tok
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov dword [last_expr_type], VAL_NULL
    mov dword [last_expr_nullable], 1
    jmp .done

; Array literal: [e1, e2, ...] -> returns array handle (VAL_ARRAY)
; Infers homogeneous element type (and struct_idx for [new Task(...), ...])
.lit_array:
    call advance_tok            ; consume '['
    mov rcx, RT_ARR_NEW
    call emit_call_rt
    call emit_save_rax_temp
    mov r12d, eax               ; temp slot for array handle
    mov r13d, -1                ; inferred elem_type (-1 = empty)
    mov r14d, VAL_ANY           ; inferred elem_sub (struct_idx)
    call peek_type
    cmp eax, TOK_RBRACK
    je .arr_lit_end
.arr_lit_lp:
    push r13
    push r14
    call parse_expr
    pop r14
    pop r13
    ; Track homogeneous element type
    mov eax, [last_expr_type]
    cmp r13d, -1
    jne .al_chk_same
    mov r13d, eax
    cmp eax, VAL_STRUCT
    jne .al_t_ok
    mov r14d, [last_expr_elem_type]
    jmp .al_t_ok
.al_chk_same:
    cmp r13d, VAL_ANY
    je .al_t_ok
    cmp eax, r13d
    jne .al_mix
    cmp eax, VAL_STRUCT
    jne .al_t_ok
    cmp r14d, [last_expr_elem_type]
    je .al_t_ok
.al_mix:
    mov r13d, VAL_ANY
    mov r14d, VAL_ANY
.al_t_ok:
    call get_cur_val_tag
    push rdx
    cmp dword [last_expr_type], VAL_STR
    jne .arr_lit_push
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_STR_DUP
    call emit_call_rt
.arr_lit_push:
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    pop rdx
    mov cl, REG_R8
    call emit_mov_reg_imm64
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    mov rcx, RT_ARR_PUSH
    call emit_call_rt
    call peek_type
    cmp eax, TOK_COMMA
    jne .arr_lit_end
    call advance_tok
    call peek_type
    cmp eax, TOK_RBRACK
    je .arr_lit_end
    jmp .arr_lit_lp
.arr_lit_end:
    mov ecx, TOK_RBRACK
    call expect_tok
    mov cl, REG_RAX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov dword [last_expr_type], VAL_ARRAY
    cmp r13d, -1
    jne .al_set_et
    mov r13d, VAL_ANY
.al_set_et:
    mov [last_expr_elem_type], r13d
    mov [last_expr_elem_sub], r14d
    mov dword [last_expr_nullable], 0
    jmp .done

; Map literal: {} -> returns map handle (VAL_MAP)
.lit_map:
    call advance_tok            ; consume '{'
    mov ecx, TOK_RBRACE
    call expect_tok
    mov rcx, RT_MAP_NEW
    call emit_call_rt
    mov dword [last_expr_type], VAL_MAP
    mov dword [last_expr_nullable], 0
    jmp .done

.lit_str:
    mov rsi, [rax + TOK.ptr]
    mov rcx, [rax + TOK.len]
    mov edx, [rax + TOK.src_off]
    call advance_tok
    call embed_maybe_transform
    mov cl, REG_RAX
    mov rdx, rax
    call emit_lea_rdata
    mov dword [last_expr_type], VAL_STR
    jmp .done

.paren:
    call advance_tok
    call parse_expr
    mov ecx, TOK_RPAREN
    call expect_tok
    jmp .done_keep_const

.ident_expr:
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ; Check if followed by '(' -> builtin or user function call!
    call peek_type
    cmp eax, TOK_LPAREN
    je .call_ident

    ; Check if followed by '.' -> Math.random, Date.now, ctrl.prop, or var.length!
    cmp eax, TOK_DOT
    jne .plain_var

    ; Check Math.* (random, sqrt, abs, floor, ceil, round, sin, cos)
    ident_is r12, r13, js_Math
    jz .chk_Date
    call advance_tok            ; consume '.'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok
    ident_is r12, r13, js_random
    jnz .bi_random
    ident_is r12, r13, js_sqrt
    jnz .bi_math_sqrt
    ident_is r12, r13, js_abs
    jnz .bi_math_abs
    ident_is r12, r13, js_floor
    jnz .bi_math_floor
    ident_is r12, r13, js_ceil
    jnz .bi_math_ceil
    ident_is r12, r13, js_round
    jnz .bi_math_round
    ident_is r12, r13, js_sin
    jnz .bi_math_sin
    ident_is r12, r13, js_cos
    jnz .bi_math_cos
    call emit_err_bad_member
    jmp .done

.bi_math_sqrt:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_float
    mov ecx, TOK_RPAREN
    call expect_tok
    ; movq xmm0, rax; sqrtsd xmm0, xmm0; movq rax, xmm0
    mov eax, 0x6E0F4866
    call emit_d
    mov al, 0xC0
    call emit_b
    mov eax, 0xC0510FF2         ; sqrtsd xmm0, xmm0
    call emit_d
    call emit_xmm0_to_rax
    mov dword [last_expr_type], VAL_FLOAT
    jmp .done

.bi_math_abs:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    mov ecx, TOK_RPAREN
    call expect_tok
    cmp dword [last_expr_type], VAL_FLOAT
    je .abs_flt
    call ensure_int
    ; cqo; xor rax, rdx; sub rax, rdx
    mov ax, 0x9948
    call emit_w
    mov al, 0x48
    call emit_b
    mov ax, 0xD031
    call emit_w
    mov al, 0x48
    call emit_b
    mov ax, 0xD029
    call emit_w
    mov dword [last_expr_type], VAL_INT
    jmp .done
.abs_flt:
    mov cl, REG_RCX
    mov rdx, 0x7FFFFFFFFFFFFFFF
    call emit_mov_reg_imm64
    mov al, 0x48
    call emit_b
    mov ax, 0xC821              ; and rax, rcx
    call emit_w
    mov dword [last_expr_type], VAL_FLOAT
    jmp .done

.bi_math_floor:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_float
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_MATH_FLOOR
    call emit_call_rt
    mov dword [last_expr_type], VAL_FLOAT
    jmp .done

.bi_math_ceil:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_float
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_MATH_CEIL
    call emit_call_rt
    mov dword [last_expr_type], VAL_FLOAT
    jmp .done

.bi_math_round:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_float
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_MATH_ROUND
    call emit_call_rt
    mov dword [last_expr_type], VAL_FLOAT
    jmp .done

.bi_math_sin:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_float
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_MATH_SIN
    call emit_call_rt
    mov dword [last_expr_type], VAL_FLOAT
    jmp .done

.bi_math_cos:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_float
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_MATH_COS
    call emit_call_rt
    mov dword [last_expr_type], VAL_FLOAT
    jmp .done

.chk_Date:
    ident_is r12, r13, js_Date
    jz .chk_mem_mod
    call advance_tok
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok
    ident_is r12, r13, js_now
    jnz .bi_ticks
    call emit_err_bad_member
    jmp .done

; Memory Module: mem.alloc(n), mem.free(p), mem.copy(d,s,n), mem.read8/write8/read64/write64, mem.allocs()
.chk_mem_mod:
    ident_is r12, r13, js_mem
    jz .chk_ffi_mod
    call advance_tok            ; consume '.'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, js_alloc
    jnz .mem_alloc
    ident_is r12, r13, js_free
    jnz .mem_free
    ident_is r12, r13, js_copy
    jnz .mem_copy
    ident_is r12, r13, js_read8
    jnz .mem_read8
    ident_is r12, r13, js_write8
    jnz .mem_write8
    ident_is r12, r13, js_read64
    jnz .mem_read64
    ident_is r12, r13, js_write64
    jnz .mem_write64
    ident_is r12, r13, js_allocs
    jnz .mem_allocs
    ident_is r12, r13, js_freeArr
    jnz .mem_free_arr
    ident_is r12, r13, js_freeMap
    jnz .mem_free_map
    ident_is r12, r13, js_liveStrings
    jnz .mem_live_strs
    call emit_err_bad_member
    jmp .done

.mem_free_arr:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_ARR_FREE
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.mem_free_map:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_MAP_FREE
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.mem_live_strs:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RAX
    mov rdx, G_STR_LIVE
    call emit_mov_reg_data
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.mem_alloc:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_MEM_ALLOC
    call emit_call_rt
    mov dword [last_expr_type], VAL_PTR
    mov dword [last_expr_nullable], 0
    jmp .done

.mem_free:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_MEM_FREE
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.mem_copy:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call emit_save_rax_temp
    mov r12d, eax               ; dst
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call emit_save_rax_temp
    mov r13d, eax               ; src
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, r13d
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    call pop_temp
    mov rcx, RT_MEM_COPY
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.mem_read8:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call emit_save_rax_temp
    mov r12d, eax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_MEM_READ8
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.mem_write8:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call emit_save_rax_temp
    mov r12d, eax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    mov r13d, eax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, r13d
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    call pop_temp
    mov rcx, RT_MEM_WRITE8
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.mem_read64:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call emit_save_rax_temp
    mov r12d, eax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_MEM_READ64
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.mem_write64:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call emit_save_rax_temp
    mov r12d, eax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    mov r13d, eax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, r13d
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    call pop_temp
    mov rcx, RT_MEM_WRITE64
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.mem_allocs:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RAX
    mov rdx, G_MEM_ALLOCS
    call emit_mov_reg_data
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

; Native C FFI Module: ffi.open(dll), ffi.sym(lib, name), ffi.call(fn, ...), ffi.close(lib), ffi.cstr(ptr)
.chk_ffi_mod:
    ident_is r12, r13, js_ffi
    jz .chk_uac_mod
    call advance_tok            ; consume '.'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, js_open
    jnz .ffi_open
    ident_is r12, r13, js_sym
    jnz .ffi_sym
    ident_is r12, r13, js_close
    jnz .ffi_close
    ident_is r12, r13, js_cstr
    jnz .ffi_cstr
    ident_is r12, r13, js_call
    jnz .ffi_call
    call emit_err_bad_member
    jmp .done

.ffi_open:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_LoadLibraryA
    call emit_call_iat
    mov dword [last_expr_type], VAL_PTR
    mov dword [last_expr_nullable], 0
    jmp .done

.ffi_sym:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call emit_save_rax_temp
    mov r12d, eax               ; hMod
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, IMP_GetProcAddress
    call emit_call_iat
    mov dword [last_expr_type], VAL_PTR
    mov dword [last_expr_nullable], 0
    jmp .done

.ffi_close:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_FreeLibrary
    call emit_call_iat
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.ffi_cstr:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    mov ecx, TOK_RPAREN
    call expect_tok
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

; ffi.call(fnPtr [, a0, a1, a2, a3]) -> int64
.ffi_call:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr             ; fnPtr
    call emit_save_rax_temp
    mov r15d, eax               ; temp slot for fnPtr
    sub rsp, 32
    xor r12d, r12d              ; arg count (0..4)
.fc_arg_lp:
    call peek_type
    cmp eax, TOK_COMMA
    jne .fc_args_done
    cmp r12d, 4
    jae .fc_args_done
    call advance_tok
    call parse_expr
    call emit_save_rax_temp
    mov [rsp + r12*4], eax
    inc r12d
    jmp .fc_arg_lp
.fc_args_done:
    mov ecx, TOK_RPAREN
    call expect_tok
    cmp r12d, 4
    jl .fc_a3
    mov cl, REG_R9
    mov edx, [rsp + 12]
    call emit_mov_reg_rbp
.fc_a3:
    cmp r12d, 3
    jl .fc_a2
    mov cl, REG_R8
    mov edx, [rsp + 8]
    call emit_mov_reg_rbp
.fc_a2:
    cmp r12d, 2
    jl .fc_a1
    mov cl, REG_RDX
    mov edx, [rsp + 4]
    call emit_mov_reg_rbp
.fc_a1:
    cmp r12d, 1
    jl .fc_do_call
    mov cl, REG_RCX
    mov edx, [rsp + 0]
    call emit_mov_reg_rbp
.fc_do_call:
    mov cl, REG_RAX
    mov edx, r15d
    call emit_mov_reg_rbp
    ; Pop arg temps + fnPtr temp
    mov ecx, r12d
    inc ecx
.fc_pop_lp:
    push rcx
    call pop_temp
    pop rcx
    dec ecx
    jnz .fc_pop_lp
    add rsp, 32
    ; Safe indirect call: test rax, rax; jz .skip; call rax
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov ax, 0xD0FF              ; call rax
    call emit_w
    mov rcx, r12
    call patch_rel32_here
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

; UAC Module: uac.isElevated(), uac.elevate([args]), uac.runAs(exe [, args])
.chk_uac_mod:
    ident_is r12, r13, js_uac
    jz .chk_daemon_mod
    call advance_tok            ; consume '.'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, js_isElevated
    jnz .uac_iselev
    ident_is r12, r13, js_elevate
    jnz .uac_elev
    ident_is r12, r13, js_runAs
    jnz .uac_runas
    call emit_err_bad_member
    jmp .done

.uac_iselev:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_UAC_IS_ELEVATED
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.uac_elev:
    mov ecx, TOK_LPAREN
    call expect_tok
    call peek_type
    cmp eax, TOK_RPAREN
    je .ue_noarg
    call parse_expr
    call ensure_str
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    jmp .ue_go
.ue_noarg:
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
.ue_go:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_UAC_ELEVATE
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.uac_runas:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r12d, eax
    call peek_type
    cmp eax, TOK_COMMA
    jne .ura_noarg
    call advance_tok
    call parse_expr
    call ensure_str
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    jmp .ura_go
.ura_noarg:
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
.ura_go:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_UAC_RUNAS
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

; Daemon & Windows Service Module:
;   daemon.singleInstance(name), daemon.sleep(ms), daemon.stop(), daemon.running(),
;   daemon.isService(), daemon.tray(tip), daemon.notify(title, msg),
;   daemon.removeTray(), daemon.log(path, line), daemon.install(name, disp), daemon.uninstall(name)
.chk_daemon_mod:
    ident_is r12, r13, js_daemon
    jz .chk_event_mod
    call advance_tok            ; consume '.'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, js_singleInstance
    jnz .dm_single
    ident_is r12, r13, js_sleep
    jnz .dm_sleep
    ident_is r12, r13, js_stop
    jnz .dm_stop
    ident_is r12, r13, js_running
    jnz .dm_running
    ident_is r12, r13, js_isService
    jnz .dm_issvc
    ident_is r12, r13, js_tray
    jnz .dm_tray
    ident_is r12, r13, js_notify
    jnz .dm_notify
    ident_is r12, r13, js_removeTray
    jnz .dm_remtray
    ident_is r12, r13, js_log
    jnz .dm_log
    ident_is r12, r13, js_install
    jnz .dm_install
    ident_is r12, r13, js_uninstall
    jnz .dm_uninstall
    call emit_err_bad_member
    jmp .done

.dm_single:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_DAEMON_SINGLE
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.dm_sleep:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_Sleep
    call emit_call_iat
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.dm_stop:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, G_DAEMON_STOP
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.dm_running:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RAX
    mov rdx, G_DAEMON_STOP
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_setcc_rax
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.dm_issvc:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RAX
    mov rdx, G_DAEMON_IS_SVC
    call emit_mov_reg_data
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.dm_tray:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_DAEMON_TRAY_ADD
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.dm_notify:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r12d, eax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_DAEMON_NOTIFY
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.dm_remtray:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_DAEMON_TRAY_DEL
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.dm_log:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r12d, eax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_DAEMON_LOG
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.dm_install:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r12d, eax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_DAEMON_INSTALL
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.dm_uninstall:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_DAEMON_UNINSTALL
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.chk_event_mod:
    ident_is r12, r13, js_event
    jz .chk_json_mod
    call advance_tok            ; consume '.'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, js_key
    jnz .ev_key
    ident_is r12, r13, js_ctrl
    jnz .ev_ctrl
    ident_is r12, r13, js_shift
    jnz .ev_shift
    ident_is r12, r13, js_alt
    jnz .ev_alt
    ident_is r12, r13, ha_width
    jnz .ev_width
    ident_is r12, r13, ha_height
    jnz .ev_height
    ident_is r12, r13, js_file
    jnz .ev_file
    ident_is r12, r13, js_preventDefault
    jnz .ev_prevent
    call emit_err_bad_member
    jmp .done

.ev_key:
    mov cl, REG_RAX
    mov rdx, G_EV_KEY
    call emit_mov_reg_data
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.ev_ctrl:
    mov cl, REG_RAX
    mov rdx, G_EV_CTRL
    call emit_mov_reg_data
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.ev_shift:
    mov cl, REG_RAX
    mov rdx, G_EV_SHIFT
    call emit_mov_reg_data
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.ev_alt:
    mov cl, REG_RAX
    mov rdx, G_EV_ALT
    call emit_mov_reg_data
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.ev_width:
    mov cl, REG_RAX
    mov rdx, G_EV_W
    call emit_mov_reg_data
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.ev_height:
    mov cl, REG_RAX
    mov rdx, G_EV_H
    call emit_mov_reg_data
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.ev_file:
    mov cl, REG_RAX
    mov rdx, G_EV_FILE
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    pop rcx
    call patch_rel32_here
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.ev_prevent:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, G_EV_PREVENT
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

include 'json_http_parser.inc'
include 'task_arena_parser.inc'
include 'db_parser.inc'
include 'os_gfx_parser.inc'
include 'stdlib_ext_parser.inc'

; Namespaced Module Function Call: ns.fnName(args...)
.chk_ns_call:
    mov rsi, r12
    mov rcx, r13
    call has_namespace
    test eax, eax
    jz .chk_ctrl_read
    ; Save ns (r12, r13) and parse .fnName(args...)
    push r12
    push r13
    call advance_tok            ; consume '.'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .ns_bad_pop
    mov r8, [rax + TOK.ptr]
    mov r9, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok
    pop rcx                     ; ns_len
    pop rsi                     ; ns_ptr
    push r8
    push r9
    call find_fn_in_ns
    pop r9
    pop r8
    cmp rax, -1
    je .ns_not_found
    mov rbx, rax                ; fn_idx
    mov ecx, TOK_LPAREN
    call expect_tok
    jmp .ucall_with_idx
.ns_bad_pop:
    add rsp, 16
    jmp .bad_syntax
.ns_not_found:
    mov r12, r8
    mov r13, r9
    call emit_err_bad_member
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.chk_ctrl_read:
    ; Check if ident is a registered HTML control id!
    mov rsi, r12
    mov rcx, r13
    call find_ctrl
    test rax, rax
    jz .plain_var               ; not a control -> load var and let parse_postfix handle .length!
    mov rbx, rax                ; CTRL*
    call advance_tok            ; consume '.'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, js_checked
    jnz .cr_chk
    ident_is r12, r13, js_index
    jnz .cr_sel
    ident_is r12, r13, js_selected
    jnz .cr_sel
    ident_is r12, r13, js_selectedIndex
    jnz .cr_sel
    ident_is r12, r13, js_selectedText
    jnz .cr_seltext
    ident_is r12, r13, ha_text
    jnz .cr_text
    ident_is r12, r13, ha_value
    jnz .cr_val
    ident_is r12, r13, js_count
    jnz .cr_count
    ident_is r12, r13, js_rowCount
    jnz .cr_rowcount
    ident_is r12, r13, js_length
    jnz .cr_count
    ident_is r12, r13, js_getCell
    jnz .cr_getcell
    ident_is r12, r13, js_isChecked
    jnz .cr_ischecked
    ident_is r12, r13, js_selectedItems
    jnz .cr_selitems
    ident_is r12, r13, js_add
    jnz .cr_add_expr
    ident_is r12, r13, js_addChild
    jnz .cr_addchild_expr
    ident_is r12, r13, js_addRow
    jnz .cr_addrow_expr
    ; E0305: Unknown property on control!
    call emit_err_bad_member
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov dword [last_expr_type], VAL_INT
    jmp .done
.cr_text:
    ; On <select editable> (CTRL_COMBO), .text reads the live edit text via RT_GET_TEXT!
    cmp dword [rbx + CTRL.kind], CTRL_COMBO
    jne .cr_val
    mov cl, REG_RCX
    movsxd rdx, dword [rbx + CTRL.index]
    call emit_mov_reg_imm64
    mov rcx, RT_GET_TEXT
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    jmp .done
.cr_seltext:
    ; lb.selectedText / cb.selectedText -> RT_LIST_GET_TEXT(hwnd, is_combo)
    mov ecx, [rbx + CTRL.kind]
    cmp ecx, CTRL_LIST
    je .cr_st_lb
    cmp ecx, CTRL_COMBO
    je .cr_st_cb
    cmp ecx, CTRL_TREE
    je .cr_st_tree
    lea rdx, [eh_ctrl_idx]
    call emit_err_ctrl_op
    mov cl, REG_RAX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    mov dword [last_expr_type], VAL_STR
    jmp .done
.cr_st_tree:
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov rcx, RT_TREE_GET_SEL
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    jmp .done
.cr_st_lb:
    mov cl, REG_RDX
    xor edx, edx
    call emit_mov_reg_imm32
    jmp .cr_st_call
.cr_st_cb:
    mov cl, REG_RDX
    mov edx, 1
    call emit_mov_reg_imm32
.cr_st_call:
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov rcx, RT_LIST_GET_TEXT
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    jmp .done
.cr_count:
    ; ctrl.count / ctrl.length -> item count for listbox, combo, tabs, table, tree
    mov eax, [rbx + CTRL.kind]
    mov edx, 0x1004             ; LVM_GETITEMCOUNT
    cmp eax, CTRL_LVIEW
    je .cr_cnt_send
    mov edx, 0x018B             ; LB_GETCOUNT
    cmp eax, CTRL_LIST
    je .cr_cnt_send
    mov edx, 0x0146             ; CB_GETCOUNT
    cmp eax, CTRL_COMBO
    je .cr_cnt_send
    mov edx, 0x1304             ; TCM_GETITEMCOUNT
    cmp eax, CTRL_TAB
    je .cr_cnt_send
    mov edx, 0x1105             ; TVM_GETCOUNT
    cmp eax, CTRL_TREE
    je .cr_cnt_send
.cr_cnt_send:
    mov cl, REG_RDX
    call emit_mov_reg_imm32
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov dword [last_expr_type], VAL_INT
    jmp .done
.cr_ischecked:
    ; tbl.isChecked(row) -> RT_LVIEW_GET_CHECK(hwnd, row) -> VAL_BOOL
    mov ecx, TOK_LPAREN
    call expect_tok
    push rbx
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    pop rbx
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov rcx, RT_LVIEW_GET_CHECK
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    jmp .done
.cr_selitems:
    ; lb.selectedItems() -> RT_LIST_GET_SEL_ARR(hwnd) -> VAL_ARRAY
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov rcx, RT_LIST_GET_SEL_ARR
    call emit_call_rt
    mov dword [last_expr_type], VAL_ARRAY
    jmp .done
.cr_rowcount:
    ; tbl.rowCount / tbl.length -> LVM_GETITEMCOUNT (0x1004)
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov edx, 0x1004
    call emit_mov_reg_imm32
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov dword [last_expr_type], VAL_INT
    jmp .done
.cr_getcell:
    ; tbl.getCell(row, col) -> RT_LVIEW_GET_CELL(hwnd, row, col) -> VAL_STR
    mov ecx, TOK_LPAREN
    call expect_tok
    push rbx
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_row
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    pop rdx
    mov cl, REG_RDX
    call emit_mov_reg_rbp
    call pop_temp
    pop rbx
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov rcx, RT_LVIEW_GET_CELL
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    jmp .done
.cr_add_expr:
    ; tree.add(text) / tbl.add(text) in expression position -> returns HTREEITEM / index (VAL_INT)
    mov ecx, TOK_LPAREN
    call expect_tok
    push rbx
    call parse_expr
    mov ecx, TOK_RPAREN
    call expect_tok
    pop rbx
    mov ecx, [rbx + CTRL.index]
    mov edx, [rbx + CTRL.kind]
    call emit_ctrl_add_str
    mov dword [last_expr_type], VAL_INT
    jmp .done
.cr_addchild_expr:
    ; tree.addChild(parent, text) -> RT_TREE_ADD_CHILD(hwnd, parent, text) -> VAL_INT (HTREEITEM)
    mov ecx, TOK_LPAREN
    call expect_tok
    push rbx
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_parent
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    pop rdx
    mov cl, REG_RDX
    call emit_mov_reg_rbp
    call pop_temp
    pop rbx
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov rcx, RT_TREE_ADD_CHILD
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    jmp .done
.cr_addrow_expr:
    ; tbl.addRow(arr) -> RT_LVIEW_ADD_ROW(hwnd, arr) -> VAL_INT (row idx)
    mov ecx, TOK_LPAREN
    call expect_tok
    push rbx
    call parse_expr
    mov ecx, TOK_RPAREN
    call expect_tok
    pop rbx
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov rcx, RT_LVIEW_ADD_ROW
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    jmp .done
.cr_val:
    mov ecx, [rbx + CTRL.kind]
    cmp ecx, CTRL_IMG
    je .cr_bad_val
    cmp ecx, CTRL_CANVAS
    je .cr_bad_val
    cmp ecx, CTRL_SEP
    je .cr_bad_val
    xor eax, eax
    call emit_ctrl_get_prop
    jmp .done
.cr_bad_val:
    lea rdx, [eh_ctrl_text]
    call emit_err_ctrl_op
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov dword [last_expr_type], VAL_STR
    jmp .done
.cr_chk:
    mov ecx, [rbx + CTRL.kind]
    cmp ecx, CTRL_CHK
    je .cr_chk_ok
    cmp ecx, CTRL_RADIO
    je .cr_chk_ok
    cmp ecx, CTRL_TOGGLE
    je .cr_chk_ok
    lea rdx, [ah_checked]
    call emit_err_ctrl_op
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov dword [last_expr_type], VAL_BOOL
    jmp .done
.cr_chk_ok:
    mov eax, 1
    call emit_ctrl_get_prop
    jmp .done
.cr_sel:
    mov ecx, [rbx + CTRL.kind]
    cmp ecx, CTRL_LIST
    je .cr_sel_ok
    cmp ecx, CTRL_COMBO
    je .cr_sel_ok
    cmp ecx, CTRL_TAB
    je .cr_sel_ok
    cmp ecx, CTRL_LVIEW
    je .cr_sel_ok
    cmp ecx, CTRL_TREE
    je .cr_sel_ok
    lea rdx, [eh_ctrl_idx]
    call emit_err_ctrl_op
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov dword [last_expr_type], VAL_INT
    jmp .done
.cr_sel_ok:
    mov eax, 2
    call emit_ctrl_get_prop
    jmp .done

.plain_var:
    mov rsi, r12
    mov rcx, r13
    call find_sym
    test rax, rax
    jz .undef_var
    mov rbx, rax
    call emit_load_sym
    jmp .done

.undef_var:
    call emit_err_undef_var
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov dword [last_expr_type], VAL_INT
    jmp .done

; --- Built-in & User Function Calls ---
.call_ident:
    ; Check JS built-in global functions
    ident_is r12, r13, js_alert
    jnz .bi_alert
    ident_is r12, r13, js_info
    jnz .bi_alert
    ident_is r12, r13, js_warn
    jnz .bi_warn
    ident_is r12, r13, js_error
    jnz .bi_error
    ident_is r12, r13, js_confirm
    jnz .bi_confirm
    ident_is r12, r13, js_confirmCancel
    jnz .bi_confirm_cancel
    ident_is r12, r13, js_askYesNoCancel
    jnz .bi_confirm_cancel
    ident_is r12, r13, js_retryCancel
    jnz .bi_retry_cancel
    ident_is r12, r13, js_msgBox
    jnz .bi_msgbox
    ident_is r12, r13, js_prompt
    jnz .bi_prompt
    ident_is r12, r13, js_print
    jnz .bi_print
    ident_is r12, r13, js_openFile
    jnz .bi_openfile
    ident_is r12, r13, js_saveFile
    jnz .bi_savefile
    ident_is r12, r13, js_pickFolder
    jnz .bi_pickfolder
    ident_is r12, r13, js_pickColor
    jnz .bi_pickcolor
    ident_is r12, r13, js_pickFont
    jnz .bi_pickfont
    ident_is r12, r13, js_printDialog
    jnz .bi_printdlg
    ident_is r12, r13, js_aboutDialog
    jnz .bi_aboutdlg
    ident_is r12, r13, js_taskDialog
    jnz .bi_taskdlg
    ident_is r12, r13, js_toast
    jnz .bi_toast
    ident_is r12, r13, js_notify
    jnz .bi_toast
    ident_is r12, r13, js_readFile
    jnz .bi_readfile
    ident_is r12, r13, js_writeFile
    jnz .bi_writefile
    ident_is r12, r13, js_openUrl
    jnz .bi_openurl
    ident_is r12, r13, js_openPath
    jnz .bi_openurl
    ident_is r12, r13, js_beep
    jnz .bi_beep
    ident_is r12, r13, js_close
    jnz .bi_close
    ident_is r12, r13, js_exit
    jnz .bi_exit
    ident_is r12, r13, js_stopTimer
    jnz .bi_stoptimer
    ident_is r12, r13, js_Number
    jnz .bi_number
    ident_is r12, r13, js_parseInt
    jnz .bi_number
    ident_is r12, r13, js_Float
    jnz .bi_float
    ident_is r12, r13, js_parseFloat
    jnz .bi_float
    ident_is r12, r13, js_String
    jnz .bi_string
    ident_is r12, r13, js_len
    jnz .bi_len
    ident_is r12, r13, js_random
    jnz .bi_random
    ident_is r12, r13, js_ticks
    jnz .bi_ticks

    ; User function call
    call advance_tok            ; consume '('
    mov rsi, r12
    mov rcx, r13
    call find_or_add_fn
    mov rbx, rax                ; fn_idx
.ucall_with_idx:
    ; Record call_count++ and first call site offset if forward ref
    imul r15, rbx, FN_SIZE
    add r15, [fn_table]
    inc dword [r15 + FN.call_count]
    cmp dword [r15 + FN.defined], 0
    jne .fn_has_off
    cmp dword [r15 + FN.decl_off], 0
    jne .fn_has_off
    mov [r15 + FN.decl_off], r14d
.fn_has_off:
    xor r12d, r12d
    sub rsp, 64
    call peek_type
    cmp eax, TOK_RPAREN
    je .args_done
.arg_loop:
    cmp r12d, 8
    jae .too_many_args
    call parse_expr
    mov eax, [last_expr_type]
    mov byte [rsp + 32 + r12], al
    mov eax, [last_expr_nullable]
    mov byte [rsp + 40 + r12], al
    ; Dup VAL_STR arguments so rotating scratch buffers cannot clobber earlier args!
    cmp dword [last_expr_type], VAL_STR
    jne .arg_save_t
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_STR_DUP
    call emit_call_rt
.arg_save_t:
    call emit_save_rax_temp
    mov [rsp + r12*4], eax
    inc r12d
    call peek_type
    cmp eax, TOK_COMMA
    jne .args_done
    call advance_tok
    jmp .arg_loop
.args_done:
    mov ecx, TOK_RPAREN
    call expect_tok
    ; Compile-time arity check (E0304) & parameter type/null-safety check (E0313/E0315/E0316)!
    cmp dword [r15 + FN.defined], 0
    je .arity_ok
    cmp r12d, [r15 + FN.param_count]
    je .chk_arg_types
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0304]
    mov [diag_req_code], rax
    lea rax, [em_arg_count]
    mov [diag_req_msg], rax
    mov rax, [r15 + FN.name_ptr]
    mov [diag_req_subj_ptr], rax
    mov rax, [r15 + FN.name_len]
    mov [diag_req_subj_len], rax
    mov [diag_req_off], r14d
    mov eax, dword [r15 + FN.name_len]
    mov [diag_req_span], eax
    lea rax, [el_arg_count]
    mov [diag_req_label], rax
    mov ecx, [r15 + FN.decl_off]
    call offset_to_line
    mov [diag_req_note_line], eax
    lea rax, [en_fn_def_at]
    mov [diag_req_note], rax
    lea rax, [eh_arg_count]
    mov [diag_req_help], rax
    call diag_emit
    jmp .arity_ok
.chk_arg_types:
    xor r13d, r13d
.cat_lp:
    cmp r13d, r12d
    jae .arity_ok
    movzx ecx, byte [r15 + FN.param_types + r13]
    cmp ecx, VAL_ANY
    je .cat_nx
    movzx edx, byte [rsp + 32 + r13]
    movzx eax, byte [rsp + 40 + r13]
    ; Null safety check on parameter
    test eax, eax
    jz .cat_type
    cmp byte [r15 + FN.param_null + r13], 0
    jne .cat_type
    cmp edx, VAL_NULL
    je .cat_e315
    push r13
    mov edx, r14d
    mov ecx, dword [r15 + FN.name_len]
    call emit_err_null_deref
    pop r13
    jmp .cat_nx
.cat_e315:
    push r13
    mov edx, r14d
    mov ecx, dword [r15 + FN.name_len]
    call emit_err_null_nonnull
    pop r13
    jmp .cat_nx
.cat_type:
    call types_compatible
    test eax, eax
    jnz .cat_nx
    push r13
    mov edx, r14d
    mov ecx, dword [r15 + FN.name_len]
    call emit_err_arg_type
    pop r13
.cat_nx:
    inc r13d
    jmp .cat_lp
.arity_ok:
    mov r13d, r12d
.load_stack_args:
    cmp r13d, 4
    jle .load_reg_args
    dec r13d
    mov cl, REG_RAX
    mov edx, [rsp + r13*4]
    call emit_mov_reg_rbp
    mov eax, r13d
    sub eax, 4
    shl eax, 3
    add eax, 0x20
    mov ecx, eax
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    jmp .load_stack_args
.load_reg_args:
    cmp r12d, 4
    jl .chk_a3
    mov cl, REG_R9
    mov edx, [rsp + 12]
    call emit_mov_reg_rbp
.chk_a3:
    cmp r12d, 3
    jl .chk_a2
    mov cl, REG_R8
    mov edx, [rsp + 8]
    call emit_mov_reg_rbp
.chk_a2:
    cmp r12d, 2
    jl .chk_a1
    mov cl, REG_RDX
    mov edx, [rsp + 4]
    call emit_mov_reg_rbp
.chk_a1:
    cmp r12d, 1
    jl .do_ucall
    mov cl, REG_RCX
    mov edx, [rsp + 0]
    call emit_mov_reg_rbp
.do_ucall:
    mov ecx, r12d
.pop_temps:
    test ecx, ecx
    jz .emit_ucall
    push rcx
    call pop_temp
    pop rcx
    dec ecx
    jmp .pop_temps
.emit_ucall:
    add rsp, 64
    mov rcx, rbx
    call emit_call_fn
    imul rax, rbx, FN_SIZE
    add rax, [fn_table]
    mov edx, [rax + FN.ret_type]
    mov [last_expr_type], edx
    mov edx, [rax + FN.ret_nullable]
    mov [last_expr_nullable], edx
    mov edx, [rax + FN.ret_sub_type]
    mov [last_expr_elem_type], edx
    jmp .done

.too_many_args:
    add rsp, 64
    mov edx, r14d
    lea rcx, [err_too_many_args]
    call fatal_error_line

; --- Builtin implementations ---
.bi_alert:
    call advance_tok            ; '('
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r12d, eax
    call peek_type
    cmp eax, TOK_COMMA
    jne .al_def
    call advance_tok
    call parse_expr
    call ensure_str
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    jmp .al_go
.al_def:
    mov cl, REG_RDX
    mov rdx, [off_s_app]
    call emit_lea_rdata
.al_go:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_MSG_BOX
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    jmp .done

.bi_confirm:
    call advance_tok            ; '('
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r12d, eax
    call peek_type
    cmp eax, TOK_COMMA
    jne .cf_def
    call advance_tok
    call parse_expr
    call ensure_str
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    jmp .cf_go
.cf_def:
    mov cl, REG_RDX
    mov rdx, [off_s_app]
    call emit_lea_rdata
.cf_go:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_ASK_BOX
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    jmp .done

; warn(msg [, title]) -> MB_OK | MB_ICONWARNING (0x30)
.bi_warn:
    mov r15d, 0x30
    jmp .bi_mb_common

; error(msg [, title]) -> MB_OK | MB_ICONERROR (0x10)
.bi_error:
    mov r15d, 0x10
.bi_mb_common:
    call advance_tok            ; '('
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r12d, eax
    call peek_type
    cmp eax, TOK_COMMA
    jne .mbc_def
    call advance_tok
    call parse_expr
    call ensure_str
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    jmp .mbc_go
.mbc_def:
    mov cl, REG_RDX
    mov rdx, [off_s_app]
    call emit_lea_rdata
.mbc_go:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov cl, REG_R8
    movsxd rdx, r15d
    call emit_mov_reg_imm64
    mov rcx, RT_MSGBOX_EX
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    jmp .done

; confirmCancel(msg [, title]) -> 1 (Yes), 0 (No), -1 (Cancel)
.bi_confirm_cancel:
    call advance_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r12d, eax
    call peek_type
    cmp eax, TOK_COMMA
    jne .cc_def
    call advance_tok
    call parse_expr
    call ensure_str
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    jmp .cc_go
.cc_def:
    mov cl, REG_RDX
    mov rdx, [off_s_app]
    call emit_lea_rdata
.cc_go:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov cl, REG_R8
    mov rdx, 0x23               ; MB_YESNOCANCEL | MB_ICONQUESTION
    call emit_mov_reg_imm64
    mov rcx, RT_MSGBOX_EX
    call emit_call_rt
    ; Map IDYES(6)->1, IDNO(7)->0, IDCANCEL(2)->-1
    mov al, 0x3D
    call emit_b
    mov eax, 6
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    call emit_jmp_placeholder
    mov r13, rax
    mov rcx, r12
    call patch_rel32_here
    mov al, 0x3D
    call emit_b
    mov eax, 7
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_jmp_placeholder
    mov r14, rax
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, -1
    call emit_mov_reg_imm64
    mov rcx, r13
    call patch_rel32_here
    mov rcx, r14
    call patch_rel32_here
    mov dword [last_expr_type], VAL_INT
    jmp .done

; retryCancel(msg [, title]) -> bool (1=Retry, 0=Cancel)
.bi_retry_cancel:
    call advance_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r12d, eax
    call peek_type
    cmp eax, TOK_COMMA
    jne .rc_def
    call advance_tok
    call parse_expr
    call ensure_str
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    jmp .rc_go
.rc_def:
    mov cl, REG_RDX
    mov rdx, [off_s_app]
    call emit_lea_rdata
.rc_go:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov cl, REG_R8
    mov rdx, 0x35               ; MB_RETRYCANCEL | MB_ICONWARNING
    call emit_mov_reg_imm64
    mov rcx, RT_MSGBOX_EX
    call emit_call_rt
    mov al, 0x3D
    call emit_b
    mov eax, 4                  ; IDRETRY = 4
    call emit_d
    mov cl, CC_E
    call emit_setcc_rax
    mov dword [last_expr_type], VAL_BOOL
    jmp .done

; msgBox(msg, title, flags) -> raw Win32 ID (IDOK=1..IDNO=7)
.bi_msgbox:
    call advance_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r12d, eax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r13d, eax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, r13d
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    call pop_temp
    mov rcx, RT_MSGBOX_EX
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    jmp .done

; prompt(msg [, default [, title]]) -> string
.bi_prompt:
    call advance_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r12d, eax               ; msg
    call peek_type
    cmp eax, TOK_COMMA
    jne .pr_def2
    call advance_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r13d, eax               ; default
    call peek_type
    cmp eax, TOK_COMMA
    jne .pr_def3
    call advance_tok
    call parse_expr
    call ensure_str
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    jmp .pr_go2
.pr_def3:
    mov cl, REG_R8
    mov rdx, [off_s_input_title]
    call emit_lea_rdata
.pr_go2:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov edx, r13d
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    call pop_temp
    jmp .pr_call
.pr_def2:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_R8
    mov rdx, [off_s_input_title]
    call emit_lea_rdata
    mov cl, REG_RDX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
.pr_call:
    mov rcx, RT_PROMPT_DLG
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    jmp .done

; pickFolder([title]) -> string
.bi_pickfolder:
    call advance_tok
    call peek_type
    cmp eax, TOK_RPAREN
    je .pf_def_t
    call parse_expr
    call ensure_str
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    jmp .pf_go
.pf_def_t:
    mov cl, REG_RCX
    mov rdx, [off_s_folder_title]
    call emit_lea_rdata
.pf_go:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_PICK_FOLDER_DLG
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    jmp .done

; pickFont() -> string
.bi_pickfont:
    call advance_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_PICK_FONT_DLG
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    jmp .done

; printDialog() -> bool
.bi_printdlg:
    call advance_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_PRINT_DLG
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    jmp .done

; aboutDialog([title [, extra]])
.bi_aboutdlg:
    call advance_tok
    call peek_type
    cmp eax, TOK_RPAREN
    je .ab_def0
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r12d, eax
    call peek_type
    cmp eax, TOK_COMMA
    jne .ab_def1
    call advance_tok
    call parse_expr
    call ensure_str
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    jmp .ab_go1
.ab_def1:
    mov cl, REG_RDX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
.ab_go1:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    jmp .ab_call
.ab_def0:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov rdx, [win_title_off]
    call emit_lea_rdata
    mov cl, REG_RDX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
.ab_call:
    mov rcx, RT_ABOUT_DLG
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    jmp .done

; taskDialog(title, header, body [, buttonsMask [, iconId]]) -> int button ID
.bi_taskdlg:
    call advance_tok            ; '('
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    push rax                    ; t_title
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    push rax                    ; t_header
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    push rax                    ; t_body
    ; Optional buttonsMask (default 1 = TDCBF_OK_BUTTON)
    call peek_type
    cmp eax, TOK_COMMA
    jne .td_def_btns
    call advance_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_btns
    ; Optional iconId (default 0)
    call peek_type
    cmp eax, TOK_COMMA
    jne .td_def_icon
    call advance_tok
    call parse_expr
    call ensure_int
    jmp .td_have_icon
.td_def_btns:
    mov cl, REG_RAX
    mov edx, 1
    call emit_mov_reg_imm32
    call emit_save_rax_temp
    push rax                    ; t_btns = 1
.td_def_icon:
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
.td_have_icon:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg       ; arg5: iconId
    pop rdx
    mov cl, REG_R9
    call emit_mov_reg_rbp       ; arg4: buttonsMask
    pop rdx
    mov cl, REG_R8
    call emit_mov_reg_rbp       ; arg3: body
    pop rdx
    mov cl, REG_RDX
    call emit_mov_reg_rbp       ; arg2: header
    pop rdx
    mov cl, REG_RCX
    call emit_mov_reg_rbp       ; arg1: title
    rept 4 { call pop_temp }
    mov rcx, RT_TASK_DIALOG
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    jmp .done

; toast(title, msg) / notify(title, msg) -> Non-blocking Windows tray balloon notification!
.bi_toast:
    call advance_tok            ; '('
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    push rax                    ; t_title
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg       ; msg
    pop rdx
    mov cl, REG_RCX
    call emit_mov_reg_rbp       ; title
    call pop_temp
    mov rcx, RT_DAEMON_NOTIFY
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    jmp .done

.bi_print:
    call advance_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_PRINT_STR
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    jmp .done

.bi_openfile:
    call advance_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_OPEN_FILE_DLG
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    jmp .done

.bi_savefile:
    call advance_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_SAVE_FILE_DLG
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    jmp .done

.bi_pickcolor:
    call advance_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_PICK_COLOR_DLG
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    jmp .done

.bi_readfile:
    call advance_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_READ_FILE
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    jmp .done

.bi_writefile:
    call advance_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r12d, eax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_WRITE_FILE
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    jmp .done

.bi_openurl:
    call advance_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_SHELL_OPEN
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    jmp .done

.bi_beep:
    call advance_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_MessageBeep
    call emit_call_iat
    mov dword [last_expr_type], VAL_INT
    jmp .done

.bi_close:
    call advance_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov rcx, IMP_DestroyWindow
    call emit_call_iat
    mov dword [last_expr_type], VAL_INT
    jmp .done

.bi_exit:
    call advance_tok
    call peek_type
    cmp eax, TOK_RPAREN
    je .ex_0
    call parse_expr
    call ensure_int
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    jmp .ex_go
.ex_0:
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
.ex_go:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, IMP_ExitProcess
    call emit_call_iat
    mov dword [last_expr_type], VAL_INT
    jmp .done

.bi_stoptimer:
    call advance_tok
    call peek_type
    cmp eax, TOK_RPAREN
    je .st_1
    call parse_expr
    call ensure_int
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    jmp .st_go
.st_1:
    mov cl, REG_RDX
    mov rdx, 1
    call emit_mov_reg_imm64
.st_go:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov rcx, IMP_KillTimer
    call emit_call_iat
    mov dword [last_expr_type], VAL_INT
    jmp .done

.bi_number:
    call advance_tok
    call parse_expr
    mov ecx, TOK_RPAREN
    call expect_tok
    call ensure_int
    jmp .done

.bi_float:
    call advance_tok
    call parse_expr
    mov ecx, TOK_RPAREN
    call expect_tok
    call ensure_float
    jmp .done

.bi_string:
    call advance_tok
    call parse_expr
    mov ecx, TOK_RPAREN
    call expect_tok
    call ensure_str
    jmp .done

.bi_len:
    call advance_tok
    call parse_expr
    mov ecx, TOK_RPAREN
    call expect_tok
    call ensure_str
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_lstrlenA
    call emit_call_iat
    mov dword [last_expr_type], VAL_INT
    jmp .done

.bi_random:
    mov ecx, TOK_LPAREN
    call expect_tok
    call peek_type
    cmp eax, TOK_RPAREN
    je .rnd_def
    call parse_expr
    call ensure_int
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    jmp .rnd_go
.rnd_def:
    mov cl, REG_RCX
    mov rdx, 100
    call emit_mov_reg_imm64
.rnd_go:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_RAND
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    jmp .done

.bi_ticks:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, IMP_GetTickCount64
    call emit_call_iat
    mov dword [last_expr_type], VAL_INT
    jmp .done

.bad_syntax:
    call peek_tok
    call diag_syntax_fatal

.done:
    mov dword [last_expr_is_const], 0
.done_keep_const:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; ----------------------------------------------------------------------------
; Nested Loop Stack Helpers for break / continue (max 32 nested loops, 16 jumps each)
; ----------------------------------------------------------------------------
loop_push:
    mov eax, [loop_depth]
    cmp eax, 32
    jae .lp_full
    lea rcx, [loop_brk_cnt]
    mov dword [rcx + rax*4], 0
    lea rcx, [loop_cnt_cnt]
    mov dword [rcx + rax*4], 0
    inc dword [loop_depth]
.lp_full:
    ret

; loop_add_break(rcx = patch_off)
loop_add_break:
    mov eax, [loop_depth]
    test eax, eax
    jz .done
    dec eax
    lea r8, [loop_brk_cnt]
    mov edx, [r8 + rax*4]
    cmp edx, 16
    jae .done
    mov r9d, eax
    shl r9d, 4
    add r9d, edx
    lea r10, [loop_brk_offs]
    mov [r10 + r9*4], ecx
    inc dword [r8 + rax*4]
.done:
    ret

; loop_add_cont(rcx = patch_off)
loop_add_cont:
    mov eax, [loop_depth]
    test eax, eax
    jz .done
    dec eax
    lea r8, [loop_cnt_cnt]
    mov edx, [r8 + rax*4]
    cmp edx, 16
    jae .done
    mov r9d, eax
    shl r9d, 4
    add r9d, edx
    lea r10, [loop_cnt_offs]
    mov [r10 + r9*4], ecx
    inc dword [r8 + rax*4]
.done:
    ret

loop_patch_conts_here:
    push rbx
    push r12
    push r13
    mov eax, [loop_depth]
    test eax, eax
    jz .done
    dec eax
    lea r8, [loop_cnt_cnt]
    mov r12d, [r8 + rax*4]
    mov dword [r8 + rax*4], 0
    mov ebx, eax
    shl ebx, 4
    xor r13d, r13d
.lp:
    cmp r13d, r12d
    jae .done
    lea r9d, [ebx + r13d]
    lea r10, [loop_cnt_offs]
    mov ecx, [r10 + r9*4]
    call patch_rel32_here
    inc r13d
    jmp .lp
.done:
    pop r13
    pop r12
    pop rbx
    ret

loop_pop_patch_breaks:
    push rbx
    push r12
    push r13
    mov eax, [loop_depth]
    test eax, eax
    jz .done
    dec eax
    mov [loop_depth], eax
    lea r8, [loop_brk_cnt]
    mov r12d, [r8 + rax*4]
    mov ebx, eax
    shl ebx, 4
    xor r13d, r13d
.lp:
    cmp r13d, r12d
    jae .done
    lea r9d, [ebx + r13d]
    lea r10, [loop_brk_offs]
    mov ecx, [r10 + r9*4]
    call patch_rel32_here
    inc r13d
    jmp .lp
.done:
    pop r13
    pop r12
    pop rbx
    ret

; ----------------------------------------------------------------------------
; Scoped defer Cleanup Helpers (Weimer & Necula, OOPSLA 2004)
; ----------------------------------------------------------------------------

; emit_run_defers() — replays deferred statements in LIFO order while preserving
; return value RAX and [last_expr_type]. Emits zero bytes if fn_defer_cnt == 0.
emit_run_defers:
    cmp dword [fn_defer_cnt], 0
    je .erd_noop
    cmp dword [in_defer], 0
    jne .erd_noop
    push r12
    push r13
    push r14
    push r15
    push qword [tok_cur]
    mov r15d, [last_expr_type]
    call emit_save_rax_temp
    mov r14d, eax               ; temp slot holding return value RAX
    mov dword [in_defer], 1
    mov r12d, [fn_defer_cnt]
.erd_lp:
    test r12d, r12d
    jz .erd_done
    dec r12d
    lea r13, [fn_defer_starts]
    mov rax, [r13 + r12*8]
    mov [tok_cur], rax
    push r12
    push r14
    push r15
    call parse_block_or_stmt
    pop r15
    pop r14
    pop r12
    jmp .erd_lp
.erd_done:
    mov dword [in_defer], 0
    mov cl, REG_RAX
    mov edx, r14d
    call emit_mov_reg_rbp
    call pop_temp
    mov [last_expr_type], r15d
    pop qword [tok_cur]
    pop r15
    pop r14
    pop r13
    pop r12
.erd_noop:
    ret

; record_line_entry(ecx = src_off) — appends (text_off, line) to compact PC-to-line table
record_line_entry:
    mov rax, [src_buf]
    cmp rax, [main_src_buf]
    jne .rle_done
    mov eax, [linetab_count]
    cmp eax, LINETAB_CAP - 1
    jae .rle_done
    call offset_to_line         ; eax = 1-based line number
    test eax, eax
    jz .rle_done
    cmp eax, [linetab_last_line]
    je .rle_done
    mov [linetab_last_line], eax
    mov rdx, [linetab_buf]
    mov ecx, [linetab_count]
    mov r8d, dword [text_len]
    mov [rdx + rcx*8 + 0], r8d  ; text_off
    mov [rdx + rcx*8 + 4], eax  ; line_num
    inc dword [linetab_count]
.rle_done:
    ret

; ----------------------------------------------------------------------------
; JS Statement & Block Parser
; ----------------------------------------------------------------------------
parse_block_or_stmt:
    call peek_type
    cmp eax, TOK_LBRACE
    je parse_block
    jmp parse_stmt

parse_block:
    push r12
    xor r12d, r12d              ; terminated flag (after return) for W0107
    mov ecx, TOK_LBRACE
    call expect_tok
.loop:
    call skip_semi
    call peek_type
    cmp eax, TOK_RBRACE
    je .done
    cmp eax, TOK_EOF
    je .eof_err
    test r12d, r12d
    jz .not_unreach
    ; W0107: Unreachable code after return!
    call peek_tok
    push rax
    call diag_reset_req
    pop rax
    mov dword [diag_req_sev], 0
    lea rcx, [wc_W0107]
    mov [diag_req_code], rcx
    lea rcx, [wm_unreachable]
    mov [diag_req_msg], rcx
    mov ecx, [rax + TOK.src_off]
    mov [diag_req_off], ecx
    mov ecx, [rax + TOK.span]
    mov [diag_req_span], ecx
    lea rcx, [el_unreachable]
    mov [diag_req_label], rcx
    lea rcx, [wh_unreachable]
    mov [diag_req_help], rcx
    call diag_emit
    xor r12d, r12d              ; warn once per unreachable block
.not_unreach:
    call peek_type
    cmp eax, KW_RETURN
    je .set_term
    cmp eax, KW_BREAK
    je .set_term
    cmp eax, KW_CONTINUE
    jne .do_st
.set_term:
    mov r12d, 1
.do_st:
    call parse_stmt
    jmp .loop
.done:
    call advance_tok
    pop r12
    ret
.eof_err:
    call peek_tok
    call diag_syntax_fatal
    pop r12
    ret

parse_stmt:
    push rbx
    push r12
    push r13
    push r14
    push r15

    call skip_semi
    call peek_tok
    ; Record compact PC-to-line mapping entry for crash stack traces
    cmp edx, TOK_EOF
    je .ps_disp
    cmp edx, KW_FUNCTION
    je .ps_disp
    cmp edx, KW_STRUCT
    je .ps_disp
    cmp edx, KW_EXTERN
    je .ps_disp
    cmp edx, KW_IMPORT
    je .ps_disp
    push rax
    push rdx
    mov ecx, [rax + TOK.src_off]
    call record_line_entry
    pop rdx
    pop rax
.ps_disp:
    cmp edx, KW_LET
    je .stmt_let
    cmp edx, KW_VAR
    je .stmt_let
    cmp edx, KW_CONST
    je .stmt_let
    cmp edx, KW_STATE
    je .stmt_let
    cmp edx, KW_FUNCTION
    je .stmt_fn
    cmp edx, KW_IF
    je .stmt_if
    cmp edx, KW_WHILE
    je .stmt_while
    cmp edx, KW_FOR
    je .stmt_for
    cmp edx, KW_BREAK
    je .stmt_break
    cmp edx, KW_CONTINUE
    je .stmt_continue
    cmp edx, KW_DEFER
    je .stmt_defer
    cmp edx, KW_RETURN
    je .stmt_ret
    cmp edx, KW_IMPORT
    je .stmt_import
    cmp edx, KW_EXTERN
    je .stmt_extern
    cmp edx, KW_STRUCT
    je .stmt_struct
    cmp edx, TOK_IDENT
    je .stmt_ident

    call parse_expr
    call skip_semi
    jmp .done

.stmt_struct:
    call parse_struct_def
    jmp .done

.stmt_extern:
    call parse_extern_fn
    jmp .done

; import "module.waml" [as ns];
; import { a, b as c } from std.crypto;  (or from "std/crypto" / "./mod.waml")
; import * as ns from std.win32;
.stmt_import:
    call advance_tok
    call peek_type
    cmp eax, TOK_LBRACE
    je .si_es6_named
    cmp eax, TOK_STAR
    je .si_es6_star
    ; Classic form: import "module.waml" [as ns];
    mov ecx, TOK_STR
    call expect_tok
    call peek_type
    cmp eax, KW_AS
    jne .si_done
    call advance_tok
    mov ecx, TOK_IDENT
    call expect_tok
    jmp .si_done
.si_es6_named:
    call advance_tok            ; consume '{'
.si_n_lp:
    call peek_type
    cmp eax, TOK_RBRACE
    je .si_n_rb
    cmp eax, TOK_EOF
    je .si_done
    mov ecx, TOK_IDENT
    call expect_tok
    call peek_type
    cmp eax, KW_AS
    jne .si_n_cm
    call advance_tok
    mov ecx, TOK_IDENT
    call expect_tok
.si_n_cm:
    call peek_type
    cmp eax, TOK_COMMA
    jne .si_n_lp
    call advance_tok
    jmp .si_n_lp
.si_n_rb:
    call advance_tok            ; consume '}'
    jmp .si_es6_from
.si_es6_star:
    call advance_tok            ; consume '*'
    mov ecx, KW_AS
    call expect_tok
    mov ecx, TOK_IDENT
    call expect_tok
.si_es6_from:
    ; Consume `from` identifier
    mov ecx, TOK_IDENT
    call expect_tok
    ; Module specifier: either TOK_STR ("std/crypto") or dotted IDENT (std.crypto)
    call peek_type
    cmp eax, TOK_STR
    jne .si_from_bare
    call advance_tok
    jmp .si_done
.si_from_bare:
    mov ecx, TOK_IDENT
    call expect_tok
.si_fb_dot:
    call peek_type
    cmp eax, TOK_DOT
    jne .si_done
    call advance_tok
    mov ecx, TOK_IDENT
    call expect_tok
    jmp .si_fb_dot
.si_done:
    call skip_semi
    jmp .done

.stmt_fn:
    call parse_fn_def
    jmp .done

; let / var / const / state name [: type[?]] = expr;
.stmt_let:
    xor r15d, r15d
    mov dword [cur_decl_state], 0
    cmp edx, KW_CONST
    jne .let_chk_state
    mov r15d, 1
    jmp .let_not_const
.let_chk_state:
    cmp edx, KW_STATE
    jne .let_not_const
    mov dword [cur_decl_state], 1
.let_not_const:
    call advance_tok
    call peek_tok
    cmp edx, TOK_IDENT
    jne .err_ident
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ; Optional TypeScript-style type annotation (: int | string | bool | array | map | ptr + optional ?)
    mov dword [cur_decl_has_type], 0
    mov dword [cur_decl_nullable], 0
    mov dword [cur_decl_elem_type], VAL_ANY
    mov dword [cur_decl_elem_sub], VAL_ANY
    call peek_type
    cmp eax, TOK_COLON
    jne .let_no_type
    call advance_tok
    call parse_type_annot       ; eax = VAL_*, edx = is_nullable
    mov [cur_decl_type], eax
    mov [cur_decl_nullable], edx
    mov dword [cur_decl_has_type], 1
.let_no_type:
    mov ecx, TOK_ASSIGN
    call expect_tok
    push r15
    push qword [cur_decl_state]
    push qword [cur_decl_has_type]
    push qword [cur_decl_type]
    push qword [cur_decl_nullable]
    push qword [cur_decl_elem_type]
    call parse_expr
    pop qword [cur_decl_elem_type]
    pop qword [cur_decl_nullable]
    pop qword [cur_decl_type]
    pop qword [cur_decl_has_type]
    pop qword [cur_decl_state]
    pop r15

    ; Compile-time Type Safety & Null Safety checks!
    cmp dword [cur_decl_has_type], 0
    je .let_inferred

    ; Explicit annotation: check null safety first
    cmp dword [last_expr_type], VAL_NULL
    jne .let_chk_nl_var
    cmp dword [cur_decl_nullable], 0
    jne .let_type_ok
    mov edx, r14d
    mov ecx, r13d
    call emit_err_null_nonnull
    jmp .let_type_ok
.let_chk_nl_var:
    cmp dword [last_expr_nullable], 0
    je .let_chk_compat
    cmp dword [cur_decl_nullable], 0
    jne .let_chk_compat
    mov edx, r14d
    mov ecx, r13d
    call emit_err_null_deref
.let_chk_compat:
    mov ecx, [cur_decl_type]
    mov edx, [last_expr_type]
    call types_compatible
    test eax, eax
    jnz .let_type_ok
    mov edx, r14d
    mov ecx, r13d
    call emit_err_type_mis
.let_type_ok:
    mov edx, [cur_decl_type]
    jmp .let_do_add

.let_inferred:
    ; Bare `let x = null;` without `: T?` is a compile-time null-safety error (E0315)!
    cmp dword [last_expr_type], VAL_NULL
    jne .let_inf_ok
    mov edx, r14d
    mov ecx, r13d
    call emit_err_null_nonnull
    mov dword [cur_decl_nullable], 1
    mov edx, VAL_INT
    jmp .let_do_add
.let_inf_ok:
    mov eax, [last_expr_nullable]
    mov [cur_decl_nullable], eax
    mov eax, [last_expr_elem_type]
    mov [cur_decl_elem_type], eax
    mov eax, [last_expr_elem_sub]
    mov [cur_decl_elem_sub], eax
    mov edx, [last_expr_type]

.let_do_add:
    push rdx
    mov rsi, r12
    mov rcx, r13
    call find_sym_in_cur_scope
    pop rdx
    test rax, rax
    jnz .let_reuse
    mov [cur_decl_const], r15d
    mov [cur_decl_off], r14d
    mov dword [cur_decl_is_param], 0
    mov rsi, r12
    mov rcx, r13
    call add_sym
.let_reuse:
    mov rbx, rax
    call emit_store_sym
    call skip_semi
    jmp .done

; Statement starting with identifier
.stmt_ident:
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]

    call peek_next_type
    cmp eax, TOK_ASSIGN
    je .var_assign
    cmp eax, TOK_PLUSEQ
    je .var_compound
    cmp eax, TOK_MINUSEQ
    je .var_compound
    cmp eax, TOK_STAREQ
    je .var_compound
    cmp eax, TOK_PLUSPLUS
    je .var_incdec
    cmp eax, TOK_MINUSMINUS
    je .var_incdec
    cmp eax, TOK_DOT
    je .ident_dot_stmt
    cmp eax, TOK_LBRACK
    je .arr_elem_assign

    ; Otherwise parse as expression (e.g. function call)
    call parse_expr
    call skip_semi
    jmp .done

; Array element assignment: arr[idx] = val;
.arr_elem_assign:
    mov rsi, r12
    mov rcx, r13
    call find_sym
    test rax, rax
    jz .undef_v
    mov rbx, rax
    cmp dword [rbx + SYM.is_nullable], 0
    je .aea_nn
    mov edx, r14d
    mov ecx, r13d
    call emit_err_null_deref
.aea_nn:
    call advance_tok            ; consume ident
    call advance_tok            ; consume '['
    call emit_load_sym          ; RAX = array handle
    call emit_save_rax_temp
    mov r12d, eax               ; temp1 = arr
    call parse_expr
    call ensure_int
    mov ecx, TOK_RBRACK
    call expect_tok
    mov ecx, TOK_ASSIGN
    call expect_tok
    call emit_save_rax_temp
    mov r13d, eax               ; temp2 = idx
    call parse_expr
    call get_cur_val_tag
    push rdx
    cmp dword [last_expr_type], VAL_STR
    jne .aea_store
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_STR_DUP
    call emit_call_rt
.aea_store:
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    pop rdx
    mov cl, REG_R9
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov edx, r13d
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    call pop_temp
    mov rcx, RT_ARR_SET
    call emit_call_rt
    call skip_semi
    jmp .done

.ident_dot_stmt:
    ; mem.*, ffi.*, uac.*, and daemon.* statements
    ident_is r12, r13, js_mem
    jnz .fb_do_expr
    ident_is r12, r13, js_ffi
    jnz .fb_do_expr
    ident_is r12, r13, js_uac
    jnz .fb_do_expr
    ident_is r12, r13, js_daemon
    jnz .fb_do_expr
    ident_is r12, r13, js_db
    jnz .fb_do_expr
    ident_is r12, r13, js_event
    jnz .fb_do_expr
    ident_is r12, r13, js_json
    jnz .fb_do_expr
    ident_is r12, r13, js_http
    jnz .fb_do_expr
    ident_is r12, r13, js_task
    jnz .fb_do_expr
    ident_is r12, r13, js_arena
    jnz .fb_do_expr
    ident_is r12, r13, js_env
    jnz .fb_do_expr
    ident_is r12, r13, js_fs
    jnz .fb_do_expr
    ident_is r12, r13, js_clipboard
    jnz .fb_do_expr
    ident_is r12, r13, js_process
    jnz .fb_do_expr
    ident_is r12, r13, js_crypto
    jnz .fb_do_expr
    ident_is r12, r13, js_reg
    jnz .fb_do_expr
    ident_is r12, r13, js_sys
    jnz .fb_do_expr
    ident_is r12, r13, js_time
    jnz .fb_do_expr
    ident_is r12, r13, js_path
    jnz .fb_do_expr
    ; Namespaced module statement call (e.g. math.logIt(...))
    mov rsi, r12
    mov rcx, r13
    call has_namespace
    test eax, eax
    jnz .fb_do_expr
    ; console.log(...)
    ident_is r12, r13, js_console
    jz .chk_win_title
    call advance_tok            ; consume 'console'
    call advance_tok            ; consume '.'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syn
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok
    ident_is r12, r13, js_log
    jz .bad_mem_stmt
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_PRINT_STR
    call emit_call_rt
    call skip_semi
    jmp .done

.chk_win_title:
    ; window.title = expr / document.title = expr
    ident_is r12, r13, js_window
    jnz .do_win_prop
    ident_is r12, r13, js_document
    jz .chk_ctrl_stmt
.do_win_prop:
    call advance_tok            ; consume 'window'/'document'
    call advance_tok            ; consume '.'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syn
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok
    ident_is r12, r13, ha_title
    jz .bad_mem_stmt
    mov ecx, TOK_ASSIGN
    call expect_tok
    call parse_expr
    call ensure_str
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov rcx, IMP_SetWindowTextW
    call emit_call_iat
    call skip_semi
    jmp .done

.chk_ctrl_stmt:
    mov rsi, r12
    mov rcx, r13
    call find_ctrl
    test rax, rax
    jnz .ctrl_stmt_hit
    ; Check modal <dialog id="..."> methods: dlg.open() / dlg.close()
    mov rsi, r12
    mov rcx, r13
    call find_dlg
    test rax, rax
    jz .fallback_expr
    mov rbx, rax                ; DLG*
    call advance_tok            ; consume dlg id
    call advance_tok            ; consume '.'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syn
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok
    ident_is r12, r13, js_open
    jnz .dlg_do_open
    ident_is r12, r13, js_close
    jnz .dlg_do_close
    jmp .bad_mem_stmt
.dlg_do_open:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, [rbx + DLG.index]
    call emit_mov_reg_imm32
    mov cl, REG_RDX
    mov rdx, [rbx + DLG.title_off]
    call emit_lea_rdata
    mov cl, REG_R8
    mov edx, [rbx + DLG.w]
    call emit_mov_reg_imm32
    mov cl, REG_R9
    mov edx, [rbx + DLG.h]
    call emit_mov_reg_imm32
    mov rcx, RT_DLG_OPEN
    call emit_call_rt
    call skip_semi
    jmp .done
.dlg_do_close:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_DLG_CLOSE
    call emit_call_rt
    call skip_semi
    jmp .done

.ctrl_stmt_hit:
    mov rbx, rax                ; CTRL*
    call advance_tok            ; consume ctrl id
    call advance_tok            ; consume '.'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syn
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ; Method call ctrl.method(...) or property write ctrl.prop = expr?
    call peek_type
    cmp eax, TOK_ASSIGN
    je .ctrl_prop_write
    cmp eax, TOK_LPAREN
    jne .bad_mem_stmt

    ; ctrl.add(expr) — check container compatibility (E0306)
    ident_is r12, r13, js_add
    jz .cm_rem
    call advance_tok
    call parse_expr
    mov ecx, TOK_RPAREN
    call expect_tok
    mov eax, [rbx + CTRL.kind]
    cmp eax, CTRL_LIST
    je .cm_add_ok
    cmp eax, CTRL_COMBO
    je .cm_add_ok
    cmp eax, CTRL_TAB
    je .cm_add_ok
    cmp eax, CTRL_TREE
    je .cm_add_ok
    cmp eax, CTRL_LVIEW
    je .cm_add_ok
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rcx, [ec_E0306]
    mov [diag_req_code], rcx
    lea rcx, [em_bad_ctrl_op]
    mov [diag_req_msg], rcx
    mov [diag_req_subj_ptr], r12
    mov [diag_req_subj_len], r13
    mov [diag_req_off], r14d
    mov [diag_req_span], r13d
    lea rcx, [el_bad_ctrl_op]
    mov [diag_req_label], rcx
    lea rcx, [eh_bad_ctrl_op]
    mov [diag_req_help], rcx
    call diag_emit
    call skip_semi
    jmp .done
.cm_add_ok:
    mov ecx, [rbx + CTRL.index]
    mov edx, [rbx + CTRL.kind]
    call emit_ctrl_add_str
    call skip_semi
    jmp .done

.cm_rem:
    ; ctrl.remove(idx) / ctrl.del(idx)
    ident_is r12, r13, js_remove
    jnz .do_cm_rem
    ident_is r12, r13, js_del
    jz .cm_clr
.do_cm_rem:
    call advance_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov ecx, [rbx + CTRL.kind]
    cmp ecx, CTRL_LIST
    je .rem_ok
    cmp ecx, CTRL_COMBO
    je .rem_ok
    cmp ecx, CTRL_TAB
    je .rem_ok
    cmp ecx, CTRL_LVIEW
    je .rem_ok
    lea rdx, [eh_bad_ctrl_op]
    call emit_err_ctrl_op
    call skip_semi
    jmp .done
.rem_ok:
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov eax, [rbx + CTRL.kind]
    mov rdx, 0x0182             ; LB_DELETESTRING
    cmp eax, CTRL_COMBO
    jne .rm_tab
    mov rdx, 0x0144             ; CB_DELETESTRING
    jmp .rm_go
.rm_tab:
    cmp eax, CTRL_TAB
    jne .rm_lv
    mov rdx, 0x1308             ; TCM_DELETEITEM
    jmp .rm_go
.rm_lv:
    cmp eax, CTRL_LVIEW
    jne .rm_go
    mov rdx, 0x1008             ; LVM_DELETEITEM
.rm_go:
    mov cl, REG_RDX
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    call skip_semi
    jmp .done

.cm_clr:
    ; ctrl.clear() or canvas.clear([rgb])
    ident_is r12, r13, js_clear
    jz .cm_show
    call advance_tok
    cmp dword [rbx + CTRL.kind], CTRL_CANVAS
    jne .cm_clr_list
    call peek_type
    cmp eax, TOK_RPAREN
    je .cm_clr_cv_def
    call parse_expr
    call ensure_int
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    jmp .cm_clr_cv_go
.cm_clr_cv_def:
    mov cl, REG_RDX
    mov edx, 0x00FFFFFF
    call emit_mov_reg_imm32
.cm_clr_cv_go:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_mov_reg_imm32
    mov rcx, RT_CANVAS_CLEAR
    call emit_call_rt
    call skip_semi
    jmp .done
.cm_clr_list:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov ecx, [rbx + CTRL.kind]
    cmp ecx, CTRL_RICHEDIT
    je .clr_txt_ctrl
    cmp ecx, CTRL_MEMO
    je .clr_txt_ctrl
    cmp ecx, CTRL_LIST
    je .clr_ok
    cmp ecx, CTRL_COMBO
    je .clr_ok
    cmp ecx, CTRL_TAB
    je .clr_ok
    cmp ecx, CTRL_TREE
    je .clr_ok
    cmp ecx, CTRL_LVIEW
    je .clr_ok
    lea rdx, [eh_ctrl_clear]
    call emit_err_ctrl_op
    call skip_semi
    jmp .done
.clr_txt_ctrl:
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_mov_reg_imm32
    mov cl, REG_RDX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    mov rcx, RT_SET_TEXT
    call emit_call_rt
    call skip_semi
    jmp .done
.clr_ok:
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov eax, [rbx + CTRL.kind]
    cmp eax, CTRL_TREE
    je .clr_tr
    mov rdx, 0x0184             ; LB_RESETCONTENT
    cmp eax, CTRL_COMBO
    jne .cl_tab
    mov rdx, 0x014B
    jmp .cl_go
.cl_tab:
    cmp eax, CTRL_TAB
    jne .cl_lv
    mov rdx, 0x1309
    jmp .cl_go
.cl_lv:
    cmp eax, CTRL_LVIEW
    jne .cl_go
    mov rdx, 0x1009
.cl_go:
    mov cl, REG_RDX
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    call skip_semi
    jmp .done
.clr_tr:
    mov cl, REG_RDX
    mov rdx, 0x1101
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov rdx, -65536
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    call skip_semi
    jmp .done

.cm_show:
    ident_is r12, r13, js_show
    jz .cm_hide
    call advance_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 5
    call emit_mov_reg_imm64
    mov rcx, IMP_ShowWindow
    call emit_call_iat
    call skip_semi
    jmp .done

.cm_hide:
    ident_is r12, r13, js_hide
    jz .cm_enable
    call advance_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_ShowWindow
    call emit_call_iat
    call skip_semi
    jmp .done

.cm_enable:
    ident_is r12, r13, js_enable
    jz .cm_disable
    call advance_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, IMP_EnableWindow
    call emit_call_iat
    call skip_semi
    jmp .done

.cm_disable:
    ident_is r12, r13, js_disable
    jz .cm_focus
    call advance_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_EnableWindow
    call emit_call_iat
    call skip_semi
    jmp .done

.cm_focus:
    ident_is r12, r13, js_focus
    jz .cm_tip
    call advance_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov rcx, IMP_SetFocus
    call emit_call_iat
    call skip_semi
    jmp .done

.cm_tip:
    ident_is r12, r13, ha_tip
    jz .cm_canvas_fillrect
    call advance_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov rcx, RT_ADD_TIP
    call emit_call_rt
    call skip_semi
    jmp .done

; --- 2D <canvas> Drawing Methods ---
.cm_canvas_fillrect:
    ident_is r12, r13, js_fillRect
    jz .cm_canvas_drawrect
    mov r15d, 1                 ; filled = 1
    jmp .cm_canvas_rect_go
.cm_canvas_drawrect:
    ident_is r12, r13, js_drawRect
    jz .cm_canvas_line
    xor r15d, r15d              ; filled = 0
.cm_canvas_rect_go:
    ; fillRect/drawRect(x, y, w, h, rgb) — ONLY valid on <canvas>
    cmp dword [rbx + CTRL.kind], CTRL_CANVAS
    je .cm_cv_rect_ok
    mov ecx, [rbx + CTRL.kind]
    lea rdx, [eh_ctrl_canvas]
    call emit_err_ctrl_op
.cm_cv_rect_ok:
    call advance_tok            ; '('
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; [rsp] = t_x
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_y
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_w
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_h
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    ; [rsp+0x30] = filled, [rsp+0x28] = rgb (rax), [rsp+0x20] = h
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ecx, 0x30
    mov edx, r15d
    call emit_mov_rsp_imm32
    pop rdx                     ; t_h
    mov cl, REG_RAX
    call emit_mov_reg_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    pop rdx                     ; t_w
    mov cl, REG_R9
    call emit_mov_reg_rbp
    pop rdx                     ; t_y
    mov cl, REG_R8
    call emit_mov_reg_rbp
    pop rdx                     ; t_x
    mov cl, REG_RDX
    call emit_mov_reg_rbp
    rept 4 { call pop_temp }
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_mov_reg_imm32
    mov rcx, RT_CANVAS_RECT
    call emit_call_rt
    call skip_semi
    jmp .done

.cm_canvas_line:
    ident_is r12, r13, js_drawLine
    jz .cm_canvas_circle
    ; drawLine(x1, y1, x2, y2, rgb) — ONLY valid on <canvas>
    cmp dword [rbx + CTRL.kind], CTRL_CANVAS
    je .cm_cv_line_ok
    mov ecx, [rbx + CTRL.kind]
    lea rdx, [eh_ctrl_canvas]
    call emit_err_ctrl_op
.cm_cv_line_ok:
    call advance_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_x1
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_y1
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_x2
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_y2
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg       ; rgb
    pop rdx
    mov cl, REG_RAX
    call emit_mov_reg_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg       ; y2
    pop rdx
    mov cl, REG_R9
    call emit_mov_reg_rbp       ; x2
    pop rdx
    mov cl, REG_R8
    call emit_mov_reg_rbp       ; y1
    pop rdx
    mov cl, REG_RDX
    call emit_mov_reg_rbp       ; x1
    rept 4 { call pop_temp }
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_mov_reg_imm32
    mov rcx, RT_CANVAS_LINE
    call emit_call_rt
    call skip_semi
    jmp .done

.cm_canvas_circle:
    ident_is r12, r13, js_fillCircle
    jz .cm_canvas_text
    ; fillCircle(cx, cy, r, rgb) — ONLY valid on <canvas>
    cmp dword [rbx + CTRL.kind], CTRL_CANVAS
    je .cm_cv_circ_ok
    mov ecx, [rbx + CTRL.kind]
    lea rdx, [eh_ctrl_canvas]
    call emit_err_ctrl_op
.cm_cv_circ_ok:
    call advance_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_cx
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_cy
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_r
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg       ; rgb
    pop rdx
    mov cl, REG_R9
    call emit_mov_reg_rbp       ; r
    pop rdx
    mov cl, REG_R8
    call emit_mov_reg_rbp       ; cy
    pop rdx
    mov cl, REG_RDX
    call emit_mov_reg_rbp       ; cx
    rept 3 { call pop_temp }
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_mov_reg_imm32
    mov rcx, RT_CANVAS_CIRCLE
    call emit_call_rt
    call skip_semi
    jmp .done

.cm_canvas_text:
    ident_is r12, r13, js_drawText
    jz .cm_canvas_image
    ; drawText(x, y, text, rgb) — ONLY valid on <canvas>
    cmp dword [rbx + CTRL.kind], CTRL_CANVAS
    je .cm_cv_txt_ok
    mov ecx, [rbx + CTRL.kind]
    lea rdx, [eh_ctrl_canvas]
    call emit_err_ctrl_op
.cm_cv_txt_ok:
    call advance_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_x
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_y
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    push rax                    ; t_text
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg       ; rgb
    pop rdx
    mov cl, REG_R9
    call emit_mov_reg_rbp       ; text
    pop rdx
    mov cl, REG_R8
    call emit_mov_reg_rbp       ; y
    pop rdx
    mov cl, REG_RDX
    call emit_mov_reg_rbp       ; x
    rept 3 { call pop_temp }
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_mov_reg_imm32
    mov rcx, RT_CANVAS_TEXT
    call emit_call_rt
    call skip_semi
    jmp .done

.cm_canvas_image:
    ident_is r12, r13, js_drawImage
    jz .cm_ui_ext_methods
    ; drawImage(x, y, w, h, path) — ONLY valid on <canvas>
    cmp dword [rbx + CTRL.kind], CTRL_CANVAS
    je .cm_cv_img_ok
    mov ecx, [rbx + CTRL.kind]
    lea rdx, [eh_ctrl_canvas]
    call emit_err_ctrl_op
.cm_cv_img_ok:
    call advance_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_x
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_y
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_w
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_h
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg       ; path
    pop rdx
    mov cl, REG_RAX
    call emit_mov_reg_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg       ; h
    pop rdx
    mov cl, REG_R9
    call emit_mov_reg_rbp       ; w
    pop rdx
    mov cl, REG_R8
    call emit_mov_reg_rbp       ; y
    pop rdx
    mov cl, REG_RDX
    call emit_mov_reg_rbp       ; x
    rept 4 { call pop_temp }
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_mov_reg_imm32
    mov rcx, RT_CANVAS_IMAGE
    call emit_call_rt
    call skip_semi
    jmp .done

.cm_ui_ext_methods:
    ; Check Tier 1 & Tier 2 control methods: addColumn, addRow, setCell, setChecked, setPart, setParts, addChild, expand, append
    ident_is r12, r13, js_addColumn
    jnz .cm_lv_addcol
    ident_is r12, r13, js_addRow
    jnz .cm_lv_addrow
    ident_is r12, r13, js_setCell
    jnz .cm_lv_setcell
    ident_is r12, r13, js_setChecked
    jnz .cm_lv_setchecked
    ident_is r12, r13, js_setPart
    jnz .cm_sb_setpart
    ident_is r12, r13, js_setParts
    jnz .cm_sb_setparts
    ident_is r12, r13, js_addChild
    jnz .cm_tr_addchild
    ident_is r12, r13, js_expand
    jnz .cm_tr_expand
    ident_is r12, r13, js_append
    jnz .cm_re_append
    jmp .bad_mem_stmt

.cm_lv_setchecked:
    ; tbl.setChecked(row, bool)
    call advance_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    pop rdx
    mov cl, REG_RDX
    call emit_mov_reg_rbp
    call pop_temp
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov rcx, RT_LVIEW_SET_CHECK
    call emit_call_rt
    call skip_semi
    jmp .done

.cm_sb_setpart:
    ; sb.setPart(idx, text)
    call advance_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    pop rdx
    mov cl, REG_RDX
    call emit_mov_reg_rbp
    call pop_temp
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov rcx, RT_STATUS_SET_PART
    call emit_call_rt
    call skip_semi
    jmp .done

.cm_sb_setparts:
    ; sb.setParts("200,120,-1")
    call advance_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov rcx, RT_STATUS_SET_PARTS
    call emit_call_rt
    call skip_semi
    jmp .done

.cm_lv_addcol:
    ; tbl.addColumn(title [, width])
    call advance_tok            ; '('
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    push rax                    ; t_title
    call peek_type
    cmp eax, TOK_COMMA
    jne .cm_lvc_defw
    call advance_tok
    call parse_expr
    call ensure_int
    mov cl, REG_R9
    mov dl, REG_RAX
    call emit_mov_reg_reg
    jmp .cm_lvc_go
.cm_lvc_defw:
    mov cl, REG_R9
    mov edx, 120
    call emit_mov_reg_imm32
.cm_lvc_go:
    mov ecx, TOK_RPAREN
    call expect_tok
    pop rdx
    mov cl, REG_R8
    call emit_mov_reg_rbp
    call pop_temp
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, -1                 ; auto-append column index
    call emit_mov_reg_imm64
    mov rcx, RT_LVIEW_ADD_COL
    call emit_call_rt
    call skip_semi
    jmp .done

.cm_lv_addrow:
    ; tbl.addRow(arr)
    call advance_tok
    call parse_expr
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov rcx, RT_LVIEW_ADD_ROW
    call emit_call_rt
    call skip_semi
    jmp .done

.cm_lv_setcell:
    ; tbl.setCell(row, col, text)
    call advance_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_row
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax                    ; t_col
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_R9
    mov dl, REG_RAX
    call emit_mov_reg_reg
    pop rdx
    mov cl, REG_R8
    call emit_mov_reg_rbp
    pop rdx
    mov cl, REG_RDX
    call emit_mov_reg_rbp
    call pop_temp
    call pop_temp
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov rcx, RT_LVIEW_SET_CELL
    call emit_call_rt
    call skip_semi
    jmp .done

.cm_tr_addchild:
    ; tree.addChild(parent, text)
    call advance_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    push rax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    pop rdx
    mov cl, REG_RDX
    call emit_mov_reg_rbp
    call pop_temp
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov rcx, RT_TREE_ADD_CHILD
    call emit_call_rt
    call skip_semi
    jmp .done

.cm_tr_expand:
    ; tree.expand(hItem)
    call advance_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov rcx, RT_TREE_EXPAND
    call emit_call_rt
    call skip_semi
    jmp .done

.cm_re_append:
    ; ed.append(text [, rgb])
    call advance_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    push rax                    ; t_text
    call peek_type
    cmp eax, TOK_COMMA
    jne .cm_re_defc
    call advance_tok
    call parse_expr
    call ensure_int
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    jmp .cm_re_go
.cm_re_defc:
    mov cl, REG_R8
    mov rdx, -1                 ; default color
    call emit_mov_reg_imm64
.cm_re_go:
    mov ecx, TOK_RPAREN
    call expect_tok
    pop rdx
    mov cl, REG_RDX
    call emit_mov_reg_rbp
    call pop_temp
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov rcx, RT_RICHEDIT_APPEND
    call emit_call_rt
    call skip_semi
    jmp .done

.bad_mem_stmt:
    call emit_err_bad_member
    ; Skip optional (...) or = expr to recover cleanly
    call peek_type
    cmp eax, TOK_LPAREN
    je .bm_skip_call
    cmp eax, TOK_ASSIGN
    jne .bm_end
    call advance_tok
    call parse_expr
    jmp .bm_end
.bm_skip_call:
    call advance_tok
.bm_lp:
    call peek_type
    cmp eax, TOK_RPAREN
    je .bm_rp
    cmp eax, TOK_EOF
    je .bm_end
    call advance_tok
    jmp .bm_lp
.bm_rp:
    call advance_tok
.bm_end:
    call skip_semi
    jmp .done

.ctrl_prop_write:
    ; img.src = path (ONLY valid on <img>!)
    ident_is r12, r13, ha_src
    jz .cpw_not_src
    cmp dword [rbx + CTRL.kind], CTRL_IMG
    je .cpw_src_ok
    mov ecx, [rbx + CTRL.kind]
    lea rdx, [ah_src]
    call emit_err_ctrl_op
.cpw_src_ok:
    call advance_tok            ; '='
    call parse_expr
    call ensure_str
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_mov_reg_imm32
    mov rcx, RT_IMG_SET_SRC
    call emit_call_rt
    call skip_semi
    jmp .done
.cpw_not_src:
    ; prog.indeterminate = bool (ONLY valid on <progress>!)
    ident_is r12, r13, js_indeterminate
    jz .cpw_not_indet
    cmp dword [rbx + CTRL.kind], CTRL_BAR
    je .cpw_ind_ok
    mov ecx, [rbx + CTRL.kind]
    lea rdx, [ah_indet]
    call emit_err_ctrl_op
.cpw_ind_ok:
    call advance_tok            ; '='
    call parse_expr
    call ensure_int
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_mov_reg_imm32
    mov rcx, RT_PROG_MARQUEE
    call emit_call_rt
    call skip_semi
    jmp .done
.cpw_not_indet:
    ; Validate property compatibility per control kind!
    ident_is r12, r13, ha_text
    jnz .cpw_chk_val
    ident_is r12, r13, ha_value
    jnz .cpw_chk_val
    ident_is r12, r13, js_checked
    jnz .cpw_chk_bool
    ident_is r12, r13, js_index
    jnz .cpw_chk_idx
    ident_is r12, r13, js_selected
    jnz .cpw_chk_idx
    ident_is r12, r13, js_selectedIndex
    jnz .cpw_chk_idx
    call emit_err_bad_member
    jmp .cpw_ok
.cpw_chk_val:
    mov ecx, [rbx + CTRL.kind]
    cmp ecx, CTRL_IMG
    je .cpw_bad_val
    cmp ecx, CTRL_CANVAS
    je .cpw_bad_val
    cmp ecx, CTRL_SEP
    jne .cpw_ok
.cpw_bad_val:
    lea rdx, [eh_ctrl_text]
    call emit_err_ctrl_op
    jmp .cpw_ok
.cpw_chk_bool:
    mov ecx, [rbx + CTRL.kind]
    cmp ecx, CTRL_CHK
    je .cpw_ok
    cmp ecx, CTRL_RADIO
    je .cpw_ok
    cmp ecx, CTRL_TOGGLE
    je .cpw_ok
    lea rdx, [ah_checked]
    call emit_err_ctrl_op
    jmp .cpw_ok
.cpw_chk_idx:
    mov ecx, [rbx + CTRL.kind]
    cmp ecx, CTRL_LIST
    je .cpw_ok
    cmp ecx, CTRL_COMBO
    je .cpw_ok
    cmp ecx, CTRL_TAB
    je .cpw_ok
    cmp ecx, CTRL_LVIEW
    je .cpw_ok
    lea rdx, [eh_ctrl_idx]
    call emit_err_ctrl_op
.cpw_ok:
    call advance_tok            ; consume '='
    ; Special-case cb.text = str on <select editable> (CTRL_COMBO) -> RT_SET_TEXT
    cmp dword [rbx + CTRL.kind], CTRL_COMBO
    jne .cpw_std_set
    ident_is r12, r13, ha_text
    jz .cpw_std_set
    call parse_expr
    call ensure_str
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    movsxd rdx, dword [rbx + CTRL.index]
    call emit_mov_reg_imm64
    mov rcx, RT_SET_TEXT
    call emit_call_rt
    call skip_semi
    jmp .done
.cpw_std_set:
    call parse_expr
    mov ecx, [rbx + CTRL.index]
    mov edx, [rbx + CTRL.kind]
    call emit_ctrl_set_val
    call skip_semi
    jmp .done

.fallback_expr:
    ; Check if ident.prop = expr where ident is a struct var or NOT a control/known var
    mov rsi, r12
    mov rcx, r13
    call find_sym
    test rax, rax
    jz .fb_undef
    mov rbx, rax
    cmp dword [rbx + SYM.vtype], VAL_STRUCT
    jne .fb_do_expr
    ; Check if structVar.field = expr (peek 3 tokens ahead: ident . field =)
    mov rdx, [tok_cur]
    add rdx, 3
    cmp rdx, [tok_count]
    jae .fb_do_expr
    imul rax, rdx, TOK_SIZE
    add rax, [tok_buf]
    cmp dword [rax + TOK.type], TOK_ASSIGN
    jne .fb_do_expr
    ; Struct field mutation: s.field = expr;
    call advance_tok            ; consume ident
    call advance_tok            ; consume '.'
    call peek_tok
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok            ; consume field
    call advance_tok            ; consume '='
    mov ecx, [rbx + SYM.elem_type]
    mov rsi, r12
    mov rdx, r13
    call find_struct_field
    test rax, rax
    jnz .sf_found
    mov ecx, [rbx + SYM.elem_type]
    call emit_err_struct_field
    call parse_expr
    call skip_semi
    jmp .done
.sf_found:
    mov r15, rax                ; FIELD*
    push rbx                    ; preserve struct SYM* for reactive state sync
    call emit_load_sym          ; RAX = struct ptr
    call emit_save_rax_temp
    push rax                    ; [rsp] = ptr_temp
    push r15
    push r14
    call parse_expr
    pop r14
    pop r15
    ; Check type compatibility
    mov ecx, [r15 + FIELD.vtype]
    mov edx, [last_expr_type]
    call types_compatible
    test eax, eax
    jnz .sf_t_ok
    mov edx, r14d
    mov ecx, dword [r15 + FIELD.name_len]
    call emit_err_type_mis
.sf_t_ok:
    cmp dword [r15 + FIELD.vtype], VAL_FLOAT
    jne .sf_chk_str
    call ensure_float
    jmp .sf_raw_store
.sf_chk_str:
    cmp dword [r15 + FIELD.vtype], VAL_STR
    jne .sf_raw_store
    call ensure_str
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_STR_DUP
    call emit_call_rt
    ; Save new_str, free old_str at [ptr + off], store new_str
    call emit_save_rax_temp
    push rax                    ; [rsp] = new_str_temp, [rsp+8] = ptr_temp
    mov cl, REG_RAX
    mov edx, [rsp + 8]
    call emit_mov_reg_rbp       ; ptr
    mov al, 0x48
    call emit_b
    mov ax, 0x888B              ; mov rcx, [rax + disp32]
    call emit_w
    mov eax, [r15 + FIELD.offset]
    call emit_d
    mov rcx, RT_STR_FREE
    call emit_call_rt
    pop rdx                     ; new_str_temp
    mov cl, REG_RAX
    call emit_mov_reg_rbp
    call pop_temp
.sf_raw_store:
    pop rdx                     ; ptr_temp
    mov cl, REG_RCX
    call emit_mov_reg_rbp
    call pop_temp
    ; mov [rcx + FIELD.offset], rax -> 48 89 81 disp32
    mov al, 0x48
    call emit_b
    mov ax, 0x8189
    call emit_w
    mov eax, [r15 + FIELD.offset]
    call emit_d
    pop rbx                     ; restore struct SYM*
    call emit_maybe_sync_state
    call skip_semi
    jmp .done
.fb_undef:
    call emit_err_undef_var
    ; Skip to ';' or '}' to recover
.fb_skip:
    call peek_type
    cmp eax, TOK_SEMI
    je .fb_skip_end
    cmp eax, TOK_RBRACE
    je .done
    cmp eax, TOK_EOF
    je .done
    call advance_tok
    jmp .fb_skip
.fb_skip_end:
    call skip_semi
    jmp .done
.fb_do_expr:
    call parse_expr
    call skip_semi
    jmp .done

; name = expr;
.var_assign:
    call advance_tok
    call advance_tok
    call parse_expr
    mov rsi, r12
    mov rcx, r13
    call find_sym
    test rax, rax
    jz .undef_v
    mov rbx, rax
    mov edx, r14d
    mov ecx, r13d
    call check_const_assign
    ; Compile-time Type Safety & Null Safety check on reassignment!
    cmp dword [last_expr_type], VAL_NULL
    jne .va_chk_nl
    cmp dword [rbx + SYM.is_nullable], 0
    jne .va_store
    mov edx, r14d
    mov ecx, r13d
    call emit_err_null_nonnull
    jmp .va_store
.va_chk_nl:
    cmp dword [last_expr_nullable], 0
    je .va_chk_t
    cmp dword [rbx + SYM.is_nullable], 0
    jne .va_chk_t
    mov edx, r14d
    mov ecx, r13d
    call emit_err_null_deref
.va_chk_t:
    mov ecx, [rbx + SYM.vtype]
    mov edx, [last_expr_type]
    call types_compatible
    test eax, eax
    jnz .va_store
    mov edx, r14d
    mov ecx, r13d
    call emit_err_type_mis
.va_store:
    call emit_store_sym
    call skip_semi
    jmp .done

; name += expr / -= expr / *= expr
.var_compound:
    call advance_tok
    call peek_type
    mov r15d, eax
    call advance_tok
    mov rsi, r12
    mov rcx, r13
    call find_sym
    test rax, rax
    jz .undef_v
    mov rbx, rax
    mov edx, r14d
    mov ecx, r13d
    call check_const_assign
    call emit_load_sym
    call emit_save_rax_temp
    mov r12d, eax
    push rbx
    call parse_expr
    pop rbx
    cmp r15d, TOK_PLUSEQ
    je .vc_add
    cmp r15d, TOK_MINUSEQ
    je .vc_sub
    call ensure_int
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    lea rsi, [blob_mul]
    mov rcx, blob_mul_end - blob_mul
    call emit_bytes
    mov dword [last_expr_type], VAL_INT
    call emit_store_sym
    call skip_semi
    jmp .done
.vc_sub:
    call ensure_int
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    lea rsi, [blob_sub]
    mov rcx, blob_sub_end - blob_sub
    call emit_bytes
    mov dword [last_expr_type], VAL_INT
    call emit_store_sym
    call skip_semi
    jmp .done
.vc_add:
    cmp dword [rbx + SYM.vtype], VAL_STR
    je .vc_strcat
    call ensure_int
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    lea rsi, [blob_add]
    mov rcx, blob_add_end - blob_add
    call emit_bytes
    mov dword [last_expr_type], VAL_INT
    call emit_store_sym
    call skip_semi
    jmp .done
.vc_strcat:
    call ensure_str
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_STRCAT
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    call emit_store_sym
    call skip_semi
    jmp .done

; name++ / name--
.var_incdec:
    call advance_tok
    call peek_type
    mov r15d, eax
    call advance_tok
    mov rsi, r12
    mov rcx, r13
    call find_sym
    test rax, rax
    jz .undef_v
    mov rbx, rax
    mov edx, r14d
    mov ecx, r13d
    call check_const_assign
    call emit_load_sym
    cmp r15d, TOK_PLUSPLUS
    je .do_inc
    lea rsi, [blob_dec_rax]
    mov rcx, blob_dec_rax_end - blob_dec_rax
    call emit_bytes
    jmp .inc_store
.do_inc:
    lea rsi, [blob_inc_rax]
    mov rcx, blob_inc_rax_end - blob_inc_rax
    call emit_bytes
.inc_store:
    mov dword [last_expr_type], VAL_INT
    call emit_store_sym
    call skip_semi
    jmp .done

.undef_v:
    call emit_err_undef_var
    call skip_semi
    jmp .done

; if (cond) { ... } [else if (cond) { ... }]* [else { ... }]
.stmt_if:
    call advance_tok
    sub rsp, 128
    xor r14d, r14d
.if_branch:
    ; Optional '(' around condition
    call peek_type
    xor r15d, r15d
    cmp eax, TOK_LPAREN
    jne .if_cond
    mov r15d, 1
    call advance_tok
.if_cond:
    call parse_expr
    call ensure_int
    test r15d, r15d
    jz .if_body
    mov ecx, TOK_RPAREN
    call expect_tok
.if_body:
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    call parse_block_or_stmt
    call skip_semi
    call peek_type
    cmp eax, KW_ELSE
    jne .if_no_else
    call emit_jmp_placeholder
    mov [rsp + r14*8], rax
    inc r14d
    mov rcx, r12
    call patch_rel32_here
    call advance_tok            ; consume 'else'
    call peek_type
    cmp eax, KW_IF
    jne .if_else_body
    call advance_tok            ; consume 'if'
    jmp .if_branch
.if_else_body:
    call parse_block_or_stmt
    jmp .if_patch_ends
.if_no_else:
    mov rcx, r12
    call patch_rel32_here
.if_patch_ends:
    test r14d, r14d
    jz .if_done
    dec r14d
    mov rcx, [rsp + r14*8]
    call patch_rel32_here
    jmp .if_patch_ends
.if_done:
    add rsp, 128
    jmp .done

; break; / continue; (E0317 if outside any loop)
.stmt_break:
    mov r14d, [rax + TOK.src_off]
    mov r15d, 5
    xor ebx, ebx                ; 0 = break
    jmp .stmt_loop_jmp
.stmt_continue:
    mov r14d, [rax + TOK.src_off]
    mov r15d, 8
    mov ebx, 1                  ; 1 = continue
.stmt_loop_jmp:
    call advance_tok
    cmp dword [loop_depth], 0
    jne .slj_ok
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0317]
    mov [diag_req_code], rax
    lea rax, [em_loop_ctrl]
    mov [diag_req_msg], rax
    mov [diag_req_off], r14d
    mov [diag_req_span], r15d
    lea rax, [el_loop_ctrl]
    mov [diag_req_label], rax
    lea rax, [eh_loop_ctrl]
    mov [diag_req_help], rax
    call diag_emit
    call skip_semi
    jmp .done
.slj_ok:
    call emit_jmp_placeholder
    mov rcx, rax
    test ebx, ebx
    jnz .slj_cont
    call loop_add_break
    call skip_semi
    jmp .done
.slj_cont:
    call loop_add_cont
    call skip_semi
    jmp .done

; while (cond) { ... }
.stmt_while:
    call advance_tok
    mov r12, [text_len]
    call peek_type
    xor r15d, r15d
    cmp eax, TOK_LPAREN
    jne .wh_cond
    mov r15d, 1
    call advance_tok
.wh_cond:
    call parse_expr
    call ensure_int
    test r15d, r15d
    jz .wh_body
    mov ecx, TOK_RPAREN
    call expect_tok
.wh_body:
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    call loop_push
    call parse_block_or_stmt
    call loop_patch_conts_here
    mov rcx, r12
    call emit_jmp_to
    mov rcx, r13
    call patch_rel32_here
    call loop_pop_patch_breaks
    jmp .done

; Standard JS for (init; cond; step) { body } AND for (let|const|var x [: T] of arr) { body }
.stmt_for:
    call advance_tok
    mov ecx, TOK_LPAREN
    call expect_tok
    ; Lookahead for `for (let|var|const ident [: Type] of expr)`
    call peek_type
    cmp eax, KW_LET
    je .for_chk_of
    cmp eax, KW_VAR
    je .for_chk_of
    cmp eax, KW_CONST
    jne .for_std_init
.for_chk_of:
    mov rdx, [tok_cur]
    inc rdx
    cmp rdx, [tok_count]
    jae .for_std_init
    imul rax, rdx, TOK_SIZE
    add rax, [tok_buf]
    cmp dword [rax + TOK.type], TOK_IDENT
    jne .for_std_init
    inc rdx
    cmp rdx, [tok_count]
    jae .for_std_init
    imul rax, rdx, TOK_SIZE
    add rax, [tok_buf]
    ; Skip optional `: Type [[]] [?]`
    cmp dword [rax + TOK.type], TOK_COLON
    jne .for_chk_of_kw
    inc rdx                     ; past ':'
    cmp rdx, [tok_count]
    jae .for_std_init
    inc rdx                     ; past Type ident
    cmp rdx, [tok_count]
    jae .for_std_init
    imul rax, rdx, TOK_SIZE
    add rax, [tok_buf]
    cmp dword [rax + TOK.type], TOK_LBRACK
    jne .for_chk_of_q
    add rdx, 2                  ; past '[]'
    cmp rdx, [tok_count]
    jae .for_std_init
    imul rax, rdx, TOK_SIZE
    add rax, [tok_buf]
.for_chk_of_q:
    cmp dword [rax + TOK.type], TOK_QUESTION
    jne .for_chk_of_kw
    inc rdx
    cmp rdx, [tok_count]
    jae .for_std_init
    imul rax, rdx, TOK_SIZE
    add rax, [tok_buf]
.for_chk_of_kw:
    cmp dword [rax + TOK.type], KW_OF
    je .stmt_for_of

.for_std_init:
    ; 1. Init statement (unless empty ';')
    call peek_type
    cmp eax, TOK_SEMI
    je .for_init_empty
    call parse_stmt             ; consumes trailing ';' via skip_semi
    jmp .for_cond
.for_init_empty:
    call advance_tok
.for_cond:
    mov r12, [text_len]         ; cond_label
    call peek_type
    cmp eax, TOK_SEMI
    je .for_cond_true
    call parse_expr
    call ensure_int
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax                ; exit_patch
    mov ecx, TOK_SEMI
    call expect_tok
    jmp .for_scan_step
.for_cond_true:
    call advance_tok
    xor r13, r13                ; no exit patch
.for_scan_step:
    ; Save step token start (r14), scan past step to matching ')'
    mov r14, [tok_cur]
    xor ebx, ebx                ; paren nesting
.fs_lp:
    call peek_type
    cmp eax, TOK_EOF
    je .bad_syn
    cmp eax, TOK_LPAREN
    je .fs_inc
    cmp eax, TOK_RPAREN
    je .fs_dec
    call advance_tok
    jmp .fs_lp
.fs_inc:
    inc ebx
    call advance_tok
    jmp .fs_lp
.fs_dec:
    test ebx, ebx
    jz .fs_found_rp
    dec ebx
    call advance_tok
    jmp .fs_lp
.fs_found_rp:
    mov r15, [tok_cur]          ; token index of ')'
    call advance_tok            ; now at body start!
    ; Parse body (preserve r12, r13, r14, r15)
    push r12
    push r13
    push r14
    push r15
    call loop_push
    call parse_block_or_stmt
    call loop_patch_conts_here  ; continue jumps RIGHT BEFORE step!
    pop r15
    pop r14
    pop r13
    pop r12
    ; Save after-body cursor, jump back to step tokens, emit step, restore cursor!
    push qword [tok_cur]
    cmp r14, r15
    je .for_no_step
    mov [tok_cur], r14
    push r12
    push r13
    call parse_stmt
    pop r13
    pop r12
.for_no_step:
    pop qword [tok_cur]
    mov rcx, r12
    call emit_jmp_to
    test r13, r13
    jz .for_pop_brk
    mov rcx, r13
    call patch_rel32_here
.for_pop_brk:
    call loop_pop_patch_breaks
    jmp .done

; for (let|const|var item [: T] of arrayExpr) { body }
.stmt_for_of:
    call peek_type
    xor r15d, r15d
    cmp eax, KW_CONST
    jne .fo_nc
    mov r15d, 1
.fo_nc:
    call advance_tok            ; consume let/var/const
    call peek_tok
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok            ; consume item ident

    ; Optional explicit type annotation `: T`
    mov dword [cur_decl_has_type], 0
    mov dword [cur_decl_nullable], 0
    mov dword [cur_decl_elem_type], VAL_ANY
    mov dword [cur_decl_elem_sub], VAL_ANY
    call peek_type
    cmp eax, TOK_COLON
    jne .fo_of
    call advance_tok
    call parse_type_annot
    mov [cur_decl_type], eax
    mov [cur_decl_nullable], edx
    mov dword [cur_decl_has_type], 1
.fo_of:
    mov ecx, KW_OF
    call expect_tok
    push r15
    push qword [cur_decl_has_type]
    push qword [cur_decl_type]
    push qword [cur_decl_nullable]
    push qword [cur_decl_elem_type]
    call parse_expr             ; RAX = array handle
    pop qword [cur_decl_elem_type]
    pop qword [cur_decl_nullable]
    pop qword [cur_decl_type]
    pop qword [cur_decl_has_type]
    pop r15
    mov ecx, TOK_RPAREN
    call expect_tok

    ; Check iterable is an array
    cmp dword [last_expr_type], VAL_ARRAY
    je .fo_arr_ok
    mov edx, r14d
    mov ecx, r13d
    call emit_err_type_mis
.fo_arr_ok:
    ; Save array handle & loop index in two temp slots
    call emit_save_rax_temp
    push rax                    ; [rsp] = arr_slot (later popped)
    call push_temp
    push rax                    ; [rsp] = idx_slot, [rsp+8] = arr_slot
    mov ecx, eax
    xor edx, edx
    call emit_mov_rbp_q_imm     ; idx = 0

    ; Determine loop variable type (explicit annotation OR inferred from T[] / Task[])
    cmp dword [cur_decl_has_type], 0
    jne .fo_use_explicit
    mov eax, [last_expr_elem_type]
    cmp eax, VAL_STRUCT
    je .fo_inf_struct
    cmp eax, VAL_ANY
    je .fo_inf_int
    mov edx, eax
    mov dword [cur_decl_elem_type], VAL_ANY
    mov dword [cur_decl_elem_sub], VAL_ANY
    jmp .fo_add_sym
.fo_inf_struct:
    mov edx, VAL_STRUCT
    mov eax, [last_expr_elem_sub]
    mov [cur_decl_elem_type], eax
    mov dword [cur_decl_elem_sub], VAL_ANY
    jmp .fo_add_sym
.fo_inf_int:
    mov edx, VAL_INT
    mov dword [cur_decl_elem_type], VAL_ANY
    mov dword [cur_decl_elem_sub], VAL_ANY
    jmp .fo_add_sym
.fo_use_explicit:
    mov edx, [cur_decl_type]

.fo_add_sym:
    push rdx
    mov rsi, r12
    mov rcx, r13
    call find_sym_in_cur_scope
    pop rdx
    test rax, rax
    jnz .fo_sym_ok
    mov [cur_decl_const], r15d
    mov [cur_decl_off], r14d
    mov dword [cur_decl_is_param], 0
    mov rsi, r12
    mov rcx, r13
    call add_sym
    ; Zero new local slot before loop so 0-iteration VAL_STR drops safely
    cmp dword [rax + SYM.is_local], 0
    je .fo_sym_ok
    push rax
    mov ecx, dword [rax + SYM.offset]
    xor edx, edx
    call emit_mov_rbp_q_imm
    pop rax
.fo_sym_ok:
    mov rbx, rax                ; rbx = SYM* for item
    pop r15                     ; r15d = idx_slot
    pop r14                     ; r14d = arr_slot

    ; Guard null array pointer before loop
    mov cl, REG_RAX
    mov edx, r14d
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; [rsp] = null_exit_patch

    ; Loop condition: idx < [arr] (arr.length)
    mov r12, [text_len]         ; cond_label
    mov cl, REG_RAX
    mov edx, r14d
    call emit_mov_reg_rbp
    ; mov rax, [rax] (array length)
    mov al, 0x48
    call emit_b
    mov ax, 0x008B
    call emit_w
    mov cl, REG_RCX
    mov edx, r15d
    call emit_mov_reg_rbp       ; rcx = idx
    call emit_cmp_rcx_rax       ; cmp idx, len
    mov cl, CC_GE
    call emit_jcc_placeholder
    mov r13, rax                ; exit_patch

    ; Fetch element: RT_ARR_GET(arr, idx) -> RAX
    mov cl, REG_RCX
    mov edx, r14d
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, r15d
    call emit_mov_reg_rbp
    mov rcx, RT_ARR_GET
    call emit_call_rt

    ; Guard null string element -> ""
    cmp dword [rbx + SYM.vtype], VAL_STR
    jne .fo_store_item
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    pop rcx
    call patch_rel32_here
.fo_store_item:
    mov eax, [rbx + SYM.vtype]
    mov [last_expr_type], eax
    mov dword [last_expr_nullable], 0
    call emit_store_sym

    ; Body with break/continue support
    push r12
    push r13
    push r14
    push r15
    call loop_push
    call parse_block_or_stmt
    call loop_patch_conts_here  ; continue jumps to idx++!
    pop r15
    pop r14
    pop r13
    pop r12

    ; idx++
    mov cl, REG_RAX
    mov edx, r15d
    call emit_mov_reg_rbp
    lea rsi, [blob_inc_rax]
    mov rcx, blob_inc_rax_end - blob_inc_rax
    call emit_bytes
    mov ecx, r15d
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov rcx, r12
    call emit_jmp_to
    mov rcx, r13
    call patch_rel32_here
    call loop_pop_patch_breaks
    pop rcx                     ; null_exit_patch
    call patch_rel32_here
    call pop_temp               ; idx_slot
    call pop_temp               ; arr_slot
    jmp .done

; defer stmt; | defer { ... } — lexical LIFO cleanup on function/handler return
.stmt_defer:
    mov r14d, [rax + TOK.src_off]
    call advance_tok            ; consume 'defer'
    cmp dword [cur_scope], 0
    je .df_bad
    cmp dword [in_defer], 0
    jne .df_bad
    mov eax, [fn_defer_cnt]
    cmp eax, DEFER_CAP
    jae .df_bad
    mov rcx, [tok_cur]
    lea rdx, [fn_defer_starts]
    mov [rdx + rax*8], rcx
    inc dword [fn_defer_cnt]
    jmp .df_skip
.df_bad:
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0318]
    mov [diag_req_code], rax
    lea rax, [em_bad_defer]
    mov [diag_req_msg], rax
    mov [diag_req_off], r14d
    mov dword [diag_req_span], 5
    lea rax, [el_bad_defer]
    mov [diag_req_label], rax
    lea rax, [eh_bad_defer]
    mov [diag_req_help], rax
    call diag_emit
.df_skip:
    ; Scan past deferred block `{ ... }` or single statement up to `;`
    call peek_type
    cmp eax, TOK_LBRACE
    jne .df_skip_stmt
    call advance_tok
    mov ebx, 1                  ; brace depth
.df_blk_lp:
    call peek_type
    cmp eax, TOK_EOF
    je .done
    cmp eax, TOK_LBRACE
    je .df_b_inc
    cmp eax, TOK_RBRACE
    je .df_b_dec
    call advance_tok
    jmp .df_blk_lp
.df_b_inc:
    inc ebx
    call advance_tok
    jmp .df_blk_lp
.df_b_dec:
    call advance_tok
    dec ebx
    jnz .df_blk_lp
    jmp .done
.df_skip_stmt:
    xor ebx, ebx                ; paren/brace nesting depth
.df_st_lp:
    call peek_type
    cmp eax, TOK_EOF
    je .done
    cmp eax, TOK_LPAREN
    je .df_s_inc
    cmp eax, TOK_LBRACE
    je .df_s_inc
    cmp eax, TOK_RPAREN
    je .df_s_dec
    cmp eax, TOK_RBRACE
    je .df_s_rb
    cmp eax, TOK_SEMI
    je .df_s_semi
    call advance_tok
    jmp .df_st_lp
.df_s_inc:
    inc ebx
    call advance_tok
    jmp .df_st_lp
.df_s_dec:
    test ebx, ebx
    jz .df_s_adv
    dec ebx
.df_s_adv:
    call advance_tok
    jmp .df_st_lp
.df_s_rb:
    test ebx, ebx
    jz .done
    dec ebx
    call advance_tok
    jmp .df_st_lp
.df_s_semi:
    test ebx, ebx
    jnz .df_s_adv
    call skip_semi
    jmp .done

; return [expr]; (E0307 if used outside function or onclose; E0318 inside defer!)
.stmt_ret:
    mov r14d, [rax + TOK.src_off]
    call advance_tok
    cmp dword [in_defer], 0
    je .ret_chk_scope
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0318]
    mov [diag_req_code], rax
    lea rax, [em_bad_defer]
    mov [diag_req_msg], rax
    mov [diag_req_off], r14d
    mov dword [diag_req_span], 6
    lea rax, [el_bad_defer]
    mov [diag_req_label], rax
    lea rax, [eh_bad_defer]
    mov [diag_req_help], rax
    call diag_emit
    call skip_semi
    jmp .done
.ret_chk_scope:
    cmp qword [cur_fn_ptr], 0
    jne .ret_in_fn
    cmp dword [in_close_handler], 0
    jne .ret_in_fn
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0307]
    mov [diag_req_code], rax
    lea rax, [em_ret_outside]
    mov [diag_req_msg], rax
    mov [diag_req_off], r14d
    mov dword [diag_req_span], 6
    lea rax, [el_ret_outside]
    mov [diag_req_label], rax
    lea rax, [eh_ret_outside]
    mov [diag_req_help], rax
    call diag_emit
.ret_in_fn:
    call peek_type
    cmp eax, TOK_SEMI
    je .ret_void
    cmp eax, TOK_RBRACE
    je .ret_void
    cmp eax, TOK_EOF
    je .ret_void
    call parse_expr
    mov rbx, [cur_fn_ptr]
    test rbx, rbx
    jz .ret_emit
    cmp dword [rbx + FN.has_ret_type], 0
    je .ret_infer
    ; Check declared return type & nullability (E0314 / E0315 / E0316)
    cmp dword [last_expr_type], VAL_NULL
    jne .ret_chk_nl
    cmp dword [rbx + FN.ret_nullable], 0
    jne .ret_emit
    mov edx, r14d
    mov ecx, 6
    call emit_err_null_nonnull
    jmp .ret_emit
.ret_chk_nl:
    cmp dword [last_expr_nullable], 0
    je .ret_chk_t
    cmp dword [rbx + FN.ret_nullable], 0
    jne .ret_chk_t
    mov edx, r14d
    mov ecx, 6
    call emit_err_null_deref
.ret_chk_t:
    mov ecx, [rbx + FN.ret_type]
    mov edx, [last_expr_type]
    call types_compatible
    test eax, eax
    jnz .ret_emit
    mov edx, r14d
    mov ecx, 6
    call emit_err_ret_type
    jmp .ret_emit
.ret_infer:
    mov eax, [last_expr_type]
    mov [rbx + FN.ret_type], eax
    mov eax, [last_expr_nullable]
    mov [rbx + FN.ret_nullable], eax
    mov eax, [last_expr_elem_type]
    mov [rbx + FN.ret_sub_type], eax
    jmp .ret_emit
.ret_void:
    mov cl, REG_RAX
    xor rdx, rdx
    cmp dword [in_close_handler], 0
    je .ret_void_emit
    mov rdx, 1
.ret_void_emit:
    call emit_mov_reg_imm64
    mov dword [last_expr_type], VAL_INT
.ret_emit:
    call skip_semi
    call emit_run_defers
    xor edx, edx
    cmp dword [last_expr_type], VAL_STR
    jne .ret_drop_go
    mov edx, 1
.ret_drop_go:
    call emit_drop_locals
    call emit_epilogue
    jmp .done

.err_ident:
.bad_syn:
    call peek_tok
    call diag_syntax_fatal
    jmp .done
.done:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; ----------------------------------------------------------------------------
; Native C FFI Declaration:
;   extern "dllname.dll" function name(p1: T1, ...): RetT [as "CExport"];
; Emits a lazy-cached native Win64 ABI tail-call trampoline!
; ----------------------------------------------------------------------------
parse_extern_fn:
    push rbx
    push r12
    push r13
    push r14
    push r15

    call advance_tok            ; consume 'extern'
    ; Expect DLL name string literal
    call peek_tok
    cmp edx, TOK_STR
    jne .bad_ext
    mov rsi, [rax + TOK.ptr]
    mov rcx, [rax + TOK.len]
    call advance_tok
    call rdata_add_cstr
    push rax                    ; [rsp+8] = dll_rdata_off

    ; Expect 'function' / 'fn'
    mov ecx, KW_FUNCTION
    call expect_tok

    ; Function name identifier
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_ext_pop1
    mov rsi, [rax + TOK.ptr]
    mov rcx, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok
    push rsi                    ; [rsp+8] = fn_name_ptr
    push rcx                    ; [rsp+0] = fn_name_len

    call find_or_add_fn
    imul rbx, rax, FN_SIZE
    add rbx, [fn_table]
    mov dword [rbx + FN.defined], 1
    mov [rbx + FN.decl_off], r14d
    mov qword [rbx + FN.param_types], 0xFFFFFFFFFFFFFFFF
    mov qword [rbx + FN.param_null], 0

    ; Parse parameter list (p1 [: T1], ...)
    mov ecx, TOK_LPAREN
    call expect_tok
    xor r12d, r12d
    call peek_type
    cmp eax, TOK_RPAREN
    je .ep_done
.ep_lp:
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_ext_pop3
    call advance_tok
    call peek_type
    cmp eax, TOK_COLON
    jne .ep_nx
    call advance_tok
    call parse_type_annot
    mov byte [rbx + FN.param_types + r12], al
    mov byte [rbx + FN.param_null + r12], dl
.ep_nx:
    inc r12d
    call peek_type
    cmp eax, TOK_COMMA
    jne .ep_done
    call advance_tok
    jmp .ep_lp
.ep_done:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov [rbx + FN.param_count], r12d

    ; Optional return type (: RetT[?])
    mov dword [rbx + FN.ret_type], VAL_INT
    mov dword [rbx + FN.has_ret_type], 0
    mov dword [rbx + FN.ret_nullable], 0
    call peek_type
    cmp eax, TOK_COLON
    jne .ep_as
    call advance_tok
    call parse_type_annot
    mov [rbx + FN.ret_type], eax
    mov [rbx + FN.ret_nullable], edx
    mov dword [rbx + FN.has_ret_type], 1

.ep_as:
    ; Optional `as "CExportName"` alias
    pop rcx                     ; fn_name_len
    pop rsi                     ; fn_name_ptr
    call peek_type
    cmp eax, KW_AS
    jne .ep_sym_def
    call advance_tok
    call peek_tok
    cmp edx, TOK_STR
    jne .bad_ext_pop1
    mov rsi, [rax + TOK.ptr]
    mov rcx, [rax + TOK.len]
    call advance_tok
.ep_sym_def:
    call rdata_add_cstr
    mov r13, rax                ; r13 = sym_rdata_off
    pop r12                     ; r12 = dll_rdata_off
    call skip_semi

    ; Allocate 8-byte .data slot for cached FARPROC
    mov rcx, 8
    call data_alloc
    mov r14, rax                ; r14 = data_slot_off

    ; Jump over stub in RT_TOPLEVEL_INIT
    call emit_jmp_placeholder
    mov r15, rax

    ; Record stub entry at FN.text_off
    mov eax, dword [text_len]
    mov [rbx + FN.text_off], eax

    ; 1. Fast path: mov rax, [data + slot]; test rax, rax; jnz .tail
    mov cl, REG_RAX
    mov rdx, r14
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax                    ; patch_tail

    ; 2. Slow path (first call): sub rsp, 0x48 (aligns rsp to 16B & reserves shadow + arg save)
    mov eax, 0x48EC8348         ; sub rsp, 0x48
    call emit_d
    mov ecx, 0x20
    mov dl, REG_RCX
    call emit_mov_rsp_reg
    mov ecx, 0x28
    mov dl, REG_RDX
    call emit_mov_rsp_reg
    mov ecx, 0x30
    mov dl, REG_R8
    call emit_mov_rsp_reg
    mov ecx, 0x38
    mov dl, REG_R9
    call emit_mov_rsp_reg

    mov cl, REG_RCX
    mov rdx, r12                ; dll_rdata_off
    call emit_lea_rdata
    mov cl, REG_RDX
    mov rdx, r13                ; sym_rdata_off
    call emit_lea_rdata
    mov rcx, RT_FFI_RESOLVE
    call emit_call_rt
    mov rcx, r14
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; Restore rcx, rdx, r8, r9 & add rsp, 0x48 (pre-assembled exact x86-64 blob)
    lea rsi, [blob_restore_args]
    mov rcx, blob_restore_args_end - blob_restore_args
    call emit_bytes

    ; 3. Tail jump: .tail -> test rax, rax; jz .null_ret; jmp rax; .null_ret: ret
    pop rcx
    call patch_rel32_here
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov ax, 0xE0FF              ; jmp rax (preserves all 0..8 Win64 args & return address!)
    call emit_w
    pop rcx
    call patch_rel32_here
    mov al, 0xC3                ; ret (returns 0 if symbol not found)
    call emit_b

    ; Patch jump over stub
    mov rcx, r15
    call patch_rel32_here

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

.bad_ext_pop3:
    add rsp, 16
.bad_ext_pop1:
    add rsp, 8
.bad_ext:
    call peek_tok
    call diag_syntax_fatal
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; ----------------------------------------------------------------------------
; function name(p1, p2, ...) { ... }
; ----------------------------------------------------------------------------
parse_fn_def:
    push rbx
    push r12
    push r13
    push r14
    push r15

    call emit_jmp_placeholder
    mov r15, rax

    call advance_tok            ; consume 'function'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_fn
    mov rsi, [rax + TOK.ptr]
    mov rcx, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok
    call find_or_add_fn
    imul rbx, rax, FN_SIZE
    add rbx, [fn_table]
    cmp dword [rbx + FN.defined], 0
    je .fn_not_dup
    ; E0311: Duplicate function definition!
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0311]
    mov [diag_req_code], rax
    lea rax, [em_dup_fn]
    mov [diag_req_msg], rax
    mov rax, [rbx + FN.name_ptr]
    mov [diag_req_subj_ptr], rax
    mov rax, [rbx + FN.name_len]
    mov [diag_req_subj_len], rax
    mov [diag_req_off], r14d
    mov eax, dword [rbx + FN.name_len]
    mov [diag_req_span], eax
    lea rax, [el_dup_fn]
    mov [diag_req_label], rax
    mov ecx, [rbx + FN.decl_off]
    call offset_to_line
    mov [diag_req_note_line], eax
    lea rax, [en_fn_def_at]
    mov [diag_req_note], rax
    lea rax, [eh_dup_fn]
    mov [diag_req_help], rax
    call diag_emit
.fn_not_dup:
    mov eax, dword [text_len]
    mov [rbx + FN.text_off], eax
    mov dword [rbx + FN.defined], 1
    mov [rbx + FN.decl_off], r14d

    inc dword [next_scope_id]
    mov eax, [next_scope_id]
    mov [cur_scope], eax
    mov dword [cur_local_off], 0
    mov dword [temp_depth], 0
    mov dword [fn_defer_cnt], 0
    mov dword [in_defer], 0
    mov [cur_fn_ptr], rbx

    mov ecx, 0x280
    call emit_prologue
    call emit_zero_locals

    mov ecx, TOK_LPAREN
    call expect_tok
    xor r12d, r12d
    call peek_type
    cmp eax, TOK_RPAREN
    je .params_done
.param_loop:
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_fn
    mov rsi, [rax + TOK.ptr]
    mov rcx, [rax + TOK.len]
    mov edx, [rax + TOK.src_off]
    mov [cur_decl_off], edx
    mov dword [cur_decl_const], 0
    mov dword [cur_decl_nullable], 0
    mov dword [cur_decl_is_param], 1
    call advance_tok
    ; Optional parameter type annotation: p: int | string | bool | array | map | ptr + optional ?
    mov edx, VAL_INT
    mov byte [rbx + FN.param_types + r12], VAL_ANY
    mov byte [rbx + FN.param_null + r12], 0
    push rsi
    push rcx
    call peek_type
    cmp eax, TOK_COLON
    jne .p_no_type
    call advance_tok
    call parse_type_annot       ; eax = VAL_*, edx = is_nullable
    mov byte [rbx + FN.param_types + r12], al
    mov byte [rbx + FN.param_null + r12], dl
    mov ecx, [cur_decl_elem_type]
    mov byte [rbx + FN.param_sub + r12], cl
    mov [cur_decl_nullable], edx
    mov edx, eax
    jmp .p_do_add
.p_no_type:
    mov dword [cur_decl_elem_type], VAL_ANY
    mov edx, VAL_INT
.p_do_add:
    pop rcx
    pop rsi
    call add_sym
    mov dword [cur_decl_is_param], 0
    mov r13, rax
    cmp r12d, 0
    je .p0
    cmp r12d, 1
    je .p1
    cmp r12d, 2
    je .p2
    cmp r12d, 3
    je .p3
    mov eax, r12d
    sub eax, 4
    shl eax, 3
    add eax, 0x30
    mov cl, REG_RAX
    mov edx, eax
    call emit_mov_reg_rbp_plus
    mov ecx, dword [r13 + SYM.offset]
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    jmp .p_next
.p0:
    mov ecx, dword [r13 + SYM.offset]
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    jmp .p_next
.p1:
    mov ecx, dword [r13 + SYM.offset]
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    jmp .p_next
.p2:
    mov ecx, dword [r13 + SYM.offset]
    mov dl, REG_R8
    call emit_mov_rbp_reg
    jmp .p_next
.p3:
    mov ecx, dword [r13 + SYM.offset]
    mov dl, REG_R9
    call emit_mov_rbp_reg
.p_next:
    inc r12d
    call peek_type
    cmp eax, TOK_COMMA
    jne .params_done
    call advance_tok
    jmp .param_loop
.params_done:
    mov ecx, TOK_RPAREN
    call expect_tok
    mov [rbx + FN.param_count], r12d

    ; Optional return type annotation: ): int | string | ... [?]
    mov dword [rbx + FN.has_ret_type], 0
    mov dword [rbx + FN.ret_nullable], 0
    mov dword [rbx + FN.ret_sub_type], VAL_ANY
    call peek_type
    cmp eax, TOK_COLON
    jne .fn_no_ret_t
    call advance_tok
    call parse_type_annot       ; eax = VAL_*, edx = is_nullable
    mov [rbx + FN.ret_type], eax
    mov [rbx + FN.ret_nullable], edx
    mov eax, [cur_decl_elem_type]
    mov [rbx + FN.ret_sub_type], eax
    mov dword [rbx + FN.has_ret_type], 1
.fn_no_ret_t:

    call parse_block
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_run_defers
    xor edx, edx
    call emit_drop_locals
    call emit_epilogue

    mov dword [fn_defer_cnt], 0
    mov dword [cur_scope], 0
    mov qword [cur_fn_ptr], 0
    mov dword [temp_depth], 0

    mov rcx, r15
    call patch_rel32_here

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret
.bad_fn:
    call peek_tok
    call diag_syntax_fatal
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; ----------------------------------------------------------------------------
; Compile an inline JS handler slice (rsi=ptr, rcx=len, edx=src_off) -> eax = text_off
; ----------------------------------------------------------------------------
compile_inline_handler:
    push rbx
    push r12
    call lex_js_range
    mov eax, dword [text_len]
    push rax                    ; save handler start offset
    inc dword [next_scope_id]
    mov eax, [next_scope_id]
    mov [cur_scope], eax
    mov dword [cur_local_off], 0
    mov dword [temp_depth], 0
    mov dword [fn_defer_cnt], 0
    mov dword [in_defer], 0
    mov qword [cur_fn_ptr], 0

    mov ecx, 0x280
    call emit_prologue
    call emit_zero_locals
.h_lp:
    call skip_semi
    call peek_type
    cmp eax, TOK_EOF
    je .h_done
    call parse_stmt
    jmp .h_lp
.h_done:
    call emit_run_defers
    xor edx, edx
    call emit_drop_locals
    call emit_epilogue
    mov dword [fn_defer_cnt], 0
    mov dword [cur_scope], 0
    mov dword [temp_depth], 0
    pop rax
    pop r12
    pop rbx
    ret

; Compile vetoable <window onclose="..."> handler -> eax = text_off
; Returns RAX=0 to veto close, RAX=1 to allow close.
; Supports: onclose="return false;", onclose="canClose()" (bool),
; onclose="if (dirty) event.preventDefault();", and void onclose="saveState()".
compile_inline_handler_close:
    push rbx
    push r12
    push r13
    call lex_js_range
    mov eax, dword [text_len]
    push rax                    ; save handler start offset
    inc dword [next_scope_id]
    mov eax, [next_scope_id]
    mov [cur_scope], eax
    mov dword [cur_local_off], 0
    mov dword [temp_depth], 0
    mov dword [fn_defer_cnt], 0
    mov dword [in_defer], 0
    mov qword [cur_fn_ptr], 0
    mov dword [in_close_handler], 1
    xor r12d, r12d              ; statement count
    xor r13d, r13d              ; first statement token type

    mov ecx, 0x280
    call emit_prologue
    call emit_zero_locals
.hc_lp:
    call skip_semi
    call peek_type
    cmp eax, TOK_EOF
    je .hc_done
    test r12d, r12d
    jnz .hc_not_first
    mov r13d, eax
.hc_not_first:
    inc r12d
    call parse_stmt
    jmp .hc_lp
.hc_done:
    ; Keep RAX if single bare boolean expression (e.g. confirm(...) or canClose(): bool)
    cmp r12d, 1
    jne .hc_allow
    cmp dword [last_expr_type], VAL_BOOL
    jne .hc_allow
    cmp r13d, KW_IF
    je .hc_allow
    cmp r13d, KW_WHILE
    je .hc_allow
    cmp r13d, KW_FOR
    je .hc_allow
    cmp r13d, KW_LET
    je .hc_allow
    cmp r13d, KW_VAR
    je .hc_allow
    cmp r13d, KW_CONST
    je .hc_allow
    cmp r13d, KW_RETURN
    je .hc_allow
    jmp .hc_epi
.hc_allow:
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
.hc_epi:
    call emit_run_defers
    call emit_epilogue
    mov dword [fn_defer_cnt], 0
    mov dword [in_close_handler], 0
    mov dword [cur_scope], 0
    mov dword [temp_depth], 0
    pop rax
    pop r13
    pop r12
    pop rbx
    ret

; ----------------------------------------------------------------------------
; compile_js_and_glue() : Phases 2, 3, and 4
;   Phase 2: Compile all <script> slices into RT_TOPLEVEL_INIT + functions
;   Phase 3: Compile all inline HTML event handlers (controls, menus, timers)
;   Phase 4: Emit RT_CREATE_CONTROLS, RT_CREATE_MENUS, RT_DISPATCH_*, RT_WIN_INIT
; ----------------------------------------------------------------------------
compile_js_and_glue:
    push rbx
    push r12
    push r13
    push r14
    push r15

    mov qword [sym_count], 0
    mov qword [fn_count], 0
    mov dword [cur_scope], 0
    mov dword [next_scope_id], 0
    mov dword [cur_local_off], 0
    mov dword [temp_depth], 0
    mov qword [cur_fn_ptr], 0

    ; === PHASE 2: Compile <script> blocks into RT_TOPLEVEL_INIT ===
    mov rcx, RT_TOPLEVEL_INIT
    call set_rt_entry
    mov ecx, 0x280
    call emit_prologue
    call emit_zero_locals

    xor r12, r12
.scr_lp:
    cmp r12, [script_count]
    jae .scr_done
    imul rbx, r12, SLICE_SIZE
    add rbx, [script_table]
    ; Save main source context and switch to module source if SLICE.file_buf != 0
    push qword [src_buf]
    push qword [src_len]
    push qword [in_path_ptr]
    mov rax, [rbx + SLICE.file_buf]
    test rax, rax
    jz .scr_ctx_ok
    mov [src_buf], rax
    mov rax, [rbx + SLICE.file_len]
    mov [src_len], rax
    mov rax, [rbx + SLICE.file_path]
    mov [in_path_ptr], rax
.scr_ctx_ok:
    mov rsi, [rbx + SLICE.ptr]
    mov rcx, [rbx + SLICE.len]
    mov edx, [rbx + SLICE.src_off]
    mov rax, [rbx + SLICE.ns_ptr]
    mov [cur_ns_ptr], rax
    mov rax, [rbx + SLICE.ns_len]
    mov [cur_ns_len], rax
    call lex_js_range
.st_lp:
    call skip_semi
    call peek_type
    cmp eax, TOK_EOF
    je .scr_next
    call parse_stmt
    jmp .st_lp
.scr_next:
    pop qword [in_path_ptr]
    pop qword [src_len]
    pop qword [src_buf]
    mov qword [cur_ns_ptr], 0
    mov qword [cur_ns_len], 0
    inc r12
    jmp .scr_lp
.scr_done:
    call emit_epilogue

    ; === PHASE 3: Compile all inline HTML event handlers ===
    ; 3a. Control handlers (onclick / onchange / onselect)
    xor r12, r12
.ce_lp:
    cmp r12, [ctrl_count]
    jae .ce_done
    imul rbx, r12, CTRL_SIZE
    add rbx, [ctrl_table]
    mov rsi, [rbx + CTRL.ev_ptr]
    mov rcx, [rbx + CTRL.ev_len]
    test rcx, rcx
    jz .ce_ev2
    mov edx, [rbx + CTRL.ev_src_off]
    call compile_inline_handler
    mov [rbx + CTRL.handler_off], eax
    mov dword [rbx + CTRL.has_handler], 1
.ce_ev2:
    mov rsi, [rbx + CTRL.ev2_ptr]
    mov rcx, [rbx + CTRL.ev2_len]
    test rcx, rcx
    jz .ce_next
    mov edx, [rbx + CTRL.ev2_src_off]
    call compile_inline_handler
    mov [rbx + CTRL.ev2_handler_off], eax
    mov dword [rbx + CTRL.has_ev2], 1
.ce_next:
    inc r12
    jmp .ce_lp
.ce_done:

    ; 3b. Menu item handlers
    xor r12, r12
.me_lp:
    cmp r12, [mitem_count]
    jae .me_done
    imul rbx, r12, MITEM_SIZE
    add rbx, [mitem_table]
    mov rsi, [rbx + MITEM.ev_ptr]
    mov rcx, [rbx + MITEM.ev_len]
    test rcx, rcx
    jz .me_next
    mov edx, [rbx + MITEM.ev_src_off]
    call compile_inline_handler
    mov [rbx + MITEM.handler_off], eax
    mov dword [rbx + MITEM.has_handler], 1
.me_next:
    inc r12
    jmp .me_lp
.me_done:

    ; 3c. Timer handlers
    xor r12, r12
.te_lp:
    cmp r12, [timer_count]
    jae .te_done
    imul rbx, r12, TMR_SIZE
    add rbx, [timer_table]
    mov rsi, [rbx + TMR.ev_ptr]
    mov rcx, [rbx + TMR.ev_len]
    test rcx, rcx
    jz .te_next
    mov edx, [rbx + TMR.ev_src_off]
    call compile_inline_handler
    mov [rbx + TMR.handler_off], eax
    mov dword [rbx + TMR.has_handler], 1
.te_next:
    inc r12
    jmp .te_lp
.te_done:

    ; 3d. <window onload="..."> & lifecycle/event handlers
    mov dword [win_init_off], 0
    mov rsi, [win_onload_ptr]
    mov rcx, [win_onload_len]
    test rcx, rcx
    jz .onload_done
    mov edx, [win_onload_off]
    call compile_inline_handler
    mov [win_init_off], eax
.onload_done:

    mov dword [win_close_fn_off], 0
    mov rsi, [win_close_ptr]
    mov rcx, [win_close_len]
    test rcx, rcx
    jz .onclose_done
    mov edx, [win_close_off]
    call compile_inline_handler_close
    mov [win_close_fn_off], eax
.onclose_done:

    mov dword [win_unload_fn_off], 0
    mov rsi, [win_unload_ptr]
    mov rcx, [win_unload_len]
    test rcx, rcx
    jz .onunload_done
    mov edx, [win_unload_off]
    call compile_inline_handler
    mov [win_unload_fn_off], eax
.onunload_done:

    mov dword [win_resize_fn_off], 0
    mov rsi, [win_resize_ptr]
    mov rcx, [win_resize_len]
    test rcx, rcx
    jz .onresize_done
    mov edx, [win_resize_off]
    call compile_inline_handler
    mov [win_resize_fn_off], eax
.onresize_done:

    mov dword [win_keydown_fn_off], 0
    mov rsi, [win_keydown_ptr]
    mov rcx, [win_keydown_len]
    test rcx, rcx
    jz .onkeydown_done
    mov edx, [win_keydown_off]
    call compile_inline_handler
    mov [win_keydown_fn_off], eax
.onkeydown_done:

    mov dword [win_focus_fn_off], 0
    mov rsi, [win_focus_ptr]
    mov rcx, [win_focus_len]
    test rcx, rcx
    jz .onfocus_done
    mov edx, [win_focus_off]
    call compile_inline_handler
    mov [win_focus_fn_off], eax
.onfocus_done:

    mov dword [win_blur_fn_off], 0
    mov rsi, [win_blur_ptr]
    mov rcx, [win_blur_len]
    test rcx, rcx
    jz .onblur_done
    mov edx, [win_blur_off]
    call compile_inline_handler
    mov [win_blur_fn_off], eax
.onblur_done:

    mov dword [win_drop_fn_off], 0
    mov rsi, [win_drop_ptr]
    mov rcx, [win_drop_len]
    test rcx, rcx
    jz .ondrop_done
    mov edx, [win_drop_off]
    call compile_inline_handler
    mov [win_drop_fn_off], eax
.ondrop_done:

    ; 3e. <daemon onstart/ontick/onstop="..."> / <service ...> handlers
    mov dword [daemon_start_fn_off], 0
    mov rsi, [daemon_start_ptr]
    mov rcx, [daemon_start_len]
    test rcx, rcx
    jz .dstart_done
    mov edx, [daemon_start_off]
    call compile_inline_handler
    mov [daemon_start_fn_off], eax
.dstart_done:

    mov dword [daemon_stop_fn_off], 0
    mov rsi, [daemon_stop_ptr]
    mov rcx, [daemon_stop_len]
    test rcx, rcx
    jz .dstop_done
    mov edx, [daemon_stop_off]
    call compile_inline_handler
    mov [daemon_stop_fn_off], eax
.dstop_done:

    mov dword [daemon_tick_off], 0
    mov rsi, [daemon_ev_ptr]
    mov rcx, [daemon_ev_len]
    test rcx, rcx
    jz .dtick_done
    mov edx, [daemon_ev_off]
    call compile_inline_handler
    mov [daemon_tick_off], eax
.dtick_done:
    mov rcx, RT_DAEMON_TICK
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov ecx, [daemon_tick_off]
    test ecx, ecx
    jz .dtick_ret
    call emit_call_text_off
.dtick_ret:
    call emit_epilogue

    ; === PHASE 4: Emit Generated Win32 Glue ===
    ; 4.1 RT_CREATE_CONTROLS
    mov rcx, RT_CREATE_CONTROLS
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    xor r12, r12
.cc_loop:
    cmp r12, [ctrl_count]
    jae .cc_done
    imul rbx, r12, CTRL_SIZE
    add rbx, [ctrl_table]
    cmp dword [rbx + CTRL.owner_dlg], 0
    jne .cc_next
    ; If inside a container (<scrollview> / <splitter>), switch G_CUR_PARENT to parent HWND!
    cmp dword [rbx + CTRL.parent_ctrl], 0
    jl .cc_def_parent
    mov cl, REG_RAX
    mov edx, [rbx + CTRL.parent_ctrl]
    call emit_load_ctrl_hwnd
    mov rcx, G_CUR_PARENT
    mov dl, REG_RAX
    call emit_mov_data_reg
.cc_def_parent:
    mov cl, REG_RCX
    movsxd rdx, dword [rbx + CTRL.index]
    call emit_mov_reg_imm64
    call calc_ctrl_kind_flags   ; edx = kind | (create_flags << 8)
    movsxd rdx, edx
    mov cl, REG_RDX
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, [rbx + CTRL.text_off]
    call emit_lea_rdata
    mov cl, REG_R9
    movsxd rdx, dword [rbx + CTRL.x]
    call emit_mov_reg_imm64
    mov ecx, 0x20
    mov edx, [rbx + CTRL.y]
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    mov edx, [rbx + CTRL.w]
    call emit_mov_rsp_imm32
    mov ecx, 0x30
    mov edx, [rbx + CTRL.h]
    call emit_mov_rsp_imm32
    mov rcx, RT_CREATE_CTRL
    call emit_call_rt
    ; Restore G_CUR_PARENT = G_HWND if we switched parent
    cmp dword [rbx + CTRL.parent_ctrl], 0
    jl .cc_no_restore_p
    mov cl, REG_RAX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov rcx, G_CUR_PARENT
    mov dl, REG_RAX
    call emit_mov_data_reg
.cc_no_restore_p:
    ; Record declarative <tab> panel membership into G_CTRL_TAB_INFO[idx]
    cmp dword [rbx + CTRL.tab_owner], 0
    jl .cc_no_tab_info
    cmp dword [rbx + CTRL.tab_page], 0
    jl .cc_no_tab_info
    mov cl, REG_RDX
    mov eax, [rbx + CTRL.index]
    shl eax, 3
    add eax, G_CTRL_TAB_INFO
    mov edx, eax
    call emit_lea_data
    mov eax, [rbx + CTRL.tab_owner]
    inc eax                     ; owner + 1 (0 = unowned)
    mov cl, REG_RAX
    mov edx, eax
    call emit_mov_reg_imm32
    mov ax, 0x0289              ; mov [rdx], eax
    call emit_w
    mov cl, REG_RAX
    mov edx, [rbx + CTRL.tab_page]
    call emit_mov_reg_imm32
    ; mov [rdx+4], eax -> 89 42 04
    mov al, 0x89
    call emit_b
    mov ax, 0x0442
    call emit_w
.cc_no_tab_info:
    ; Persist responsive anchor bitmask into G_CTRL_TABLE[idx].anchor (+28) if set
    mov eax, [rbx + CTRL.anchor]
    test eax, eax
    jz .cc_no_anc
    mov cl, REG_RAX
    movsxd rdx, dword [rbx + CTRL.anchor]
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov eax, [rbx + CTRL.index]
    shl eax, 5
    add eax, G_CTRL_TABLE + CMETA.anchor
    mov edx, eax
    call emit_lea_data
    mov ax, 0x0289              ; mov dword [rdx], eax
    call emit_w
.cc_no_anc:
    ; Initialize 2D graphics controls (<canvas> backbuffer & <img> initial src)
    cmp dword [rbx + CTRL.kind], CTRL_CANVAS
    jne .cc_chk_img
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_mov_reg_imm32
    mov rcx, RT_CANVAS_INIT
    call emit_call_rt
    jmp .cc_next
.cc_chk_img:
    cmp dword [rbx + CTRL.kind], CTRL_IMG
    jne .cc_chk_sv
    mov rax, [rbx + CTRL.text_off]
    cmp rax, [off_s_empty]
    je .cc_next
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_mov_reg_imm32
    mov cl, REG_RDX
    mov rdx, [rbx + CTRL.text_off]
    call emit_lea_rdata
    mov rcx, RT_IMG_SET_SRC
    call emit_call_rt
    jmp .cc_next
.cc_chk_sv:
    cmp dword [rbx + CTRL.kind], CTRL_SCROLLVIEW
    jne .cc_chk_sp
    ; max_scroll = max(0, content_h - h) -> store in G_SPLIT_INFO[idx]+4 & SetScrollRange
    mov eax, [rbx + CTRL.extra_val]
    sub eax, [rbx + CTRL.h]
    cmp eax, 0
    jge .cc_sv_msok
    xor eax, eax
.cc_sv_msok:
    mov r14d, eax               ; max_scroll
    mov cl, REG_RDX
    mov eax, [rbx + CTRL.index]
    shl eax, 4
    add eax, G_SPLIT_INFO
    mov edx, eax
    call emit_lea_data
    mov cl, REG_RAX
    mov edx, r14d
    call emit_mov_reg_imm32
    mov al, 0x89
    call emit_b
    mov ax, 0x0442              ; mov [rdx+4], eax (max_scroll)
    call emit_w
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov edx, 1                  ; SB_VERT
    call emit_mov_reg_imm32
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, r14d
    call emit_mov_reg_imm32
    mov ecx, 0x20
    mov edx, 1
    call emit_mov_rsp_imm32
    mov rcx, IMP_SetScrollRange
    call emit_call_iat
    jmp .cc_next
.cc_chk_sp:
    cmp dword [rbx + CTRL.kind], CTRL_SPLITTER
    jne .cc_chk_tb
    ; Store {split_pos, pane0_idx, pane1_idx, 0} into G_SPLIT_INFO[idx]
    mov cl, REG_RDX
    mov eax, [rbx + CTRL.index]
    shl eax, 4
    add eax, G_SPLIT_INFO
    mov edx, eax
    call emit_lea_data
    mov cl, REG_RAX
    mov edx, [rbx + CTRL.extra_val]
    call emit_mov_reg_imm32
    mov ax, 0x0289
    call emit_w
    mov cl, REG_RAX
    mov edx, [rbx + CTRL.extra_val2]
    call emit_mov_reg_imm32
    mov al, 0x89
    call emit_b
    mov ax, 0x0442
    call emit_w
    mov cl, REG_RAX
    mov edx, [rbx + CTRL.first_item]
    call emit_mov_reg_imm32
    mov al, 0x89
    call emit_b
    mov ax, 0x0842
    call emit_w
    jmp .cc_next
.cc_chk_tb:
    cmp dword [rbx + CTRL.kind], CTRL_TOOLBAR
    jne .cc_chk_sbtn
    cmp dword [rbx + CTRL.extra_val2], 0
    jle .cc_next
    mov r14d, [rbx + CTRL.first_item]
    mov r15d, [rbx + CTRL.extra_val2]
.cc_tb_lp:
    test r15d, r15d
    jz .cc_next
    movsxd r13, r14d
    imul r13, r13, MITEM_SIZE
    add r13, [mitem_table]
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov edx, [r13 + MITEM.id]
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov rdx, [r13 + MITEM.title_off]
    call emit_lea_rdata
    mov cl, REG_R9
    mov edx, [r13 + MITEM.is_sep]
    call emit_mov_reg_imm32
    mov rcx, RT_TOOLBAR_ADD_BTN
    call emit_call_rt
    inc r14d
    dec r15d
    jmp .cc_tb_lp
.cc_chk_sbtn:
    cmp dword [rbx + CTRL.kind], CTRL_SPLITBTN
    jne .cc_next
    cmp dword [rbx + CTRL.extra_val2], 0
    jle .cc_next
    mov rcx, IMP_CreatePopupMenu
    call emit_call_iat
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-8] = hMenu
    mov cl, REG_RDX
    mov eax, [rbx + CTRL.index]
    shl eax, 3
    add eax, G_SPLITBTN_MENUS
    mov edx, eax
    call emit_lea_data
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x0289              ; mov [rdx], rax
    call emit_w
    mov r14d, [rbx + CTRL.first_item]
    mov r15d, [rbx + CTRL.extra_val2]
.cc_sb_lp:
    test r15d, r15d
    jz .cc_next
    movsxd r13, r14d
    imul r13, r13, MITEM_SIZE
    add r13, [mitem_table]
    cmp dword [r13 + MITEM.is_sep], 0
    jne .cc_sb_sep
    mov cl, REG_RCX
    mov rdx, [r13 + MITEM.title_off]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_R9
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    xor rdx, rdx                ; MF_STRING
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, [r13 + MITEM.id]
    call emit_mov_reg_imm32
    mov rcx, IMP_AppendMenuW
    call emit_call_iat
    jmp .cc_sb_nx
.cc_sb_sep:
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 0x0800             ; MF_SEPARATOR
    call emit_mov_reg_imm32
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_AppendMenuW
    call emit_call_iat
.cc_sb_nx:
    inc r14d
    dec r15d
    jmp .cc_sb_lp
.cc_next:
    inc r12
    jmp .cc_loop
.cc_done:
    call emit_epilogue

    ; 4.2 RT_DISPATCH_CMD (controls 1000.. + menu items 2000..)
    mov rcx, RT_DISPATCH_CMD
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    lea rsi, [blob_split_wparam]
    mov rcx, blob_split_wparam_end - blob_split_wparam
    call emit_bytes
    mov ecx, 8
    mov dl, REG_R10
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_R11
    call emit_mov_rbp_reg
    xor r12, r12
.dc_loop:
    cmp r12, [ctrl_count]
    jae .dc_menus
    imul rbx, r12, CTRL_SIZE
    add rbx, [ctrl_table]
    cmp dword [rbx + CTRL.has_handler], 0
    je .dc_chk_ev2
    mov eax, [rbx + CTRL.kind]
    cmp eax, CTRL_BTN
    je .dc_ok
    cmp eax, CTRL_CMDLINK
    je .dc_ok
    cmp eax, CTRL_SPLITBTN
    je .dc_ok
    cmp eax, CTRL_CHK
    je .dc_ok
    cmp eax, CTRL_RADIO
    je .dc_ok
    cmp eax, CTRL_LIST
    je .dc_ok
    cmp eax, CTRL_COMBO
    je .dc_ok
    cmp eax, CTRL_TOGGLE
    je .dc_ok
    cmp eax, CTRL_DROPZONE
    je .dc_ok
    cmp eax, CTRL_IN
    je .dc_ok
    cmp eax, CTRL_PASS
    je .dc_ok
    cmp eax, CTRL_MEMO
    je .dc_ok
    cmp eax, CTRL_RICHEDIT
    jne .dc_chk_ev2
.dc_ok:
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, [rbx + CTRL.id]
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    xor eax, eax
    cmp dword [rbx + CTRL.kind], CTRL_DROPZONE
    je .dc_drop
    cmp dword [rbx + CTRL.kind], CTRL_LIST
    je .dc_n1
    cmp dword [rbx + CTRL.kind], CTRL_COMBO
    je .dc_combo
    cmp dword [rbx + CTRL.kind], CTRL_IN
    je .dc_en_chg
    cmp dword [rbx + CTRL.kind], CTRL_PASS
    je .dc_en_chg
    cmp dword [rbx + CTRL.kind], CTRL_MEMO
    je .dc_en_chg
    cmp dword [rbx + CTRL.kind], CTRL_RICHEDIT
    jne .dc_ni
.dc_en_chg:
    mov eax, 0x0300             ; EN_CHANGE
    jmp .dc_ni
.dc_drop:
    mov eax, 0x0400             ; custom DROP notify from RT_DROPZONE_WNDPROC
    jmp .dc_ni
.dc_combo:
    mov eax, 1                  ; CBN_SELCHANGE
    cmp dword [rbx + CTRL.ev_is_input], 0
    je .dc_ni
    mov eax, 5                  ; CBN_EDITCHANGE (<select editable oninput="...">)
    jmp .dc_ni
.dc_n1:
    mov eax, 1                  ; LBN_SELCHANGE
.dc_ni:
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov ecx, [rbx + CTRL.handler_off]
    call emit_call_text_off
    pop rcx
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
.dc_chk_ev2:
    ; Secondary double-click handler for <listbox ondblclick="..."> (LBN_DBLCLK = 2)
    cmp dword [rbx + CTRL.has_ev2], 0
    je .dc_next
    cmp dword [rbx + CTRL.kind], CTRL_LIST
    jne .dc_next
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, [rbx + CTRL.id]
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 2                  ; LBN_DBLCLK
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov ecx, [rbx + CTRL.ev2_handler_off]
    call emit_call_text_off
    pop rcx
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
.dc_next:
    inc r12
    jmp .dc_loop

.dc_menus:
    xor r12, r12
.dcm_loop:
    cmp r12, [mitem_count]
    jae .dc_done
    imul rbx, r12, MITEM_SIZE
    add rbx, [mitem_table]
    cmp dword [rbx + MITEM.has_handler], 0
    je .dcm_next
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, [rbx + MITEM.id]
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov ecx, [rbx + MITEM.handler_off]
    call emit_call_text_off
    mov rcx, r13
    call patch_rel32_here
.dcm_next:
    inc r12
    jmp .dcm_loop
.dc_done:
    call emit_epilogue

    ; 4.3 RT_CREATE_MENUS()
    mov rcx, RT_CREATE_MENUS
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    cmp qword [menu_count], 0
    je .cm_ctx_check
    mov rcx, IMP_CreateMenu
    call emit_call_iat
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    xor r12, r12
.cm_m_lp:
    cmp r12, [menu_count]
    jae .cm_set
    imul rbx, r12, MENU_SIZE
    add rbx, [menu_table]
    mov rcx, IMP_CreatePopupMenu
    call emit_call_iat
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov r13d, [rbx + MENU.first_item]
    mov r14d, [rbx + MENU.item_count]
.cm_i_lp:
    test r14d, r14d
    jz .cm_att
    imul r15, r13, MITEM_SIZE
    add r15, [mitem_table]
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    cmp dword [r15 + MITEM.is_sep], 0
    jne .cm_sep
    mov cl, REG_RCX
    mov rdx, [r15 + MITEM.title_off]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_R9
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    movsxd rdx, dword [r15 + MITEM.id]
    call emit_mov_reg_imm64
    jmp .cm_app
.cm_sep:
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, 0x0800
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
.cm_app:
    mov rcx, IMP_AppendMenuW
    call emit_call_iat
    inc r13d
    dec r14d
    jmp .cm_i_lp
.cm_att:
    mov cl, REG_RCX
    mov rdx, [rbx + MENU.title_off]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_R9
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, 0x0010
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, IMP_AppendMenuW
    call emit_call_iat
    inc r12
    jmp .cm_m_lp
.cm_set:
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, IMP_SetMenu
    call emit_call_iat
.cm_ctx_check:
    ; Build right-click / tray popup menu G_CTX_MENU when <contextmenu> is present
    cmp dword [ctx_item_count], 0
    je .cm_done
    mov rcx, IMP_CreatePopupMenu
    call emit_call_iat
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, G_CTX_MENU
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov r13d, [ctx_first_item]
    mov r14d, [ctx_item_count]
.cm_ctx_lp:
    test r14d, r14d
    jz .cm_done
    imul r15, r13, MITEM_SIZE
    add r15, [mitem_table]
    cmp dword [r15 + MITEM.is_sep], 0
    jne .cm_ctx_sep
    mov cl, REG_RCX
    mov rdx, [r15 + MITEM.title_off]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_R9
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    movsxd rdx, dword [r15 + MITEM.id]
    call emit_mov_reg_imm64
    jmp .cm_ctx_app
.cm_ctx_sep:
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, 0x0800
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
.cm_ctx_app:
    mov rcx, IMP_AppendMenuW
    call emit_call_iat
    inc r13d
    dec r14d
    jmp .cm_ctx_lp
.cm_done:
    call emit_epilogue

    ; 4.3b RT_CREATE_ACCEL() -> emitted ONLY when <item shortcut="..."> is declared!
    cmp dword [accel_count], 0
    je .ca_skip
    mov rcx, RT_CREATE_ACCEL
    call set_rt_entry
    ; Frame = align16(accel_count * 6 + 32) + 0x30 shadow space
    mov eax, [accel_count]
    imul eax, eax, 6
    add eax, 47
    and eax, -16
    mov r14d, eax               ; buf_base = r14d (accels live at [rbp - r14d ..])
    lea ecx, [r14d + 0x30]
    call emit_prologue
    xor r12, r12                ; mitem index
    xor r13d, r13d              ; accel index
.ca_m_lp:
    cmp r12, [mitem_count]
    jae .ca_call
    imul rbx, r12, MITEM_SIZE
    add rbx, [mitem_table]
    movzx eax, word [rbx + MITEM.accel_key]
    test eax, eax
    jz .ca_m_nx
    ; Entry offset from rbp = r14d - r13d * 6
    mov eax, r13d
    imul eax, eax, 6
    mov ecx, r14d
    sub ecx, eax                ; disp for bytes 0..3: (key << 16) | fVirt
    movzx edx, word [rbx + MITEM.accel_key]
    shl edx, 16
    movzx eax, word [rbx + MITEM.accel_fvirt]
    or edx, eax
    push rcx
    call emit_mov_rbp_d_imm
    pop rcx
    sub ecx, 4                  ; disp for bytes 4..5: MITEM.id (trailing 2 zero bytes overwritten by next entry)
    mov edx, [rbx + MITEM.id]
    call emit_mov_rbp_d_imm
    inc r13d
.ca_m_nx:
    inc r12
    jmp .ca_m_lp
.ca_call:
    mov cl, REG_RCX
    mov edx, r14d
    call emit_lea_rbp
    mov cl, REG_RDX
    movsxd rdx, r13d
    call emit_mov_reg_imm64
    mov rcx, IMP_CreateAcceleratorTableW
    call emit_call_iat
    mov rcx, G_HACCEL
    mov dl, REG_RAX
    call emit_mov_data_reg
    call emit_epilogue
.ca_skip:

    ; 4.4 RT_DISPATCH_NOTIFY(rcx = NMHDR*)
    mov rcx, RT_DISPATCH_NOTIFY
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    lea rsi, [blob_read_nmhdr]
    mov rcx, blob_read_nmhdr_end - blob_read_nmhdr
    call emit_bytes
    mov ecx, 8
    mov dl, REG_R10
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_R11
    call emit_mov_rbp_reg
    xor r12, r12
.dn_loop:
    cmp r12, [ctrl_count]
    jae .dn_done
    imul rbx, r12, CTRL_SIZE
    add rbx, [ctrl_table]
    ; Auto-sync declarative <tab> panels on TCN_SELCHANGE (-551) even without onchange!
    cmp dword [rbx + CTRL.kind], CTRL_TAB
    jne .dn_chk_sbtn_dd
    cmp dword [has_tab_panels], 0
    je .dn_chk_sbtn_dd
    cmp dword [rbx + CTRL.extra_val2], 0
    jle .dn_chk_sbtn_dd
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, [rbx + CTRL.id]
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, -551               ; TCN_SELCHANGE
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_mov_reg_imm32
    mov rcx, RT_TAB_SYNC_PANELS
    call emit_call_rt
    pop rcx
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
.dn_chk_sbtn_dd:
    ; <splitbutton> dropdown arrow notification (BCN_DROPDOWN = -1248)
    cmp dword [rbx + CTRL.kind], CTRL_SPLITBTN
    jne .dn_chk_user_h
    cmp dword [rbx + CTRL.extra_val2], 0
    jle .dn_chk_user_h
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, [rbx + CTRL.id]
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, -1248              ; BCN_DROPDOWN
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_mov_reg_imm32
    mov rcx, RT_SPLITBTN_DROPDOWN
    call emit_call_rt
    pop rcx
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
.dn_chk_user_h:
    cmp dword [rbx + CTRL.has_handler], 0
    je .dn_chk_ev2
    mov eax, [rbx + CTRL.kind]
    cmp eax, CTRL_TAB
    je .dn_tab
    cmp eax, CTRL_TREE
    je .dn_tree
    cmp eax, CTRL_LVIEW
    je .dn_lview
    cmp eax, CTRL_DATE
    je .dn_date
    cmp eax, CTRL_CAL
    je .dn_cal
    cmp eax, CTRL_LINK
    je .dn_link
    jmp .dn_chk_ev2
.dn_tab:   mov r14d, -551
           jmp .dn_emit
.dn_tree:  mov r14d, -402
           jmp .dn_emit
.dn_lview: mov r14d, -101
           jmp .dn_emit
.dn_date:  mov r14d, -759
           jmp .dn_emit
.dn_cal:   mov r14d, -749
           jmp .dn_emit
.dn_link:  mov r14d, -2
.dn_emit:
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, [rbx + CTRL.id]
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, r14d
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov ecx, [rbx + CTRL.handler_off]
    call emit_call_text_off
    pop rcx
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
.dn_chk_ev2:
    ; Secondary double-click handler for <table ondblclick="..."> / <tree ondblclick="..."> (NM_DBLCLK = -3)
    cmp dword [rbx + CTRL.has_ev2], 0
    je .dn_next
    mov eax, [rbx + CTRL.kind]
    cmp eax, CTRL_LVIEW
    je .dn_ev2_ok
    cmp eax, CTRL_TREE
    jne .dn_next
.dn_ev2_ok:
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, [rbx + CTRL.id]
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, -3                 ; NM_DBLCLK
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov ecx, [rbx + CTRL.ev2_handler_off]
    call emit_call_text_off
    pop rcx
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
.dn_next:
    inc r12
    jmp .dn_loop
.dn_done:
    call emit_epilogue

    ; 4.5 RT_DISPATCH_HSCROLL(rcx = hwndCtrl)
    mov rcx, RT_DISPATCH_HSCROLL
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    xor r12, r12
.dh_loop:
    cmp r12, [ctrl_count]
    jae .dh_done
    imul rbx, r12, CTRL_SIZE
    add rbx, [ctrl_table]
    cmp dword [rbx + CTRL.has_handler], 0
    je .dh_next
    mov eax, [rbx + CTRL.kind]
    cmp eax, CTRL_SLIDER
    je .dh_ok
    cmp eax, CTRL_SCROLL
    jne .dh_next
.dh_ok:
    mov cl, REG_RAX
    mov edx, [rbx + CTRL.index]
    call emit_load_ctrl_hwnd
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    call emit_cmp_rcx_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov ecx, [rbx + CTRL.handler_off]
    call emit_call_text_off
    mov rcx, r13
    call patch_rel32_here
.dh_next:
    inc r12
    jmp .dh_loop
.dh_done:
    call emit_epilogue

    ; 4.6 RT_START_TIMERS()
    mov rcx, RT_START_TIMERS
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    xor r12, r12
.st_loop:
    cmp r12, [timer_count]
    jae .st_done
    imul rbx, r12, TMR_SIZE
    add rbx, [timer_table]
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov cl, REG_RDX
    movsxd rdx, dword [rbx + TMR.id]
    call emit_mov_reg_imm64
    mov cl, REG_R8
    movsxd rdx, dword [rbx + TMR.ms]
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SetTimer
    call emit_call_iat
    inc r12
    jmp .st_loop
.st_done:
    call emit_epilogue

    ; 4.7 RT_DISPATCH_TIMER(rcx = timerId)
    mov rcx, RT_DISPATCH_TIMER
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    xor r12, r12
.dt_loop:
    cmp r12, [timer_count]
    jae .dt_done
    imul rbx, r12, TMR_SIZE
    add rbx, [timer_table]
    cmp dword [rbx + TMR.has_handler], 0
    je .dt_next
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, [rbx + TMR.id]
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov ecx, [rbx + TMR.handler_off]
    call emit_call_text_off
    mov rcx, r13
    call patch_rel32_here
.dt_next:
    inc r12
    jmp .dt_loop
.dt_done:
    call emit_epilogue

    ; 4.8 RT_WIN_INIT() : Unified 2-pass InitOps (owner_dlg=0), tab sync, initial bindings, onload
    mov rcx, RT_WIN_INIT
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    xor r13d, r13d              ; owner_dlg == 0 (main window)
    call emit_run_initops

.wi_onload:
    ; Sync initial declarative <tab> panels so only Tab 0 is visible at launch!
    cmp dword [has_tab_panels], 0
    je .wi_sync_binds
    xor r12, r12
.wi_tp_lp:
    cmp r12, [ctrl_count]
    jae .wi_sync_binds
    imul rbx, r12, CTRL_SIZE
    add rbx, [ctrl_table]
    cmp dword [rbx + CTRL.owner_dlg], 0
    jne .wi_tp_nx
    cmp dword [rbx + CTRL.kind], CTRL_TAB
    jne .wi_tp_nx
    cmp dword [rbx + CTRL.extra_val2], 0
    jle .wi_tp_nx
    mov cl, REG_RCX
    mov edx, [rbx + CTRL.index]
    call emit_mov_reg_imm32
    mov rcx, RT_TAB_SYNC_PANELS
    call emit_call_rt
.wi_tp_nx:
    inc r12
    jmp .wi_tp_lp
.wi_sync_binds:
    cmp qword [bind_count], 0
    je .wi_onload_call
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, RT_SYNC_BINDINGS
    call emit_call_rt
.wi_onload_call:
    mov ecx, [win_init_off]
    test ecx, ecx
    jz .wi_done
    call emit_call_text_off
.wi_done:
    call emit_epilogue

    ; 4.9 RT_DLG_CREATE_CTRLS(rcx = dlg_idx, or -1 to zero all dialog child HWNDs on close!)
    cmp qword [dlg_count], 0
    je .skip_dlg_ctrls
    mov rcx, RT_DLG_CREATE_CTRLS
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = dlg_idx (-1 = clear HWNDs)

    ; If dlg_idx < 0: zero G_CTRL_TABLE[idx].hwnd for every control with owner_dlg != 0!
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    mov r15, rax                ; -> normal create
    xor r12, r12
.dcc_clr_lp:
    cmp r12, [ctrl_count]
    jae .dcc_clr_done
    imul rbx, r12, CTRL_SIZE
    add rbx, [ctrl_table]
    cmp dword [rbx + CTRL.owner_dlg], 0
    je .dcc_clr_nx
    mov cl, REG_RDX
    mov eax, [rbx + CTRL.index]
    shl eax, 5
    add eax, G_CTRL_TABLE
    mov edx, eax
    call emit_lea_data
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov al, 0x48
    call emit_b
    mov ax, 0x0289              ; mov qword [rdx], 0
    call emit_w
.dcc_clr_nx:
    inc r12
    jmp .dcc_clr_lp
.dcc_clr_done:
    call emit_epilogue
    mov rcx, r15
    call patch_rel32_here

    xor r14, r14                ; d = 0..dlg_count-1
.dcc_dlg_lp:
    cmp r14, [dlg_count]
    jae .dcc_done
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, r14d
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r15, rax                ; skip_this_dlg

    lea r13d, [r14d + 1]        ; owner_id = d + 1
    xor r12, r12
.dcc_c_lp:
    cmp r12, [ctrl_count]
    jae .dcc_initops
    imul rbx, r12, CTRL_SIZE
    add rbx, [ctrl_table]
    cmp [rbx + CTRL.owner_dlg], r13d
    jne .dcc_c_nx
    ; Support nested container parenting inside <dialog> (<panel>/<scrollview>/<splitter>)
    cmp dword [rbx + CTRL.parent_ctrl], 0
    jl .dcc_def_p
    mov cl, REG_RAX
    mov edx, [rbx + CTRL.parent_ctrl]
    call emit_load_ctrl_hwnd
    mov rcx, G_CUR_PARENT
    mov dl, REG_RAX
    call emit_mov_data_reg
.dcc_def_p:
    mov cl, REG_RCX
    movsxd rdx, dword [rbx + CTRL.index]
    call emit_mov_reg_imm64
    call calc_ctrl_kind_flags
    movsxd rdx, edx
    mov cl, REG_RDX
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, [rbx + CTRL.text_off]
    call emit_lea_rdata
    mov cl, REG_R9
    movsxd rdx, dword [rbx + CTRL.x]
    call emit_mov_reg_imm64
    mov ecx, 0x20
    mov edx, [rbx + CTRL.y]
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    mov edx, [rbx + CTRL.w]
    call emit_mov_rsp_imm32
    mov ecx, 0x30
    mov edx, [rbx + CTRL.h]
    call emit_mov_rsp_imm32
    mov rcx, RT_CREATE_CTRL
    call emit_call_rt
    cmp dword [rbx + CTRL.parent_ctrl], 0
    jl .dcc_c_nx
    mov cl, REG_RAX
    mov rdx, G_DLG_HWND
    call emit_mov_reg_data
    mov rcx, G_CUR_PARENT
    mov dl, REG_RAX
    call emit_mov_data_reg
.dcc_c_nx:
    inc r12
    jmp .dcc_c_lp

.dcc_initops:
    ; Run ALL 21 InitOps uniformly inside <dialog> (Myers UIST 1991: single source of truth!)
    call emit_run_initops

.dcc_dlg_end:
    mov rcx, r15
    call patch_rel32_here
    inc r14
    jmp .dcc_dlg_lp
.dcc_done:
    cmp qword [bind_count], 0
    je .dcc_epi
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, RT_SYNC_BINDINGS
    call emit_call_rt
.dcc_epi:
    call emit_epilogue
.skip_dlg_ctrls:

    ; 4.10 RT_SYNC_BINDINGS(rcx = changed_sym_off_or_0)
    ; Fine-grained reactive {{...}} Win32 UI updater (Meyerovich et al. OOPSLA 2009, Czaplicki & Chong PLDI 2013):
    ; - Dependency-filtered by changed_sym_off (0 = sync all; non-zero = only bindings referencing that var)
    ; - Focus guard prevents clobbering user typing & caret on focused edit controls
    ; - Supports text, value, checked={{...}}, disabled={{...}}, visible={{...}}, {{!flag}}, {{struct.field}}, {{arr.length}}
    cmp qword [bind_count], 0
    je .skip_sync_binds
    mov rcx, RT_SYNC_BINDINGS
    call set_rt_entry
    mov ecx, 0x220
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = changed_sym_off (0 = all)
    mov dword [temp_depth], 0
    mov dword [cur_scope], 0

    xor r12, r12                ; bind index
.sb_lp:
    cmp r12, [bind_count]
    jae .sb_done
    imul rbx, r12, BIND_SIZE
    add rbx, [bind_table]

    ; Collect compile-time state variable dependencies from BIND.tpl into bind_dep_offs[]
    call collect_bind_deps

    ; Guard 1: skip if control HWND == 0 (e.g. closed <dialog> control)
    mov cl, REG_RAX
    mov edx, [rbx + BIND.ctrl_idx]
    call emit_load_ctrl_hwnd
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; [rsp] = skip_hwnd_patch

    ; Guard 2: per-variable fine-grained dependency filter (skip unrelated state mutations!)
    mov eax, [bind_dep_cnt]
    test eax, eax
    jz .sb_dep_pass
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp       ; rax = changed_sym_off
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; [rsp] = match_zero_patch
    xor r14d, r14d
    mov r15d, [bind_dep_cnt]
.sb_dep_chk:
    cmp r14d, r15d
    jae .sb_dep_miss
    mov cl, REG_RDX
    mov rdx, [bind_dep_offs + r14*8]
    call emit_mov_reg_imm64
    mov al, 0x48
    call emit_b
    mov ax, 0xD039              ; cmp rax, rdx
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; match patch
    inc r14d
    jmp .sb_dep_chk
.sb_dep_miss:
    ; No dependency matched -> jump to skip_bind
    call emit_jmp_placeholder
    mov r13, rax                ; miss_jmp_patch
    ; Patch all match jumps (1 + r15d) to land here
    mov r14d, r15d
    inc r14d
.sb_dep_pm:
    pop rcx
    call patch_rel32_here
    dec r14d
    jnz .sb_dep_pm
    push r13                    ; [rsp] = miss_jmp_patch (above skip_hwnd_patch)
    jmp .sb_dep_guard_pushed
.sb_dep_pass:
    xor rax, rax
    push rax                    ; [rsp] = 0 (no miss_jmp_patch)
.sb_dep_guard_pushed:

    ; Guard 3: focus guard on editable text controls (avoid clobbering active typing & caret!)
    xor r13, r13                ; focus_skip_patch = 0
    cmp dword [rbx + BIND.is_value], 1
    ja .sb_no_focus_guard
    mov eax, [rbx + BIND.ctrl_kind]
    cmp eax, CTRL_IN
    je .sb_do_fguard
    cmp eax, CTRL_PASS
    je .sb_do_fguard
    cmp eax, CTRL_MEMO
    je .sb_do_fguard
    cmp eax, CTRL_RICHEDIT
    jne .sb_no_focus_guard
.sb_do_fguard:
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; initial sync (0) always updates
    mov rcx, IMP_GetFocus
    call emit_call_iat
    mov cl, REG_RDX
    mov edx, [rbx + BIND.ctrl_idx]
    call emit_load_ctrl_hwnd
    mov al, 0x48
    call emit_b
    mov ax, 0xD039              ; cmp rax, rdx
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax                ; skip if currently focused
    pop rcx
    call patch_rel32_here
.sb_no_focus_guard:
    push r13                    ; [rsp] = focus_skip_patch (or 0)

    ; Dispatch by BIND.is_value: 2=checked, 3=disabled, 4=visible, 1=value, 0=text
    mov eax, [rbx + BIND.is_value]
    cmp eax, 2
    je .sb_bool_checked
    cmp eax, 3
    je .sb_bool_disabled
    cmp eax, 4
    je .sb_bool_visible
    cmp eax, 1
    jne .sb_str_tpl

    ; Check if pure numeric/toggle value binding: is_value==1 AND tpl == "{{expr}}" AND numeric kind
    mov eax, [rbx + BIND.ctrl_kind]
    cmp eax, CTRL_BAR
    je .sb_try_num
    cmp eax, CTRL_SLIDER
    je .sb_try_num
    cmp eax, CTRL_SCROLL
    je .sb_try_num
    cmp eax, CTRL_SPIN
    je .sb_try_num
    cmp eax, CTRL_CHK
    je .sb_try_num
    cmp eax, CTRL_RADIO
    je .sb_try_num
    cmp eax, CTRL_TOGGLE
    je .sb_try_num
    cmp eax, CTRL_LIST
    je .sb_try_num
    cmp eax, CTRL_COMBO
    je .sb_try_num
    cmp eax, CTRL_TAB
    je .sb_try_num
    cmp eax, CTRL_SPLITTER
    jne .sb_str_tpl
.sb_try_num:
    mov rsi, [rbx + BIND.tpl_ptr]
    mov rcx, [rbx + BIND.tpl_len]
    cmp rcx, 5
    jb .sb_str_tpl
    cmp word [rsi], '{{'
    jne .sb_str_tpl
    cmp word [rsi + rcx - 2], '}}'
    jne .sb_str_tpl
    add rsi, 2
    sub rcx, 4
    mov r14d, [rbx + BIND.src_off]
    push rbx
    push r12
    call emit_load_bind_expr
    pop r12
    pop rbx
    mov ecx, [rbx + BIND.ctrl_idx]
    mov edx, [rbx + BIND.ctrl_kind]
    call emit_ctrl_set_val
    jmp .sb_patch_end

.sb_bool_checked:
    mov rsi, [rbx + BIND.tpl_ptr]
    mov rcx, [rbx + BIND.tpl_len]
    call strip_bind_mustaches
    mov r14d, [rbx + BIND.src_off]
    push rbx
    push r12
    call emit_load_bind_expr
    pop r12
    pop rbx
    call ensure_int
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_setcc_rax
    mov dword [last_expr_type], VAL_BOOL
    mov ecx, [rbx + BIND.ctrl_idx]
    mov edx, [rbx + BIND.ctrl_kind]
    call emit_ctrl_set_val
    jmp .sb_patch_end

.sb_bool_disabled:
    mov rsi, [rbx + BIND.tpl_ptr]
    mov rcx, [rbx + BIND.tpl_len]
    call strip_bind_mustaches
    mov r14d, [rbx + BIND.src_off]
    push rbx
    push r12
    call emit_load_bind_expr
    pop r12
    pop rbx
    call ensure_int
    call emit_test_rax_rax
    mov cl, CC_E                ; enabled = (disabled == 0)
    call emit_setcc_rax
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, [rbx + BIND.ctrl_idx]
    call emit_load_ctrl_hwnd
    mov rcx, IMP_EnableWindow
    call emit_call_iat
    jmp .sb_patch_end

.sb_bool_visible:
    mov rsi, [rbx + BIND.tpl_ptr]
    mov rcx, [rbx + BIND.tpl_len]
    call strip_bind_mustaches
    mov r14d, [rbx + BIND.src_off]
    push rbx
    push r12
    call emit_load_bind_expr
    pop r12
    pop rbx
    call ensure_int
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_setcc_rax
    ; rax = 1 -> 5 (SW_SHOW), 0 -> 0 (SW_HIDE): lea rdx, [rax + rax*4]
    mov al, 0x48
    call emit_b
    mov ax, 0x148D
    call emit_w
    mov al, 0x80                ; lea rdx, [rax + rax*4]
    call emit_b
    mov cl, REG_RCX
    mov edx, [rbx + BIND.ctrl_idx]
    call emit_load_ctrl_hwnd
    mov rcx, IMP_ShowWindow
    call emit_call_iat
    jmp .sb_patch_end

    ; Template string interpolation: build acc in temp slot from literal + {{expr}} segments
.sb_str_tpl:
    mov cl, REG_RAX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    call emit_save_rax_temp
    mov r15d, eax               ; r15d = acc_slot
    mov rsi, [rbx + BIND.tpl_ptr]
    mov r13, rsi
    add r13, [rbx + BIND.tpl_len] ; r13 = tpl_end
.sbt_lp:
    cmp rsi, r13
    jae .sbt_fin
    ; Find next "{{" starting at rsi
    mov r14, rsi                ; seg_start
.sbt_scan:
    lea rax, [rsi + 1]
    cmp rax, r13
    jae .sbt_to_end
    cmp word [rsi], '{{'
    je .sbt_got_open
    inc rsi
    jmp .sbt_scan
.sbt_to_end:
    mov rsi, r13
.sbt_got_open:
    ; Emit literal segment [r14 .. rsi) if non-empty
    mov rcx, rsi
    sub rcx, r14
    test rcx, rcx
    jz .sbt_chk_var
    push rsi
    push r13
    mov rsi, r14
    call rdata_add_cstr
    pop r13
    pop rsi
    mov cl, REG_RDX
    mov rdx, rax
    call emit_lea_rdata
    mov cl, REG_RCX
    mov edx, r15d
    call emit_mov_reg_rbp
    mov rcx, RT_STRCAT
    call emit_call_rt
    mov ecx, r15d
    mov dl, REG_RAX
    call emit_mov_rbp_reg
.sbt_chk_var:
    cmp rsi, r13
    jae .sbt_fin
    ; Skip "{{" and scan until "}}"
    add rsi, 2
    mov r14, rsi
.sbt_vscan:
    lea rax, [rsi + 1]
    cmp rax, r13
    jae .sbt_fin
    cmp word [rsi], '}}'
    je .sbt_got_close
    inc rsi
    jmp .sbt_vscan
.sbt_got_close:
    ; Expr in [r14 .. rsi); advance rsi past "}}"
    mov rcx, rsi
    sub rcx, r14
    add rsi, 2
    push rsi
    push r12
    push r13
    push rbx
    mov rsi, r14
    mov r14d, [rbx + BIND.src_off]
    call emit_load_bind_expr
    call ensure_str
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, r15d
    call emit_mov_reg_rbp
    mov rcx, RT_STRCAT
    call emit_call_rt
    mov ecx, r15d
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    pop rbx
    pop r13
    pop r12
    pop rsi
    jmp .sbt_lp
.sbt_fin:
    mov cl, REG_RAX
    mov edx, r15d
    call emit_mov_reg_rbp
    call pop_temp
    mov dword [last_expr_type], VAL_STR
    mov ecx, [rbx + BIND.ctrl_idx]
    mov edx, [rbx + BIND.ctrl_kind]
    call emit_ctrl_set_val

.sb_patch_end:
    pop rcx                     ; focus_skip_patch (or 0)
    test rcx, rcx
    jz .sb_pe2
    call patch_rel32_here
.sb_pe2:
    pop rcx                     ; miss_jmp_patch (or 0)
    test rcx, rcx
    jz .sb_pe3
    call patch_rel32_here
.sb_pe3:
    pop rcx                     ; skip_hwnd_patch
    call patch_rel32_here
    inc r12
    jmp .sb_lp
.sb_done:
    call emit_epilogue
.skip_sync_binds:

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; Helper: strip optional outer {{ ... }} and whitespace from (rsi, rcx)
strip_bind_mustaches:
    cmp rcx, 4
    jb .sbm_trim
    cmp word [rsi], '{{'
    jne .sbm_trim
    cmp word [rsi + rcx - 2], '}}'
    jne .sbm_trim
    add rsi, 2
    sub rcx, 4
.sbm_trim:
    test rcx, rcx
    jz .sbm_ret
    cmp byte [rsi], ' '
    jne .sbm_tr
    inc rsi
    dec rcx
    jmp .sbm_trim
.sbm_tr:
    test rcx, rcx
    jz .sbm_ret
    cmp byte [rsi + rcx - 1], ' '
    jne .sbm_ret
    dec rcx
    jmp .sbm_tr
.sbm_ret:
    ret

; Helper: collect_bind_deps(rbx = BIND*) -> populates bind_dep_offs[0..bind_dep_cnt-1]
collect_bind_deps:
    push rsi
    push rdi
    push r12
    push r13
    push r14
    mov dword [bind_dep_cnt], 0
    mov rsi, [rbx + BIND.tpl_ptr]
    mov r13, rsi
    add r13, [rbx + BIND.tpl_len]
.cbd_lp:
    lea rax, [rsi + 3]
    cmp rax, r13
    jae .cbd_ret
    cmp word [rsi], '{{'
    je .cbd_open
    inc rsi
    jmp .cbd_lp
.cbd_open:
    add rsi, 2
    mov r14, rsi
.cbd_close:
    lea rax, [rsi + 1]
    cmp rax, r13
    jae .cbd_ret
    cmp word [rsi], '}}'
    je .cbd_got
    inc rsi
    jmp .cbd_close
.cbd_got:
    mov rcx, rsi
    sub rcx, r14
    add rsi, 2
    push rsi
    mov rsi, r14
    ; trim spaces & optional '!'
.cbd_tl:
    test rcx, rcx
    jz .cbd_next
    cmp byte [rsi], ' '
    je .cbd_sl
    cmp byte [rsi], '!'
    jne .cbd_dot
.cbd_sl:
    inc rsi
    dec rcx
    jmp .cbd_tl
.cbd_dot:
    ; root ident ends at '.' or ' ' or end
    xor r12, r12
.cbd_dscan:
    cmp r12, rcx
    jae .cbd_lookup
    mov al, [rsi + r12]
    cmp al, '.'
    je .cbd_lookup
    cmp al, ' '
    je .cbd_lookup
    inc r12
    jmp .cbd_dscan
.cbd_lookup:
    test r12, r12
    jz .cbd_next
    mov rcx, r12
    call find_sym
    test rax, rax
    jz .cbd_next
    cmp dword [rax + SYM.is_local], 0
    jne .cbd_next
    mov rdx, [rax + SYM.offset]
    ; Deduplicate into bind_dep_offs[]
    mov ecx, [bind_dep_cnt]
    cmp ecx, 16
    jae .cbd_next
    xor r12d, r12d
.cbd_dedup:
    cmp r12d, ecx
    jae .cbd_add
    cmp [bind_dep_offs + r12*8], rdx
    je .cbd_next
    inc r12d
    jmp .cbd_dedup
.cbd_add:
    mov [bind_dep_offs + rcx*8], rdx
    inc dword [bind_dep_cnt]
.cbd_next:
    pop rsi
    jmp .cbd_lp
.cbd_ret:
    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    ret

; Helper: emit_load_bind_expr(rsi = expr_ptr, rcx = expr_len, r14d = src_off) -> RAX + [last_expr_type]
; Supports: ident, !ident, ident.field (struct), ident.length / ident.size (array/map/string)
emit_load_bind_expr:
    push rbx
    push r12
    push r13
    push r15
    xor r15d, r15d              ; r15d = negate_flag
.lbe_tl:
    test rcx, rcx
    jz .lbe_zero
    cmp byte [rsi], ' '
    jne .lbe_tr
    inc rsi
    dec rcx
    jmp .lbe_tl
.lbe_tr:
    test rcx, rcx
    jz .lbe_zero
    cmp byte [rsi + rcx - 1], ' '
    jne .lbe_bang
    dec rcx
    jmp .lbe_tr
.lbe_bang:
    cmp byte [rsi], '!'
    jne .lbe_split
    mov r15d, 1
    inc rsi
    dec rcx
    jmp .lbe_tl
.lbe_split:
    ; Scan for '.' inside [rsi .. rsi+rcx)
    xor r12, r12
.lbe_dscan:
    cmp r12, rcx
    jae .lbe_plain
    cmp byte [rsi + r12], '.'
    je .lbe_member
    inc r12
    jmp .lbe_dscan
.lbe_plain:
    mov r12, rsi
    mov r13, rcx
    call find_sym
    test rax, rax
    jnz .lbe_sym_ok
    call emit_err_undef_var
    jmp .lbe_zero
.lbe_sym_ok:
    mov rbx, rax
    call emit_load_sym
    jmp .lbe_apply_neg
.lbe_member:
    ; Root = [rsi .. rsi+r12), member = [rsi+r12+1 .. rsi+rcx)
    push rsi
    push rcx
    push r12
    mov rcx, r12
    mov r12, rsi
    mov r13, rcx
    call find_sym
    pop r12
    pop rcx
    pop rsi
    test rax, rax
    jnz .lbe_msym_ok
    mov r12, rsi
    call emit_err_undef_var
    jmp .lbe_zero
.lbe_msym_ok:
    mov rbx, rax
    lea r12, [rsi + r12 + 1]    ; member ptr
    lea r13, [rsi + rcx]
    sub r13, r12                ; member len
    call emit_load_sym
    ; Check .length / .size on array, map, or string
    ident_is r12, r13, js_length
    jnz .lbe_len
    ident_is r12, r13, js_size
    jnz .lbe_len
    ; Check struct field
    cmp dword [rbx + SYM.vtype], VAL_STRUCT
    jne .lbe_zero
    mov ecx, [rbx + SYM.elem_type]
    mov rsi, r12
    mov rdx, r13
    call find_struct_field
    test rax, rax
    jz .lbe_zero
    mov rbx, rax                ; FIELD*
    ; mov rax, [rax + FIELD.offset] -> 48 8B 80 disp32
    mov al, 0x48
    call emit_b
    mov ax, 0x808B
    call emit_w
    mov eax, [rbx + FIELD.offset]
    call emit_d
    mov eax, [rbx + FIELD.vtype]
    mov [last_expr_type], eax
    jmp .lbe_apply_neg
.lbe_len:
    cmp dword [rbx + SYM.vtype], VAL_STR
    je .lbe_strlen
    ; Array/Map: count is qword [rax + 0] (array) or [rax + 0] (map count)
    ; mov rax, [rax] -> 48 8B 00
    mov al, 0x48
    call emit_b
    mov ax, 0x008B
    call emit_w
    mov dword [last_expr_type], VAL_INT
    jmp .lbe_apply_neg
.lbe_strlen:
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_lstrlenA
    call emit_call_iat
    mov dword [last_expr_type], VAL_INT
    jmp .lbe_apply_neg
.lbe_zero:
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov dword [last_expr_type], VAL_INT
.lbe_apply_neg:
    test r15d, r15d
    jz .lbe_ret
    call ensure_int
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_setcc_rax
    mov dword [last_expr_type], VAL_BOOL
.lbe_ret:
    pop r15
    pop r13
    pop r12
    pop rbx
    ret

; Helper: calc_ctrl_kind_flags(rbx = CTRL*) -> edx = kind | (create_flags << 8)
; create_flags: b0=<select editable>, b1=<listbox multiple>, b2=<input type="time">/<datepicker mode="time">
calc_ctrl_kind_flags:
    mov edx, [rbx + CTRL.kind]
    mov eax, [rbx + CTRL.style_flags]
    test eax, 0x10000           ; b16 = editable
    jz .ckf_m
    or edx, 0x100
.ckf_m:
    test eax, 0x20000           ; b17 = multiple
    jz .ckf_t
    or edx, 0x200
.ckf_t:
    test eax, 0x80              ; b7 = time picker
    jz .ckf_ret
    or edx, 0x400
.ckf_ret:
    ret

; Helper: emit_run_initops(r13d = owner_dlg_filter) — unified 2-pass InitOp runner for main <window> AND <dialog>!
; Uses [rbp-16] as scratch wide ptr so [rbp-8] (dlg_idx in RT_DLG_CREATE_CTRLS) is never touched.
emit_run_initops:
    push rbx
    push r12
    ; Pass 1: structure, options, styles, fonts, ranges, columns, tips
    xor r12, r12
.eri_p1:
    cmp r12, [initop_count]
    jae .eri_p2_start
    imul rbx, r12, INITOP_SIZE
    add rbx, [initop_table]
    mov eax, [rbx + INITOP.ctrl_idx]
    imul rax, rax, CTRL_SIZE
    add rax, [ctrl_table]
    cmp [rax + CTRL.owner_dlg], r13d
    jne .eri_p1_next
    mov eax, [rbx + INITOP.op]
    cmp eax, INIT_OPTION
    je .eri_opt
    cmp eax, INIT_TIP
    je .eri_tip
    cmp eax, INIT_SHIELD
    je .eri_shield
    cmp eax, INIT_PLACEHOLDER
    je .eri_placeholder
    cmp eax, INIT_DISABLED
    je .eri_disabled
    cmp eax, INIT_READONLY
    je .eri_readonly
    cmp eax, INIT_FONT
    je .eri_font
    cmp eax, INIT_COLOR
    je .eri_color
    cmp eax, INIT_STYLE_OR
    je .eri_style_or
    cmp eax, INIT_MARQUEE
    je .eri_marquee
    cmp eax, INIT_LVIEW_COL
    je .eri_lv_col
    cmp eax, INIT_LVIEW_ROW
    je .eri_lv_row
    cmp eax, INIT_NOTE
    je .eri_note
    cmp eax, INIT_NUM_BUDDY
    je .eri_num_buddy
    cmp eax, INIT_RANGE
    je .eri_range
    cmp eax, INIT_LV_CHECK
    je .eri_lv_check
    cmp eax, INIT_STATUS_PARTS
    je .eri_status_parts
    cmp eax, INIT_PANEL_STYLE
    je .eri_panel_style
    jmp .eri_p1_next
.eri_font:
    mov cl, REG_RCX
    mov edx, [rbx + INITOP.ctrl_idx]
    call emit_mov_reg_imm32
    mov cl, REG_RDX
    mov rdx, [rbx + INITOP.ival]
    call emit_mov_reg_imm64
    mov rcx, RT_CTRL_SET_FONT
    call emit_call_rt
    jmp .eri_p1_next
.eri_color:
    mov cl, REG_RDX
    mov eax, [rbx + INITOP.ctrl_idx]
    shl eax, 2
    add eax, G_CTRL_COLORS
    mov edx, eax
    call emit_lea_data
    mov cl, REG_RAX
    mov edx, dword [rbx + INITOP.ival]
    call emit_mov_reg_imm32
    mov ax, 0x0289
    call emit_w
    jmp .eri_p1_next
.eri_style_or:
    mov cl, REG_RCX
    mov edx, [rbx + INITOP.ctrl_idx]
    call emit_mov_reg_imm32
    mov cl, REG_RDX
    mov rdx, [rbx + INITOP.ival]
    call emit_mov_reg_imm64
    mov rcx, RT_CTRL_SET_STYLE_OR
    call emit_call_rt
    jmp .eri_p1_next
.eri_marquee:
    mov cl, REG_RCX
    mov edx, [rbx + INITOP.ctrl_idx]
    call emit_mov_reg_imm32
    mov cl, REG_RDX
    mov edx, 1
    call emit_mov_reg_imm32
    mov rcx, RT_PROG_MARQUEE
    call emit_call_rt
    jmp .eri_p1_next
.eri_lv_col:
    mov cl, REG_RCX
    mov edx, [rbx + INITOP.ctrl_idx]
    call emit_load_ctrl_hwnd
    mov rax, [rbx + INITOP.ival]
    mov edx, eax
    mov cl, REG_RDX
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov rdx, [rbx + INITOP.rdata_off]
    call emit_lea_rdata
    mov rax, [rbx + INITOP.ival]
    shr rax, 32
    mov edx, eax
    mov cl, REG_R9
    call emit_mov_reg_imm32
    mov rcx, RT_LVIEW_ADD_COL
    call emit_call_rt
    jmp .eri_p1_next
.eri_lv_row:
    mov cl, REG_RCX
    mov edx, [rbx + INITOP.ctrl_idx]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, [rbx + INITOP.rdata_off]
    call emit_lea_rdata
    mov rcx, RT_LVIEW_ADD_ROW_TSV
    call emit_call_rt
    jmp .eri_p1_next
.eri_lv_check:
    mov cl, REG_RCX
    mov edx, [rbx + INITOP.ctrl_idx]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov edx, 0x1036             ; LVM_SETEXTENDEDLISTVIEWSTYLE
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 4                  ; LVS_EX_CHECKBOXES
    call emit_mov_reg_imm32
    mov cl, REG_R9
    mov edx, 4
    call emit_mov_reg_imm32
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    jmp .eri_p1_next
.eri_status_parts:
    mov cl, REG_RCX
    mov edx, [rbx + INITOP.ctrl_idx]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, [rbx + INITOP.rdata_off]
    call emit_lea_rdata
    mov rcx, RT_STATUS_SET_PARTS
    call emit_call_rt
    jmp .eri_p1_next
.eri_panel_style:
    mov cl, REG_RDX
    mov eax, [rbx + INITOP.ctrl_idx]
    shl eax, 3
    add eax, G_PANEL_BG
    mov edx, eax
    call emit_lea_data
    mov cl, REG_RAX
    mov rdx, [rbx + INITOP.ival]
    call emit_mov_reg_imm64
    mov al, 0x48
    call emit_b
    mov ax, 0x0289              ; mov qword [rdx], rax (low32=bg, high32=border)
    call emit_w
    jmp .eri_p1_next
.eri_note:
    mov cl, REG_RCX
    mov rdx, [rbx + INITOP.rdata_off]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, [rbx + INITOP.ctrl_idx]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov edx, 0x1609             ; BCM_SETNOTE
    call emit_mov_reg_imm32
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt
    jmp .eri_p1_next
.eri_num_buddy:
    mov cl, REG_RCX
    mov edx, [rbx + INITOP.ctrl_idx]
    call emit_mov_reg_imm32
    mov rax, [rbx + INITOP.ival]
    movsxd rdx, eax
    mov cl, REG_RDX
    call emit_mov_reg_imm64
    mov rax, [rbx + INITOP.ival]
    sar rax, 32
    mov rdx, rax
    mov cl, REG_R8
    call emit_mov_reg_imm64
    mov rcx, RT_NUM_BUDDY_INIT
    call emit_call_rt
    jmp .eri_p1_next
.eri_range:
    ; Wire min/max range on <slider>, <progress>, and <spinner> (fixes silent drop!)
    mov eax, [rbx + INITOP.kind]
    cmp eax, CTRL_SLIDER
    je .eri_rng_slider
    cmp eax, CTRL_BAR
    je .eri_rng_bar
    cmp eax, CTRL_SPIN
    jne .eri_p1_next
    ; CTRL_SPIN: UDM_SETRANGE32 (0x046F, min, max)
    mov cl, REG_RCX
    mov edx, [rbx + INITOP.ctrl_idx]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov edx, 0x046F
    call emit_mov_reg_imm32
    mov rax, [rbx + INITOP.ival]
    movsxd rdx, eax
    mov cl, REG_R8
    call emit_mov_reg_imm64
    mov rax, [rbx + INITOP.ival]
    sar rax, 32
    mov rdx, rax
    mov cl, REG_R9
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    jmp .eri_p1_next
.eri_rng_bar:
    ; CTRL_BAR: PBM_SETRANGE32 (0x0406, min, max)
    mov cl, REG_RCX
    mov edx, [rbx + INITOP.ctrl_idx]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov edx, 0x0406
    call emit_mov_reg_imm32
    mov rax, [rbx + INITOP.ival]
    movsxd rdx, eax
    mov cl, REG_R8
    call emit_mov_reg_imm64
    mov rax, [rbx + INITOP.ival]
    sar rax, 32
    mov rdx, rax
    mov cl, REG_R9
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    jmp .eri_p1_next
.eri_rng_slider:
    ; CTRL_SLIDER: TBM_SETRANGEMIN(0x0407, 0, min) + TBM_SETRANGEMAX(0x0408, 1, max)
    mov cl, REG_RCX
    mov edx, [rbx + INITOP.ctrl_idx]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov edx, 0x0407
    call emit_mov_reg_imm32
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rax, [rbx + INITOP.ival]
    movsxd rdx, eax
    mov cl, REG_R9
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, [rbx + INITOP.ctrl_idx]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov edx, 0x0408
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 1
    call emit_mov_reg_imm32
    mov rax, [rbx + INITOP.ival]
    sar rax, 32
    mov rdx, rax
    mov cl, REG_R9
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    jmp .eri_p1_next
.eri_placeholder:
    mov cl, REG_RCX
    mov rdx, [rbx + INITOP.rdata_off]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, [rbx + INITOP.ctrl_idx]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x1501
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt
    jmp .eri_p1_next
.eri_disabled:
    ; ival == 2 => ShowWindow(hwnd, SW_HIDE=0) for static visible="false"; else EnableWindow(hwnd, 0)
    mov cl, REG_RCX
    mov edx, [rbx + INITOP.ctrl_idx]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    cmp qword [rbx + INITOP.ival], 2
    je .eri_hide
    mov rcx, IMP_EnableWindow
    call emit_call_iat
    jmp .eri_p1_next
.eri_hide:
    mov rcx, IMP_ShowWindow
    call emit_call_iat
    jmp .eri_p1_next
.eri_readonly:
    mov cl, REG_RCX
    mov edx, [rbx + INITOP.ctrl_idx]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x00CF
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 1
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    jmp .eri_p1_next
.eri_shield:
    mov cl, REG_RCX
    mov edx, [rbx + INITOP.ctrl_idx]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, 0x160C
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, IMP_SendMessageW
    call emit_call_iat
    jmp .eri_p1_next
.eri_opt:
    mov cl, REG_RAX
    mov rdx, [rbx + INITOP.rdata_off]
    call emit_lea_rdata
    mov dword [last_expr_type], VAL_STR
    mov ecx, [rbx + INITOP.ctrl_idx]
    mov edx, [rbx + INITOP.kind]
    call emit_ctrl_add_str
    jmp .eri_p1_next
.eri_tip:
    mov cl, REG_RCX
    mov edx, [rbx + INITOP.ctrl_idx]
    call emit_load_ctrl_hwnd
    mov cl, REG_RDX
    mov rdx, [rbx + INITOP.rdata_off]
    call emit_lea_rdata
    mov rcx, RT_ADD_TIP
    call emit_call_rt
.eri_p1_next:
    inc r12
    jmp .eri_p1

    ; Pass 2: INIT_INT_VAL, INIT_IP_VAL, INIT_DATE_VAL (runs AFTER options & ranges are set!)
.eri_p2_start:
    xor r12, r12
.eri_p2:
    cmp r12, [initop_count]
    jae .eri_ret
    imul rbx, r12, INITOP_SIZE
    add rbx, [initop_table]
    mov eax, [rbx + INITOP.ctrl_idx]
    imul rax, rax, CTRL_SIZE
    add rax, [ctrl_table]
    cmp [rax + CTRL.owner_dlg], r13d
    jne .eri_p2_next
    mov eax, [rbx + INITOP.op]
    cmp eax, INIT_INT_VAL
    je .eri_int
    cmp eax, INIT_IP_VAL
    je .eri_ip
    cmp eax, INIT_DATE_VAL
    je .eri_date
    jmp .eri_p2_next
.eri_int:
    mov cl, REG_RAX
    mov rdx, [rbx + INITOP.ival]
    call emit_mov_reg_imm64
    mov dword [last_expr_type], VAL_INT
    mov ecx, [rbx + INITOP.ctrl_idx]
    mov edx, [rbx + INITOP.kind]
    call emit_ctrl_set_val
    jmp .eri_p2_next
.eri_ip:
    mov cl, REG_RAX
    mov rdx, [rbx + INITOP.rdata_off]
    call emit_lea_rdata
    mov dword [last_expr_type], VAL_STR
    mov ecx, [rbx + INITOP.ctrl_idx]
    mov edx, CTRL_IP
    call emit_ctrl_set_val
    jmp .eri_p2_next
.eri_date:
    mov cl, REG_RAX
    mov rdx, [rbx + INITOP.rdata_off]
    call emit_lea_rdata
    mov dword [last_expr_type], VAL_STR
    mov ecx, [rbx + INITOP.ctrl_idx]
    mov edx, [rbx + INITOP.kind]
    call emit_ctrl_set_val
.eri_p2_next:
    inc r12
    jmp .eri_p2
.eri_ret:
    pop r12
    pop rbx
    ret

; JS Builtin / Property / Method Identifier Strings
js_length        db 'length', 0
js_checked       db 'checked', 0
js_index         db 'index', 0
js_selected      db 'selected', 0
js_selectedIndex db 'selectedIndex', 0
js_Math          db 'Math', 0
js_random        db 'random', 0
js_Date          db 'Date', 0
js_now           db 'now', 0
js_console       db 'console', 0
js_log           db 'log', 0
js_window        db 'window', 0
js_document      db 'document', 0
js_alert         db 'alert', 0
js_info          db 'info', 0
js_warn          db 'warn', 0
js_error         db 'error', 0
js_confirm       db 'confirm', 0
js_confirmCancel db 'confirmCancel', 0
js_askYesNoCancel db 'askYesNoCancel', 0
js_retryCancel   db 'retryCancel', 0
js_msgBox        db 'msgBox', 0
js_prompt        db 'prompt', 0
js_print         db 'print', 0
js_openFile      db 'openFile', 0
js_saveFile      db 'saveFile', 0
js_pickFolder    db 'pickFolder', 0
js_pickColor     db 'pickColor', 0
js_pickFont      db 'pickFont', 0
js_printDialog   db 'printDialog', 0
js_aboutDialog   db 'aboutDialog', 0
js_readFile      db 'readFile', 0
js_writeFile     db 'writeFile', 0
js_openUrl       db 'openUrl', 0
js_openPath      db 'openPath', 0
js_beep          db 'beep', 0
js_close         db 'close', 0
js_exit          db 'exit', 0
js_stopTimer     db 'stopTimer', 0
js_Number        db 'Number', 0
js_parseInt      db 'parseInt', 0
js_String        db 'String', 0
js_len           db 'len', 0
js_ticks         db 'ticks', 0
js_add           db 'add', 0
js_remove        db 'remove', 0
js_del           db 'del', 0
js_clear         db 'clear', 0
js_show          db 'show', 0
js_hide          db 'hide', 0
js_enable        db 'enable', 0
js_disable       db 'disable', 0
js_focus         db 'focus', 0
js_mem           db 'mem', 0
js_push          db 'push', 0
js_pop           db 'pop', 0
js_set           db 'set', 0
js_get           db 'get', 0
js_has           db 'has', 0
js_delete        db 'delete', 0
js_size          db 'size', 0
js_alloc         db 'alloc', 0
js_free          db 'free', 0
js_copy          db 'copy', 0
js_read8         db 'read8', 0
js_write8        db 'write8', 0
js_read64        db 'read64', 0
js_write64       db 'write64', 0
js_allocs        db 'allocs', 0
js_ffi           db 'ffi', 0
js_open          db 'open', 0
js_sym           db 'sym', 0
js_call          db 'call', 0
js_cstr          db 'cstr', 0
js_uac           db 'uac', 0
js_isElevated    db 'isElevated', 0
js_elevate       db 'elevate', 0
js_runAs         db 'runAs', 0
js_daemon        db 'daemon', 0
js_singleInstance db 'singleInstance', 0
js_sleep         db 'sleep', 0
js_stop          db 'stop', 0
js_running       db 'running', 0
js_isService     db 'isService', 0
js_tray          db 'tray', 0
js_notify        db 'notify', 0
js_removeTray    db 'removeTray', 0
js_install       db 'install', 0
js_uninstall     db 'uninstall', 0
js_db            db 'db', 0
js_exec          db 'exec', 0
js_table         db 'table', 0
js_insert        db 'insert', 0
js_findAll       db 'findAll', 0
js_findById      db 'findById', 0
js_deleteById    db 'deleteById', 0
js_count         db 'count', 0
js_query         db 'query', 0
js_queryInt      db 'queryInt', 0
js_queryText     db 'queryText', 0
js_prepare       db 'prepare', 0
js_bindInt       db 'bindInt', 0
js_bindText      db 'bindText', 0
js_bindNull      db 'bindNull', 0
js_step          db 'step', 0
js_colInt        db 'colInt', 0
js_colText       db 'colText', 0
js_colCount      db 'colCount', 0
js_finalize      db 'finalize', 0
js_begin         db 'begin', 0
js_commit        db 'commit', 0
js_rollback      db 'rollback', 0
js_lastId        db 'lastId', 0
js_changes       db 'changes', 0
js_version       db 'version', 0
js_setVersion    db 'setVersion', 0
js_getText       db 'getText', 0
js_getInt        db 'getInt', 0
js_event         db 'event', 0
js_key           db 'key', 0
js_ctrl          db 'ctrl', 0
js_shift         db 'shift', 0
js_alt           db 'alt', 0
js_file          db 'file', 0
js_preventDefault db 'preventDefault', 0
js_trim          db 'trim', 0
js_toLowerCase   db 'toLowerCase', 0
js_toLower       db 'toLower', 0
js_toUpperCase   db 'toUpperCase', 0
js_toUpper       db 'toUpper', 0
js_contains      db 'contains', 0
js_startsWith    db 'startsWith', 0
js_endsWith      db 'endsWith', 0
js_indexOf       db 'indexOf', 0
js_slice         db 'slice', 0
js_replace       db 'replace', 0
js_split         db 'split', 0
js_json          db 'json', 0
js_parse         db 'parse', 0
js_parseArray    db 'parseArray', 0
js_stringify     db 'stringify', 0
js_ok            db 'ok', 0
js_getStr        db 'getStr', 0
js_getBool       db 'getBool', 0
js_getObj        db 'getObj', 0
js_getArray      db 'getArray', 0
js_http          db 'http', 0
js_post          db 'post', 0
js_request       db 'request', 0
js_status        db 'status', 0
js_setHeader     db 'setHeader', 0
js_clearHeaders  db 'clearHeaders', 0
js_task          db 'task', 0
js_run           db 'run', 0
js_spawn         db 'spawn', 0
js_join          db 'join', 0
js_wait          db 'wait', 0
js_joinStr       db 'joinStr', 0
js_active        db 'active', 0
js_arena         db 'arena', 0
js_reset         db 'reset', 0
js_used          db 'used', 0
js_slabs         db 'slabs', 0
js_resets        db 'resets', 0
js_freeArr       db 'freeArr', 0
js_freeMap       db 'freeMap', 0
js_liveStrings   db 'liveStrings', 0
js_env           db 'env', 0
js_args          db 'args', 0
js_fs            db 'fs', 0
js_exists        db 'exists', 0
js_isDir         db 'isDir', 0
js_mkdir         db 'mkdir', 0
js_listDir       db 'listDir', 0
js_read          db 'read', 0
js_write         db 'write', 0
js_clipboard     db 'clipboard', 0
js_process       db 'process', 0
js_exitCode      db 'exitCode', 0
js_fillRect      db 'fillRect', 0
js_drawRect      db 'drawRect', 0
js_drawLine      db 'drawLine', 0
js_fillCircle    db 'fillCircle', 0
js_drawText      db 'drawText', 0
js_drawImage     db 'drawImage', 0
js_Float         db 'Float', 0
js_parseFloat    db 'parseFloat', 0
js_getFloat      db 'getFloat', 0
js_sqrt          db 'sqrt', 0
js_abs           db 'abs', 0
js_floor         db 'floor', 0
js_ceil          db 'ceil', 0
js_round         db 'round', 0
js_sin           db 'sin', 0
js_cos           db 'cos', 0
js_taskDialog    db 'taskDialog', 0
js_addColumn     db 'addColumn', 0
js_addRow        db 'addRow', 0
js_setCell       db 'setCell', 0
js_getCell       db 'getCell', 0
js_rowCount      db 'rowCount', 0
js_addChild      db 'addChild', 0
js_expand        db 'expand', 0
js_indeterminate db 'indeterminate', 0
js_append        db 'append', 0
js_crypto        db 'crypto', 0
js_sha256        db 'sha256', 0
js_hmacSha256    db 'hmacSha256', 0
js_randomHex     db 'randomHex', 0
js_protect       db 'protect', 0
js_unprotect     db 'unprotect', 0
js_reg           db 'reg', 0
js_setStr        db 'setStr', 0
js_setInt        db 'setInt', 0
js_sys           db 'sys', 0
js_cpuCount      db 'cpuCount', 0
js_ramTotalMB    db 'ramTotalMB', 0
js_ramFreeMB     db 'ramFreeMB', 0
js_screenWidth   db 'screenWidth', 0
js_screenHeight  db 'screenHeight', 0
js_uptimeMs      db 'uptimeMs', 0
js_userName      db 'userName', 0
js_computerName  db 'computerName', 0
js_knownFolder   db 'knownFolder', 0
js_time          db 'time', 0
js_unix          db 'unix', 0
js_nowMs         db 'nowMs', 0
js_iso           db 'iso', 0
js_year          db 'year', 0
js_month         db 'month', 0
js_day           db 'day', 0
js_hour          db 'hour', 0
js_minute        db 'minute', 0
js_second        db 'second', 0
js_path          db 'path', 0
js_dir           db 'dir', 0
js_base          db 'base', 0
js_ext           db 'ext', 0
js_selectedText  db 'selectedText', 0
js_setPart       db 'setPart', 0
js_setParts      db 'setParts', 0
js_isChecked     db 'isChecked', 0
js_setChecked    db 'setChecked', 0
js_selectedItems db 'selectedItems', 0
js_toast         db 'toast', 0

ty_int           db 'int', 0
ty_number        db 'number', 0
ty_i64           db 'i64', 0
ty_float         db 'float', 0
ty_f64           db 'f64', 0
ty_double        db 'double', 0
ty_string        db 'string', 0
ty_str           db 'str', 0
ty_bool          db 'bool', 0
ty_boolean       db 'boolean', 0
ty_array         db 'array', 0
ty_arr           db 'arr', 0
ty_map           db 'map', 0
ty_dict          db 'dict', 0
ty_ptr           db 'ptr', 0
