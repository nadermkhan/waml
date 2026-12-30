; ============================================================================
; waml Compiler - Compile-Time Diagnostic, Static Safety & Debug Engine
;
; Grounded in compiler usability & diagnostics research:
;   - Barik et al. (ESEC/FSE 2018): Toulmin-structured explanations (Claim,
;     Evidence/Span, Note/Warrant, Resolution/Help)
;   - Barik et al. (ICSE 2017): Low cognitive load, clear visual hierarchy
;   - Becker et al. (ITiCSE 2019): Novice-friendly plain-language diagnostics
;   - Traver (Adv. HCI 2010): Bridging "what it says" vs "what it means"
;   - Marceau et al. (SIGCSE 2011): Exact source highlight spans & vocabulary
;   - Levenshtein (1966): Edit-distance "Did you mean?" typo recovery
; ============================================================================

; ANSI Escape Sequences (VT100 / Windows 10+ Console)
ansi_reset      db 27, '[0m', 0
ansi_bold_red   db 27, '[1;31m', 0
ansi_bold_yel   db 27, '[1;33m', 0
ansi_bold_cyn   db 27, '[1;36m', 0
ansi_bold_grn   db 27, '[1;32m', 0
ansi_bold_wht   db 27, '[1;37m', 0
ansi_bold_mag   db 27, '[1;35m', 0
ansi_dim        db 27, '[2m', 0

; ----------------------------------------------------------------------------
; Console Initialization & Low-level Printing Helpers
; ----------------------------------------------------------------------------
diag_init_console:
    push rbp
    mov rbp, rsp
    sub rsp, 0x30
    cmp dword [flag_no_color], 0
    jne .disable_color
    cmp dword [flag_force_color], 0
    jne .enable_color
    invoke GetStdHandle, STD_OUTPUT_HANDLE
    mov [rbp - 8], rax
    lea rdx, [rbp - 16]
    mov dword [rbp - 16], 0
    mov rcx, rax
    call [GetConsoleMode]
    test eax, eax
    jz .disable_color
    mov edx, [rbp - 16]
    or edx, 4                   ; ENABLE_VIRTUAL_TERMINAL_PROCESSING
    mov rcx, [rbp - 8]
    call [SetConsoleMode]
.enable_color:
    mov dword [use_color], 1
    jmp .done
.disable_color:
    mov dword [use_color], 0
.done:
    mov rsp, rbp
    pop rbp
    ret

print_ansi:
    cmp dword [use_color], 0
    je .noop
    jmp print_zstr
.noop:
    ret

; print_bytes(rcx = ptr, rdx = len)
print_bytes:
    push rbp
    mov rbp, rsp
    sub rsp, 0x40
    test rdx, rdx
    jz .done
    mov [rbp - 8], rcx
    mov [rbp - 16], rdx
    invoke GetStdHandle, STD_OUTPUT_HANDLE
    mov rcx, rax
    mov rdx, [rbp - 8]
    mov r8, [rbp - 16]
    lea r9, [rbp - 24]
    mov qword [rsp + 0x20], 0
    call [WriteFile]
.done:
    mov rsp, rbp
    pop rbp
    ret

; print_repeat_ch(cl = char, edx = count)
print_repeat_ch:
    push rbp
    mov rbp, rsp
    sub rsp, 0xA0
    cmp edx, 0
    jle .done
    cmp edx, 120
    jle .ok_cnt
    mov edx, 120
.ok_cnt:
    lea rdi, [rbp - 128]
    mov al, cl
    mov ecx, edx
    push rdx
    rep stosb
    pop rdx
    lea rcx, [rbp - 128]
    call print_bytes
.done:
    mov rsp, rbp
    pop rbp
    ret

; print_hex64(rcx = val) : prints 0xXXXXXXXX
print_hex64:
    push rbp
    mov rbp, rsp
    sub rsp, 0x40
    mov rax, rcx
    lea rdi, [rbp - 24]
    mov word [rdi], '0x'
    add rdi, 2
    mov ecx, 8
.lp:
    rol eax, 4
    mov edx, eax
    and edx, 0xF
    cmp dl, 9
    jbe .dig
    add dl, 'A' - 10
    jmp .st
.dig:
    add dl, '0'
.st:
    mov [rdi], dl
    inc rdi
    dec ecx
    jnz .lp
    mov byte [rdi], 0
    lea rcx, [rbp - 24]
    call print_zstr
    mov rsp, rbp
    pop rbp
    ret

; print_u64_pad(rcx = val, edx = width) : right-aligned decimal line number
print_u64_pad:
    push rbp
    mov rbp, rsp
    sub rsp, 0x50
    mov [rbp - 8], rdx          ; width
    lea rdx, [rbp - 40]
    call rt_itoa_core_blob      ; rax = digits ptr
    mov [rbp - 16], rax
    ; len
    xor r8d, r8d
.len_lp:
    cmp byte [rax + r8], 0
    je .got_l
    inc r8d
    jmp .len_lp
.got_l:
    mov edx, [rbp - 8]
    sub edx, r8d
    cmp edx, 0
    jle .no_pad
    mov cl, ' '
    call print_repeat_ch
.no_pad:
    mov rcx, [rbp - 16]
    call print_zstr
    mov rsp, rbp
    pop rbp
    ret

; ----------------------------------------------------------------------------
; Exact Byte Offset -> (Line, Col, PrevLine, CurLine, NextLine) Resolver
; diag_resolve_loc(ecx = src_off)
; ----------------------------------------------------------------------------
diag_resolve_loc:
    push rbx
    push rsi
    push rdi
    push r12
    push r13

    mov r12, [src_buf]
    mov r13, r12
    add r13, [src_len]

    mov eax, ecx
    cmp rax, [src_len]
    jbe .in_rng
    mov rax, [src_len]
.in_rng:
    lea rbx, [r12 + rax]        ; target ptr in src_buf

    mov rsi, r12                ; scan ptr
    mov r8d, 1                  ; line = 1
    mov r9, r12                 ; cur_line_start
    xor r10, r10                ; prev_line_start = 0

.scan_lp:
    cmp rsi, rbx
    jae .found
    cmp byte [rsi], 10
    jne .scan_next
    inc r8d
    mov r10, r9
    lea r9, [rsi + 1]
.scan_next:
    inc rsi
    jmp .scan_lp

.found:
    ; Strip leading UTF-8 BOM (EF BB BF) on line 1 so column & snippet align cleanly
    cmp r8d, 1
    jne .bom_done
    lea rax, [r9 + 3]
    cmp rax, r13
    ja .bom_done
    cmp byte [r9], 0xEF
    jne .bom_done
    cmp byte [r9 + 1], 0xBB
    jne .bom_done
    cmp byte [r9 + 2], 0xBF
    jne .bom_done
    add r9, 3
    cmp rbx, r9
    jae .bom_done
    mov rbx, r9
.bom_done:
    mov [diag_line], r8d
    mov rax, rbx
    sub rax, r9
    inc eax
    mov [diag_col], eax
    mov [diag_prev_start], r10
    mov [diag_cur_start], r9

    ; Find prev_line_end (if prev_start != 0)
    test r10, r10
    jz .no_prev
    mov rax, r9
    dec rax                     ; points to '\n'
    cmp rax, r10
    jbe .prev_ok
    cmp byte [rax - 1], 13
    jne .prev_ok
    dec rax
.prev_ok:
    mov [diag_prev_end], rax
    jmp .find_cur_end
.no_prev:
    mov qword [diag_prev_end], 0

.find_cur_end:
    mov rsi, r9
.ce_lp:
    cmp rsi, r13
    jae .ce_done
    cmp byte [rsi], 10
    je .ce_nl
    inc rsi
    jmp .ce_lp
.ce_nl:
    mov rax, rsi
    cmp rax, r9
    jbe .ce_store
    cmp byte [rax - 1], 13
    jne .ce_store
    dec rax
.ce_store:
    mov [diag_cur_end], rax
    ; Next line starts at rsi + 1
    lea rdi, [rsi + 1]
    cmp rdi, r13
    jae .no_next
    mov [diag_next_start], rdi
    mov rsi, rdi
.ne_lp:
    cmp rsi, r13
    jae .ne_done
    cmp byte [rsi], 10
    je .ne_done
    inc rsi
    jmp .ne_lp
.ne_done:
    mov rax, rsi
    cmp rax, rdi
    jbe .ne_store
    cmp byte [rax - 1], 13
    jne .ne_store
    dec rax
.ne_store:
    mov [diag_next_end], rax
    jmp .done

.ce_done:
    mov rax, rsi
    cmp rax, r9
    jbe .ce_eof_s
    cmp byte [rax - 1], 13
    jne .ce_eof_s
    dec rax
.ce_eof_s:
    mov [diag_cur_end], rax
.no_next:
    mov qword [diag_next_start], 0
    mov qword [diag_next_end], 0

.done:
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbx
    ret

; Helper: print source line replacing tabs with single spaces (so caret col aligns 1:1!)
; print_src_line(rcx = start_ptr, rdx = end_ptr)
print_src_line:
    push rbp
    mov rbp, rsp
    sub rsp, 0x30
    push rsi
    push rdi
    push rbx
    mov rsi, rcx
    mov rbx, rdx
    sub rbx, rcx
    cmp rbx, 0
    jle .done
    cmp rbx, 200
    jle .len_ok
    mov rbx, 200                ; cap very long lines cleanly
.len_ok:
    mov rdi, [diag_line_buf]
    xor ecx, ecx
.cp:
    cmp rcx, rbx
    jae .pr
    mov al, [rsi + rcx]
    cmp al, 9
    jne .not_tab
    mov al, ' '
.not_tab:
    mov [rdi + rcx], al
    inc rcx
    jmp .cp
.pr:
    mov rcx, rdi
    mov rdx, rbx
    call print_bytes
.done:
    pop rbx
    pop rdi
    pop rsi
    mov rsp, rbp
    pop rbp
    ret

; ----------------------------------------------------------------------------
; Core Vivid Toulmin Diagnostic Emitter: diag_emit()
; Reads diag_req_* fields, prints Rustc/Elm-style diagnostic with source snippet
; ----------------------------------------------------------------------------
diag_reset_req:
    mov dword [diag_req_sev], 1
    mov qword [diag_req_code], 0
    mov qword [diag_req_msg], 0
    mov qword [diag_req_subj_ptr], 0
    mov qword [diag_req_subj_len], 0
    mov dword [diag_req_off], 0
    mov dword [diag_req_span], 1
    mov qword [diag_req_label], 0
    mov qword [diag_req_label_sfx], 0
    mov qword [diag_req_note], 0
    mov dword [diag_req_note_line], 0
    mov qword [diag_req_help], 0
    mov qword [diag_req_sugg_ptr], 0
    mov qword [diag_req_sugg_len], 0
    ret

diag_emit:
    push rbx
    push r12
    push r13
    push r14

    cmp dword [diag_req_sev], 0
    je .is_warn
    inc dword [diag_err_count]
    cmp dword [diag_err_count], 20
    ja .ret_silent
    jmp .render
.is_warn:
    inc dword [diag_warn_count]
    cmp dword [flag_no_warn], 0
    jne .ret_silent
    cmp dword [diag_warn_count], 30
    ja .ret_silent

.render:
    ; Resolve line, col, context lines from diag_req_off
    mov ecx, [diag_req_off]
    call diag_resolve_loc

    ; In --json mode, record structured diagnostic silently instead of printing text
    cmp dword [flag_json], 0
    je .render_text
    mov eax, [jdiag_count]
    cmp eax, JDIAG_CAP
    jae .ret_silent
    imul rbx, rax, JDIAG_SIZE
    add rbx, [jdiag_buf]
    mov eax, [diag_req_sev]
    mov [rbx + 0], eax
    mov eax, [diag_line]
    mov [rbx + 4], eax
    mov eax, [diag_col]
    mov [rbx + 8], eax
    mov eax, [diag_req_span]
    test eax, eax
    jnz .jd_sp_ok
    mov eax, 1
.jd_sp_ok:
    mov [rbx + 12], eax
    mov rax, [diag_req_code]
    mov [rbx + 16], rax
    mov rax, [diag_req_msg]
    mov [rbx + 24], rax
    mov rax, [diag_req_subj_ptr]
    mov [rbx + 32], rax
    mov rax, [diag_req_subj_len]
    mov [rbx + 40], rax
    mov rax, [in_path_ptr]
    mov [rbx + 48], rax
    mov rax, [diag_req_label]
    mov [rbx + 56], rax
    mov rax, [diag_req_label_sfx]
    mov [rbx + 64], rax
    mov rax, [diag_req_help]
    mov [rbx + 72], rax
    mov rax, [diag_req_sugg_ptr]
    mov [rbx + 80], rax
    mov rax, [diag_req_sugg_len]
    mov [rbx + 88], rax
    inc dword [jdiag_count]
    jmp .ret_silent

.render_text:

    ; Compute gutter width (min 3, or 4/5 for large files)
    mov r12d, 3
    mov eax, [diag_line]
    inc eax
    cmp eax, 999
    jbe .gw_ok
    mov r12d, 4
    cmp eax, 9999
    jbe .gw_ok
    mov r12d, 5
.gw_ok:

    ; === 1. CLAIM: error[E0xxx]: message 'subject' ===
    cmp dword [diag_req_sev], 0
    je .hdr_warn
    lea rcx, [ansi_bold_red]
    call print_ansi
    lea rcx, [ds_error]
    call print_zstr
    jmp .hdr_code
.hdr_warn:
    lea rcx, [ansi_bold_yel]
    call print_ansi
    lea rcx, [ds_warning]
    call print_zstr
.hdr_code:
    mov rcx, [diag_req_code]
    test rcx, rcx
    jz .hdr_no_code
    lea rcx, [ds_lbrack]
    call print_zstr
    mov rcx, [diag_req_code]
    call print_zstr
    lea rcx, [ds_rbrack]
    call print_zstr
.hdr_no_code:
    lea rcx, [ansi_bold_wht]
    call print_ansi
    lea rcx, [ds_colon_sp]
    call print_zstr
    mov rcx, [diag_req_msg]
    call print_zstr
    cmp qword [diag_req_subj_len], 0
    je .hdr_nl
    lea rcx, [ds_sp_sq]
    call print_zstr
    mov rcx, [diag_req_subj_ptr]
    mov rdx, [diag_req_subj_len]
    call print_bytes
    lea rcx, [ds_sq]
    call print_zstr
.hdr_nl:
    lea rcx, [ansi_reset]
    call print_ansi
    lea rcx, [msg_crlf]
    call print_zstr

    ; === 2. LOCATION:   --> file.waml:line:col ===
    mov cl, ' '
    mov edx, r12d
    call print_repeat_ch
    lea rcx, [ansi_bold_cyn]
    call print_ansi
    lea rcx, [ds_arrow]
    call print_zstr
    lea rcx, [ansi_reset]
    call print_ansi
    mov rcx, [in_path_ptr]
    call print_zstr
    lea rcx, [ds_colon]
    call print_zstr
    mov ecx, [diag_line]
    call print_u64
    lea rcx, [ds_colon]
    call print_zstr
    mov ecx, [diag_col]
    call print_u64
    lea rcx, [msg_crlf]
    call print_zstr

    ; Empty gutter bar: "    |"
    mov cl, ' '
    lea edx, [r12d + 1]
    call print_repeat_ch
    lea rcx, [ansi_bold_cyn]
    call print_ansi
    lea rcx, [ds_bar_nl]
    call print_zstr
    lea rcx, [ansi_reset]
    call print_ansi

    ; === 3. Focused offending source line (Denny et al. CHI 2021 / Barik et al. ICSE 2017) ===
.cur_line:
    lea rcx, [ansi_bold_cyn]
    call print_ansi
    mov ecx, [diag_line]
    mov edx, r12d
    call print_u64_pad
    lea rcx, [ds_bar_sp]
    call print_zstr
    lea rcx, [ansi_bold_wht]
    call print_ansi
    mov rcx, [diag_cur_start]
    mov rdx, [diag_cur_end]
    call print_src_line
    lea rcx, [ansi_reset]
    call print_ansi
    lea rcx, [msg_crlf]
    call print_zstr

    ; === 3b. Caret span line: "    |     ^^^^^^ label" ===
    mov cl, ' '
    lea edx, [r12d + 1]
    call print_repeat_ch
    lea rcx, [ansi_bold_cyn]
    call print_ansi
    lea rcx, [ds_bar_sp_only]
    call print_zstr
    lea rcx, [ansi_reset]
    call print_ansi
    ; Leading spaces (col - 1)
    mov edx, [diag_col]
    dec edx
    mov cl, ' '
    call print_repeat_ch
    ; Color for carets
    cmp dword [diag_req_sev], 0
    je .caret_yel
    lea rcx, [ansi_bold_red]
    call print_ansi
    jmp .caret_draw
.caret_yel:
    lea rcx, [ansi_bold_yel]
    call print_ansi
.caret_draw:
    mov edx, [diag_req_span]
    cmp edx, 1
    jge .sp_min_ok
    mov edx, 1
.sp_min_ok:
    cmp edx, 64
    jle .sp_max_ok
    mov edx, 64
.sp_max_ok:
    mov cl, '^'
    call print_repeat_ch
    cmp qword [diag_req_label], 0
    je .caret_nl
    lea rcx, [ds_space]
    call print_zstr
    mov rcx, [diag_req_label]
    call print_zstr
    cmp qword [diag_req_label_sfx], 0
    je .caret_nl
    mov rcx, [diag_req_label_sfx]
    call print_zstr
.caret_nl:
    lea rcx, [ansi_reset]
    call print_ansi
    lea rcx, [msg_crlf]
    call print_zstr

.end_gutter:
    ; Only emit closing gutter separator if a note, help, or suggestion follows
    mov rax, [diag_req_note]
    or rax, [diag_req_help]
    or rax, [diag_req_sugg_len]
    test rax, rax
    jz .finish_blank
    mov cl, ' '
    lea edx, [r12d + 1]
    call print_repeat_ch
    lea rcx, [ansi_bold_cyn]
    call print_ansi
    lea rcx, [ds_bar_nl]
    call print_zstr
    lea rcx, [ansi_reset]
    call print_ansi

    ; === 4. WARRANT / NOTE ===
    cmp qword [diag_req_note], 0
    je .chk_help
    mov cl, ' '
    lea edx, [r12d + 1]
    call print_repeat_ch
    lea rcx, [ansi_bold_cyn]
    call print_ansi
    lea rcx, [ds_eq_note]
    call print_zstr
    lea rcx, [ansi_reset]
    call print_ansi
    mov rcx, [diag_req_note]
    call print_zstr
    cmp dword [diag_req_note_line], 0
    je .note_nl
    lea rcx, [ds_at_line]
    call print_zstr
    mov ecx, [diag_req_note_line]
    call print_u64
    lea rcx, [ds_rparen]
    call print_zstr
.note_nl:
    lea rcx, [msg_crlf]
    call print_zstr

    ; === 5. RESOLUTION / HELP ===
.chk_help:
    cmp qword [diag_req_help], 0
    je .chk_sugg
    mov cl, ' '
    lea edx, [r12d + 1]
    call print_repeat_ch
    lea rcx, [ansi_bold_grn]
    call print_ansi
    lea rcx, [ds_eq_help]
    call print_zstr
    lea rcx, [ansi_reset]
    call print_ansi
    mov rcx, [diag_req_help]
    call print_zstr
    lea rcx, [msg_crlf]
    call print_zstr

    ; === 6. LEVENSHTEIN "Did you mean '...'?" SUGGESTION ===
.chk_sugg:
    cmp qword [diag_req_sugg_len], 0
    je .finish_blank
    mov cl, ' '
    lea edx, [r12d + 1]
    call print_repeat_ch
    lea rcx, [ansi_bold_grn]
    call print_ansi
    lea rcx, [ds_eq_help]
    call print_zstr
    lea rcx, [ansi_reset]
    call print_ansi
    lea rcx, [ds_did_you_mean]
    call print_zstr
    lea rcx, [ansi_bold_grn]
    call print_ansi
    mov rcx, [diag_req_sugg_ptr]
    mov rdx, [diag_req_sugg_len]
    call print_bytes
    lea rcx, [ansi_reset]
    call print_ansi
    lea rcx, [ds_sq_q]
    call print_zstr
    lea rcx, [msg_crlf]
    call print_zstr

.finish_blank:
    lea rcx, [msg_crlf]
    call print_zstr

.ret_silent:
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; Helper: resolve 1-based line number from src_off without clobbering diag_req_*
; offset_to_line(ecx = src_off) -> eax = 1-based line
offset_to_line:
    push rsi
    push rdx
    mov rsi, [src_buf]
    mov eax, ecx
    cmp rax, [src_len]
    jbe .ok
    mov rax, [src_len]
.ok:
    lea rdx, [rsi + rax]
    mov eax, 1
.lp:
    cmp rsi, rdx
    jae .done
    cmp byte [rsi], 10
    jne .nx
    inc eax
.nx:
    inc rsi
    jmp .lp
.done:
    pop rdx
    pop rsi
    ret

; ----------------------------------------------------------------------------
; Levenshtein Edit Distance Engine (Case-Insensitive, Wagner-Fischer DP)
; levenshtein_dist(rsi = s1, rcx = l1, rdi = s2, rdx = l2) -> eax = distance
; ----------------------------------------------------------------------------
levenshtein_dist:
    push rbx
    push rbp
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15

    ; Clamp lengths to 60
    cmp rcx, 60
    jbe .l1_ok
    mov rcx, 60
.l1_ok:
    cmp rdx, 60
    jbe .l2_ok
    mov rdx, 60
.l2_ok:
    mov r12, rcx                ; len1
    mov r13, rdx                ; len2

    lea r14, [lev_row0]         ; prev row
    lea r15, [lev_row1]         ; cur row

    ; Initialize row0[j] = j for j = 0..len2
    xor eax, eax
.init_r0:
    cmp rax, r13
    ja .rows_loop_init
    mov [r14 + rax*4], eax
    inc rax
    jmp .init_r0

.rows_loop_init:
    mov r8, 1                   ; i = 1..len1
.outer_lp:
    cmp r8, r12
    ja .lev_done
    mov [r15], r8d              ; cur[0] = i
    movzx r10d, byte [rsi + r8 - 1]
    cmp r10b, 'A'
    jb .c1_ok
    cmp r10b, 'Z'
    ja .c1_ok
    add r10b, 32
.c1_ok:
    mov r9, 1                   ; j = 1..len2
.inner_lp:
    cmp r9, r13
    ja .swap_rows
    movzx r11d, byte [rdi + r9 - 1]
    cmp r11b, 'A'
    jb .c2_ok
    cmp r11b, 'Z'
    ja .c2_ok
    add r11b, 32
.c2_ok:
    ; cost = (c1 == c2) ? 0 : 1
    xor ebx, ebx
    cmp r10b, r11b
    je .cost_ok
    mov ebx, 1
.cost_ok:
    ; del = prev[j] + 1
    mov eax, [r14 + r9*4]
    inc eax
    ; ins = cur[j-1] + 1
    mov ebp, [r15 + r9*4 - 4]
    inc ebp
    cmp ebp, eax
    jge .chk_sub
    mov eax, ebp
.chk_sub:
    ; sub = prev[j-1] + cost
    mov ebp, [r14 + r9*4 - 4]
    add ebp, ebx
    cmp ebp, eax
    jge .store_cell
    mov eax, ebp
.store_cell:
    mov [r15 + r9*4], eax
    inc r9
    jmp .inner_lp

.swap_rows:
    xchg r14, r15
    inc r8
    jmp .outer_lp

.lev_done:
    mov eax, [r14 + r13*4]
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rbp
    pop rbx
    ret

; Helper: test candidate (rdi=cand_ptr, rdx=cand_len) against target (rsi, rcx)
; Updates [sugg_best_dist], [sugg_best_ptr], [sugg_best_len]
sugg_try_cand:
    push rax
    call levenshtein_dist
    cmp eax, [sugg_best_dist]
    jge .no_imp
    mov [sugg_best_dist], eax
    mov [sugg_best_ptr], rdi
    mov [sugg_best_len], rdx
.no_imp:
    pop rax
    ret

; Helper: try a null-terminated table of zstrs (rbx = table of zstrs ending with 0 byte)
sugg_scan_zlist:
    push rbx
    push rdi
    push rdx
.lp:
    cmp byte [rbx], 0
    je .done
    mov rdi, rbx
    xor rdx, rdx
.ln:
    cmp byte [rdi + rdx], 0
    je .got
    inc rdx
    jmp .ln
.got:
    call sugg_try_cand
    lea rbx, [rdi + rdx + 1]
    jmp .lp
.done:
    pop rdx
    pop rdi
    pop rbx
    ret

; Helper: initialize suggestion threshold (Kohn 2019 / rustc signal-to-noise scaling)
;   len <= 1 -> 0 (no bogus matches like 'z' -> 'ok')
;   len 2..3 -> max dist 1 (< 2)
;   len 4..6 -> max dist 2 (< 3)
;   len >= 7 -> max dist 3 (< 4)
sugg_init:
    xor eax, eax
    cmp rcx, 2
    jb .s_ok
    mov eax, 2
    cmp rcx, 4
    jb .s_ok
    mov eax, 3
    cmp rcx, 7
    jb .s_ok
    mov eax, 4
.s_ok:
    mov [sugg_best_dist], eax
    mov qword [sugg_best_ptr], 0
    mov qword [sugg_best_len], 0
    ret

sugg_apply_to_req:
    mov rax, [sugg_best_ptr]
    mov [diag_req_sugg_ptr], rax
    mov rax, [sugg_best_len]
    mov [diag_req_sugg_len], rax
    ret

; 1. Suggest closest HTML tag (rsi=bad_tag, rcx=len)
suggest_html_tag:
    push rbx
    call sugg_init
    lea rbx, [sugg_list_tags]
    call sugg_scan_zlist
    call sugg_apply_to_req
    pop rbx
    ret

; 2. Suggest closest HTML attribute (rsi=bad_attr, rcx=len)
suggest_html_attr:
    push rbx
    call sugg_init
    lea rbx, [sugg_list_attrs]
    call sugg_scan_zlist
    call sugg_apply_to_req
    pop rbx
    ret

; 3. Suggest closest <input type="...">
suggest_input_type:
    push rbx
    call sugg_init
    lea rbx, [sugg_list_types]
    call sugg_scan_zlist
    call sugg_apply_to_req
    pop rbx
    ret

; 4. Suggest closest variable OR HTML control id (rsi=name, rcx=len)
suggest_var_or_ctrl:
    push rbx
    push r12
    push rdi
    push rdx
    call sugg_init
    ; Scan sym_table (current scope + global)
    xor r12, r12
.sv_lp:
    cmp r12, [sym_count]
    jae .sc_start
    imul rbx, r12, SYM_SIZE
    add rbx, [sym_table]
    mov eax, [rbx + SYM.scope]
    test eax, eax
    jz .sv_try
    cmp eax, [cur_scope]
    jne .sv_nx
.sv_try:
    mov rdi, [rbx + SYM.name_ptr]
    mov rdx, [rbx + SYM.name_len]
    call sugg_try_cand
.sv_nx:
    inc r12
    jmp .sv_lp
.sc_start:
    xor r12, r12
.sc_lp:
    cmp r12, [ctrl_count]
    jae .sg_objs
    imul rbx, r12, CTRL_SIZE
    add rbx, [ctrl_table]
    mov rdi, [rbx + CTRL.name_ptr]
    test rdi, rdi
    jz .sc_nx
    mov rdx, [rbx + CTRL.name_len]
    call sugg_try_cand
.sc_nx:
    inc r12
    jmp .sc_lp
.sg_objs:
    lea rbx, [sugg_list_objs]
    call sugg_scan_zlist
    call sugg_apply_to_req
    pop rdx
    pop rdi
    pop r12
    pop rbx
    ret

; 5. Suggest closest function (user functions + JS builtins)
suggest_func:
    push rbx
    push r12
    push rdi
    push rdx
    call sugg_init
    xor r12, r12
.sf_lp:
    cmp r12, [fn_count]
    jae .sf_bi
    imul rbx, r12, FN_SIZE
    add rbx, [fn_table]
    cmp dword [rbx + FN.defined], 0
    je .sf_nx
    mov rdi, [rbx + FN.name_ptr]
    mov rdx, [rbx + FN.name_len]
    call sugg_try_cand
.sf_nx:
    inc r12
    jmp .sf_lp
.sf_bi:
    lea rbx, [sugg_list_builtins]
    call sugg_scan_zlist
    call sugg_apply_to_req
    pop rdx
    pop rdi
    pop r12
    pop rbx
    ret

; 6. Suggest closest DOM property or method
suggest_member:
    push rbx
    call sugg_init
    lea rbx, [sugg_list_members]
    call sugg_scan_zlist
    call sugg_apply_to_req
    pop rbx
    ret

; 7. Suggest closest field ONLY within a specific struct (ecx = struct_idx, rsi = ptr, rdx = len)
suggest_struct_field:
    push rbx
    push r12
    push r13
    push r14
    push rdi
    push rcx
    cmp ecx, 0
    jl .done
    movsxd r12, ecx
    cmp r12, [struct_count]
    jae .done
    mov rcx, rdx                ; rcx = len for sugg_init / sugg_try_cand
    call sugg_init
    imul rbx, r12, STRUCT_SIZE
    add rbx, [struct_table]
    mov r13d, [rbx + STRUCT.first_f]
    mov r14d, [rbx + STRUCT.f_count]
.lp:
    test r14d, r14d
    jz .apply
    imul rbx, r13, FIELD_SIZE
    add rbx, [field_table]
    mov rdi, [rbx + FIELD.name_ptr]
    mov rdx, [rbx + FIELD.name_len]
    call sugg_try_cand
    inc r13d
    dec r14d
    jmp .lp
.apply:
    call sugg_apply_to_req
.done:
    pop rcx
    pop rdi
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; ----------------------------------------------------------------------------
; Compile-Time Static Safety & Warning Pass: run_static_analysis()
; Checks:
;   E0303: Undefined functions (forward-called but never defined)
;   W0101: Control bounds outside <window> client area
;   W0102: Zero/negative control width or height
;   W0103: Unused variables (declared but never read)
;   W0104: Unused functions (defined but never called)
;   W0106: Interactive <button> with no onclick handler
;   W0108: Variable name shadows an HTML control id
; ----------------------------------------------------------------------------
run_static_analysis:
    push rbx
    push r12
    push r13
    push r14

    ; 1. Check for undefined functions (E0303) and unused functions (W0104)
    xor r12, r12
.fn_lp:
    cmp r12, [fn_count]
    jae .fn_done
    imul rbx, r12, FN_SIZE
    add rbx, [fn_table]
    cmp dword [rbx + FN.defined], 0
    jne .fn_chk_unused
    ; E0303: Undefined function!
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0303]
    mov [diag_req_code], rax
    lea rax, [em_undef_fn]
    mov [diag_req_msg], rax
    mov rax, [rbx + FN.name_ptr]
    mov [diag_req_subj_ptr], rax
    mov rax, [rbx + FN.name_len]
    mov [diag_req_subj_len], rax
    mov eax, [rbx + FN.decl_off]
    mov [diag_req_off], eax
    mov eax, dword [rbx + FN.name_len]
    mov [diag_req_span], eax
    lea rax, [el_not_defined]
    mov [diag_req_label], rax
    lea rax, [en_fn_decl]
    mov [diag_req_note], rax
    mov rsi, [rbx + FN.name_ptr]
    mov rcx, [rbx + FN.name_len]
    call suggest_func
    call diag_emit
    jmp .fn_nx
.fn_chk_unused:
    cmp dword [rbx + FN.call_count], 0
    jne .fn_nx
    ; Skip unused-function warning for imported module library functions
    mov rax, [rbx + FN.name_ptr]
    cmp rax, [src_buf]
    jb .fn_nx
    mov rdx, [src_buf]
    add rdx, [src_len]
    cmp rax, rdx
    jae .fn_nx
    call diag_reset_req
    mov dword [diag_req_sev], 0
    lea rax, [wc_W0104]
    mov [diag_req_code], rax
    lea rax, [wm_unused_fn]
    mov [diag_req_msg], rax
    mov rax, [rbx + FN.name_ptr]
    mov [diag_req_subj_ptr], rax
    mov rax, [rbx + FN.name_len]
    mov [diag_req_subj_len], rax
    mov eax, [rbx + FN.decl_off]
    mov [diag_req_off], eax
    mov eax, dword [rbx + FN.name_len]
    mov [diag_req_span], eax
    lea rax, [el_never_called]
    mov [diag_req_label], rax
    call diag_emit
.fn_nx:
    inc r12
    jmp .fn_lp
.fn_done:

    ; 2. Check unused variables (W0103) and variable/control id shadowing (W0108)
    xor r12, r12
.sym_lp:
    cmp r12, [sym_count]
    jae .sym_done
    imul rbx, r12, SYM_SIZE
    add rbx, [sym_table]
    ; Skip function parameters? No, check read_count == 0 on all vars (skip loop counters? they are read in cond!)
    cmp dword [rbx + SYM.read_count], 0
    jne .sym_chk_shad
    ; Skip unused-variable warning for imported module internals
    mov rax, [rbx + SYM.name_ptr]
    cmp rax, [src_buf]
    jb .sym_chk_shad
    mov rdx, [src_buf]
    add rdx, [src_len]
    cmp rax, rdx
    jae .sym_chk_shad
    call diag_reset_req
    mov dword [diag_req_sev], 0
    lea rax, [wc_W0103]
    mov [diag_req_code], rax
    lea rax, [wm_unused_var]
    mov [diag_req_msg], rax
    mov rax, [rbx + SYM.name_ptr]
    mov [diag_req_subj_ptr], rax
    mov rax, [rbx + SYM.name_len]
    mov [diag_req_subj_len], rax
    mov eax, [rbx + SYM.decl_off]
    mov [diag_req_off], eax
    mov eax, dword [rbx + SYM.name_len]
    mov [diag_req_span], eax
    lea rax, [el_never_read]
    mov [diag_req_label], rax
    call diag_emit
.sym_chk_shad:
    ; Check if variable name collides with an HTML control id
    mov rsi, [rbx + SYM.name_ptr]
    mov rcx, [rbx + SYM.name_len]
    call find_ctrl
    test rax, rax
    jz .sym_nx
    mov r13, rax                ; CTRL*
    call diag_reset_req
    mov dword [diag_req_sev], 0
    lea rax, [wc_W0108]
    mov [diag_req_code], rax
    lea rax, [wm_shadow_ctrl]
    mov [diag_req_msg], rax
    mov rax, [rbx + SYM.name_ptr]
    mov [diag_req_subj_ptr], rax
    mov rax, [rbx + SYM.name_len]
    mov [diag_req_subj_len], rax
    mov eax, [rbx + SYM.decl_off]
    mov [diag_req_off], eax
    mov eax, dword [rbx + SYM.name_len]
    mov [diag_req_span], eax
    lea rax, [el_shadows_id]
    mov [diag_req_label], rax
    mov ecx, [r13 + CTRL.src_off]
    call offset_to_line
    mov [diag_req_note_line], eax
    lea rax, [wn_ctrl_decl]
    mov [diag_req_note], rax
    lea rax, [wh_rename_var]
    mov [diag_req_help], rax
    call diag_emit
.sym_nx:
    inc r12
    jmp .sym_lp
.sym_done:

    ; 3. Check UI controls: geometry bounds (W0101), invalid size (W0102), button without onclick (W0106)
    cmp dword [has_win], 0
    je .ctrl_done
    xor r12, r12
.ctrl_lp:
    cmp r12, [ctrl_count]
    jae .ctrl_done
    imul rbx, r12, CTRL_SIZE
    add rbx, [ctrl_table]
    mov eax, [rbx + CTRL.kind]

    ; Skip geometry checks for auto-docked statusbar & auto-buddied spinner
    cmp eax, CTRL_STATUS
    je .c_chk_btn
    cmp eax, CTRL_SPIN
    je .c_chk_btn

    ; W0102: Zero/negative size
    cmp dword [rbx + CTRL.w], 0
    jle .c_bad_sz
    cmp dword [rbx + CTRL.h], 0
    jg .c_chk_bounds
.c_bad_sz:
    call diag_reset_req
    mov dword [diag_req_sev], 0
    lea rax, [wc_W0102]
    mov [diag_req_code], rax
    lea rax, [wm_ctrl_size]
    mov [diag_req_msg], rax
    mov eax, [rbx + CTRL.src_off]
    mov [diag_req_off], eax
    mov eax, [rbx + CTRL.src_span]
    mov [diag_req_span], eax
    lea rax, [el_zero_size]
    mov [diag_req_label], rax
    lea rax, [wh_ctrl_size]
    mov [diag_req_help], rax
    call diag_emit
    jmp .c_chk_btn

.c_chk_bounds:
    ; Skip main-window bounds check for controls owned by a <dialog> sub-window
    cmp dword [rbx + CTRL.owner_dlg], 0
    jne .c_chk_btn
    ; W0101: Negative x/y or x+w > win_w or (non-combo) y+h > win_h
    cmp dword [rbx + CTRL.x], 0
    jl .c_oob
    cmp dword [rbx + CTRL.y], 0
    jl .c_oob
    mov eax, [rbx + CTRL.x]
    add eax, [rbx + CTRL.w]
    cmp eax, [win_w]
    jg .c_oob
    cmp dword [rbx + CTRL.kind], CTRL_COMBO
    je .c_chk_btn               ; ComboBox height includes dropdown popup list!
    mov eax, [rbx + CTRL.y]
    add eax, [rbx + CTRL.h]
    cmp eax, [win_h]
    jle .c_chk_btn
.c_oob:
    call diag_reset_req
    mov dword [diag_req_sev], 0
    lea rax, [wc_W0101]
    mov [diag_req_code], rax
    lea rax, [wm_ctrl_oob]
    mov [diag_req_msg], rax
    mov eax, [rbx + CTRL.src_off]
    mov [diag_req_off], eax
    mov eax, [rbx + CTRL.src_span]
    mov [diag_req_span], eax
    lea rax, [el_ctrl_oob]
    mov [diag_req_label], rax
    lea rax, [wh_ctrl_oob]
    mov [diag_req_help], rax
    call diag_emit

.c_chk_btn:
    cmp dword [rbx + CTRL.kind], CTRL_BTN
    jne .ctrl_nx
    cmp dword [rbx + CTRL.has_handler], 0
    jne .ctrl_nx
    call diag_reset_req
    mov dword [diag_req_sev], 0
    lea rax, [wc_W0106]
    mov [diag_req_code], rax
    lea rax, [wm_btn_no_click]
    mov [diag_req_msg], rax
    mov eax, [rbx + CTRL.src_off]
    mov [diag_req_off], eax
    mov eax, [rbx + CTRL.src_span]
    mov [diag_req_span], eax
    lea rax, [el_no_onclick]
    mov [diag_req_label], rax
    call diag_emit

.ctrl_nx:
    inc r12
    jmp .ctrl_lp
.ctrl_done:

    ; 4. Least-Privilege UAC Static Analysis (W0110 - Saltzer & Schroeder 1975 / Motiee et al. SOUPS 2010)
    cmp dword [uac_level], UAC_ADMIN
    jne .uac_lp_ok
    call diag_reset_req
    mov dword [diag_req_sev], 0
    lea rax, [wc_W0110]
    mov [diag_req_code], rax
    lea rax, [wm_uac_admin]
    mov [diag_req_msg], rax
    mov eax, [uac_src_off]
    mov [diag_req_off], eax
    mov dword [diag_req_span], 5
    lea rax, [el_uac_admin]
    mov [diag_req_label], rax
    lea rax, [wh_uac_admin]
    mov [diag_req_help], rax
    call diag_emit
.uac_lp_ok:

    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; ----------------------------------------------------------------------------
; Print Diagnostic Summary & Abort if Errors (or --Werror with warnings)
; ----------------------------------------------------------------------------
diag_check_abort:
    push rbp
    mov rbp, rsp
    sub rsp, 0x30
    mov eax, [diag_err_count]
    cmp dword [flag_werror], 0
    je .chk_e
    add eax, [diag_warn_count]
.chk_e:
    test eax, eax
    jz .ok
    cmp dword [flag_json], 0
    je .ab_text
    call dump_json_report
    invoke ExitProcess, 1
.ab_text:

    lea rcx, [ansi_bold_red]
    call print_ansi
    lea rcx, [ds_abort_pre]
    call print_zstr
    lea rcx, [ansi_reset]
    call print_ansi
    mov ecx, [diag_err_count]
    call print_u64
    cmp dword [diag_err_count], 1
    je .ab_e1
    lea rcx, [ds_abort_errs]
    jmp .ab_ep
.ab_e1:
    lea rcx, [ds_abort_err1]
.ab_ep:
    call print_zstr
    cmp dword [diag_warn_count], 0
    je .ab_nl
    lea rcx, [ds_comma_sp]
    call print_zstr
    mov ecx, [diag_warn_count]
    call print_u64
    cmp dword [diag_warn_count], 1
    je .ab_w1
    lea rcx, [ds_abort_warns]
    jmp .ab_wp
.ab_w1:
    lea rcx, [ds_abort_warn1]
.ab_wp:
    call print_zstr
.ab_nl:
    lea rcx, [msg_crlf]
    call print_zstr
    invoke ExitProcess, 1
.ok:
    mov rsp, rbp
    pop rbp
    ret

; ----------------------------------------------------------------------------
; Ultra-Level Compile-Time Debug Inspector (--debug)
; Dumps Control Tree, Symbol Table, Function Table & PE64 Section Memory Map
; ----------------------------------------------------------------------------
dump_debug_report:
    push rbx
    push r12
    push r13

    lea rcx, [ansi_bold_mag]
    call print_ansi
    lea rcx, [dbg_banner]
    call print_zstr
    lea rcx, [ansi_reset]
    call print_ansi

    ; Summary counts
    lea rcx, [dbg_src]
    call print_zstr
    mov rcx, [src_len]
    call print_u64
    lea rcx, [dbg_ctrls]
    call print_zstr
    mov rcx, [ctrl_count]
    call print_u64
    lea rcx, [dbg_syms]
    call print_zstr
    mov rcx, [sym_count]
    call print_u64
    lea rcx, [dbg_fns]
    call print_zstr
    mov rcx, [fn_count]
    call print_u64
    lea rcx, [dbg_fixups]
    call print_zstr
    mov rcx, [fixup_count]
    call print_u64
    lea rcx, [msg_crlf]
    call print_zstr

    ; 1. Controls table
    cmp qword [ctrl_count], 0
    je .dbg_syms_sec
    lea rcx, [ansi_bold_cyn]
    call print_ansi
    lea rcx, [dbg_h_ctrls]
    call print_zstr
    lea rcx, [ansi_reset]
    call print_ansi
    xor r12, r12
.dc_lp:
    cmp r12, [ctrl_count]
    jae .dbg_syms_sec
    imul rbx, r12, CTRL_SIZE
    add rbx, [ctrl_table]
    lea rcx, [dbg_sp2]
    call print_zstr
    mov ecx, [rbx + CTRL.id]
    call print_u64
    lea rcx, [dbg_tab_id]
    call print_zstr
    cmp qword [rbx + CTRL.name_len], 0
    je .dc_anon
    mov rcx, [rbx + CTRL.name_ptr]
    mov rdx, [rbx + CTRL.name_len]
    call print_bytes
    jmp .dc_kind
.dc_anon:
    lea rcx, [dbg_anon]
    call print_zstr
.dc_kind:
    lea rcx, [dbg_kind_pre]
    call print_zstr
    mov ecx, [rbx + CTRL.kind]
    call print_u64
    lea rcx, [dbg_rect_pre]
    call print_zstr
    mov ecx, [rbx + CTRL.x]
    call print_u64
    lea rcx, [dbg_comma]
    call print_zstr
    mov ecx, [rbx + CTRL.y]
    call print_u64
    lea rcx, [dbg_comma]
    call print_zstr
    mov ecx, [rbx + CTRL.w]
    call print_u64
    lea rcx, [dbg_comma]
    call print_zstr
    mov ecx, [rbx + CTRL.h]
    call print_u64
    lea rcx, [ds_rparen]
    call print_zstr
    cmp dword [rbx + CTRL.has_handler], 0
    je .dc_nl
    lea rcx, [dbg_hdl_pre]
    call print_zstr
    mov eax, [rbx + CTRL.handler_off]
    add rax, [pe_rva_text]
    mov rcx, rax
    call print_hex64
.dc_nl:
    lea rcx, [msg_crlf]
    call print_zstr
    inc r12
    jmp .dc_lp

    ; 2. Symbol Table
.dbg_syms_sec:
    cmp qword [sym_count], 0
    je .dbg_fns_sec
    lea rcx, [ansi_bold_cyn]
    call print_ansi
    lea rcx, [dbg_h_syms]
    call print_zstr
    lea rcx, [ansi_reset]
    call print_ansi
    xor r12, r12
.ds_lp:
    cmp r12, [sym_count]
    jae .dbg_fns_sec
    imul rbx, r12, SYM_SIZE
    add rbx, [sym_table]
    lea rcx, [dbg_sp2]
    call print_zstr
    mov rcx, [rbx + SYM.name_ptr]
    mov rdx, [rbx + SYM.name_len]
    call print_bytes
    lea rcx, [dbg_col_sp]
    call print_zstr
    mov eax, [rbx + SYM.vtype]
    cmp eax, VAL_STR
    je .ds_str
    cmp eax, VAL_BOOL
    je .ds_bool
    cmp eax, VAL_ARRAY
    je .ds_arr
    cmp eax, VAL_MAP
    je .ds_map
    cmp eax, VAL_PTR
    je .ds_ptr
    cmp eax, VAL_FLOAT
    je .ds_flt
    cmp eax, VAL_STRUCT
    je .ds_strct
    lea rcx, [dbg_t_int]
    jmp .ds_tp
.ds_str:
    lea rcx, [dbg_t_str]
    jmp .ds_tp
.ds_bool:
    lea rcx, [dbg_t_bool]
    jmp .ds_tp
.ds_arr:
    lea rcx, [dbg_t_arr]
    jmp .ds_tp
.ds_map:
    lea rcx, [dbg_t_map]
    jmp .ds_tp
.ds_ptr:
    lea rcx, [dbg_t_ptr]
    jmp .ds_tp
.ds_flt:
    lea rcx, [dbg_t_float]
    jmp .ds_tp
.ds_strct:
    lea rcx, [dbg_t_struct]
.ds_tp:
    call print_zstr
    cmp dword [rbx + SYM.is_nullable], 0
    je .ds_nn
    lea rcx, [dbg_qmark]
    call print_zstr
.ds_nn:
    cmp dword [rbx + SYM.is_const], 0
    je .ds_mut
    lea rcx, [dbg_const]
    call print_zstr
.ds_mut:
    cmp dword [rbx + SYM.is_local], 0
    je .ds_glob
    lea rcx, [dbg_loc_rbp]
    call print_zstr
    mov rcx, [rbx + SYM.offset]
    call print_u64
    lea rcx, [ds_rbrack]
    call print_zstr
    jmp .ds_rd
.ds_glob:
    lea rcx, [dbg_glob_rva]
    call print_zstr
    mov rcx, [rbx + SYM.offset]
    add rcx, [pe_rva_data]
    call print_hex64
.ds_rd:
    lea rcx, [dbg_reads]
    call print_zstr
    mov ecx, [rbx + SYM.read_count]
    call print_u64
    lea rcx, [msg_crlf]
    call print_zstr
    inc r12
    jmp .ds_lp

    ; 3. Function Table
.dbg_fns_sec:
    cmp qword [fn_count], 0
    je .dbg_pe_sec
    lea rcx, [ansi_bold_cyn]
    call print_ansi
    lea rcx, [dbg_h_fns]
    call print_zstr
    lea rcx, [ansi_reset]
    call print_ansi
    xor r12, r12
.df_lp:
    cmp r12, [fn_count]
    jae .dbg_pe_sec
    imul rbx, r12, FN_SIZE
    add rbx, [fn_table]
    lea rcx, [dbg_sp2]
    call print_zstr
    mov rcx, [rbx + FN.name_ptr]
    mov rdx, [rbx + FN.name_len]
    call print_bytes
    lea rcx, [dbg_params]
    call print_zstr
    mov ecx, [rbx + FN.param_count]
    call print_u64
    lea rcx, [dbg_rva_pre]
    call print_zstr
    mov eax, [rbx + FN.text_off]
    add rax, [pe_rva_text]
    mov rcx, rax
    call print_hex64
    lea rcx, [dbg_calls]
    call print_zstr
    mov ecx, [rbx + FN.call_count]
    call print_u64
    lea rcx, [msg_crlf]
    call print_zstr
    inc r12
    jmp .df_lp

    ; 4. PE64 Section Memory Map
.dbg_pe_sec:
    cmp dword [flag_check_only], 0
    jne .dbg_end
    lea rcx, [ansi_bold_cyn]
    call print_ansi
    lea rcx, [dbg_h_pe]
    call print_zstr
    lea rcx, [ansi_reset]
    call print_ansi
    lea rcx, [dbg_s_text]
    call print_zstr
    mov rcx, [pe_rva_text]
    call print_hex64
    lea rcx, [dbg_sz]
    call print_zstr
    mov rcx, [text_len]
    call print_u64
    lea rcx, [msg_crlf]
    call print_zstr

    lea rcx, [dbg_s_rdata]
    call print_zstr
    mov rcx, [pe_rva_rdata]
    call print_hex64
    lea rcx, [dbg_sz]
    call print_zstr
    mov rcx, [rdata_len]
    call print_u64
    lea rcx, [msg_crlf]
    call print_zstr

    lea rcx, [dbg_s_data]
    call print_zstr
    mov rcx, [pe_rva_data]
    call print_hex64
    lea rcx, [dbg_sz]
    call print_zstr
    mov rcx, [data_virt_len]
    call print_u64
    lea rcx, [msg_crlf]
    call print_zstr

    lea rcx, [dbg_s_rsrc]
    call print_zstr
    mov rcx, [pe_rva_rsrc]
    call print_hex64
    lea rcx, [dbg_sz]
    call print_zstr
    mov rcx, [rsrc_len]
    call print_u64
    lea rcx, [msg_crlf]
    call print_zstr

    lea rcx, [dbg_s_entry]
    call print_zstr
    lea rbx, [rt_offsets]
    mov rcx, [rbx + RT_START*8]
    add rcx, [pe_rva_text]
    call print_hex64
    lea rcx, [msg_crlf]
    call print_zstr

.dbg_end:
    pop r13
    pop r12
    pop rbx
    ret

; ----------------------------------------------------------------------------
; Compiler-Backed IDE JSON Report (--check --json, Erdweg et al. SLE 2013)
; Emits valid JSON with diagnostics, controls (+17-bit caps), structs, functions,
; and symbols (including inferred struct names and element types).
; ----------------------------------------------------------------------------

; print_json_bytes(rcx = ptr, rdx = len) -> prints JSON-quoted escaped string
print_json_bytes:
    push rbx
    push rsi
    push rdi
    push r12
    push r13
    mov rsi, rcx
    mov r12, rdx
    lea rcx, [jsn_q]
    call print_zstr
    test rsi, rsi
    jz .pjb_end
    test r12, r12
    jz .pjb_end
    xor r13, r13
.pjb_lp:
    cmp r13, r12
    jae .pjb_end
    movzx eax, byte [rsi + r13]
    cmp al, '"'
    je .esc_q
    cmp al, '\'
    je .esc_bs
    cmp al, 10
    je .esc_n
    cmp al, 13
    je .esc_r
    cmp al, 9
    je .esc_t
    cmp al, 0x20
    jb .pjb_nx
    lea rcx, [rsi + r13]
    mov rdx, 1
    call print_bytes
    jmp .pjb_nx
.esc_q:
    lea rcx, [jsn_esc_q]
    call print_zstr
    jmp .pjb_nx
.esc_bs:
    lea rcx, [jsn_esc_bs]
    call print_zstr
    jmp .pjb_nx
.esc_n:
    lea rcx, [jsn_esc_n]
    call print_zstr
    jmp .pjb_nx
.esc_r:
    lea rcx, [jsn_esc_r]
    call print_zstr
    jmp .pjb_nx
.esc_t:
    lea rcx, [jsn_esc_t]
    call print_zstr
.pjb_nx:
    inc r13
    jmp .pjb_lp
.pjb_end:
    lea rcx, [jsn_q]
    call print_zstr
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbx
    ret

; print_json_zstr(rcx = zstr)
print_json_zstr:
    push rdx
    test rcx, rcx
    jz .pjz_empty
    xor rdx, rdx
.pjz_ln:
    cmp byte [rcx + rdx], 0
    je .pjz_go
    inc rdx
    jmp .pjz_ln
.pjz_empty:
    xor edx, edx
.pjz_go:
    call print_json_bytes
    pop rdx
    ret

; print_json_vtype(eax = VAL_*)
print_json_vtype:
    cmp eax, VAL_STR
    je .v_str
    cmp eax, VAL_BOOL
    je .v_bool
    cmp eax, VAL_ARRAY
    je .v_arr
    cmp eax, VAL_MAP
    je .v_map
    cmp eax, VAL_PTR
    je .v_ptr
    cmp eax, VAL_NULL
    je .v_null
    cmp eax, VAL_FLOAT
    je .v_flt
    cmp eax, VAL_STRUCT
    je .v_st
    cmp eax, VAL_ANY
    je .v_any
    lea rcx, [dbg_t_int]
    jmp print_json_zstr
.v_str:  lea rcx, [dbg_t_str]
         jmp print_json_zstr
.v_bool: lea rcx, [dbg_t_bool]
         jmp print_json_zstr
.v_arr:  lea rcx, [dbg_t_arr]
         jmp print_json_zstr
.v_map:  lea rcx, [dbg_t_map]
         jmp print_json_zstr
.v_ptr:  lea rcx, [dbg_t_ptr]
         jmp print_json_zstr
.v_null: lea rcx, [jsn_t_null]
         jmp print_json_zstr
.v_flt:  lea rcx, [dbg_t_float]
         jmp print_json_zstr
.v_st:   lea rcx, [dbg_t_struct]
         jmp print_json_zstr
.v_any:  lea rcx, [jsn_t_any]
         jmp print_json_zstr

dump_json_report:
    push rbx
    push r12
    push r13
    push r14
    push r15

    ; {"ok":true|false,"file":"...","diagnostics":[
    lea rcx, [jsn_open]
    call print_zstr
    mov eax, [diag_err_count]
    cmp dword [flag_werror], 0
    je .jd_ok_chk
    add eax, [diag_warn_count]
.jd_ok_chk:
    test eax, eax
    jnz .jd_ok_f
    lea rcx, [jsn_true]
    jmp .jd_ok_p
.jd_ok_f:
    lea rcx, [jsn_false]
.jd_ok_p:
    call print_zstr
    lea rcx, [jsn_file]
    call print_zstr
    mov rcx, [in_path_ptr]
    call print_json_zstr
    lea rcx, [jsn_diags]
    call print_zstr

    ; 1. Diagnostics array
    xor r12d, r12d
.dj_lp:
    cmp r12d, [jdiag_count]
    jae .dj_done
    test r12d, r12d
    jz .dj_nc
    lea rcx, [jsn_comma]
    call print_zstr
.dj_nc:
    imul rbx, r12, JDIAG_SIZE
    add rbx, [jdiag_buf]
    lea rcx, [jsn_d_sev]
    call print_zstr
    cmp dword [rbx + 0], 0
    je .dj_w
    lea rcx, [ds_error]
    jmp .dj_sp
.dj_w:
    lea rcx, [ds_warning]
.dj_sp:
    call print_json_zstr
    lea rcx, [jsn_d_code]
    call print_zstr
    mov rcx, [rbx + 16]
    call print_json_zstr
    lea rcx, [jsn_d_msg]
    call print_zstr
    mov rcx, [rbx + 24]
    call print_json_zstr
    lea rcx, [jsn_d_subj]
    call print_zstr
    mov rcx, [rbx + 32]
    mov rdx, [rbx + 40]
    call print_json_bytes
    lea rcx, [jsn_d_file]
    call print_zstr
    mov rcx, [rbx + 48]
    call print_json_zstr
    lea rcx, [jsn_d_line]
    call print_zstr
    mov ecx, [rbx + 4]
    call print_u64
    lea rcx, [jsn_d_col]
    call print_zstr
    mov ecx, [rbx + 8]
    call print_u64
    lea rcx, [jsn_d_span]
    call print_zstr
    mov ecx, [rbx + 12]
    call print_u64
    lea rcx, [jsn_d_label]
    call print_zstr
    ; Combine label + label_sfx cleanly if both present
    lea rcx, [jsn_q]
    call print_zstr
    mov rsi, [rbx + 56]
    test rsi, rsi
    jz .dj_lbl2
.dj_l1:
    mov al, [rsi]
    test al, al
    jz .dj_lbl2
    cmp al, '"'
    je .dj_l1_nx
    cmp al, '\'
    je .dj_l1_nx
    mov rcx, rsi
    mov rdx, 1
    call print_bytes
.dj_l1_nx:
    inc rsi
    jmp .dj_l1
.dj_lbl2:
    mov rsi, [rbx + 64]
    test rsi, rsi
    jz .dj_lbl_e
.dj_l2:
    mov al, [rsi]
    test al, al
    jz .dj_lbl_e
    cmp al, '"'
    je .dj_l2_nx
    cmp al, '\'
    je .dj_l2_nx
    mov rcx, rsi
    mov rdx, 1
    call print_bytes
.dj_l2_nx:
    inc rsi
    jmp .dj_l2
.dj_lbl_e:
    lea rcx, [jsn_q]
    call print_zstr
    lea rcx, [jsn_d_help]
    call print_zstr
    mov rcx, [rbx + 72]
    call print_json_zstr
    lea rcx, [jsn_d_sugg]
    call print_zstr
    mov rcx, [rbx + 80]
    mov rdx, [rbx + 88]
    call print_json_bytes
    lea rcx, [jsn_rbrace]
    call print_zstr
    inc r12d
    jmp .dj_lp
.dj_done:

    ; 2. Controls array (with compiler's exact 17-bit capability mask!)
    lea rcx, [jsn_ctrls]
    call print_zstr
    xor r12, r12
.cj_lp:
    cmp r12, [ctrl_count]
    jae .cj_done
    test r12, r12
    jz .cj_nc
    lea rcx, [jsn_comma]
    call print_zstr
.cj_nc:
    imul rbx, r12, CTRL_SIZE
    add rbx, [ctrl_table]
    lea rcx, [jsn_c_id]
    call print_zstr
    mov rcx, [rbx + CTRL.name_ptr]
    mov rdx, [rbx + CTRL.name_len]
    call print_json_bytes
    lea rcx, [jsn_c_kind]
    call print_zstr
    mov ecx, [rbx + CTRL.kind]
    call print_u64
    lea rcx, [jsn_c_tag]
    call print_zstr
    mov eax, [rbx + CTRL.kind]
    lea rdx, [ctrl_kind_names]
    mov rcx, [rdx + rax*8]
    call print_json_zstr
    lea rcx, [jsn_c_caps]
    call print_zstr
    mov eax, [rbx + CTRL.kind]
    lea rdx, [ctrl_attr_caps]
    mov ecx, [rdx + rax*4]
    call print_u64
    lea rcx, [jsn_d_line]
    call print_zstr
    mov ecx, [rbx + CTRL.src_off]
    call offset_to_line
    mov ecx, eax
    call print_u64
    lea rcx, [jsn_rbrace]
    call print_zstr
    inc r12
    jmp .cj_lp
.cj_done:

    ; 3. Structs array
    lea rcx, [jsn_structs]
    call print_zstr
    xor r12, r12
.sj_lp:
    cmp r12, [struct_count]
    jae .sj_done
    test r12, r12
    jz .sj_nc
    lea rcx, [jsn_comma]
    call print_zstr
.sj_nc:
    imul rbx, r12, STRUCT_SIZE
    add rbx, [struct_table]
    lea rcx, [jsn_s_name]
    call print_zstr
    mov rcx, [rbx + STRUCT.name_ptr]
    mov rdx, [rbx + STRUCT.name_len]
    call print_json_bytes
    lea rcx, [jsn_d_line]
    call print_zstr
    mov ecx, [rbx + STRUCT.decl_off]
    call offset_to_line
    mov ecx, eax
    call print_u64
    lea rcx, [jsn_s_fields]
    call print_zstr
    mov r13d, [rbx + STRUCT.first_f]
    mov r14d, [rbx + STRUCT.f_count]
    xor r15d, r15d
.sfj_lp:
    cmp r15d, r14d
    jae .sfj_done
    test r15d, r15d
    jz .sfj_nc
    lea rcx, [jsn_comma]
    call print_zstr
.sfj_nc:
    lea eax, [r13d + r15d]
    imul rdx, rax, FIELD_SIZE
    add rdx, [field_table]
    push rdx
    lea rcx, [jsn_s_name]
    call print_zstr
    pop rdx
    push rdx
    mov rcx, [rdx + FIELD.name_ptr]
    mov rdx, [rdx + FIELD.name_len]
    call print_json_bytes
    lea rcx, [jsn_f_type]
    call print_zstr
    pop rdx
    mov eax, [rdx + FIELD.vtype]
    call print_json_vtype
    lea rcx, [jsn_rbrace]
    call print_zstr
    inc r15d
    jmp .sfj_lp
.sfj_done:
    lea rcx, [jsn_arr_rb]
    call print_zstr
    inc r12
    jmp .sj_lp
.sj_done:

    ; 4. Functions array (including imported module namespace!)
    lea rcx, [jsn_funcs]
    call print_zstr
    xor r12, r12
.fj_lp:
    cmp r12, [fn_count]
    jae .fj_done
    test r12, r12
    jz .fj_nc
    lea rcx, [jsn_comma]
    call print_zstr
.fj_nc:
    imul rbx, r12, FN_SIZE
    add rbx, [fn_table]
    lea rcx, [jsn_s_name]
    call print_zstr
    mov rcx, [rbx + FN.name_ptr]
    mov rdx, [rbx + FN.name_len]
    call print_json_bytes
    lea rcx, [jsn_fn_ns]
    call print_zstr
    mov rcx, [rbx + FN.ns_ptr]
    mov rdx, [rbx + FN.ns_len]
    call print_json_bytes
    lea rcx, [jsn_fn_params]
    call print_zstr
    mov ecx, [rbx + FN.param_count]
    call print_u64
    lea rcx, [jsn_fn_ret]
    call print_zstr
    mov eax, [rbx + FN.ret_type]
    call print_json_vtype
    lea rcx, [jsn_d_line]
    call print_zstr
    ; Only resolve line against main file when FN.name_ptr is inside [src_buf..src_buf+src_len]
    xor ecx, ecx
    mov rax, [rbx + FN.name_ptr]
    cmp rax, [src_buf]
    jb .fj_p_ln
    mov rdx, [src_buf]
    add rdx, [src_len]
    cmp rax, rdx
    jae .fj_p_ln
    mov ecx, [rbx + FN.decl_off]
    call offset_to_line
    mov ecx, eax
.fj_p_ln:
    call print_u64
    lea rcx, [jsn_rbrace]
    call print_zstr
    inc r12
    jmp .fj_lp
.fj_done:

    ; 5. Symbols array (with inferred types & resolved struct names!)
    lea rcx, [jsn_syms]
    call print_zstr
    xor r12, r12
.yj_lp:
    cmp r12, [sym_count]
    jae .yj_done
    test r12, r12
    jz .yj_nc
    lea rcx, [jsn_comma]
    call print_zstr
.yj_nc:
    imul rbx, r12, SYM_SIZE
    add rbx, [sym_table]
    lea rcx, [jsn_s_name]
    call print_zstr
    mov rcx, [rbx + SYM.name_ptr]
    mov rdx, [rbx + SYM.name_len]
    call print_json_bytes
    lea rcx, [jsn_f_type]
    call print_zstr
    mov eax, [rbx + SYM.vtype]
    call print_json_vtype
    lea rcx, [jsn_y_elem]
    call print_zstr
    mov eax, [rbx + SYM.vtype]
    cmp eax, VAL_ARRAY
    jne .yj_elem_none
    mov eax, [rbx + SYM.elem_type]
    call print_json_vtype
    jmp .yj_st
.yj_elem_none:
    lea rcx, [jsn_empty]
    call print_zstr
.yj_st:
    lea rcx, [jsn_y_sname]
    call print_zstr
    ; Resolve struct name if VAL_STRUCT (elem_type) or Task[] (vtype==VAL_ARRAY && elem_type==VAL_STRUCT -> elem_sub)
    mov eax, -1
    cmp dword [rbx + SYM.vtype], VAL_STRUCT
    jne .yj_chk_arrst
    mov eax, [rbx + SYM.elem_type]
    jmp .yj_emit_st
.yj_chk_arrst:
    cmp dword [rbx + SYM.vtype], VAL_ARRAY
    jne .yj_emit_st
    cmp dword [rbx + SYM.elem_type], VAL_STRUCT
    jne .yj_emit_st
    mov eax, [rbx + SYM.elem_sub]
.yj_emit_st:
    cmp eax, 0
    jl .yj_no_st
    movsxd rdx, eax
    cmp rdx, [struct_count]
    jae .yj_no_st
    imul rdx, rdx, STRUCT_SIZE
    add rdx, [struct_table]
    mov rcx, [rdx + STRUCT.name_ptr]
    mov rdx, [rdx + STRUCT.name_len]
    call print_json_bytes
    jmp .yj_null
.yj_no_st:
    lea rcx, [jsn_empty]
    call print_zstr
.yj_null:
    lea rcx, [jsn_y_null]
    call print_zstr
    cmp dword [rbx + SYM.is_nullable], 0
    je .yj_nf
    lea rcx, [jsn_true]
    jmp .yj_np
.yj_nf:
    lea rcx, [jsn_false]
.yj_np:
    call print_zstr
    lea rcx, [jsn_y_scope]
    call print_zstr
    mov ecx, [rbx + SYM.scope]
    call print_u64
    lea rcx, [jsn_d_line]
    call print_zstr
    xor ecx, ecx
    mov rax, [rbx + SYM.name_ptr]
    cmp rax, [src_buf]
    jb .yj_p_ln
    mov rdx, [src_buf]
    add rdx, [src_len]
    cmp rax, rdx
    jae .yj_p_ln
    mov ecx, [rbx + SYM.decl_off]
    call offset_to_line
    mov ecx, eax
.yj_p_ln:
    call print_u64
    lea rcx, [jsn_rbrace]
    call print_zstr
    inc r12
    jmp .yj_lp
.yj_done:

    lea rcx, [jsn_stats]
    call print_zstr
    mov ecx, [opt_folds_count]
    call print_u64
    lea rcx, [jsn_str_red]
    call print_zstr
    mov ecx, [opt_strength_count]
    call print_u64
    lea rcx, [jsn_close2]
    call print_zstr
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; ----------------------------------------------------------------------------
; Diagnostic Codes, Human Messages, Notes, Helps & Suggestion Dictionaries
; ----------------------------------------------------------------------------
ds_error        db 'error', 0
ds_warning      db 'warning', 0
ds_lbrack       db '[', 0
ds_rbrack       db ']', 0
ds_colon_sp     db ': ', 0
ds_colon        db ':', 0
ds_sp_sq        db " '", 0
ds_sq           db "'", 0
ds_sq_q         db "'?", 0
ds_arrow        db '--> ', 0
ds_bar_nl       db '|', 13, 10, 0
ds_bar_sp       db ' | ', 0
ds_bar_sp_only  db '| ', 0
ds_space        db ' ', 0
ds_eq_note      db '= note: ', 0
ds_eq_help      db '= help: ', 0
ds_did_you_mean db "did you mean '", 0
ds_at_line      db ' (line ', 0
ds_rparen       db ')', 0
ds_abort_pre    db 'error: aborting due to ', 0
ds_abort_err1   db ' error', 0
ds_abort_errs   db ' errors', 0
ds_comma_sp     db ', ', 0
ds_abort_warn1  db ' warning', 0
ds_abort_warns  db ' warnings', 0

; Error Codes
ec_E0101        db 'E0101', 0
ec_E0102        db 'E0102', 0
ec_E0103        db 'E0103', 0
ec_E0201        db 'E0201', 0
ec_E0202        db 'E0202', 0
ec_E0203        db 'E0203', 0
ec_E0204        db 'E0204', 0
ec_E0205        db 'E0205', 0
ec_E0206        db 'E0206', 0
ec_E0207        db 'E0207', 0
ec_E0301        db 'E0301', 0
ec_E0302        db 'E0302', 0
ec_E0303        db 'E0303', 0
ec_E0304        db 'E0304', 0
ec_E0305        db 'E0305', 0
ec_E0306        db 'E0306', 0
ec_E0307        db 'E0307', 0
ec_E0308        db 'E0308', 0
ec_E0309        db 'E0309', 0
ec_E0310        db 'E0310', 0
ec_E0311        db 'E0311', 0
ec_E0312        db 'E0312', 0
ec_E0313        db 'E0313', 0
ec_E0314        db 'E0314', 0
ec_E0315        db 'E0315', 0
ec_E0316        db 'E0316', 0
ec_E0317        db 'E0317', 0
ec_E0318        db 'E0318', 0
ec_E0401        db 'E0401', 0
ec_E0402        db 'E0402', 0
ec_E0403        db 'E0403', 0

; Warning Codes
wc_W0101        db 'W0101', 0
wc_W0102        db 'W0102', 0
wc_W0103        db 'W0103', 0
wc_W0104        db 'W0104', 0
wc_W0106        db 'W0106', 0
wc_W0107        db 'W0107', 0
wc_W0108        db 'W0108', 0
wc_W0109        db 'W0109', 0
wc_W0110        db 'W0110', 0

; Concise, Non-Repetitive Error Messages (Denny et al. CHI 2021 / Becker et al. ITiCSE 2019)
em_lex_char     db 'unexpected character', 0
el_lex_char     db 'invalid token', 0
eh_lex_char     db 'remove this character or quote it inside "..."', 0

em_lex_str      db 'unterminated string literal', 0
el_lex_str      db 'missing closing quote', 0
eh_lex_str      db 'close the string before end of line', 0

em_lex_cmt      db 'unterminated block comment', 0
el_lex_cmt      db 'opened here', 0
eh_lex_cmt      db 'add closing */', 0

em_html_tag     db 'unknown tag', 0
el_html_tag     db 'not a valid Waml element', 0
en_html_tag     db 'see docs for supported UI tags (<label>, <button>, <input>, <canvas>, <img>, etc.)', 0

em_html_attr    db 'unknown attribute', 0
el_html_attr    db 'unrecognized attribute name', 0

em_unsup_attr   db 'unsupported attribute', 0
el_not_on_ctrl  db 'not supported on ', 0

em_html_int     db 'invalid integer attribute', 0
el_html_int     db 'expected whole number', 0
eh_html_int     db 'use an integer such as x=20 or width=400', 0

em_dup_id       db 'duplicate control id', 0
el_dup_id       db 'already used by another control', 0
en_dup_id       db 'first declared here', 0
eh_dup_id       db 'each control must have a unique id', 0

em_unclosed     db 'unclosed tag', 0
el_unclosed     db 'opened here without matching closing tag', 0
eh_unclosed     db 'add matching closing tag (e.g. </window> or </script>)', 0

em_bad_type     db 'unsupported <input> type', 0
el_bad_type     db 'invalid input type', 0
en_bad_type     db 'valid types: text, password, checkbox, radio, range, date, button, number', 0

em_undef_var    db 'undefined identifier', 0
el_undef_var    db 'not found in this scope', 0
en_undef_var    db 'declare with let/const or assign an element id="..."', 0

em_const_assign db 'cannot assign to const variable', 0
el_const_assign db 'cannot reassign', 0
en_const_decl   db 'declared const here', 0
eh_const_assign db 'change `const` to `let` to allow reassignment', 0

em_undef_fn     db 'undefined function', 0
el_not_defined  db 'not defined in <script>', 0
en_fn_decl      db 'define with `function name(...)` or check spelling', 0

em_arg_count    db 'wrong number of arguments', 0
el_arg_count    db 'argument count mismatch', 0
en_fn_def_at    db 'defined here', 0
eh_arg_count    db 'match the parameter count in the declaration', 0

em_bad_member   db 'unknown property or method', 0
el_bad_member   db 'not found on receiver', 0

em_bad_field    db 'unknown struct field', 0
el_bad_field    db 'no such field on this struct', 0

em_bad_ctrl_op  db 'unsupported control member', 0
el_bad_ctrl_op  db 'not supported on this control', 0
eh_bad_ctrl_op  db 'only valid on <listbox>, <select>, <tabs>, <tree>, or <table>', 0
eh_ctrl_clear   db 'clear() is only valid on <canvas>, <richedit>, <textarea>, <listbox>, <select>, <tabs>, <tree>, or <table>', 0
eh_ctrl_canvas  db '2D drawing methods are only valid on <canvas>', 0
eh_ctrl_idx     db 'index/selected is only valid on <listbox>, <select>, <tabs>, or <table>', 0
eh_ctrl_text    db '<img>, <canvas>, and <hr> do not have a .text or .value property', 0

em_ret_outside  db '`return` outside of function', 0
el_ret_outside  db 'only valid inside a function body', 0
eh_ret_outside  db 'remove `return` or move inside a function', 0

em_syntax       db 'syntax error', 0
el_syntax       db 'unexpected token', 0
eh_syntax       db 'check for a missing `;`, `)`, `,`, or `}`', 0

em_div_zero     db 'division by zero', 0
el_div_zero     db 'literal zero divisor', 0
eh_div_zero     db 'use a non-zero divisor', 0

em_type_arith   db 'invalid arithmetic on string', 0
el_type_arith   db 'string operand not allowed here', 0
eh_type_arith   db 'convert with Number(x) / Float(x), or use `+` to concatenate', 0

em_dup_fn       db 'duplicate function definition', 0
el_dup_fn       db 'already defined', 0
eh_dup_fn       db 'rename one of the definitions', 0

em_type_mis     db 'type mismatch', 0
el_type_mis     db 'incompatible value for declared type', 0
eh_type_mis     db 'convert with Number(x) / Float(x) / String(x) or update the type annotation', 0

em_arg_type     db 'argument type mismatch', 0
el_arg_type     db 'incompatible argument type', 0
eh_arg_type     db 'pass a value matching the parameter type', 0

em_ret_type     db 'return type mismatch', 0
el_ret_type     db 'does not match function return type', 0
eh_ret_type     db 'return a value matching the declared return type', 0

em_null_nonnull db 'cannot assign `null` to non-nullable type', 0
el_null_nonnull db 'target type is non-nullable', 0
eh_null_nonnull db 'declare as nullable (`T?`) or provide a non-null value', 0

em_null_deref   db 'nullable value used without null check', 0
el_null_deref   db 'may be `null` at runtime', 0
eh_null_deref   db 'unwrap with `??` (e.g. `x ?? fallback`) first', 0

em_loop_ctrl    db '`break` or `continue` outside of loop', 0
el_loop_ctrl    db 'not inside a `while` or `for` loop', 0
eh_loop_ctrl    db 'move inside a `while` or `for` loop body', 0

em_bad_defer    db 'invalid use of `defer`', 0
el_bad_defer    db 'not allowed here', 0
eh_bad_defer    db 'use `defer` inside a function or handler body (without `return` inside `defer`)', 0

em_mod_not_found db 'module not found', 0
el_mod_not_found db 'could not open file', 0
eh_mod_not_found db 'check the path in `import`', 0

em_bad_icon     db 'invalid icon file', 0
el_bad_icon     db 'could not load .ico', 0
eh_bad_icon     db 'provide a valid Windows .ico file path', 0

em_bad_embed    db 'embedded asset not found', 0
el_bad_embed    db 'could not read file for embed:', 0
eh_bad_embed    db 'check the file path after `embed:` (max 16 assets, 2 MB total)', 0

; Concise Warning Messages
wm_ctrl_oob     db 'control extends outside window bounds', 0
el_ctrl_oob     db 'clipped by window geometry', 0
wh_ctrl_oob     db 'adjust x/y/w/h or enlarge <window>', 0

wm_ctrl_size    db 'control has non-positive size', 0
el_zero_size    db 'w <= 0 or h <= 0', 0
wh_ctrl_size    db 'set positive w and h values', 0

wm_unused_var   db 'unused variable', 0
el_never_read   db 'never read', 0

wm_unused_fn    db 'unused function', 0
el_never_called db 'never called', 0

wm_btn_no_click db 'button has no onclick handler', 0
el_no_onclick   db 'add onclick="..."', 0

wm_unreachable  db 'unreachable code', 0
el_unreachable  db 'follows return or exit', 0
wh_unreachable  db 'remove dead code or move it before return', 0

wm_shadow_ctrl  db 'variable shadows control id', 0
el_shadows_id   db 'same name as control', 0
wn_ctrl_decl    db 'control declared here', 0
wh_rename_var   db 'rename the variable or control id', 0

wm_dup_window   db 'duplicate <window> element', 0
el_dup_window   db 'overrides earlier <window>', 0
wh_dup_window   db 'use one <window> per file', 0

wm_uac_admin    db 'static uac="admin" elevates on every launch', 0
el_uac_admin    db 'always prompts for UAC', 0
wh_uac_admin    db 'use default uac="asInvoker" with <button shield> and uac.elevate()', 0

; Levenshtein Suggestion Dictionaries (consecutive zstrs terminated by empty byte 0)
sugg_list_tags:
    db 'window',0,'dialog',0,'daemon',0,'service',0,'script',0,'console',0,'import',0,'row',0,'hstack',0,'col',0,'vstack',0
    db 'div',0,'section',0,'form',0,'main',0,'header',0,'footer',0,'br',0
    db 'menu',0,'contextmenu',0,'item',0,'option',0,'timer',0
    db 'label',0,'button',0,'input',0,'password',0,'textarea',0,'checkbox',0,'radio',0
    db 'progress',0,'slider',0,'range',0,'listbox',0,'select',0,'dropdown',0
    db 'group',0,'fieldset',0,'hr',0,'divider',0,'scrollbar',0,'statusbar',0
    db 'tabs',0,'spinner',0,'datepicker',0,'calendar',0,'tree',0,'treeview',0
    db 'table',0,'listview',0,'grid',0,'a',0,'link',0,'ip',0,'hotkey',0,'shortcut',0
    db 'img',0,'image',0,'canvas',0
    db 'h1',0,'h2',0,'h3',0,'richedit',0,'codeedit',0,'toolbar',0
    db 'commandlink',0,'splitbutton',0,'scrollview',0,'splitter',0,'split',0,'pane',0
    db 'radiogroup',0,'tab',0,'thead',0,'tbody',0,'tr',0,'th',0,'td',0,0

sugg_list_attrs:
    db 'id',0,'type',0,'x',0,'y',0,'w',0,'h',0,'width',0,'height',0,'left',0,'top',0
    db 'text',0,'title',0,'label',0,'value',0,'checked',0,'tip',0,'tooltip',0
    db 'onclick',0,'onchange',0,'onselect',0,'oninput',0,'ondblclick',0,'shortcut',0,'anchor',0,'flex',0
    db 'onload',0,'onclose',0,'onunload',0
    db 'onresize',0,'onkeydown',0,'onfocus',0,'onblur',0,'ondrop',0,'onstart',0,'onstop',0
    db 'resizable',0,'resizeable',0,'fixed',0
    db 'icon',0,'app',0,'name',0,'version',0,'ver',0,'author',0,'company',0,'description',0,'desc',0
    db 'uac',0,'shield',0,'tray',0,'theme',0,'dark',0,'src',0
    db 'placeholder',0,'disabled',0,'readonly',0
    db 'bold',0,'size',0,'color',0,'align',0,'indeterminate',0,'columns',0,'note',0,'min',0,'max',0,'split',0,'scrollable',0
    db 'ms',0,'interval',0,'ontick',0,0

sugg_list_types:
    db 'text',0,'password',0,'checkbox',0,'radio',0,'range',0,'date',0,'button',0,'number',0,0

sugg_list_objs:
    db 'console',0,'window',0,'document',0,'Math',0,'Date',0,'mem',0,'ffi',0,'uac',0,'daemon',0,'db',0,'event',0,'json',0,'http',0,'task',0,'arena',0,'env',0,'fs',0,'clipboard',0,'process',0,'crypto',0,'reg',0,'sys',0,'time',0,'path',0,0

sugg_list_builtins:
    db 'alert',0,'info',0,'warn',0,'error',0,'confirm',0,'confirmCancel',0,'askYesNoCancel',0
    db 'retryCancel',0,'msgBox',0,'prompt',0,'print',0,'openFile',0,'saveFile',0,'pickFolder',0
    db 'pickColor',0,'pickFont',0,'printDialog',0,'aboutDialog',0,'taskDialog',0
    db 'readFile',0,'writeFile',0,'openUrl',0,'openPath',0,'beep',0,'close',0
    db 'exit',0,'stopTimer',0,'Number',0,'parseInt',0,'Float',0,'parseFloat',0,'String',0,'len',0,'random',0,'ticks',0,0

sugg_list_members:
    db 'text',0,'value',0,'checked',0,'index',0,'selected',0,'selectedIndex',0,'length',0,'size',0
    db 'add',0,'remove',0,'clear',0,'show',0,'hide',0,'enable',0,'disable',0,'focus',0,'tip',0
    db 'push',0,'pop',0,'set',0,'get',0,'has',0,'delete',0
    db 'alloc',0,'free',0,'copy',0,'read8',0,'write8',0,'read64',0,'write64',0,'allocs',0
    db 'open',0,'sym',0,'call',0,'cstr',0
    db 'isElevated',0,'elevate',0,'runAs',0,'singleInstance',0,'sleep',0,'stop',0,'running',0
    db 'isService',0,'tray',0,'notify',0,'removeTray',0,'install',0,'uninstall',0
    db 'key',0,'ctrl',0,'shift',0,'alt',0,'width',0,'height',0,'file',0,'preventDefault',0
    db 'trim',0,'toLowerCase',0,'toUpperCase',0,'contains',0,'startsWith',0,'endsWith',0
    db 'indexOf',0,'slice',0,'replace',0,'split',0
    db 'parse',0,'parseArray',0,'stringify',0,'ok',0,'getStr',0,'getObj',0,'getArray',0
    db 'post',0,'request',0,'status',0,'setHeader',0,'clearHeaders',0
    db 'run',0,'spawn',0,'join',0,'wait',0,'joinStr',0,'active',0,'reset',0,'used',0,'slabs',0,'resets',0,'freeArr',0,'freeMap',0,'liveStrings',0
    db 'args',0,'exists',0,'isDir',0,'mkdir',0,'listDir',0,'read',0,'write',0,'exitCode',0
    db 'fillRect',0,'drawRect',0,'drawLine',0,'fillCircle',0,'drawText',0,'drawImage',0,'src',0
    db 'addColumn',0,'addRow',0,'setCell',0,'getCell',0,'rowCount',0,'addChild',0,'expand',0,'indeterminate',0,'append',0
    db 'sha256',0,'hmacSha256',0,'randomHex',0,'protect',0,'unprotect',0
    db 'setStr',0,'setInt',0,'cpuCount',0,'ramTotalMB',0,'ramFreeMB',0,'screenWidth',0,'screenHeight',0,'uptimeMs',0,'userName',0,'computerName',0,'knownFolder',0
    db 'unix',0,'nowMs',0,'iso',0,'year',0,'month',0,'day',0,'hour',0,'minute',0,'second',0,'dir',0,'base',0,'ext',0
    db 'getFloat',0,'sqrt',0,'abs',0,'floor',0,'ceil',0,'round',0,'sin',0,'cos',0
    db 'title',0,'log',0,'random',0,'now',0,0

; Debug Report Strings
dbg_banner      db 'waml debug report', 13, 10, 0
dbg_src         db 'source: ', 0
dbg_ctrls       db ' B | controls: ', 0
dbg_syms        db ' | symbols: ', 0
dbg_fns         db ' | functions: ', 0
dbg_fixups      db ' | fixups: ', 0
dbg_h_ctrls     db '[controls]', 13, 10, 0
dbg_h_syms      db '[symbols]', 13, 10, 0
dbg_h_fns       db '[functions]', 13, 10, 0
dbg_h_pe        db '[pe64]', 13, 10, 0
dbg_sp2         db '  ', 0
dbg_tab_id      db ' id=', 0
dbg_anon        db '(anon)', 0
dbg_kind_pre    db ' kind=', 0
dbg_rect_pre    db ' rect=(', 0
dbg_comma       db ',', 0
dbg_hdl_pre     db ' handler=', 0
dbg_col_sp      db ': ', 0
dbg_t_int       db 'int', 0
dbg_t_str       db 'string', 0
dbg_t_bool      db 'bool', 0
dbg_t_arr       db 'array', 0
dbg_t_map       db 'map', 0
dbg_t_ptr       db 'ptr', 0
dbg_t_float     db 'float', 0
dbg_t_struct    db 'struct', 0
dbg_qmark       db '?', 0
dbg_const       db ' const', 0
dbg_loc_rbp     db ' [rbp-', 0
dbg_glob_rva    db ' data=', 0
dbg_reads       db ' reads=', 0
dbg_params      db ' params=', 0
dbg_rva_pre     db ' rva=', 0
dbg_calls       db ' calls=', 0
dbg_s_text      db '  .text  RVA=', 0
dbg_s_rdata     db '  .rdata RVA=', 0
dbg_s_data      db '  .data  RVA=', 0
dbg_s_rsrc      db '  .rsrc  RVA=', 0
dbg_s_entry     db '  Entry  RVA=', 0
dbg_sz          db ' size=', 0

; --json Emitter Fragments
jsn_q           db '"', 0
jsn_empty       db '""', 0
jsn_esc_q       db '\"', 0
jsn_esc_bs      db '\\', 0
jsn_esc_n       db '\n', 0
jsn_esc_r       db '\r', 0
jsn_esc_t       db '\t', 0
jsn_true        db 'true', 0
jsn_false       db 'false', 0
jsn_comma       db ',', 0
jsn_rbrace      db '}', 0
jsn_arr_rb      db ']}', 0
jsn_t_null      db 'null', 0
jsn_t_any       db 'any', 0
jsn_open        db '{"ok":', 0
jsn_file        db ',"file":', 0
jsn_diags       db ',"diagnostics":[', 0
jsn_d_sev       db '{"severity":', 0
jsn_d_code      db ',"code":', 0
jsn_d_msg       db ',"message":', 0
jsn_d_subj      db ',"subject":', 0
jsn_d_file      db ',"file":', 0
jsn_d_line      db ',"line":', 0
jsn_d_col       db ',"col":', 0
jsn_d_span      db ',"span":', 0
jsn_d_label     db ',"label":', 0
jsn_d_help      db ',"help":', 0
jsn_d_sugg      db ',"suggestion":', 0
jsn_ctrls       db '],"controls":[', 0
jsn_c_id        db '{"id":', 0
jsn_c_kind      db ',"kind":', 0
jsn_c_tag       db ',"tag":', 0
jsn_c_caps      db ',"caps":', 0
jsn_structs     db '],"structs":[', 0
jsn_s_name      db '{"name":', 0
jsn_s_fields    db ',"fields":[', 0
jsn_f_type      db ',"type":', 0
jsn_funcs       db '],"functions":[', 0
jsn_fn_ns       db ',"ns":', 0
jsn_fn_params   db ',"params":', 0
jsn_fn_ret      db ',"returnType":', 0
jsn_syms        db '],"symbols":[', 0
jsn_y_elem      db ',"elemType":', 0
jsn_y_sname     db ',"structName":', 0
jsn_y_null      db ',"nullable":', 0
jsn_y_scope     db ',"scope":', 0
jsn_stats       db '],"stats":{"folds":', 0
jsn_str_red     db ',"strengthReductions":', 0
jsn_close2      db '}}', 13, 10, 0
jsn_close       db ']}', 13, 10, 0
