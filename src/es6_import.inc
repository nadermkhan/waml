; ============================================================================
; Waml Compiler - Embedded std/* Modules & ES6+ Named/Namespace Imports
; Grounded in:
;   - Parnas (CACM 1972): Modular std/*.waml sources bundled into single waml.exe
;   - Cardelli (POPL 1997): Explicit named imports with compile-time collision checks
;   - Green & Petre (1996): Closeness of Mapping to standard ES6 import syntax
;   - Debray et al. (TOPLAS 2000): Zero-overhead compile-time alias expansion
; ============================================================================

; Helper: strip "std/" or "std." prefix and optional ".waml" suffix from (rsi, rcx).
; Returns eax=1 if it had a "std/" or "std." prefix (with updated rsi, rcx = bare module name), else eax=0.
es6_strip_std_prefix:
    cmp rcx, 5
    jb .no
    mov al, [rsi]
    or al, 32
    cmp al, 's'
    jne .no
    mov al, [rsi + 1]
    or al, 32
    cmp al, 't'
    jne .no
    mov al, [rsi + 2]
    or al, 32
    cmp al, 'd'
    jne .no
    mov al, [rsi + 3]
    cmp al, '.'
    je .has_pfx
    cmp al, '/'
    je .has_pfx
    cmp al, '\'
    jne .no
.has_pfx:
    add rsi, 4
    sub rcx, 4
    ; Strip optional trailing ".waml" (5 bytes)
    cmp rcx, 6
    jb .yes
    push rsi
    push rcx
    lea rsi, [rsi + rcx - 5]
    mov rcx, 5
    lea rdi, [es6_s_dot_waml]
    call html_ieq
    pop rcx
    pop rsi
    test eax, eax
    jz .yes
    sub rcx, 5
.yes:
    mov eax, 1
    ret
.no:
    xor eax, eax
    ret

; lookup_embedded_std(rsi=spec_ptr, rcx=spec_len) -> eax = index 0..3 or -1
lookup_embedded_std:
    push rsi
    push rcx
    push rdi
    call es6_strip_std_prefix
    test eax, eax
    jz .not_found
    lea rdi, [es6_std_win32]
    call html_ieq
    test eax, eax
    jnz .m0
    lea rdi, [es6_std_audio]
    call html_ieq
    test eax, eax
    jnz .m1
    lea rdi, [es6_std_power]
    call html_ieq
    test eax, eax
    jnz .m2
    lea rdi, [es6_std_net]
    call html_ieq
    test eax, eax
    jnz .m3
.not_found:
    mov eax, -1
    jmp .ret
.m0: xor eax, eax
     jmp .ret
.m1: mov eax, 1
     jmp .ret
.m2: mov eax, 2
     jmp .ret
.m3: mov eax, 3
.ret:
    pop rdi
    pop rcx
    pop rsi
    ret

; lookup_builtin_std_ns(rsi=spec_ptr, rcx=spec_len) -> rax = canonical zstr ptr (rdx = len), or 0
lookup_builtin_std_ns:
    push rsi
    push rcx
    push rdi
    push rbx
    call es6_strip_std_prefix
    test eax, eax
    jz .not_found
    lea rbx, [es6_builtin_table]
.lp:
    mov rdi, [rbx]
    test rdi, rdi
    jz .not_found
    call html_ieq
    test eax, eax
    jnz .hit
    add rbx, 24
    jmp .lp
.hit:
    mov rax, [rbx + 8]          ; canonical ptr
    mov rdx, [rbx + 16]         ; canonical len
    jmp .ret
.not_found:
    xor eax, eax
    xor edx, edx
.ret:
    pop rbx
    pop rdi
    pop rcx
    pop rsi
    ret

; load_embedded_std_idx(eax = idx 0..3) — uses [imp_ns_ptr]/[imp_ns_len]
; Copies embedded std/*.waml bytes into mod_buf and pushes SLICE into script_table.
load_embedded_std_idx:
    push rbx
    push rsi
    push rdi
    push r12
    push r13
    push r14
    push r15

    movsxd rbx, eax
    imul rbx, rbx, 32
    lea r12, [emb_std_meta]
    add r12, rbx                ; [0]=src_ptr, [8]=src_len, [16]=disp_zstr, [24]=hidden_ns_zstr

    ; Build dedup key "<disp>:<ns>" in mod_path_tmp
    lea rdi, [mod_path_tmp]
    mov rsi, [r12 + 16]
.cp_k1:
    mov al, [rsi]
    test al, al
    jz .k1_end
    mov [rdi], al
    inc rsi
    inc rdi
    jmp .cp_k1
.k1_end:
    mov byte [rdi], ':'
    inc rdi
    mov rsi, [imp_ns_ptr]
    mov rcx, [imp_ns_len]
    test rsi, rsi
    jz .k2_end
    rep movsb
.k2_end:
    mov byte [rdi], 0

    ; Check if already loaded in mod_paths
    xor r15, r15
.dup_lp:
    cmp r15, [mod_count]
    jae .not_dup
    imul rax, r15, 256
    add rax, [mod_paths]
    lea rsi, [mod_path_tmp]
    mov rdi, rax
    call cstr_eq
    test eax, eax
    jnz .done
    inc r15
    jmp .dup_lp
.not_dup:
    mov rbx, [mod_count]
    cmp rbx, 128
    jae .done
    imul rbx, rbx, 256
    add rbx, [mod_paths]
    mov r14, rbx                ; saved path ptr
    lea rsi, [mod_path_tmp]
    mov rdi, rbx
.sp_lp:
    mov al, [rsi]
    mov [rdi], al
    inc rsi
    inc rdi
    test al, al
    jnz .sp_lp
    inc qword [mod_count]

    ; Copy embedded bytes into mod_buf
    mov rbx, [mod_buf]
    add rbx, [mod_buf_len]
    mov r13, [r12 + 8]          ; src_len
    mov rax, [mod_buf_len]
    add rax, r13
    add rax, 16
    cmp rax, 2097140
    jae .done
    mov rsi, [r12 + 0]
    mov rdi, rbx
    mov rcx, r13
    rep movsb
    mov byte [rdi], 0
    lea rax, [r13 + 1]
    add [mod_buf_len], rax

    ; Register SLICE in script_table
    mov rax, [script_count]
    cmp rax, SCRIPT_CAP - 1
    jae .done
    imul rax, rax, SLICE_SIZE
    add rax, [script_table]
    mov [rax + SLICE.ptr], rbx
    mov [rax + SLICE.len], r13
    mov dword [rax + SLICE.src_off], 0
    mov rdx, [imp_ns_ptr]
    mov [rax + SLICE.ns_ptr], rdx
    mov rdx, [imp_ns_len]
    mov [rax + SLICE.ns_len], rdx
    mov [rax + SLICE.file_buf], rbx
    mov [rax + SLICE.file_len], r13
    mov rdx, [r12 + 16]         ; display name e.g. "std/win32"
    mov [rax + SLICE.file_path], rdx
    inc qword [script_count]
.done:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbx
    ret

; add_imp_alias(r8=local_ptr, r9=local_len, r10=orig_ptr, r11=orig_len, rdi=ns_ptr, rdx=ns_len, ecx=src_off)
add_imp_alias:
    push rbx
    push rsi
    push r12
    push r13
    push r14
    push r15
    mov r12, r8
    mov r13, r9
    mov r14d, ecx

    ; Check duplicate local name (Cardelli 1997 collision safety -> E0311!)
    xor rbx, rbx
.dup_lp:
    cmp rbx, [imp_alias_count]
    jae .no_dup
    imul rax, rbx, IALIAS_SIZE
    lea rsi, [imp_alias_table + rax]
    mov rax, [rsi + IALIAS.local_len]
    cmp rax, r13
    jne .dup_nx
    push rdi
    push rdx
    push rcx
    mov rdi, [rsi + IALIAS.local_ptr]
    mov rsi, r12
    mov rcx, r13
    call mem_eq_len
    pop rcx
    pop rdx
    pop rdi
    test eax, eax
    jnz .collision
.dup_nx:
    inc rbx
    jmp .dup_lp
.collision:
    push rdx
    push rdi
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0311]
    mov [diag_req_code], rax
    lea rax, [em_dup_import]
    mov [diag_req_msg], rax
    mov [diag_req_subj_ptr], r12
    mov [diag_req_subj_len], r13
    mov [diag_req_off], r14d
    mov [diag_req_span], r13d
    lea rax, [el_dup_import]
    mov [diag_req_label], rax
    lea rax, [eh_dup_import]
    mov [diag_req_help], rax
    call diag_emit
    pop rdi
    pop rdx
    jmp .done

.no_dup:
    mov rbx, [imp_alias_count]
    cmp rbx, IALIAS_CAP
    jae .done
    imul rbx, rbx, IALIAS_SIZE
    lea rax, [imp_alias_table + rbx]
    mov [rax + IALIAS.local_ptr], r12
    mov [rax + IALIAS.local_len], r13
    mov [rax + IALIAS.orig_ptr], r10
    mov [rax + IALIAS.orig_len], r11
    mov [rax + IALIAS.ns_ptr], rdi
    mov [rax + IALIAS.ns_len], rdx
    inc qword [imp_alias_count]
.done:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rsi
    pop rbx
    ret

; add_ns_alias(r8=alias_ptr, r9=alias_len, r10=target_ptr, r11=target_len)
add_ns_alias:
    push rbx
    mov rbx, [ns_alias_count]
    cmp rbx, NSALIAS_CAP
    jae .done
    imul rbx, rbx, NSALIAS_SIZE
    lea rax, [ns_alias_table + rbx]
    mov [rax + NSALIAS.alias_ptr], r8
    mov [rax + NSALIAS.alias_len], r9
    mov [rax + NSALIAS.target_ptr], r10
    mov [rax + NSALIAS.target_len], r11
    inc qword [ns_alias_count]
.done:
    pop rbx
    ret

; Helper: exact byte compare mem_eq_len(rsi, rdi, rcx) -> eax=1 if equal
mem_eq_len:
    push rsi
    push rdi
    push rcx
    repe cmpsb
    sete al
    movzx eax, al
    pop rcx
    pop rdi
    pop rsi
    ret

; Helper: read JS identifier from rsi..r15 -> r8=ptr, r9=len
es6_read_ident:
    mov r8, rsi
.lp:
    cmp rsi, r15
    jae .done
    mov al, [rsi]
    cmp al, '_'
    je .ok
    cmp al, 'a'
    jb .u
    cmp al, 'z'
    jbe .ok
.u:
    cmp al, 'A'
    jb .d
    cmp al, 'Z'
    jbe .ok
.d:
    cmp al, '0'
    jb .done
    cmp al, '9'
    ja .done
.ok:
    inc rsi
    jmp .lp
.done:
    mov r9, rsi
    sub r9, r8
    ret

; Helper: skip spaces/tabs/CR/LF between rsi..r15
es6_skip_ws:
.lp:
    cmp rsi, r15
    jae .done
    mov al, [rsi]
    cmp al, ' '
    je .a
    cmp al, 9
    je .a
    cmp al, 10
    je .a
    cmp al, 13
    je .a
    jmp .done
.a:
    inc rsi
    jmp .lp
.done:
    ret

; Helper: read module specifier after `from` (either "..."/'...' or bare std.crypto / std.win32)
; Returns r8=spec_ptr, r9=spec_len, r10d=spec_src_off (relative to slice base r14 + r12d)
es6_read_from_spec:
    call es6_skip_ws
    cmp rsi, r15
    jae .empty
    ; Consume 'from'
    lea rdx, [rsi + 4]
    cmp rdx, r15
    jae .empty
    push rsi
    mov rcx, 4
    lea rdi, [es6_s_from]
    call html_ieq
    pop rsi
    test eax, eax
    jz .empty
    add rsi, 4
    call es6_skip_ws
    cmp rsi, r15
    jae .empty
    mov al, [rsi]
    cmp al, '"'
    je .quoted
    cmp al, "'"
    je .quoted
    ; Bare dotted spec (e.g. std.crypto, std.win32)
    mov r8, rsi
    mov r10, rsi
    sub r10, r14
    add r10d, r12d
.bare_lp:
    cmp rsi, r15
    jae .bare_end
    mov al, [rsi]
    cmp al, ' '
    je .bare_end
    cmp al, 9
    je .bare_end
    cmp al, 10
    je .bare_end
    cmp al, 13
    je .bare_end
    cmp al, ';'
    je .bare_end
    inc rsi
    jmp .bare_lp
.bare_end:
    mov r9, rsi
    sub r9, r8
    ret
.quoted:
    mov bl, al
    inc rsi
    mov r8, rsi
    mov r10, rsi
    sub r10, r14
    add r10d, r12d
.q_lp:
    cmp rsi, r15
    jae .q_end
    cmp byte [rsi], bl
    je .q_hit
    cmp byte [rsi], 10
    je .q_end
    inc rsi
    jmp .q_lp
.q_hit:
    mov r9, rsi
    sub r9, r8
    inc rsi
    ret
.q_end:
    mov r9, rsi
    sub r9, r8
    ret
.empty:
    xor r8, r8
    xor r9, r9
    xor r10d, r10d
    ret

; scan_es6_named_import: called from scan_script_imports when byte [rsi] == '{'
; Registers all `{ orig [as local], ... } from <spec>;` entries!
scan_es6_named_import:
    inc rsi                     ; consume '{'
    mov dword [es6_tmp_cnt], 0
.item_lp:
    call es6_skip_ws
    cmp rsi, r15
    jae .done
    cmp byte [rsi], '}'
    je .got_rbrace
    mov rdx, rsi
    sub rdx, r14
    add edx, r12d               ; src_off of item
    push rdx
    call es6_read_ident         ; r8=orig_ptr, r9=orig_len
    pop rdx
    test r9, r9
    jz .done
    mov r10, r8                 ; local_ptr = orig_ptr
    mov r11, r9                 ; local_len = orig_len
    push r8
    push r9
    push rdx
    call es6_skip_ws
    ; Optional `as <local>`
    lea rax, [rsi + 3]
    cmp rax, r15
    jae .no_as
    cmp byte [rsi], 'a'
    jne .no_as
    cmp byte [rsi + 1], 's'
    jne .no_as
    mov al, [rsi + 2]
    cmp al, ' '
    je .do_as
    cmp al, 9
    jne .no_as
.do_as:
    add rsi, 2
    call es6_skip_ws
    call es6_read_ident         ; r8=local_ptr, r9=local_len
    test r9, r9
    jz .no_as
    mov r10, r8
    mov r11, r9
.no_as:
    pop rdx
    pop r9
    pop r8
    mov eax, [es6_tmp_cnt]
    cmp eax, 32
    jae .next_sep
    mov [es6_tmp_orig_ptr + rax*8], r8
    mov [es6_tmp_orig_len + rax*8], r9
    mov [es6_tmp_names_ptr + rax*8], r10
    mov [es6_tmp_names_len + rax*8], r11
    mov [es6_tmp_offs + rax*4], edx
    inc dword [es6_tmp_cnt]
.next_sep:
    call es6_skip_ws
    cmp rsi, r15
    jae .done
    cmp byte [rsi], ','
    jne .item_lp
    inc rsi
    jmp .item_lp

.got_rbrace:
    inc rsi                     ; consume '}'
    call es6_read_from_spec     ; r8=spec_ptr, r9=spec_len, r10d=spec_off
    test r9, r9
    jz .done

    ; 1. Builtin std.* namespace? (std.crypto, std.reg, std.sys, std.time, std.path, std.fs, etc.)
    push rsi
    mov rsi, r8
    mov rcx, r9
    call lookup_builtin_std_ns  ; rax=ns_ptr, rdx=ns_len
    pop rsi
    test rax, rax
    jnz .bind_all_to_ns

    ; 2. Embedded pure-Waml std.* module? (std.win32, std.audio, std.power, std.net)
    push rsi
    mov rsi, r8
    mov rcx, r9
    call lookup_embedded_std    ; eax = 0..3 or -1
    pop rsi
    cmp eax, -1
    je .try_user_file
    movsxd rbx, eax
    imul rbx, rbx, 32
    lea rcx, [emb_std_meta + rbx]
    mov rdi, [rcx + 24]         ; hidden ns zstr e.g. "__std_win32"
    ; compute zstr len
    xor rdx, rdx
.hnl:
    cmp byte [rdi + rdx], 0
    je .hnl_ok
    inc rdx
    jmp .hnl
.hnl_ok:
    mov [imp_ns_ptr], rdi
    mov [imp_ns_len], rdx
    push rdi
    push rdx
    call load_embedded_std_idx
    pop rdx
    pop rdi
    mov qword [imp_ns_ptr], 0
    mov qword [imp_ns_len], 0
    mov rax, rdi
    jmp .bind_all_to_ns

.try_user_file:
    ; User .waml file with hidden namespace "__m0", "__m1", ...
    mov eax, [es6_mod_seq]
    inc dword [es6_mod_seq]
    imul rcx, rax, 8
    lea rdi, [es6_mod_ns_pool + rcx]
    mov byte [rdi + 0], '_'
    mov byte [rdi + 1], '_'
    mov byte [rdi + 2], 'm'
    add al, '0'
    mov [rdi + 3], al
    mov byte [rdi + 4], 0
    mov [imp_ns_ptr], rdi
    mov qword [imp_ns_len], 4
    push rdi
    push rsi
    mov rsi, r8
    mov rcx, r9
    mov edx, r10d
    call load_module_file
    pop rsi
    pop rax                     ; hidden ns ptr
    mov qword [imp_ns_ptr], 0
    mov qword [imp_ns_len], 0
    mov rdx, 4

.bind_all_to_ns:
    ; rax = ns_ptr, rdx = ns_len -> bind all es6_tmp_cnt entries into imp_alias_table!
    push rbx
    push r13
    mov rdi, rax
    mov r13, rdx
    xor ebx, ebx
.ba_lp:
    cmp ebx, [es6_tmp_cnt]
    jae .ba_done
    mov r8, [es6_tmp_names_ptr + rbx*8]
    mov r9, [es6_tmp_names_len + rbx*8]
    mov r10, [es6_tmp_orig_ptr + rbx*8]
    mov r11, [es6_tmp_orig_len + rbx*8]
    mov ecx, [es6_tmp_offs + rbx*4]
    mov rdx, r13
    call add_imp_alias
    inc ebx
    jmp .ba_lp
.ba_done:
    pop r13
    pop rbx
.done:
    ret

; scan_es6_star_import: called from scan_script_imports when byte [rsi] == '*'
; Handles `import * as alias from <spec>;`
scan_es6_star_import:
    inc rsi                     ; consume '*'
    call es6_skip_ws
    ; Expect `as`
    lea rax, [rsi + 3]
    cmp rax, r15
    jae .done
    cmp byte [rsi], 'a'
    jne .done
    cmp byte [rsi + 1], 's'
    jne .done
    add rsi, 2
    call es6_skip_ws
    call es6_read_ident         ; r8=alias_ptr, r9=alias_len
    test r9, r9
    jz .done
    push r8
    push r9
    call es6_read_from_spec     ; r8=spec_ptr, r9=spec_len, r10d=spec_off
    pop r11                     ; alias_len
    pop r10                     ; alias_ptr -> wait: save spec_off cleanly!
    test r9, r9
    jz .done
    ; Check builtin std.*
    push rsi
    mov rsi, r8
    mov rcx, r9
    call lookup_builtin_std_ns  ; rax=target_ptr, rdx=target_len
    pop rsi
    test rax, rax
    jz .chk_emb
    ; Register ns_alias (alias -> target)
    mov r8, r10
    mov r9, r11
    mov r10, rax
    mov r11, rdx
    call add_ns_alias
    ret
.chk_emb:
    push rsi
    mov rsi, r8
    mov rcx, r9
    call lookup_embedded_std
    pop rsi
    cmp eax, -1
    je .star_file
    mov [imp_ns_ptr], r10
    mov [imp_ns_len], r11
    call load_embedded_std_idx
    mov qword [imp_ns_ptr], 0
    mov qword [imp_ns_len], 0
    ret
.star_file:
    mov [imp_ns_ptr], r10
    mov [imp_ns_len], r11
    push rsi
    mov rsi, r8
    mov rcx, r9
    xor edx, edx
    call load_module_file
    pop rsi
    mov qword [imp_ns_ptr], 0
    mov qword [imp_ns_len], 0
.done:
    ret

; ----------------------------------------------------------------------------
; expand_import_aliases() — O(N) 2-pass in-place token expander
; Called at end of lex_js_range when cur_ns_ptr == 0 and aliases exist.
; Expands:
;   - `alias.foo(...)` (NSALIAS) -> `target.foo(...)`
;   - `localFn(...)`  (IALIAS)  -> `ns.origFn(...)`
; Preserving exact original TOK.src_off / TOK.span / TOK.line!
; ----------------------------------------------------------------------------
expand_import_aliases:
    cmp qword [cur_ns_ptr], 0
    jne .ret_fast
    mov rax, [imp_alias_count]
    or rax, [ns_alias_count]
    test rax, rax
    jz .ret_fast

    push rbx
    push rsi
    push rdi
    push r12
    push r13
    push r14
    push r15

    mov r12, [tok_buf]
    mov r13, [tok_count]
    xor r14, r14                ; extra token count = 0
    xor rbx, rbx                ; i = 0
    xor r15d, r15d              ; in_import_stmt flag = 0

.p1_lp:
    cmp rbx, r13
    jae .p1_done
    imul rax, rbx, TOK_SIZE
    lea rsi, [r12 + rax]
    mov eax, [rsi + TOK.type]

    ; Track import ... ; statements so we never rewrite inside import declarations!
    cmp eax, KW_IMPORT
    jne .p1_chk_imp_end
    mov r15d, 1
    jmp .p1_nx
.p1_chk_imp_end:
    test r15d, r15d
    jz .p1_active
    cmp eax, TOK_SEMI
    jne .p1_nx
    xor r15d, r15d
    jmp .p1_nx

.p1_active:
    cmp eax, TOK_IDENT
    jne .p1_nx
    ; Skip if preceded by '.', 'function', 'let', 'var', 'const', 'state', 'struct', 'extern'
    test rbx, rbx
    jz .p1_chk_next
    mov ecx, [rsi - TOK_SIZE + TOK.type]
    cmp ecx, TOK_DOT
    je .p1_nx
    cmp ecx, KW_FUNCTION
    je .p1_nx
    cmp ecx, KW_LET
    je .p1_nx
    cmp ecx, KW_VAR
    je .p1_nx
    cmp ecx, KW_CONST
    je .p1_nx
    cmp ecx, KW_STATE
    je .p1_nx
    cmp ecx, KW_STRUCT
    je .p1_nx
    cmp ecx, KW_EXTERN
    je .p1_nx

.p1_chk_next:
    lea rax, [rbx + 1]
    cmp rax, r13
    jae .p1_nx
    mov edx, [rsi + TOK_SIZE + TOK.type]

    ; Case 1: IDENT followed by '.' -> check ns_alias_table
    cmp edx, TOK_DOT
    jne .p1_chk_call
    xor ecx, ecx
.ns_lp:
    cmp rcx, [ns_alias_count]
    jae .p1_nx
    imul rax, rcx, NSALIAS_SIZE
    lea rdi, [ns_alias_table + rax]
    mov rax, [rdi + NSALIAS.alias_len]
    cmp rax, [rsi + TOK.len]
    jne .ns_nx
    push rsi
    push rdi
    push rcx
    mov rcx, rax
    mov rsi, [rsi + TOK.ptr]
    mov rdi, [rdi + NSALIAS.alias_ptr]
    call mem_eq_len
    pop rcx
    pop rdi
    pop rsi
    test eax, eax
    jnz .ns_hit
.ns_nx:
    inc rcx
    jmp .ns_lp
.ns_hit:
    mov rax, [rdi + NSALIAS.target_ptr]
    mov [rsi + TOK.ptr], rax
    mov rax, [rdi + NSALIAS.target_len]
    mov [rsi + TOK.len], rax
    jmp .p1_nx

    ; Case 2: IDENT followed by '(' -> check imp_alias_table
.p1_chk_call:
    cmp edx, TOK_LPAREN
    jne .p1_nx
    xor ecx, ecx
.ia_lp:
    cmp rcx, [imp_alias_count]
    jae .p1_nx
    imul rax, rcx, IALIAS_SIZE
    lea rdi, [imp_alias_table + rax]
    mov rax, [rdi + IALIAS.local_len]
    cmp rax, [rsi + TOK.len]
    jne .ia_nx
    push rsi
    push rdi
    push rcx
    mov rcx, rax
    mov rsi, [rsi + TOK.ptr]
    mov rdi, [rdi + IALIAS.local_ptr]
    call mem_eq_len
    pop rcx
    pop rdi
    pop rsi
    test eax, eax
    jnz .ia_hit
.ia_nx:
    inc rcx
    jmp .ia_lp
.ia_hit:
    mov eax, ecx
    or eax, 0x10000             ; mark token for backward 1->3 expansion!
    mov [rsi + TOK.type], eax
    add r14, 2
.p1_nx:
    inc rbx
    jmp .p1_lp

.p1_done:
    test r14, r14
    jz .done
    lea rax, [r13 + r14]
    cmp rax, TOK_CAP - 4
    jae .done

    ; Pass 2: backward in-place expansion (src = r13-1 down to 0, dst = r13+r14-1 down to 0)
    lea rbx, [r13 - 1]          ; src idx
    lea r15, [r13 + r14 - 1]    ; dst idx
.p2_lp:
    cmp rbx, 0
    jl .p2_fin
    imul rax, rbx, TOK_SIZE
    lea rsi, [r12 + rax]        ; src tok*
    mov eax, [rsi + TOK.type]
    test eax, 0x10000
    jnz .p2_expand

    ; Copy 40-byte token src -> dst
    imul rax, r15, TOK_SIZE
    lea rdi, [r12 + rax]
    mov rcx, TOK_SIZE
    rep movsb
    dec r15
    dec rbx
    jmp .p2_lp

.p2_expand:
    and eax, 0xFFFF
    imul rax, rax, IALIAS_SIZE
    lea r8, [imp_alias_table + rax] ; IALIAS*
    mov r9d, [rsi + TOK.src_off]
    mov r10d, [rsi + TOK.span]
    mov r11d, [rsi + TOK.line]

    ; [dst] = TOK_IDENT orig_name
    imul rax, r15, TOK_SIZE
    lea rdi, [r12 + rax]
    mov dword [rdi + TOK.type], TOK_IDENT
    mov [rdi + TOK.src_off], r9d
    mov rax, [r8 + IALIAS.orig_ptr]
    mov [rdi + TOK.ptr], rax
    mov rax, [r8 + IALIAS.orig_len]
    mov [rdi + TOK.len], rax
    mov qword [rdi + TOK.ival], 0
    mov [rdi + TOK.span], r10d
    mov [rdi + TOK.line], r11d

    ; [dst - 1] = TOK_DOT
    sub rdi, TOK_SIZE
    mov dword [rdi + TOK.type], TOK_DOT
    mov [rdi + TOK.src_off], r9d
    mov qword [rdi + TOK.ptr], 0
    mov qword [rdi + TOK.len], 1
    mov qword [rdi + TOK.ival], 0
    mov dword [rdi + TOK.span], 1
    mov [rdi + TOK.line], r11d

    ; [dst - 2] = TOK_IDENT ns_name
    sub rdi, TOK_SIZE
    mov dword [rdi + TOK.type], TOK_IDENT
    mov [rdi + TOK.src_off], r9d
    mov rax, [r8 + IALIAS.ns_ptr]
    mov [rdi + TOK.ptr], rax
    mov rax, [r8 + IALIAS.ns_len]
    mov [rdi + TOK.len], rax
    mov qword [rdi + TOK.ival], 0
    mov [rdi + TOK.span], r10d
    mov [rdi + TOK.line], r11d

    sub r15, 3
    dec rbx
    jmp .p2_lp

.p2_fin:
    add [tok_count], r14
.done:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbx
.ret_fast:
    ret

; Embedded std/* metadata table (32 bytes each: ptr, len, display_zstr, hidden_ns_zstr)
emb_std_meta:
    dq emb_std_win32, emb_std_win32_len, es6_disp_win32, es6_hns_win32
    dq emb_std_audio, emb_std_audio_len, es6_disp_audio, es6_hns_audio
    dq emb_std_power, emb_std_power_len, es6_disp_power, es6_hns_power
    dq emb_std_net,   emb_std_net_len,   es6_disp_net,   es6_hns_net

es6_s_from      db 'from', 0
es6_s_dot_waml  db '.waml', 0
es6_std_win32   db 'win32', 0
es6_std_audio   db 'audio', 0
es6_std_power   db 'power', 0
es6_std_net     db 'net', 0
es6_disp_win32  db 'std/win32', 0
es6_disp_audio  db 'std/audio', 0
es6_disp_power  db 'std/power', 0
es6_disp_net    db 'std/net', 0
es6_hns_win32   db '__std_win32', 0
es6_hns_audio   db '__std_audio', 0
es6_hns_power   db '__std_power', 0
es6_hns_net     db '__std_net', 0

em_dup_import   db 'duplicate imported symbol name', 0
el_dup_import   db 'already imported in this file', 0
eh_dup_import   db 'use `as` to alias one of the imports (e.g. `import { stop as stopAudio } from std.audio;`)', 0

; Builtin std.* namespace map (24 bytes each: match_zstr, canonical_ptr, canonical_len)
es6_b_crypto    db 'crypto', 0
es6_b_reg       db 'reg', 0
es6_b_sys       db 'sys', 0
es6_b_time      db 'time', 0
es6_b_path      db 'path', 0
es6_b_fs        db 'fs', 0
es6_b_env       db 'env', 0
es6_b_clip      db 'clipboard', 0
es6_b_proc      db 'process', 0
es6_b_http      db 'http', 0
es6_b_json      db 'json', 0
es6_b_db        db 'db', 0
es6_b_task      db 'task', 0
es6_b_arena     db 'arena', 0
es6_b_uac       db 'uac', 0
es6_b_daemon    db 'daemon', 0
es6_b_math      db 'math', 0
es6_b_Math_can  db 'Math', 0

es6_builtin_table:
    dq es6_b_crypto, es6_b_crypto, 6
    dq es6_b_reg,    es6_b_reg,    3
    dq es6_b_sys,    es6_b_sys,    3
    dq es6_b_time,   es6_b_time,   4
    dq es6_b_path,   es6_b_path,   4
    dq es6_b_fs,     es6_b_fs,     2
    dq es6_b_env,    es6_b_env,    3
    dq es6_b_clip,   es6_b_clip,   9
    dq es6_b_proc,   es6_b_proc,   7
    dq es6_b_http,   es6_b_http,   4
    dq es6_b_json,   es6_b_json,   4
    dq es6_b_db,     es6_b_db,     2
    dq es6_b_task,   es6_b_task,   4
    dq es6_b_arena,  es6_b_arena,  5
    dq es6_b_uac,    es6_b_uac,    3
    dq es6_b_daemon, es6_b_daemon, 6
    dq es6_b_math,   es6_b_Math_can, 4
    dq 0, 0, 0
