; ============================================================================
; waml Programming Language Compiler (v2.0)
; Created by Nader Mahbub Khan
; Written in FASM x86-64 Assembly
; Compiles HTML+JS .waml source (with Static Types, Null Safety, Modules,
; Arrays, Maps, Memory Module, and Optional Auto-Layout) directly to native
; Windows x86-64 PE64 binaries with Common Controls v6 + Per-Monitor DPI v2.
;
; Build: fasm src/waml.asm waml.exe
; Usage: waml.exe [options] <input.waml> [-o <output.exe>]
; ============================================================================

format PE64 console 5.0
entry main

include 'win64a.inc'
include 'defs.inc'

; ============================================================================
section '.text' code readable executable
; ============================================================================

include 'diag.inc'
include 'lexer.inc'
include 'codegen.inc'
include 'runtime.inc'
include 'html_parser.inc'
include 'parser.inc'
include 'pe_emit.inc'

; ----------------------------------------------------------------------------
; Console I/O & Error Reporting Helpers
; ----------------------------------------------------------------------------

; print_zstr(rcx = zstr)
print_zstr:
    push rbp
    mov rbp, rsp
    sub rsp, 0x40
    mov [rbp - 8], rcx
    ; compute length
    xor rax, rax
.len_lp:
    cmp byte [rcx + rax], 0
    je .got_len
    inc rax
    jmp .len_lp
.got_len:
    mov [rbp - 16], rax
    invoke GetStdHandle, STD_OUTPUT_HANDLE
    mov rcx, rax
    mov rdx, [rbp - 8]
    mov r8, [rbp - 16]
    lea r9, [rbp - 24]
    mov qword [rsp + 0x20], 0
    call [WriteFile]
    mov rsp, rbp
    pop rbp
    ret

; print_u64(rcx = val)
print_u64:
    push rbp
    mov rbp, rsp
    sub rsp, 0x50
    lea rdx, [rbp - 32]
    call rt_itoa_core_blob
    mov rcx, rax
    call print_zstr
    mov rsp, rbp
    pop rbp
    ret

; fatal_error(rcx = msg)
fatal_error:
    push rbp
    mov rbp, rsp
    sub rsp, 0x30
    mov [rbp - 8], rcx
    lea rcx, [msg_err_prefix]
    call print_zstr
    mov rcx, [rbp - 8]
    call print_zstr
    lea rcx, [msg_crlf]
    call print_zstr
    invoke ExitProcess, 1

; fatal_error_line(rcx = msg, edx = line)
fatal_error_line:
    push rbp
    mov rbp, rsp
    sub rsp, 0x30
    mov [rbp - 8], rcx
    mov [rbp - 16], rdx
    lea rcx, [msg_err_line_pre]
    call print_zstr
    mov rcx, [rbp - 16]
    call print_u64
    lea rcx, [msg_err_line_sep]
    call print_zstr
    mov rcx, [rbp - 8]
    call print_zstr
    lea rcx, [msg_crlf]
    call print_zstr
    invoke ExitProcess, 1

; alloc_mem(rcx = size) -> rax
alloc_mem:
    push rbp
    mov rbp, rsp
    sub rsp, 0x30
    mov rdx, rcx
    xor ecx, ecx
    mov r8d, MEM_COMMIT or MEM_RESERVE
    mov r9d, PAGE_READWRITE
    call [VirtualAlloc]
    test rax, rax
    jz .oom
    mov rsp, rbp
    pop rbp
    ret
.oom:
    lea rcx, [err_oom]
    call fatal_error

; ----------------------------------------------------------------------------
; Command-line argument parser
; Parses GetCommandLineA() into argv_ptrs[0..argc-1] inside arg_buf
; ----------------------------------------------------------------------------
parse_cmdline:
    push rbp
    mov rbp, rsp
    sub rsp, 0x30
    push rbx
    push rsi
    push rdi
    push r12

    invoke GetCommandLineA
    mov rsi, rax
    lea rdi, [arg_buf]
    xor r12d, r12d              ; argc = 0

.next_arg:
    ; skip whitespace
    mov al, [rsi]
    test al, al
    jz .done
    cmp al, ' '
    je .skip_ws
    cmp al, 9
    je .skip_ws
    jmp .start_arg
.skip_ws:
    inc rsi
    jmp .next_arg

.start_arg:
    cmp r12d, 64
    jae .err_cmdline_args
    lea rbx, [argv_ptrs]
    mov [rbx + r12*8], rdi
    inc r12d
    lea rdx, [arg_buf + 8190]

    cmp byte [rsi], '"'
    je .quoted
.unquoted:
    mov al, [rsi]
    test al, al
    jz .arg_end
    cmp al, ' '
    je .arg_end
    cmp al, 9
    je .arg_end
    cmp rdi, rdx
    jae .err_cmdline_long
    mov [rdi], al
    inc rdi
    inc rsi
    jmp .unquoted

.quoted:
    inc rsi                     ; skip '"'
.q_loop:
    mov al, [rsi]
    test al, al
    jz .arg_end
    cmp al, '"'
    je .q_close
    cmp rdi, rdx
    jae .err_cmdline_long
    mov [rdi], al
    inc rdi
    inc rsi
    jmp .q_loop
.q_close:
    inc rsi

.arg_end:
    mov byte [rdi], 0
    inc rdi
    jmp .next_arg

.err_cmdline_args:
    lea rcx, [err_too_many_cli]
    call fatal_error
.err_cmdline_long:
    lea rcx, [err_cmdline_too_long]
    call fatal_error

.done:
    mov [argc_val], r12d
    pop r12
    pop rdi
    pop rsi
    pop rbx
    mov rsp, rbp
    pop rbp
    ret

; cstr_eq(rsi=a, rdi=b) -> eax = 1 if equal else 0
cstr_eq:
    push rsi
    push rdi
.lp:
    mov al, [rsi]
    cmp al, [rdi]
    jne .ne
    test al, al
    jz .eq
    inc rsi
    inc rdi
    jmp .lp
.eq:
    mov eax, 1
    pop rdi
    pop rsi
    ret
.ne:
    xor eax, eax
    pop rdi
    pop rsi
    ret

; derive_default_out(rsi = input_path, rdi = out_buf)
; Replaces trailing .waml (or last extension after last slash) with .exe
derive_default_out:
    push rsi
    push rdi
    push rbx
    mov rbx, rdi                ; base of out_buf
    xor rdx, rdx                ; pointer to last '.' after slash
.copy:
    mov al, [rsi]
    mov [rdi], al
    test al, al
    jz .copied
    cmp al, '\'
    je .reset_dot
    cmp al, '/'
    je .reset_dot
    cmp al, '.'
    jne .next
    mov rdx, rdi
    jmp .next
.reset_dot:
    xor rdx, rdx
.next:
    inc rsi
    inc rdi
    jmp .copy
.copied:
    test rdx, rdx
    jz .append
    mov rdi, rdx
.append:
    mov dword [rdi], '.exe'
    mov byte [rdi + 4], 0
    pop rbx
    pop rdi
    pop rsi
    ret

; ----------------------------------------------------------------------------
; Main Compiler Entry Point
; ----------------------------------------------------------------------------
main:
    push rbp
    mov rbp, rsp
    sub rsp, 0x60

    call parse_cmdline

    ; Need at least 1 argument besides exe name
    cmp dword [argc_val], 2
    jb .show_usage

    ; Parse flags & paths: waml.exe [flags] <in.waml> [-o <out.exe> | <out.exe>]
    mov qword [in_path_ptr], 0
    mov qword [out_path_ptr], 0
    mov word [pe_subsystem], PE_SUBSYS_GUI
    mov dword [flag_debug], 0
    mov dword [flag_check_only], 0
    mov dword [flag_werror], 0
    mov dword [flag_no_color], 0
    mov dword [flag_force_color], 0
    mov dword [flag_no_warn], 0
    mov dword [flag_json], 0
    mov dword [diag_err_count], 0
    mov dword [diag_warn_count], 0
    mov dword [jdiag_count], 0
    mov dword [linetab_count], 0
    mov dword [linetab_last_line], 0
    mov dword [fn_defer_cnt], 0
    mov dword [in_defer], 0
    mov dword [opt_folds_count], 0
    mov dword [opt_strength_count], 0
    mov qword [dlg_count], 0
    mov qword [bind_count], 0
    mov dword [cur_dlg_owner], 0
    mov dword [cur_decl_state], 0
    mov qword [cli_icon_ptr], 0
    mov qword [cli_app_ptr], 0
    mov qword [cli_ver_ptr], 0
    mov qword [cli_author_ptr], 0
    mov qword [cli_desc_ptr], 0
    mov qword [cli_uac_ptr], 0
    mov dword [ico_count], 0
    mov dword [uac_level], UAC_AS_INVOKER
    mov dword [uac_src_off], 0
    mov dword [has_daemon], 0
    mov dword [daemon_is_svc], 0
    mov dword [daemon_interval], 1000
    mov qword [daemon_ev_ptr], 0
    mov qword [daemon_ev_len], 0
    mov dword [daemon_ev_off], 0
    mov dword [daemon_tick_off], 0

    mov ebx, 1                  ; arg index
.arg_loop:
    cmp ebx, [argc_val]
    jae .args_parsed
    lea r12, [argv_ptrs]
    mov rsi, [r12 + rbx*8]

    ; Check "-h" or "--help"
    lea rdi, [flag_h]
    call cstr_eq
    test eax, eax
    jnz .show_usage
    lea rdi, [flag_help]
    call cstr_eq
    test eax, eax
    jnz .show_usage

    ; Check "--about", "--version", "-v"
    lea rdi, [flag_s_about]
    call cstr_eq
    test eax, eax
    jnz .show_about
    lea rdi, [flag_s_version]
    call cstr_eq
    test eax, eax
    jnz .show_about
    lea rdi, [flag_s_v]
    call cstr_eq
    test eax, eax
    jnz .show_about

    ; Check "--cli"
    lea rdi, [flag_cli]
    call cstr_eq
    test eax, eax
    jz .chk_debug
    mov word [pe_subsystem], PE_SUBSYS_CLI
    inc ebx
    jmp .arg_loop

.chk_debug:
    lea rdi, [flag_s_debug]
    call cstr_eq
    test eax, eax
    jnz .set_debug
    lea rdi, [flag_s_d]
    call cstr_eq
    test eax, eax
    jz .chk_check
.set_debug:
    mov dword [flag_debug], 1
    inc ebx
    jmp .arg_loop

.chk_check:
    lea rdi, [flag_s_check]
    call cstr_eq
    test eax, eax
    jnz .set_check
    lea rdi, [flag_s_c]
    call cstr_eq
    test eax, eax
    jz .chk_werror
.set_check:
    mov dword [flag_check_only], 1
    inc ebx
    jmp .arg_loop

.chk_werror:
    lea rdi, [flag_s_werror]
    call cstr_eq
    test eax, eax
    jz .chk_nocolor
    mov dword [flag_werror], 1
    inc ebx
    jmp .arg_loop

.chk_nocolor:
    lea rdi, [flag_s_nocolor]
    call cstr_eq
    test eax, eax
    jz .chk_color
    mov dword [flag_no_color], 1
    inc ebx
    jmp .arg_loop

.chk_color:
    lea rdi, [flag_s_color]
    call cstr_eq
    test eax, eax
    jz .chk_nowarn
    mov dword [flag_force_color], 1
    inc ebx
    jmp .arg_loop

.chk_nowarn:
    lea rdi, [flag_s_nowarn]
    call cstr_eq
    test eax, eax
    jz .chk_json
    mov dword [flag_no_warn], 1
    inc ebx
    jmp .arg_loop

.chk_json:
    lea rdi, [flag_s_json]
    call cstr_eq
    test eax, eax
    jz .chk_icon
    mov dword [flag_json], 1
    mov dword [flag_no_color], 1
    inc ebx
    jmp .arg_loop

.chk_icon:
    lea rdi, [flag_s_icon]
    call cstr_eq
    test eax, eax
    jz .chk_app
    inc ebx
    cmp ebx, [argc_val]
    jae .show_usage
    mov rsi, [r12 + rbx*8]
    mov [cli_icon_ptr], rsi
    inc ebx
    jmp .arg_loop

.chk_app:
    lea rdi, [flag_s_app]
    call cstr_eq
    test eax, eax
    jz .chk_ver
    inc ebx
    cmp ebx, [argc_val]
    jae .show_usage
    mov rsi, [r12 + rbx*8]
    mov [cli_app_ptr], rsi
    inc ebx
    jmp .arg_loop

.chk_ver:
    lea rdi, [flag_s_ver]
    call cstr_eq
    test eax, eax
    jz .chk_author
    inc ebx
    cmp ebx, [argc_val]
    jae .show_usage
    mov rsi, [r12 + rbx*8]
    mov [cli_ver_ptr], rsi
    inc ebx
    jmp .arg_loop

.chk_author:
    lea rdi, [flag_s_author]
    call cstr_eq
    test eax, eax
    jz .chk_desc
    inc ebx
    cmp ebx, [argc_val]
    jae .show_usage
    mov rsi, [r12 + rbx*8]
    mov [cli_author_ptr], rsi
    inc ebx
    jmp .arg_loop

.chk_desc:
    lea rdi, [flag_s_desc]
    call cstr_eq
    test eax, eax
    jz .chk_uac
    inc ebx
    cmp ebx, [argc_val]
    jae .show_usage
    mov rsi, [r12 + rbx*8]
    mov [cli_desc_ptr], rsi
    inc ebx
    jmp .arg_loop

.chk_uac:
    lea rdi, [flag_s_uac]
    call cstr_eq
    test eax, eax
    jz .chk_daemon
    inc ebx
    cmp ebx, [argc_val]
    jae .show_usage
    mov rsi, [r12 + rbx*8]
    mov [cli_uac_ptr], rsi
    inc ebx
    jmp .arg_loop

.chk_daemon:
    lea rdi, [flag_s_daemon]
    call cstr_eq
    test eax, eax
    jz .chk_o
    mov dword [has_daemon], 1
    mov word [pe_subsystem], PE_SUBSYS_GUI
    inc ebx
    jmp .arg_loop

.chk_o:
    lea rdi, [flag_o]
    call cstr_eq
    test eax, eax
    jz .pos_arg
    inc ebx
    cmp ebx, [argc_val]
    jae .show_usage
    mov rsi, [r12 + rbx*8]
    mov [out_path_ptr], rsi
    inc ebx
    jmp .arg_loop

.pos_arg:
    ; Reject any unrecognized -flag / --flag instead of treating it as an output file!
    cmp byte [rsi], '-'
    je .err_bad_flag
    cmp qword [in_path_ptr], 0
    jne .pos_out
    mov [in_path_ptr], rsi
    inc ebx
    jmp .arg_loop
.pos_out:
    cmp qword [out_path_ptr], 0
    jne .err_extra_pos
    mov [out_path_ptr], rsi
    inc ebx
    jmp .arg_loop
.err_bad_flag:
    lea rcx, [msg_err_prefix]
    call print_zstr
    lea rcx, [err_unknown_flag]
    call print_zstr
    mov rcx, rsi
    call print_zstr
    lea rcx, [msg_crlf]
    call print_zstr
    invoke ExitProcess, 1
.err_extra_pos:
    lea rcx, [err_extra_arg]
    call fatal_error

.args_parsed:
    call diag_init_console
    cmp qword [in_path_ptr], 0
    je .show_usage
    cmp qword [out_path_ptr], 0
    jne .have_out
    mov rsi, [in_path_ptr]
    lea rdi, [default_out_buf]
    call derive_default_out
    lea rax, [default_out_buf]
    mov [out_path_ptr], rax
.have_out:

    ; Allocate compiler arenas
    mov rcx, SRC_CAP
    call alloc_mem
    mov [src_buf], rax

    mov rcx, 524288
    call alloc_mem
    mov [str_pool_buf], rax

    mov rcx, TOK_CAP * TOK_SIZE
    call alloc_mem
    mov [tok_buf], rax

    mov rcx, TEXT_CAP
    call alloc_mem
    mov [text_buf], rax

    mov rcx, RDATA_CAP
    call alloc_mem
    mov [rdata_buf], rax

    mov rcx, RSRC_CAP
    call alloc_mem
    mov [rsrc_buf], rax

    mov rcx, PE_CAP
    call alloc_mem
    mov [pe_buf], rax

    mov rcx, FIXUP_CAP * FIX_SIZE
    call alloc_mem
    mov [fixup_buf], rax

    mov rcx, SYM_CAP * SYM_SIZE
    call alloc_mem
    mov [sym_table], rax

    mov rcx, CTRL_CAP * CTRL_SIZE
    call alloc_mem
    mov [ctrl_table], rax

    mov rcx, FN_CAP * FN_SIZE
    call alloc_mem
    mov [fn_table], rax

    mov rcx, TIMER_CAP * TMR_SIZE
    call alloc_mem
    mov [timer_table], rax

    mov rcx, MENU_CAP * MENU_SIZE
    call alloc_mem
    mov [menu_table], rax

    mov rcx, MITEM_CAP * MITEM_SIZE
    call alloc_mem
    mov [mitem_table], rax

    mov rcx, INITOP_CAP * INITOP_SIZE
    call alloc_mem
    mov [initop_table], rax

    mov rcx, SCRIPT_CAP * SLICE_SIZE
    call alloc_mem
    mov [script_table], rax

    mov rcx, STRUCT_CAP * STRUCT_SIZE
    call alloc_mem
    mov [struct_table], rax

    mov rcx, FIELD_CAP * FIELD_SIZE
    call alloc_mem
    mov [field_table], rax

    mov rcx, 512
    call alloc_mem
    mov [diag_line_buf], rax

    mov rcx, 2097152
    call alloc_mem
    mov [mod_buf], rax

    mov rcx, 32768
    call alloc_mem
    mov [mod_paths], rax

    mov rcx, 262144
    call alloc_mem
    mov [ico_buf], rax

    mov rcx, EMBED_BUF_CAP
    call alloc_mem
    mov [embed_buf], rax
    mov qword [embed_buf_len], 0
    mov dword [embed_count], 0
    mov dword [loop_depth], 0

    mov rcx, LINETAB_CAP * 8
    call alloc_mem
    mov [linetab_buf], rax

    mov rcx, JDIAG_CAP * JDIAG_SIZE
    call alloc_mem
    mov [jdiag_buf], rax

    mov rcx, DLG_CAP * DLG_SIZE
    call alloc_mem
    mov [dlg_table], rax

    mov rcx, BIND_CAP * BIND_SIZE
    call alloc_mem
    mov [bind_table], rax

    ; Read input .waml source file (detect truncation if file >= SRC_CAP!)
    invoke CreateFileA, [in_path_ptr], GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0
    cmp rax, INVALID_HANDLE_VALUE
    je .err_open_in
    mov [h_file], rax

    mov qword [io_bytes], 0
    invoke ReadFile, [h_file], [src_buf], SRC_CAP, io_bytes, 0
    invoke CloseHandle, [h_file]
    mov rax, [io_bytes]
    cmp rax, SRC_CAP
    jae .err_src_too_big
    mov [src_len], rax
    mov rdi, [src_buf]
    mov byte [rdi + rax], 0
    mov [main_src_buf], rdi

    ; Initialize section lengths
    mov qword [text_len], 0
    mov qword [rdata_len], 0
    mov qword [rsrc_len], 0
    mov qword [fixup_count], 0
    mov qword [data_virt_len], G_VARS_BASE
    mov qword [peep_rbp_end], -1
    ; Zero rt_used[0..RT_MAX-1] for Debray et al. runtime code compaction
    lea rdi, [rt_used]
    xor eax, eax
    mov ecx, RT_MAX
    rep stosb

    ; Pipeline (HTML + JS -> Static Safety & Diagnostics -> Native x86-64 PE64):
    ; 1. Emit standard runtime strings into .rdata & initialize default app metadata
    call init_default_metadata
    call emit_runtime_strings
    ; 2. Parse HTML document (<window>, 24 UI controls, <menu>, <timer>, <script>)
    call parse_html_document
    ; 2b. Apply CLI metadata overrides (--icon, --app, --ver, --author, --desc)
    call apply_cli_metadata
    ; 3. Compile <script> JS blocks, inline event handlers, and Win32 glue
    call compile_js_and_glue
    ; 4. Run compile-time static safety & warning analysis (E0303, W0101..W0108)
    call run_static_analysis
    ; 4b. If --json mode, emit structured compiler metadata + diagnostics JSON and exit!
    cmp dword [flag_json], 0
    je .not_json_mode
    call dump_json_report
    cmp dword [diag_err_count], 0
    jne .json_fail
    cmp dword [flag_werror], 0
    je .json_ok
    cmp dword [diag_warn_count], 0
    jne .json_fail
.json_ok:
    invoke ExitProcess, 0
.json_fail:
    invoke ExitProcess, 1
.not_json_mode:
    ; 5. Abort cleanly if any errors (or --Werror with warnings) -> NEVER emit broken binary!
    call diag_check_abort

    ; If --check mode, report clean check & optionally dump debug report without writing PE
    cmp dword [flag_check_only], 0
    je .emit_binary
    cmp dword [flag_debug], 0
    je .check_banner
    call dump_debug_report
.check_banner:
    lea rcx, [ansi_bold_grn]
    call print_ansi
    lea rcx, [msg_chk_pre]
    call print_zstr
    lea rcx, [ansi_reset]
    call print_ansi
    mov rcx, [in_path_ptr]
    call print_zstr
    mov ecx, [diag_warn_count]
    test ecx, ecx
    jz .chk_no_w
    lea rcx, [msg_ok_3]
    call print_zstr
    mov ecx, [diag_warn_count]
    call print_u64
    cmp dword [diag_warn_count], 1
    je .chk_w1
    lea rcx, [msg_chk_ws]
    jmp .chk_wend
.chk_w1:
    lea rcx, [msg_chk_w1]
.chk_wend:
    call print_zstr
.chk_no_w:
    lea rcx, [msg_crlf]
    call print_zstr
    invoke ExitProcess, 0

.emit_binary:
    ; Save end of user .text before runtime helpers (for PC-to-line crash stack traces)
    mov eax, dword [text_len]
    mov [linetab_end_off], eax
    ; 6. Emit target Win32 runtime (_start, WndProc, ComCtl v6, DPI v2, helpers)
    call emit_runtime_code
    ; 7. Build PE64 headers, imports, .rsrc manifest, and patch all fixups
    call build_pe64

    ; Write output native .exe
    invoke CreateFileA, [out_path_ptr], GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0
    cmp rax, INVALID_HANDLE_VALUE
    je .err_open_out
    mov [h_file], rax

    mov qword [io_bytes], 0
    invoke WriteFile, [h_file], [pe_buf], [pe_total_size], io_bytes, 0
    invoke CloseHandle, [h_file]

    ; Optional --debug compile-time symbol/control/PE64 report
    cmp dword [flag_debug], 0
    je .print_ok
    call dump_debug_report

.print_ok:
    ; Concise build summary (Raymond 2003: Rule of Economy)
    lea rcx, [msg_ok_1]
    call print_zstr
    mov rcx, [out_path_ptr]
    call print_zstr
    lea rcx, [msg_ok_3]
    call print_zstr
    mov rcx, [pe_total_size]
    call print_u64
    cmp word [pe_subsystem], PE_SUBSYS_CLI
    je .ok_cli
    lea rcx, [msg_ok_gui]
    jmp .ok_end
.ok_cli:
    lea rcx, [msg_ok_cli]
.ok_end:
    call print_zstr
    invoke ExitProcess, 0

.show_usage:
    lea rcx, [msg_usage]
    call print_zstr
    invoke ExitProcess, 0

.show_about:
    lea rcx, [msg_about]
    call print_zstr
    invoke ExitProcess, 0

.err_open_in:
    lea rcx, [err_read_file]
    call fatal_error
.err_src_too_big:
    lea rcx, [err_src_too_big]
    call fatal_error

.err_open_out:
    lea rcx, [err_write_file]
    call fatal_error

; Copy zstr (rsi -> rdi, max 250 bytes)
copy_meta_zstr:
    push rcx
    mov ecx, 250
.lp:
    lodsb
    stosb
    test al, al
    jz .done
    dec ecx
    jnz .lp
    mov byte [rdi - 1], 0
.done:
    pop rcx
    ret

; Copy (rsi, rcx) -> rdi (null-terminated, max 250 bytes)
copy_meta_bytes:
    cmp rcx, 250
    jbe .ok
    mov rcx, 250
.ok:
    rep movsb
    mov byte [rdi], 0
    ret

init_default_metadata:
    push rsi
    push rdi
    lea rsi, [def_app_name]
    lea rdi, [app_name_buf]
    call copy_meta_zstr
    lea rsi, [def_app_ver]
    lea rdi, [app_ver_buf]
    call copy_meta_zstr
    lea rsi, [def_app_author]
    lea rdi, [app_author_buf]
    call copy_meta_zstr
    lea rsi, [def_app_desc]
    lea rdi, [app_desc_buf]
    call copy_meta_zstr
    mov dword [has_app_name], 0
    mov dword [has_app_desc], 0
    pop rdi
    pop rsi
    ret

apply_cli_metadata:
    push rsi
    push rdi
    push rcx
    mov rsi, [cli_app_ptr]
    test rsi, rsi
    jz .m_ver
    lea rdi, [app_name_buf]
    call copy_meta_zstr
    mov dword [has_app_name], 1
.m_ver:
    mov rsi, [cli_ver_ptr]
    test rsi, rsi
    jz .m_auth
    lea rdi, [app_ver_buf]
    call copy_meta_zstr
.m_auth:
    mov rsi, [cli_author_ptr]
    test rsi, rsi
    jz .m_desc
    lea rdi, [app_author_buf]
    call copy_meta_zstr
.m_desc:
    mov rsi, [cli_desc_ptr]
    test rsi, rsi
    jz .m_ico
    lea rdi, [app_desc_buf]
    call copy_meta_zstr
    mov dword [has_app_desc], 1
.m_ico:
    mov rsi, [cli_uac_ptr]
    test rsi, rsi
    jz .m_ico2
    xor rcx, rcx
.ulen:
    cmp byte [rsi + rcx], 0
    je .uparse
    inc rcx
    jmp .ulen
.uparse:
    call parse_uac_level_str
.m_ico2:
    mov rsi, [cli_icon_ptr]
    test rsi, rsi
    jz .done
    xor rcx, rcx
.ilen:
    cmp byte [rsi + rcx], 0
    je .iload
    inc rcx
    jmp .ilen
.iload:
    xor edx, edx
    call load_icon_file
.done:
    pop rcx
    pop rdi
    pop rsi
    ret

; ============================================================================
section '.data' data readable writeable
; ============================================================================

; CLI strings & messages
flag_h              db '-h', 0
flag_help           db '--help', 0
flag_s_about        db '--about', 0
flag_s_version      db '--version', 0
flag_s_v            db '-v', 0
flag_o              db '-o', 0
flag_cli            db '--cli', 0
flag_s_debug        db '--debug', 0
flag_s_d            db '-d', 0
flag_s_check        db '--check', 0
flag_s_c            db '-c', 0
flag_s_werror       db '--Werror', 0
flag_s_nocolor      db '--no-color', 0
flag_s_color        db '--color', 0
flag_s_nowarn       db '--no-warn', 0
flag_s_json         db '--json', 0
flag_s_icon         db '--icon', 0
flag_s_app          db '--app', 0
flag_s_ver          db '--ver', 0
flag_s_author       db '--author', 0
flag_s_desc         db '--desc', 0
flag_s_uac          db '--uac', 0
flag_s_daemon       db '--daemon', 0

def_app_name        db 'WamlApp', 0
def_app_ver         db '1.0.0.0', 0
def_app_author      db '', 0
def_app_desc        db 'Waml Win32 Application', 0

msg_about           db 'waml 3.0.0 (x86-64 PE64, Windows)', 13, 10
                    db 'Author: Nader Mahbub Khan', 13, 10, 0

msg_usage           db 'Usage: waml [options] <source.waml> [-o <output.exe>]', 13, 10, 13, 10
                    db 'Options:', 13, 10
                    db '  -o <file>       Output executable path', 13, 10
                    db '  --cli           Emit Console subsystem executable (default: GUI)', 13, 10
                    db '  --daemon        Build background daemon (no console window)', 13, 10
                    db '  --icon <file>   Embed Windows .ico icon', 13, 10
                    db '  --app <name>    Set PE product/internal name', 13, 10
                    db '  --ver <a.b.c.d> Set PE file/product version', 13, 10
                    db '  --author <name> Set PE company and copyright', 13, 10
                    db '  --desc <text>   Set PE file description', 13, 10
                    db '  --uac <level>   UAC level: asInvoker (default), highest, or admin', 13, 10
                    db '  --check, -c     Type-check and validate without emitting .exe', 13, 10
                    db '  --json          Emit machine-readable JSON diagnostics & symbol metadata', 13, 10
                    db '  --debug, -d     Dump controls, symbols, functions, and PE64 map', 13, 10
                    db '  --Werror        Treat warnings as errors', 13, 10
                    db '  --no-warn       Suppress warnings', 13, 10
                    db '  --color         Force ANSI color output', 13, 10
                    db '  --no-color      Disable ANSI color output', 13, 10
                    db '  --version, -v   Show compiler version', 13, 10
                    db '  --help, -h      Show this help', 13, 10, 0

msg_chk_pre         db 'ok: ', 0
msg_chk_w1          db ' warning)', 0
msg_chk_ws          db ' warnings)', 0

msg_ok_1            db 'built ', 0
msg_ok_3            db ' (', 0
msg_ok_gui          db ' bytes, gui)', 13, 10, 0
msg_ok_cli          db ' bytes, cli)', 13, 10, 0

msg_err_prefix      db 'error: ', 0
msg_err_line_pre    db 'error: line ', 0
msg_err_line_sep    db ': ', 0
msg_crlf            db 13, 10, 0

err_oom             db 'Out of memory', 0
err_read_file       db 'Could not open input .waml file', 0
err_write_file      db 'Could not create output .exe file', 0
err_too_many_toks   db 'Too many tokens', 0
err_lex_char        db 'Unexpected character', 0
err_lex_str         db 'Unterminated string literal', 0
err_lex_atid        db 'Expected identifier after @', 0
err_text_full       db 'Generated code exceeds .text buffer capacity', 0
err_fixup_full      db 'Fixup table full', 0
err_rdata_full      db 'Read-only data exceeds .rdata buffer capacity', 0
err_undef_fn        db 'Call to undefined function', 0
err_pe_full         db 'Output PE64 exceeds buffer capacity', 0
err_syntax          db 'Syntax error', 0
err_expr_deep       db 'Expression nested too deeply', 0
err_sym_full        db 'Symbol table full', 0
err_locals_full     db 'Too many local variables in function/handler', 0
err_expect_atid     db 'Expected @control identifier', 0
err_undef_ctrl      db 'Undefined @control identifier', 0
err_fn_full         db 'Function table full', 0
err_expect_int      db 'Expected integer constant', 0
err_expect_expr     db 'Expected expression', 0
err_undef_var       db 'Undefined variable', 0
err_too_many_args   db 'Too many function arguments (max 8)', 0
err_expect_rbrace   db 'Expected closing brace }', 0
err_expect_ident    db 'Expected identifier', 0
err_ctrl_full       db 'Too many UI controls (max 256)', 0
err_html_tag        db 'Unknown HTML tag inside <window>', 0
err_unknown_flag    db 'Unknown command-line option: ', 0
err_extra_arg       db 'Unexpected extra positional argument', 0
err_too_many_cli    db 'Too many command-line arguments (max 64)', 0
err_cmdline_too_long db 'Command line exceeds 8192-byte limit', 0
err_src_too_big     db 'Input source file exceeds 4 MB compiler limit', 0
err_too_many_mods   db 'Too many imported modules (max 128)', 0
err_mod_too_big     db 'Imported modules exceed 2 MB buffer capacity', 0
err_too_many_slices db 'Too many <script>/module blocks (max 128)', 0

; File & CLI state
argc_val            dd 0
                    dd 0
argv_ptrs           rq 64
in_path_ptr         dq 0
out_path_ptr        dq 0
h_file              dq 0
io_bytes            dq 0
default_out_buf     rb 512
arg_buf             rb 8192

; Compiler arena pointers & lengths
src_buf             dq 0
src_len             dq 0
str_pool_buf        dq 0
str_pool_len        dq 0
tok_buf             dq 0
tok_count           dq 0
tok_cur             dq 0
text_buf            dq 0
text_len            dq 0
rdata_buf           dq 0
rdata_len           dq 0
rsrc_buf            dq 0
rsrc_len            dq 0
pe_buf              dq 0
pe_total_size       dq 0
fixup_buf           dq 0
fixup_count         dq 0
sym_table           dq 0
sym_count           dq 0
ctrl_table          dq 0
ctrl_count          dq 0
fn_table            dq 0
fn_count            dq 0
timer_table         dq 0
timer_count         dq 0
menu_table          dq 0
menu_count          dq 0
mitem_table         dq 0
mitem_count         dq 0
initop_table        dq 0
initop_count        dq 0
script_table        dq 0
script_count        dq 0
win_onload_ptr      dq 0
win_onload_len      dq 0
win_close_ptr       dq 0
win_close_len       dq 0
win_close_off       dd 0
win_close_fn_off    dd 0
win_unload_ptr      dq 0
win_unload_len      dq 0
win_unload_off      dd 0
win_unload_fn_off   dd 0
win_resize_ptr      dq 0
win_resize_len      dq 0
win_resize_off      dd 0
win_resize_fn_off   dd 0
win_keydown_ptr     dq 0
win_keydown_len     dq 0
win_keydown_off     dd 0
win_keydown_fn_off  dd 0
win_focus_ptr       dq 0
win_focus_len       dq 0
win_focus_off       dd 0
win_focus_fn_off    dd 0
win_blur_ptr        dq 0
win_blur_len        dq 0
win_blur_off        dd 0
win_blur_fn_off     dd 0
win_drop_ptr        dq 0
win_drop_len        dq 0
win_drop_off        dd 0
win_drop_fn_off     dd 0
in_close_handler    dd 0
accel_count         dd 0
has_anchors         dd 0
has_local_str       dd 0
win_dark_mode       dd 0
has_gfx_ctrls       dd 0
ctx_first_item      dd 0
ctx_item_count      dd 0
struct_table        dq 0
struct_count        dq 0
field_table         dq 0
field_count         dq 0
cur_decl_elem_type  dd VAL_ANY
cur_decl_elem_sub   dd VAL_ANY
last_expr_elem_type dd VAL_ANY
last_expr_elem_sub  dd VAL_ANY
cur_fn_ret_sub      dd VAL_ANY
loop_depth          dd 0
loop_brk_cnt        rd 32
loop_brk_offs       rd 512      ; 32 nested loops * 16 break patch offsets each
loop_cnt_cnt        rd 32
loop_cnt_offs       rd 512      ; 32 nested loops * 16 continue patch offsets each
fn_defer_cnt        dd 0
in_defer            dd 0
fn_defer_starts     rq DEFER_CAP
linetab_buf         dq 0
linetab_count       dd 0
linetab_last_line   dd 0
linetab_end_off     dd 0
main_src_buf        dq 0
off_linetab         dq 0
off_s_srcfile       dq 0
off_s_crash_at      dq 0
off_s_crash_colon   dq 0
off_s_crash_rip     dq 0
flag_json           dd 0
jdiag_count         dd 0
jdiag_buf           dq 0
dlg_table           dq 0
dlg_count           dq 0
bind_table          dq 0
bind_count          dq 0
cur_dlg_owner       dd 0
cur_decl_state      dd 0
last_expr_is_const  dd 0
opt_folds_count     dd 0
opt_strength_count  dd 0
                    dd 0
last_expr_cval      dq 0
last_expr_cstart    dq 0
off_s_dlg_cls       dq 0
float_off_ftoa      dd 0
float_off_atof      dd 0
float_off_sin       dd 0
float_off_cos       dd 0
off_s_dwmapi        dq 0
off_s_dwm_attr      dq 0
off_s_uxtheme       dq 0
off_s_set_theme     dq 0
off_s_dark_expl     dq 0
off_s_gdip_dll      dq 0
off_s_gdip_start    dq 0
off_s_gdip_load     dq 0
off_s_gdip_fromhdc  dq 0
off_s_gdip_draw     dq 0
off_s_gdip_delg     dq 0
off_s_gdip_disp     dq 0
off_s_gdip_loadstream dq 0
off_s_embed_pfx     dq 0
off_s_cls_gfx       dq 0
off_s_fs_wild       dq 0
off_s_dot           dq 0
off_s_dotdot        dq 0
json_off_skip_ws    dd 0
json_off_parse_str  dd 0
json_off_parse_num  dd 0
json_off_match_lit  dd 0
arena_off_zero      dd 0
arena_off_used      dd 0
arena_off_slabs     dd 0
anchor_off_calc     dd 0
hp_sc_ptr           dq 0
hp_sc_len           dq 0
hp_title_ptr        dq 0
hp_title_len        dq 0
hp_attr_ptr         dq 0
hp_attr_len         dq 0
hp_val_ptr          dq 0
hp_val_len          dq 0
hp_tip_ptr          dq 0
hp_tip_len          dq 0
hp_placeholder_ptr  dq 0
hp_placeholder_len  dq 0
hp_disabled         dd 0
hp_readonly         dd 0
hp_checked          dd 0
hp_has_text         dd 0
hp_bold             dd 0
hp_font_size        dd 0
hp_fg_color         dd -1
hp_align            dd 0
hp_indeterminate    dd 0
hp_cols_ptr         dq 0
hp_cols_len         dq 0
hp_note_ptr         dq 0
hp_note_len         dq 0
hp_min_val          dd 0
hp_max_val          dd 100
hp_has_minmax       dd 0
hp_is_num_input     dd 0
hp_split_pos        dd 200
hp_scrollable       dd 0
hp_cur_tabs_idx     dd -1
hp_cur_tab_page     dd -1
hp_cur_parent_ctrl  dd -1
hp_cur_pane_side    dd -1
hp_in_radiogroup    dd 0
hp_radio_first      dd 0
hp_saved_tab_x      dd 16
hp_saved_tab_y      dd 16
hp_saved_tab_row    dd 0
hp_saved_tab_rowh   dd 0
hp_saved_sc_x       dd 16
hp_saved_sc_y       dd 16
hp_saved_sc_row     dd 0
hp_saved_sc_rowh    dd 0
hp_saved_sc_winw    dd 480
hp_is_heading       dd 0
has_ctrl_colors     dd 0
has_tab_panels      dd 0
has_richedit        dd 0
has_ui_ext_cls      dd 0
has_toolbar         dd 0
has_splitbtn        dd 0
has_panel_ctrls     dd 0
has_drop_ctrls      dd 0
has_toggle_ctrls    dd 0
off_s_cls_richedit  dq 0
off_s_cls_toolbar   dq 0
off_s_cls_scrollview dq 0
off_s_cls_split     dq 0
off_s_cls_panel     dq 0
off_s_cls_drop      dq 0
off_s_cls_toggle    dq 0
hp_editable         dd 0
hp_multiple         dd 0
hp_checkboxes       dd 0
hp_is_time_picker   dd 0
hp_panel_bg         dd -1
hp_panel_border     dd 0
hp_visible_val      dd 1
hp_chk_bind_off     dd 0
hp_dis_bind_off     dd 0
hp_vis_bind_off     dd 0
hp_parts_ptr        dq 0
hp_parts_len        dq 0
hp_chk_bind_ptr     dq 0
hp_chk_bind_len     dq 0
hp_dis_bind_ptr     dq 0
hp_dis_bind_len     dq 0
hp_vis_bind_ptr     dq 0
hp_vis_bind_len     dq 0
bind_dep_cnt        dd 0
                    dd 0
bind_dep_offs       rq 16
off_s_msftedit      dq 0
off_s_comctl32      dq 0
off_s_taskdialog    dq 0
off_s_stx_bcrypt    dq 0
off_s_stx_bopen     dq 0
off_s_stx_bcreate   dq 0
off_s_stx_bhash     dq 0
off_s_stx_bfinish   dq 0
off_s_stx_bdest     dq 0
off_s_stx_bclose    dq 0
off_s_stx_brand     dq 0
off_s_stx_sha256    dq 0
off_s_stx_crypt32   dq 0
off_s_stx_cprot     dq 0
off_s_stx_cunprot   dq 0
off_s_stx_advapi32  dq 0
off_s_stx_ropen     dq 0
off_s_stx_rcreate   dq 0
off_s_stx_rquery    dq 0
off_s_stx_rset      dq 0
off_s_stx_rdelv     dq 0
off_s_stx_rdelk     dq 0
off_s_stx_rclose    dq 0
off_s_stx_kernel32  dq 0
off_s_stx_gsysinfo  dq 0
off_s_stx_gmemstat  dq 0
off_s_stx_gcomp     dq 0
off_s_stx_guser     dq 0
off_s_stx_gtemp     dq 0
off_s_stx_shell32   dq 0
off_s_stx_shfold    dq 0
off_s_stx_gltime    dq 0
off_s_stx_gft       dq 0
off_s_stx_dl_sfx    dq 0
exe_dir_buf         rb 512
imp_alias_count     dq 0
ns_alias_count      dq 0
imp_alias_table     rb IALIAS_CAP * IALIAS_SIZE
ns_alias_table      rb NSALIAS_CAP * NSALIAS_SIZE
es6_tmp_names_ptr   rq 32
es6_tmp_names_len   rq 32
es6_tmp_orig_ptr    rq 32
es6_tmp_orig_len    rq 32
es6_tmp_offs        rd 32
es6_tmp_cnt         dd 0
es6_mod_seq         dd 0
                    dd 0
es6_mod_ns_pool     rb 512

; Embedded pure-Waml standard library modules (Parnas 1972 modularity + single-binary waml.exe!)
emb_std_win32:
    file '..\std\win32.waml'
    db 0
emb_std_win32_len = $ - emb_std_win32 - 1

emb_std_audio:
    file '..\std\audio.waml'
    db 0
emb_std_audio_len = $ - emb_std_audio - 1

emb_std_power:
    file '..\std\power.waml'
    db 0
emb_std_power_len = $ - emb_std_power - 1

emb_std_net:
    file '..\std\net.waml'
    db 0
emb_std_net_len = $ - emb_std_net - 1
hp_val_src_off      dd 0
hp_open_off         dd 0
hp_win_open_off     dd 0
win_onload_off      dd 0
hp_tag_ptr          dq 0
hp_tag_len          dq 0
hp_tag_is_input     dd 0
hp_seen_attrs       dd 0
hp_attr_ptrs        rq ATTR_CAP_COUNT
hp_attr_lens        rq ATTR_CAP_COUNT
hp_attr_offs        rd ATTR_CAP_COUNT
hp_attr_spans       rd ATTR_CAP_COUNT
lex_slice_base      dq 0
lex_base_off        dd 0
cur_decl_const      dd 0
cur_decl_off        dd 0
cur_decl_nullable   dd 0
cur_decl_has_type   dd 0
cur_decl_type       dd 0
cur_decl_is_param   dd 0
last_expr_nullable  dd 0
hp_auto_x           dd 16
hp_auto_y           dd 16
hp_row_mode         dd 0
hp_row_max_h        dd 0
hp_has_x            dd 0
hp_has_y            dd 0
hp_has_w            dd 0
hp_has_h            dd 0
hp_win_has_w        dd 0
hp_win_has_h        dd 0
hp_has_statusbar    dd 0
mod_buf             dq 0
mod_buf_len         dq 0
mod_paths           dq 0
mod_count           dq 0
mod_path_tmp        rb 512

; Production App Metadata, Icon & Resource State
cli_icon_ptr        dq 0
cli_app_ptr         dq 0
cli_ver_ptr         dq 0
cli_author_ptr      dq 0
cli_desc_ptr        dq 0
cli_uac_ptr         dq 0
uac_level           dd 0
uac_src_off         dd 0
has_daemon          dd 0
daemon_is_svc       dd 0
daemon_interval     dd 1000
daemon_name_off     dq 0
daemon_tray_off     dq 0
daemon_ev_ptr       dq 0
daemon_ev_len       dq 0
daemon_ev_off       dd 0
daemon_tick_off     dd 0
daemon_start_ptr    dq 0
daemon_start_len    dq 0
daemon_start_off    dd 0
daemon_start_fn_off dd 0
daemon_stop_ptr     dq 0
daemon_stop_len     dq 0
daemon_stop_off     dd 0
daemon_stop_fn_off  dd 0
hp_shield           dd 0
has_app_name        dd 0
has_app_desc        dd 0
app_name_buf        rb 256
app_ver_buf         rb 64
app_author_buf      rb 256
app_desc_buf        rb 256
ver_copy_buf        rb 300
ver_orig_buf        rb 260
ver_maj             dw 1
ver_min             dw 0
ver_pat             dw 0
ver_bld             dw 0
ico_buf             dq 0
ico_count           dd 0
embed_buf           dq 0
embed_buf_len       dq 0
embed_count         dd 0
                    dd 0
embed_ptrs          rq EMBED_CAP
embed_sizes         rd EMBED_CAP
grp_icon_len        dd 0
ico_img_ptrs        rq 32
ico_img_sizes       rd 32
grp_icon_buf        rb 512
ver_info_buf        rb 4096
ver_info_len        dd 0
manifest_len        dd 0
manifest_buf        rb 2048
rsrc_leaf_doff      rd 64
rsrc_leaf_ptr       rq 64
rsrc_leaf_sz        rd 64

; Diagnostic & CLI Flags State
flag_debug          dd 0
flag_check_only     dd 0
flag_werror         dd 0
flag_no_color       dd 0
flag_force_color    dd 0
flag_no_warn        dd 0
use_color           dd 0
diag_err_count      dd 0
diag_warn_count     dd 0
diag_line           dd 0
diag_col            dd 0
diag_prev_start     dq 0
diag_prev_end       dq 0
diag_cur_start      dq 0
diag_cur_end        dq 0
diag_next_start     dq 0
diag_next_end       dq 0
diag_line_buf       dq 0
diag_req_sev        dd 0
diag_req_off        dd 0
diag_req_span       dd 0
diag_req_note_line  dd 0
diag_req_code       dq 0
diag_req_msg        dq 0
diag_req_subj_ptr   dq 0
diag_req_subj_len   dq 0
diag_req_label      dq 0
diag_req_label_sfx  dq 0
diag_req_note       dq 0
diag_req_help       dq 0
diag_req_sugg_ptr   dq 0
diag_req_sugg_len   dq 0
sugg_best_dist      dd 0
                    dd 0
sugg_best_ptr       dq 0
sugg_best_len       dq 0
lev_row0            rd 64
lev_row1            rd 64

; Codegen / Parser state
data_virt_len       dq G_VARS_BASE
rt_offsets          rq RT_MAX
rt_used             rb RT_MAX
peep_rbp_end        dq -1
peep_rbp_off        dd 0
peep_rbp_reg        db 0
                    rb 3
pe_subsystem        dw PE_SUBSYS_GUI
                    dw 0
has_win             dd 0
has_win_init        dd 0
win_init_off        dd 0
win_w               dd 640
win_h               dd 420
win_resizable       dd 0
win_title_off       dq 0
cur_scope           dd 0
next_scope_id       dd 0
cur_local_off       dd 0
temp_depth          dd 0
last_expr_type      dd 0
                    dd 0
cur_fn_ptr          dq 0

; Runtime string offsets in target .rdata
off_s_wndclass      dq 0
off_s_segoe         dq 0
off_s_user32        dq 0
off_s_setdpictx     dq 0
off_s_getdpiwin     dq 0
off_s_adjrect       dq 0
off_s_open          dq 0
off_s_empty         dq 0
off_s_app           dq 0
off_s_crlf          dq 0
off_s_items         dq 0
off_s_filter        dq 0
off_s_cls_static    dq 0
off_s_cls_button    dq 0
off_s_cls_edit      dq 0
off_s_cls_prog      dq 0
off_s_cls_list      dq 0
off_s_cls_combo     dq 0
off_s_cls_scroll    dq 0
off_s_cls_slider    dq 0
off_s_cls_status    dq 0
off_s_cls_tab       dq 0
off_s_cls_spin      dq 0
off_s_cls_date      dq 0
off_s_cls_cal       dq 0
off_s_cls_tree      dq 0
off_s_cls_lview     dq 0
off_s_cls_link      dq 0
off_s_cls_ip        dq 0
off_s_cls_hotkey    dq 0
off_s_cls_tooltip   dq 0
off_s_prompt_cls    dq 0
off_s_ok            dq 0
off_s_cancel        dq 0
off_s_input_title   dq 0
off_s_folder_title  dq 0
off_s_runas         dq 0
off_s_daemon_cls    dq 0
off_s_svc_default   dq 0
off_s_crash_pre     dq 0
off_s_crash_title   dq 0
off_s_db_dll        dq 0
off_s_db_open       dq 0
off_s_db_close      dq 0
off_s_db_exec       dq 0
off_s_db_prepare    dq 0
off_s_db_bind_int   dq 0
off_s_db_bind_text  dq 0
off_s_db_bind_null  dq 0
off_s_db_step       dq 0
off_s_db_col_count  dq 0
off_s_db_col_name   dq 0
off_s_db_col_int    dq 0
off_s_db_col_text   dq 0
off_s_db_finalize   dq 0
off_s_db_last_id    dq 0
off_s_db_changes    dq 0
off_s_db_errmsg     dq 0
off_s_db_pragmas    dq 0
off_s_db_begin      dq 0
off_s_db_commit     dq 0
off_s_db_rollback   dq 0
off_s_db_get_ver    dq 0
off_s_db_set_ver    dq 0
off_s_db_ct_pre     dq 0
off_s_db_ct_mid     dq 0
off_s_db_ct_end     dq 0
off_s_db_sel_pre    dq 0
off_s_db_where_id   dq 0
off_s_db_del_pre    dq 0
off_s_db_del_end    dq 0
off_s_db_cnt_pre    dq 0
off_s_db_ins_pre    dq 0
off_s_db_ins_mid    dq 0
off_s_db_ins_end    dq 0
off_s_db_comma      dq 0
off_s_db_qmark      dq 0
off_s_db_cqmark     dq 0
off_s_db_semi       dq 0
off_s_json_true     dq 0
off_s_json_false    dq 0
off_s_json_null     dq 0
off_s_http_dll      dq 0
off_s_http_ua       dq 0
off_s_http_get      dq 0
off_s_http_post     dq 0
off_s_http_json_ct  dq 0
off_s_http_ct_pre   dq 0
off_s_http_col_sp   dq 0
off_s_http_fn_open  dq 0
off_s_http_fn_crack dq 0
off_s_http_fn_conn  dq 0
off_s_http_fn_req   dq 0
off_s_http_fn_addh  dq 0
off_s_http_fn_send  dq 0
off_s_http_fn_recv  dq 0
off_s_http_fn_qhdr  dq 0
off_s_http_fn_qdata dq 0
off_s_http_fn_read  dq 0
off_s_http_fn_close dq 0
cur_ns_ptr          dq 0
cur_ns_len          dq 0
imp_ns_ptr          dq 0
imp_ns_len          dq 0

; PE64 Emitter state
pe_iat_off          dq 0
pe_ilt_off          dq 0
pe_idt_off          dq 0
pe_dll_iat_off      rq 8
pe_dll_ilt_off      rq 8
pe_dll_name_off     rq 8
pe_dll_count        rd 8
imp_iat_rdata_off   rq IMP_COUNT
imp_ilt_rdata_off   rq IMP_COUNT
imp_hname_rdata_off rq IMP_COUNT
pe_rva_text         dq 0
pe_vsz_text         dq 0
pe_rsz_text         dq 0
pe_raw_text         dq 0
pe_rva_rdata        dq 0
pe_vsz_rdata        dq 0
pe_rsz_rdata        dq 0
pe_raw_rdata        dq 0
pe_rva_data         dq 0
pe_vsz_data         dq 0
pe_rsz_data         dq 0
pe_raw_data         dq 0
pe_rva_rsrc         dq 0
pe_vsz_rsrc         dq 0
pe_rsz_rsrc         dq 0
pe_raw_rsrc         dq 0
pe_rva_reloc        dq 0
pe_vsz_reloc        dq 0
pe_rsz_reloc        dq 0
pe_raw_reloc        dq 0
pe_size_of_image    dq 0

; ============================================================================
section '.idata' import data readable writeable
; ============================================================================

library kernel32, 'KERNEL32.DLL'

import kernel32,\
       ExitProcess,     'ExitProcess',\
       GetCommandLineA, 'GetCommandLineA',\
       GetStdHandle,    'GetStdHandle',\
       GetConsoleMode,  'GetConsoleMode',\
       SetConsoleMode,  'SetConsoleMode',\
       CreateFileA,     'CreateFileA',\
       ReadFile,        'ReadFile',\
       WriteFile,       'WriteFile',\
       CloseHandle,     'CloseHandle',\
       VirtualAlloc,    'VirtualAlloc',\
       GetSystemTimeAsFileTime, 'GetSystemTimeAsFileTime',\
       GetModuleFileNameA, 'GetModuleFileNameA'
