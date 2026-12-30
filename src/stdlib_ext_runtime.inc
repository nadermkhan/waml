; ============================================================================
; Waml Compiler - Built-in Standard Library Extension Runtime (Layer 1)
; Modules: crypto.*, reg.*, sys.*, time.*, path.*
; Grounded in:
;   - Debray et al. (TOPLAS 2000): Per-module & per-routine dead-code
;     elimination — unused namespaces emit 0 bytes into the target PE64!
;   - Furr & Foster (PLDI 2005 / TOPLAS 2008) & Tan & Morrisett (ICFP 2007):
;     Safe pre-wrapped Win32 FFI eliminating buffer/encoding/handle defects.
;   - Green & Smith (IEEE S&P 2016): Usable, fail-safe CNG + DPAPI crypto.
;   - Stylos & Myers (FSE 2008 / CACM 2016): Cohesive high-level APIs.
; ============================================================================

; Pure PIC blob: bytes_to_hex(rcx=src, edx=len, r8=dst) -> rax=dst
stx_bytes_to_hex_blob:
    mov rax, r8
    test edx, edx
    jle .fin
.lp:
    movzx r9d, byte [rcx]
    mov r10d, r9d
    shr r10d, 4
    cmp r10b, 10
    jb .hi_d
    add r10b, 'a' - 10
    jmp .hi_s
.hi_d:
    add r10b, '0'
.hi_s:
    mov [r8], r10b
    and r9d, 15
    cmp r9b, 10
    jb .lo_d
    add r9b, 'a' - 10
    jmp .lo_s
.lo_d:
    add r9b, '0'
.lo_s:
    mov [r8 + 1], r9b
    inc rcx
    add r8, 2
    dec edx
    jnz .lp
.fin:
    mov byte [r8], 0
    ret
stx_bytes_to_hex_blob_end:

; Pure PIC blob: hex_to_bytes(rcx=hex, rdx=dst, r8d=max_bytes) -> eax=byte_count
stx_hex_to_bytes_blob:
    xor eax, eax
    test rcx, rcx
    jz .done
.lp:
    cmp eax, r8d
    jae .done
    movzx r9d, byte [rcx]
    test r9b, r9b
    jz .done
    movzx r10d, byte [rcx + 1]
    test r10b, r10b
    jz .done
    ; decode high nibble r9d
    cmp r9b, '0'
    jb .done
    cmp r9b, '9'
    jbe .h_num
    or r9b, 32
    cmp r9b, 'a'
    jb .done
    cmp r9b, 'f'
    ja .done
    sub r9b, 'a' - 10
    jmp .h_ok
.h_num:
    sub r9b, '0'
.h_ok:
    ; decode low nibble r10d
    cmp r10b, '0'
    jb .done
    cmp r10b, '9'
    jbe .l_num
    or r10b, 32
    cmp r10b, 'a'
    jb .done
    cmp r10b, 'f'
    ja .done
    sub r10b, 'a' - 10
    jmp .l_ok
.l_num:
    sub r10b, '0'
.l_ok:
    shl r9d, 4
    or r9d, r10d
    mov [rdx + rax], r9b
    inc eax
    add rcx, 2
    jmp .lp
.done:
    ret
stx_hex_to_bytes_blob_end:

; Pure PIC blob: reg_split_root(rcx=utf8_path) -> rax=HKEY root, rdx=subkey_ptr
; Recognizes HKCU\, HKLM\, HKCR\, HKU\ (case-insensitive); defaults to HKCU (0x80000001).
stx_reg_split_root_blob:
    mov rax, 0xFFFFFFFF80000001 ; HKEY_CURRENT_USER (sign-extended on x64!)
    mov rdx, rcx
    test rcx, rcx
    jz .done
    movzx r8d, byte [rcx]
    or r8b, 32
    cmp r8b, 'h'
    jne .done
    movzx r8d, byte [rcx + 1]
    or r8b, 32
    cmp r8b, 'k'
    jne .done
    movzx r8d, byte [rcx + 2]
    or r8b, 32
    ; HKU\...
    cmp r8b, 'u'
    jne .chk4
    cmp byte [rcx + 3], '\'
    je .is_hku
    cmp byte [rcx + 3], '/'
    jne .done
.is_hku:
    mov rax, 0xFFFFFFFF80000003 ; HKEY_USERS
    lea rdx, [rcx + 4]
    ret
.chk4:
    movzx r9d, byte [rcx + 3]
    or r9b, 32
    movzx r10d, byte [rcx + 4]
    cmp r10b, '\'
    je .has_sep
    cmp r10b, '/'
    jne .done
.has_sep:
    cmp r8b, 'c'
    jne .chk_lm
    cmp r9b, 'u'
    jne .chk_cr
    mov rax, 0xFFFFFFFF80000001 ; HKCU
    lea rdx, [rcx + 5]
    ret
.chk_cr:
    cmp r9b, 'r'
    jne .done
    mov rax, 0xFFFFFFFF80000000 ; HKCR
    lea rdx, [rcx + 5]
    ret
.chk_lm:
    cmp r8b, 'l'
    jne .done
    cmp r9b, 'm'
    jne .done
    mov rax, 0xFFFFFFFF80000002 ; HKLM
    lea rdx, [rcx + 5]
.done:
    ret
stx_reg_split_root_blob_end:

; Pure PIC blob: known_folder_id(rcx=name_utf8) -> eax = CSIDL (or -1=temp, -2=downloads, -3=unknown)
stx_known_folder_id_blob:
    mov rax, -3
    test rcx, rcx
    jz .done
    movzx r8d, byte [rcx]
    or r8b, 32
    movzx r9d, byte [rcx + 1]
    or r9b, 32
    cmp r8b, 't'                ; "temp"
    jne .c_d
    mov rax, -1
    ret
.c_d:
    cmp r8b, 'd'
    jne .c_a
    cmp r9b, 'e'                ; "desktop" -> CSIDL_DESKTOPDIRECTORY (0x10)
    jne .c_do
    mov eax, 0x10
    ret
.c_do:
    movzx r10d, byte [rcx + 2]
    or r10b, 32
    cmp r10b, 'w'               ; "downloads"
    jne .c_doc
    mov rax, -2
    ret
.c_doc:                         ; "documents" -> CSIDL_PERSONAL (0x05)
    mov eax, 0x05
    ret
.c_a:
    cmp r8b, 'a'                ; "appdata" -> CSIDL_APPDATA (0x1A)
    jne .c_l
    mov eax, 0x1A
    ret
.c_l:
    cmp r8b, 'l'                ; "localappdata" -> CSIDL_LOCAL_APPDATA (0x1C)
    jne .c_p
    mov eax, 0x1C
    ret
.c_p:
    cmp r8b, 'p'
    jne .done
    movzx r10d, byte [rcx + 3]
    or r10b, 32
    cmp r10b, 'g'               ; "programdata" -> CSIDL_COMMON_APPDATA (0x23)
    jne .c_prof
    mov eax, 0x23
    ret
.c_prof:                        ; "profile" -> CSIDL_PROFILE (0x28)
    mov eax, 0x28
.done:
    ret
stx_known_folder_id_blob_end:

; Pure PIC blob: ft_to_unix(rcx=filetime_u64, edx=is_ms) -> rax
stx_ft_to_unix_blob:
    mov rax, 0x019DB1DED53E8000 ; 116444736000000000 (1601->1970 in 100ns ticks)
    sub rcx, rax
    mov rax, rcx
    test edx, edx
    jnz .ms
    mov r8, 10000000
    jmp .div
.ms:
    mov r8, 10000
.div:
    xor rdx, rdx
    div r8
    ret
stx_ft_to_unix_blob_end:

; Pure PIC blob: fmt_iso(rcx=&SYSTEMTIME, rdx=dst) -> rax=dst ("YYYY-MM-DDTHH:MM:SS")
stx_fmt_iso_blob:
    push rbx
    mov rbx, rdx                ; save dst
    ; Year (4 digits)
    movzx eax, word [rcx + 0]
    mov r8d, 1000
    xor edx, edx
    div r8d
    add al, '0'
    mov [rbx + 0], al
    mov eax, edx
    mov r8d, 100
    xor edx, edx
    div r8d
    add al, '0'
    mov [rbx + 1], al
    mov eax, edx
    mov r8d, 10
    xor edx, edx
    div r8d
    add al, '0'
    add dl, '0'
    mov [rbx + 2], al
    mov [rbx + 3], dl
    mov byte [rbx + 4], '-'
    ; Helper inline pattern for 2-digit fields: Month(+2), Day(+6), Hour(+8), Min(+10), Sec(+12)
    movzx eax, word [rcx + 2]
    xor edx, edx
    div r8d
    add al, '0'
    add dl, '0'
    mov [rbx + 5], al
    mov [rbx + 6], dl
    mov byte [rbx + 7], '-'
    movzx eax, word [rcx + 6]
    xor edx, edx
    div r8d
    add al, '0'
    add dl, '0'
    mov [rbx + 8], al
    mov [rbx + 9], dl
    mov byte [rbx + 10], 'T'
    movzx eax, word [rcx + 8]
    xor edx, edx
    div r8d
    add al, '0'
    add dl, '0'
    mov [rbx + 11], al
    mov [rbx + 12], dl
    mov byte [rbx + 13], ':'
    movzx eax, word [rcx + 10]
    xor edx, edx
    div r8d
    add al, '0'
    add dl, '0'
    mov [rbx + 14], al
    mov [rbx + 15], dl
    mov byte [rbx + 16], ':'
    movzx eax, word [rcx + 12]
    xor edx, edx
    div r8d
    add al, '0'
    add dl, '0'
    mov [rbx + 17], al
    mov [rbx + 18], dl
    mov byte [rbx + 19], 0
    mov rax, rbx
    pop rbx
    ret
stx_fmt_iso_blob_end:

; Pure PIC blob: time_part(rcx=&SYSTEMTIME, edx=part 0..5) -> eax
stx_time_part_blob:
    xor eax, eax
    cmp edx, 0
    jne .p1
    movzx eax, word [rcx + 0]
    ret
.p1:
    cmp edx, 1
    jne .p2
    movzx eax, word [rcx + 2]
    ret
.p2:
    cmp edx, 2
    jne .p3
    movzx eax, word [rcx + 6]
    ret
.p3:
    cmp edx, 3
    jne .p4
    movzx eax, word [rcx + 8]
    ret
.p4:
    cmp edx, 4
    jne .p5
    movzx eax, word [rcx + 10]
    ret
.p5:
    cmp edx, 5
    jne .done
    movzx eax, word [rcx + 12]
.done:
    ret
stx_time_part_blob_end:

; Pure PIC blob: path_join(rcx=a, rdx=b, r8=dst) -> rax=dst
stx_path_join_blob:
    mov rax, r8
    mov r9, r8                  ; write cursor
    lea r10, [r8 + 4080]        ; cap
    ; Copy a
    test rcx, rcx
    jz .no_a
.cp_a:
    mov r11b, [rcx]
    test r11b, r11b
    jz .end_a
    cmp r9, r10
    jae .fin
    mov [r9], r11b
    inc r9
    inc rcx
    jmp .cp_a
.end_a:
    ; Strip trailing slashes from a (keep root if len==1)
.strip_a:
    cmp r9, r8
    jbe .no_a
    mov r11b, [r9 - 1]
    cmp r11b, '\'
    je .sa_dec
    cmp r11b, '/'
    jne .add_sep
.sa_dec:
    dec r9
    jmp .strip_a
.add_sep:
    ; Skip leading slashes from b
    test rdx, rdx
    jz .fin
.strip_b:
    mov r11b, [rdx]
    cmp r11b, '\'
    je .sb_inc
    cmp r11b, '/'
    jne .put_sep
.sb_inc:
    inc rdx
    jmp .strip_b
.put_sep:
    cmp byte [rdx], 0
    je .fin
    cmp r9, r8
    jbe .cp_b
    cmp r9, r10
    jae .fin
    mov byte [r9], '\'
    inc r9
    jmp .cp_b
.no_a:
    test rdx, rdx
    jz .fin
.cp_b:
    mov r11b, [rdx]
    test r11b, r11b
    jz .fin
    cmp r9, r10
    jae .fin
    mov [r9], r11b
    inc r9
    inc rdx
    jmp .cp_b
.fin:
    mov byte [r9], 0
    ret
stx_path_join_blob_end:

; Pure PIC blob: path_part(rcx=p, edx=mode 0=dir/1=base/2=ext, r8=dst) -> rax=dst
stx_path_part_blob:
    push rbx
    mov rax, r8
    mov byte [r8], 0
    test rcx, rcx
    jz .done
    ; Scan p to find end, last_sep (-1), last_dot_after_sep (-1)
    mov r9, rcx                 ; cur
    xor r10, r10                ; last_sep ptr (0 = none)
    xor r11, r11                ; last_dot ptr (0 = none)
.scan:
    mov bl, [r9]
    test bl, bl
    jz .scanned
    cmp bl, '\'
    je .is_sep
    cmp bl, '/'
    je .is_sep
    cmp bl, '.'
    jne .snx
    mov r11, r9
    jmp .snx
.is_sep:
    mov r10, r9
    xor r11, r11                ; dot before sep is not extension
.snx:
    inc r9
    jmp .scan
.scanned:
    cmp edx, 0
    je .do_dir
    cmp edx, 1
    je .do_base
    ; mode 2 = ext: copy from last_dot (r11) to r9
    test r11, r11
    jz .done
    mov rcx, r11
    jmp .copy_to_r9
.do_dir:
    test r10, r10
    jz .done
    mov r9, r10                 ; copy [rcx .. r10)
    jmp .copy_to_r9
.do_base:
    test r10, r10
    jz .copy_to_r9
    lea rcx, [r10 + 1]
.copy_to_r9:
    mov rdx, r8
    lea r10, [r8 + 4080]
.cp:
    cmp rcx, r9
    jae .cp_end
    cmp rdx, r10
    jae .cp_end
    mov bl, [rcx]
    mov [rdx], bl
    inc rcx
    inc rdx
    jmp .cp
.cp_end:
    mov byte [rdx], 0
.done:
    pop rbx
    ret
stx_path_part_blob_end:

; Helper: emit inline call to a pure PIC blob
macro stx_call_blob blob_lbl, blob_end {
    lea rsi, [blob_lbl]
    mov rcx, blob_end - blob_lbl
    mov al, 0xE8
    call emit_b
    mov eax, 5
    call emit_d
    mov al, 0xE9
    call emit_b
    mov eax, ecx
    call emit_d
    call emit_bytes
}

; Helper: emit LoadLibraryA(dll_off) + GetProcAddress(hDll, fn_off) -> RAX
macro stx_load_proc dll_off_var, fn_off_var {
    mov cl, REG_RCX
    mov rdx, [dll_off_var]
    call emit_lea_rdata
    mov rcx, IMP_LoadLibraryA
    call emit_call_iat
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, [fn_off_var]
    call emit_lea_rdata
    mov rcx, IMP_GetProcAddress
    call emit_call_iat
}

; ----------------------------------------------------------------------------
; emit_stdlib_ext_runtime() : Debray tree-shaken emitter for RT 217..233
; ----------------------------------------------------------------------------
emit_stdlib_ext_runtime:
    push rbx
    push r12
    push r13
    push r14
    push r15

    ; ========================================================================
    ; CRYPTO MODULE (bcrypt.dll + crypt32.dll)
    ; ========================================================================
    mov al, [rt_used + RT_CRYPTO_HASH]
    or al, [rt_used + RT_CRYPTO_RANDHEX]
    test al, al
    jz .skip_bcrypt_strs
    lea rsi, [stx_s_bcrypt]
    call rdata_add_zstr
    mov [off_s_stx_bcrypt], rax
    lea rsi, [stx_s_bopen]
    call rdata_add_zstr
    mov [off_s_stx_bopen], rax
    lea rsi, [stx_s_bcreate]
    call rdata_add_zstr
    mov [off_s_stx_bcreate], rax
    lea rsi, [stx_s_bhash]
    call rdata_add_zstr
    mov [off_s_stx_bhash], rax
    lea rsi, [stx_s_bfinish]
    call rdata_add_zstr
    mov [off_s_stx_bfinish], rax
    lea rsi, [stx_s_bdest]
    call rdata_add_zstr
    mov [off_s_stx_bdest], rax
    lea rsi, [stx_s_bclose]
    call rdata_add_zstr
    mov [off_s_stx_bclose], rax
    lea rsi, [stx_s_brand]
    call rdata_add_zstr
    mov [off_s_stx_brand], rax
    lea rsi, [stx_s_sha256]
    call rdata_add_zstr
    mov [off_s_stx_sha256], rax
.skip_bcrypt_strs:

    ; --- 217. RT_CRYPTO_HASH(rcx=data_utf8, rdx=key_or_0) -> rax = 64-char hex ---
    cmp byte [rt_used + RT_CRYPTO_HASH], 0
    je .skip_crypto_hash
    mov rcx, RT_CRYPTO_HASH
    call set_rt_entry
    mov ecx, 0xD0
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = data
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-16] = key (0 = SHA256, !=0 = HMAC-SHA256)
    mov ecx, 24
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-24] = hAlg
    mov ecx, 32
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-32] = hHash

    ; hDll = LoadLibraryA("bcrypt.dll") -> [rbp-40]
    mov cl, REG_RCX
    mov rdx, [off_s_stx_bcrypt]
    call emit_lea_rdata
    mov rcx, IMP_LoadLibraryA
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; wAlg = RT_UTF8_TO_WIDE("SHA256") -> [rbp-48]
    mov cl, REG_RCX
    mov rdx, [off_s_stx_sha256]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; BCryptOpenAlgorithmProvider(&hAlg, L"SHA256", 0, key!=0 ? 8 : 0)
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, [off_s_stx_bopen]
    call emit_lea_rdata
    mov rcx, IMP_GetProcAddress
    call emit_call_iat
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov cl, REG_R9
    mov edx, 8                  ; BCRYPT_ALG_HANDLE_HMAC_FLAG
    call emit_mov_reg_imm32
    pop rcx
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 24
    call emit_lea_rbp           ; &hAlg
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp       ; L"SHA256"
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w

    ; Compute keyLen -> [rbp-64] (0 if key==0)
    mov ecx, 64
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_lstrlenA
    call emit_call_iat
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    pop rcx
    call patch_rel32_here

    ; BCryptCreateHash(hAlg, &hHash, 0, 0, key, keyLen, 0)
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, [off_s_stx_bcreate]
    call emit_lea_rdata
    mov rcx, IMP_GetProcAddress
    call emit_call_iat
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg       ; pbSecret
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg       ; cbSecret
    mov ecx, 0x30
    xor edx, edx
    call emit_mov_rsp_imm32     ; dwFlags=0
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp       ; hAlg
    mov cl, REG_RDX
    mov edx, 32
    call emit_lea_rbp           ; &hHash
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w

    ; dataLen = lstrlenA(data) -> [rbp-72]
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, IMP_lstrlenA
    call emit_call_iat
    mov ecx, 72
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; BCryptHashData(hHash, data, dataLen, 0)
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, [off_s_stx_bhash]
    call emit_lea_rdata
    mov rcx, IMP_GetProcAddress
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 72
    call emit_mov_reg_rbp
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov ax, 0xD0FF
    call emit_w

    ; BCryptFinishHash(hHash, &[rbp-112], 32, 0)
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, [off_s_stx_bfinish]
    call emit_lea_rdata
    mov rcx, IMP_GetProcAddress
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 112
    call emit_lea_rbp
    mov cl, REG_R8
    mov edx, 32
    call emit_mov_reg_imm32
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov ax, 0xD0FF
    call emit_w

    ; BCryptDestroyHash(hHash) & BCryptCloseAlgorithmProvider(hAlg, 0)
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, [off_s_stx_bdest]
    call emit_lea_rdata
    mov rcx, IMP_GetProcAddress
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w

    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, [off_s_stx_bclose]
    call emit_lea_rdata
    mov rcx, IMP_GetProcAddress
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov ax, 0xD0FF
    call emit_w

    ; Format 32 digest bytes into scratch buffer via stx_bytes_to_hex_blob
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 112
    call emit_lea_rbp
    mov cl, REG_RDX
    mov edx, 32
    call emit_mov_reg_imm32
    stx_call_blob stx_bytes_to_hex_blob, stx_bytes_to_hex_blob_end
    call emit_epilogue

    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    call emit_epilogue
.skip_crypto_hash:

    ; --- 218. RT_CRYPTO_RANDHEX(rcx=byte_count) -> rax = hex string ---
    cmp byte [rt_used + RT_CRYPTO_RANDHEX], 0
    je .skip_crypto_rand
    mov rcx, RT_CRYPTO_RANDHEX
    call set_rt_entry
    mov ecx, 0x150
    call emit_prologue
    ; Clamp byte_count to 1..256
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    mov eax, 0x01F88348         ; cmp rax, 1
    call emit_d
    mov cl, CC_GE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov edx, 1
    call emit_mov_reg_imm32
    pop rcx
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 256
    call emit_mov_reg_imm32
    call emit_cmp_rcx_rax       ; compare 256 vs rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov edx, 256
    call emit_mov_reg_imm32
    pop rcx
    call patch_rel32_here
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-8] = clamped n

    stx_load_proc off_s_stx_bcrypt, off_s_stx_brand
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    ; BCryptGenRandom(0, &[rbp-272], n, 2)
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov edx, 272
    call emit_lea_rbp
    mov cl, REG_R8
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 2                  ; BCRYPT_USE_SYSTEM_PREFERRED_RNG
    call emit_mov_reg_imm32
    mov ax, 0xD0FF
    call emit_w

    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 272
    call emit_lea_rbp
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    stx_call_blob stx_bytes_to_hex_blob, stx_bytes_to_hex_blob_end
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    call emit_epilogue
.skip_crypto_rand:

    ; --- 219 & 220. DPAPI crypto.protect / crypto.unprotect (crypt32.dll) ---
    mov al, [rt_used + RT_CRYPTO_PROTECT]
    or al, [rt_used + RT_CRYPTO_UNPROTECT]
    test al, al
    jz .skip_dpapi_all
    lea rsi, [stx_s_crypt32]
    call rdata_add_zstr
    mov [off_s_stx_crypt32], rax
    lea rsi, [stx_s_cprot]
    call rdata_add_zstr
    mov [off_s_stx_cprot], rax
    lea rsi, [stx_s_cunprot]
    call rdata_add_zstr
    mov [off_s_stx_cunprot], rax

    cmp byte [rt_used + RT_CRYPTO_PROTECT], 0
    je .skip_cprot
    mov rcx, RT_CRYPTO_PROTECT
    call set_rt_entry
    mov ecx, 0x90
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = plaintext
    mov rcx, IMP_lstrlenA
    call emit_call_iat
    ; inBlob at [rbp-32]: cbData=len, pbData=plaintext; outBlob at [rbp-48]: zeroed
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_d_reg
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 48
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov ecx, 40
    xor edx, edx
    call emit_mov_rbp_q_imm

    stx_load_proc off_s_stx_crypt32, off_s_stx_cprot
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    ; CryptProtectData(&inBlob, 0, 0, 0, 0, 1, &outBlob)
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    mov edx, 1                  ; CRYPTPROTECT_UI_FORBIDDEN
    call emit_mov_rsp_imm32
    mov cl, REG_RAX
    mov edx, 48
    call emit_lea_rbp
    mov ecx, 0x30
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RCX
    mov edx, 32
    call emit_lea_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax

    ; Hex-encode outBlob.pbData ([rbp-40]), len=outBlob.cbData ([rbp-48]) into scratch (max 2000 bytes -> 4000 hex)
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp_sxd
    stx_call_blob stx_bytes_to_hex_blob, stx_bytes_to_hex_blob_end
    ; LocalFree(outBlob.pbData)
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, IMP_LocalFree
    call emit_call_iat
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    call emit_epilogue
.skip_cprot:

    cmp byte [rt_used + RT_CRYPTO_UNPROTECT], 0
    je .skip_dpapi_all
    mov rcx, RT_CRYPTO_UNPROTECT
    call set_rt_entry
    mov ecx, 0x90
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = hex_cipher
    ; Allocate 2048-byte decode buf -> [rbp-16]
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 2048
    call emit_mov_reg_imm32
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    ; Decode hex -> bytes
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 2048
    call emit_mov_reg_imm32
    stx_call_blob stx_hex_to_bytes_blob, stx_hex_to_bytes_blob_end
    ; inBlob at [rbp-32], outBlob at [rbp-48]
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_d_reg
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 48
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov ecx, 40
    xor edx, edx
    call emit_mov_rbp_q_imm

    stx_load_proc off_s_stx_crypt32, off_s_stx_cunprot
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    ; CryptUnprotectData(&inBlob, 0, 0, 0, 0, 1, &outBlob)
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    mov edx, 1
    call emit_mov_rsp_imm32
    mov cl, REG_RAX
    mov edx, 48
    call emit_lea_rbp
    mov ecx, 0x30
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RCX
    mov edx, 32
    call emit_lea_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax

    ; Copy outBlob.pbData (cbData bytes) into scratch + NUL
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 48
    call emit_mov_reg_rbp_sxd
    mov rcx, RT_MEM_COPY
    call emit_call_rt
    ; NUL terminate
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp_sxd
    mov eax, 0x000804C6         ; mov byte [rax+rcx], 0
    call emit_d
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, IMP_LocalFree
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    call emit_epilogue

    mov rcx, r12
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RAX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    call emit_epilogue
.skip_dpapi_all:

    ; ========================================================================
    ; REGISTRY MODULE (advapi32.dll Unicode *W)
    ; ========================================================================
    xor eax, eax
    mov rcx, RT_REG_GET_STR
.chk_reg_u:
    or al, [rt_used + rcx]
    inc rcx
    cmp rcx, RT_REG_DEL
    jbe .chk_reg_u
    test al, al
    jz .skip_reg_all

    lea rsi, [stx_s_advapi32]
    call rdata_add_zstr
    mov [off_s_stx_advapi32], rax
    lea rsi, [stx_s_ropen]
    call rdata_add_zstr
    mov [off_s_stx_ropen], rax
    lea rsi, [stx_s_rcreate]
    call rdata_add_zstr
    mov [off_s_stx_rcreate], rax
    lea rsi, [stx_s_rquery]
    call rdata_add_zstr
    mov [off_s_stx_rquery], rax
    lea rsi, [stx_s_rset]
    call rdata_add_zstr
    mov [off_s_stx_rset], rax
    lea rsi, [stx_s_rdelv]
    call rdata_add_zstr
    mov [off_s_stx_rdelv], rax
    lea rsi, [stx_s_rdelk]
    call rdata_add_zstr
    mov [off_s_stx_rdelk], rax
    lea rsi, [stx_s_rclose]
    call rdata_add_zstr
    mov [off_s_stx_rclose], rax

    ; --- 221. RT_REG_GET_STR(rcx=keyPath, rdx=valName) -> rax = utf8 ---
    cmp byte [rt_used + RT_REG_GET_STR], 0
    je .skip_reg_getstr
    mov rcx, RT_REG_GET_STR
    call set_rt_entry
    mov ecx, 0xA0
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; keyPath
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; valName
    mov ecx, 24
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-24] = hKey

    ; Split root HKEY ([rbp-32]) & subkey ([rbp-40])
    stx_call_blob stx_reg_split_root_blob, stx_reg_split_root_blob_end
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RDX
    call emit_mov_reg_reg
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; wSubKey
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; wValName

    ; RegOpenKeyExW(root, wSubKey, 0, KEY_READ=0x20019, &hKey)
    stx_load_proc off_s_stx_advapi32, off_s_stx_ropen
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 24
    call emit_lea_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 0x20019
    call emit_mov_reg_imm32
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax

    ; Alloc 4096-byte wide buffer -> [rbp-64], cbData=[rbp-72]=4094
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 4096
    call emit_mov_reg_imm32
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 72
    mov edx, 4094
    call emit_mov_rbp_d_imm

    ; RegQueryValueExW(hKey, wValName, 0, 0, wbuf, &cbData)
    stx_load_proc off_s_stx_advapi32, off_s_stx_rquery
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 72
    call emit_lea_rbp
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w
    mov ecx, 80
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; status

    ; RegCloseKey(hKey)
    stx_load_proc off_s_stx_advapi32, off_s_stx_rclose
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w

    mov cl, REG_RAX
    mov edx, 80
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax

    mov cl, REG_RCX
    mov edx, 64
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_TO_UTF8
    call emit_call_rt
    mov ecx, 88
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 64
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 88
    call emit_mov_reg_rbp
    call emit_epilogue

    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 64
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    call emit_epilogue
.skip_reg_getstr:

    ; --- 222. RT_REG_SET_STR(rcx=keyPath, rdx=valName, r8=val) -> rax = bool ---
    cmp byte [rt_used + RT_REG_SET_STR], 0
    je .skip_reg_setstr
    mov rcx, RT_REG_SET_STR
    call set_rt_entry
    mov ecx, 0xB0
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; val utf8
    mov ecx, 32
    xor edx, edx
    call emit_mov_rbp_q_imm     ; hKey

    stx_call_blob stx_reg_split_root_blob, stx_reg_split_root_blob_end
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; root
    mov cl, REG_RCX
    mov dl, REG_RDX
    call emit_mov_reg_reg
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; wSubKey
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; wValName
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; wVal

    ; Compute wchar byte length of wVal: loop until 0 -> (chars+1)*2 -> [rbp-72]
    ; Quick inline scan via MultiByteToWideChar(65001, 0, val_utf8, -1, 0, 0) * 2
    mov cl, REG_RCX
    mov edx, 65001
    call emit_mov_reg_imm32
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov rdx, -1
    call emit_mov_reg_imm64
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    xor edx, edx
    call emit_mov_rsp_imm32
    mov rcx, IMP_MultiByteToWideChar
    call emit_call_iat
    mov al, 0x48
    call emit_b
    mov ax, 0xE0D1              ; shl rax, 1
    call emit_w
    mov ecx, 72
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; cbData

    ; RegCreateKeyExW(root, wSubKey, 0, 0, 0, KEY_WRITE=0x20006, 0, &hKey, 0)
    stx_load_proc off_s_stx_advapi32, off_s_stx_rcreate
    mov ecx, 80
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    mov edx, 0x20006            ; KEY_WRITE
    call emit_mov_rsp_imm32
    mov ecx, 0x30
    xor edx, edx
    call emit_mov_rsp_imm32
    mov cl, REG_RAX
    mov edx, 32
    call emit_lea_rbp
    mov ecx, 0x38
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ecx, 0x40
    xor edx, edx
    call emit_mov_rsp_imm32
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RAX
    mov edx, 80
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax

    ; RegSetValueExW(hKey, wValName, 0, REG_SZ=1, wVal, cbData)
    stx_load_proc off_s_stx_advapi32, off_s_stx_rset
    mov ecx, 80
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 72
    call emit_mov_reg_rbp
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 1                  ; REG_SZ
    call emit_mov_reg_imm32
    mov cl, REG_RAX
    mov edx, 80
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w
    mov ecx, 88
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    stx_load_proc off_s_stx_advapi32, off_s_stx_rclose
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w

    mov cl, REG_RAX
    mov edx, 88
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_setcc_rax
    call emit_epilogue

    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
.skip_reg_setstr:

    ; --- 223. RT_REG_GET_INT(rcx=keyPath, rdx=valName) -> rax = int64 ---
    cmp byte [rt_used + RT_REG_GET_INT], 0
    je .skip_reg_getint
    mov rcx, RT_REG_GET_INT
    call set_rt_entry
    mov ecx, 0x90
    call emit_prologue
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    mov ecx, 24
    xor edx, edx
    call emit_mov_rbp_q_imm     ; hKey
    mov ecx, 64
    xor edx, edx
    call emit_mov_rbp_q_imm     ; out value (qword, zeroed)
    mov ecx, 72
    mov edx, 8
    call emit_mov_rbp_d_imm     ; cbData = 8 (supports REG_DWORD & REG_QWORD!)

    stx_call_blob stx_reg_split_root_blob, stx_reg_split_root_blob_end
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RDX
    call emit_mov_reg_reg
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    stx_load_proc off_s_stx_advapi32, off_s_stx_ropen
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 24
    call emit_lea_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 0x20019
    call emit_mov_reg_imm32
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax

    stx_load_proc off_s_stx_advapi32, off_s_stx_rquery
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 64
    call emit_lea_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 72
    call emit_lea_rbp
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w

    stx_load_proc off_s_stx_advapi32, off_s_stx_rclose
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w

    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    call emit_epilogue
.skip_reg_getint:

    ; --- 224. RT_REG_SET_INT(rcx=keyPath, rdx=valName, r8=val) -> rax = bool ---
    cmp byte [rt_used + RT_REG_SET_INT], 0
    je .skip_reg_setint
    mov rcx, RT_REG_SET_INT
    call set_rt_entry
    mov ecx, 0xA0
    call emit_prologue
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; [rbp-24] = val (dword)
    mov ecx, 32
    xor edx, edx
    call emit_mov_rbp_q_imm     ; hKey

    stx_call_blob stx_reg_split_root_blob, stx_reg_split_root_blob_end
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RDX
    call emit_mov_reg_reg
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    stx_load_proc off_s_stx_advapi32, off_s_stx_rcreate
    mov ecx, 80
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    mov edx, 0x20006
    call emit_mov_rsp_imm32
    mov ecx, 0x30
    xor edx, edx
    call emit_mov_rsp_imm32
    mov cl, REG_RAX
    mov edx, 32
    call emit_lea_rbp
    mov ecx, 0x38
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ecx, 0x40
    xor edx, edx
    call emit_mov_rsp_imm32
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RAX
    mov edx, 80
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax

    stx_load_proc off_s_stx_advapi32, off_s_stx_rset
    mov ecx, 80
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 24
    call emit_lea_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ecx, 0x28
    mov edx, 4                  ; sizeof(DWORD)
    call emit_mov_rsp_imm32
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 4                  ; REG_DWORD
    call emit_mov_reg_imm32
    mov cl, REG_RAX
    mov edx, 80
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w
    mov ecx, 88
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    stx_load_proc off_s_stx_advapi32, off_s_stx_rclose
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w

    mov cl, REG_RAX
    mov edx, 88
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_setcc_rax
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
.skip_reg_setint:

    ; --- 225. RT_REG_DEL(rcx=keyPath, rdx=valName) -> rax = bool ---
    cmp byte [rt_used + RT_REG_DEL], 0
    je .skip_reg_all
    mov rcx, RT_REG_DEL
    call set_rt_entry
    mov ecx, 0x90
    call emit_prologue
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; valName
    mov ecx, 24
    xor edx, edx
    call emit_mov_rbp_q_imm     ; hKey

    stx_call_blob stx_reg_split_root_blob, stx_reg_split_root_blob_end
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; root
    mov cl, REG_RCX
    mov dl, REG_RDX
    call emit_mov_reg_reg
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; wSubKey

    ; If valName == "" -> RegDeleteKeyW(root, wSubKey)
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x80
    call emit_b
    mov ax, 0x0038              ; cmp byte [rax], 0
    call emit_w
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    stx_load_proc off_s_stx_advapi32, off_s_stx_rdelk
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 40
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_setcc_rax
    call emit_epilogue

    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; wValName

    stx_load_proc off_s_stx_advapi32, off_s_stx_ropen
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 24
    call emit_lea_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 2                  ; KEY_SET_VALUE
    call emit_mov_reg_imm32
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax

    stx_load_proc off_s_stx_advapi32, off_s_stx_rdelv
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    stx_load_proc off_s_stx_advapi32, off_s_stx_rclose
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w

    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_setcc_rax
    call emit_epilogue
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue
.skip_reg_all:

    ; ========================================================================
    ; SYS & TIME KERNEL32/SHELL32 STRINGS (emitted only when sys/time used!)
    ; ========================================================================
    xor eax, eax
    mov rcx, RT_SYS_INFO
.chk_st_u:
    or al, [rt_used + rcx]
    inc rcx
    cmp rcx, RT_TIME_PART
    jbe .chk_st_u
    test al, al
    jz .skip_sys_time_all

    lea rsi, [stx_s_kernel32]
    call rdata_add_zstr
    mov [off_s_stx_kernel32], rax
    lea rsi, [stx_s_gsysinfo]
    call rdata_add_zstr
    mov [off_s_stx_gsysinfo], rax
    lea rsi, [stx_s_gmemstat]
    call rdata_add_zstr
    mov [off_s_stx_gmemstat], rax
    lea rsi, [stx_s_gcomp]
    call rdata_add_zstr
    mov [off_s_stx_gcomp], rax
    lea rsi, [stx_s_guser]
    call rdata_add_zstr
    mov [off_s_stx_guser], rax
    lea rsi, [stx_s_gtemp]
    call rdata_add_zstr
    mov [off_s_stx_gtemp], rax
    lea rsi, [stx_s_shell32]
    call rdata_add_zstr
    mov [off_s_stx_shell32], rax
    lea rsi, [stx_s_shfold]
    call rdata_add_zstr
    mov [off_s_stx_shfold], rax
    lea rsi, [stx_s_gltime]
    call rdata_add_zstr
    mov [off_s_stx_gltime], rax
    lea rsi, [stx_s_gft]
    call rdata_add_zstr
    mov [off_s_stx_gft], rax
    lea rsi, [stx_s_dl_sfx]
    call rdata_add_zstr
    mov [off_s_stx_dl_sfx], rax
    cmp qword [off_s_stx_advapi32], 0
    jne .st_adv_ok
    lea rsi, [stx_s_advapi32]
    call rdata_add_zstr
    mov [off_s_stx_advapi32], rax
.st_adv_ok:

    ; --- 226. RT_SYS_INFO(rcx=kind: 0=cpuCount, 1=ramTotalMB, 2=ramFreeMB) -> rax ---
    cmp byte [rt_used + RT_SYS_INFO], 0
    je .skip_sys_info
    mov rcx, RT_SYS_INFO
    call set_rt_entry
    mov ecx, 0x80
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    ; kind 0: GetSystemInfo(&[rbp-64]) -> dword [rbp-32] (+32 = dwNumberOfProcessors)
    stx_load_proc off_s_stx_kernel32, off_s_stx_gsysinfo
    mov cl, REG_RCX
    mov edx, 64
    call emit_lea_rbp
    mov ax, 0xD0FF
    call emit_w
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp_sxd
    call emit_epilogue

    ; kind 1/2: GlobalMemoryStatusEx(&[rbp-80]) -> +8=ullTotalPhys, +16=ullAvailPhys
    mov rcx, r12
    call patch_rel32_here
    mov ecx, 80
    mov edx, 64                 ; dwLength = 64
    call emit_mov_rbp_d_imm
    stx_load_proc off_s_stx_kernel32, off_s_stx_gmemstat
    mov cl, REG_RCX
    mov edx, 80
    call emit_lea_rbp
    mov ax, 0xD0FF
    call emit_w
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x01F88348         ; cmp rax, 1
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RAX
    mov edx, 72                 ; [rbp-80 + 8] = ullTotalPhys
    call emit_mov_reg_rbp
    call emit_jmp_placeholder
    mov r14, rax
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 64                 ; [rbp-80 + 16] = ullAvailPhys
    call emit_mov_reg_rbp
    mov rcx, r14
    call patch_rel32_here
    ; shr rax, 20 -> MB (48 C1 E8 14)
    mov eax, 0x14E8C148
    call emit_d
    call emit_epilogue
.skip_sys_info:

    ; --- 227. RT_SYS_NAME(rcx=kind: 0=userName, 1=computerName) -> rax = utf8 ---
    cmp byte [rt_used + RT_SYS_NAME], 0
    je .skip_sys_name
    mov rcx, RT_SYS_NAME
    call set_rt_entry
    mov ecx, 0x260
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov ecx, 16
    mov edx, 260
    call emit_mov_rbp_d_imm     ; [rbp-16] = cch = 260
    mov ecx, 544
    xor edx, edx
    call emit_mov_rbp_q_imm     ; zero start of wbuf at [rbp-544]

    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    stx_load_proc off_s_stx_advapi32, off_s_stx_guser
    call emit_jmp_placeholder
    mov r13, rax
    mov rcx, r12
    call patch_rel32_here
    stx_load_proc off_s_stx_kernel32, off_s_stx_gcomp
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 544
    call emit_lea_rbp
    mov cl, REG_RDX
    mov edx, 16
    call emit_lea_rbp
    mov ax, 0xD0FF
    call emit_w
    mov cl, REG_RCX
    mov edx, 544
    call emit_lea_rbp
    mov rcx, RT_WIDE_TO_UTF8
    call emit_call_rt
    call emit_epilogue
.skip_sys_name:

    ; --- 228. RT_SYS_KNOWN_FOLDER(rcx=name_utf8) -> rax = utf8 path ---
    cmp byte [rt_used + RT_SYS_KNOWN_FOLDER], 0
    je .skip_sys_kf
    mov rcx, RT_SYS_KNOWN_FOLDER
    call set_rt_entry
    mov ecx, 0x290
    call emit_prologue
    mov ecx, 560
    xor edx, edx
    call emit_mov_rbp_q_imm     ; wbuf at [rbp-560]

    stx_call_blob stx_known_folder_id_blob, stx_known_folder_id_blob_end
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-8] = csidl (-1=temp, -2=downloads, -3=unknown)
    mov eax, 0xFDF88348         ; cmp rax, -3
    call emit_d
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax

    ; Check -1 (temp -> GetTempPathW(260, wbuf))
    mov eax, 0xFFF88348         ; cmp rax, -1
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r13, rax
    stx_load_proc off_s_stx_kernel32, off_s_stx_gtemp
    mov cl, REG_RCX
    mov edx, 260
    call emit_mov_reg_imm32
    mov cl, REG_RDX
    mov edx, 560
    call emit_lea_rbp
    mov ax, 0xD0FF
    call emit_w
    mov cl, REG_RCX
    mov edx, 560
    call emit_lea_rbp
    mov rcx, RT_WIDE_TO_UTF8
    call emit_call_rt
    call emit_epilogue

    ; SHGetFolderPathW(0, csidl, 0, 0, wbuf) (if -2 downloads -> use 0x28 profile + "\\Downloads")
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov ecx, 16
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-16] = is_downloads = 0
    mov eax, 0xFEF88348         ; cmp rax, -2
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov ecx, 8
    mov edx, 0x28               ; CSIDL_PROFILE
    call emit_mov_rbp_q_imm
    mov ecx, 16
    mov edx, 1
    call emit_mov_rbp_q_imm
    pop rcx
    call patch_rel32_here

    stx_load_proc off_s_stx_shell32, off_s_stx_shfold
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 560
    call emit_lea_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov ax, 0xD0FF
    call emit_w
    mov cl, REG_RCX
    mov edx, 560
    call emit_lea_rbp
    mov rcx, RT_WIDE_TO_UTF8
    call emit_call_rt
    ; If is_downloads == 1 -> RT_STRCAT(rax, "\\Downloads")
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, [off_s_stx_dl_sfx]
    call emit_lea_rdata
    mov rcx, RT_STRCAT
    call emit_call_rt
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    pop rcx
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    call emit_epilogue

    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    call emit_epilogue
.skip_sys_kf:

    ; --- 229. RT_TIME_UNIX(rcx=is_ms) -> rax = epoch sec or ms ---
    cmp byte [rt_used + RT_TIME_UNIX], 0
    je .skip_time_unix
    mov rcx, RT_TIME_UNIX
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; is_ms
    stx_load_proc off_s_stx_kernel32, off_s_stx_gft
    mov cl, REG_RCX
    mov edx, 16
    call emit_lea_rbp
    mov ax, 0xD0FF
    call emit_w
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    stx_call_blob stx_ft_to_unix_blob, stx_ft_to_unix_blob_end
    call emit_epilogue
.skip_time_unix:

    ; --- 230. RT_TIME_ISO() -> rax = "YYYY-MM-DDTHH:MM:SS" ---
    cmp byte [rt_used + RT_TIME_ISO], 0
    je .skip_time_iso
    mov rcx, RT_TIME_ISO
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    stx_load_proc off_s_stx_kernel32, off_s_stx_gltime
    mov cl, REG_RCX
    mov edx, 24
    call emit_lea_rbp           ; SYSTEMTIME (16 bytes)
    mov ax, 0xD0FF
    call emit_w
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 24
    call emit_lea_rbp
    stx_call_blob stx_fmt_iso_blob, stx_fmt_iso_blob_end
    call emit_epilogue
.skip_time_iso:

    ; --- 231. RT_TIME_PART(rcx=part 0..5) -> rax ---
    cmp byte [rt_used + RT_TIME_PART], 0
    je .skip_sys_time_all
    mov rcx, RT_TIME_PART
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    stx_load_proc off_s_stx_kernel32, off_s_stx_gltime
    mov cl, REG_RCX
    mov edx, 24
    call emit_lea_rbp
    mov ax, 0xD0FF
    call emit_w
    mov cl, REG_RCX
    mov edx, 24
    call emit_lea_rbp
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    stx_call_blob stx_time_part_blob, stx_time_part_blob_end
    call emit_epilogue
.skip_sys_time_all:

    ; ========================================================================
    ; PATH MODULE (pure PIC UTF-8 path helpers — zero DLL calls!)
    ; ========================================================================
    cmp byte [rt_used + RT_PATH_JOIN], 0
    je .skip_path_join
    mov rcx, RT_PATH_JOIN
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    stx_call_blob stx_path_join_blob, stx_path_join_blob_end
    call emit_epilogue
.skip_path_join:

    cmp byte [rt_used + RT_PATH_PART], 0
    je .skip_path_part
    mov rcx, RT_PATH_PART
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    stx_call_blob stx_path_part_blob, stx_path_part_blob_end
    call emit_epilogue
.skip_path_part:

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; Lazy strings for Layer 1 Standard Library Extension
stx_s_bcrypt    db 'bcrypt.dll', 0
stx_s_bopen     db 'BCryptOpenAlgorithmProvider', 0
stx_s_bcreate   db 'BCryptCreateHash', 0
stx_s_bhash     db 'BCryptHashData', 0
stx_s_bfinish   db 'BCryptFinishHash', 0
stx_s_bdest     db 'BCryptDestroyHash', 0
stx_s_bclose    db 'BCryptCloseAlgorithmProvider', 0
stx_s_brand     db 'BCryptGenRandom', 0
stx_s_sha256    db 'SHA256', 0
stx_s_crypt32   db 'crypt32.dll', 0
stx_s_cprot     db 'CryptProtectData', 0
stx_s_cunprot   db 'CryptUnprotectData', 0
stx_s_advapi32  db 'advapi32.dll', 0
stx_s_ropen     db 'RegOpenKeyExW', 0
stx_s_rcreate   db 'RegCreateKeyExW', 0
stx_s_rquery    db 'RegQueryValueExW', 0
stx_s_rset      db 'RegSetValueExW', 0
stx_s_rdelv     db 'RegDeleteValueW', 0
stx_s_rdelk     db 'RegDeleteKeyW', 0
stx_s_rclose    db 'RegCloseKey', 0
stx_s_kernel32  db 'kernel32.dll', 0
stx_s_gsysinfo  db 'GetSystemInfo', 0
stx_s_gmemstat  db 'GlobalMemoryStatusEx', 0
stx_s_gcomp     db 'GetComputerNameW', 0
stx_s_guser     db 'GetUserNameW', 0
stx_s_gtemp     db 'GetTempPathW', 0
stx_s_shell32   db 'shell32.dll', 0
stx_s_shfold    db 'SHGetFolderPathW', 0
stx_s_gltime    db 'GetLocalTime', 0
stx_s_gft       db 'GetSystemTimeAsFileTime', 0
stx_s_dl_sfx    db '\Downloads', 0
