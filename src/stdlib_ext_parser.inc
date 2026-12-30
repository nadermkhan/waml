; ============================================================================
; Waml Compiler - Layer 1 Builtin Standard Library Parser Bindings
; (`crypto.*`, `reg.*`, `sys.*`, `time.*`, `path.*`)
; Included right after os_gfx_parser.inc inside parse_primary in src/parser.inc
; ============================================================================

; --- crypto.sha256(s), crypto.hmacSha256(k, s), crypto.randomHex(n), crypto.protect(s), crypto.unprotect(hex) ---
.chk_crypto_mod:
    ident_is r12, r13, js_crypto
    jz .chk_reg_mod
    call advance_tok            ; consume '.'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, js_sha256
    jnz .cr_sha256
    ident_is r12, r13, js_hmacSha256
    jnz .cr_hmac
    ident_is r12, r13, js_randomHex
    jnz .cr_randhex
    ident_is r12, r13, js_protect
    jnz .cr_protect
    ident_is r12, r13, js_unprotect
    jnz .cr_unprotect
    call emit_err_bad_member
    jmp .done

.cr_sha256:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, RT_CRYPTO_HASH
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.cr_hmac:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    push rax                    ; t_key
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg       ; data
    pop rdx
    mov cl, REG_RDX
    call emit_mov_reg_rbp       ; key
    call pop_temp
    mov rcx, RT_CRYPTO_HASH
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.cr_randhex:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_int
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_CRYPTO_RANDHEX
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.cr_protect:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_CRYPTO_PROTECT
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.cr_unprotect:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_CRYPTO_UNPROTECT
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

; --- reg.getStr(k, v), reg.setStr(k, v, s), reg.getInt(k, v), reg.setInt(k, v, n), reg.del(k, v) ---
.chk_reg_mod:
    ident_is r12, r13, js_reg
    jz .chk_sys_mod
    call advance_tok
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, js_getStr
    jnz .rg_getstr
    ident_is r12, r13, js_setStr
    jnz .rg_setstr
    ident_is r12, r13, js_getInt
    jnz .rg_getint
    ident_is r12, r13, js_setInt
    jnz .rg_setint
    ident_is r12, r13, js_del
    jnz .rg_del
    ident_is r12, r13, js_delete
    jnz .rg_del
    call emit_err_bad_member
    jmp .done

.rg_getstr:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    push rax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    pop rdx
    mov cl, REG_RCX
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_REG_GET_STR
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.rg_setstr:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    push rax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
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
    pop rdx
    mov cl, REG_RCX
    call emit_mov_reg_rbp
    call pop_temp
    call pop_temp
    mov rcx, RT_REG_SET_STR
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.rg_getint:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    push rax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    pop rdx
    mov cl, REG_RCX
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_REG_GET_INT
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.rg_setint:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    push rax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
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
    pop rdx
    mov cl, REG_RCX
    call emit_mov_reg_rbp
    call pop_temp
    call pop_temp
    mov rcx, RT_REG_SET_INT
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

.rg_del:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    push rax
    call peek_type
    cmp eax, TOK_COMMA
    jne .rg_del_key
    call advance_tok
    call parse_expr
    call ensure_str
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    jmp .rg_del_go
.rg_del_key:
    mov cl, REG_RDX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
.rg_del_go:
    mov ecx, TOK_RPAREN
    call expect_tok
    pop rdx
    mov cl, REG_RCX
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_REG_DEL
    call emit_call_rt
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

; --- sys.cpuCount(), ramTotalMB(), ramFreeMB(), screenWidth(), screenHeight(), uptimeMs(), userName(), computerName(), knownFolder(name) ---
.chk_sys_mod:
    ident_is r12, r13, js_sys
    jz .chk_time_mod
    call advance_tok
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, js_cpuCount
    jnz .sy_cpu
    ident_is r12, r13, js_ramTotalMB
    jnz .sy_ramt
    ident_is r12, r13, js_ramFreeMB
    jnz .sy_ramf
    ident_is r12, r13, js_screenWidth
    jnz .sy_scrw
    ident_is r12, r13, js_screenHeight
    jnz .sy_scrh
    ident_is r12, r13, js_uptimeMs
    jnz .sy_uptime
    ident_is r12, r13, js_userName
    jnz .sy_user
    ident_is r12, r13, js_computerName
    jnz .sy_comp
    ident_is r12, r13, js_knownFolder
    jnz .sy_kf
    call emit_err_bad_member
    jmp .done

.sy_cpu:
    xor r15d, r15d
    jmp .sy_info_go
.sy_ramt:
    mov r15d, 1
    jmp .sy_info_go
.sy_ramf:
    mov r15d, 2
.sy_info_go:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r15d
    call emit_mov_reg_imm32
    mov rcx, RT_SYS_INFO
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.sy_scrw:
    xor r15d, r15d
    jmp .sy_sm_go
.sy_scrh:
    mov r15d, 1
.sy_sm_go:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r15d
    call emit_mov_reg_imm32
    mov rcx, IMP_GetSystemMetrics
    call emit_call_iat
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.sy_uptime:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, IMP_GetTickCount64
    call emit_call_iat
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.sy_user:
    xor r15d, r15d
    jmp .sy_name_go
.sy_comp:
    mov r15d, 1
.sy_name_go:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r15d
    call emit_mov_reg_imm32
    mov rcx, RT_SYS_NAME
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.sy_kf:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_SYS_KNOWN_FOLDER
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

; --- time.unix(), time.nowMs(), time.iso(), time.year/month/day/hour/minute/second(), time.sleep(ms) ---
.chk_time_mod:
    ident_is r12, r13, js_time
    jz .chk_path_mod
    call advance_tok
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, js_unix
    jnz .tm_unix
    ident_is r12, r13, js_nowMs
    jnz .tm_nowms
    ident_is r12, r13, js_iso
    jnz .tm_iso
    ident_is r12, r13, js_year
    jnz .tm_yr
    ident_is r12, r13, js_month
    jnz .tm_mo
    ident_is r12, r13, js_day
    jnz .tm_dy
    ident_is r12, r13, js_hour
    jnz .tm_hr
    ident_is r12, r13, js_minute
    jnz .tm_mn
    ident_is r12, r13, js_second
    jnz .tm_sc
    ident_is r12, r13, js_sleep
    jnz .tm_sleep
    call emit_err_bad_member
    jmp .done

.tm_unix:
    xor r15d, r15d
    jmp .tm_u_go
.tm_nowms:
    mov r15d, 1
.tm_u_go:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r15d
    call emit_mov_reg_imm32
    mov rcx, RT_TIME_UNIX
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.tm_iso:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_TIME_ISO
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.tm_yr: xor r15d, r15d
        jmp .tm_part_go
.tm_mo: mov r15d, 1
        jmp .tm_part_go
.tm_dy: mov r15d, 2
        jmp .tm_part_go
.tm_hr: mov r15d, 3
        jmp .tm_part_go
.tm_mn: mov r15d, 4
        jmp .tm_part_go
.tm_sc: mov r15d, 5
.tm_part_go:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov edx, r15d
    call emit_mov_reg_imm32
    mov rcx, RT_TIME_PART
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.tm_sleep:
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
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

; --- path.join(a, b), path.dir(p), path.base(p), path.ext(p) ---
.chk_path_mod:
    ident_is r12, r13, js_path
    jz .chk_ns_call
    call advance_tok
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, js_join
    jnz .pt_join
    ident_is r12, r13, js_dir
    jnz .pt_dir
    ident_is r12, r13, js_base
    jnz .pt_base
    ident_is r12, r13, js_ext
    jnz .pt_ext
    call emit_err_bad_member
    jmp .done

.pt_join:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    push rax
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    pop rdx
    mov cl, REG_RCX
    call emit_mov_reg_rbp
    call pop_temp
    mov rcx, RT_PATH_JOIN
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.pt_dir:  xor r15d, r15d
          jmp .pt_part_go
.pt_base: mov r15d, 1
          jmp .pt_part_go
.pt_ext:  mov r15d, 2
.pt_part_go:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, r15d
    call emit_mov_reg_imm32
    mov rcx, RT_PATH_PART
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done
