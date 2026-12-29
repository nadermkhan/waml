; ============================================================================
; Waml Compiler - Native WinHTTP HTTPS/HTTP Client Runtime (Debray Tree-Shaken)
; Dynamically resolves Windows built-in winhttp.dll (TLS 1.3 + OS cert store).
; Emitted ONLY when http.* is called. Zero bundled DLLs, zero extra PE imports.
; ============================================================================

emit_http_runtime:
    push rbx
    push r12
    push r13
    push r14
    push r15

    ; Emit WinHTTP strings lazily only when http.* is used
    macro _add_http_str dst, lbl {
        lea rsi, [lbl]
        call rdata_add_zstr
        mov [dst], rax
    }
    _add_http_str off_s_http_dll,      rt_s_http_dll
    _add_http_str off_s_http_ua,       rt_s_http_ua
    _add_http_str off_s_http_ct_pre,   rt_s_http_ct_pre
    _add_http_str off_s_http_col_sp,   rt_s_http_col_sp
    _add_http_str off_s_http_fn_open,  rt_s_http_fn_open
    _add_http_str off_s_http_fn_crack, rt_s_http_fn_crack
    _add_http_str off_s_http_fn_conn,  rt_s_http_fn_conn
    _add_http_str off_s_http_fn_req,   rt_s_http_fn_req
    _add_http_str off_s_http_fn_addh,  rt_s_http_fn_addh
    _add_http_str off_s_http_fn_send,  rt_s_http_fn_send
    _add_http_str off_s_http_fn_recv,  rt_s_http_fn_recv
    _add_http_str off_s_http_fn_qhdr,  rt_s_http_fn_qhdr
    _add_http_str off_s_http_fn_qdata, rt_s_http_fn_qdata
    _add_http_str off_s_http_fn_read,  rt_s_http_fn_read
    _add_http_str off_s_http_fn_close, rt_s_http_fn_close

    ; Helper macro: call [G_HTTP_FN_*] via RAX (preserves RCX, RDX, R8, R9)
    macro emit_call_http_fn g_slot {
        mov cl, REG_RAX
        mov rdx, g_slot
        call emit_mov_reg_data
        mov ax, 0xD0FF          ; call rax
        call emit_w
    }

    ; ========================================================================
    ; 140. RT_HTTP_INIT() -> rax = 1 if winhttp.dll resolved, 0 on failure
    ; ========================================================================
    mov rcx, RT_HTTP_INIT
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov cl, REG_RAX
    mov rdx, G_HTTP_DLL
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

    mov cl, REG_RCX
    mov rdx, [off_s_http_dll]
    call emit_lea_rdata
    mov rcx, IMP_LoadLibraryA
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    call emit_epilogue          ; returns 0
    mov rcx, r12
    call patch_rel32_here
    mov rcx, G_HTTP_DLL
    mov dl, REG_RAX
    call emit_mov_data_reg

    macro emit_resolve_http name_off_var, target_slot {
        mov cl, REG_RCX
        mov rdx, G_HTTP_DLL
        call emit_mov_reg_data
        mov cl, REG_RDX
        mov rdx, [name_off_var]
        call emit_lea_rdata
        mov rcx, IMP_GetProcAddress
        call emit_call_iat
        mov rcx, target_slot
        mov dl, REG_RAX
        call emit_mov_data_reg
    }
    emit_resolve_http off_s_http_fn_open,  G_HTTP_FN_OPEN
    emit_resolve_http off_s_http_fn_crack, G_HTTP_FN_CRACK
    emit_resolve_http off_s_http_fn_conn,  G_HTTP_FN_CONNECT
    emit_resolve_http off_s_http_fn_req,   G_HTTP_FN_OPENREQ
    emit_resolve_http off_s_http_fn_addh,  G_HTTP_FN_ADDHDR
    emit_resolve_http off_s_http_fn_send,  G_HTTP_FN_SEND
    emit_resolve_http off_s_http_fn_recv,  G_HTTP_FN_RECV
    emit_resolve_http off_s_http_fn_qhdr,  G_HTTP_FN_QHDR
    emit_resolve_http off_s_http_fn_qdata, G_HTTP_FN_QDATA
    emit_resolve_http off_s_http_fn_read,  G_HTTP_FN_READ
    emit_resolve_http off_s_http_fn_close, G_HTTP_FN_CLOSE

    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    call emit_epilogue

    ; ========================================================================
    ; 143. RT_HTTP_CLR_HDR() -> frees G_HTTP_HDRS
    ; ========================================================================
    mov rcx, RT_HTTP_CLR_HDR
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov cl, REG_RCX
    mov rdx, G_HTTP_HDRS
    call emit_mov_reg_data
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_HTTP_HDRS
    mov dl, REG_RAX
    call emit_mov_data_reg
    call emit_epilogue

    ; ========================================================================
    ; 142. RT_HTTP_SET_HDR(rcx = name, rdx = value) -> appends "name: value\r\n"
    ; ========================================================================
    mov rcx, RT_HTTP_SET_HDR
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; name
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; value
    ; line = name + ": " + value + "\r\n"
    mov cl, REG_RDX
    mov rdx, [off_s_http_col_sp]
    call emit_lea_rdata
    mov rcx, RT_STRCAT
    call emit_call_rt
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_STRCAT
    call emit_call_rt
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, [off_s_crlf]
    call emit_lea_rdata
    mov rcx, RT_STRCAT
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; new line
    ; Append to existing G_HTTP_HDRS (or dup new line)
    mov cl, REG_RAX
    mov rdx, G_HTTP_HDRS
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_STRCAT
    call emit_call_rt
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_STR_DUP
    call emit_call_rt
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov rdx, G_HTTP_HDRS
    call emit_mov_reg_data
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    call emit_jmp_placeholder
    mov r13, rax
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_STR_DUP
    call emit_call_rt
    mov rcx, r13
    call patch_rel32_here
    mov rcx, G_HTTP_HDRS
    mov dl, REG_RAX
    call emit_mov_data_reg
    call emit_epilogue

    ; ========================================================================
    ; 141. RT_HTTP_REQUEST(rcx=method, rdx=url, r8=body_or_0, r9=ct_or_0)
    ;      -> rax = heap-allocated UTF-8 response body ("" on failure)
    ;      Updates G_HTTP_STATUS and G_HTTP_ERR.
    ; ========================================================================
    mov rcx, RT_HTTP_REQUEST
    call set_rt_entry
    mov ecx, 0x160              ; locals + 104-byte URL_COMPONENTSW + 7 Win64 args
    call emit_prologue

    ; Save args & zero local handles
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8]   = method
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-16]  = url
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; [rbp-24]  = body
    mov ecx, 32
    mov dl, REG_R9
    call emit_mov_rbp_reg       ; [rbp-32]  = contentType
    mov ecx, 40
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-40]  = hSession
    mov ecx, 48
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-48]  = hConnect
    mov ecx, 56
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-56]  = hRequest
    mov ecx, 64
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-64]  = hostBuf (512B)
    mov ecx, 72
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-72]  = pathBuf (2048B)
    mov ecx, 80
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-80]  = resBuf
    mov ecx, 88
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-88]  = resLen
    mov ecx, 96
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-96]  = resCap
    mov ecx, 104
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-104] = bodyLen

    ; Reset G_HTTP_STATUS = 0, G_HTTP_ERR = 0
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, G_HTTP_STATUS
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, G_HTTP_ERR
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; Initialize winhttp.dll
    mov rcx, RT_HTTP_INIT
    call emit_call_rt
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> fail [1]

    ; Allocate hostBuf (512 bytes) & pathBuf (2048 bytes) on heap
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 512
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 2048
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 72
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Zero URL_COMPONENTSW (104 bytes) at [rbp-240 .. rbp-137]
    mov r12d, 240
.z_uc:
    mov ecx, r12d
    xor edx, edx
    call emit_mov_rbp_q_imm
    sub r12d, 8
    cmp r12d, 136
    jae .z_uc
    ; uc.dwStructSize (+0 = rbp-240) = 104
    mov ecx, 240
    mov edx, 104
    call emit_mov_rbp_d_imm
    ; uc.lpszHostName (+24 = rbp-216) = hostBuf, dwHostNameLength (+32 = rbp-208) = 256
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    mov ecx, 216
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 208
    mov edx, 256
    call emit_mov_rbp_d_imm
    ; uc.lpszUrlPath (+72 = rbp-168) = pathBuf, dwUrlPathLength (+80 = rbp-160) = 1024
    mov cl, REG_RAX
    mov edx, 72
    call emit_mov_reg_rbp
    mov ecx, 168
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 160
    mov edx, 1024
    call emit_mov_rbp_d_imm

    ; Crack URL: WinHttpCrackUrl(wideUrl, 0, 0, &uc)
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 112
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-112] = wideUrl
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 240
    call emit_lea_rbp
    emit_call_http_fn G_HTTP_FN_CRACK
    mov ecx, 120
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; save ok
    mov cl, REG_RCX
    mov edx, 112
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 120
    call emit_mov_reg_rbp
    mov ax, 0xC085
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> fail [2]

    ; WinHttpOpen(wideUA, 0, 0, 0, 0)
    mov cl, REG_RCX
    mov rdx, [off_s_http_ua]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    emit_call_http_fn G_HTTP_FN_OPEN
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> fail [3]
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; hSession

    ; WinHttpConnect(hSession, hostBuf, uc.nPort [rbp-204], 0)
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 64
    call emit_mov_reg_rbp
    ; Load WORD uc.nPort at [rbp - 204] -> R8
    mov cl, REG_RAX
    mov edx, 204
    call emit_mov_reg_rbp
    mov al, 0x0F
    call emit_b
    mov ax, 0xC0B7              ; movzx eax, ax
    call emit_w
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    emit_call_http_fn G_HTTP_FN_CONNECT
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> fail [4]
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; hConnect

    ; Determine flags: WINHTTP_FLAG_SECURE (0x00800000) if uc.nScheme (+20 = rbp-220) == 2
    mov ecx, 128
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-128] = flags = 0
    mov cl, REG_RAX
    mov edx, 220
    call emit_mov_reg_rbp
    mov al, 0x3D
    call emit_b
    mov eax, 2                  ; INTERNET_SCHEME_HTTPS
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov ecx, 128
    mov edx, 0x00800000         ; WINHTTP_FLAG_SECURE
    call emit_mov_rbp_d_imm
    pop rcx
    call patch_rel32_here

    ; WinHttpOpenRequest(hConnect, wideMethod, pathBuf, 0, 0, 0, flags)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg       ; wideMethod
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp       ; hConnect
    mov cl, REG_R8
    mov edx, 72
    call emit_mov_reg_rbp       ; pathBuf
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    xor edx, edx
    call emit_mov_rsp_imm32
    mov cl, REG_RAX
    mov edx, 128
    call emit_mov_reg_rbp
    mov ecx, 0x30
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    emit_call_http_fn G_HTTP_FN_OPENREQ
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> fail [5]
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; hRequest

    ; Optional Content-Type header if [rbp-32] != 0
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov rdx, [off_s_http_ct_pre]
    call emit_lea_rdata
    mov cl, REG_RDX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, RT_STRCAT
    call emit_call_rt
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov rdx, [off_s_crlf]
    call emit_lea_rdata
    mov rcx, RT_STRCAT
    call emit_call_rt
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov rdx, -1
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov rdx, 0xA0000000         ; WINHTTP_ADDREQ_FLAG_ADD | REPLACE
    call emit_mov_reg_imm64
    emit_call_http_fn G_HTTP_FN_ADDHDR
    mov rcx, r12
    call patch_rel32_here

    ; Optional custom headers from G_HTTP_HDRS
    mov cl, REG_RAX
    mov rdx, G_HTTP_HDRS
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 112
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov rdx, -1
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov rdx, 0xA0000000
    call emit_mov_reg_imm64
    emit_call_http_fn G_HTTP_FN_ADDHDR
    mov cl, REG_RCX
    mov edx, 112
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt
    mov rcx, r12
    call patch_rel32_here

    ; Compute bodyLen if body ([rbp-24]) != 0
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_lstrlenA
    call emit_call_iat
    mov ax, 0xC089
    call emit_w
    mov ecx, 104
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r12
    call patch_rel32_here

    ; WinHttpSendRequest(hRequest, 0, 0, body, bodyLen, bodyLen, 0)
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    mov edx, 104
    call emit_mov_reg_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ecx, 0x28
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ecx, 0x30
    xor edx, edx
    call emit_mov_rsp_imm32
    emit_call_http_fn G_HTTP_FN_SEND
    mov ax, 0xC085
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> fail [6]

    ; WinHttpReceiveResponse(hRequest, 0)
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    emit_call_http_fn G_HTTP_FN_RECV
    mov ax, 0xC085
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> fail [7]

    ; Query HTTP status code: WinHttpQueryHeaders(hReq, 0x20000013, 0, &st, &stSz, 0)
    mov ecx, 112
    xor edx, edx
    call emit_mov_rbp_d_imm     ; st = 0
    mov ecx, 120
    mov edx, 4
    call emit_mov_rbp_d_imm     ; stSz = 4
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, 0x20000013         ; WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER
    call emit_mov_reg_imm64
    mov cl, REG_R8
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R9
    mov edx, 112
    call emit_lea_rbp
    mov cl, REG_RAX
    mov edx, 120
    call emit_lea_rbp
    mov ecx, 0x20
    mov dl, REG_RAX
    call emit_mov_rsp_reg
    mov ecx, 0x28
    xor edx, edx
    call emit_mov_rsp_imm32
    emit_call_http_fn G_HTTP_FN_QHDR
    mov cl, REG_RAX
    mov edx, 112
    call emit_mov_reg_rbp
    mov ax, 0xC089              ; zero-extend dword status
    call emit_w
    mov rcx, G_HTTP_STATUS
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; Allocate initial dynamic response buffer (4096 bytes)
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
    mov ecx, 80
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; resBuf
    mov ecx, 88
    xor edx, edx
    call emit_mov_rbp_q_imm     ; resLen = 0
    mov ecx, 96
    mov edx, 4096
    call emit_mov_rbp_q_imm     ; resCap = 4096

    ; Read loop: WinHttpQueryDataAvailable + dynamic grow + WinHttpReadData
    mov r14, [text_len]         ; read_lp
    mov ecx, 112
    xor edx, edx
    call emit_mov_rbp_d_imm     ; avail = 0
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 112
    call emit_lea_rbp
    emit_call_http_fn G_HTTP_FN_QDATA
    mov ax, 0xC085
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax                ; -> read_done
    mov cl, REG_RAX
    mov edx, 112
    call emit_mov_reg_rbp
    mov ax, 0xC089
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax                ; -> read_done

    ; Ensure resLen + avail + 1 <= resCap
    mov cl, REG_RCX
    mov edx, 88
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC801              ; rax = avail + resLen
    call emit_w
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF              ; + 1
    call emit_w
    mov ecx, 128
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; needed
    mov cl, REG_RCX
    mov edx, 96
    call emit_mov_reg_rbp       ; resCap
    call emit_cmp_rcx_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    push rax                    ; -> cap_ok
    ; newCap = needed * 2
    mov al, 0x48
    call emit_b
    mov ax, 0xE0D1
    call emit_w
    mov ecx, 128
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; newCap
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
    mov ecx, 120
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; newBuf
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov cl, REG_RDX
    mov edx, 80
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 88
    call emit_mov_reg_rbp
    mov rcx, RT_MEM_COPY
    call emit_call_rt
    mov cl, REG_RCX
    mov edx, 80
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 120
    call emit_mov_reg_rbp
    mov ecx, 80
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 128
    call emit_mov_reg_rbp
    mov ecx, 96
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    pop rcx                     ; cap_ok
    call patch_rel32_here

    ; WinHttpReadData(hReq, resBuf + resLen, avail, &got)
    mov ecx, 120
    xor edx, edx
    call emit_mov_rbp_d_imm     ; got = 0
    mov cl, REG_RDX
    mov edx, 80
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    mov edx, 88
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC201              ; rdx = resBuf + resLen
    call emit_w
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 112
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 120
    call emit_lea_rbp
    emit_call_http_fn G_HTTP_FN_READ
    mov ax, 0xC085
    call emit_w
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r15, rax                ; -> read_done
    mov cl, REG_RAX
    mov edx, 120
    call emit_mov_reg_rbp
    mov ax, 0xC089
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> read_done_zero
    ; resLen += got; resBuf[resLen] = 0
    mov cl, REG_RCX
    mov edx, 88
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC101              ; rcx = resLen + got
    call emit_w
    mov ecx, 88
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov cl, REG_RDX
    mov edx, 80
    call emit_mov_reg_rbp
    mov eax, 0x000A04C6         ; mov byte [rdx + rcx], 0
    call emit_d
    mov rcx, r14
    call emit_jmp_to

    ; read_done:
    pop rcx
    call patch_rel32_here
    mov rcx, r15
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here
    call emit_jmp_placeholder
    push rax                    ; -> cleanup_ok

    ; fail [7..1]: capture GetLastError() into G_HTTP_ERR
    pop rbx                     ; hold cleanup_ok in rbx
    rept 7 {
        pop rcx
        call patch_rel32_here
    }
    push rbx                    ; restore cleanup_ok
    mov rcx, IMP_GetLastError
    call emit_call_iat
    mov ax, 0xC089
    call emit_w
    mov rcx, G_HTTP_ERR
    mov dl, REG_RAX
    call emit_mov_data_reg

    pop rcx                     ; cleanup_ok
    call patch_rel32_here

    ; Close WinHTTP handles (hRequest, hConnect, hSession) if non-null
    macro emit_http_close_slot bp_off {
        mov cl, REG_RAX
        mov edx, bp_off
        call emit_mov_reg_rbp
        call emit_test_rax_rax
        mov cl, CC_E
        call emit_jcc_placeholder
        push rax
        mov cl, REG_RCX
        mov dl, REG_RAX
        call emit_mov_reg_reg
        emit_call_http_fn G_HTTP_FN_CLOSE
        pop rcx
        call patch_rel32_here
    }
    emit_http_close_slot 56
    emit_http_close_slot 48
    emit_http_close_slot 40

    ; Free hostBuf & pathBuf
    mov cl, REG_RCX
    mov edx, 64
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RCX
    mov edx, 72
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt

    ; Return resBuf (or empty string if failed before alloc)
    mov cl, REG_RAX
    mov edx, 80
    call emit_mov_reg_rbp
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

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

rt_s_http_dll       db 'winhttp.dll', 0
rt_s_http_ua        db 'Waml/3.0', 0
rt_s_http_get       db 'GET', 0
rt_s_http_post      db 'POST', 0
rt_s_http_json_ct   db 'application/json', 0
rt_s_http_ct_pre    db 'Content-Type: ', 0
rt_s_http_col_sp    db ': ', 0
rt_s_http_fn_open   db 'WinHttpOpen', 0
rt_s_http_fn_crack  db 'WinHttpCrackUrl', 0
rt_s_http_fn_conn   db 'WinHttpConnect', 0
rt_s_http_fn_req    db 'WinHttpOpenRequest', 0
rt_s_http_fn_addh   db 'WinHttpAddRequestHeaders', 0
rt_s_http_fn_send   db 'WinHttpSendRequest', 0
rt_s_http_fn_recv   db 'WinHttpReceiveResponse', 0
rt_s_http_fn_qhdr   db 'WinHttpQueryHeaders', 0
rt_s_http_fn_qdata  db 'WinHttpQueryDataAvailable', 0
rt_s_http_fn_read   db 'WinHttpReadData', 0
rt_s_http_fn_close  db 'WinHttpCloseHandle', 0
