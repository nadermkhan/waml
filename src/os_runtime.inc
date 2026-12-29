; ============================================================================
; Waml Compiler - Native OS Essentials Runtime (Debray Tree-Shaken)
;   - env.*       : env.args(), env.get(name)
;   - fs.*        : fs.exists(p), fs.isDir(p), fs.mkdir(p), fs.remove(p), fs.listDir(p)
;   - clipboard.* : clipboard.set(s), clipboard.get()
;   - process.*   : process.run(cmd), process.exitCode()
; Emitted ONLY when any of RT_ENV_ARGS..RT_PROC_RUN is used.
; ============================================================================

; Pure PIC blob: measure UTF-16LE wide char length (rcx = wstr) -> rax = char count
rt_wstrlen_blob:
    xor rax, rax
    test rcx, rcx
    jz .done
.lp:
    cmp word [rcx + rax*2], 0
    je .done
    inc rax
    jmp .lp
.done:
    ret
rt_wstrlen_blob_end:

emit_os_runtime:
    push rbx
    push r12
    push r13
    push r14
    push r15

    lea rsi, [rt_s_fs_wild]
    call rdata_add_zstr
    mov [off_s_fs_wild], rax
    lea rsi, [rt_s_dot]
    call rdata_add_zstr
    mov [off_s_dot], rax
    lea rsi, [rt_s_dotdot]
    call rdata_add_zstr
    mov [off_s_dotdot], rax

    call emit_jmp_placeholder
    push rax
    mov rax, [text_len]
    mov r15, rax                ; r15 = wstrlen helper offset (saved locally? push on stack!)
    lea rsi, [rt_wstrlen_blob]
    mov rcx, rt_wstrlen_blob_end - rt_wstrlen_blob
    call emit_bytes
    pop rcx
    call patch_rel32_here
    push r15                    ; [rsp] = wstrlen_off

    ; ========================================================================
    ; 161. RT_ENV_ARGS() -> rax = array of UTF-8 CLI arguments (tag 2)
    ; ========================================================================
    mov rcx, RT_ENV_ARGS
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov rcx, RT_ARR_NEW
    call emit_call_rt
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; arr
    mov rcx, IMP_GetCommandLineW
    call emit_call_iat
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 16
    call emit_lea_rbp           ; &argc (dword at [rbp-16])
    mov rcx, IMP_CommandLineToArgvW
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; argv**
    mov ecx, 32
    xor edx, edx
    call emit_mov_rbp_q_imm     ; i = 0
    mov r13, [text_len]
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xC089              ; zero-extend argc
    call emit_w
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    call emit_cmp_rcx_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    mov r14, rax
    ; argv[i] -> RT_WIDE_TO_UTF8 -> RT_STR_DUP -> RT_ARR_PUSH(arr, s, 2)
    mov cl, REG_RDX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov eax, 0xCA0C8B48         ; mov rcx, [rdx + rcx*8]
    call emit_d
    mov rcx, RT_WIDE_TO_UTF8
    call emit_call_rt
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_STR_DUP
    call emit_call_rt
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov rdx, 2
    call emit_mov_reg_imm64
    mov rcx, RT_ARR_PUSH
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r13
    call emit_jmp_to
    mov rcx, r14
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_LocalFree
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    call emit_epilogue

    ; ========================================================================
    ; 162. RT_ENV_GET(rcx = name) -> rax = UTF-8 value (or "" if unset)
    ; ========================================================================
    mov rcx, RT_ENV_GET
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; wname
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_GetEnvironmentVariableW
    call emit_call_iat
    mov ax, 0xC089
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; wchars
    mov al, 0x48
    call emit_b
    mov ax, 0xE0D1              ; bytes = wchars * 2
    call emit_w
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; wbuf
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, IMP_GetEnvironmentVariableW
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_TO_UTF8
    call emit_call_rt
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; utf8
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt
    mov cl, REG_RAX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    call emit_epilogue

    ; ========================================================================
    ; 163. RT_FS_EXISTS(rcx = path) -> 1/0
    ; 164. RT_FS_IS_DIR(rcx = path) -> 1/0
    ; ========================================================================
    mov rcx, RT_FS_EXISTS
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_GetFileAttributesW
    call emit_call_iat
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0xFFFFFFFF
    call emit_d
    mov cl, CC_NE
    call emit_setcc_rax
    call emit_epilogue

    mov rcx, RT_FS_IS_DIR
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_GetFileAttributesW
    call emit_call_iat
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 0xFFFFFFFF
    call emit_d
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov al, 0xA9                ; test eax, 0x10 (FILE_ATTRIBUTE_DIRECTORY)
    call emit_b
    mov eax, 0x10
    call emit_d
    mov cl, CC_NE
    call emit_setcc_rax
    call emit_epilogue
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue

    ; ========================================================================
    ; 165. RT_FS_MKDIR(rcx = path) -> 1/0
    ; ========================================================================
    mov rcx, RT_FS_MKDIR
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_CreateDirectoryW
    call emit_call_iat
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xC085
    call emit_w
    mov cl, CC_NE
    call emit_setcc_rax
    call emit_epilogue

    ; ========================================================================
    ; 166. RT_FS_REMOVE(rcx = path) -> tries DeleteFileW then RemoveDirectoryW
    ; ========================================================================
    mov rcx, RT_FS_REMOVE
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_DeleteFileW
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, IMP_RemoveDirectoryW
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xC085
    call emit_w
    mov cl, CC_NE
    call emit_setcc_rax
    call emit_epilogue

    ; ========================================================================
    ; 167. RT_FS_LIST_DIR(rcx = dir) -> rax = array of entry names (tag 2)
    ; ========================================================================
    mov rcx, RT_FS_LIST_DIR
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; dir
    mov rcx, RT_ARR_NEW
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; arr
    ; pat = dir + "\*"
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, [off_s_fs_wild]
    call emit_lea_rdata
    mov rcx, RT_STRCAT
    call emit_call_rt
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; wpat
    ; Alloc WIN32_FIND_DATAW (600 bytes) on heap
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 600
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; wfd
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_FindFirstFileW
    call emit_call_iat
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; hFind
    mov cl, REG_RCX
    mov rdx, -1
    call emit_mov_reg_imm64
    call emit_cmp_rcx_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax

    mov r13, [text_len]         ; find_lp
    ; wfd + 44 -> UTF-8 name
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov eax, 0x2CC18348         ; add rcx, 44
    call emit_d
    mov rcx, RT_WIDE_TO_UTF8
    call emit_call_rt
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; name
    ; Skip "." and ".."
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, [off_s_dot]
    call emit_lea_rdata
    mov rcx, IMP_lstrcmpA
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, [off_s_dotdot]
    call emit_lea_rdata
    mov rcx, IMP_lstrcmpA
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, RT_STR_DUP
    call emit_call_rt
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov rdx, 2
    call emit_mov_reg_imm64
    mov rcx, RT_ARR_PUSH
    call emit_call_rt
    pop rcx
    call patch_rel32_here
    pop rcx
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, IMP_FindNextFileW
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov rcx, r13
    call emit_jmp_to
    pop rcx
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, IMP_FindClose
    call emit_call_iat

    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_epilogue

    ; ========================================================================
    ; 168. RT_CLIP_SET(rcx = text) -> 1 on success
    ; ========================================================================
    pop r15                     ; wstrlen_off
    mov rcx, RT_CLIP_SET
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; wstr
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov ecx, r15d
    call emit_call_text_off     ; wlen
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF              ; wlen + 1
    call emit_w
    mov al, 0x48
    call emit_b
    mov ax, 0xE0D1              ; bytes = (wlen + 1) * 2
    call emit_w
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; bytes
    mov cl, REG_RCX
    mov rdx, 2                  ; GMEM_MOVEABLE
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_GlobalAlloc
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; hMem
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_GlobalLock
    call emit_call_iat
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_MEM_COPY
    call emit_call_rt
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_GlobalUnlock
    call emit_call_iat
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_OpenClipboard
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    mov rcx, IMP_EmptyClipboard
    call emit_call_iat
    mov cl, REG_RCX
    mov rdx, 13                 ; CF_UNICODETEXT
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_SetClipboardData
    call emit_call_iat
    mov rcx, IMP_CloseClipboard
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    call emit_epilogue
    mov rcx, r13
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue

    ; ========================================================================
    ; 169. RT_CLIP_GET() -> rax = UTF-8 clipboard text (or "")
    ; ========================================================================
    mov rcx, RT_CLIP_GET
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov cl, REG_RAX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; res = ""
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_OpenClipboard
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov rdx, 13                 ; CF_UNICODETEXT
    call emit_mov_reg_imm64
    mov rcx, IMP_GetClipboardData
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; hMem
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_GlobalLock
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r14, rax
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_WIDE_TO_UTF8
    call emit_call_rt
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, IMP_GlobalUnlock
    call emit_call_iat
    mov rcx, r14
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
    mov rcx, IMP_CloseClipboard
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    call emit_epilogue

    ; ========================================================================
    ; 170. RT_PROC_RUN(rcx = cmd) -> rax = captured stdout string; sets G_PROC_EXIT
    ; ========================================================================
    mov rcx, RT_PROC_RUN
    call set_rt_entry
    mov ecx, 0x1A0              ; locals + SA(24) + SI(104) + PI(24) + 10 Win64 args
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; cmd
    mov cl, REG_RAX
    mov rdx, -1
    call emit_mov_reg_imm64
    mov rcx, G_PROC_EXIT
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; Zero SA [rbp-104..81], SI [rbp-208..105], PI [rbp-232..209]
    mov r12d, 232
.z_proc:
    mov ecx, r12d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r12d, 8
    cmp r12d, 80
    jae .z_proc

    ; SA: nLength=24 at [rbp-104], bInheritHandle=1 at [rbp-88]
    mov ecx, 104
    mov edx, 24
    call emit_mov_rbp_d_imm
    mov ecx, 88
    mov edx, 1
    call emit_mov_rbp_d_imm

    ; CreatePipe(&hRead [rbp-16], &hWrite [rbp-24], &SA [rbp-104], 0)
    mov cl, REG_RCX
    mov edx, 16
    call emit_lea_rbp
    mov cl, REG_RDX
    mov edx, 24
    call emit_lea_rbp
    mov cl, REG_R8
    mov edx, 104
    call emit_lea_rbp
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_CreatePipe
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax

    ; SetHandleInformation(hRead, HANDLE_FLAG_INHERIT=1, 0)
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, 1
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_SetHandleInformation
    call emit_call_iat

    ; Populate STARTUPINFOW at [rbp-208]: cb=104 (+0), dwFlags=0x101 (+60), hStdOutput/Err (+88/+96)
    mov ecx, 208
    mov edx, 104
    call emit_mov_rbp_d_imm
    mov ecx, 148                ; 208 - 60 = 148
    mov edx, 0x101              ; STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW
    call emit_mov_rbp_d_imm
    mov cl, REG_RAX
    mov edx, 24                 ; hWrite
    call emit_mov_reg_rbp
    mov ecx, 120                ; 208 - 88 = 120
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 112                ; 208 - 96 = 112
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Writable UTF-16LE command line copy on heap -> [rbp-32]
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov ecx, r15d
    call emit_call_text_off
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov al, 0x48
    call emit_b
    mov ax, 0xE0D1
    call emit_w
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; wbytes
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; wcmd_rw
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, RT_MEM_COPY
    call emit_call_rt
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt

    ; CreateProcessW(0, wcmd_rw, 0, 0, 1, CREATE_NO_WINDOW=0x08000000, 0, 0, &SI, &PI)
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    mov edx, 32
    call emit_mov_reg_rbp
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov ecx, 0x20
    mov edx, 1                  ; bInheritHandles = TRUE
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    mov edx, 0x08000000         ; CREATE_NO_WINDOW
    call emit_mov_rsp_imm32
    mov ecx, 0x30
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x38
    xor edx, edx
    call emit_mov_rsp_imm32
    mov cl, REG_RAX
    mov edx, 208
    call emit_lea_rbp           ; &SI
    mov ecx, 0x40
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov cl, REG_RAX
    mov edx, 232
    call emit_lea_rbp           ; &PI
    mov ecx, 0x48
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov rcx, IMP_CreateProcessW
    call emit_call_iat
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; ok
    ; Always close parent's hWrite & free wcmd_rw
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_CloseHandle
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt

    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    mov ax, 0xC085
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax                ; -> fail_close_read

    ; Allocate growable output buffer (4096 initial) -> buf=[rbp-56], len=[rbp-64], cap=[rbp-72]
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 4096
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 64
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov ecx, 72
    mov edx, 4096
    call emit_mov_rbp_q_imm

    ; ReadFile loop until EOF
    mov r14, [text_len]
    ; Ensure at least 1024 bytes free
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov rdx, 1025
    call emit_mov_reg_imm64
    mov al, 0x48
    call emit_b
    mov ax, 0xC801              ; rax = len + 1025
    call emit_w
    mov cl, REG_RCX
    mov edx, 72
    call emit_mov_reg_rbp       ; cap
    call emit_cmp_rcx_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    push rax                    ; -> cap_ok
    mov cl, REG_RAX
    mov edx, 72
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xE0D1              ; newCap = cap * 2
    call emit_w
    mov ecx, 72
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; newBuf
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 64
    call emit_mov_reg_rbp
    mov rcx, RT_MEM_COPY
    call emit_call_rt
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 48
    call emit_mov_reg_rbp
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    pop rcx
    call patch_rel32_here

    ; ReadFile(hRead, buf + len, 1024, &got [rbp-40], 0)
    mov ecx, 40
    xor edx, edx
    call emit_mov_rbp_d_imm
    mov cl, REG_RDX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC201
    call emit_w
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov rdx, 1024
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 40
    call emit_lea_rbp
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    mov rcx, IMP_ReadFile
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    mov ax, 0xC089
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RCX
    mov edx, 64
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC101
    call emit_w
    mov ecx, 64
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov cl, REG_RDX
    mov edx, 56
    call emit_mov_reg_rbp
    mov eax, 0x000A04C6         ; buf[len] = 0
    call emit_d
    mov rcx, r14
    call emit_jmp_to

    pop rcx
    call patch_rel32_here
    pop rcx
    call patch_rel32_here

    ; WaitForSingleObject(PI.hProcess [rbp-232], INFINITE) & GetExitCodeProcess
    mov cl, REG_RCX
    mov edx, 232
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, -1
    call emit_mov_reg_imm64
    mov rcx, IMP_WaitForSingleObject
    call emit_call_iat
    mov ecx, 40
    xor edx, edx
    call emit_mov_rbp_d_imm
    mov cl, REG_RCX
    mov edx, 232
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 40
    call emit_lea_rbp
    mov rcx, IMP_GetExitCodeProcess
    call emit_call_iat
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    mov ax, 0xC089
    call emit_w
    mov rcx, G_PROC_EXIT
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; Close PI.hProcess, PI.hThread, hRead
    mov cl, REG_RCX
    mov edx, 232
    call emit_mov_reg_rbp
    mov rcx, IMP_CloseHandle
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 224                ; PI.hThread
    call emit_mov_reg_rbp
    mov rcx, IMP_CloseHandle
    call emit_call_iat
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, IMP_CloseHandle
    call emit_call_iat

    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    call emit_epilogue

    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, IMP_CloseHandle
    call emit_call_iat
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov rdx, [off_s_empty]
    call emit_lea_rdata
    call emit_epilogue

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

rt_s_fs_wild    db '\*', 0
rt_s_dot        db '.', 0
rt_s_dotdot     db '..', 0
