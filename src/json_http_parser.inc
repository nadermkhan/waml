; ============================================================================
; Waml Compiler - JSON (`json.*`) & WinHTTP (`http.*`) Parser Bindings
; Included directly inside parse_primary in src/parser.inc
; ============================================================================

; --- json.parse(s), json.parseArray(s), json.stringify(v), json.ok(),
;     json.getStr(m,k), json.getInt(m,k), json.getBool(m,k),
;     json.getObj(m,k), json.getArray(m,k), json.has(m,k) ---
.chk_json_mod:
    ident_is r12, r13, js_json
    jz .chk_http_mod
    call advance_tok            ; consume '.'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, js_parse
    jnz .jsn_parse
    ident_is r12, r13, js_parseArray
    jnz .jsn_parse_arr
    ident_is r12, r13, js_stringify
    jnz .jsn_stringify
    ident_is r12, r13, js_ok
    jnz .jsn_ok
    ident_is r12, r13, js_getStr
    jnz .jsn_get_str
    ident_is r12, r13, js_getText
    jnz .jsn_get_str
    ident_is r12, r13, js_getInt
    jnz .jsn_get_int
    ident_is r12, r13, js_getFloat
    jnz .jsn_get_float
    ident_is r12, r13, js_getBool
    jnz .jsn_get_bool
    ident_is r12, r13, js_getObj
    jnz .jsn_get_obj
    ident_is r12, r13, js_getArray
    jnz .jsn_get_arr
    ident_is r12, r13, js_has
    jnz .jsn_has
    call emit_err_bad_member
    jmp .done

.jsn_parse:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_JSON_PARSE_OBJ
    call emit_call_rt
    mov dword [last_expr_type], VAL_MAP
    mov dword [last_expr_nullable], 0
    jmp .done

.jsn_parse_arr:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_JSON_PARSE_ARR
    call emit_call_rt
    mov dword [last_expr_type], VAL_ARRAY
    mov dword [last_expr_nullable], 0
    jmp .done

.jsn_stringify:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call get_cur_val_tag        ; edx = 1..7
    push rdx
    mov ecx, TOK_RPAREN
    call expect_tok
    pop rdx
    mov cl, REG_RCX
    push rdx
    mov dl, REG_RAX
    call emit_mov_reg_reg
    pop rdx
    mov cl, REG_RDX
    call emit_mov_reg_imm64
    mov rcx, RT_JSON_STRINGIFY
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.jsn_ok:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RAX
    mov rdx, G_JSON_OK
    call emit_mov_reg_data
    mov dword [last_expr_type], VAL_BOOL
    mov dword [last_expr_nullable], 0
    jmp .done

macro emit_json_getter rt_fn, res_vtype {
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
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
    mov rcx, rt_fn
    call emit_call_rt
    mov dword [last_expr_type], res_vtype
    mov dword [last_expr_nullable], 0
    jmp .done
}

.jsn_get_str:   emit_json_getter RT_JSON_GET_STR,   VAL_STR
.jsn_get_int:   emit_json_getter RT_JSON_GET_INT,   VAL_INT
.jsn_get_float: emit_json_getter RT_JSON_GET_FLOAT, VAL_FLOAT
.jsn_get_bool:  emit_json_getter RT_JSON_GET_BOOL,  VAL_BOOL
.jsn_get_obj:  emit_json_getter RT_JSON_GET_OBJ,  VAL_MAP
.jsn_get_arr:  emit_json_getter RT_JSON_GET_ARR,  VAL_ARRAY
.jsn_has:      emit_json_getter RT_MAP_HAS,       VAL_BOOL

; --- http.get(url), http.post(url, body[, ct]), http.request(m, url, body, ct),
;     http.status(), http.error(), http.setHeader(k, v), http.clearHeaders() ---
.chk_http_mod:
    ident_is r12, r13, js_http
    jz .chk_task_mod
    call advance_tok            ; consume '.'
    call peek_tok
    cmp edx, TOK_IDENT
    jne .bad_syntax
    mov r12, [rax + TOK.ptr]
    mov r13, [rax + TOK.len]
    mov r14d, [rax + TOK.src_off]
    call advance_tok

    ident_is r12, r13, js_get
    jnz .ht_get
    ident_is r12, r13, js_post
    jnz .ht_post
    ident_is r12, r13, js_request
    jnz .ht_request
    ident_is r12, r13, js_status
    jnz .ht_status
    ident_is r12, r13, js_error
    jnz .ht_error
    ident_is r12, r13, js_setHeader
    jnz .ht_set_hdr
    ident_is r12, r13, js_clearHeaders
    jnz .ht_clr_hdr
    call emit_err_bad_member
    jmp .done

.ht_get:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg       ; url
    lea rsi, [rt_s_http_get]
    call rdata_add_zstr
    mov rdx, rax
    mov cl, REG_RCX
    call emit_lea_rdata         ; "GET"
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64     ; body = 0
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64     ; ct = 0
    mov rcx, RT_HTTP_REQUEST
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.ht_post:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r12d, eax               ; url
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r13d, eax               ; body
    ; Optional 3rd arg: contentType (default "application/json")
    call peek_type
    cmp eax, TOK_COMMA
    jne .ht_post_def_ct
    call advance_tok
    call parse_expr
    call ensure_str
    mov cl, REG_R9
    mov dl, REG_RAX
    call emit_mov_reg_reg
    jmp .ht_post_go
.ht_post_def_ct:
    lea rsi, [rt_s_http_json_ct]
    call rdata_add_zstr
    mov rdx, rax
    mov cl, REG_R9
    call emit_lea_rdata
.ht_post_go:
    mov ecx, TOK_RPAREN
    call expect_tok
    lea rsi, [rt_s_http_post]
    call rdata_add_zstr
    mov rdx, rax
    mov cl, REG_RCX
    call emit_lea_rdata         ; "POST"
    mov cl, REG_RDX
    mov edx, r12d
    call emit_mov_reg_rbp       ; url
    mov cl, REG_R8
    mov edx, r13d
    call emit_mov_reg_rbp       ; body
    call pop_temp
    call pop_temp
    mov rcx, RT_HTTP_REQUEST
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.ht_request:
    mov ecx, TOK_LPAREN
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r12d, eax               ; method
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r13d, eax               ; url
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    call emit_save_rax_temp
    mov r14d, eax               ; body
    mov ecx, TOK_COMMA
    call expect_tok
    call parse_expr
    call ensure_str
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_R9
    mov dl, REG_RAX
    call emit_mov_reg_reg       ; contentType
    mov cl, REG_R8
    mov edx, r14d
    call emit_mov_reg_rbp       ; body
    mov cl, REG_RDX
    mov edx, r13d
    call emit_mov_reg_rbp       ; url
    mov cl, REG_RCX
    mov edx, r12d
    call emit_mov_reg_rbp       ; method
    call pop_temp
    call pop_temp
    call pop_temp
    mov rcx, RT_HTTP_REQUEST
    call emit_call_rt
    mov dword [last_expr_type], VAL_STR
    mov dword [last_expr_nullable], 0
    jmp .done

.ht_status:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RAX
    mov rdx, G_HTTP_STATUS
    call emit_mov_reg_data
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.ht_error:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov cl, REG_RAX
    mov rdx, G_HTTP_ERR
    call emit_mov_reg_data
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.ht_set_hdr:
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
    mov rcx, RT_HTTP_SET_HDR
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done

.ht_clr_hdr:
    mov ecx, TOK_LPAREN
    call expect_tok
    mov ecx, TOK_RPAREN
    call expect_tok
    mov rcx, RT_HTTP_CLR_HDR
    call emit_call_rt
    mov dword [last_expr_type], VAL_INT
    mov dword [last_expr_nullable], 0
    jmp .done
