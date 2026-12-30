; ============================================================================
; waml Compiler - HTML UI Parser
; Parses beginner-friendly HTML tags (<window>, <button>, <input>, <select>,
; <option>, <menu>, <item>, <hr>, <timer>, <script>, etc.) and attributes.
; ============================================================================

; Case-insensitive ASCII string compare: html_ieq(rsi=p1, rcx=l1, rdi=zstr) -> eax=1 if equal
html_ieq:
    push rsi
    push rdi
    push rcx
    push rdx
.lp:
    test rcx, rcx
    jz .chk_end
    movzx eax, byte [rsi]
    movzx edx, byte [rdi]
    test edx, edx
    jz .ne
    ; lowercase both
    cmp al, 'A'
    jb .no1
    cmp al, 'Z'
    ja .no1
    add al, 32
.no1:
    cmp dl, 'A'
    jb .no2
    cmp dl, 'Z'
    ja .no2
    add dl, 32
.no2:
    cmp al, dl
    jne .ne
    inc rsi
    inc rdi
    dec rcx
    jmp .lp
.chk_end:
    cmp byte [rdi], 0
    jne .ne
    mov eax, 1
    jmp .ret
.ne:
    xor eax, eax
.ret:
    pop rdx
    pop rcx
    pop rdi
    pop rsi
    ret

; Helper: parse signed decimal integer from (rsi=ptr, rcx=len) -> rax
; Sets edx=1 if valid integer, edx=0 if invalid (e.g. "abc" or empty)
html_parse_int:
    push rsi
    push rcx
    xor rax, rax
    xor r8d, r8d
    xor r9d, r9d                ; digit count
    test rcx, rcx
    jz .bad
    cmp byte [rsi], '-'
    jne .dig
    mov r8d, 1
    inc rsi
    dec rcx
.dig:
    test rcx, rcx
    jz .end_dig
    movzx edx, byte [rsi]
    sub edx, '0'
    cmp edx, 9
    ja .bad
    imul rax, rax, 10
    add rax, rdx
    inc r9d
    inc rsi
    dec rcx
    jmp .dig
.end_dig:
    test r9d, r9d
    jz .bad
    test r8d, r8d
    jz .ok
    neg rax
.ok:
    mov edx, 1
    pop rcx
    pop rsi
    ret
.bad:
    xor rax, rax
    xor edx, edx
    pop rcx
    pop rsi
    ret

; Checked integer parser: emits E0203 on invalid numeric attribute value
; html_parse_int_checked(r8=val_ptr, r9=val_len) -> rax
html_parse_int_checked:
    push rsi
    push rcx
    push r8
    push r9
    mov rsi, r8
    mov rcx, r9
    call html_parse_int
    pop r9
    pop r8
    test edx, edx
    jnz .ok
    ; E0203: invalid numeric attribute value
    push r8
    push r9
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rcx, [ec_E0203]
    mov [diag_req_code], rcx
    lea rcx, [em_html_int]
    mov [diag_req_msg], rcx
    mov [diag_req_subj_ptr], r8
    mov [diag_req_subj_len], r9
    mov ecx, [hp_val_src_off]
    mov [diag_req_off], ecx
    mov [diag_req_span], r9d
    lea rcx, [el_html_int]
    mov [diag_req_label], rcx
    lea rcx, [eh_html_int]
    mov [diag_req_help], rcx
    call diag_emit
    pop r9
    pop r8
    xor eax, eax
.ok:
    pop rcx
    pop rsi
    ret

; Skip whitespace & <!-- ... --> HTML comments; updates rsi (r12 = end, r13d = line)
html_skip_ws:
.lp:
    cmp rsi, r12
    jae .done
    mov al, [rsi]
    cmp al, ' '
    je .adv
    cmp al, 9
    je .adv
    cmp al, 13
    je .adv
    cmp al, 10
    je .nl
    ; Check <!--
    cmp al, '<'
    jne .done
    lea rdx, [rsi + 3]
    cmp rdx, r12
    jae .done
    cmp byte [rsi + 1], '!'
    jne .done
    cmp byte [rsi + 2], '-'
    jne .done
    cmp byte [rsi + 3], '-'
    jne .done
    add rsi, 4
.cmt_lp:
    lea rdx, [rsi + 2]
    cmp rdx, r12
    jae .done
    cmp byte [rsi], 10
    jne .cmt_not_nl
    inc r13d
.cmt_not_nl:
    cmp byte [rsi], '-'
    jne .cmt_adv
    cmp byte [rsi + 1], '-'
    jne .cmt_adv
    cmp byte [rsi + 2], '>'
    jne .cmt_adv
    add rsi, 3
    jmp .lp
.cmt_adv:
    inc rsi
    jmp .cmt_lp
.nl:
    inc r13d
.adv:
    inc rsi
    jmp .lp
.done:
    ret

; Read HTML identifier (tag or attribute name): returns r8=ptr, r9=len
html_read_ident:
    mov r8, rsi
.lp:
    cmp rsi, r12
    jae .done
    mov al, [rsi]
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
    jb .sym
    cmp al, '9'
    jbe .ok
.sym:
    cmp al, '_'
    je .ok
    cmp al, '-'
    je .ok
    jmp .done
.ok:
    inc rsi
    jmp .lp
.done:
    mov r9, rsi
    sub r9, r8
    ret

; Read HTML attribute value (quoted "..." / '...' with escapes, or unquoted word)
; Stores unescaped bytes into str_pool_buf -> returns r8=ptr, r9=len
html_read_attr_val:
    push rbx
    call html_skip_ws
    mov rax, rsi
    sub rax, [src_buf]
    mov [hp_val_src_off], eax
    mov r8, [str_pool_buf]
    add r8, [str_pool_len]
    mov rdi, r8
    cmp rsi, r12
    jae .empty
    mov al, [rsi]
    cmp al, '"'
    je .quoted
    cmp al, "'"
    je .quoted
    ; Unquoted value (until space, >, /, or EOF)
.unq:
    cmp rsi, r12
    jae .finish
    mov al, [rsi]
    cmp al, ' '
    je .finish
    cmp al, 9
    je .finish
    cmp al, 10
    je .finish
    cmp al, 13
    je .finish
    cmp al, '>'
    je .finish
    cmp al, '/'
    je .finish
    mov [rdi], al
    inc rdi
    inc rsi
    jmp .unq

.quoted:
    mov bl, al                  ; closing quote char
    inc rsi
    mov rax, rsi
    sub rax, [src_buf]
    mov [hp_val_src_off], eax   ; offset inside quotes!
.qlp:
    cmp rsi, r12
    jae .finish
    mov al, [rsi]
    cmp al, bl
    je .qend
    cmp al, 10
    jne .q_not_nl
    inc r13d
.q_not_nl:
    cmp al, '\'
    jne .qstore
    lea rdx, [rsi + 1]
    cmp rdx, r12
    jae .qstore
    mov dl, [rsi + 1]
    cmp dl, 'n'
    je .qe_n
    cmp dl, 'r'
    je .qe_r
    cmp dl, 't'
    je .qe_t
    cmp dl, '"'
    je .qe_q
    cmp dl, "'"
    je .qe_sq
    cmp dl, '\'
    je .qe_bs
    jmp .qstore
.qe_n:  mov al, 10
        inc rsi
        jmp .qstore
.qe_r:  mov al, 13
        inc rsi
        jmp .qstore
.qe_t:  mov al, 9
        inc rsi
        jmp .qstore
.qe_q:  mov al, '"'
        inc rsi
        jmp .qstore
.qe_sq: mov al, "'"
        inc rsi
        jmp .qstore
.qe_bs: mov al, '\'
        inc rsi
.qstore:
    mov [rdi], al
    inc rdi
    inc rsi
    jmp .qlp
.qend:
    inc rsi
.finish:
    mov byte [rdi], 0
    mov r9, rdi
    sub r9, r8
    lea rax, [r9 + 1]
    add [str_pool_len], rax
    pop rbx
    ret
.empty:
    xor r9, r9
    mov byte [rdi], 0
    pop rbx
    ret

; Add an INITOP entry: html_add_initop(ecx=op, edx=ctrl_idx, r8d=kind, r9=rdata_off, r10=ival)
html_add_initop:
    push rbx
    mov rbx, [initop_count]
    cmp rbx, INITOP_CAP - 1
    jae .done
    imul rbx, rbx, INITOP_SIZE
    add rbx, [initop_table]
    mov [rbx + INITOP.op], ecx
    mov [rbx + INITOP.ctrl_idx], edx
    mov [rbx + INITOP.kind], r8d
    mov [rbx + INITOP.rdata_off], r9
    mov [rbx + INITOP.ival], r10
    inc qword [initop_count]
.done:
    pop rbx
    ret

; Helper: match tag name (r8=ptr, r9=len) -> eax = CTRL_* (0..23) or -1
macro tag_match zname, kind_val {
    local .next
    push rsi
    push rcx
    mov rsi, r8
    mov rcx, r9
    lea rdi, [zname]
    call html_ieq
    pop rcx
    pop rsi
    test eax, eax
    jz .next
    mov eax, kind_val
    ret
.next:
}

html_lookup_ctrl_tag:
    mov dword [hp_is_heading], 0
    tag_match ht_label,      CTRL_LBL
    tag_match ht_p,          CTRL_LBL
    tag_match ht_span,       CTRL_LBL
    tag_match ht_lbl,        CTRL_LBL
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_h1]
    call html_ieq
    pop rsi
    test eax, eax
    jz .chk_h2
    mov dword [hp_is_heading], 1
    mov eax, CTRL_LBL
    ret
.chk_h2:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_h2]
    call html_ieq
    pop rsi
    test eax, eax
    jz .chk_h3
    mov dword [hp_is_heading], 2
    mov eax, CTRL_LBL
    ret
.chk_h3:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_h3]
    call html_ieq
    pop rsi
    test eax, eax
    jz .chk_btn_tags
    mov dword [hp_is_heading], 3
    mov eax, CTRL_LBL
    ret
.chk_btn_tags:
    tag_match ht_button,     CTRL_BTN
    tag_match ht_btn,        CTRL_BTN
    tag_match ht_input,      CTRL_IN
    tag_match ht_password,   CTRL_PASS
    tag_match ht_pass,       CTRL_PASS
    tag_match ht_textarea,   CTRL_MEMO
    tag_match ht_memo,       CTRL_MEMO
    tag_match ht_checkbox,   CTRL_CHK
    tag_match ht_chk,        CTRL_CHK
    tag_match ht_radio,      CTRL_RADIO
    tag_match ht_progress,   CTRL_BAR
    tag_match ht_bar,        CTRL_BAR
    tag_match ht_slider,     CTRL_SLIDER
    tag_match ht_range,      CTRL_SLIDER
    tag_match ht_listbox,    CTRL_LIST
    tag_match ht_list,       CTRL_LIST
    tag_match ht_select,     CTRL_COMBO
    tag_match ht_dropdown,   CTRL_COMBO
    tag_match ht_combo,      CTRL_COMBO
    tag_match ht_group,      CTRL_BOX
    tag_match ht_fieldset,   CTRL_BOX
    tag_match ht_box,        CTRL_BOX
    tag_match ht_hr,         CTRL_SEP
    tag_match ht_divider,    CTRL_SEP
    tag_match ht_sep,        CTRL_SEP
    tag_match ht_scrollbar,  CTRL_SCROLL
    tag_match ht_scroll,     CTRL_SCROLL
    tag_match ht_statusbar,  CTRL_STATUS
    tag_match ht_status,     CTRL_STATUS
    tag_match ht_tabs,       CTRL_TAB
    tag_match ht_tab,        CTRL_TAB
    tag_match ht_spinner,    CTRL_SPIN
    tag_match ht_spin,       CTRL_SPIN
    tag_match ht_datepicker, CTRL_DATE
    tag_match ht_date,       CTRL_DATE
    tag_match ht_calendar,   CTRL_CAL
    tag_match ht_cal,        CTRL_CAL
    tag_match ht_tree,       CTRL_TREE
    tag_match ht_treeview,   CTRL_TREE
    tag_match ht_table,      CTRL_LVIEW
    tag_match ht_listview,   CTRL_LVIEW
    tag_match ht_grid,       CTRL_LVIEW
    tag_match ht_lview,      CTRL_LVIEW
    tag_match ht_a,          CTRL_LINK
    tag_match ht_link,       CTRL_LINK
    tag_match ht_ip,         CTRL_IP
    tag_match ht_ipinput,    CTRL_IP
    tag_match ht_hotkey,     CTRL_HOTKEY
    tag_match ht_shortcut,   CTRL_HOTKEY
    tag_match ht_img,        CTRL_IMG
    tag_match ht_image,      CTRL_IMG
    tag_match ht_canvas,     CTRL_CANVAS
    tag_match ht_richedit,   CTRL_RICHEDIT
    tag_match ht_codeedit,   CTRL_RICHEDIT
    tag_match ht_toolbar,    CTRL_TOOLBAR
    tag_match ht_commandlink, CTRL_CMDLINK
    tag_match ht_splitbutton, CTRL_SPLITBTN
    tag_match ht_scrollview, CTRL_SCROLLVIEW
    tag_match ht_splitter,   CTRL_SPLITTER
    tag_match ht_split,      CTRL_SPLITTER
    tag_match ht_panel,      CTRL_PANEL
    tag_match ht_card,       CTRL_PANEL
    tag_match ht_dropzone,   CTRL_DROPZONE
    tag_match ht_toggle,     CTRL_TOGGLE
    tag_match ht_switch,     CTRL_TOGGLE
    mov eax, -1
    ret

; Helper: read inner text until matching </...> closing tag, trimming leading/trailing ws
; Sets r8=ptr (in str_pool), r9=len; advances rsi past </...>
html_read_inner_text:
    push rbx
    mov r8, [str_pool_buf]
    add r8, [str_pool_len]
    mov rdi, r8
    ; trim leading whitespace
.lead_ws:
    cmp rsi, r12
    jae .end_scan
    mov al, [rsi]
    cmp al, ' '
    je .lw_adv
    cmp al, 9
    je .lw_adv
    cmp al, 13
    je .lw_adv
    cmp al, 10
    jne .body_lp
    inc r13d
.lw_adv:
    inc rsi
    jmp .lead_ws

.body_lp:
    cmp rsi, r12
    jae .end_scan
    cmp byte [rsi], '<'
    jne .store_ch
    lea rdx, [rsi + 1]
    cmp rdx, r12
    jae .store_ch
    cmp byte [rsi + 1], '/'
    je .found_close
.store_ch:
    mov al, [rsi]
    cmp al, 10
    jne .not_nl
    inc r13d
.not_nl:
    mov [rdi], al
    inc rdi
    inc rsi
    jmp .body_lp

.found_close:
    ; Skip closing </tag>
    add rsi, 2
.skip_cl:
    cmp rsi, r12
    jae .end_scan
    mov al, [rsi]
    inc rsi
    cmp al, '>'
    jne .skip_cl

.end_scan:
    ; trim trailing whitespace
.trail_ws:
    cmp rdi, r8
    jbe .done
    mov al, [rdi - 1]
    cmp al, ' '
    je .tw_dec
    cmp al, 9
    je .tw_dec
    cmp al, 13
    je .tw_dec
    cmp al, 10
    jne .done
.tw_dec:
    dec rdi
    jmp .trail_ws
.done:
    mov byte [rdi], 0
    mov r9, rdi
    sub r9, r8
    lea rax, [r9 + 1]
    add [str_pool_len], rax
    pop rbx
    ret

; Helper: add SysLink text (wraps in <a href="#">...</a> if it doesn't contain '<a')
; Input: r8=ptr, r9=len -> returns rax = rdata_off
html_add_link_rdata:
    push rsi
    push rdi
    push rcx
    push r8
    push r9
    ; Check if "<a" or "<A" already appears in string
    xor rcx, rcx
.chk_a:
    lea rax, [rcx + 1]
    cmp rax, r9
    jae .wrap
    cmp byte [r8 + rcx], '<'
    jne .chk_next
    mov al, [r8 + rcx + 1]
    cmp al, 'a'
    je .as_is
    cmp al, 'A'
    je .as_is
.chk_next:
    inc rcx
    jmp .chk_a
.as_is:
    mov rsi, r8
    mov rcx, r9
    call rdata_add_cstr
    jmp .ret
.wrap:
    ; Build "<a href=\"#\">" + text + "</a>" in str_pool_buf
    mov rdi, [str_pool_buf]
    add rdi, [str_pool_len]
    push rdi
    lea rsi, [ht_a_open]
    mov rcx, 12                 ; '<a href="#">'
    rep movsb
    mov rsi, r8
    mov rcx, r9
    rep movsb
    lea rsi, [ht_a_close]
    mov rcx, 4                  ; '</a>'
    rep movsb
    mov byte [rdi], 0
    pop rsi
    mov rcx, rdi
    sub rcx, rsi
    lea rax, [rcx + 1]
    add [str_pool_len], rax
    call rdata_add_cstr
.ret:
    pop r9
    pop r8
    pop rcx
    pop rdi
    pop rsi
    ret

; Helper: skip until '>' (sets eax=1 if ended with '/>', 0 if '>')
html_skip_tag_end:
    xor eax, eax
.lp:
    cmp rsi, r12
    jae .done
    mov dl, [rsi]
    inc rsi
    cmp dl, '/'
    jne .chk_gt
    cmp rsi, r12
    jae .done
    cmp byte [rsi], '>'
    jne .lp
    inc rsi
    mov eax, 1
    ret
.chk_gt:
    cmp dl, '>'
    je .done
    cmp dl, 10
    jne .lp
    inc r13d
    jmp .lp
.done:
    ret

; Helper: check if attr name matches zstr (uses attr_ptr, attr_len)
macro attr_is zname {
    push rsi
    push rcx
    mov rsi, [hp_attr_ptr]
    mov rcx, [hp_attr_len]
    lea rdi, [zname]
    call html_ieq
    pop rcx
    pop rsi
    test eax, eax
}

; ----------------------------------------------------------------------------
; Module Loader: load_module_file(rsi=rel_path, rcx=len, edx=src_off)
; Resolves relative to [in_path_ptr]'s directory (with CWD fallback), deduplicates
; cycles, reads into mod_buf, and pushes its script slices into script_table!
; ----------------------------------------------------------------------------
load_module_file:
    push rbp
    mov rbp, rsp
    push rbx
    push rsi
    push rdi
    push r12
    push r13
    push r14
    push r15
    sub rsp, 48                 ; [rbp-64]=hFile, [rbp-72]=saved_path, [rbp-80]=file_base, [rbp-88]=file_len
    and rsp, -16                ; guarantee 16-byte Win64 stack alignment!
    sub rsp, 0x50               ; shadow space + stack args for CreateFileA/ReadFile

    mov r12, rsi                ; rel_path ptr
    mov r13, rcx                ; rel_path len
    mov r14d, edx               ; src_off for E0401

    test r13, r13
    jz .done
    cmp r13, 240
    jae .done

    ; Priority 0: Check built-in embedded std/* modules bundled inside waml.exe!
    push rsi
    mov rsi, r12
    mov rcx, r13
    call lookup_embedded_std
    pop rsi
    cmp eax, -1
    je .disk_mod_resolve
    call load_embedded_std_idx
    jmp .done
.disk_mod_resolve:

    ; Build path relative to input file's directory in mod_path_tmp
    lea rdi, [mod_path_tmp]
    mov rsi, [in_path_ptr]
    xor rbx, rbx                ; last slash ptr in mod_path_tmp
.cp_dir:
    mov al, [rsi]
    test al, al
    jz .got_dir
    mov [rdi], al
    cmp al, '\'
    je .mk_sl
    cmp al, '/'
    je .mk_sl
    jmp .nx_dir
.mk_sl:
    lea rbx, [rdi + 1]
.nx_dir:
    inc rsi
    inc rdi
    jmp .cp_dir
.got_dir:
    test rbx, rbx
    jnz .have_dir
    lea rbx, [mod_path_tmp]
.have_dir:
    mov rdi, rbx
    mov rsi, r12
    mov rcx, r13
    rep movsb
    mov byte [rdi], 0

    ; Check if already loaded in mod_paths[0..mod_count-1]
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
    jnz .done                   ; already imported -> skip cleanly (prevents cycles!)
    inc r15
    jmp .dup_lp
.not_dup:

    ; Try opening resolved path
    invoke CreateFileA, mod_path_tmp, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0
    cmp rax, INVALID_HANDLE_VALUE
    jne .opened

    ; Fallback 2: try raw rel_path relative to current working directory
    lea rdi, [mod_path_tmp]
    mov rsi, r12
    mov rcx, r13
    rep movsb
    mov byte [rdi], 0
    invoke CreateFileA, mod_path_tmp, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0
    cmp rax, INVALID_HANDLE_VALUE
    jne .opened

    ; Fallback 3: resolve relative to waml.exe installation directory (enables `import "std/win32.waml" as win;` anywhere!)
    invoke GetModuleFileNameA, 0, exe_dir_buf, 250
    test eax, eax
    jz .mod_err_not_found
    lea rsi, [exe_dir_buf]
    lea rdi, [mod_path_tmp]
    xor rbx, rbx
.cp_exedir:
    mov al, [rsi]
    test al, al
    jz .got_exedir
    mov [rdi], al
    cmp al, '\'
    je .mk_exesl
    cmp al, '/'
    je .mk_exesl
    jmp .nx_exedir
.mk_exesl:
    lea rbx, [rdi + 1]
.nx_exedir:
    inc rsi
    inc rdi
    jmp .cp_exedir
.got_exedir:
    test rbx, rbx
    jz .mod_err_not_found
    mov rdi, rbx
    mov rsi, r12
    mov rcx, r13
    rep movsb
    mov byte [rdi], 0
    invoke CreateFileA, mod_path_tmp, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0
    cmp rax, INVALID_HANDLE_VALUE
    jne .opened

.mod_err_not_found:
    ; E0401: Cannot find imported module file!
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0401]
    mov [diag_req_code], rax
    lea rax, [em_mod_not_found]
    mov [diag_req_msg], rax
    mov [diag_req_subj_ptr], r12
    mov [diag_req_subj_len], r13
    mov [diag_req_off], r14d
    mov [diag_req_span], r13d
    lea rax, [el_mod_not_found]
    mov [diag_req_label], rax
    lea rax, [eh_mod_not_found]
    mov [diag_req_help], rax
    call diag_emit
    jmp .done

.opened:
    mov [rbp - 64], rax         ; hFile (below 7 saved regs at rbp-8..rbp-56)

    ; Record path in mod_paths (up to 128 modules; abort cleanly if exceeded)
    mov rbx, [mod_count]
    cmp rbx, 128
    jae .err_too_many_mods
    imul rbx, rbx, 256
    add rbx, [mod_paths]
    mov [rbp - 72], rbx         ; saved_path ptr
    lea rsi, [mod_path_tmp]
    mov rdi, rbx
.save_p:
    mov al, [rsi]
    mov [rdi], al
    inc rsi
    inc rdi
    test al, al
    jnz .save_p
    inc qword [mod_count]

    ; Read module file into mod_buf + mod_buf_len (2 MB capacity; abort if overflow)
    mov rbx, [mod_buf]
    add rbx, [mod_buf_len]
    mov r8, 2097140
    sub r8, [mod_buf_len]
    cmp r8, 16
    jle .err_mod_too_big
    mov qword [io_bytes], 0
    invoke ReadFile, qword [rbp - 64], rbx, r8d, io_bytes, 0
    invoke CloseHandle, qword [rbp - 64]
    mov r15, [io_bytes]         ; bytes read
    cmp r15, r8
    jae .err_mod_too_big_closed
    mov byte [rbx + r15], 0
    mov [rbp - 80], rbx         ; file_base
    mov [rbp - 88], r15         ; file_len
    lea rax, [r15 + 1]
    add [mod_buf_len], rax

    ; Extract <script> blocks if HTML-style module, else register entire module as JS slice
    mov rsi, rbx
    lea r12, [rbx + r15]
    ; skip leading whitespace
.m_ws:
    cmp rsi, r12
    jae .done
    mov al, [rsi]
    cmp al, ' '
    je .m_ws1
    cmp al, 9
    je .m_ws1
    cmp al, 10
    je .m_ws1
    cmp al, 13
    je .m_ws1
    jmp .m_chk_html
.m_ws1:
    inc rsi
    jmp .m_ws
.m_chk_html:
    cmp byte [rsi], '<'
    je .m_html_scan

    ; Pure JS module: pre-scan nested imports, then append slice!
    push rsi
    push r12
    mov r14, rsi
    mov r15, r12
    xor edx, edx
    call scan_script_imports
    pop r12
    pop rsi
    mov rax, [script_count]
    cmp rax, SCRIPT_CAP - 1
    jae .err_too_many_slices
    imul rax, rax, SLICE_SIZE
    add rax, [script_table]
    mov [rax + SLICE.ptr], rsi
    mov rdx, r12
    sub rdx, rsi
    mov [rax + SLICE.len], rdx
    mov rdx, rsi
    sub rdx, [rbp - 80]
    mov [rax + SLICE.src_off], edx
    mov rdx, [imp_ns_ptr]
    mov [rax + SLICE.ns_ptr], rdx
    mov rdx, [imp_ns_len]
    mov [rax + SLICE.ns_len], rdx
    mov rdx, [rbp - 80]
    mov [rax + SLICE.file_buf], rdx
    mov rdx, [rbp - 88]
    mov [rax + SLICE.file_len], rdx
    mov rdx, [rbp - 72]
    mov [rax + SLICE.file_path], rdx
    inc qword [script_count]
    jmp .done

.m_html_scan:
    ; Scan module for <script>...</script> blocks
.mh_lp:
    cmp rsi, r12
    jae .done
    cmp byte [rsi], '<'
    jne .mh_adv
    lea rdx, [rsi + 7]
    cmp rdx, r12
    jae .done
    push rsi
    lea rsi, [rsi + 1]
    mov rcx, 6
    lea rdi, [ht_script]
    call html_ieq
    pop rsi
    test eax, eax
    jz .mh_adv
    ; skip to '>'
.mh_gt:
    cmp rsi, r12
    jae .done
    mov al, [rsi]
    inc rsi
    cmp al, '>'
    jne .mh_gt
    mov r14, rsi                ; script start
.mh_end:
    cmp rsi, r12
    jae .done
    cmp byte [rsi], '<'
    jne .mh_e1
    lea rdx, [rsi + 8]
    cmp rdx, r12
    jae .mh_e1
    cmp byte [rsi + 1], '/'
    jne .mh_e1
    push rsi
    lea rsi, [rsi + 2]
    mov rcx, 6
    lea rdi, [ht_script]
    call html_ieq
    pop rsi
    test eax, eax
    jz .mh_e1
    mov r15, rsi
    add rsi, 9
    push rsi
    push r12
    xor edx, edx
    call scan_script_imports
    pop r12
    pop rsi
    mov rax, [script_count]
    cmp rax, SCRIPT_CAP - 1
    jae .err_too_many_slices
    imul rax, rax, SLICE_SIZE
    add rax, [script_table]
    mov [rax + SLICE.ptr], r14
    mov rdx, r15
    sub rdx, r14
    mov [rax + SLICE.len], rdx
    mov rdx, r14
    sub rdx, [rbp - 80]
    mov [rax + SLICE.src_off], edx
    mov rdx, [imp_ns_ptr]
    mov [rax + SLICE.ns_ptr], rdx
    mov rdx, [imp_ns_len]
    mov [rax + SLICE.ns_len], rdx
    mov rdx, [rbp - 80]
    mov [rax + SLICE.file_buf], rdx
    mov rdx, [rbp - 88]
    mov [rax + SLICE.file_len], rdx
    mov rdx, [rbp - 72]
    mov [rax + SLICE.file_path], rdx
    inc qword [script_count]
    jmp .mh_lp
.mh_e1:
    inc rsi
    jmp .mh_end
.mh_adv:
    inc rsi
    jmp .mh_lp

.err_too_many_mods:
    invoke CloseHandle, qword [rbp - 64]
    lea rcx, [err_too_many_mods]
    call fatal_error
.err_mod_too_big:
    invoke CloseHandle, qword [rbp - 64]
.err_mod_too_big_closed:
    lea rcx, [err_mod_too_big]
    call fatal_error
.err_too_many_slices:
    lea rcx, [err_too_many_slices]
    call fatal_error

.done:
    lea rsp, [rbp - 56]
    pop r15
    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbx
    mov rsp, rbp
    pop rbp
    ret

; ----------------------------------------------------------------------------
; scan_script_imports(r14 = slice_start, r15 = slice_end, edx = base_src_off)
; Pre-scans a <script> slice for `import "file.waml";` directives so imported
; modules are pushed onto script_table BEFORE the importing script!
; ----------------------------------------------------------------------------
scan_script_imports:
    push rbx
    push rsi
    push rdi
    push r12
    push r13
    mov rsi, r14
    mov r12d, edx               ; base_src_off
.lp:
    cmp rsi, r15
    jae .done
    ; skip leading spaces/tabs/newlines
    mov al, [rsi]
    cmp al, ' '
    je .adv
    cmp al, 9
    je .adv
    cmp al, 10
    je .adv
    cmp al, 13
    je .adv
    ; skip // line comment
    cmp al, '/'
    jne .chk_imp
    lea rdx, [rsi + 1]
    cmp rdx, r15
    jae .adv
    cmp byte [rsi + 1], '/'
    jne .skip_line
.cmt_lp:
    cmp rsi, r15
    jae .done
    mov al, [rsi]
    inc rsi
    cmp al, 10
    jne .cmt_lp
    jmp .lp

.chk_imp:
    lea rdx, [rsi + 7]
    cmp rdx, r15
    jae .done
    push rsi
    mov rcx, 6
    lea rdi, [ht_import]
    call html_ieq
    pop rsi
    test eax, eax
    jz .skip_line
    ; must be followed by space/tab/quote/{/*
    mov al, [rsi + 6]
    cmp al, ' '
    je .imp_ws
    cmp al, 9
    je .imp_ws
    cmp al, '"'
    je .imp_ws
    cmp al, "'"
    je .imp_ws
    cmp al, '{'
    je .imp_ws
    cmp al, '*'
    je .imp_ws
    jmp .skip_line
.imp_ws:
    add rsi, 6
.iw_lp:
    cmp rsi, r15
    jae .done
    mov al, [rsi]
    cmp al, ' '
    je .iw1
    cmp al, 9
    je .iw1
    jmp .iw_q
.iw1:
    inc rsi
    jmp .iw_lp
.iw_q:
    cmp al, '{'
    jne .iw_chk_star
    call scan_es6_named_import
    jmp .skip_line
.iw_chk_star:
    cmp al, '*'
    jne .iw_chk_q
    call scan_es6_star_import
    jmp .skip_line
.iw_chk_q:
    cmp al, '"'
    je .got_q
    cmp al, "'"
    jne .skip_line
.got_q:
    mov bl, al
    inc rsi
    mov r8, rsi                 ; path start
.q_lp:
    cmp rsi, r15
    jae .done
    cmp byte [rsi], bl
    je .q_end
    cmp byte [rsi], 10
    je .lp
    inc rsi
    jmp .q_lp
.q_end:
    mov r9, rsi
    sub r9, r8                  ; path len
    inc rsi
    ; Check optional `as <namespace>` after closing quote!
    mov qword [imp_ns_ptr], 0
    mov qword [imp_ns_len], 0
.as_ws1:
    cmp rsi, r15
    jae .do_imp_call
    mov al, [rsi]
    cmp al, ' '
    je .as_w1
    cmp al, 9
    jne .as_chk
.as_w1:
    inc rsi
    jmp .as_ws1
.as_chk:
    lea rdx, [rsi + 3]
    cmp rdx, r15
    jae .do_imp_call
    cmp byte [rsi], 'a'
    jne .do_imp_call
    cmp byte [rsi + 1], 's'
    jne .do_imp_call
    mov al, [rsi + 2]
    cmp al, ' '
    je .as_ws2
    cmp al, 9
    jne .do_imp_call
.as_ws2:
    add rsi, 2
.as_w2:
    cmp rsi, r15
    jae .do_imp_call
    mov al, [rsi]
    cmp al, ' '
    je .as_w2n
    cmp al, 9
    jne .as_id
.as_w2n:
    inc rsi
    jmp .as_w2
.as_id:
    mov r10, rsi
.as_id_lp:
    cmp rsi, r15
    jae .as_id_end
    mov al, [rsi]
    cmp al, '_'
    je .as_id_ok
    cmp al, 'a'
    jb .as_u
    cmp al, 'z'
    jbe .as_id_ok
.as_u:
    cmp al, 'A'
    jb .as_d
    cmp al, 'Z'
    jbe .as_id_ok
.as_d:
    cmp al, '0'
    jb .as_id_end
    cmp al, '9'
    ja .as_id_end
.as_id_ok:
    inc rsi
    jmp .as_id_lp
.as_id_end:
    mov r11, rsi
    sub r11, r10
    test r11, r11
    jz .do_imp_call
    mov [imp_ns_ptr], r10
    mov [imp_ns_len], r11
.do_imp_call:
    ; compute src_off = r12d + (r8 - r14) if r12d or r14 inside src_buf
    mov rdx, r8
    sub rdx, r14
    add edx, r12d
    push rsi
    mov rsi, r8
    mov rcx, r9
    call load_module_file
    pop rsi
    mov qword [imp_ns_ptr], 0
    mov qword [imp_ns_len], 0
    jmp .skip_line

.adv:
    inc rsi
    jmp .lp
.skip_line:
    cmp rsi, r15
    jae .done
    mov al, [rsi]
    inc rsi
    cmp al, 10
    je .lp
    cmp al, ';'
    je .lp
    jmp .skip_line
.done:
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbx
    ret

; Parse UAC level string (rsi=ptr, rcx=len) -> sets [uac_level], returns eax=1 if valid
parse_uac_level_str:
    push rsi
    push rdi
    push rcx
    lea rdi, [hu_asinvoker]
    call html_ieq
    test eax, eax
    jnz .set_inv
    lea rdi, [hu_invoker]
    call html_ieq
    test eax, eax
    jnz .set_inv
    lea rdi, [hu_highest]
    call html_ieq
    test eax, eax
    jnz .set_hi
    lea rdi, [hu_highest_avail]
    call html_ieq
    test eax, eax
    jnz .set_hi
    lea rdi, [hu_admin]
    call html_ieq
    test eax, eax
    jnz .set_adm
    lea rdi, [hu_req_admin]
    call html_ieq
    test eax, eax
    jnz .set_adm
    xor eax, eax
    jmp .done
.set_inv:
    mov dword [uac_level], UAC_AS_INVOKER
    mov eax, 1
    jmp .done
.set_hi:
    mov dword [uac_level], UAC_HIGHEST
    mov eax, 1
    jmp .done
.set_adm:
    mov dword [uac_level], UAC_ADMIN
    mov eax, 1
.done:
    pop rcx
    pop rdi
    pop rsi
    ret

; ----------------------------------------------------------------------------
; parse_html_document() : Phase 1 of compilation
; Scans src_buf[0..src_len] for <console>, <window>, <script> (or pure JS!)
; ----------------------------------------------------------------------------
parse_html_document:
    push rbx
    push rbp
    push rsi
    push rdi
    push r12
    push r13
    push r14
    push r15

    mov qword [ctrl_count], 0
    mov qword [menu_count], 0
    mov qword [mitem_count], 0
    mov qword [timer_count], 0
    mov qword [initop_count], 0
    mov qword [script_count], 0
    mov qword [mod_count], 0
    mov qword [mod_buf_len], 0
    mov qword [imp_alias_count], 0
    mov qword [ns_alias_count], 0
    mov dword [es6_mod_seq], 0
    mov dword [accel_count], 0
    mov dword [has_anchors], 0
    mov dword [win_dark_mode], 0
    mov dword [has_gfx_ctrls], 0
    mov dword [ctx_first_item], 0
    mov dword [ctx_item_count], 0
    mov dword [hp_cur_tabs_idx], -1
    mov dword [hp_cur_tab_page], -1
    mov dword [hp_cur_parent_ctrl], -1
    mov dword [hp_cur_pane_side], -1
    mov dword [hp_in_radiogroup], 0
    mov dword [hp_radio_first], 0
    mov dword [has_ctrl_colors], 0
    mov dword [has_tab_panels], 0
    mov dword [has_richedit], 0
    mov dword [has_ui_ext_cls], 0
    mov dword [has_toolbar], 0
    mov dword [has_splitbtn], 0
    mov dword [hp_auto_x], 16
    mov dword [hp_auto_y], 16
    mov dword [hp_row_mode], 0
    mov dword [hp_row_max_h], 0
    mov dword [has_win], 0
    mov dword [win_w], 480
    mov dword [win_h], 320
    mov dword [hp_win_has_w], 0
    mov dword [hp_win_has_h], 0
    mov dword [hp_has_statusbar], 0
    mov dword [win_resizable], 0
    mov rax, [off_s_app]
    mov [win_title_off], rax
    mov rax, [off_s_svc_default]
    mov [daemon_name_off], rax
    mov qword [daemon_tray_off], 0
    mov qword [win_onload_ptr], 0
    mov qword [win_onload_len], 0
    mov qword [win_close_ptr], 0
    mov qword [win_close_len], 0
    mov qword [win_unload_ptr], 0
    mov qword [win_unload_len], 0
    mov qword [win_resize_ptr], 0
    mov qword [win_resize_len], 0
    mov qword [win_keydown_ptr], 0
    mov qword [win_keydown_len], 0
    mov qword [win_focus_ptr], 0
    mov qword [win_focus_len], 0
    mov qword [win_blur_ptr], 0
    mov qword [win_blur_len], 0
    mov qword [win_drop_ptr], 0
    mov qword [win_drop_len], 0
    mov qword [daemon_start_ptr], 0
    mov qword [daemon_start_len], 0
    mov qword [daemon_stop_ptr], 0
    mov qword [daemon_stop_len], 0
    mov qword [str_pool_len], 0

    mov rsi, [src_buf]
    mov r12, rsi
    add r12, [src_len]
    mov r13d, 1                 ; line counter

    ; Skip optional UTF-8 BOM (EF BB BF) written by Windows editors/PowerShell
    lea rax, [rsi + 3]
    cmp rax, r12
    ja .no_bom
    cmp byte [rsi], 0xEF
    jne .no_bom
    cmp byte [rsi + 1], 0xBB
    jne .no_bom
    cmp byte [rsi + 2], 0xBF
    jne .no_bom
    add rsi, 3
.no_bom:

    call html_skip_ws
    cmp rsi, r12
    jae .done

    ; If document doesn't start with '<', treat whole file as pure JS script!
    cmp byte [rsi], '<'
    je .doc_loop
    mov r14, rsi
    mov r15, r12
    mov rdx, rsi
    sub rdx, [src_buf]
    call scan_script_imports
    mov rax, [script_count]
    cmp rax, SCRIPT_CAP - 1
    jae .done
    imul rax, rax, SLICE_SIZE
    add rax, [script_table]
    mov [rax + SLICE.ptr], rsi
    mov rdx, r12
    sub rdx, rsi
    mov [rax + SLICE.len], rdx
    mov rdx, rsi
    sub rdx, [src_buf]
    mov [rax + SLICE.src_off], edx
    mov qword [rax + SLICE.ns_ptr], 0
    mov qword [rax + SLICE.ns_len], 0
    mov qword [rax + SLICE.file_buf], 0
    mov qword [rax + SLICE.file_len], 0
    mov qword [rax + SLICE.file_path], 0
    inc qword [script_count]
    jmp .done

.doc_loop:
    call html_skip_ws
    cmp rsi, r12
    jae .done
    cmp byte [rsi], '<'
    jne .doc_skip_ch
    inc rsi
    cmp rsi, r12
    jae .done
    ; Closing tag or <!DOCTYPE ...> at top level -> skip
    cmp byte [rsi], '/'
    je .skip_top_tag
    cmp byte [rsi], '!'
    je .skip_top_tag

    call html_read_ident        ; r8=tag_ptr, r9=tag_len

    ; Check <console>
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_console]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .tag_console

    ; Check <script>
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_script]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .tag_script

    ; Check <import src="file.waml" />
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_import]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .tag_import

    ; Check <daemon ... />
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_daemon]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .tag_daemon

    ; Check <service ... />
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_service]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .tag_service

    ; Check <window>
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_window]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .tag_window

    ; Check <dialog id="..." title="..." width=... height=...>
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_dialog]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .tag_dialog

    ; Ignore wrapper tags (<html>, <body>, <head>, etc.)
.skip_top_tag:
    call html_skip_tag_end
    jmp .doc_loop

.doc_skip_ch:
    inc rsi
    jmp .doc_loop

.tag_console:
    mov word [pe_subsystem], PE_SUBSYS_CLI
    call html_skip_tag_end
    jmp .doc_loop

; --- <daemon ... /> or <service ... /> (Headless background daemon / Win32 SCM Service) ---
.tag_service:
    mov dword [daemon_is_svc], 1
    jmp .tag_daemon_common
.tag_daemon:
    mov dword [daemon_is_svc], 0
.tag_daemon_common:
    mov dword [has_daemon], 1
    mov word [pe_subsystem], PE_SUBSYS_GUI
.da_attr_lp:
    call html_skip_ws
    cmp rsi, r12
    jae .done
    cmp byte [rsi], '>'
    je .da_end
    cmp byte [rsi], '/'
    je .da_self
    call html_read_ident
    test r9, r9
    jz .da_s1
    mov [hp_attr_ptr], r8
    mov [hp_attr_len], r9
    call html_skip_ws
    cmp rsi, r12
    jae .done
    cmp byte [rsi], '='
    jne .da_attr_lp
    inc rsi
    call html_read_attr_val

    attr_is ha_name
    jnz .da_set_name
    attr_is ha_app
    jz .da_int
.da_set_name:
    push rsi
    mov rsi, r8
    mov rcx, r9
    call rdata_add_cstr
    pop rsi
    mov [daemon_name_off], rax
    push rsi
    push rdi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [app_name_buf]
    call copy_meta_bytes
    pop rdi
    pop rsi
    mov dword [has_app_name], 1
    jmp .da_attr_lp
.da_int:
    attr_is ha_interval
    jnz .da_set_int
    attr_is ha_ms
    jz .da_tick
.da_set_int:
    call html_parse_int_checked
    mov [daemon_interval], eax
    jmp .da_attr_lp
.da_tick:
    attr_is ha_ontick
    jz .da_onstart
    mov [daemon_ev_ptr], r8
    mov [daemon_ev_len], r9
    mov eax, [hp_val_src_off]
    mov [daemon_ev_off], eax
    jmp .da_attr_lp
.da_onstart:
    attr_is ha_onstart
    jz .da_onstop
    mov [daemon_start_ptr], r8
    mov [daemon_start_len], r9
    mov eax, [hp_val_src_off]
    mov [daemon_start_off], eax
    jmp .da_attr_lp
.da_onstop:
    attr_is ha_onstop
    jz .da_tray
    mov [daemon_stop_ptr], r8
    mov [daemon_stop_len], r9
    mov eax, [hp_val_src_off]
    mov [daemon_stop_off], eax
    jmp .da_attr_lp
.da_tray:
    attr_is ha_tray
    jz .da_uac
    push rsi
    mov rsi, r8
    mov rcx, r9
    call rdata_add_cstr
    pop rsi
    mov [daemon_tray_off], rax
    jmp .da_attr_lp
.da_uac:
    attr_is ha_uac
    jz .da_icon
    mov eax, [hp_val_src_off]
    mov [uac_src_off], eax
    push rsi
    mov rsi, r8
    mov rcx, r9
    call parse_uac_level_str
    pop rsi
    jmp .da_attr_lp
.da_icon:
    attr_is ha_icon
    jz .da_ver
    push rsi
    mov rsi, r8
    mov rcx, r9
    mov edx, [hp_val_src_off]
    call load_icon_file
    pop rsi
    jmp .da_attr_lp
.da_ver:
    attr_is ha_version
    jnz .da_set_ver
    attr_is ha_ver
    jz .da_auth
.da_set_ver:
    push rsi
    push rdi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [app_ver_buf]
    call copy_meta_bytes
    pop rdi
    pop rsi
    jmp .da_attr_lp
.da_auth:
    attr_is ha_author
    jnz .da_set_auth
    attr_is ha_company
    jz .da_desc
.da_set_auth:
    push rsi
    push rdi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [app_author_buf]
    call copy_meta_bytes
    pop rdi
    pop rsi
    jmp .da_attr_lp
.da_desc:
    attr_is ha_description
    jnz .da_set_desc
    attr_is ha_desc
    jnz .da_set_desc
    call html_emit_unknown_attr
    jmp .da_attr_lp
.da_set_desc:
    push rsi
    push rdi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [app_desc_buf]
    call copy_meta_bytes
    pop rdi
    pop rsi
    mov dword [has_app_desc], 1
    jmp .da_attr_lp
.da_s1:
    inc rsi
    jmp .da_attr_lp
.da_self:
    call html_skip_tag_end
    jmp .doc_loop
.da_end:
    inc rsi
    jmp .doc_loop

; --- <import src="module.waml" [as="ns"] /> ---
.tag_import:
    mov qword [hp_val_ptr], 0
    mov qword [hp_val_len], 0
    mov qword [imp_ns_ptr], 0
    mov qword [imp_ns_len], 0
.imp_attr_lp:
    call html_skip_ws
    cmp rsi, r12
    jae .imp_do_fin
    cmp byte [rsi], '>'
    je .imp_tag_end
    cmp byte [rsi], '/'
    je .imp_tag_self
    call html_read_ident
    test r9, r9
    jz .imp_s1
    mov [hp_attr_ptr], r8
    mov [hp_attr_len], r9
    call html_skip_ws
    cmp byte [rsi], '='
    jne .imp_attr_lp
    inc rsi
    call html_read_attr_val
    attr_is ha_src
    jnz .imp_save_src
    attr_is ha_from
    jnz .imp_save_src
    attr_is ha_as
    jnz .imp_set_as
    call html_emit_unknown_attr
    jmp .imp_attr_lp
.imp_set_as:
    mov [imp_ns_ptr], r8
    mov [imp_ns_len], r9
    jmp .imp_attr_lp
.imp_save_src:
    mov [hp_val_ptr], r8
    mov [hp_val_len], r9
    mov eax, [hp_val_src_off]
    mov [hp_open_off], eax
    jmp .imp_attr_lp
.imp_s1:
    inc rsi
    jmp .imp_attr_lp
.imp_tag_self:
    call html_skip_tag_end
    jmp .imp_do_fin
.imp_tag_end:
    inc rsi
.imp_do_fin:
    cmp qword [hp_val_ptr], 0
    je .doc_loop
    push rsi
    mov rsi, [hp_val_ptr]
    mov rcx, [hp_val_len]
    mov edx, [hp_open_off]
    call load_module_file
    pop rsi
    mov qword [imp_ns_ptr], 0
    mov qword [imp_ns_len], 0
    jmp .doc_loop

; --- <script> ... </script> ---
.tag_script:
    mov rax, r8
    sub rax, [src_buf]
    mov [hp_open_off], eax
    call html_skip_tag_end
    test eax, eax
    jnz .doc_loop
    mov r14, rsi                ; script start
.scr_scan:
    cmp rsi, r12
    jae .scr_eof
    cmp byte [rsi], 10
    jne .scr_chk
    inc r13d
.scr_chk:
    cmp byte [rsi], '<'
    jne .scr_adv
    lea rdx, [rsi + 8]
    cmp rdx, r12
    jae .scr_adv
    cmp byte [rsi + 1], '/'
    jne .scr_adv
    ; check "script"
    push rsi
    lea rsi, [rsi + 2]
    mov rcx, 6
    lea rdi, [ht_script]
    call html_ieq
    pop rsi
    test eax, eax
    jz .scr_adv
    ; Found </script>!
    mov r15, rsi                ; script end
    add rsi, 8
    call html_skip_tag_end
    jmp .scr_save
.scr_adv:
    inc rsi
    jmp .scr_scan
.scr_eof:
    ; E0205: Unclosed <script> tag!
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0205]
    mov [diag_req_code], rax
    lea rax, [em_unclosed]
    mov [diag_req_msg], rax
    lea rax, [ht_script]
    mov [diag_req_subj_ptr], rax
    mov qword [diag_req_subj_len], 6
    mov eax, [hp_open_off]
    mov [diag_req_off], eax
    mov dword [diag_req_span], 6
    lea rax, [el_unclosed]
    mov [diag_req_label], rax
    lea rax, [eh_unclosed]
    mov [diag_req_help], rax
    call diag_emit
    mov r15, rsi
.scr_save:
    mov rdx, r14
    sub rdx, [src_buf]
    call scan_script_imports
    mov rax, [script_count]
    cmp rax, SCRIPT_CAP - 1
    jae .doc_loop
    imul rax, rax, SLICE_SIZE
    add rax, [script_table]
    mov [rax + SLICE.ptr], r14
    mov rdx, r15
    sub rdx, r14
    mov [rax + SLICE.len], rdx
    mov rdx, r14
    sub rdx, [src_buf]
    mov [rax + SLICE.src_off], edx
    mov qword [rax + SLICE.ns_ptr], 0
    mov qword [rax + SLICE.ns_len], 0
    mov qword [rax + SLICE.file_buf], 0
    mov qword [rax + SLICE.file_len], 0
    mov qword [rax + SLICE.file_path], 0
    inc qword [script_count]
    jmp .doc_loop

; --- <window title="..." width=... height=... onload="..."> ... </window> ---
.tag_window:
    mov rax, r8
    sub rax, [src_buf]
    mov [hp_win_open_off], eax
    cmp dword [has_win], 0
    je .win_first
    ; W0109: multiple <window> tags
    call diag_reset_req
    mov dword [diag_req_sev], 0
    lea rax, [wc_W0109]
    mov [diag_req_code], rax
    lea rax, [wm_dup_window]
    mov [diag_req_msg], rax
    mov eax, [hp_win_open_off]
    mov [diag_req_off], eax
    mov dword [diag_req_span], 6
    lea rax, [el_dup_window]
    mov [diag_req_label], rax
    lea rax, [wh_dup_window]
    mov [diag_req_help], rax
    call diag_emit
.win_first:
    mov dword [has_win], 1
.win_attr_lp:
    call html_skip_ws
    cmp rsi, r12
    jae .win_unclosed
    cmp byte [rsi], '>'
    je .win_body_start
    cmp byte [rsi], '/'
    je .win_self_close
    call html_read_ident
    test r9, r9
    jz .win_skip_bad
    mov [hp_attr_ptr], r8
    mov [hp_attr_len], r9
    call html_skip_ws
    cmp rsi, r12
    jae .win_unclosed
    cmp byte [rsi], '='
    jne .win_bool_attr
    inc rsi
    call html_read_attr_val     ; r8=val_ptr, r9=val_len

    attr_is ha_title
    jz .wa_w
    push rsi
    mov rsi, r8
    mov rcx, r9
    call rdata_add_cstr
    pop rsi
    mov [win_title_off], rax
    ; If app/desc not yet explicitly set, inherit title cleanly as default!
    cmp dword [has_app_name], 0
    jne .wa_t_desc
    push rsi
    push rdi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [app_name_buf]
    call copy_meta_bytes
    pop rdi
    pop rsi
.wa_t_desc:
    cmp dword [has_app_desc], 0
    jne .win_attr_lp
    push rsi
    push rdi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [app_desc_buf]
    call copy_meta_bytes
    pop rdi
    pop rsi
    jmp .win_attr_lp
.wa_w:
    attr_is ha_width
    jnz .wa_set_w
    attr_is ha_w
    jz .wa_h
.wa_set_w:
    call html_parse_int_checked
    mov [win_w], eax
    mov dword [hp_win_has_w], 1
    jmp .win_attr_lp
.wa_h:
    attr_is ha_height
    jnz .wa_set_h
    attr_is ha_h
    jz .wa_onload
.wa_set_h:
    call html_parse_int_checked
    mov [win_h], eax
    mov dword [hp_win_has_h], 1
    jmp .win_attr_lp
.wa_onload:
    attr_is ha_onload
    jz .wa_onclose
    mov [win_onload_ptr], r8
    mov [win_onload_len], r9
    mov eax, [hp_val_src_off]
    mov [win_onload_off], eax
    jmp .win_attr_lp
.wa_onclose:
    attr_is ha_onclose
    jz .wa_onunload
    mov [win_close_ptr], r8
    mov [win_close_len], r9
    mov eax, [hp_val_src_off]
    mov [win_close_off], eax
    jmp .win_attr_lp
.wa_onunload:
    attr_is ha_onunload
    jz .wa_onresize
    mov [win_unload_ptr], r8
    mov [win_unload_len], r9
    mov eax, [hp_val_src_off]
    mov [win_unload_off], eax
    jmp .win_attr_lp
.wa_onresize:
    attr_is ha_onresize
    jz .wa_onkeydown
    mov [win_resize_ptr], r8
    mov [win_resize_len], r9
    mov eax, [hp_val_src_off]
    mov [win_resize_off], eax
    jmp .win_attr_lp
.wa_onkeydown:
    attr_is ha_onkeydown
    jz .wa_onfocus
    mov [win_keydown_ptr], r8
    mov [win_keydown_len], r9
    mov eax, [hp_val_src_off]
    mov [win_keydown_off], eax
    jmp .win_attr_lp
.wa_onfocus:
    attr_is ha_onfocus
    jz .wa_onblur
    mov [win_focus_ptr], r8
    mov [win_focus_len], r9
    mov eax, [hp_val_src_off]
    mov [win_focus_off], eax
    jmp .win_attr_lp
.wa_onblur:
    attr_is ha_onblur
    jz .wa_ondrop
    mov [win_blur_ptr], r8
    mov [win_blur_len], r9
    mov eax, [hp_val_src_off]
    mov [win_blur_off], eax
    jmp .win_attr_lp
.wa_ondrop:
    attr_is ha_ondrop
    jz .wa_resizable
    mov [win_drop_ptr], r8
    mov [win_drop_len], r9
    mov eax, [hp_val_src_off]
    mov [win_drop_off], eax
    jmp .win_attr_lp
.wa_resizable:
    attr_is ha_resizable
    jnz .wa_set_res
    attr_is ha_resizeable
    jz .wa_fixed
.wa_set_res:
    cmp r9, 1
    jne .wr_chk_f
    cmp byte [r8], '0'
    je .wr_off
.wr_chk_f:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ha_false]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wr_off
    mov dword [win_resizable], 1
    jmp .win_attr_lp
.wr_off:
    mov dword [win_resizable], 0
    jmp .win_attr_lp
.wa_fixed:
    attr_is ha_fixed
    jz .wa_icon
    cmp r9, 1
    jne .wf_chk_f
    cmp byte [r8], '0'
    je .wf_on
.wf_chk_f:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ha_false]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wf_on
    mov dword [win_resizable], 0
    jmp .win_attr_lp
.wf_on:
    mov dword [win_resizable], 1
    jmp .win_attr_lp
.wa_icon:
    attr_is ha_icon
    jz .wa_app
    push rsi
    mov rsi, r8
    mov rcx, r9
    mov edx, [hp_val_src_off]
    call load_icon_file
    pop rsi
    jmp .win_attr_lp
.wa_app:
    attr_is ha_app
    jnz .wa_set_app
    attr_is ha_name
    jz .wa_ver
.wa_set_app:
    push rsi
    push rdi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [app_name_buf]
    call copy_meta_bytes
    pop rdi
    pop rsi
    mov dword [has_app_name], 1
    jmp .win_attr_lp
.wa_ver:
    attr_is ha_version
    jnz .wa_set_ver
    attr_is ha_ver
    jz .wa_author
.wa_set_ver:
    push rsi
    push rdi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [app_ver_buf]
    call copy_meta_bytes
    pop rdi
    pop rsi
    jmp .win_attr_lp
.wa_author:
    attr_is ha_author
    jnz .wa_set_author
    attr_is ha_company
    jz .wa_desc
.wa_set_author:
    push rsi
    push rdi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [app_author_buf]
    call copy_meta_bytes
    pop rdi
    pop rsi
    jmp .win_attr_lp
.wa_desc:
    attr_is ha_description
    jnz .wa_set_desc
    attr_is ha_desc
    jz .wa_uac
.wa_set_desc:
    push rsi
    push rdi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [app_desc_buf]
    call copy_meta_bytes
    pop rdi
    pop rsi
    mov dword [has_app_desc], 1
    jmp .win_attr_lp
.wa_uac:
    attr_is ha_uac
    jz .wa_theme
    mov eax, [hp_val_src_off]
    mov [uac_src_off], eax
    push rsi
    mov rsi, r8
    mov rcx, r9
    call parse_uac_level_str
    pop rsi
    jmp .win_attr_lp
.wa_theme:
    attr_is ha_theme
    jz .wa_unknown
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ha_dark]
    call html_ieq
    pop rsi
    test eax, eax
    jz .win_attr_lp
    mov dword [win_dark_mode], 1
    jmp .win_attr_lp
.win_bool_attr:
    attr_is ha_fixed
    jz .wba_res
    mov dword [win_resizable], 0
    jmp .win_attr_lp
.wba_res:
    attr_is ha_resizable
    jnz .wba_set_res
    attr_is ha_resizeable
    jz .wba_dark
.wba_set_res:
    mov dword [win_resizable], 1
    jmp .win_attr_lp
.wba_dark:
    attr_is ha_dark
    jz .wa_unknown
    mov dword [win_dark_mode], 1
    jmp .win_attr_lp
.wa_unknown:
    call html_emit_unknown_attr
    jmp .win_attr_lp
.win_skip_bad:
    inc rsi
    jmp .win_attr_lp
.win_self_close:
    call html_skip_tag_end
    jmp .doc_loop
.win_body_start:
    inc rsi                     ; skip '>'
    mov dword [hp_auto_x], 16
    mov dword [hp_auto_y], 16
    mov dword [hp_row_mode], 0
    mov dword [hp_row_max_h], 0

; --- Parse child tags inside <window> ... </window> ---
.win_child_lp:
    call html_skip_ws
    cmp rsi, r12
    jae .win_unclosed
    cmp byte [rsi], '<'
    jne .wc_skip_ch
    inc rsi
    cmp rsi, r12
    jae .win_unclosed
    ; Closing tag?
    cmp byte [rsi], '/'
    jne .wc_open_tag
    inc rsi
    call html_read_ident
    ; Check </row> or </hstack> (finish horizontal row!)
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_row]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_end_row
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_hstack]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_end_row
    ; Check </radiogroup>
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_radiogroup]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_end_radiogroup
    ; Check </tab> (when inside <tabs> panel)
    cmp dword [hp_cur_tabs_idx], 0
    jl .wc_chk_end_sc
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_tab]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_end_tab_panel
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_tabs]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_end_tabs_container
.wc_chk_end_sc:
    ; Check </scrollview>, </div> (if scrollview), </pane>, </splitter>, </split>
    cmp dword [hp_cur_parent_ctrl], 0
    jl .wc_chk_end_dlg
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_pane]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_end_pane
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_scrollview]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_end_scrollview
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_div]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_end_scrollview
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_panel]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_end_scrollview
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_card]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_end_scrollview
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_splitter]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_end_splitter
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_split]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_end_splitter
.wc_chk_end_dlg:
    ; Check if </dialog> when inside <dialog>
    cmp dword [cur_dlg_owner], 0
    je .wc_chk_end_win
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_dialog]
    call html_ieq
    pop rsi
    test eax, eax
    jz .wc_chk_end_win
    call html_skip_tag_end
    mov dword [cur_dlg_owner], 0
    pop qword [hp_has_statusbar]
    pop qword [hp_win_has_h]
    pop qword [hp_row_max_h]
    pop qword [hp_row_mode]
    pop qword [hp_auto_y]
    pop qword [hp_auto_x]
    pop qword [win_h]
    pop qword [win_w]
    jmp .doc_loop

.wc_chk_end_win:
    ; Check if </window>
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_window]
    call html_ieq
    pop rsi
    push rax
    call html_skip_tag_end
    pop rax
    test eax, eax
    jz .win_child_lp
    ; Auto-fit window height if user omitted height=... on <window>!
    cmp dword [hp_win_has_h], 0
    jne .doc_loop
    cmp dword [hp_row_mode], 0
    je .wf_no_row
    mov eax, [hp_row_max_h]
    add eax, 8
    add [hp_auto_y], eax
.wf_no_row:
    mov eax, [hp_auto_y]
    add eax, 16
    cmp dword [hp_has_statusbar], 0
    je .wf_no_sb
    add eax, 26
.wf_no_sb:
    cmp eax, 120
    jge .wf_h_ok
    mov eax, 120
.wf_h_ok:
    mov [win_h], eax
    jmp .doc_loop               ; done with </window>!

.wc_end_row:
    call html_skip_tag_end
    cmp dword [hp_row_mode], 0
    je .win_child_lp
    mov eax, [hp_row_max_h]
    add eax, 8
    add [hp_auto_y], eax
    mov dword [hp_auto_x], 16
    mov dword [hp_row_mode], 0
    mov dword [hp_row_max_h], 0
    jmp .win_child_lp

.wc_end_radiogroup:
    call html_skip_tag_end
    mov dword [hp_in_radiogroup], 0
    mov dword [hp_radio_first], 0
    jmp .win_child_lp

.wc_end_tab_panel:
    call html_skip_tag_end
    mov dword [hp_cur_tab_page], -1
    mov dword [hp_row_mode], 0
    mov dword [hp_row_max_h], 0
    jmp .win_child_lp

.wc_end_tabs_container:
    call html_skip_tag_end
    mov dword [hp_cur_tabs_idx], -1
    mov dword [hp_cur_tab_page], -1
    mov eax, [hp_saved_tab_x]
    mov [hp_auto_x], eax
    mov eax, [hp_saved_tab_y]
    mov [hp_auto_y], eax
    mov eax, [hp_saved_tab_row]
    mov [hp_row_mode], eax
    mov eax, [hp_saved_tab_rowh]
    mov [hp_row_max_h], eax
    jmp .win_child_lp

.wc_end_pane:
    call html_skip_tag_end
    inc dword [hp_cur_pane_side]
    jmp .win_child_lp

.wc_end_scrollview:
    call html_skip_tag_end
    movsxd rbx, dword [hp_cur_parent_ctrl]
    imul rbx, rbx, CTRL_SIZE
    add rbx, [ctrl_table]
    cmp dword [rbx + CTRL.kind], CTRL_SCROLLVIEW
    je .wesc_ok
    cmp dword [rbx + CTRL.kind], CTRL_PANEL
    jne .win_child_lp
.wesc_ok:
    mov eax, [hp_auto_y]
    cmp dword [hp_row_mode], 0
    je .wesc_nr
    add eax, [hp_row_max_h]
    add eax, 8
.wesc_nr:
    add eax, 12
    mov [rbx + CTRL.extra_val], eax
    mov dword [hp_cur_parent_ctrl], -1
    mov eax, [hp_saved_sc_x]
    mov [hp_auto_x], eax
    mov eax, [hp_saved_sc_y]
    mov [hp_auto_y], eax
    mov eax, [hp_saved_sc_row]
    mov [hp_row_mode], eax
    mov eax, [hp_saved_sc_rowh]
    mov [hp_row_max_h], eax
    mov eax, [hp_saved_sc_winw]
    mov [win_w], eax
    jmp .win_child_lp

.wc_end_splitter:
    call html_skip_tag_end
    mov dword [hp_cur_parent_ctrl], -1
    mov dword [hp_cur_pane_side], -1
    mov eax, [hp_saved_sc_x]
    mov [hp_auto_x], eax
    mov eax, [hp_saved_sc_y]
    mov [hp_auto_y], eax
    mov eax, [hp_saved_sc_row]
    mov [hp_row_mode], eax
    mov eax, [hp_saved_sc_rowh]
    mov [hp_row_max_h], eax
    mov eax, [hp_saved_sc_winw]
    mov [win_w], eax
    jmp .win_child_lp

; --- <dialog id="..." title="..." width=... height=...> ... </dialog> ---
.tag_dialog:
    mov r14, [dlg_count]
    cmp r14, DLG_CAP
    jae .skip_top_tag
    imul rbx, r14, DLG_SIZE
    add rbx, [dlg_table]
    mov qword [rbx + DLG.name_ptr], 0
    mov qword [rbx + DLG.name_len], 0
    mov rax, [off_s_app]
    mov [rbx + DLG.title_off], rax
    mov dword [rbx + DLG.w], 360
    mov dword [rbx + DLG.h], 220
    mov [rbx + DLG.index], r14d
    mov rax, r8
    sub rax, [src_buf]
    mov [rbx + DLG.src_off], eax
    inc qword [dlg_count]

.da_dlg_lp:
    call html_skip_ws
    cmp rsi, r12
    jae .done
    cmp byte [rsi], '>'
    je .da_dlg_body
    cmp byte [rsi], '/'
    je .da_dlg_self
    call html_read_ident
    test r9, r9
    jz .da_dlg_s1
    mov [hp_attr_ptr], r8
    mov [hp_attr_len], r9
    call html_skip_ws
    cmp rsi, r12
    jae .done
    cmp byte [rsi], '='
    jne .da_dlg_lp
    inc rsi
    call html_read_attr_val
    attr_is ha_id
    jnz .dd_id
    attr_is ha_title
    jnz .dd_title
    attr_is ha_w
    jnz .dd_w
    attr_is ha_width
    jnz .dd_w
    attr_is ha_h
    jnz .dd_h
    attr_is ha_height
    jnz .dd_h
    call html_emit_unknown_attr
    jmp .da_dlg_lp
.dd_id:
    mov [rbx + DLG.name_ptr], r8
    mov [rbx + DLG.name_len], r9
    jmp .da_dlg_lp
.dd_title:
    push rsi
    mov rsi, r8
    mov rcx, r9
    call rdata_add_cstr
    pop rsi
    mov [rbx + DLG.title_off], rax
    jmp .da_dlg_lp
.dd_w:
    call html_parse_int_checked
    mov [rbx + DLG.w], eax
    jmp .da_dlg_lp
.dd_h:
    call html_parse_int_checked
    mov [rbx + DLG.h], eax
    jmp .da_dlg_lp
.da_dlg_s1:
    inc rsi
    jmp .da_dlg_lp
.da_dlg_self:
    call html_skip_tag_end
    jmp .doc_loop
.da_dlg_body:
    inc rsi
    ; Save main window layout state on stack, set dialog layout state, reuse .win_child_lp!
    push qword [win_w]
    push qword [win_h]
    push qword [hp_auto_x]
    push qword [hp_auto_y]
    push qword [hp_row_mode]
    push qword [hp_row_max_h]
    push qword [hp_win_has_h]
    push qword [hp_has_statusbar]
    mov eax, [rbx + DLG.w]
    mov [win_w], eax
    mov eax, [rbx + DLG.h]
    mov [win_h], eax
    mov dword [hp_auto_x], 16
    mov dword [hp_auto_y], 16
    mov dword [hp_row_mode], 0
    mov dword [hp_row_max_h], 0
    mov dword [hp_win_has_h], 1
    mov dword [hp_has_statusbar], 0
    lea eax, [r14d + 1]
    mov [cur_dlg_owner], eax
    jmp .win_child_lp

.win_unclosed:
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0205]
    mov [diag_req_code], rax
    lea rax, [em_unclosed]
    mov [diag_req_msg], rax
    lea rax, [ht_window]
    mov [diag_req_subj_ptr], rax
    mov qword [diag_req_subj_len], 6
    mov eax, [hp_win_open_off]
    mov [diag_req_off], eax
    mov dword [diag_req_span], 6
    lea rax, [el_unclosed]
    mov [diag_req_label], rax
    lea rax, [eh_unclosed]
    mov [diag_req_help], rax
    call diag_emit
    jmp .done

.wc_skip_ch:
    inc rsi
    jmp .win_child_lp

.wc_open_tag:
    call html_read_ident        ; r8=tag_ptr, r9=tag_len
    mov [hp_tag_ptr], r8
    mov [hp_tag_len], r9

    ; Check <row> / <hstack> (horizontal auto-layout container)
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_row]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_start_row
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_hstack]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_start_row

    ; Check <col> / <vstack> / <div> / <section> / <form> / <main> / <header> / <footer>
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_col]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_start_col
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_vstack]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_start_col
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_div]
    call html_ieq
    pop rsi
    test eax, eax
    jz .wc_not_div
    call html_peek_div_scrollable
    test eax, eax
    jz .wc_start_col
    mov dword [hp_is_heading], 0
    mov eax, CTRL_SCROLLVIEW
    jmp .parse_html_ctrl
.wc_not_div:
    ; Check <radiogroup>
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_radiogroup]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_start_radiogroup
    ; Check <pane> inside <splitter>
    cmp dword [hp_cur_parent_ctrl], 0
    jl .wc_chk_tab_child
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_pane]
    call html_ieq
    pop rsi
    test eax, eax
    jz .wc_chk_tab_child
    call html_skip_tag_end
    jmp .win_child_lp
.wc_chk_tab_child:
    ; Check <tab title="..."> inside <tabs>
    cmp dword [hp_cur_tabs_idx], 0
    jl .wc_chk_sec
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_tab]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_start_tab_panel
.wc_chk_sec:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_section]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_start_col
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_form]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_start_col
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_main]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_start_col
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_header]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_start_col
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_footer]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_start_col

    ; Check <br> (vertical spacer / row break)
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_br]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .wc_br

    ; Check <menu>
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_menu]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .parse_html_menu

    ; Check <contextmenu>
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_contextmenu]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .parse_html_ctxmenu

    ; Check <timer>
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_timer]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .parse_html_timer

    ; Check <script> nested inside <window>
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_script]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .parse_nested_script

    ; Lookup one of the 24 UI control tags!
    call html_lookup_ctrl_tag
    cmp eax, -1
    jne .parse_html_ctrl

    ; E0201: Unknown HTML tag with Levenshtein "Did you mean?" & skip tag cleanly!
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0201]
    mov [diag_req_code], rax
    lea rax, [em_html_tag]
    mov [diag_req_msg], rax
    mov rax, [hp_tag_ptr]
    mov [diag_req_subj_ptr], rax
    mov rax, [hp_tag_len]
    mov [diag_req_subj_len], rax
    mov rax, [hp_tag_ptr]
    sub rax, [src_buf]
    mov [diag_req_off], eax
    mov eax, dword [hp_tag_len]
    mov [diag_req_span], eax
    lea rax, [el_html_tag]
    mov [diag_req_label], rax
    lea rax, [en_html_tag]
    mov [diag_req_note], rax
    push rsi
    mov rsi, [hp_tag_ptr]
    mov rcx, [hp_tag_len]
    call suggest_html_tag
    pop rsi
    call diag_emit
    call html_skip_tag_end
    jmp .win_child_lp

; --- Auto-layout containers: <row>/<hstack> and <col>/<vstack> ---
.wc_start_row:
    call html_skip_tag_end
    mov dword [hp_row_mode], 1
    mov dword [hp_row_max_h], 0
    mov dword [hp_auto_x], 16
    jmp .win_child_lp

.wc_start_col:
    call html_skip_tag_end
    cmp dword [hp_row_mode], 0
    je .wsc_ok
    mov eax, [hp_row_max_h]
    add eax, 8
    add [hp_auto_y], eax
    mov dword [hp_row_mode], 0
    mov dword [hp_row_max_h], 0
.wsc_ok:
    mov dword [hp_auto_x], 16
    jmp .win_child_lp

.wc_start_radiogroup:
    call html_skip_tag_end
    mov dword [hp_in_radiogroup], 1
    mov dword [hp_radio_first], 1
    jmp .win_child_lp

.wc_start_tab_panel:
    ; Parse <tab title="General"> inside active <tabs> container (hp_cur_tabs_idx)
    mov qword [hp_val_ptr], 0
    mov qword [hp_val_len], 0
.tp_attr_lp:
    call html_skip_ws
    cmp rsi, r12
    jae .win_child_lp
    cmp byte [rsi], '>'
    je .tp_gt
    cmp byte [rsi], '/'
    je .tp_self
    call html_read_ident
    test r9, r9
    jz .tp_s1
    mov [hp_attr_ptr], r8
    mov [hp_attr_len], r9
    call html_skip_ws
    cmp byte [rsi], '='
    jne .tp_attr_lp
    inc rsi
    call html_read_attr_val
    attr_is ha_title
    jnz .tp_t
    attr_is ha_text
    jnz .tp_t
    attr_is ha_label
    jz .tp_attr_lp
.tp_t:
    mov [hp_val_ptr], r8
    mov [hp_val_len], r9
    jmp .tp_attr_lp
.tp_s1:
    inc rsi
    jmp .tp_attr_lp
.tp_self:
    call html_skip_tag_end
    mov r14d, 1
    jmp .tp_reg
.tp_gt:
    inc rsi
    xor r14d, r14d
.tp_reg:
    movsxd rbx, dword [hp_cur_tabs_idx]
    imul rbx, rbx, CTRL_SIZE
    add rbx, [ctrl_table]
    mov rax, [off_s_empty]
    cmp qword [hp_val_ptr], 0
    je .tp_add_opt
    push rsi
    mov rsi, [hp_val_ptr]
    mov rcx, [hp_val_len]
    call rdata_add_cstr
    pop rsi
.tp_add_opt:
    mov ecx, INIT_OPTION
    mov edx, [rbx + CTRL.index]
    mov r8d, CTRL_TAB
    mov r9, rax
    xor r10, r10
    call html_add_initop
    mov eax, [rbx + CTRL.extra_val2]
    inc dword [rbx + CTRL.extra_val2]
    test r14d, r14d
    jnz .win_child_lp
    mov [hp_cur_tab_page], eax
    mov dword [has_tab_panels], 1
    ; Position child auto-layout cleanly inside <tabs> rectangle
    mov eax, [rbx + CTRL.x]
    add eax, 12
    mov [hp_auto_x], eax
    mov eax, [rbx + CTRL.y]
    add eax, 32
    mov [hp_auto_y], eax
    mov dword [hp_row_mode], 0
    mov dword [hp_row_max_h], 0
    jmp .win_child_lp

.wc_br:
    call html_skip_tag_end
    cmp dword [hp_row_mode], 0
    je .wbr_gap
    mov eax, [hp_row_max_h]
    add eax, 8
    add [hp_auto_y], eax
    mov dword [hp_row_mode], 0
    mov dword [hp_row_max_h], 0
    mov dword [hp_auto_x], 16
    jmp .win_child_lp
.wbr_gap:
    add dword [hp_auto_y], 10
    jmp .win_child_lp

; --- Nested <script> inside <window> ---
.parse_nested_script:
    call html_skip_tag_end
    test eax, eax
    jnz .win_child_lp
    mov r14, rsi
.ns_scan:
    cmp rsi, r12
    jae .ns_eof
    cmp byte [rsi], 10
    jne .ns_chk
    inc r13d
.ns_chk:
    cmp byte [rsi], '<'
    jne .ns_adv
    lea rdx, [rsi + 8]
    cmp rdx, r12
    jae .ns_adv
    cmp byte [rsi + 1], '/'
    jne .ns_adv
    push rsi
    lea rsi, [rsi + 2]
    mov rcx, 6
    lea rdi, [ht_script]
    call html_ieq
    pop rsi
    test eax, eax
    jz .ns_adv
    mov r15, rsi
    add rsi, 8
    call html_skip_tag_end
    jmp .ns_save
.ns_adv:
    inc rsi
    jmp .ns_scan
.ns_eof:
    mov r15, rsi
.ns_save:
    mov rdx, r14
    sub rdx, [src_buf]
    call scan_script_imports
    mov rax, [script_count]
    cmp rax, SCRIPT_CAP - 1
    jae .win_child_lp
    imul rax, rax, SLICE_SIZE
    add rax, [script_table]
    mov [rax + SLICE.ptr], r14
    mov rdx, r15
    sub rdx, r14
    mov [rax + SLICE.len], rdx
    mov rdx, r14
    sub rdx, [src_buf]
    mov [rax + SLICE.src_off], edx
    mov qword [rax + SLICE.ns_ptr], 0
    mov qword [rax + SLICE.ns_len], 0
    mov qword [rax + SLICE.file_buf], 0
    mov qword [rax + SLICE.file_len], 0
    mov qword [rax + SLICE.file_path], 0
    inc qword [script_count]
    jmp .win_child_lp

; --- <menu title="&File"> <item ... /> <hr /> </menu> ---
.parse_html_menu:
    mov rbx, [menu_count]
    cmp rbx, MENU_CAP - 1
    jae .win_child_lp
    imul rbx, rbx, MENU_SIZE
    add rbx, [menu_table]
    mov rax, [off_s_empty]
    mov [rbx + MENU.title_off], rax
    mov eax, dword [mitem_count]
    mov [rbx + MENU.first_item], eax
    mov dword [rbx + MENU.item_count], 0
    inc qword [menu_count]

.ma_lp:
    call html_skip_ws
    cmp rsi, r12
    jae .done
    cmp byte [rsi], '>'
    je .m_body
    cmp byte [rsi], '/'
    je .m_self
    call html_read_ident
    test r9, r9
    jz .m_skip1
    mov [hp_attr_ptr], r8
    mov [hp_attr_len], r9
    call html_skip_ws
    cmp byte [rsi], '='
    jne .ma_lp
    inc rsi
    call html_read_attr_val
    attr_is ha_title
    jnz .ma_set_t
    attr_is ha_text
    jnz .ma_set_t
    attr_is ha_label
    jnz .ma_set_t
    call html_emit_unknown_attr
    jmp .ma_lp
.ma_set_t:
    push rsi
    mov rsi, r8
    mov rcx, r9
    call rdata_add_cstr
    pop rsi
    mov [rbx + MENU.title_off], rax
    jmp .ma_lp
.m_skip1:
    inc rsi
    jmp .ma_lp
.m_self:
    call html_skip_tag_end
    jmp .win_child_lp
.m_body:
    inc rsi                     ; skip '>'
.m_child_lp:
    call html_skip_ws
    cmp rsi, r12
    jae .done
    cmp byte [rsi], '<'
    jne .mc_skip1
    inc rsi
    cmp byte [rsi], '/'
    jne .mc_open
    inc rsi
    call html_read_ident
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_menu]
    call html_ieq
    pop rsi
    push rax
    call html_skip_tag_end
    pop rax
    test eax, eax
    jnz .win_child_lp           ; </menu>
    jmp .m_child_lp
.mc_skip1:
    inc rsi
    jmp .m_child_lp
.mc_open:
    call html_read_ident
    ; <hr> or <sep> or <divider>
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_hr]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .mi_sep
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_sep]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .mi_sep
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_divider]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .mi_sep

    ; <item title="..." onclick="..." /> or <item onclick="...">Title</item>
    mov r14, [mitem_count]
    cmp r14, MITEM_CAP - 1
    jae .mi_skip_rest
    imul r14, r14, MITEM_SIZE
    add r14, [mitem_table]
    mov rax, [off_s_empty]
    mov [r14 + MITEM.title_off], rax
    mov eax, dword [mitem_count]
    add eax, 2000
    mov [r14 + MITEM.id], eax
    mov dword [r14 + MITEM.is_sep], 0
    mov dword [r14 + MITEM.has_handler], 0
    mov qword [r14 + MITEM.ev_ptr], 0
    mov qword [r14 + MITEM.ev_len], 0
    mov word [r14 + MITEM.accel_fvirt], 0
    mov word [r14 + MITEM.accel_key], 0
    mov qword [hp_sc_ptr], 0
    mov qword [hp_sc_len], 0
    mov qword [hp_title_ptr], 0
    mov qword [hp_title_len], 0
    inc qword [mitem_count]
    inc dword [rbx + MENU.item_count]

.mia_lp:
    call html_skip_ws
    cmp rsi, r12
    jae .done
    cmp byte [rsi], '>'
    je .mi_inner
    cmp byte [rsi], '/'
    je .mi_self
    call html_read_ident
    test r9, r9
    jz .mia_skip1
    mov [hp_attr_ptr], r8
    mov [hp_attr_len], r9
    call html_skip_ws
    cmp byte [rsi], '='
    jne .mia_lp
    inc rsi
    call html_read_attr_val
    attr_is ha_title
    jnz .mia_t
    attr_is ha_text
    jnz .mia_t
    attr_is ha_label
    jnz .mia_t
    attr_is ht_shortcut
    jnz .mia_sc
    attr_is ha_onclick
    jnz .mia_ev
    call html_emit_unknown_attr
    jmp .mia_lp
.mia_ev:
    mov [r14 + MITEM.ev_ptr], r8
    mov [r14 + MITEM.ev_len], r9
    mov eax, [hp_val_src_off]
    mov [r14 + MITEM.ev_src_off], eax
    jmp .mia_lp
.mia_sc:
    mov [hp_sc_ptr], r8
    mov [hp_sc_len], r9
    jmp .mia_lp
.mia_t:
    mov [hp_title_ptr], r8
    mov [hp_title_len], r9
    push rsi
    mov rsi, r8
    mov rcx, r9
    call rdata_add_cstr
    pop rsi
    mov [r14 + MITEM.title_off], rax
    jmp .mia_lp
.mia_skip1:
    inc rsi
    jmp .mia_lp
.mi_self:
    call html_skip_tag_end
    jmp .mi_fin
.mi_inner:
    inc rsi
    call html_read_inner_text
    test r9, r9
    jz .mi_fin
    mov [hp_title_ptr], r8
    mov [hp_title_len], r9
    push rsi
    mov rsi, r8
    mov rcx, r9
    call rdata_add_cstr
    pop rsi
    mov [r14 + MITEM.title_off], rax
.mi_fin:
    cmp qword [hp_sc_len], 0
    je .m_child_lp
    push rsi
    mov rsi, [hp_sc_ptr]
    mov rcx, [hp_sc_len]
    call parse_shortcut_str     ; ax = fVirt, dx = vk
    pop rsi
    test dx, dx
    jz .m_child_lp
    mov [r14 + MITEM.accel_fvirt], ax
    mov [r14 + MITEM.accel_key], dx
    inc dword [accel_count]
    ; Append "\t<shortcut>" to menu item title unless title already contains '\t'
    cmp qword [hp_title_len], 0
    je .m_child_lp
    push rsi
    mov rsi, [hp_title_ptr]
    mov rcx, [hp_title_len]
.mi_chk_tab:
    test rcx, rcx
    jz .mi_add_tab
    cmp byte [rsi], 9
    je .mi_has_tab
    inc rsi
    dec rcx
    jmp .mi_chk_tab
.mi_add_tab:
    mov r8, [str_pool_buf]
    add r8, [str_pool_len]
    mov rdi, r8
    mov rsi, [hp_title_ptr]
    mov rcx, [hp_title_len]
    rep movsb
    mov byte [rdi], 9
    inc rdi
    mov rsi, [hp_sc_ptr]
    mov rcx, [hp_sc_len]
    rep movsb
    mov r9, rdi
    sub r9, r8
    mov byte [rdi], 0
    lea rax, [r9 + 1]
    add [str_pool_len], rax
    mov rsi, r8
    mov rcx, r9
    call rdata_add_cstr
    mov [r14 + MITEM.title_off], rax
.mi_has_tab:
    pop rsi
    jmp .m_child_lp

.mi_sep:
    call html_skip_tag_end
    mov r14, [mitem_count]
    cmp r14, MITEM_CAP - 1
    jae .m_child_lp
    imul r14, r14, MITEM_SIZE
    add r14, [mitem_table]
    mov dword [r14 + MITEM.is_sep], 1
    mov dword [r14 + MITEM.has_handler], 0
    mov qword [r14 + MITEM.ev_ptr], 0
    mov qword [r14 + MITEM.ev_len], 0
    mov word [r14 + MITEM.accel_fvirt], 0
    mov word [r14 + MITEM.accel_key], 0
    inc qword [mitem_count]
    inc dword [rbx + MENU.item_count]
    jmp .m_child_lp

.mi_skip_rest:
    call html_skip_tag_end
    jmp .m_child_lp

; --- <contextmenu> <item title="..." onclick="..." /> <hr /> </contextmenu> ---
.parse_html_ctxmenu:
    mov eax, dword [mitem_count]
    mov [ctx_first_item], eax
    mov dword [ctx_item_count], 0
    call html_skip_tag_end
    test eax, eax
    jnz .win_child_lp
.cm_child_lp:
    call html_skip_ws
    cmp rsi, r12
    jae .done
    cmp byte [rsi], '<'
    jne .cmc_skip1
    inc rsi
    cmp byte [rsi], '/'
    jne .cmc_open
    inc rsi
    call html_read_ident
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_contextmenu]
    call html_ieq
    pop rsi
    push rax
    call html_skip_tag_end
    pop rax
    test eax, eax
    jnz .win_child_lp
    jmp .cm_child_lp
.cmc_skip1:
    inc rsi
    jmp .cm_child_lp
.cmc_open:
    call html_read_ident
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_hr]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .cmi_sep
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_sep]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .cmi_sep

    mov r14, [mitem_count]
    cmp r14, MITEM_CAP - 1
    jae .cmi_skip_rest
    imul r14, r14, MITEM_SIZE
    add r14, [mitem_table]
    mov rax, [off_s_empty]
    mov [r14 + MITEM.title_off], rax
    mov eax, dword [mitem_count]
    add eax, 2000
    mov [r14 + MITEM.id], eax
    mov dword [r14 + MITEM.is_sep], 0
    mov dword [r14 + MITEM.has_handler], 0
    mov qword [r14 + MITEM.ev_ptr], 0
    mov qword [r14 + MITEM.ev_len], 0
    mov word [r14 + MITEM.accel_fvirt], 0
    mov word [r14 + MITEM.accel_key], 0
    inc qword [mitem_count]
    inc dword [ctx_item_count]
.cmia_lp:
    call html_skip_ws
    cmp rsi, r12
    jae .done
    cmp byte [rsi], '>'
    je .cmi_inner
    cmp byte [rsi], '/'
    je .cmi_self
    call html_read_ident
    test r9, r9
    jz .cmia_s1
    mov [hp_attr_ptr], r8
    mov [hp_attr_len], r9
    call html_skip_ws
    cmp byte [rsi], '='
    jne .cmia_lp
    inc rsi
    call html_read_attr_val
    attr_is ha_title
    jnz .cmia_t
    attr_is ha_text
    jnz .cmia_t
    attr_is ha_label
    jnz .cmia_t
    attr_is ha_onclick
    jnz .cmia_ev
    call html_emit_unknown_attr
    jmp .cmia_lp
.cmia_ev:
    mov [r14 + MITEM.ev_ptr], r8
    mov [r14 + MITEM.ev_len], r9
    mov eax, [hp_val_src_off]
    mov [r14 + MITEM.ev_src_off], eax
    jmp .cmia_lp
.cmia_t:
    push rsi
    mov rsi, r8
    mov rcx, r9
    call rdata_add_cstr
    pop rsi
    mov [r14 + MITEM.title_off], rax
    jmp .cmia_lp
.cmia_s1:
    inc rsi
    jmp .cmia_lp
.cmi_self:
    call html_skip_tag_end
    jmp .cm_child_lp
.cmi_inner:
    inc rsi
    call html_read_inner_text
    test r9, r9
    jz .cm_child_lp
    push rsi
    mov rsi, r8
    mov rcx, r9
    call rdata_add_cstr
    pop rsi
    mov [r14 + MITEM.title_off], rax
    jmp .cm_child_lp
.cmi_sep:
    call html_skip_tag_end
    mov r14, [mitem_count]
    cmp r14, MITEM_CAP - 1
    jae .cm_child_lp
    imul r14, r14, MITEM_SIZE
    add r14, [mitem_table]
    mov dword [r14 + MITEM.is_sep], 1
    mov dword [r14 + MITEM.has_handler], 0
    mov qword [r14 + MITEM.ev_ptr], 0
    mov qword [r14 + MITEM.ev_len], 0
    mov word [r14 + MITEM.accel_fvirt], 0
    mov word [r14 + MITEM.accel_key], 0
    inc qword [mitem_count]
    inc dword [ctx_item_count]
    jmp .cm_child_lp
.cmi_skip_rest:
    call html_skip_tag_end
    jmp .cm_child_lp

; --- <timer ms=1000 ontick="tick()" /> ---
.parse_html_timer:
    mov rbx, [timer_count]
    cmp rbx, TIMER_CAP - 1
    jae .tmr_skip
    imul rbx, rbx, TMR_SIZE
    add rbx, [timer_table]
    mov eax, dword [timer_count]
    inc eax
    mov [rbx + TMR.id], eax
    mov dword [rbx + TMR.ms], 1000
    mov dword [rbx + TMR.has_handler], 0
    mov qword [rbx + TMR.ev_ptr], 0
    mov qword [rbx + TMR.ev_len], 0
    inc qword [timer_count]

.ta_lp:
    call html_skip_ws
    cmp rsi, r12
    jae .done
    cmp byte [rsi], '>'
    je .tmr_end
    cmp byte [rsi], '/'
    je .tmr_self
    call html_read_ident
    test r9, r9
    jz .ta_s1
    mov [hp_attr_ptr], r8
    mov [hp_attr_len], r9
    call html_skip_ws
    cmp byte [rsi], '='
    jne .ta_lp
    inc rsi
    call html_read_attr_val
    attr_is ha_ms
    jnz .ta_ms
    attr_is ha_interval
    jnz .ta_ms
    attr_is ha_ontick
    jnz .ta_ev
    attr_is ha_onclick
    jnz .ta_ev
    attr_is ha_onchange
    jnz .ta_ev
    call html_emit_unknown_attr
    jmp .ta_lp
.ta_ev:
    mov [rbx + TMR.ev_ptr], r8
    mov [rbx + TMR.ev_len], r9
    mov eax, [hp_val_src_off]
    mov [rbx + TMR.ev_src_off], eax
    jmp .ta_lp
.ta_ms:
    call html_parse_int_checked
    mov [rbx + TMR.ms], eax
    jmp .ta_lp
.ta_s1:
    inc rsi
    jmp .ta_lp
.tmr_self:
    call html_skip_tag_end
    jmp .win_child_lp
.tmr_end:
    inc rsi
    jmp .win_child_lp
.tmr_skip:
    call html_skip_tag_end
    jmp .win_child_lp

; --- Parse UI Control Tag (eax = initial CTRL_* kind 0..23) ---
.parse_html_ctrl:
    mov r14d, eax               ; kind
    mov rbx, [ctrl_count]
    cmp rbx, CTRL_CAP - 1
    jae .ctrl_ovf
    mov r15d, ebx               ; ctrl_idx
    imul rbx, rbx, CTRL_SIZE
    add rbx, [ctrl_table]
    inc qword [ctrl_count]

    ; Initialize defaults
    mov qword [rbx + CTRL.name_ptr], 0
    mov qword [rbx + CTRL.name_len], 0
    mov [rbx + CTRL.kind], r14d
    mov [rbx + CTRL.index], r15d
    lea eax, [r15d + 1000]
    mov [rbx + CTRL.id], eax
    mov rax, [hp_tag_ptr]
    sub rax, [src_buf]
    mov [rbx + CTRL.src_off], eax
    mov eax, dword [hp_tag_len]
    mov [rbx + CTRL.src_span], eax
    mov dword [rbx + CTRL.x], 16
    mov dword [rbx + CTRL.y], 16
    mov dword [rbx + CTRL.w], 180
    mov dword [rbx + CTRL.h], 26
    mov rax, [off_s_empty]
    mov [rbx + CTRL.text_off], rax
    mov dword [rbx + CTRL.has_handler], 0
    mov qword [rbx + CTRL.ev_ptr], 0
    mov qword [rbx + CTRL.ev_len], 0
    mov dword [rbx + CTRL.ev_src_off], 0
    mov qword [rbx + CTRL.ev2_ptr], 0
    mov qword [rbx + CTRL.ev2_len], 0
    mov dword [rbx + CTRL.ev2_src_off], 0
    mov dword [rbx + CTRL.ev2_handler_off], 0
    mov dword [rbx + CTRL.has_ev2], 0
    mov dword [rbx + CTRL.ev_is_input], 0
    mov dword [rbx + CTRL.anchor], 0
    mov eax, [cur_dlg_owner]
    mov [rbx + CTRL.owner_dlg], eax
    mov dword [rbx + CTRL.style_flags], 0
    mov dword [rbx + CTRL.fg_color], -1
    mov eax, [hp_cur_parent_ctrl]
    mov [rbx + CTRL.parent_ctrl], eax
    mov eax, [hp_cur_tabs_idx]
    mov [rbx + CTRL.tab_owner], eax
    mov eax, [hp_cur_tab_page]
    mov [rbx + CTRL.tab_page], eax
    mov dword [rbx + CTRL.extra_val], 0
    mov dword [rbx + CTRL.extra_val2], 0
    mov dword [rbx + CTRL.first_item], -1
    cmp dword [hp_cur_tabs_idx], 0
    jl .ci_no_tp
    cmp dword [hp_cur_tab_page], 0
    jl .ci_no_tp
    mov dword [has_tab_panels], 1
.ci_no_tp:
    cmp r14d, CTRL_RADIO
    jne .ci_no_rg
    cmp dword [hp_in_radiogroup], 0
    je .ci_no_rg
    cmp dword [hp_radio_first], 0
    je .ci_no_rg
    or dword [rbx + CTRL.style_flags], 8        ; WS_GROUP on first radio in <radiogroup>
    mov dword [hp_radio_first], 0
.ci_no_rg:

    ; Per-kind smart default sizes
    cmp r14d, CTRL_STATUS
    jne .def_spin
    mov dword [rbx + CTRL.x], 0
    mov dword [rbx + CTRL.y], 0
    mov dword [rbx + CTRL.w], 0
    mov dword [rbx + CTRL.h], 0
    jmp .def_done
.def_spin:
    cmp r14d, CTRL_SPIN
    jne .def_sep
    mov dword [rbx + CTRL.x], 0
    mov dword [rbx + CTRL.y], 0
    mov dword [rbx + CTRL.w], 0
    mov dword [rbx + CTRL.h], 0
    jmp .def_done
.def_sep:
    cmp r14d, CTRL_SEP
    jne .def_btn
    mov dword [rbx + CTRL.h], 2
    jmp .def_done
.def_btn:
    cmp r14d, CTRL_BTN
    jne .def_memo
    mov dword [rbx + CTRL.w], 110
    mov dword [rbx + CTRL.h], 30
    jmp .def_done
.def_memo:
    cmp r14d, CTRL_MEMO
    jne .def_gfx
    mov dword [rbx + CTRL.w], 280
    mov dword [rbx + CTRL.h], 140
    jmp .def_done
.def_gfx:
    cmp r14d, CTRL_IMG
    je .def_gfx_set
    cmp r14d, CTRL_CANVAS
    jne .def_ext
.def_gfx_set:
    mov dword [has_gfx_ctrls], 1
    mov dword [rbx + CTRL.w], 320
    mov dword [rbx + CTRL.h], 200
    jmp .def_done
.def_ext:
    cmp r14d, CTRL_RICHEDIT
    jne .def_tb
    mov dword [has_richedit], 1
    mov dword [rbx + CTRL.w], 320
    mov dword [rbx + CTRL.h], 160
    jmp .def_done
.def_tb:
    cmp r14d, CTRL_TOOLBAR
    jne .def_cl
    mov dword [has_toolbar], 1
    mov dword [rbx + CTRL.w], 440
    mov dword [rbx + CTRL.h], 30
    jmp .def_done
.def_cl:
    cmp r14d, CTRL_CMDLINK
    jne .def_sb
    mov dword [rbx + CTRL.w], 240
    mov dword [rbx + CTRL.h], 52
    jmp .def_done
.def_sb:
    cmp r14d, CTRL_SPLITBTN
    jne .def_sv
    mov dword [has_splitbtn], 1
    mov dword [rbx + CTRL.w], 140
    mov dword [rbx + CTRL.h], 30
    jmp .def_done
.def_sv:
    cmp r14d, CTRL_SCROLLVIEW
    jne .def_sp
    mov dword [has_ui_ext_cls], 1
    mov dword [rbx + CTRL.w], 320
    mov dword [rbx + CTRL.h], 180
    jmp .def_done
.def_sp:
    cmp r14d, CTRL_SPLITTER
    jne .def_panel
    mov dword [has_ui_ext_cls], 1
    mov dword [rbx + CTRL.w], 440
    mov dword [rbx + CTRL.h], 200
    mov dword [rbx + CTRL.extra_val2], -1
    jmp .def_done
.def_panel:
    cmp r14d, CTRL_PANEL
    jne .def_drop
    mov dword [has_panel_ctrls], 1
    mov dword [rbx + CTRL.w], 340
    mov dword [rbx + CTRL.h], 140
    jmp .def_done
.def_drop:
    cmp r14d, CTRL_DROPZONE
    jne .def_toggle
    mov dword [has_drop_ctrls], 1
    mov dword [rbx + CTRL.w], 320
    mov dword [rbx + CTRL.h], 84
    jmp .def_done
.def_toggle:
    cmp r14d, CTRL_TOGGLE
    jne .def_done
    mov dword [has_toggle_ctrls], 1
    mov dword [rbx + CTRL.w], 180
    mov dword [rbx + CTRL.h], 28
.def_done:

    ; Temporary state for deferred attributes & schema validation
    mov qword [hp_val_ptr], 0
    mov qword [hp_val_len], 0
    mov qword [hp_tip_ptr], 0
    mov qword [hp_tip_len], 0
    mov qword [hp_placeholder_ptr], 0
    mov qword [hp_placeholder_len], 0
    mov dword [hp_disabled], 0
    mov dword [hp_readonly], 0
    mov dword [hp_checked], 0
    mov dword [hp_shield], 0
    mov dword [hp_has_text], 0
    mov dword [hp_has_x], 0
    mov dword [hp_has_y], 0
    mov dword [hp_has_w], 0
    mov dword [hp_has_h], 0
    mov dword [hp_seen_attrs], 0
    mov dword [hp_tag_is_input], 0
    mov dword [hp_bold], 0
    mov dword [hp_font_size], 0
    mov dword [hp_fg_color], -1
    mov dword [hp_align], 0
    mov dword [hp_indeterminate], 0
    mov qword [hp_cols_ptr], 0
    mov qword [hp_cols_len], 0
    mov qword [hp_note_ptr], 0
    mov qword [hp_note_len], 0
    mov dword [hp_min_val], 0
    mov dword [hp_max_val], 100
    mov dword [hp_has_minmax], 0
    mov dword [hp_is_num_input], 0
    mov dword [hp_split_pos], 180
    mov dword [hp_scrollable], 0
    mov dword [hp_editable], 0
    mov dword [hp_multiple], 0
    mov dword [hp_checkboxes], 0
    mov dword [hp_is_time_picker], 0
    mov dword [hp_panel_bg], -1
    mov dword [hp_panel_border], 0
    mov qword [hp_parts_ptr], 0
    mov qword [hp_parts_len], 0
    mov dword [hp_visible_val], 1
    mov qword [hp_chk_bind_ptr], 0
    mov qword [hp_chk_bind_len], 0
    mov qword [hp_dis_bind_ptr], 0
    mov qword [hp_dis_bind_len], 0
    mov qword [hp_vis_bind_ptr], 0
    mov qword [hp_vis_bind_len], 0
    ; Apply HTML heading defaults (<h1>=18pt bold, <h2>=14pt bold, <h3>=12pt bold)
    mov eax, [hp_is_heading]
    cmp eax, 1
    jne .chk_hd2
    mov dword [hp_bold], 1
    mov dword [hp_font_size], 18
    mov dword [rbx + CTRL.h], 34
    jmp .chk_hd_done
.chk_hd2:
    cmp eax, 2
    jne .chk_hd3
    mov dword [hp_bold], 1
    mov dword [hp_font_size], 14
    mov dword [rbx + CTRL.h], 28
    jmp .chk_hd_done
.chk_hd3:
    cmp eax, 3
    jne .chk_hd_done
    mov dword [hp_bold], 1
    mov dword [hp_font_size], 12
    mov dword [rbx + CTRL.h], 24
.chk_hd_done:
    cmp r14d, CTRL_IN
    jne .ca_lp
    mov dword [hp_tag_is_input], 1

.ca_lp:
    call html_skip_ws
    cmp rsi, r12
    jae .ca_finalize
    cmp byte [rsi], '>'
    je .ca_gt
    cmp byte [rsi], '/'
    je .ca_self
    call html_read_ident
    test r9, r9
    jz .ca_s1
    mov [hp_attr_ptr], r8
    mov [hp_attr_len], r9
    call html_skip_ws
    cmp rsi, r12
    jae .ca_finalize
    cmp byte [rsi], '='
    jne .ca_bool_attr
    inc rsi
    call html_read_attr_val     ; r8=val_ptr, r9=val_len

    ; id="..." (check for duplicate control id -> E0204!)
    attr_is ha_id
    jz .ca_type
    mov ecx, ATTR_BIT_ID
    call html_mark_attr
    push rsi
    mov rsi, r8
    mov rcx, r9
    call find_ctrl
    pop rsi
    test rax, rax
    jz .id_unique
    ; E0204: Duplicate HTML control id!
    push rax
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rcx, [ec_E0204]
    mov [diag_req_code], rcx
    lea rcx, [em_dup_id]
    mov [diag_req_msg], rcx
    mov [diag_req_subj_ptr], r8
    mov [diag_req_subj_len], r9
    mov ecx, [hp_val_src_off]
    mov [diag_req_off], ecx
    mov [diag_req_span], r9d
    lea rcx, [el_dup_id]
    mov [diag_req_label], rcx
    pop rax
    mov ecx, [rax + CTRL.src_off]
    call offset_to_line
    mov [diag_req_note_line], eax
    lea rcx, [en_dup_id]
    mov [diag_req_note], rcx
    lea rcx, [eh_dup_id]
    mov [diag_req_help], rcx
    call diag_emit
.id_unique:
    mov [rbx + CTRL.name_ptr], r8
    mov [rbx + CTRL.name_len], r9
    jmp .ca_lp

    ; type="..." (ONLY valid on <input>!)
.ca_type:
    attr_is ha_type
    jz .ca_x
    mov ecx, ATTR_BIT_TYPE
    call html_mark_attr
    cmp dword [hp_tag_is_input], 0
    je .ca_lp                   ; deferred E0207 at .ca_finalize; do NOT mutate non-<input> kind!
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ha_text]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .ca_lp
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_password]
    call html_ieq
    pop rsi
    test eax, eax
    jz .ty_chk
    mov dword [rbx + CTRL.kind], CTRL_PASS
    jmp .ca_lp
.ty_chk:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_checkbox]
    call html_ieq
    pop rsi
    test eax, eax
    jz .ty_rad
    mov dword [rbx + CTRL.kind], CTRL_CHK
    jmp .ca_lp
.ty_rad:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_radio]
    call html_ieq
    pop rsi
    test eax, eax
    jz .ty_rng
    mov dword [rbx + CTRL.kind], CTRL_RADIO
    jmp .ca_lp
.ty_rng:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_range]
    call html_ieq
    pop rsi
    test eax, eax
    jz .ty_dt
    mov dword [rbx + CTRL.kind], CTRL_SLIDER
    jmp .ca_lp
.ty_dt:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_date]
    call html_ieq
    pop rsi
    test eax, eax
    jz .ty_btn
    mov dword [rbx + CTRL.kind], CTRL_DATE
    jmp .ca_lp
.ty_btn:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_button]
    call html_ieq
    pop rsi
    test eax, eax
    jz .ty_num
    mov dword [rbx + CTRL.kind], CTRL_BTN
    jmp .ca_lp
.ty_num:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ha_number]
    call html_ieq
    pop rsi
    test eax, eax
    jz .ty_time
    mov dword [hp_is_num_input], 1
    jmp .ca_lp
.ty_time:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_time]
    call html_ieq
    pop rsi
    test eax, eax
    jz .ty_bad
    mov dword [rbx + CTRL.kind], CTRL_DATE
    mov dword [hp_is_time_picker], 1
    jmp .ca_lp
.ty_bad:
    ; E0206: Unsupported <input type="...">
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0206]
    mov [diag_req_code], rax
    lea rax, [em_bad_type]
    mov [diag_req_msg], rax
    mov [diag_req_subj_ptr], r8
    mov [diag_req_subj_len], r9
    mov eax, [hp_val_src_off]
    mov [diag_req_off], eax
    mov [diag_req_span], r9d
    lea rax, [el_bad_type]
    mov [diag_req_label], rax
    lea rax, [en_bad_type]
    mov [diag_req_note], rax
    push rsi
    mov rsi, r8
    mov rcx, r9
    call suggest_input_type
    pop rsi
    call diag_emit
    jmp .ca_lp

.ca_x:
    attr_is ha_x
    jnz .set_x
    attr_is ha_left
    jz .ca_y
.set_x:
    mov ecx, ATTR_BIT_GEOM
    call html_mark_attr
    call html_parse_int_checked
    mov [rbx + CTRL.x], eax
    mov dword [hp_has_x], 1
    jmp .ca_lp

.ca_y:
    attr_is ha_y
    jnz .set_y
    attr_is ha_top
    jz .ca_w
.set_y:
    mov ecx, ATTR_BIT_GEOM
    call html_mark_attr
    call html_parse_int_checked
    mov [rbx + CTRL.y], eax
    mov dword [hp_has_y], 1
    jmp .ca_lp

.ca_w:
    attr_is ha_w
    jnz .set_w
    attr_is ha_width
    jz .ca_h
.set_w:
    mov ecx, ATTR_BIT_GEOM
    call html_mark_attr
    call html_parse_int_checked
    mov [rbx + CTRL.w], eax
    mov dword [hp_has_w], 1
    jmp .ca_lp

.ca_h:
    attr_is ha_h
    jnz .set_h
    attr_is ha_height
    jz .ca_text
.set_h:
    mov ecx, ATTR_BIT_GEOM
    call html_mark_attr
    call html_parse_int_checked
    mov [rbx + CTRL.h], eax
    mov dword [hp_has_h], 1
    jmp .ca_lp

.ca_text:
    attr_is ha_src
    jnz .set_src
    attr_is ha_text
    jnz .set_text
    attr_is ha_title
    jnz .set_text
    attr_is ha_label
    jz .ca_val
.set_text:
    mov ecx, ATTR_BIT_TEXT
    call html_mark_attr
    jmp .set_text_store
.set_src:
    mov ecx, ATTR_BIT_SRC
    call html_mark_attr
    mov dword [hp_has_text], 1
    push rsi
    mov rsi, r8
    mov rcx, r9
    mov edx, [hp_val_src_off]
    call embed_maybe_transform
    pop rsi
    mov [rbx + CTRL.text_off], rax
    jmp .ca_lp
.set_text_store:
    mov dword [hp_has_text], 1
    push rsi
    mov rsi, r8
    mov rcx, r9
    call html_has_mustache
    pop rsi
    test eax, eax
    jz .sts_static
    mov r10, r9                 ; tpl_len
    mov r9, r8                  ; tpl_ptr
    xor r8d, r8d                ; is_value = 0
    mov ecx, [rbx + CTRL.index]
    mov edx, [rbx + CTRL.kind]
    mov r11d, [hp_val_src_off]
    call html_add_bind
    jmp .ca_lp
.sts_static:
    cmp dword [rbx + CTRL.kind], CTRL_LINK
    je .set_link_txt
    push rsi
    mov rsi, r8
    mov rcx, r9
    call rdata_add_cstr
    pop rsi
    mov [rbx + CTRL.text_off], rax
    jmp .ca_lp
.set_link_txt:
    call html_add_link_rdata
    mov [rbx + CTRL.text_off], rax
    jmp .ca_lp

.ca_val:
    attr_is ha_value
    jz .ca_chk
    mov ecx, ATTR_BIT_VALUE
    call html_mark_attr
    mov [hp_val_ptr], r8
    mov [hp_val_len], r9
    jmp .ca_lp

.ca_chk:
    attr_is ha_checked
    jz .ca_tip
    mov ecx, ATTR_BIT_CHECKED
    call html_mark_attr
    ; Support reactive checked={{flag}}!
    push rsi
    mov rsi, r8
    mov rcx, r9
    call html_has_mustache
    pop rsi
    test eax, eax
    jz .chk_static
    mov [hp_chk_bind_ptr], r8
    mov [hp_chk_bind_len], r9
    mov eax, [hp_val_src_off]
    mov [hp_chk_bind_off], eax
    jmp .ca_lp
.chk_static:
    ; check if not "false" and not "0"
    cmp r9, 1
    jne .chk_t
    cmp byte [r8], '0'
    je .ca_lp
.chk_t:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ha_false]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .ca_lp
    mov dword [hp_checked], 1
    jmp .ca_lp

.ca_tip:
    attr_is ha_tip
    jnz .set_tip
    attr_is ha_tooltip
    jz .ca_ev
.set_tip:
    mov ecx, ATTR_BIT_TIP
    call html_mark_attr
    mov [hp_tip_ptr], r8
    mov [hp_tip_len], r9
    jmp .ca_lp

.ca_ev:
    attr_is ha_onclick
    jnz .set_ev_click
    attr_is ha_onchange
    jnz .set_ev_change
    attr_is ha_onselect
    jnz .set_ev_change
    attr_is ha_oninput
    jnz .set_ev_input
    attr_is ha_ondblclick
    jnz .set_ev2
    attr_is ha_anchor
    jnz .set_anchor
    attr_is ha_flex
    jnz .set_flex
    attr_is ha_placeholder
    jnz .set_placeholder
    attr_is ha_disabled
    jnz .set_disabled_val
    attr_is ha_readonly
    jnz .set_readonly_val
    attr_is ha_bold
    jnz .set_bold_val
    attr_is ha_size
    jnz .set_size_val
    attr_is ha_color
    jnz .set_color_val
    attr_is ha_align
    jnz .set_align_val
    attr_is ha_indeterminate
    jnz .set_indet_val
    attr_is ha_columns
    jnz .set_cols_val
    attr_is ha_note
    jnz .set_note_val
    attr_is ha_min
    jnz .set_min_val
    attr_is ha_max
    jnz .set_max_val
    attr_is ha_split
    jnz .set_split_val
    attr_is ha_scrollable
    jnz .set_scrollable_val
    attr_is ha_visible
    jnz .set_visible_val
    attr_is ha_editable
    jnz .set_editable_val
    attr_is ha_multiple
    jnz .set_multiple_val
    attr_is ha_checkboxes
    jnz .set_checkboxes_val
    attr_is ha_bg
    jnz .set_bg_val
    attr_is ha_border
    jnz .set_border_val
    attr_is ha_parts
    jnz .set_parts_val
    attr_is ha_ondrop
    jnz .set_ev_drop
    attr_is ha_mode
    jnz .set_mode_val
    attr_is ha_shield
    jz .ca_unknown
    mov ecx, ATTR_BIT_SHIELD
    call html_mark_attr
    cmp r9, 1
    jne .sh_chk_f
    cmp byte [r8], '0'
    je .ca_lp
.sh_chk_f:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ha_false]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .ca_lp
    mov dword [hp_shield], 1
    jmp .ca_lp
.set_anchor:
    mov ecx, ATTR_BIT_LAYOUT
    call html_mark_attr
    push rsi
    mov rsi, r8
    mov rcx, r9
    call parse_anchor_str
    pop rsi
    mov [rbx + CTRL.anchor], eax
    test eax, eax
    jz .ca_lp
    mov dword [has_anchors], 1
    jmp .ca_lp
.set_flex:
    mov ecx, ATTR_BIT_LAYOUT
    call html_mark_attr
    cmp r9, 1
    jne .fl_chk_f
    cmp byte [r8], '0'
    je .ca_lp
.fl_chk_f:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ha_false]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .ca_lp
    mov eax, ANCHOR_L or ANCHOR_T or ANCHOR_R
    mov edx, [rbx + CTRL.kind]
    cmp edx, CTRL_MEMO
    je .fl_fill
    cmp edx, CTRL_LIST
    je .fl_fill
    cmp edx, CTRL_LVIEW
    je .fl_fill
    cmp edx, CTRL_TREE
    je .fl_fill
    cmp edx, CTRL_TAB
    je .fl_fill
    cmp edx, CTRL_BOX
    jne .fl_set
.fl_fill:
    mov eax, ANCHOR_L or ANCHOR_T or ANCHOR_R or ANCHOR_B
.fl_set:
    mov [rbx + CTRL.anchor], eax
    mov dword [has_anchors], 1
    jmp .ca_lp
.set_ev_click:
    mov ecx, ATTR_BIT_ONCLICK
    call html_mark_attr
    jmp .set_ev
.set_ev_change:
    mov ecx, ATTR_BIT_ONCHANGE
    call html_mark_attr
    jmp .set_ev
.set_ev_input:
    mov ecx, ATTR_BIT_ONINPUT
    call html_mark_attr
    mov dword [rbx + CTRL.ev_is_input], 1
.set_ev:
    mov [rbx + CTRL.ev_ptr], r8
    mov [rbx + CTRL.ev_len], r9
    mov eax, [hp_val_src_off]
    mov [rbx + CTRL.ev_src_off], eax
    jmp .ca_lp
.set_ev2:
    mov ecx, ATTR_BIT_ONDBL
    call html_mark_attr
    mov [rbx + CTRL.ev2_ptr], r8
    mov [rbx + CTRL.ev2_len], r9
    mov eax, [hp_val_src_off]
    mov [rbx + CTRL.ev2_src_off], eax
    jmp .ca_lp

.set_placeholder:
    mov ecx, ATTR_BIT_PLACEHOLDER
    call html_mark_attr
    mov [hp_placeholder_ptr], r8
    mov [hp_placeholder_len], r9
    jmp .ca_lp

.set_disabled_val:
    mov ecx, ATTR_BIT_DISABLED
    call html_mark_attr
    push rsi
    mov rsi, r8
    mov rcx, r9
    call html_has_mustache
    pop rsi
    test eax, eax
    jz .sdv_static
    mov [hp_dis_bind_ptr], r8
    mov [hp_dis_bind_len], r9
    mov eax, [hp_val_src_off]
    mov [hp_dis_bind_off], eax
    jmp .ca_lp
.sdv_static:
    cmp r9, 1
    jne .sdv_chk_f
    cmp byte [r8], '0'
    je .ca_lp
.sdv_chk_f:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ha_false]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .ca_lp
    mov dword [hp_disabled], 1
    jmp .ca_lp

.set_readonly_val:
    mov ecx, ATTR_BIT_READONLY
    call html_mark_attr
    cmp r9, 1
    jne .srv_chk_f
    cmp byte [r8], '0'
    je .ca_lp
.srv_chk_f:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ha_false]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .ca_lp
    mov dword [hp_readonly], 1
    jmp .ca_lp

.set_bold_val:
    mov ecx, ATTR_BIT_STYLE
    call html_mark_attr
    cmp r9, 1
    jne .sbv_chk_f
    cmp byte [r8], '0'
    je .sbv_off
.sbv_chk_f:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ha_false]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .sbv_off
    mov dword [hp_bold], 1
    jmp .ca_lp
.sbv_off:
    mov dword [hp_bold], 0
    jmp .ca_lp

.set_size_val:
    mov ecx, ATTR_BIT_STYLE
    call html_mark_attr
    call html_parse_int_checked
    mov [hp_font_size], eax
    jmp .ca_lp

.set_color_val:
    mov ecx, ATTR_BIT_STYLE
    call html_mark_attr
    push rsi
    mov rsi, r8
    mov rcx, r9
    call html_parse_hex_color
    pop rsi
    mov [hp_fg_color], eax
    cmp eax, -1
    je .ca_lp
    mov dword [has_ctrl_colors], 1
    jmp .ca_lp

.set_align_val:
    mov ecx, ATTR_BIT_STYLE
    call html_mark_attr
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ha_center]
    call html_ieq
    pop rsi
    test eax, eax
    jz .sal_r
    mov dword [hp_align], 1
    jmp .ca_lp
.sal_r:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [anc_right]
    call html_ieq
    pop rsi
    test eax, eax
    jz .sal_l
    mov dword [hp_align], 2
    jmp .ca_lp
.sal_l:
    mov dword [hp_align], 0
    jmp .ca_lp

.set_indet_val:
    mov ecx, ATTR_BIT_INDET
    call html_mark_attr
    cmp r9, 1
    jne .siv_chk_f
    cmp byte [r8], '0'
    je .ca_lp
.siv_chk_f:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ha_false]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .ca_lp
    mov dword [hp_indeterminate], 1
    jmp .ca_lp

.set_cols_val:
    mov ecx, ATTR_BIT_COLS
    call html_mark_attr
    mov [hp_cols_ptr], r8
    mov [hp_cols_len], r9
    jmp .ca_lp

.set_note_val:
    mov ecx, ATTR_BIT_NOTE
    call html_mark_attr
    mov [hp_note_ptr], r8
    mov [hp_note_len], r9
    jmp .ca_lp

.set_min_val:
    mov ecx, ATTR_BIT_MINMAX
    call html_mark_attr
    call html_parse_int_checked
    mov [hp_min_val], eax
    mov dword [hp_has_minmax], 1
    jmp .ca_lp

.set_max_val:
    mov ecx, ATTR_BIT_MINMAX
    call html_mark_attr
    call html_parse_int_checked
    mov [hp_max_val], eax
    mov dword [hp_has_minmax], 1
    jmp .ca_lp

.set_split_val:
    mov ecx, ATTR_BIT_SPLIT
    call html_mark_attr
    call html_parse_int_checked
    mov [hp_split_pos], eax
    jmp .ca_lp

.set_scrollable_val:
    mov ecx, ATTR_BIT_SCROLLABLE
    call html_mark_attr
    mov dword [hp_scrollable], 1
    jmp .ca_lp

.set_visible_val:
    mov ecx, ATTR_BIT_VISIBLE
    call html_mark_attr
    push rsi
    mov rsi, r8
    mov rcx, r9
    call html_has_mustache
    pop rsi
    test eax, eax
    jz .svv_static
    mov [hp_vis_bind_ptr], r8
    mov [hp_vis_bind_len], r9
    mov eax, [hp_val_src_off]
    mov [hp_vis_bind_off], eax
    jmp .ca_lp
.svv_static:
    cmp r9, 1
    jne .svv_chk_f
    cmp byte [r8], '0'
    je .svv_off
.svv_chk_f:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ha_false]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .svv_off
    mov dword [hp_visible_val], 1
    jmp .ca_lp
.svv_off:
    mov dword [hp_visible_val], 0
    jmp .ca_lp

.set_editable_val:
    mov ecx, ATTR_BIT_EDITABLE
    call html_mark_attr
    cmp r9, 1
    jne .sed_f
    cmp byte [r8], '0'
    je .ca_lp
.sed_f:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ha_false]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .ca_lp
    mov dword [hp_editable], 1
    jmp .ca_lp

.set_multiple_val:
    mov ecx, ATTR_BIT_MULTIPLE
    call html_mark_attr
    cmp r9, 1
    jne .smu_f
    cmp byte [r8], '0'
    je .ca_lp
.smu_f:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ha_false]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .ca_lp
    mov dword [hp_multiple], 1
    jmp .ca_lp

.set_checkboxes_val:
    mov ecx, ATTR_BIT_CHECKBOXES
    call html_mark_attr
    cmp r9, 1
    jne .scb_f
    cmp byte [r8], '0'
    je .ca_lp
.scb_f:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ha_false]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .ca_lp
    mov dword [hp_checkboxes], 1
    jmp .ca_lp

.set_bg_val:
    mov ecx, ATTR_BIT_BG
    call html_mark_attr
    push rsi
    mov rsi, r8
    mov rcx, r9
    call html_parse_hex_color
    pop rsi
    mov [hp_panel_bg], eax
    jmp .ca_lp

.set_border_val:
    mov ecx, ATTR_BIT_BG
    call html_mark_attr
    cmp r9, 1
    jne .sbd_f
    cmp byte [r8], '0'
    je .ca_lp
.sbd_f:
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ha_false]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .ca_lp
    mov dword [hp_panel_border], 1
    jmp .ca_lp

.set_parts_val:
    mov ecx, ATTR_BIT_PARTS
    call html_mark_attr
    mov [hp_parts_ptr], r8
    mov [hp_parts_len], r9
    jmp .ca_lp

.set_ev_drop:
    mov ecx, ATTR_BIT_ONDROP
    call html_mark_attr
    jmp .set_ev

.set_mode_val:
    mov ecx, ATTR_BIT_MODE
    call html_mark_attr
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_time]
    call html_ieq
    pop rsi
    test eax, eax
    jz .ca_lp
    mov dword [hp_is_time_picker], 1
    jmp .ca_lp

.ca_unknown:
    call html_emit_unknown_attr
    jmp .ca_lp

.ca_bool_attr:
    attr_is ha_checked
    jz .cba_shield
    mov ecx, ATTR_BIT_CHECKED
    call html_mark_attr
    mov dword [hp_checked], 1
    jmp .ca_lp
.cba_shield:
    attr_is ha_shield
    jz .cba_disabled
    mov ecx, ATTR_BIT_SHIELD
    call html_mark_attr
    mov dword [hp_shield], 1
    jmp .ca_lp
.cba_disabled:
    attr_is ha_disabled
    jz .cba_readonly
    mov ecx, ATTR_BIT_DISABLED
    call html_mark_attr
    mov dword [hp_disabled], 1
    jmp .ca_lp
.cba_readonly:
    attr_is ha_readonly
    jz .cba_bold
    mov ecx, ATTR_BIT_READONLY
    call html_mark_attr
    mov dword [hp_readonly], 1
    jmp .ca_lp
.cba_bold:
    attr_is ha_bold
    jz .cba_indet
    mov ecx, ATTR_BIT_STYLE
    call html_mark_attr
    mov dword [hp_bold], 1
    jmp .ca_lp
.cba_indet:
    attr_is ha_indeterminate
    jz .cba_scroll
    mov ecx, ATTR_BIT_INDET
    call html_mark_attr
    mov dword [hp_indeterminate], 1
    jmp .ca_lp
.cba_scroll:
    attr_is ha_scrollable
    jz .cba_editable
    mov ecx, ATTR_BIT_SCROLLABLE
    call html_mark_attr
    mov dword [hp_scrollable], 1
    jmp .ca_lp
.cba_editable:
    attr_is ha_editable
    jz .cba_multiple
    mov ecx, ATTR_BIT_EDITABLE
    call html_mark_attr
    mov dword [hp_editable], 1
    jmp .ca_lp
.cba_multiple:
    attr_is ha_multiple
    jz .cba_checkboxes
    mov ecx, ATTR_BIT_MULTIPLE
    call html_mark_attr
    mov dword [hp_multiple], 1
    jmp .ca_lp
.cba_checkboxes:
    attr_is ha_checkboxes
    jz .cba_border
    mov ecx, ATTR_BIT_CHECKBOXES
    call html_mark_attr
    mov dword [hp_checkboxes], 1
    jmp .ca_lp
.cba_border:
    attr_is ha_border
    jz .ca_unknown
    mov ecx, ATTR_BIT_BG
    call html_mark_attr
    mov dword [hp_panel_border], 1
    jmp .ca_lp

.ca_s1:
    inc rsi
    jmp .ca_lp

.ca_self:
    call html_skip_tag_end
    mov r14d, 1                 ; self_closed = 1
    jmp .ca_finalize
.ca_gt:
    inc rsi
    xor r14d, r14d              ; self_closed = 0

.ca_finalize:
    ; Compile-time per-control attribute schema validation (E0207, Visser 2008 / WebDSL)
    mov ecx, [rbx + CTRL.kind]
    call html_validate_ctrl_attrs

    ; Optional HTML Auto-Layout: x, y, w, h are each individually optional!
    mov eax, [rbx + CTRL.kind]
    cmp eax, CTRL_STATUS
    jne .al_chk_spin
    mov dword [hp_has_statusbar], 1
    jmp .al_done
.al_chk_spin:
    cmp eax, CTRL_SPIN
    je .al_done
    ; If BOTH x and y were explicitly given, preserve exact manual positioning
    cmp dword [hp_has_x], 0
    je .al_place
    cmp dword [hp_has_y], 0
    jne .al_done
.al_place:
    cmp dword [hp_has_x], 0
    jne .al_chk_y
    mov ecx, [hp_auto_x]
    mov [rbx + CTRL.x], ecx
.al_chk_y:
    cmp dword [hp_has_y], 0
    jne .al_chk_h
    mov ecx, [hp_auto_y]
    mov [rbx + CTRL.y], ecx
.al_chk_h:

    ; Smart auto-height for taller widgets when h omitted
    cmp dword [hp_has_h], 0
    jne .al_chk_w
    cmp eax, CTRL_LIST
    je .al_h100
    cmp eax, CTRL_TREE
    je .al_h100
    cmp eax, CTRL_LVIEW
    je .al_h100
    cmp eax, CTRL_TAB
    je .al_h100
    cmp eax, CTRL_COMBO
    jne .al_chk_w
    mov dword [rbx + CTRL.h], 120
    jmp .al_chk_w
.al_h100:
    mov dword [rbx + CTRL.h], 100

.al_chk_w:
    ; Smart full-width in vertical stack mode when w omitted (except buttons/checkboxes/radios)
    cmp dword [hp_has_w], 0
    jne .al_advance
    cmp dword [hp_row_mode], 0
    jne .al_advance
    cmp eax, CTRL_BTN
    je .al_advance
    cmp eax, CTRL_CHK
    je .al_advance
    cmp eax, CTRL_RADIO
    je .al_advance
    mov ecx, [win_w]
    sub ecx, 32
    cmp ecx, 100
    jge .al_setw
    mov ecx, 100
.al_setw:
    mov [rbx + CTRL.w], ecx

.al_advance:
    ; Effective layout height (ComboBox visible bar is 28px even though dropdown h=120)
    mov ecx, [rbx + CTRL.h]
    cmp eax, CTRL_COMBO
    jne .al_eff_ok
    mov ecx, 28
.al_eff_ok:
    cmp dword [hp_row_mode], 0
    je .al_vstack
    ; Horizontal <row> advance
    mov edx, [rbx + CTRL.w]
    add edx, 8
    add [hp_auto_x], edx
    cmp ecx, [hp_row_max_h]
    jle .al_done
    mov [hp_row_max_h], ecx
    jmp .al_done
.al_vstack:
    add ecx, 8
    add [hp_auto_y], ecx
.al_done:
    ; If inside <splitter> container, auto-dock child into pane0 or pane1!
    cmp dword [hp_cur_parent_ctrl], 0
    jl .al_not_split_child
    movsxd rdx, dword [hp_cur_parent_ctrl]
    imul rdx, rdx, CTRL_SIZE
    add rdx, [ctrl_table]
    cmp dword [rdx + CTRL.kind], CTRL_SPLITTER
    jne .al_not_split_child
    cmp dword [hp_cur_pane_side], 0
    jne .al_sp_p1
    cmp dword [rdx + CTRL.extra_val2], -1
    jne .al_not_split_child
    mov eax, [rbx + CTRL.index]
    mov [rdx + CTRL.extra_val2], eax
    mov dword [rbx + CTRL.x], 0
    mov dword [rbx + CTRL.y], 0
    mov eax, [rdx + CTRL.extra_val]
    mov [rbx + CTRL.w], eax
    mov eax, [rdx + CTRL.h]
    mov [rbx + CTRL.h], eax
    jmp .al_not_split_child
.al_sp_p1:
    cmp dword [rdx + CTRL.first_item], -1
    jne .al_not_split_child
    mov eax, [rbx + CTRL.index]
    mov [rdx + CTRL.first_item], eax
    mov eax, [rdx + CTRL.extra_val]
    add eax, 6
    mov [rbx + CTRL.x], eax
    mov dword [rbx + CTRL.y], 0
    mov ecx, [rdx + CTRL.w]
    sub ecx, eax
    cmp ecx, 24
    jge .al_sp_w1ok
    mov ecx, 24
.al_sp_w1ok:
    mov [rbx + CTRL.w], ecx
    mov eax, [rdx + CTRL.h]
    mov [rbx + CTRL.h], eax
.al_not_split_child:
    ; Record split pos for CTRL_SPLITTER
    cmp dword [rbx + CTRL.kind], CTRL_SPLITTER
    jne .fin_tip_start
    mov eax, [hp_split_pos]
    mov [rbx + CTRL.extra_val], eax
.fin_tip_start:

    ; Apply deferred value/checked/tip attributes now that CTRL.kind is final!
    mov eax, [rbx + CTRL.kind]

    ; Tip attribute -> INIT_TIP
    cmp qword [hp_tip_ptr], 0
    je .fin_chk
    push rax
    push rsi
    mov rsi, [hp_tip_ptr]
    mov rcx, [hp_tip_len]
    call rdata_add_cstr
    pop rsi
    mov ecx, INIT_TIP
    mov edx, [rbx + CTRL.index]
    mov r8d, [rbx + CTRL.kind]
    mov r9, rax
    xor r10, r10
    call html_add_initop
    pop rax

.fin_chk:
    cmp dword [hp_shield], 0
    je .fin_chk2
    push rax
    mov ecx, INIT_SHIELD
    mov edx, [rbx + CTRL.index]
    mov r8d, [rbx + CTRL.kind]
    xor r9, r9
    mov r10, 1
    call html_add_initop
    pop rax
.fin_chk2:
    cmp dword [hp_checked], 0
    je .fin_ph
    push rax
    mov ecx, INIT_INT_VAL
    mov edx, [rbx + CTRL.index]
    mov r8d, [rbx + CTRL.kind]
    xor r9, r9
    mov r10, 1
    call html_add_initop
    pop rax

.fin_ph:
    cmp qword [hp_placeholder_ptr], 0
    je .fin_dis
    push rax
    push rsi
    mov rsi, [hp_placeholder_ptr]
    mov rcx, [hp_placeholder_len]
    call rdata_add_cstr
    pop rsi
    mov ecx, INIT_PLACEHOLDER
    mov edx, [rbx + CTRL.index]
    mov r8d, [rbx + CTRL.kind]
    mov r9, rax
    xor r10, r10
    call html_add_initop
    pop rax

.fin_dis:
    cmp dword [hp_disabled], 0
    je .fin_ro
    push rax
    mov ecx, INIT_DISABLED
    mov edx, [rbx + CTRL.index]
    mov r8d, [rbx + CTRL.kind]
    xor r9, r9
    mov r10, 1
    call html_add_initop
    pop rax

.fin_ro:
    cmp dword [hp_readonly], 0
    je .fin_ext_ops
    push rax
    mov ecx, INIT_READONLY
    mov edx, [rbx + CTRL.index]
    mov r8d, [rbx + CTRL.kind]
    xor r9, r9
    mov r10, 1
    call html_add_initop
    pop rax

.fin_ext_ops:
    ; Custom font (<h1>-<h3>, bold, size=...) -> INIT_FONT
    mov ecx, [hp_bold]
    or ecx, [hp_font_size]
    test ecx, ecx
    jz .fin_col_op
    mov eax, [hp_font_size]
    shl eax, 8
    or eax, [hp_bold]
    or [rbx + CTRL.style_flags], eax
    mov ecx, INIT_FONT
    mov edx, [rbx + CTRL.index]
    mov r8d, [rbx + CTRL.kind]
    xor r9, r9
    movsxd r10, eax
    call html_add_initop
.fin_col_op:
    ; Per-control color="#RRGGBB" -> INIT_COLOR
    cmp dword [hp_fg_color], -1
    je .fin_align_op
    mov eax, [hp_fg_color]
    mov [rbx + CTRL.fg_color], eax
    mov ecx, INIT_COLOR
    mov edx, [rbx + CTRL.index]
    mov r8d, [rbx + CTRL.kind]
    xor r9, r9
    mov r10d, eax
    call html_add_initop
.fin_align_op:
    ; Text alignment (center/right) -> INIT_STYLE_OR
    mov eax, [hp_align]
    test eax, eax
    jz .fin_rgrp_op
    mov ecx, INIT_STYLE_OR
    mov edx, [rbx + CTRL.index]
    mov r8d, [rbx + CTRL.kind]
    xor r9, r9
    mov r10d, eax
    call html_add_initop
.fin_rgrp_op:
    ; <radiogroup> first radio WS_GROUP (0x00020000) -> INIT_STYLE_OR
    test dword [rbx + CTRL.style_flags], 8
    jz .fin_indet_op
    mov ecx, INIT_STYLE_OR
    mov edx, [rbx + CTRL.index]
    mov r8d, [rbx + CTRL.kind]
    xor r9, r9
    mov r10d, 0x00020000
    call html_add_initop
.fin_indet_op:
    ; <progress indeterminate /> -> INIT_MARQUEE
    cmp dword [hp_indeterminate], 0
    je .fin_note_op
    mov ecx, INIT_MARQUEE
    mov edx, [rbx + CTRL.index]
    mov r8d, [rbx + CTRL.kind]
    xor r9, r9
    mov r10, 1
    call html_add_initop
.fin_note_op:
    ; <commandlink note="..." /> -> INIT_NOTE
    cmp qword [hp_note_ptr], 0
    je .fin_num_op
    push rsi
    mov rsi, [hp_note_ptr]
    mov rcx, [hp_note_len]
    call rdata_add_cstr
    pop rsi
    mov ecx, INIT_NOTE
    mov edx, [rbx + CTRL.index]
    mov r8d, [rbx + CTRL.kind]
    mov r9, rax
    xor r10, r10
    call html_add_initop
.fin_num_op:
    ; Persist creation-time style variant bits into CTRL.style_flags
    cmp dword [hp_is_time_picker], 0
    je .fin_sf_ed
    or dword [rbx + CTRL.style_flags], 0x80
.fin_sf_ed:
    cmp dword [hp_editable], 0
    je .fin_sf_mu
    or dword [rbx + CTRL.style_flags], 0x10000
.fin_sf_mu:
    cmp dword [hp_multiple], 0
    je .fin_sf_num
    or dword [rbx + CTRL.style_flags], 0x20000
.fin_sf_num:
    ; <input type="number" min=.. max=.. /> -> INIT_NUM_BUDDY; else <slider>/<progress>/<spinner> min/max -> INIT_RANGE!
    cmp dword [hp_is_num_input], 0
    je .fin_rng_op
    mov eax, [hp_max_val]
    shl rax, 32
    mov edx, [hp_min_val]
    or rax, rdx
    mov r10, rax
    mov ecx, INIT_NUM_BUDDY
    mov edx, [rbx + CTRL.index]
    mov r8d, [rbx + CTRL.kind]
    xor r9, r9
    call html_add_initop
    jmp .fin_lvchk_op
.fin_rng_op:
    cmp dword [hp_has_minmax], 0
    je .fin_lvchk_op
    mov eax, [hp_max_val]
    shl rax, 32
    mov edx, [hp_min_val]
    or rax, rdx
    mov r10, rax
    mov ecx, INIT_RANGE
    mov edx, [rbx + CTRL.index]
    mov r8d, [rbx + CTRL.kind]
    xor r9, r9
    call html_add_initop
.fin_lvchk_op:
    cmp dword [hp_checkboxes], 0
    je .fin_parts_op
    mov ecx, INIT_LV_CHECK
    mov edx, [rbx + CTRL.index]
    mov r8d, [rbx + CTRL.kind]
    xor r9, r9
    mov r10, 1
    call html_add_initop
.fin_parts_op:
    cmp qword [hp_parts_ptr], 0
    je .fin_panel_op
    push rsi
    mov rsi, [hp_parts_ptr]
    mov rcx, [hp_parts_len]
    call rdata_add_cstr
    pop rsi
    mov ecx, INIT_STATUS_PARTS
    mov edx, [rbx + CTRL.index]
    mov r8d, CTRL_STATUS
    mov r9, rax
    xor r10, r10
    call html_add_initop
.fin_panel_op:
    cmp dword [rbx + CTRL.kind], CTRL_PANEL
    jne .fin_vis_op
    mov eax, [hp_panel_bg]
    cmp eax, -1
    jne .fin_panel_emit
    cmp dword [hp_panel_border], 0
    je .fin_vis_op
.fin_panel_emit:
    mov r10d, [hp_panel_border]
    shl r10, 32
    mov eax, [hp_panel_bg]
    or r10, rax
    mov ecx, INIT_PANEL_STYLE
    mov edx, [rbx + CTRL.index]
    mov r8d, CTRL_PANEL
    xor r9, r9
    call html_add_initop
.fin_vis_op:
    cmp dword [hp_visible_val], 0
    jne .fin_attr_binds
    mov ecx, INIT_DISABLED
    mov edx, [rbx + CTRL.index]
    mov r8d, [rbx + CTRL.kind]
    xor r9, r9
    mov r10, 2                  ; ival=2 -> ShowWindow(hwnd, SW_HIDE)
    call html_add_initop
.fin_attr_binds:
    ; Register reactive checked={{...}}, disabled={{...}}, visible={{...}} bindings!
    cmp qword [hp_chk_bind_ptr], 0
    je .fin_dis_bind
    mov ecx, [rbx + CTRL.index]
    mov edx, [rbx + CTRL.kind]
    mov r8d, 2                  ; checked
    mov r9, [hp_chk_bind_ptr]
    mov r10, [hp_chk_bind_len]
    mov r11d, [hp_chk_bind_off]
    call html_add_bind
.fin_dis_bind:
    cmp qword [hp_dis_bind_ptr], 0
    je .fin_vis_bind
    mov ecx, [rbx + CTRL.index]
    mov edx, [rbx + CTRL.kind]
    mov r8d, 3                  ; disabled
    mov r9, [hp_dis_bind_ptr]
    mov r10, [hp_dis_bind_len]
    mov r11d, [hp_dis_bind_off]
    call html_add_bind
.fin_vis_bind:
    cmp qword [hp_vis_bind_ptr], 0
    je .fin_cols_op
    mov ecx, [rbx + CTRL.index]
    mov edx, [rbx + CTRL.kind]
    mov r8d, 4                  ; visible
    mov r9, [hp_vis_bind_ptr]
    mov r10, [hp_vis_bind_len]
    mov r11d, [hp_vis_bind_off]
    call html_add_bind
.fin_cols_op:
    ; <table columns="Name,Size,Modified"> -> split CSV -> INIT_LVIEW_COL
    cmp qword [hp_cols_ptr], 0
    je .fin_val
    push rsi
    push r12
    push r13
    push r14
    mov rsi, [hp_cols_ptr]
    mov r12, rsi
    add r12, [hp_cols_len]
    ; Count commas to compute even column width = (table.w - 16) / num_cols
    mov r13d, 1
    mov rdx, rsi
.cc_cnt:
    cmp rdx, r12
    jae .cc_got_n
    cmp byte [rdx], ','
    jne .cc_cn1
    inc r13d
.cc_cn1:
    inc rdx
    jmp .cc_cnt
.cc_got_n:
    mov eax, [rbx + CTRL.w]
    sub eax, 16
    cmp eax, 80
    jge .cc_div
    mov eax, 80
.cc_div:
    xor edx, edx
    div r13d                    ; eax = col_w
    mov r13d, eax
    xor r14d, r14d              ; col_idx = 0
.cc_sp_lp:
    cmp rsi, r12
    jae .cc_done
    ; Trim leading spaces
.cc_lws:
    cmp rsi, r12
    jae .cc_done
    cmp byte [rsi], ' '
    jne .cc_tok
    inc rsi
    jmp .cc_lws
.cc_tok:
    mov r8, rsi
.cc_te:
    cmp rsi, r12
    jae .cc_emit
    cmp byte [rsi], ','
    je .cc_emit
    inc rsi
    jmp .cc_te
.cc_emit:
    mov r9, rsi
    sub r9, r8
    ; Trim trailing spaces
.cc_tws:
    test r9, r9
    jz .cc_add
    cmp byte [r8 + r9 - 1], ' '
    jne .cc_add
    dec r9
    jmp .cc_tws
.cc_add:
    push rsi
    mov rsi, r8
    mov rcx, r9
    call rdata_add_cstr
    pop rsi
    mov r10d, r13d
    shl r10, 32
    mov ecx, r14d
    or r10, rcx                 ; ival = col_idx | (col_w << 32)
    mov ecx, INIT_LVIEW_COL
    mov edx, [rbx + CTRL.index]
    mov r8d, CTRL_LVIEW
    mov r9, rax
    call html_add_initop
    inc r14d
    cmp rsi, r12
    jae .cc_done
    cmp byte [rsi], ','
    jne .cc_sp_lp
    inc rsi
    jmp .cc_sp_lp
.cc_done:
    pop r14
    pop r13
    pop r12
    pop rsi

.fin_val:
    cmp qword [hp_val_ptr], 0
    je .fin_body
    ; Reactive {{...}} binding in value="..." / value={{var}}?
    push rsi
    mov rsi, [hp_val_ptr]
    mov rcx, [hp_val_len]
    call html_has_mustache
    pop rsi
    test eax, eax
    jz .fv_static
    mov ecx, [rbx + CTRL.index]
    mov edx, [rbx + CTRL.kind]
    mov r8d, 1                  ; is_value = 1
    mov r9, [hp_val_ptr]
    mov r10, [hp_val_len]
    mov r11, r9
    sub r11, [src_buf]
    call html_add_bind
    jmp .fin_body
.fv_static:
    mov eax, [rbx + CTRL.kind]
    ; For IP -> INIT_IP_VAL
    cmp eax, CTRL_IP
    je .fv_ip
    ; For Date/Time/Calendar -> INIT_DATE_VAL
    cmp eax, CTRL_DATE
    je .fv_date
    cmp eax, CTRL_CAL
    je .fv_date
    ; For numeric controls -> INIT_INT_VAL
    cmp eax, CTRL_BAR
    je .fv_int
    cmp eax, CTRL_SLIDER
    je .fv_int
    cmp eax, CTRL_SCROLL
    je .fv_int
    cmp eax, CTRL_SPIN
    je .fv_int
    cmp eax, CTRL_HOTKEY
    je .fv_int
    cmp eax, CTRL_COMBO
    je .fv_int
    cmp eax, CTRL_LIST
    je .fv_int
    cmp eax, CTRL_TAB
    je .fv_int
    cmp eax, CTRL_TOGGLE
    je .fv_int
    ; Otherwise (in, pass, memo, lbl, btn, status, etc.) -> set initial text!
    push rsi
    mov rsi, [hp_val_ptr]
    mov rcx, [hp_val_len]
    call rdata_add_cstr
    pop rsi
    mov [rbx + CTRL.text_off], rax
    jmp .fin_body

.fv_date:
    push rsi
    mov rsi, [hp_val_ptr]
    mov rcx, [hp_val_len]
    call rdata_add_cstr
    pop rsi
    mov ecx, INIT_DATE_VAL
    mov edx, [rbx + CTRL.index]
    mov r8d, [rbx + CTRL.kind]
    mov r9, rax
    xor r10, r10
    call html_add_initop
    jmp .fin_body

.fv_ip:
    push rsi
    mov rsi, [hp_val_ptr]
    mov rcx, [hp_val_len]
    call rdata_add_cstr
    pop rsi
    mov ecx, INIT_IP_VAL
    mov edx, [rbx + CTRL.index]
    mov r8d, CTRL_IP
    mov r9, rax
    xor r10, r10
    call html_add_initop
    jmp .fin_body

.fv_int:
    mov r8, [hp_val_ptr]
    mov r9, [hp_val_len]
    call html_parse_int_checked
    mov ecx, INIT_INT_VAL
    mov edx, [rbx + CTRL.index]
    mov r8d, [rbx + CTRL.kind]
    xor r9, r9
    mov r10, rax
    call html_add_initop

.fin_body:
    test r14d, r14d
    jnz .win_child_lp           ; self-closed via '/>'

    mov eax, [rbx + CTRL.kind]
    ; Option-container controls: select/combo, list, tab, tree, lview
    cmp eax, CTRL_COMBO
    je .parse_options
    cmp eax, CTRL_LIST
    je .parse_options
    cmp eax, CTRL_TAB
    je .parse_options
    cmp eax, CTRL_TREE
    je .parse_options
    cmp eax, CTRL_LVIEW
    je .parse_options

    ; Container controls: scrollview, panel, splitter, toolbar, splitbutton
    cmp eax, CTRL_SCROLLVIEW
    je .enter_scrollview
    cmp eax, CTRL_PANEL
    je .enter_scrollview
    cmp eax, CTRL_SPLITTER
    je .enter_splitter
    cmp eax, CTRL_TOOLBAR
    je .parse_toolbar_items
    cmp eax, CTRL_SPLITBTN
    je .parse_splitbtn_items

    ; Text-body controls: lbl, btn, chk, radio, memo, box, link, cmdlink, richedit, dropzone, toggle
    cmp eax, CTRL_LBL
    je .read_txt_body
    cmp eax, CTRL_BTN
    je .read_txt_body
    cmp eax, CTRL_CHK
    je .read_txt_body
    cmp eax, CTRL_RADIO
    je .read_txt_body
    cmp eax, CTRL_MEMO
    je .read_txt_body
    cmp eax, CTRL_BOX
    je .read_txt_body
    cmp eax, CTRL_LINK
    je .read_txt_body
    cmp eax, CTRL_CMDLINK
    je .read_txt_body
    cmp eax, CTRL_RICHEDIT
    je .read_txt_body
    cmp eax, CTRL_DROPZONE
    je .read_txt_body
    cmp eax, CTRL_TOGGLE
    je .read_txt_body
    ; Void controls (input, progress, slider, hr, statusbar, spin, date, cal, ip, hotkey)
    jmp .win_child_lp

.enter_scrollview:
    mov eax, [hp_auto_x]
    mov [hp_saved_sc_x], eax
    mov eax, [hp_auto_y]
    mov [hp_saved_sc_y], eax
    mov eax, [hp_row_mode]
    mov [hp_saved_sc_row], eax
    mov eax, [hp_row_max_h]
    mov [hp_saved_sc_rowh], eax
    mov eax, [win_w]
    mov [hp_saved_sc_winw], eax
    mov eax, [rbx + CTRL.index]
    mov [hp_cur_parent_ctrl], eax
    mov eax, [rbx + CTRL.w]
    sub eax, 20
    cmp eax, 100
    jge .esv_wok
    mov eax, 100
.esv_wok:
    mov [win_w], eax
    mov dword [hp_auto_x], 12
    mov dword [hp_auto_y], 12
    mov dword [hp_row_mode], 0
    mov dword [hp_row_max_h], 0
    jmp .win_child_lp

.enter_splitter:
    mov eax, [hp_auto_x]
    mov [hp_saved_sc_x], eax
    mov eax, [hp_auto_y]
    mov [hp_saved_sc_y], eax
    mov eax, [hp_row_mode]
    mov [hp_saved_sc_row], eax
    mov eax, [hp_row_max_h]
    mov [hp_saved_sc_rowh], eax
    mov eax, [win_w]
    mov [hp_saved_sc_winw], eax
    mov eax, [rbx + CTRL.index]
    mov [hp_cur_parent_ctrl], eax
    mov dword [hp_cur_pane_side], 0
    mov dword [hp_auto_x], 0
    mov dword [hp_auto_y], 0
    mov dword [hp_row_mode], 0
    mov dword [hp_row_max_h], 0
    jmp .win_child_lp

; --- <toolbar> / <splitbutton> child <item title="..." onclick="..." /> & <hr /> ---
.parse_toolbar_items:
.parse_splitbtn_items:
    mov eax, dword [mitem_count]
    mov [rbx + CTRL.first_item], eax
    mov dword [rbx + CTRL.extra_val2], 0
.tsb_lp:
    call html_skip_ws
    cmp rsi, r12
    jae .win_child_lp
    cmp byte [rsi], '<'
    jne .tsb_skip1
    lea rdx, [rsi + 1]
    cmp rdx, r12
    jae .win_child_lp
    cmp byte [rsi + 1], '/'
    je .tsb_close
    inc rsi
    call html_read_ident
    ; <hr> / <sep> / <divider>
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_hr]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .tsb_sep
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_sep]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .tsb_sep
    ; <item>
    mov r14, [mitem_count]
    cmp r14, MITEM_CAP - 1
    jae .tsb_skip_tag
    imul r14, r14, MITEM_SIZE
    add r14, [mitem_table]
    mov rax, [off_s_empty]
    mov [r14 + MITEM.title_off], rax
    mov eax, dword [mitem_count]
    add eax, 2000
    mov [r14 + MITEM.id], eax
    mov dword [r14 + MITEM.is_sep], 0
    mov dword [r14 + MITEM.has_handler], 0
    mov qword [r14 + MITEM.ev_ptr], 0
    mov qword [r14 + MITEM.ev_len], 0
    mov word [r14 + MITEM.accel_fvirt], 0
    mov word [r14 + MITEM.accel_key], 0
    inc qword [mitem_count]
    inc dword [rbx + CTRL.extra_val2]
.tsbi_lp:
    call html_skip_ws
    cmp rsi, r12
    jae .win_child_lp
    cmp byte [rsi], '>'
    je .tsbi_inner
    cmp byte [rsi], '/'
    je .tsbi_self
    call html_read_ident
    test r9, r9
    jz .tsbi_s1
    mov [hp_attr_ptr], r8
    mov [hp_attr_len], r9
    call html_skip_ws
    cmp byte [rsi], '='
    jne .tsbi_lp
    inc rsi
    call html_read_attr_val
    attr_is ha_title
    jnz .tsbi_t
    attr_is ha_text
    jnz .tsbi_t
    attr_is ha_label
    jnz .tsbi_t
    attr_is ha_onclick
    jnz .tsbi_ev
    call html_emit_unknown_attr
    jmp .tsbi_lp
.tsbi_ev:
    mov [r14 + MITEM.ev_ptr], r8
    mov [r14 + MITEM.ev_len], r9
    mov eax, [hp_val_src_off]
    mov [r14 + MITEM.ev_src_off], eax
    jmp .tsbi_lp
.tsbi_t:
    push rsi
    mov rsi, r8
    mov rcx, r9
    call rdata_add_cstr
    pop rsi
    mov [r14 + MITEM.title_off], rax
    jmp .tsbi_lp
.tsbi_s1:
    inc rsi
    jmp .tsbi_lp
.tsbi_self:
    call html_skip_tag_end
    jmp .tsb_lp
.tsbi_inner:
    inc rsi
    call html_read_inner_text
    test r9, r9
    jz .tsb_lp
    push rsi
    mov rsi, r8
    mov rcx, r9
    call rdata_add_cstr
    pop rsi
    mov [r14 + MITEM.title_off], rax
    jmp .tsb_lp
.tsb_sep:
    call html_skip_tag_end
    mov r14, [mitem_count]
    cmp r14, MITEM_CAP - 1
    jae .tsb_lp
    imul r14, r14, MITEM_SIZE
    add r14, [mitem_table]
    mov dword [r14 + MITEM.is_sep], 1
    mov dword [r14 + MITEM.has_handler], 0
    mov qword [r14 + MITEM.ev_ptr], 0
    mov qword [r14 + MITEM.ev_len], 0
    mov word [r14 + MITEM.accel_fvirt], 0
    mov word [r14 + MITEM.accel_key], 0
    inc qword [mitem_count]
    inc dword [rbx + CTRL.extra_val2]
    jmp .tsb_lp
.tsb_skip_tag:
    call html_skip_tag_end
    jmp .tsb_lp
.tsb_skip1:
    inc rsi
    jmp .tsb_lp
.tsb_close:
    call html_skip_tag_end
    jmp .win_child_lp

.read_txt_body:
    ; Only read inner text if NOT already given text="..." and next chars aren't another child tag?
    ; Wait: for <label x=10 y=10>Hello</label>, read until </...>!
    ; But if user wrote <group title="X" x=10 y=10> without '/>' followed immediately by <label>, don't eat siblings!
    cmp dword [hp_has_text], 0
    je .do_read_txt
    ; Check if immediately followed by </...> -> consume closing tag; else leave siblings!
    call html_skip_ws
    cmp rsi, r12
    jae .win_child_lp
    cmp byte [rsi], '<'
    jne .win_child_lp
    lea rdx, [rsi + 1]
    cmp rdx, r12
    jae .win_child_lp
    cmp byte [rsi + 1], '/'
    jne .win_child_lp
    call html_skip_tag_end
    jmp .win_child_lp

.do_read_txt:
    call html_read_inner_text
    test r9, r9
    jz .win_child_lp
    ; Check reactive {{...}} interpolation in control body text
    push rsi
    mov rsi, r8
    mov rcx, r9
    call html_has_mustache
    pop rsi
    test eax, eax
    jz .drt_static
    mov r10, r9                 ; tpl_len
    mov r9, r8                  ; tpl_ptr
    xor r8d, r8d                ; is_value = 0
    mov ecx, [rbx + CTRL.index]
    mov edx, [rbx + CTRL.kind]
    mov r11, r9
    sub r11, [src_buf]
    call html_add_bind
    jmp .win_child_lp
.drt_static:
    cmp dword [rbx + CTRL.kind], CTRL_LINK
    je .body_link
    push rsi
    mov rsi, r8
    mov rcx, r9
    call rdata_add_cstr
    pop rsi
    mov [rbx + CTRL.text_off], rax
    jmp .win_child_lp
.body_link:
    call html_add_link_rdata
    mov [rbx + CTRL.text_off], rax
    jmp .win_child_lp

; --- Parse <option>Text</option> or <option text="Text" /> children inside container ---
.parse_options:
    call html_skip_ws
    cmp rsi, r12
    jae .win_child_lp
    cmp byte [rsi], '<'
    jne .win_child_lp
    lea rdx, [rsi + 1]
    cmp rdx, r12
    jae .win_child_lp
    ; Closing tag </select> etc.?
    cmp byte [rsi + 1], '/'
    je .opt_chk_close
    ; Peek if next tag is <option>, <item>, <tab> (for CTRL_TAB), or <thead>/<tbody>/<tr> (for CTRL_LVIEW)
    push rsi
    inc rsi
    call html_read_ident        ; r8, r9
    pop rsi
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_option]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .opt_take
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_item]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .opt_take
    ; Declarative <tab title="..."> panel inside <tabs>?
    cmp dword [rbx + CTRL.kind], CTRL_TAB
    jne .opt_chk_table_tags
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_tab]
    call html_ieq
    pop rsi
    test eax, eax
    jz .win_child_lp
    ; Enter <tabs> panel container mode! Save outer auto-layout and let .win_child_lp parse <tab> panels
    mov eax, [hp_auto_x]
    mov [hp_saved_tab_x], eax
    mov eax, [hp_auto_y]
    mov [hp_saved_tab_y], eax
    mov eax, [hp_row_mode]
    mov [hp_saved_tab_row], eax
    mov eax, [hp_row_max_h]
    mov [hp_saved_tab_rowh], eax
    mov eax, [rbx + CTRL.index]
    mov [hp_cur_tabs_idx], eax
    mov dword [hp_cur_tab_page], -1
    jmp .win_child_lp

.opt_chk_table_tags:
    cmp dword [rbx + CTRL.kind], CTRL_LVIEW
    jne .win_child_lp
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_thead]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .opt_skip_wrapper
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_tbody]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .opt_skip_wrapper
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_tr]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .opt_parse_tr
    jmp .win_child_lp

.opt_chk_close:
    ; Ignore </thead> / </tbody> inside <table>, close on </table> / </select> / etc.
    cmp dword [rbx + CTRL.kind], CTRL_LVIEW
    jne .opt_close_parent
    push rsi
    add rsi, 2
    call html_read_ident
    pop rsi
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_thead]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .opt_skip_wrapper
    push rsi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_tbody]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .opt_skip_wrapper
    jmp .opt_close_parent

.opt_skip_wrapper:
    call html_skip_tag_end
    jmp .parse_options

; Parse HTML <tr><th>...</th>...</tr> or <tr><td>...</td>...</tr> inside <table>
.opt_parse_tr:
    call html_skip_tag_end
    mov r14, [str_pool_buf]
    add r14, [str_pool_len]     ; TSV accumulator start
    add qword [str_pool_len], 2048 ; reserve 2 KB so html_read_inner_text never overlaps!
    mov rdi, r14                ; TSV write cursor
    xor r15d, r15d              ; cell count (col_idx)
    xor ecx, ecx                ; is_header flag in [rsp]
    push rcx
.tr_lp:
    call html_skip_ws
    cmp rsi, r12
    jae .tr_fin
    cmp byte [rsi], '<'
    jne .tr_skip1
    lea rdx, [rsi + 1]
    cmp rdx, r12
    jae .tr_fin
    cmp byte [rsi + 1], '/'
    je .tr_close
    inc rsi
    call html_read_ident
    push rsi
    push rdi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_th]
    call html_ieq
    pop rdi
    pop rsi
    test eax, eax
    jnz .tr_th
    push rsi
    push rdi
    mov rsi, r8
    mov rcx, r9
    lea rdi, [ht_td]
    call html_ieq
    pop rdi
    pop rsi
    test eax, eax
    jnz .tr_td
    call html_skip_tag_end
    jmp .tr_lp
.tr_th:
    mov qword [rsp], 1          ; header row!
    ; Parse optional width=... on <th>
    mov eax, 120
    push rax                    ; [rsp] = col width
.th_a_lp:
    call html_skip_ws
    cmp rsi, r12
    jae .th_gt
    cmp byte [rsi], '>'
    je .th_gt
    cmp byte [rsi], '/'
    je .th_gt
    call html_read_ident
    test r9, r9
    jz .th_as1
    mov [hp_attr_ptr], r8
    mov [hp_attr_len], r9
    call html_skip_ws
    cmp byte [rsi], '='
    jne .th_a_lp
    inc rsi
    call html_read_attr_val
    attr_is ha_width
    jnz .th_w
    attr_is ha_w
    jz .th_a_lp
.th_w:
    call html_parse_int_checked
    mov [rsp], rax
    jmp .th_a_lp
.th_as1:
    inc rsi
    jmp .th_a_lp
.th_gt:
    call html_skip_tag_end
    push rdi
    call html_read_inner_text   ; r8, r9
    pop rdi
    push rsi
    mov rsi, r8
    mov rcx, r9
    call rdata_add_cstr
    pop rsi
    pop r10                     ; col width
    shl r10, 32
    mov ecx, r15d
    or r10, rcx
    mov ecx, INIT_LVIEW_COL
    mov edx, [rbx + CTRL.index]
    mov r8d, CTRL_LVIEW
    mov r9, rax
    call html_add_initop
    inc r15d
    jmp .tr_lp
.tr_td:
    call html_skip_tag_end
    ; Read cell inner text, then append to TSV buffer (separated by '\t' if col > 0)
    push rdi
    call html_read_inner_text   ; r8, r9 (Note: advances str_pool_len, so copy into r14..rdi carefully -> use stack/temp? WAIT!)
    ; Wait: html_read_inner_text writes at str_pool_buf + str_pool_len! So if rdi is at str_pool_buf + old str_pool_len, they'd collide unless we copy!
    ; Solution: use a separate 4096-byte row accumulator or copy r8..r8+r9 safely! Let's check: we can reserve 1024 bytes in str_pool_buf BEFORE .tr_lp so html_read_inner_text writes AFTER our TSV buffer!
    pop rdi
    test r15d, r15d
    jz .td_no_tab
    mov byte [rdi], 9           ; '\t'
    inc rdi
.td_no_tab:
    push rsi
    mov rsi, r8
    mov rcx, r9
    rep movsb
    pop rsi
    inc r15d
    jmp .tr_lp
.tr_skip1:
    inc rsi
    jmp .tr_lp
.tr_close:
    call html_skip_tag_end
.tr_fin:
    pop rcx                     ; is_header
    test rcx, rcx
    jnz .parse_options
    test r15d, r15d
    jz .parse_options
    mov byte [rdi], 0
    mov rcx, rdi
    sub rcx, r14
    push rsi
    mov rsi, r14
    call rdata_add_cstr
    pop rsi
    mov ecx, INIT_LVIEW_ROW
    mov edx, [rbx + CTRL.index]
    mov r8d, CTRL_LVIEW
    mov r9, rax
    xor r10, r10
    call html_add_initop
    jmp .parse_options

.opt_take:
    inc rsi                     ; skip '<'
    call html_read_ident        ; consume 'option'/'item'
    mov qword [hp_val_ptr], 0
    mov qword [hp_val_len], 0
.oa_lp:
    call html_skip_ws
    cmp rsi, r12
    jae .win_child_lp
    cmp byte [rsi], '>'
    je .oa_inner
    cmp byte [rsi], '/'
    je .oa_self
    call html_read_ident
    test r9, r9
    jz .oa_s1
    mov [hp_attr_ptr], r8
    mov [hp_attr_len], r9
    call html_skip_ws
    cmp byte [rsi], '='
    jne .oa_lp
    inc rsi
    call html_read_attr_val
    attr_is ha_text
    jnz .oa_t
    attr_is ha_title
    jnz .oa_t
    attr_is ha_value
    jnz .oa_t
    attr_is ha_label
    jz .oa_lp
.oa_t:
    mov [hp_val_ptr], r8
    mov [hp_val_len], r9
    jmp .oa_lp
.oa_s1:
    inc rsi
    jmp .oa_lp
.oa_self:
    call html_skip_tag_end
    cmp qword [hp_val_ptr], 0
    je .parse_options
    mov r8, [hp_val_ptr]
    mov r9, [hp_val_len]
    jmp .oa_emit
.oa_inner:
    inc rsi
    call html_read_inner_text
    test r9, r9
    jnz .oa_emit
    cmp qword [hp_val_ptr], 0
    je .parse_options
    mov r8, [hp_val_ptr]
    mov r9, [hp_val_len]
.oa_emit:
    push rsi
    mov rsi, r8
    mov rcx, r9
    call rdata_add_cstr
    pop rsi
    mov ecx, INIT_OPTION
    mov edx, [rbx + CTRL.index]
    mov r8d, [rbx + CTRL.kind]
    mov r9, rax
    xor r10, r10
    call html_add_initop
    jmp .parse_options

.opt_close_parent:
    call html_skip_tag_end
    jmp .win_child_lp

.ctrl_ovf:
    lea rcx, [err_ctrl_full]
    call fatal_error

.done:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbp
    pop rbx
    ret

; ----------------------------------------------------------------------------
; parse_shortcut_str(rsi = ptr, rcx = len) -> ax = fVirt, dx = vk (0 if invalid)
; Parses "Ctrl+S", "Ctrl+Shift+O", "Alt+F4", "F5", "Ctrl+Enter", etc.
; ----------------------------------------------------------------------------
parse_shortcut_str:
    push rbx
    push r12
    push r13
    push r14
    mov r12, rsi
    lea r13, [rsi + rcx]
    mov ebx, 1                  ; FVIRTKEY = 0x01
    xor r14d, r14d              ; vk = 0
.tok_lp:
    cmp r12, r13
    jae .fin
    ; Skip spaces / '+'
.sk:
    cmp r12, r13
    jae .fin
    mov al, [r12]
    cmp al, ' '
    je .sk_a
    cmp al, '+'
    je .sk_a
    jmp .tok_s
.sk_a:
    inc r12
    jmp .sk
.tok_s:
    mov rsi, r12
.tok_e:
    cmp r12, r13
    jae .tok_got
    mov al, [r12]
    cmp al, '+'
    je .tok_got
    cmp al, ' '
    je .tok_got
    inc r12
    jmp .tok_e
.tok_got:
    mov rcx, r12
    sub rcx, rsi
    test rcx, rcx
    jz .tok_lp
    ; Modifiers: Ctrl / Control, Shift, Alt
    lea rdi, [sc_ctrl]
    call html_ieq
    test eax, eax
    jnz .m_ctrl
    lea rdi, [sc_control]
    call html_ieq
    test eax, eax
    jnz .m_ctrl
    lea rdi, [sc_shift]
    call html_ieq
    test eax, eax
    jnz .m_shift
    lea rdi, [sc_alt]
    call html_ieq
    test eax, eax
    jnz .m_alt
    ; Single char key (A-Z, a-z, 0-9)
    cmp rcx, 1
    jne .chk_fn
    movzx r14d, byte [rsi]
    cmp r14b, 'a'
    jb .tok_lp
    cmp r14b, 'z'
    ja .tok_lp
    sub r14b, 32
    jmp .tok_lp
.chk_fn:
    ; Function keys F1..F12
    mov al, [rsi]
    cmp al, 'F'
    je .is_f
    cmp al, 'f'
    jne .chk_named
.is_f:
    cmp rcx, 2
    je .f_1d
    cmp rcx, 3
    jne .chk_named
    cmp byte [rsi + 1], '1'
    jne .chk_named
    movzx eax, byte [rsi + 2]
    sub eax, '0'
    cmp eax, 2
    ja .chk_named
    add eax, 0x79               ; F10=0x79, F11=0x7A, F12=0x7B
    mov r14d, eax
    jmp .tok_lp
.f_1d:
    movzx eax, byte [rsi + 1]
    sub eax, '1'
    cmp eax, 8
    ja .chk_named
    add eax, 0x70               ; F1=0x70 .. F9=0x78
    mov r14d, eax
    jmp .tok_lp
.chk_named:
    lea rdi, [sc_enter]
    call html_ieq
    test eax, eax
    jnz .k_enter
    lea rdi, [sc_esc]
    call html_ieq
    test eax, eax
    jnz .k_esc
    lea rdi, [sc_escape]
    call html_ieq
    test eax, eax
    jnz .k_esc
    lea rdi, [sc_del]
    call html_ieq
    test eax, eax
    jnz .k_del
    lea rdi, [sc_delete]
    call html_ieq
    test eax, eax
    jnz .k_del
    lea rdi, [sc_space]
    call html_ieq
    test eax, eax
    jnz .k_space
    lea rdi, [sc_tab]
    call html_ieq
    test eax, eax
    jnz .k_tab
    jmp .tok_lp
.m_ctrl:
    or ebx, 8                   ; FCONTROL
    jmp .tok_lp
.m_shift:
    or ebx, 4                   ; FSHIFT
    jmp .tok_lp
.m_alt:
    or ebx, 16                  ; FALT
    jmp .tok_lp
.k_enter: mov r14d, 0x0D
          jmp .tok_lp
.k_esc:   mov r14d, 0x1B
          jmp .tok_lp
.k_del:   mov r14d, 0x2E
          jmp .tok_lp
.k_space: mov r14d, 0x20
          jmp .tok_lp
.k_tab:   mov r14d, 0x09
          jmp .tok_lp
.fin:
    mov eax, ebx
    mov edx, r14d
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

sc_ctrl         db 'ctrl', 0
sc_control      db 'control', 0
sc_shift        db 'shift', 0
sc_alt          db 'alt', 0
sc_enter        db 'enter', 0
sc_esc          db 'esc', 0
sc_escape       db 'escape', 0
sc_del          db 'del', 0
sc_delete       db 'delete', 0
sc_space        db 'space', 0
sc_tab          db 'tab', 0

; ----------------------------------------------------------------------------
; parse_anchor_str(rsi = ptr, rcx = len) -> eax = ANCHOR_L/T/R/B bitmask
; Supports "fill", "stretch", "left,top,right,bottom", "bottom-right", etc.
; ----------------------------------------------------------------------------
parse_anchor_str:
    push rbx
    push r12
    push r13
    mov r12, rsi
    lea r13, [rsi + rcx]
    xor ebx, ebx
.lp:
    cmp r12, r13
    jae .fin
.sk:
    cmp r12, r13
    jae .fin
    mov al, [r12]
    cmp al, ' '
    je .ska
    cmp al, ','
    je .ska
    cmp al, '-'
    je .ska
    cmp al, '|'
    je .ska
    jmp .ts
.ska:
    inc r12
    jmp .sk
.ts:
    mov rsi, r12
.te:
    cmp r12, r13
    jae .tg
    mov al, [r12]
    cmp al, ' '
    je .tg
    cmp al, ','
    je .tg
    cmp al, '-'
    je .tg
    cmp al, '|'
    je .tg
    inc r12
    jmp .te
.tg:
    mov rcx, r12
    sub rcx, rsi
    test rcx, rcx
    jz .lp
    lea rdi, [anc_fill]
    call html_ieq
    test eax, eax
    jnz .a_fill
    lea rdi, [anc_stretch]
    call html_ieq
    test eax, eax
    jnz .a_stretch
    lea rdi, [ha_left]
    call html_ieq
    test eax, eax
    jnz .a_l
    lea rdi, [ha_top]
    call html_ieq
    test eax, eax
    jnz .a_t
    lea rdi, [anc_right]
    call html_ieq
    test eax, eax
    jnz .a_r
    lea rdi, [anc_bottom]
    call html_ieq
    test eax, eax
    jnz .a_b
    jmp .lp
.a_fill:    or ebx, ANCHOR_L or ANCHOR_T or ANCHOR_R or ANCHOR_B
            jmp .lp
.a_stretch: or ebx, ANCHOR_L or ANCHOR_T or ANCHOR_R
            jmp .lp
.a_l:       or ebx, ANCHOR_L
            jmp .lp
.a_t:       or ebx, ANCHOR_T
            jmp .lp
.a_r:       or ebx, ANCHOR_R
            jmp .lp
.a_b:       or ebx, ANCHOR_B
            jmp .lp
.fin:
    mov eax, ebx
    pop r13
    pop r12
    pop rbx
    ret

anc_fill        db 'fill', 0
anc_stretch     db 'stretch', 0
anc_right       db 'right', 0
anc_bottom      db 'bottom', 0

; HTML Tag & Attribute Name Strings
ht_window       db 'window', 0
ht_dialog       db 'dialog', 0
ht_daemon       db 'daemon', 0
ht_service      db 'service', 0
ht_script       db 'script', 0
ht_console      db 'console', 0
ht_import       db 'import', 0
ht_row          db 'row', 0
ht_hstack       db 'hstack', 0
ht_col          db 'col', 0
ht_vstack       db 'vstack', 0
ht_div          db 'div', 0
ht_section      db 'section', 0
ht_form         db 'form', 0
ht_main         db 'main', 0
ht_header       db 'header', 0
ht_footer       db 'footer', 0
ht_br           db 'br', 0
ht_menu         db 'menu', 0
ht_contextmenu  db 'contextmenu', 0
ht_item         db 'item', 0
ht_option       db 'option', 0
ht_timer        db 'timer', 0

ht_label        db 'label', 0
ht_p            db 'p', 0
ht_span         db 'span', 0
ht_lbl          db 'lbl', 0
ht_button       db 'button', 0
ht_btn          db 'btn', 0
ht_input        db 'input', 0
ht_password     db 'password', 0
ht_pass         db 'pass', 0
ht_textarea     db 'textarea', 0
ht_memo         db 'memo', 0
ht_checkbox     db 'checkbox', 0
ht_chk          db 'chk', 0
ht_radio        db 'radio', 0
ht_progress     db 'progress', 0
ht_bar          db 'bar', 0
ht_slider       db 'slider', 0
ht_range        db 'range', 0
ht_listbox      db 'listbox', 0
ht_list         db 'list', 0
ht_select       db 'select', 0
ht_dropdown     db 'dropdown', 0
ht_combo        db 'combo', 0
ht_group        db 'group', 0
ht_fieldset     db 'fieldset', 0
ht_box          db 'box', 0
ht_hr           db 'hr', 0
ht_divider      db 'divider', 0
ht_sep          db 'sep', 0
ht_scrollbar    db 'scrollbar', 0
ht_scroll       db 'scroll', 0
ht_statusbar    db 'statusbar', 0
ht_status       db 'status', 0
ht_tabs         db 'tabs', 0
ht_tab          db 'tab', 0
ht_spinner      db 'spinner', 0
ht_spin         db 'spin', 0
ht_datepicker   db 'datepicker', 0
ht_date         db 'date', 0
ht_calendar     db 'calendar', 0
ht_cal          db 'cal', 0
ht_tree         db 'tree', 0
ht_treeview     db 'treeview', 0
ht_table        db 'table', 0
ht_listview     db 'listview', 0
ht_grid         db 'grid', 0
ht_lview        db 'lview', 0
ht_a            db 'a', 0
ht_link         db 'link', 0
ht_ip           db 'ip', 0
ht_ipinput      db 'ipinput', 0
ht_hotkey       db 'hotkey', 0
ht_shortcut     db 'shortcut', 0
ht_img          db 'img', 0
ht_image        db 'image', 0
ht_canvas       db 'canvas', 0
ht_h1           db 'h1', 0
ht_h2           db 'h2', 0
ht_h3           db 'h3', 0
ht_richedit     db 'richedit', 0
ht_codeedit     db 'codeedit', 0
ht_toolbar      db 'toolbar', 0
ht_commandlink  db 'commandlink', 0
ht_splitbutton  db 'splitbutton', 0
ht_scrollview   db 'scrollview', 0
ht_splitter     db 'splitter', 0
ht_split        db 'split', 0
ht_pane         db 'pane', 0
ht_panel        db 'panel', 0
ht_card         db 'card', 0
ht_dropzone     db 'dropzone', 0
ht_toggle       db 'toggle', 0
ht_switch       db 'switch', 0
ht_time         db 'time', 0
ht_radiogroup   db 'radiogroup', 0
ht_thead        db 'thead', 0
ht_tbody        db 'tbody', 0
ht_tr           db 'tr', 0
ht_th           db 'th', 0
ht_td           db 'td', 0

ha_id           db 'id', 0
ha_type         db 'type', 0
ha_x            db 'x', 0
ha_left         db 'left', 0
ha_y            db 'y', 0
ha_top          db 'top', 0
ha_w            db 'w', 0
ha_width        db 'width', 0
ha_h            db 'h', 0
ha_height       db 'height', 0
ha_text         db 'text', 0
ha_title        db 'title', 0
ha_label        db 'label', 0
ha_value        db 'value', 0
ha_checked      db 'checked', 0
ha_false        db 'false', 0
ha_tip          db 'tip', 0
ha_tooltip      db 'tooltip', 0
ha_onclick      db 'onclick', 0
ha_onchange     db 'onchange', 0
ha_onselect     db 'onselect', 0
ha_oninput      db 'oninput', 0
ha_ondblclick   db 'ondblclick', 0
ha_anchor       db 'anchor', 0
ha_flex         db 'flex', 0
ha_onload       db 'onload', 0
ha_onclose      db 'onclose', 0
ha_onunload     db 'onunload', 0
ha_onresize     db 'onresize', 0
ha_onkeydown    db 'onkeydown', 0
ha_onfocus      db 'onfocus', 0
ha_onblur       db 'onblur', 0
ha_ondrop       db 'ondrop', 0
ha_onstart      db 'onstart', 0
ha_onstop       db 'onstop', 0
ha_resizable    db 'resizable', 0
ha_resizeable   db 'resizeable', 0
ha_fixed        db 'fixed', 0
ha_icon         db 'icon', 0
ha_app          db 'app', 0
ha_name         db 'name', 0
ha_version      db 'version', 0
ha_ver          db 'ver', 0
ha_author       db 'author', 0
ha_company      db 'company', 0
ha_description  db 'description', 0
ha_desc         db 'desc', 0
ha_uac          db 'uac', 0
ha_shield       db 'shield', 0
ha_placeholder  db 'placeholder', 0
ha_disabled     db 'disabled', 0
ha_readonly     db 'readonly', 0
ha_tray         db 'tray', 0
ha_ms           db 'ms', 0

hu_asinvoker    db 'asInvoker', 0
hu_invoker      db 'invoker', 0
hu_highest      db 'highest', 0
hu_highest_avail db 'highestAvailable', 0
hu_admin        db 'admin', 0
hu_req_admin    db 'requireAdministrator', 0
ha_interval     db 'interval', 0
ha_ontick       db 'ontick', 0
ha_src          db 'src', 0
ha_from         db 'from', 0
ha_as           db 'as', 0
ha_theme        db 'theme', 0
ha_dark         db 'dark', 0
ha_bold         db 'bold', 0
ha_size         db 'size', 0
ha_color        db 'color', 0
ha_align        db 'align', 0
ha_center       db 'center', 0
ha_indeterminate db 'indeterminate', 0
ha_columns      db 'columns', 0
ha_note         db 'note', 0
ha_min          db 'min', 0
ha_max          db 'max', 0
ha_split        db 'split', 0
ha_scrollable   db 'scrollable', 0
ha_number       db 'number', 0
ha_visible      db 'visible', 0
ha_editable     db 'editable', 0
ha_multiple     db 'multiple', 0
ha_checkboxes   db 'checkboxes', 0
ha_bg           db 'bg', 0
ha_border       db 'border', 0
ha_parts        db 'parts', 0
ha_mode         db 'mode', 0

ht_a_open       db '<a href="#">'
ht_a_close      db '</a>'

; ----------------------------------------------------------------------------
; Per-Control Attribute Capability Schema & Helpers (Visser 2008 / WebDSL)
; ----------------------------------------------------------------------------

; html_has_mustache(rsi = ptr, rcx = len) -> eax = 1 if contains "{{" and "}}"
html_has_mustache:
    push rsi
    push rcx
    cmp rcx, 5
    jb .hm_no
    xor edx, edx                ; found_open = 0
.hm_lp:
    cmp rcx, 2
    jb .hm_no
    cmp word [rsi], '{{'
    jne .hm_chk_c
    mov edx, 1
    add rsi, 2
    sub rcx, 2
    jmp .hm_lp
.hm_chk_c:
    test edx, edx
    jz .hm_nx
    cmp word [rsi], '}}'
    je .hm_yes
.hm_nx:
    inc rsi
    dec rcx
    jmp .hm_lp
.hm_yes:
    mov eax, 1
    pop rcx
    pop rsi
    ret
.hm_no:
    xor eax, eax
    pop rcx
    pop rsi
    ret

; html_add_bind(ecx=ctrl_idx, edx=ctrl_kind, r8d=is_value, r9=tpl_ptr, r10=tpl_len, r11d=src_off)
html_add_bind:
    push rbx
    mov rax, [bind_count]
    cmp rax, BIND_CAP
    jae .hab_done
    imul rbx, rax, BIND_SIZE
    add rbx, [bind_table]
    mov [rbx + BIND.ctrl_idx], ecx
    mov [rbx + BIND.ctrl_kind], edx
    mov [rbx + BIND.is_value], r8d
    mov [rbx + BIND.src_off], r11d
    mov [rbx + BIND.tpl_ptr], r9
    mov [rbx + BIND.tpl_len], r10
    inc qword [bind_count]
.hab_done:
    pop rbx
    ret

; html_mark_attr(ecx = ATTR_BIT_*) — records seen attribute category & span
html_mark_attr:
    push rax
    push rdx
    mov eax, 1
    shl eax, cl
    or [hp_seen_attrs], eax
    mov eax, ecx
    mov rdx, [hp_attr_ptr]
    mov [hp_attr_ptrs + rax*8], rdx
    mov rdx, [hp_attr_len]
    mov [hp_attr_lens + rax*8], rdx
    mov rdx, [hp_attr_ptr]
    sub rdx, [src_buf]
    mov [hp_attr_offs + rax*4], edx
    mov rdx, [hp_attr_len]
    mov [hp_attr_spans + rax*4], edx
    pop rdx
    pop rax
    ret

; html_emit_unknown_attr() — emits concise E0202 with Levenshtein suggestion
html_emit_unknown_attr:
    push rsi
    push rcx
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0202]
    mov [diag_req_code], rax
    lea rax, [em_html_attr]
    mov [diag_req_msg], rax
    mov rax, [hp_attr_ptr]
    mov [diag_req_subj_ptr], rax
    mov rax, [hp_attr_len]
    mov [diag_req_subj_len], rax
    mov rax, [hp_attr_ptr]
    sub rax, [src_buf]
    mov [diag_req_off], eax
    mov eax, dword [hp_attr_len]
    mov [diag_req_span], eax
    lea rax, [el_html_attr]
    mov [diag_req_label], rax
    mov rsi, [hp_attr_ptr]
    mov rcx, [hp_attr_len]
    call suggest_html_attr
    call diag_emit
    pop rcx
    pop rsi
    ret

; html_validate_ctrl_attrs(ecx = final CTRL.kind 0..25)
; Checks [hp_seen_attrs] against ctrl_attr_caps[kind] & emits E0207 per mismatch
html_validate_ctrl_attrs:
    push rbx
    push r12
    push r13
    push r14
    push r15

    mov r12d, ecx               ; kind
    cmp r12d, CTRL_KIND_COUNT
    jae .done
    lea rbx, [ctrl_attr_caps]
    mov edx, [rbx + r12*4]      ; allowed capability bitmask
    ; `type` is ONLY permitted on <input>, regardless of resulting kind
    cmp dword [hp_tag_is_input], 0
    je .clr_type
    or edx, ATTR_TYPE
    jmp .mask_ready
.clr_type:
    and edx, not ATTR_TYPE
.mask_ready:
    mov r14d, [hp_seen_attrs]
    not edx
    and r14d, edx               ; r14d = unsupported attribute bitmask
    test r14d, r14d
    jz .done

    xor r15d, r15d
.bit_lp:
    cmp r15d, ATTR_CAP_COUNT
    jae .done
    bt r14d, r15d
    jnc .bit_nx

    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0207]
    mov [diag_req_code], rax
    lea rax, [em_unsup_attr]
    mov [diag_req_msg], rax
    mov rax, [hp_attr_ptrs + r15*8]
    mov [diag_req_subj_ptr], rax
    mov rax, [hp_attr_lens + r15*8]
    mov [diag_req_subj_len], rax
    mov eax, [hp_attr_offs + r15*4]
    mov [diag_req_off], eax
    mov eax, [hp_attr_spans + r15*4]
    mov [diag_req_span], eax
    lea rax, [el_not_on_ctrl]
    mov [diag_req_label], rax
    lea rbx, [ctrl_kind_names]
    mov rax, [rbx + r12*8]
    mov [diag_req_label_sfx], rax
    lea rbx, [attr_help_table]
    mov rax, [rbx + r15*8]
    mov [diag_req_help], rax
    call diag_emit

.bit_nx:
    inc r15d
    jmp .bit_lp
.done:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; html_parse_hex_color(rsi = ptr, rcx = len) -> eax = 0x00BBGGRR COLORREF (or -1 if invalid)
html_parse_hex_color:
    push rsi
    push rcx
    push rdx
    test rcx, rcx
    jz .hc_bad
    cmp byte [rsi], '#'
    jne .hc_chk0x
    inc rsi
    dec rcx
    jmp .hc_digs
.hc_chk0x:
    cmp rcx, 2
    jb .hc_bad
    cmp byte [rsi], '0'
    jne .hc_digs
    mov al, [rsi + 1]
    cmp al, 'x'
    je .hc_0x
    cmp al, 'X'
    jne .hc_digs
.hc_0x:
    add rsi, 2
    sub rcx, 2
.hc_digs:
    cmp rcx, 6
    jne .hc_bad
    xor eax, eax
    mov r8d, 6
.hc_lp:
    shl eax, 4
    movzx edx, byte [rsi]
    inc rsi
    cmp dl, '0'
    jb .hc_bad
    cmp dl, '9'
    jbe .hc_num
    cmp dl, 'A'
    jb .hc_bad
    cmp dl, 'F'
    jbe .hc_up
    cmp dl, 'a'
    jb .hc_bad
    cmp dl, 'f'
    ja .hc_bad
    sub dl, 'a' - 10
    jmp .hc_add
.hc_up:
    sub dl, 'A' - 10
    jmp .hc_add
.hc_num:
    sub dl, '0'
.hc_add:
    or eax, edx
    dec r8d
    jnz .hc_lp
    ; Swap R and B: 0x00RRGGBB -> 0x00BBGGRR (Win32 COLORREF)
    mov edx, eax
    and eax, 0x00FF00           ; keep G
    mov ecx, edx
    shr ecx, 16
    and ecx, 0xFF               ; R -> low byte
    or eax, ecx
    and edx, 0xFF
    shl edx, 16                 ; B -> high byte
    or eax, edx
    jmp .hc_ret
.hc_bad:
    mov eax, -1
.hc_ret:
    pop rdx
    pop rcx
    pop rsi
    ret

; html_peek_div_scrollable(): peeks ahead from rsi until '>' for 'scrollable' -> eax=1/0
html_peek_div_scrollable:
    push rsi
    push rcx
    push r8
    push r9
.pds_lp:
    cmp rsi, r12
    jae .pds_no
    mov al, [rsi]
    cmp al, '>'
    je .pds_no
    cmp al, 's'
    je .pds_try
    cmp al, 'S'
    je .pds_try
    inc rsi
    jmp .pds_lp
.pds_try:
    lea rax, [rsi + 10]
    cmp rax, r12
    ja .pds_no
    push rsi
    mov rcx, 10
    lea rdi, [ha_scrollable]
    call html_ieq
    pop rsi
    test eax, eax
    jnz .pds_yes
    inc rsi
    jmp .pds_lp
.pds_yes:
    mov eax, 1
    jmp .pds_ret
.pds_no:
    xor eax, eax
.pds_ret:
    pop r9
    pop r8
    pop rcx
    pop rsi
    ret

; Per-control attribute capability table (indexed by CTRL_* 0..34)
A_BASE = ATTR_ID or ATTR_GEOM or ATTR_LAYOUT or ATTR_TIP or ATTR_VISIBLE
ctrl_attr_caps:
    dd A_BASE or ATTR_TEXT or ATTR_STYLE                                                                                                         ; 0  CTRL_LBL (<h1>-<h3>/<label>)
    dd A_BASE or ATTR_TEXT or ATTR_SHIELD or ATTR_ONCLICK or ATTR_DISABLED or ATTR_STYLE                                                         ; 1  CTRL_BTN
    dd A_BASE or ATTR_TEXT or ATTR_VALUE or ATTR_ONCHANGE or ATTR_ONINPUT or ATTR_PLACEHOLDER or ATTR_DISABLED or ATTR_READONLY or ATTR_STYLE or ATTR_MINMAX ; 2 CTRL_IN
    dd A_BASE or ATTR_TEXT or ATTR_VALUE or ATTR_ONCHANGE or ATTR_ONINPUT or ATTR_PLACEHOLDER or ATTR_DISABLED or ATTR_READONLY or ATTR_STYLE    ; 3  CTRL_PASS
    dd A_BASE or ATTR_TEXT or ATTR_VALUE or ATTR_ONCHANGE or ATTR_ONINPUT or ATTR_DISABLED or ATTR_READONLY or ATTR_STYLE                        ; 4  CTRL_MEMO
    dd A_BASE or ATTR_TEXT or ATTR_CHECKED or ATTR_ONCLICK or ATTR_ONCHANGE or ATTR_DISABLED or ATTR_STYLE                                       ; 5  CTRL_CHK
    dd A_BASE or ATTR_TEXT or ATTR_CHECKED or ATTR_ONCLICK or ATTR_ONCHANGE or ATTR_DISABLED or ATTR_STYLE                                       ; 6  CTRL_RADIO
    dd A_BASE or ATTR_VALUE or ATTR_INDET or ATTR_MINMAX                                                                                         ; 7  CTRL_BAR
    dd A_BASE or ATTR_VALUE or ATTR_ONCHANGE or ATTR_DISABLED or ATTR_MINMAX                                                                     ; 8  CTRL_SLIDER
    dd A_BASE or ATTR_VALUE or ATTR_ONCHANGE or ATTR_ONDBL or ATTR_DISABLED or ATTR_MULTIPLE                                                     ; 9  CTRL_LIST
    dd A_BASE or ATTR_VALUE or ATTR_ONCHANGE or ATTR_ONINPUT or ATTR_DISABLED or ATTR_EDITABLE                                                   ; 10 CTRL_COMBO
    dd A_BASE or ATTR_TEXT or ATTR_STYLE                                                                                                         ; 11 CTRL_BOX
    dd ATTR_ID or ATTR_GEOM or ATTR_LAYOUT or ATTR_VISIBLE                                                                                       ; 12 CTRL_SEP (<hr>)
    dd A_BASE or ATTR_VALUE or ATTR_ONCHANGE or ATTR_DISABLED                                                                                    ; 13 CTRL_SCROLL
    dd ATTR_ID or ATTR_TEXT or ATTR_PARTS or ATTR_VISIBLE                                                                                        ; 14 CTRL_STATUS
    dd A_BASE or ATTR_VALUE or ATTR_ONCHANGE or ATTR_DISABLED                                                                                    ; 15 CTRL_TAB
    dd ATTR_ID or ATTR_VALUE or ATTR_DISABLED or ATTR_MINMAX or ATTR_VISIBLE                                                                     ; 16 CTRL_SPIN
    dd A_BASE or ATTR_VALUE or ATTR_ONCHANGE or ATTR_DISABLED or ATTR_MODE                                                                       ; 17 CTRL_DATE
    dd A_BASE or ATTR_VALUE or ATTR_ONCHANGE or ATTR_DISABLED                                                                                    ; 18 CTRL_CAL
    dd A_BASE or ATTR_ONCHANGE or ATTR_ONDBL or ATTR_DISABLED                                                                                    ; 19 CTRL_TREE
    dd A_BASE or ATTR_ONCHANGE or ATTR_ONDBL or ATTR_DISABLED or ATTR_COLS or ATTR_CHECKBOXES                                                    ; 20 CTRL_LVIEW
    dd A_BASE or ATTR_TEXT or ATTR_ONCLICK or ATTR_DISABLED                                                                                      ; 21 CTRL_LINK
    dd A_BASE or ATTR_VALUE or ATTR_DISABLED                                                                                                     ; 22 CTRL_IP
    dd A_BASE or ATTR_VALUE or ATTR_DISABLED                                                                                                     ; 23 CTRL_HOTKEY
    dd A_BASE or ATTR_SRC                                                                                                                        ; 24 CTRL_IMG
    dd A_BASE                                                                                                                                    ; 25 CTRL_CANVAS
    dd A_BASE or ATTR_TEXT or ATTR_VALUE or ATTR_ONCHANGE or ATTR_ONINPUT or ATTR_DISABLED or ATTR_READONLY or ATTR_STYLE                        ; 26 CTRL_RICHEDIT
    dd A_BASE                                                                                                                                    ; 27 CTRL_TOOLBAR
    dd A_BASE or ATTR_TEXT or ATTR_NOTE or ATTR_ONCLICK or ATTR_DISABLED or ATTR_SHIELD                                                          ; 28 CTRL_CMDLINK
    dd A_BASE or ATTR_TEXT or ATTR_ONCLICK or ATTR_DISABLED                                                                                      ; 29 CTRL_SPLITBTN
    dd A_BASE or ATTR_SCROLLABLE                                                                                                                 ; 30 CTRL_SCROLLVIEW
    dd A_BASE or ATTR_SPLIT or ATTR_VALUE                                                                                                        ; 31 CTRL_SPLITTER
    dd A_BASE or ATTR_BG                                                                                                                         ; 32 CTRL_PANEL
    dd A_BASE or ATTR_TEXT or ATTR_ONDROP or ATTR_DISABLED                                                                                       ; 33 CTRL_DROPZONE
    dd A_BASE or ATTR_TEXT or ATTR_VALUE or ATTR_CHECKED or ATTR_ONCLICK or ATTR_ONCHANGE or ATTR_DISABLED                                       ; 34 CTRL_TOGGLE

ctrl_kind_names:
    dq ckn_lbl, ckn_btn, ckn_in, ckn_pass, ckn_memo, ckn_chk, ckn_radio
    dq ckn_bar, ckn_slider, ckn_list, ckn_combo, ckn_box, ckn_sep, ckn_scroll
    dq ckn_status, ckn_tab, ckn_spin, ckn_date, ckn_cal, ckn_tree, ckn_lview
    dq ckn_link, ckn_ip, ckn_hotkey, ckn_img, ckn_canvas
    dq ckn_richedit, ckn_toolbar, ckn_cmdlink, ckn_splitbtn, ckn_scrollview, ckn_splitter
    dq ckn_panel, ckn_dropzone, ckn_toggle

ckn_lbl     db '<label>', 0
ckn_btn     db '<button>', 0
ckn_in      db '<input>', 0
ckn_pass    db '<password>', 0
ckn_memo    db '<textarea>', 0
ckn_chk     db '<checkbox>', 0
ckn_radio   db '<radio>', 0
ckn_bar     db '<progress>', 0
ckn_slider  db '<slider>', 0
ckn_list    db '<listbox>', 0
ckn_combo   db '<select>', 0
ckn_box     db '<group>', 0
ckn_sep     db '<hr>', 0
ckn_scroll  db '<scrollbar>', 0
ckn_status  db '<statusbar>', 0
ckn_tab     db '<tabs>', 0
ckn_spin    db '<spinner>', 0
ckn_date    db '<datepicker>', 0
ckn_cal     db '<calendar>', 0
ckn_tree    db '<tree>', 0
ckn_lview   db '<table>', 0
ckn_link    db '<a>', 0
ckn_ip      db '<ip>', 0
ckn_hotkey  db '<hotkey>', 0
ckn_img     db '<img>', 0
ckn_canvas  db '<canvas>', 0
ckn_richedit db '<richedit>', 0
ckn_toolbar db '<toolbar>', 0
ckn_cmdlink db '<commandlink>', 0
ckn_splitbtn db '<splitbutton>', 0
ckn_scrollview db '<scrollview>', 0
ckn_splitter db '<splitter>', 0
ckn_panel   db '<panel>', 0
ckn_dropzone db '<dropzone>', 0
ckn_toggle  db '<toggle>', 0

attr_help_table:
    dq 0                ; 0 ID
    dq ah_geom          ; 1 GEOM
    dq ah_layout        ; 2 LAYOUT
    dq ah_tip           ; 3 TIP
    dq ah_text          ; 4 TEXT
    dq ah_value         ; 5 VALUE
    dq ah_checked       ; 6 CHECKED
    dq ah_shield        ; 7 SHIELD
    dq ah_src           ; 8 SRC
    dq ah_type          ; 9 TYPE
    dq ah_onclick       ; 10 ONCLICK
    dq ah_onchange      ; 11 ONCHANGE
    dq ah_oninput       ; 12 ONINPUT
    dq ah_ondbl         ; 13 ONDBL
    dq ah_placeholder   ; 14 PLACEHOLDER
    dq ah_disabled      ; 15 DISABLED
    dq ah_readonly      ; 16 READONLY
    dq ah_style         ; 17 STYLE
    dq ah_indet         ; 18 INDET
    dq ah_cols          ; 19 COLS
    dq ah_note          ; 20 NOTE
    dq ah_minmax        ; 21 MINMAX
    dq ah_split         ; 22 SPLIT
    dq ah_scrollable    ; 23 SCROLLABLE
    dq ah_visible       ; 24 VISIBLE
    dq ah_editable      ; 25 EDITABLE
    dq ah_multiple      ; 26 MULTIPLE
    dq ah_checkboxes    ; 27 CHECKBOXES
    dq ah_bg            ; 28 BG
    dq ah_parts         ; 29 PARTS
    dq ah_ondrop        ; 30 ONDROP
    dq ah_mode          ; 31 MODE

ah_geom     db 'auto-positioned controls (<statusbar>, <spinner>) do not accept x/y/w/h', 0
ah_layout   db 'anchor/flex cannot be used on auto-docked controls', 0
ah_tip      db 'tooltips are not supported on <hr>, <statusbar>, or <spinner>', 0
ah_text     db 'this control does not display caption text', 0
ah_value    db 'value is supported on input, progress, slider, scrollbar, spinner, select, listbox, tabs, datepicker, calendar, toggle, splitter, ip, and hotkey', 0
ah_checked  db 'checked is only valid on <checkbox>, <radio>, and <toggle>', 0
ah_shield   db 'shield is only valid on <button> and <commandlink>', 0
ah_src      db 'src is only valid on <img>', 0
ah_type     db 'type is only valid on <input>', 0
ah_onclick  db 'onclick is only valid on <button>, <checkbox>, <radio>, <toggle>, <commandlink>, <splitbutton>, and <a>', 0
ah_onchange db 'onchange is only valid on interactive input, toggle, range, date, or list controls', 0
ah_oninput  db 'oninput is only valid on <input>, <password>, <textarea>, <richedit>, and <select editable>', 0
ah_ondbl    db 'ondblclick is only valid on <listbox>, <table>, and <tree>', 0
ah_placeholder db 'placeholder is only valid on <input> and <password>', 0
ah_disabled db 'disabled is only valid on interactive controls (not <label>, <progress>, <group>, <hr>, <statusbar>, <img>, or <canvas>)', 0
ah_readonly db 'readonly is only valid on <input>, <password>, <textarea>, and <richedit>', 0
ah_style    db 'bold, size, color, and align are only valid on text and form controls', 0
ah_indet    db 'indeterminate is only valid on <progress>', 0
ah_cols     db 'columns is only valid on <table>', 0
ah_note     db 'note is only valid on <commandlink>', 0
ah_minmax   db 'min/max are only valid on <input type="number">, <slider>, <progress>, and <spinner>', 0
ah_split    db 'split is only valid on <splitter>', 0
ah_scrollable db 'scrollable is only valid on <scrollview> or <div scrollable>', 0
ah_visible  db 'visible controls initial or reactive show/hide state', 0
ah_editable db 'editable is only valid on <select>', 0
ah_multiple db 'multiple is only valid on <listbox>', 0
ah_checkboxes db 'checkboxes is only valid on <table>', 0
ah_bg       db 'bg and border are only valid on <panel> or <card>', 0
ah_parts    db 'parts is only valid on <statusbar>', 0
ah_ondrop   db 'ondrop is only valid on <window> and <dropzone>', 0
ah_mode     db 'mode is only valid on <datepicker> (use mode="time")', 0

include 'es6_import.inc'
