; ============================================================================
; Waml Compiler - Embedded Room-Style SQLite3 Database Runtime
; Uses Windows built-in winsqlite3.dll (SQLite 3.x) — zero extra DLLs, zero bloat.
; Provides ACID SQLite3, WAL mode, prepared statements, migrations (user_version),
; and Room-style CRUD helpers: db.open/close/exec/table/insert/findAll/findById/
; deleteById/count/query/queryInt/queryText/prepare/bind*/step/col*/finalize/
; begin/commit/rollback/lastId/changes/error/version/setVersion.
; ============================================================================

emit_db_strings:
    macro _add_db_str dst, lbl {
        lea rsi, [lbl]
        call rdata_add_zstr
        mov [dst], rax
    }
    _add_db_str off_s_db_dll,       rt_s_db_dll
    _add_db_str off_s_db_open,      rt_s_db_open
    _add_db_str off_s_db_close,     rt_s_db_close
    _add_db_str off_s_db_exec,      rt_s_db_exec
    _add_db_str off_s_db_prepare,   rt_s_db_prepare
    _add_db_str off_s_db_bind_int,  rt_s_db_bind_int
    _add_db_str off_s_db_bind_text, rt_s_db_bind_text
    _add_db_str off_s_db_bind_null, rt_s_db_bind_null
    _add_db_str off_s_db_step,      rt_s_db_step
    _add_db_str off_s_db_col_count, rt_s_db_col_count
    _add_db_str off_s_db_col_name,  rt_s_db_col_name
    _add_db_str off_s_db_col_int,   rt_s_db_col_int
    _add_db_str off_s_db_col_text,  rt_s_db_col_text
    _add_db_str off_s_db_finalize,  rt_s_db_finalize
    _add_db_str off_s_db_last_id,   rt_s_db_last_id
    _add_db_str off_s_db_changes,   rt_s_db_changes
    _add_db_str off_s_db_errmsg,    rt_s_db_errmsg
    _add_db_str off_s_db_pragmas,   rt_s_db_pragmas
    _add_db_str off_s_db_begin,     rt_s_db_begin
    _add_db_str off_s_db_commit,    rt_s_db_commit
    _add_db_str off_s_db_rollback,  rt_s_db_rollback
    _add_db_str off_s_db_get_ver,   rt_s_db_get_ver
    _add_db_str off_s_db_set_ver,   rt_s_db_set_ver
    _add_db_str off_s_db_ct_pre,    rt_s_db_ct_pre
    _add_db_str off_s_db_ct_mid,    rt_s_db_ct_mid
    _add_db_str off_s_db_ct_end,    rt_s_db_ct_end
    _add_db_str off_s_db_sel_pre,   rt_s_db_sel_pre
    _add_db_str off_s_db_where_id,  rt_s_db_where_id
    _add_db_str off_s_db_del_pre,   rt_s_db_del_pre
    _add_db_str off_s_db_del_end,   rt_s_db_del_end
    _add_db_str off_s_db_cnt_pre,   rt_s_db_cnt_pre
    _add_db_str off_s_db_ins_pre,   rt_s_db_ins_pre
    _add_db_str off_s_db_ins_mid,   rt_s_db_ins_mid
    _add_db_str off_s_db_ins_end,   rt_s_db_ins_end
    _add_db_str off_s_db_comma,     rt_s_db_comma
    _add_db_str off_s_db_qmark,     rt_s_db_qmark
    _add_db_str off_s_db_cqmark,    rt_s_db_cqmark
    _add_db_str off_s_db_semi,      rt_s_db_semi
    ret

; Small codegen helper for `call rax` (FF D0)
emit_call_rax_db:
    mov ax, 0xD0FF
    call emit_w
    ret

; Helper: resolve one sqlite3 symbol into G_DB_FN_*
; rcx = [off_s_db_*], rdx = G_DB_FN_*
emit_db_resolve_sym:
    push rdx
    push rcx
    mov cl, REG_RCX
    mov rdx, G_DB_DLL
    call emit_mov_reg_data
    pop rdx
    mov cl, REG_RDX
    call emit_lea_rdata
    mov rcx, IMP_GetProcAddress
    call emit_call_iat
    pop rcx
    mov dl, REG_RAX
    call emit_mov_data_reg
    ret

; Helper: strcat(dst_rbp_off, src_in_rdx) using RT_STRCAT? No — append in place using lstrcatA!
emit_db_strcat_rbp_rdata:
    ; ecx = rbp_disp holding buf ptr, rdx = rdata offset
    push rdx
    mov edx, ecx
    mov cl, REG_RCX
    call emit_mov_reg_rbp
    pop rdx
    mov cl, REG_RDX
    call emit_lea_rdata
    mov rcx, IMP_lstrcatA
    call emit_call_iat
    ret

emit_db_strcat_rbp_rbp:
    ; ecx = rbp_disp dst buf ptr, edx = rbp_disp src ptr
    push rdx
    mov edx, ecx
    mov cl, REG_RCX
    call emit_mov_reg_rbp
    pop rdx
    mov cl, REG_RDX
    call emit_mov_reg_rbp
    mov rcx, IMP_lstrcatA
    call emit_call_iat
    ret

; Emit `sqlite3_column_count(stmt)`.. helper: calls G_DB_FN_COL_COUNT etc.
emit_db_runtime:

    ; ========================================================================
    ; 86. RT_DB_INIT() -> 1 if winsqlite3.dll loaded & resolved, 0 otherwise
    ; ========================================================================
    mov rcx, RT_DB_INIT
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    ; Fast path: already initialized?
    mov cl, REG_RAX
    mov rdx, G_DB_FN_OPEN
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    call emit_epilogue

    mov rcx, r12
    call patch_rel32_here
    ; LoadLibraryA("winsqlite3.dll")
    mov cl, REG_RCX
    mov rdx, [off_s_db_dll]
    call emit_lea_rdata
    mov rcx, IMP_LoadLibraryA
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    xor eax, eax
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue

    mov rcx, r12
    call patch_rel32_here
    mov rcx, G_DB_DLL
    mov dl, REG_RAX
    call emit_mov_data_reg

    mov rcx, [off_s_db_open]
    mov rdx, G_DB_FN_OPEN
    call emit_db_resolve_sym
    mov rcx, [off_s_db_close]
    mov rdx, G_DB_FN_CLOSE
    call emit_db_resolve_sym
    mov rcx, [off_s_db_exec]
    mov rdx, G_DB_FN_EXEC
    call emit_db_resolve_sym
    mov rcx, [off_s_db_prepare]
    mov rdx, G_DB_FN_PREPARE
    call emit_db_resolve_sym
    mov rcx, [off_s_db_bind_int]
    mov rdx, G_DB_FN_BIND_INT
    call emit_db_resolve_sym
    mov rcx, [off_s_db_bind_text]
    mov rdx, G_DB_FN_BIND_TEXT
    call emit_db_resolve_sym
    mov rcx, [off_s_db_bind_null]
    mov rdx, G_DB_FN_BIND_NULL
    call emit_db_resolve_sym
    mov rcx, [off_s_db_step]
    mov rdx, G_DB_FN_STEP
    call emit_db_resolve_sym
    mov rcx, [off_s_db_col_count]
    mov rdx, G_DB_FN_COL_COUNT
    call emit_db_resolve_sym
    mov rcx, [off_s_db_col_name]
    mov rdx, G_DB_FN_COL_NAME
    call emit_db_resolve_sym
    mov rcx, [off_s_db_col_int]
    mov rdx, G_DB_FN_COL_INT
    call emit_db_resolve_sym
    mov rcx, [off_s_db_col_text]
    mov rdx, G_DB_FN_COL_TEXT
    call emit_db_resolve_sym
    mov rcx, [off_s_db_finalize]
    mov rdx, G_DB_FN_FINALIZE
    call emit_db_resolve_sym
    mov rcx, [off_s_db_last_id]
    mov rdx, G_DB_FN_LAST_ID
    call emit_db_resolve_sym
    mov rcx, [off_s_db_changes]
    mov rdx, G_DB_FN_CHANGES
    call emit_db_resolve_sym
    mov rcx, [off_s_db_errmsg]
    mov rdx, G_DB_FN_ERRMSG
    call emit_db_resolve_sym

    ; Check open ptr resolved
    mov cl, REG_RAX
    mov rdx, G_DB_FN_OPEN
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_setcc_rax
    call emit_epilogue

    ; ========================================================================
    ; 87. RT_DB_OPEN(rcx = utf8_path) -> 1 on success, 0 on failure
    ; ========================================================================
    mov rcx, RT_DB_OPEN
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; path
    mov rcx, RT_DB_INIT
    call emit_call_rt
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    ; Close prior handle if open
    mov rcx, RT_DB_CLOSE
    call emit_call_rt
    ; sqlite3_open_v2(path, &G_DB_HANDLE, 6, 0)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, G_DB_HANDLE
    call emit_lea_data
    mov cl, REG_R8
    mov rdx, 6                  ; SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RAX
    mov rdx, G_DB_FN_OPEN
    call emit_mov_reg_data
    call emit_call_rax_db
    ; Check eax == 0
    mov al, 0x85
    call emit_b
    mov al, 0xC0                ; test eax, eax
    call emit_b
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    ; Failed -> close any partial handle and return 0
    mov rcx, RT_DB_CLOSE
    call emit_call_rt
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_jmp_placeholder
    mov r14, rax

    mov rcx, r13
    call patch_rel32_here
    ; Enable WAL & foreign keys (best-effort)
    mov cl, REG_RCX
    mov rdx, [off_s_db_pragmas]
    call emit_lea_rdata
    mov rcx, RT_DB_EXEC
    call emit_call_rt
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    mov rcx, r14
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 88. RT_DB_CLOSE() -> 1
    ; ========================================================================
    mov rcx, RT_DB_CLOSE
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov cl, REG_RCX
    mov rdx, G_DB_HANDLE
    call emit_mov_reg_data
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov rdx, G_DB_FN_CLOSE
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RCX
    mov rdx, G_DB_HANDLE
    call emit_mov_reg_data
    call emit_call_rax_db
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_DB_HANDLE
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    call emit_epilogue

    ; ========================================================================
    ; 89. RT_DB_EXEC(rcx = sql) -> 1 on SQLITE_OK, 0 otherwise
    ; ========================================================================
    mov rcx, RT_DB_EXEC
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; sql
    mov cl, REG_RAX
    mov rdx, G_DB_HANDLE
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov rdx, G_DB_HANDLE
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp       ; sql
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32     ; errmsg = NULL
    mov cl, REG_RAX
    mov rdx, G_DB_FN_EXEC
    call emit_mov_reg_data
    call emit_call_rax_db
    mov al, 0x85
    call emit_b
    mov al, 0xC0                ; test eax, eax
    call emit_b
    mov cl, CC_E
    call emit_setcc_rax
    call emit_jmp_placeholder
    mov r13, rax
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, r13
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 90. RT_DB_TABLE(rcx = tableName, rdx = schemaCols) -> 1 on success
    ;     Executes: CREATE TABLE IF NOT EXISTS <name> (<schema>);
    ; ========================================================================
    mov rcx, RT_DB_TABLE
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; name
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; schema
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; buf
    ; copy prefix
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, [off_s_db_ct_pre]
    call emit_lea_rdata
    mov cl, REG_R8
    mov rdx, STR_BUF_SIZE
    call emit_mov_reg_imm64
    mov rcx, IMP_lstrcpynA
    call emit_call_iat
    ; append name
    mov ecx, 24
    mov edx, 8
    call emit_db_strcat_rbp_rbp
    ; append " ("
    mov ecx, 24
    mov rdx, [off_s_db_ct_mid]
    call emit_db_strcat_rbp_rdata
    ; append schema
    mov ecx, 24
    mov edx, 16
    call emit_db_strcat_rbp_rbp
    ; append ");"
    mov ecx, 24
    mov rdx, [off_s_db_ct_end]
    call emit_db_strcat_rbp_rdata
    ; exec
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_DB_EXEC
    call emit_call_rt
    call emit_epilogue

    ; ========================================================================
    ; 99. RT_DB_PREPARE(rcx = sql) -> sqlite3_stmt* (or 0 on error)
    ; ========================================================================
    mov rcx, RT_DB_PREPARE
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; sql
    mov ecx, 16
    xor edx, edx
    call emit_mov_rbp_q_imm     ; stmt = 0
    mov cl, REG_RAX
    mov rdx, G_DB_HANDLE
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov rdx, G_DB_HANDLE
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp       ; sql
    mov cl, REG_R8
    mov rdx, -1                 ; nByte = -1 (NUL-terminated)
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 16
    call emit_lea_rbp           ; &stmt
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32     ; pzTail = NULL
    mov cl, REG_RAX
    mov rdx, G_DB_FN_PREPARE
    call emit_mov_reg_data
    call emit_call_rax_db
    mov al, 0x85
    call emit_b
    mov al, 0xC0                ; test eax, eax
    call emit_b
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    mov ecx, 16
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov rcx, r13
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_epilogue

    ; ========================================================================
    ; 100. RT_DB_BIND_INT(rcx=stmt, rdx=idx, r8=val) -> 1 on SQLITE_OK
    ; ========================================================================
    mov rcx, RT_DB_BIND_INT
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
    mov cl, REG_RAX
    mov rdx, G_DB_FN_BIND_INT
    call emit_mov_reg_data
    call emit_call_rax_db
    mov al, 0x85
    call emit_b
    mov al, 0xC0
    call emit_b
    mov cl, CC_E
    call emit_setcc_rax
    call emit_jmp_placeholder
    mov r13, rax
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, r13
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 101. RT_DB_BIND_TEXT(rcx=stmt, rdx=idx, r8=str) -> 1 on SQLITE_OK
    ; ========================================================================
    mov rcx, RT_DB_BIND_TEXT
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    ; Guard NULL string -> ""
    mov cl, REG_RAX
    mov dl, REG_R8
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_R8
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_R9
    mov rdx, -1                 ; nByte = -1
    call emit_mov_reg_imm64
    mov ecx, 0x20
    mov edx, -1                 ; SQLITE_TRANSIENT = -1
    call emit_mov_rsp_imm32
    mov cl, REG_RAX
    mov rdx, G_DB_FN_BIND_TEXT
    call emit_mov_reg_data
    call emit_call_rax_db
    mov al, 0x85
    call emit_b
    mov al, 0xC0
    call emit_b
    mov cl, CC_E
    call emit_setcc_rax
    call emit_jmp_placeholder
    mov r14, rax
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, r14
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 102. RT_DB_BIND_NULL(rcx=stmt, rdx=idx) -> 1 on SQLITE_OK
    ; ========================================================================
    mov rcx, RT_DB_BIND_NULL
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
    mov cl, REG_RAX
    mov rdx, G_DB_FN_BIND_NULL
    call emit_mov_reg_data
    call emit_call_rax_db
    mov al, 0x85
    call emit_b
    mov al, 0xC0
    call emit_b
    mov cl, CC_E
    call emit_setcc_rax
    call emit_jmp_placeholder
    mov r13, rax
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, r13
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 103. RT_DB_STEP(rcx=stmt) -> 1 (SQLITE_ROW=100), 0 (DONE=101), -1 (err)
    ; ========================================================================
    mov rcx, RT_DB_STEP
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
    mov cl, REG_RAX
    mov rdx, G_DB_FN_STEP
    call emit_mov_reg_data
    call emit_call_rax_db
    ; cmp eax, 100
    mov al, 0x3D
    call emit_b
    mov eax, 100
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    call emit_jmp_placeholder
    mov r14, rax

    mov rcx, r13
    call patch_rel32_here
    ; cmp eax, 101
    mov al, 0x3D
    call emit_b
    mov eax, 101
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r15, rax
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_jmp_placeholder
    push rax

    mov rcx, r15
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, -1
    call emit_mov_reg_imm64
    pop rcx
    call patch_rel32_here
    mov rcx, r14
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 104. RT_DB_COL_INT(rcx=stmt, rdx=col) -> int64
    ; ========================================================================
    mov rcx, RT_DB_COL_INT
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
    mov cl, REG_RAX
    mov rdx, G_DB_FN_COL_INT
    call emit_mov_reg_data
    call emit_call_rax_db
    call emit_jmp_placeholder
    mov r13, rax
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, r13
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 105. RT_DB_COL_TEXT(rcx=stmt, rdx=col) -> heap-duped UTF-8 string (or "")
    ; ========================================================================
    mov rcx, RT_DB_COL_TEXT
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
    mov cl, REG_RAX
    mov rdx, G_DB_FN_COL_TEXT
    call emit_mov_reg_data
    call emit_call_rax_db
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_STR_DUP
    call emit_call_rt
    call emit_jmp_placeholder
    mov r14, rax
    mov rcx, r12
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    mov rcx, r14
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 106. RT_DB_COL_COUNT(rcx=stmt) -> int64
    ; ========================================================================
    mov rcx, RT_DB_COL_COUNT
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
    mov cl, REG_RAX
    mov rdx, G_DB_FN_COL_COUNT
    call emit_mov_reg_data
    call emit_call_rax_db
    movsxd_eax_rax:
    mov al, 0x48
    call emit_b
    mov ax, 0xC063              ; movsxd rax, eax
    call emit_w
    call emit_jmp_placeholder
    mov r13, rax
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, r13
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 107. RT_DB_FINALIZE(rcx=stmt) -> 1 on SQLITE_OK
    ; ========================================================================
    mov rcx, RT_DB_FINALIZE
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
    mov cl, REG_RAX
    mov rdx, G_DB_FN_FINALIZE
    call emit_mov_reg_data
    call emit_call_rax_db
    mov al, 0x85
    call emit_b
    mov al, 0xC0
    call emit_b
    mov cl, CC_E
    call emit_setcc_rax
    call emit_jmp_placeholder
    mov r13, rax
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, r13
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 108. RT_DB_LAST_ID() -> int64
    ; ========================================================================
    mov rcx, RT_DB_LAST_ID
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov cl, REG_RCX
    mov rdx, G_DB_HANDLE
    call emit_mov_reg_data
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov rdx, G_DB_FN_LAST_ID
    call emit_mov_reg_data
    call emit_call_rax_db
    call emit_jmp_placeholder
    mov r13, rax
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, r13
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 109. RT_DB_CHANGES() -> int64
    ; ========================================================================
    mov rcx, RT_DB_CHANGES
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov cl, REG_RCX
    mov rdx, G_DB_HANDLE
    call emit_mov_reg_data
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov rdx, G_DB_FN_CHANGES
    call emit_mov_reg_data
    call emit_call_rax_db
    mov al, 0x48
    call emit_b
    mov ax, 0xC063              ; movsxd rax, eax
    call emit_w
    call emit_jmp_placeholder
    mov r13, rax
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, r13
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 110. RT_DB_ERROR() -> error message string (or "")
    ; ========================================================================
    mov rcx, RT_DB_ERROR
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov cl, REG_RCX
    mov rdx, G_DB_HANDLE
    call emit_mov_reg_data
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RAX
    mov rdx, G_DB_FN_ERRMSG
    call emit_mov_reg_data
    call emit_call_rax_db
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_STR_DUP
    call emit_call_rt
    call emit_jmp_placeholder
    mov r14, rax
    mov rcx, r12
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    mov rcx, r14
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 92. RT_DB_QUERY_INT(rcx=sql) -> int64 (first col of first row, else 0)
    ; ========================================================================
    mov rcx, RT_DB_QUERY_INT
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov rcx, RT_DB_PREPARE
    call emit_call_rt
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; stmt
    mov ecx, 16
    xor edx, edx
    call emit_mov_rbp_q_imm     ; res = 0
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_DB_STEP
    call emit_call_rt
    ; cmp rax, 1
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 1
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, RT_DB_COL_INT
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_DB_FINALIZE
    call emit_call_rt
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_epilogue

    ; ========================================================================
    ; 93. RT_DB_QUERY_TEXT(rcx=sql) -> string (first col of first row, else "")
    ; ========================================================================
    mov rcx, RT_DB_QUERY_TEXT
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov rcx, RT_DB_PREPARE
    call emit_call_rt
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; stmt
    mov cl, REG_RDX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; res = ""
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_DB_STEP
    call emit_call_rt
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 1
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, RT_DB_COL_TEXT
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_DB_FINALIZE
    call emit_call_rt
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_epilogue

    ; ========================================================================
    ; 91. RT_DB_QUERY(rcx=sql) -> array* of map* rows
    ; ========================================================================
    mov rcx, RT_DB_QUERY
    call set_rt_entry
    mov ecx, 0x70
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; sql
    mov rcx, RT_ARR_NEW
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; rows[]
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_DB_PREPARE
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; stmt
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax                ; -> done_no_fin

    ; Row loop
    mov r13, [text_len]         ; row_loop_top
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_DB_STEP
    call emit_call_rt
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 1
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r14, rax                ; -> end_rows

    ; Allocate row map
    mov rcx, RT_MAP_NEW
    call emit_call_rt
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; rowMap

    ; colCount -> [rbp-40]
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_DB_COL_COUNT
    call emit_call_rt
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 48
    xor edx, edx
    call emit_mov_rbp_q_imm     ; col = 0

    ; Column loop
    mov r15, [text_len]         ; col_loop_top
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp       ; col
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp       ; colCount
    call emit_cmp_rcx_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    push rax                    ; -> end_cols

    ; colName = RT_STR_DUP(sqlite3_column_name(stmt, col)) -> [rbp-56]
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    mov rdx, G_DB_FN_COL_NAME
    call emit_mov_reg_data
    call emit_call_rax_db
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_STR_DUP
    call emit_call_rt
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; colVal = RT_DB_COL_TEXT(stmt, col) -> r8
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, RT_DB_COL_TEXT
    call emit_call_rt
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp       ; rowMap
    mov cl, REG_RDX
    mov edx, 56
    call emit_mov_reg_rbp       ; colName
    mov cl, REG_R9
    mov rdx, 2                  ; tag = 2 (heap string)
    call emit_mov_reg_imm64
    mov rcx, RT_MAP_SET
    call emit_call_rt

    ; col++
    mov cl, REG_RAX
    mov edx, 48
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0xFF
    call emit_b
    mov al, 0xC0
    call emit_b
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r15
    call emit_jmp_to

    pop rcx                     ; end_cols
    call patch_rel32_here
    ; rows.push(rowMap) (tag 6 = map)
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 32
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov rdx, 6
    call emit_mov_reg_imm64
    mov rcx, RT_ARR_PUSH
    call emit_call_rt
    mov rcx, r13
    call emit_jmp_to

    mov rcx, r14                ; end_rows
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_DB_FINALIZE
    call emit_call_rt

    mov rcx, r12                ; done_no_fin
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_epilogue

    ; ========================================================================
    ; 94. RT_DB_INSERT(rcx=table, rdx=rowMap) -> rowid (or -1 on error)
    ;     Room-style safe parameterized INSERT using sqlite3_bind_text!
    ; ========================================================================
    mov rcx, RT_DB_INSERT
    call set_rt_entry
    mov ecx, 0x80
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; table
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; rowMap
    ; result = -1
    mov cl, REG_RAX
    mov rdx, -1
    call emit_mov_reg_imm64
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Guard map != 0 && cap > 0
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax                ; -> done_err

    ; Allocate SQL buffer in scratch -> [rbp-24]
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, [off_s_db_ins_pre] ; "INSERT INTO "
    call emit_lea_rdata
    mov cl, REG_R8
    mov rdx, STR_BUF_SIZE
    call emit_mov_reg_imm64
    mov rcx, IMP_lstrcpynA
    call emit_call_iat
    mov ecx, 24
    mov edx, 8
    call emit_db_strcat_rbp_rbp
    mov ecx, 24
    mov rdx, [off_s_db_ct_mid]  ; " ("
    call emit_db_strcat_rbp_rdata

    ; Pass 1: append column names (used slots in rowMap)
    mov ecx, 32
    xor edx, edx
    call emit_mov_rbp_q_imm     ; idx = 0
    mov ecx, 40
    xor edx, edx
    call emit_mov_rbp_q_imm     ; colCount = 0

    mov r13, [text_len]         ; p1_loop
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp       ; map
    mov eax, 0x08408B48         ; mov rax, [rax+8] (cap)
    call emit_d
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp       ; idx
    call emit_cmp_rcx_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    push rax                    ; -> p1_end

    ; entry = map.entries + idx*24 -> [rbp-48]
    mov eax, 0x18C96B48         ; imul rcx, rcx, 24
    call emit_d
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov eax, 0x10408B48         ; mov rax, [rax+16] (entries)
    call emit_d
    mov al, 0x48
    call emit_b
    mov al, 0x01
    call emit_b
    mov al, 0xC8                ; add rax, rcx
    call emit_b
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov eax, 0x10408B48         ; mov rax, [rax+16] (entry.used: 1=int, 2=str; skip 0=empty, 3=tombstone)
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xC8FF              ; dec rax
    call emit_w
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 1
    call emit_b
    mov cl, CC_A
    call emit_jcc_placeholder
    mov r14, rax                ; -> p1_next

    ; If colCount > 0, append ", "
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov ecx, 24
    mov rdx, [off_s_db_comma]
    call emit_db_strcat_rbp_rdata
    pop rcx
    call patch_rel32_here

    ; Append entry.key_ptr ([entry+0])
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0x8B
    call emit_b
    mov al, 0x12                ; mov rdx, [rdx]
    call emit_b
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_lstrcatA
    call emit_call_iat

    ; colCount++
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0xFF
    call emit_b
    mov al, 0xC0
    call emit_b
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov rcx, r14                ; p1_next
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0xFF
    call emit_b
    mov al, 0xC0
    call emit_b
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r13
    call emit_jmp_to

    pop rcx                     ; p1_end
    call patch_rel32_here
    ; If colCount == 0 -> done_err
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> zero_cols_err

    ; Append ") VALUES ("
    mov ecx, 24
    mov rdx, [off_s_db_ins_mid]
    call emit_db_strcat_rbp_rdata
    ; First "?" then (colCount - 1) ",?"
    mov ecx, 24
    mov rdx, [off_s_db_qmark]
    call emit_db_strcat_rbp_rdata
    mov ecx, 32
    mov edx, 1
    call emit_mov_rbp_q_imm     ; i = 1
    mov r13, [text_len]         ; qm_loop
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    call emit_cmp_rcx_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    push rax                    ; -> qm_end
    mov ecx, 24
    mov rdx, [off_s_db_cqmark]
    call emit_db_strcat_rbp_rdata
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0xFF
    call emit_b
    mov al, 0xC0
    call emit_b
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r13
    call emit_jmp_to
    pop rcx                     ; qm_end
    call patch_rel32_here
    mov ecx, 24
    mov rdx, [off_s_db_ins_end] ; ");"
    call emit_db_strcat_rbp_rdata

    ; Prepare SQL statement -> [rbp-56]
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_DB_PREPARE
    call emit_call_rt
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> prep_err

    ; Pass 2: bind values (1-based bindIdx in [rbp-40], reuse idx in [rbp-32])
    mov ecx, 32
    xor edx, edx
    call emit_mov_rbp_q_imm     ; idx = 0
    mov ecx, 40
    mov edx, 1
    call emit_mov_rbp_q_imm     ; bindIdx = 1
    mov r13, [text_len]         ; p2_loop
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov eax, 0x08408B48         ; cap
    call emit_d
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    call emit_cmp_rcx_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    push rax                    ; -> p2_end

    mov eax, 0x18C96B48
    call emit_d
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov eax, 0x10408B48
    call emit_d
    mov al, 0x48
    call emit_b
    mov al, 0x01
    call emit_b
    mov al, 0xC8
    call emit_b
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov eax, 0x10408B48         ; entry.used (1=int, 2=str; skip 0=empty, 3=tombstone)
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xC8FF
    call emit_w
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 1
    call emit_b
    mov cl, CC_A
    call emit_jcc_placeholder
    mov r14, rax                ; -> p2_next

    ; Inspect entry.tag ([entry+16]): 2 -> bind_text, 1 -> bind_int!
    mov cl, REG_RAX
    mov edx, 48
    call emit_mov_reg_rbp
    mov eax, 0x10408B48         ; mov rax, [rax+16] (tag)
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 2
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax                    ; -> bind_as_int

    ; bind_text(stmt, bindIdx, entry.val)
    mov cl, REG_R8
    mov edx, 48
    call emit_mov_reg_rbp
    mov eax, 0x08408B4D         ; mov r8, [r8+8]
    call emit_d
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp       ; stmt
    mov cl, REG_RDX
    mov edx, 40
    call emit_mov_reg_rbp       ; bindIdx
    mov rcx, RT_DB_BIND_TEXT
    call emit_call_rt
    call emit_jmp_placeholder
    push rax                    ; -> bind_done

    ; bind_as_int: bind_int(stmt, bindIdx, entry.val)
    pop rbx                     ; swap top two stack entries
    pop rcx
    push rbx
    call patch_rel32_here
    mov cl, REG_R8
    mov edx, 48
    call emit_mov_reg_rbp
    mov eax, 0x08408B4D         ; mov r8, [r8+8]
    call emit_d
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp       ; stmt
    mov cl, REG_RDX
    mov edx, 40
    call emit_mov_reg_rbp       ; bindIdx
    mov rcx, RT_DB_BIND_INT
    call emit_call_rt

    pop rcx                     ; bind_done
    call patch_rel32_here

    ; bindIdx++
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0xFF
    call emit_b
    mov al, 0xC0
    call emit_b
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov rcx, r14                ; p2_next
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0xFF
    call emit_b
    mov al, 0xC0
    call emit_b
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r13
    call emit_jmp_to

    pop rcx                     ; p2_end
    call patch_rel32_here
    ; Step & save lastId if step == 0 (SQLITE_DONE)
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov rcx, RT_DB_STEP
    call emit_call_rt
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r14, rax
    mov rcx, RT_DB_LAST_ID
    call emit_call_rt
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r14
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov rcx, RT_DB_FINALIZE
    call emit_call_rt

    pop rcx                     ; prep_err
    call patch_rel32_here
    pop rcx                     ; zero_cols_err
    call patch_rel32_here
    mov rcx, r12                ; done_err
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    call emit_epilogue

    ; ========================================================================
    ; 95. RT_DB_FIND_ALL(rcx=table) -> array* of map* rows
    ; ========================================================================
    mov rcx, RT_DB_FIND_ALL
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, [off_s_db_sel_pre] ; "SELECT * FROM "
    call emit_lea_rdata
    mov cl, REG_R8
    mov rdx, STR_BUF_SIZE
    call emit_mov_reg_imm64
    mov rcx, IMP_lstrcpynA
    call emit_call_iat
    mov ecx, 16
    mov edx, 8
    call emit_db_strcat_rbp_rbp
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_DB_QUERY
    call emit_call_rt
    call emit_epilogue

    ; ========================================================================
    ; 96. RT_DB_FIND_BY_ID(rcx=table, rdx=id) -> map* (empty if not found)
    ; ========================================================================
    mov rcx, RT_DB_FIND_BY_ID
    call set_rt_entry
    mov ecx, 0x70
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; table
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; id
    mov rcx, RT_MAP_NEW
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; rowMap
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; sqlBuf
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, [off_s_db_sel_pre] ; "SELECT * FROM "
    call emit_lea_rdata
    mov cl, REG_R8
    mov rdx, STR_BUF_SIZE
    call emit_mov_reg_imm64
    mov rcx, IMP_lstrcpynA
    call emit_call_iat
    mov ecx, 32
    mov edx, 8
    call emit_db_strcat_rbp_rbp
    mov ecx, 32
    mov rdx, [off_s_db_where_id] ; " WHERE id = ? LIMIT 1;"
    call emit_db_strcat_rbp_rdata
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, RT_DB_PREPARE
    call emit_call_rt
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; stmt
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, 1
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_DB_BIND_INT
    call emit_call_rt
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, RT_DB_STEP
    call emit_call_rt
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 1
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    ; Read columns into rowMap
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, RT_DB_COL_COUNT
    call emit_call_rt
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 56
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov r14, [text_len]         ; fbi_col_loop
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    mov edx, 48
    call emit_mov_reg_rbp
    call emit_cmp_rcx_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    mov rdx, G_DB_FN_COL_NAME
    call emit_mov_reg_data
    call emit_call_rax_db
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_STR_DUP
    call emit_call_rt
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 56
    call emit_mov_reg_rbp
    mov rcx, RT_DB_COL_TEXT
    call emit_call_rt
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 64
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov rdx, 2                  ; tag = 2 (heap string)
    call emit_mov_reg_imm64
    mov rcx, RT_MAP_SET
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov al, 0xFF
    call emit_b
    mov al, 0xC0
    call emit_b
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r14
    call emit_jmp_to
    pop rcx
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, RT_DB_FINALIZE
    call emit_call_rt
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    call emit_epilogue

    ; ========================================================================
    ; 97. RT_DB_DELETE_BY_ID(rcx=table, rdx=id) -> affected row count
    ; ========================================================================
    mov rcx, RT_DB_DELETE_BY_ID
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; table
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; id
    mov ecx, 40
    xor edx, edx
    call emit_mov_rbp_q_imm     ; changed = 0
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, [off_s_db_del_pre] ; "DELETE FROM "
    call emit_lea_rdata
    mov cl, REG_R8
    mov rdx, STR_BUF_SIZE
    call emit_mov_reg_imm64
    mov rcx, IMP_lstrcpynA
    call emit_call_iat
    mov ecx, 24
    mov edx, 8
    call emit_db_strcat_rbp_rbp
    mov ecx, 24
    mov rdx, [off_s_db_del_end] ; " WHERE id = ?;"
    call emit_db_strcat_rbp_rdata
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_DB_PREPARE
    call emit_call_rt
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, 1
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_DB_BIND_INT
    call emit_call_rt
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, RT_DB_STEP
    call emit_call_rt
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov rcx, RT_DB_CHANGES
    call emit_call_rt
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, RT_DB_FINALIZE
    call emit_call_rt
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    call emit_epilogue

    ; ========================================================================
    ; 98. RT_DB_COUNT(rcx=table) -> row count
    ; ========================================================================
    mov rcx, RT_DB_COUNT
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, [off_s_db_cnt_pre] ; "SELECT COUNT(*) FROM "
    call emit_lea_rdata
    mov cl, REG_R8
    mov rdx, STR_BUF_SIZE
    call emit_mov_reg_imm64
    mov rcx, IMP_lstrcpynA
    call emit_call_iat
    mov ecx, 16
    mov edx, 8
    call emit_db_strcat_rbp_rbp
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_DB_QUERY_INT
    call emit_call_rt
    call emit_epilogue

    ; ========================================================================
    ; 111. RT_DB_SET_VER(rcx=versionInt) -> 1 on success
    ;      Executes: PRAGMA user_version = <ver>;
    ; ========================================================================
    mov rcx, RT_DB_SET_VER
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; ver
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, [off_s_db_set_ver] ; "PRAGMA user_version = "
    call emit_lea_rdata
    mov cl, REG_R8
    mov rdx, STR_BUF_SIZE
    call emit_mov_reg_imm64
    mov rcx, IMP_lstrcpynA
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_ITOA
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 16
    mov edx, 24
    call emit_db_strcat_rbp_rbp
    mov ecx, 16
    mov rdx, [off_s_db_semi]
    call emit_db_strcat_rbp_rdata
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_DB_EXEC
    call emit_call_rt
    call emit_epilogue

    ; ========================================================================
    ; 112. RT_DB_GET_TEXT(rcx=rowMap, rdx=colName) -> string (or "")
    ; ========================================================================
    mov rcx, RT_DB_GET_TEXT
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

    ; ========================================================================
    ; 113. RT_DB_GET_INT(rcx=rowMap, rdx=colName) -> int64 (0 if missing)
    ; ========================================================================
    mov rcx, RT_DB_GET_INT
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov rcx, RT_MAP_GET
    call emit_call_rt
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_ATOI
    call emit_call_rt
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ret

; Constant strings for winsqlite3.dll Room runtime
rt_s_db_dll       db 'winsqlite3.dll', 0
rt_s_db_open      db 'sqlite3_open_v2', 0
rt_s_db_close     db 'sqlite3_close', 0
rt_s_db_exec      db 'sqlite3_exec', 0
rt_s_db_prepare   db 'sqlite3_prepare_v2', 0
rt_s_db_bind_int  db 'sqlite3_bind_int64', 0
rt_s_db_bind_text db 'sqlite3_bind_text', 0
rt_s_db_bind_null db 'sqlite3_bind_null', 0
rt_s_db_step      db 'sqlite3_step', 0
rt_s_db_col_count db 'sqlite3_column_count', 0
rt_s_db_col_name  db 'sqlite3_column_name', 0
rt_s_db_col_int   db 'sqlite3_column_int64', 0
rt_s_db_col_text  db 'sqlite3_column_text', 0
rt_s_db_finalize  db 'sqlite3_finalize', 0
rt_s_db_last_id   db 'sqlite3_last_insert_rowid', 0
rt_s_db_changes   db 'sqlite3_changes', 0
rt_s_db_errmsg    db 'sqlite3_errmsg', 0
rt_s_db_pragmas   db 'PRAGMA journal_mode=WAL; PRAGMA foreign_keys=ON;', 0
rt_s_db_begin     db 'BEGIN IMMEDIATE TRANSACTION;', 0
rt_s_db_commit    db 'COMMIT;', 0
rt_s_db_rollback  db 'ROLLBACK;', 0
rt_s_db_get_ver   db 'PRAGMA user_version;', 0
rt_s_db_set_ver   db 'PRAGMA user_version = ', 0
rt_s_db_ct_pre    db 'CREATE TABLE IF NOT EXISTS ', 0
rt_s_db_ct_mid    db ' (', 0
rt_s_db_ct_end    db ');', 0
rt_s_db_sel_pre   db 'SELECT * FROM ', 0
rt_s_db_where_id  db ' WHERE id = ? LIMIT 1;', 0
rt_s_db_del_pre   db 'DELETE FROM ', 0
rt_s_db_del_end   db ' WHERE id = ?;', 0
rt_s_db_cnt_pre   db 'SELECT COUNT(*) FROM ', 0
rt_s_db_ins_pre   db 'INSERT INTO ', 0
rt_s_db_ins_mid   db ') VALUES (', 0
rt_s_db_ins_end   db ');', 0
rt_s_db_comma     db ', ', 0
rt_s_db_qmark     db '?', 0
rt_s_db_cqmark    db ',?', 0
rt_s_db_semi      db ';', 0
