; ============================================================================
; Waml Compiler - Room-Style SQLite3 Database (`db.*`) Parser Bindings
; Included directly inside parse_primary in src/parser.inc
; ============================================================================

.chk_db_mod:
    ident_is r12, r13, js_db
    jz .chk_env_mod
    call advance_tok            ; consume '.'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, js_open
    jnz .db_open
    ident_is r12, r13, js_close
    jnz .db_close
    ident_is r12, r13, js_exec
    jnz .db_exec
    ident_is r12, r13, js_table
    jnz .db_table
    ident_is r12, r13, js_insert
    jnz .db_insert
    ident_is r12, r13, js_findAll
    jnz .db_find_all
    ident_is r12, r13, js_findById
    jnz .db_find_by_id
    ident_is r12, r13, js_deleteById
    jnz .db_delete_by_id
    ident_is r12, r13, js_count
    jnz .db_count
    ident_is r12, r13, js_query
    jnz .db_query
    ident_is r12, r13, js_queryInt
    jnz .db_query_int
    ident_is r12, r13, js_queryText
    jnz .db_query_text
    ident_is r12, r13, js_prepare
    jnz .db_prepare
    ident_is r12, r13, js_bindInt
    jnz .db_bind_int
    ident_is r12, r13, js_bindText
    jnz .db_bind_text
    ident_is r12, r13, js_bindNull
    jnz .db_bind_null
    ident_is r12, r13, js_step
    jnz .db_step
    ident_is r12, r13, js_colInt
    jnz .db_col_int
    ident_is r12, r13, js_colText
    jnz .db_col_text
    ident_is r12, r13, js_colCount
    jnz .db_col_count
    ident_is r12, r13, js_finalize
    jnz .db_finalize
    ident_is r12, r13, js_begin
    jnz .db_begin
    ident_is r12, r13, js_commit
    jnz .db_commit
    ident_is r12, r13, js_rollback
    jnz .db_rollback
    ident_is r12, r13, js_lastId
    jnz .db_last_id
    ident_is r12, r13, js_changes
    jnz .db_changes
    ident_is r12, r13, js_error
    jnz .db_error
    ident_is r12, r13, js_version
    jnz .db_version
    ident_is r12, r13, js_setVersion
    jnz .db_set_version
    ident_is r12, r13, js_getText
    jnz .db_get_text
    ident_is r12, r13, js_getInt
    jnz .db_get_int
    call emit_err_bad_member
    jmp .done

.db_open:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_DB_OPEN
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.db_close:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_DB_CLOSE
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.db_exec:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_DB_EXEC
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.db_table:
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
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_DB_TABLE
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.db_insert:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r12d, eax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_DB_INSERT
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.db_find_all:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_DB_FIND_ALL
    call emit_call_rt
    mov dword [last_expr_type], VAL_ARRAY
    mov dword [last_expr_nullable], 0
    jmp .done

.db_find_by_id:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r12d, eax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_DB_FIND_BY_ID
    call emit_call_rt
    mov dword [last_expr_type], VAL_MAP
    mov dword [last_expr_nullable], 0
    jmp .done

.db_delete_by_id:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r12d, eax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_DB_DELETE_BY_ID
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.db_count:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_DB_COUNT
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.db_query:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_DB_QUERY
    call emit_call_rt
    mov dword [last_expr_type], VAL_ARRAY
    mov dword [last_expr_nullable], 0
    jmp .done

.db_query_int:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_DB_QUERY_INT
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.db_query_text:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_DB_QUERY_TEXT
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.db_prepare:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_DB_PREPARE
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.db_bind_int:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_int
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
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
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
    mov rcx, RT_DB_BIND_INT
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.db_bind_text:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_int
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
    call ensure_str
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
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
    mov rcx, RT_DB_BIND_TEXT
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.db_bind_null:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    mov r12d, eax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_DB_BIND_NULL
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.db_step:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_DB_STEP
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.db_col_int:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    mov r12d, eax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_DB_COL_INT
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.db_col_text:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_int
    call emit_save_rax_temp
    mov r12d, eax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_int
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_DB_COL_TEXT
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.db_col_count:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_DB_COL_COUNT
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.db_finalize:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_DB_FINALIZE
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.db_begin:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov rdx, [off_s_db_begin]
    call emit_lea_rdata
    mov rcx, RT_DB_EXEC
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.db_commit:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov rdx, [off_s_db_commit]
    call emit_lea_rdata
    mov rcx, RT_DB_EXEC
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.db_rollback:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov rdx, [off_s_db_rollback]
    call emit_lea_rdata
    mov rcx, RT_DB_EXEC
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.db_last_id:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_DB_LAST_ID
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.db_changes:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_DB_CHANGES
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.db_error:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_DB_ERROR
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.db_version:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov rdx, [off_s_db_get_ver]
    call emit_lea_rdata
    mov rcx, RT_DB_QUERY_INT
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.db_set_version:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_DB_SET_VER
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.db_get_text:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call emit_save_rax_temp
    mov r12d, eax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_DB_GET_TEXT
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.db_get_int:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call emit_save_rax_temp
    mov r12d, eax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_DB_GET_INT
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done
