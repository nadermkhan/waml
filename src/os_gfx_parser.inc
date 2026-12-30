; ============================================================================
; Waml Compiler - OS Essentials Parser Bindings
; (`env.*`, `fs.*`, `clipboard.*`, `process.*`)
; Included inside parse_primary in src/parser.inc
; ============================================================================

; --- env.args(), env.get(name) ---
.chk_env_mod:
    ident_is r12, r13, js_env
    jz .chk_fs_mod
    call advance_tok            ; consume '.'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, js_args
    jnz .env_args
    ident_is r12, r13, js_get
    jnz .env_get
    call emit_err_bad_member
    jmp .done

.env_args:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_ENV_ARGS
    call emit_call_rt
    mov dword [last_expr_type], VAL_ARRAY
    mov dword [last_expr_elem_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.env_get:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_ENV_GET
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

; --- fs.exists(p), fs.isDir(p), fs.mkdir(p), fs.remove(p), fs.listDir(p), fs.read(p), fs.write(p,s) ---
.chk_fs_mod:
    ident_is r12, r13, js_fs
    jz .chk_clip_mod
    call advance_tok
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, js_exists
    jnz .fs_exists
    ident_is r12, r13, js_isDir
    jnz .fs_is_dir
    ident_is r12, r13, js_mkdir
    jnz .fs_mkdir
    ident_is r12, r13, js_remove
    jnz .fs_remove
    ident_is r12, r13, js_listDir
    jnz .fs_list_dir
    ident_is r12, r13, js_read
    jnz .fs_read
    ident_is r12, r13, js_write
    jnz .fs_write
    call emit_err_bad_member
    jmp .done

.fs_exists:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_FS_EXISTS
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.fs_is_dir:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_FS_IS_DIR
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.fs_mkdir:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_FS_MKDIR
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.fs_remove:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_FS_REMOVE
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.fs_list_dir:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_FS_LIST_DIR
    call emit_call_rt
    mov dword [last_expr_type], VAL_ARRAY
    mov dword [last_expr_elem_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.fs_read:
    mov ecx, TOK_LPAREN
    call expect_tok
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
    mov dword [last_expr_nullable], 0
    jmp .done

.fs_write:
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
    mov rcx, RT_WRITE_FILE
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

; --- clipboard.set(s), clipboard.get() ---
.chk_clip_mod:
    ident_is r12, r13, js_clipboard
    jz .chk_proc_mod
    call advance_tok
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, js_set
    jnz .clip_set
    ident_is r12, r13, js_get
    jnz .clip_get
    call emit_err_bad_member
    jmp .done

.clip_set:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_CLIP_SET
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.clip_get:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_CLIP_GET
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

; --- process.run(cmd), process.exitCode() ---
.chk_proc_mod:
    ident_is r12, r13, js_process
    jz .chk_crypto_mod
    call advance_tok
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, js_run
    jnz .proc_run
    ident_is r12, r13, js_exitCode
    jnz .proc_exit
    call emit_err_bad_member
    jmp .done

.proc_run:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_PROC_RUN
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.proc_exit:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RAX
    mov rdx, G_PROC_EXIT
    call emit_mov_reg_data
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done
