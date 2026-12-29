; ============================================================================
; Waml Compiler - Background Workers (`task.*`) & Hanson Arena (`arena.*`)
; Included directly inside parse_primary in src/parser.inc
; ============================================================================

; --- task.run(workFn, doneFn), task.spawn(workFn), task.join(h)/wait(h),
;     task.joinStr(h), task.active(), task.sleep(ms) ---
.chk_task_mod:
    ident_is r12, r13, js_task
    jz .chk_arena_mod
    call advance_tok            ; consume '.'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, js_run
    jnz .tk_run
    ident_is r12, r13, js_spawn
    jnz .tk_spawn
    ident_is r12, r13, js_join
    jnz .tk_join
    ident_is r12, r13, js_wait
    jnz .tk_join
    ident_is r12, r13, js_joinStr
    jnz .tk_join_str
    ident_is r12, r13, js_active
    jnz .tk_active
    ident_is r12, r13, js_sleep
    jnz .tk_sleep
    call emit_err_bad_member
    jmp .done

; task.run(workFn, doneFn) -> spawns worker thread; marshals doneFn(res) onto UI thread via WM_APP+1
.tk_run:
    mov ecx, TOK_LPAREN
    call expect_tok
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov rsi, [rax + TOK.ptr]
    mov rcx, [rax + TOK.len]
    call advance_tok
    call find_or_add_fn
    mov r12, rax                ; workFn index
    imul rbx, r12, FN_SIZE
    add rbx, [fn_table]
    inc dword [rbx + FN.call_count]
    mov ecx, TOK_COMMA
    call expect_tok
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov rsi, [rax + TOK.ptr]
    mov rcx, [rax + TOK.len]
    call advance_tok
    call find_or_add_fn
    mov r13, rax                ; doneFn index
    imul rbx, r13, FN_SIZE
    add rbx, [fn_table]
    inc dword [rbx + FN.call_count]
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov rdx, r12
    call emit_lea_func
    mov cl, REG_RDX
    mov rdx, r13
    call emit_lea_func
    mov rcx, RT_TASK_RUN
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

; task.spawn(workFn) -> returns task handle for task.join / task.joinStr
.tk_spawn:
    mov ecx, TOK_LPAREN
    call expect_tok
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov rsi, [rax + TOK.ptr]
    mov rcx, [rax + TOK.len]
    call advance_tok
    call find_or_add_fn
    mov r12, rax
    imul rbx, r12, FN_SIZE
    add rbx, [fn_table]
    inc dword [rbx + FN.call_count]
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov rdx, r12
    call emit_lea_func
    mov rcx, RT_TASK_SPAWN
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.tk_join:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_TASK_JOIN
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.tk_join_str:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_TASK_JOIN_STR
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.tk_active:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RAX
    mov rdx, G_TASK_ACTIVE
    call emit_mov_reg_data
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.tk_sleep:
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

; --- arena.reset(), arena.used(), arena.slabs(), arena.resets() ---
.chk_arena_mod:
    ident_is r12, r13, js_arena
    jz .chk_db_mod
    call advance_tok            ; consume '.'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, js_reset
    jnz .ar_reset
    ident_is r12, r13, js_used
    jnz .ar_used
    ident_is r12, r13, js_slabs
    jnz .ar_slabs
    ident_is r12, r13, js_resets
    jnz .ar_resets
    call emit_err_bad_member
    jmp .done

.ar_reset:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_ARENA_RESET
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.ar_used:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_ARENA_USED
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.ar_slabs:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_ARENA_SLABS
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.ar_resets:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RAX
    mov rdx, G_ARENA_RESETS
    call emit_mov_reg_data
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done
