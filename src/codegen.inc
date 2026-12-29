; ============================================================================
; waml Compiler - x86-64 Machine Code & Section Emitter
; ============================================================================

; Register numbers
REG_RAX = 0
REG_RCX = 1
REG_RDX = 2
REG_RBX = 3
REG_RSP = 4
REG_RBP = 5
REG_RSI = 6
REG_RDI = 7
REG_R8  = 8
REG_R9  = 9
REG_R10 = 10
REG_R11 = 11
REG_R12 = 12
REG_R13 = 13
REG_R14 = 14
REG_R15 = 15

; Condition codes for Jcc (0F 80+cc)
CC_E  = 0x04    ; ZF=1 (==)
CC_A  = 0x07    ; CF=0 && ZF=0 (unsigned >)
CC_NE = 0x05    ; ZF=0 (!=)
CC_L  = 0x0C    ; signed <
CC_GE = 0x0D    ; signed >=
CC_LE = 0x0E    ; signed <=
CC_G  = 0x0F    ; signed >
CC_B  = 0x02    ; unsigned <
CC_AE = 0x03    ; unsigned >=
CC_BE = 0x06    ; unsigned <=

; ----------------------------------------------------------------------------
; Low-level byte/word/dword/qword emitters into text_buf
; Preserve all non-volatile regs + rcx/rdx/r8/r9 where convenient
; ----------------------------------------------------------------------------
emit_b:
    push rbx
    mov rbx, [text_len]
    cmp rbx, TEXT_CAP - 16
    jae .overflow
    mov r11, [text_buf]
    mov [r11 + rbx], al
    inc qword [text_len]
    pop rbx
    ret
.overflow:
    lea rcx, [err_text_full]
    call fatal_error

emit_w:
    push rbx
    mov rbx, [text_len]
    cmp rbx, TEXT_CAP - 16
    jae emit_b.overflow
    mov r11, [text_buf]
    mov [r11 + rbx], ax
    add qword [text_len], 2
    pop rbx
    ret

emit_d:
    push rbx
    mov rbx, [text_len]
    cmp rbx, TEXT_CAP - 16
    jae emit_b.overflow
    mov r11, [text_buf]
    mov [r11 + rbx], eax
    add qword [text_len], 4
    pop rbx
    ret

emit_q:
    push rbx
    mov rbx, [text_len]
    cmp rbx, TEXT_CAP - 16
    jae emit_b.overflow
    mov r11, [text_buf]
    mov [r11 + rbx], rax
    add qword [text_len], 8
    pop rbx
    ret

; emit_bytes(rsi = src, rcx = count)
emit_bytes:
    push rdi
    push rcx
    push rsi
    mov rax, [text_len]
    add rax, rcx
    cmp rax, TEXT_CAP - 16
    jae emit_b.overflow
    mov rdi, [text_buf]
    add rdi, [text_len]
    add [text_len], rcx
    rep movsb
    pop rsi
    pop rcx
    pop rdi
    ret

; ----------------------------------------------------------------------------
; add_fixup(ecx = kind, edx = patch_off, r8 = target)
; ----------------------------------------------------------------------------
add_fixup:
    push rbx
    mov rbx, [fixup_count]
    cmp rbx, FIXUP_CAP - 1
    jae .overflow
    imul r11, rbx, FIX_SIZE
    add r11, [fixup_buf]
    mov [r11 + FIX.kind], ecx
    mov [r11 + FIX.patch_off], edx
    mov [r11 + FIX.target], r8
    mov qword [r11 + FIX.extra], 0
    inc qword [fixup_count]
    pop rbx
    ret
.overflow:
    lea rcx, [err_fixup_full]
    call fatal_error

; ----------------------------------------------------------------------------
; rdata_add_cstr(rsi = ptr, rcx = len) -> rax = offset in rdata_buf
; Appends bytes + NUL into rdata_buf
; ----------------------------------------------------------------------------
rdata_add_cstr:
    push rdi
    push rsi
    push rcx
    mov rax, [rdata_len]
    lea r11, [rax + rcx + 1]
    cmp r11, RDATA_CAP - 16
    jae .overflow
    mov rdi, [rdata_buf]
    add rdi, rax
    push rax
    rep movsb
    mov byte [rdi], 0
    pop rax
    mov [rdata_len], r11
    pop rcx
    pop rsi
    pop rdi
    ret
.overflow:
    lea rcx, [err_rdata_full]
    call fatal_error

; rdata_add_zstr(rsi = NUL-terminated string) -> rax = offset in rdata_buf
rdata_add_zstr:
    push rcx
    push rsi
    xor rcx, rcx
.len_loop:
    cmp byte [rsi + rcx], 0
    je .got_len
    inc rcx
    jmp .len_loop
.got_len:
    call rdata_add_cstr
    pop rsi
    pop rcx
    ret

; ----------------------------------------------------------------------------
; data_alloc(rcx = size) -> rax = offset in target .data (8-byte aligned)
; ----------------------------------------------------------------------------
data_alloc:
    mov rax, [data_virt_len]
    add rax, 7
    and rax, -8
    mov r11, rax
    add r11, rcx
    mov [data_virt_len], r11
    ret

; ----------------------------------------------------------------------------
; set_rt_entry(rcx = rt_id) -> records current text_len as entry for RT_*
; ----------------------------------------------------------------------------
set_rt_entry:
    mov qword [peep_rbp_end], -1
    mov rax, [text_len]
    lea r11, [rt_offsets]
    mov [r11 + rcx*8], rax
    ret

; ----------------------------------------------------------------------------
; High-level x86-64 instruction emitters
; ----------------------------------------------------------------------------

; emit_call_iat(rcx = IMP_*)
emit_call_iat:
    push rcx
    mov al, 0xFF
    call emit_b
    mov al, 0x15
    call emit_b
    mov edx, dword [text_len]
    xor eax, eax
    call emit_d
    pop r8
    mov ecx, FIX_IAT
    call add_fixup
    ret

; emit_call_rt(rcx = RT_*)
emit_call_rt:
    cmp rcx, RT_MAX
    jae .ecrt_go
    mov byte [rt_used + rcx], 1
.ecrt_go:
    push rcx
    mov al, 0xE8
    call emit_b
    mov edx, dword [text_len]
    xor eax, eax
    call emit_d
    pop r8
    mov ecx, FIX_RT
    call add_fixup
    ret

; emit_call_fn(rcx = fn_index)
emit_call_fn:
    push rcx
    mov al, 0xE8
    call emit_b
    mov edx, dword [text_len]
    xor eax, eax
    call emit_d
    pop r8
    mov ecx, FIX_FUNC
    call add_fixup
    ret

; emit_call_text_off(rcx = target text offset)
emit_call_text_off:
    push rcx
    mov al, 0xE8
    call emit_b
    mov edx, dword [text_len]
    xor eax, eax
    call emit_d
    pop r8
    mov ecx, FIX_TEXT
    call add_fixup
    ret

; emit_lea_rip(cl = reg, rdx = target, r8d = fix_kind)
emit_lea_rip:
    push rdx
    push r8
    ; REX = 0x48 | ((reg >> 3) << 2)
    mov al, cl
    shr al, 3
    shl al, 2
    or al, 0x48
    call emit_b
    mov al, 0x8D
    call emit_b
    mov al, cl
    and al, 7
    shl al, 3
    or al, 5
    call emit_b
    mov edx, dword [text_len]
    xor eax, eax
    call emit_d
    pop rcx                     ; fix_kind
    pop r8                      ; target
    call add_fixup
    ret

; emit_lea_rdata(cl = reg, rdx = rdata_off)
emit_lea_rdata:
    mov r8d, FIX_RDATA
    jmp emit_lea_rip

; emit_lea_func(cl = reg, rdx = fn_index)
emit_lea_func:
    mov r8d, FIX_FUNC
    jmp emit_lea_rip

; emit_lea_data(cl = reg, rdx = data_off)
emit_lea_data:
    mov r8d, FIX_DATA
    jmp emit_lea_rip

; emit_lea_rt(cl = reg, rdx = RT_*)
emit_lea_rt:
    cmp rdx, RT_MAX
    jae .elrt_go
    mov byte [rt_used + rdx], 1
.elrt_go:
    mov r8d, FIX_RT
    jmp emit_lea_rip

; emit_mov_reg_data(cl = reg, rdx = data_off) : mov reg64, [rip + disp32]
emit_mov_reg_data:
    push rdx
    mov al, cl
    shr al, 3
    shl al, 2
    or al, 0x48
    call emit_b
    mov al, 0x8B
    call emit_b
    mov al, cl
    and al, 7
    shl al, 3
    or al, 5
    call emit_b
    mov edx, dword [text_len]
    xor eax, eax
    call emit_d
    pop r8
    mov ecx, FIX_DATA
    call add_fixup
    ret

; emit_mov_data_reg(rcx = data_off, dl = reg) : mov [rip + disp32], reg64
emit_mov_data_reg:
    push rcx
    mov al, dl
    shr al, 3
    shl al, 2
    or al, 0x48
    call emit_b
    mov al, 0x89
    call emit_b
    mov al, dl
    and al, 7
    shl al, 3
    or al, 5
    call emit_b
    mov edx, dword [text_len]
    xor eax, eax
    call emit_d
    pop r8
    mov ecx, FIX_DATA
    call add_fixup
    ret

; emit_mov_reg_reg(cl = dst, dl = src) : mov dst64, src64
emit_mov_reg_reg:
    cmp cl, dl
    je .noop
    mov al, dl
    shr al, 3
    shl al, 2                   ; R bit from src
    mov ah, cl
    shr ah, 3                   ; B bit from dst
    or al, ah
    or al, 0x48
    call emit_b
    mov al, 0x89
    call emit_b
    mov al, dl
    and al, 7
    shl al, 3
    mov ah, cl
    and ah, 7
    or al, ah
    or al, 0xC0
    call emit_b
.noop:
    ret

; emit_mov_reg_imm64(cl = reg, rdx = imm64)
emit_mov_reg_imm64:
    test rdx, rdx
    jnz .not_zero
    ; xor reg32, reg32
    cmp cl, 8
    jb .xor_norex
    mov al, 0x45
    call emit_b
.xor_norex:
    mov al, 0x31
    call emit_b
    mov al, cl
    and al, 7
    mov ah, al
    shl al, 3
    or al, ah
    or al, 0xC0
    call emit_b
    ret
.not_zero:
    ; check if fits in signed 32-bit
    movsxd rax, edx
    cmp rax, rdx
    jne .full64
    ; mov reg64, sign_ext_imm32 (48/49 C7 C0+r imm32)
    mov al, cl
    shr al, 3
    or al, 0x48
    call emit_b
    mov al, 0xC7
    call emit_b
    mov al, cl
    and al, 7
    or al, 0xC0
    call emit_b
    mov eax, edx
    call emit_d
    ret
.full64:
    mov al, cl
    shr al, 3
    or al, 0x48
    call emit_b
    mov al, cl
    and al, 7
    add al, 0xB8
    call emit_b
    mov rax, rdx
    call emit_q
    ret

; emit_mov_rbp_reg(ecx = positive_offset, dl = reg) : mov [rbp - off], reg64
emit_mov_rbp_reg:
    push rdx
    push rcx
    mov al, dl
    shr al, 3
    shl al, 2
    or al, 0x48
    call emit_b
    mov al, 0x89
    call emit_b
    mov al, dl
    and al, 7
    shl al, 3
    or al, 0x85
    call emit_b
    mov rax, [rsp]
    neg eax
    call emit_d
    ; Record for McKeeman (1965) store-then-load peephole
    pop rax
    mov [peep_rbp_off], eax
    pop rax
    mov [peep_rbp_reg], al
    mov rax, [text_len]
    mov [peep_rbp_end], rax
    ret

; emit_mov_reg_rbp(cl = reg, edx = positive_offset) : mov reg64, [rbp - off]
emit_mov_reg_rbp:
    ; McKeeman (1965) peephole: elide or register-forward immediately following reload
    mov rax, [text_len]
    cmp rax, [peep_rbp_end]
    jne .mrr_normal
    cmp edx, [peep_rbp_off]
    jne .mrr_normal
    mov dl, [peep_rbp_reg]
    mov qword [peep_rbp_end], -1
    jmp emit_mov_reg_reg
.mrr_normal:
    push rdx
    mov al, cl
    shr al, 3
    shl al, 2
    or al, 0x48
    call emit_b
    mov al, 0x8B
    call emit_b
    mov al, cl
    and al, 7
    shl al, 3
    or al, 0x85
    call emit_b
    pop rax
    neg eax
    call emit_d
    ret

; emit_mov_rsp_reg(ecx = offset, dl = reg) : mov [rsp + off], reg64
emit_mov_rsp_reg:
    push rcx
    mov al, dl
    shr al, 3
    shl al, 2
    or al, 0x48
    call emit_b
    mov al, 0x89
    call emit_b
    mov al, dl
    and al, 7
    shl al, 3
    or al, 0x84
    call emit_b
    mov al, 0x24
    call emit_b
    pop rax
    call emit_d
    ret

; emit_mov_reg_rsp(cl = reg, edx = offset) : mov reg64, [rsp + off]
emit_mov_reg_rsp:
    push rdx
    mov al, cl
    shr al, 3
    shl al, 2
    or al, 0x48
    call emit_b
    mov al, 0x8B
    call emit_b
    mov al, cl
    and al, 7
    shl al, 3
    or al, 0x84
    call emit_b
    mov al, 0x24
    call emit_b
    pop rax
    call emit_d
    ret

; emit_mov_rsp_imm32(ecx = offset, edx = imm32) : mov qword [rsp + off], imm32
emit_mov_rsp_imm32:
    push rdx
    push rcx
    mov al, 0x48
    call emit_b
    mov al, 0xC7
    call emit_b
    mov al, 0x84
    call emit_b
    mov al, 0x24
    call emit_b
    pop rax
    call emit_d
    pop rax
    call emit_d
    ret

; emit_lea_rsp(cl = reg, edx = offset) : lea reg64, [rsp + off]
emit_lea_rsp:
    push rdx
    mov al, cl
    shr al, 3
    shl al, 2
    or al, 0x48
    call emit_b
    mov al, 0x8D
    call emit_b
    mov al, cl
    and al, 7
    shl al, 3
    or al, 0x84
    call emit_b
    mov al, 0x24
    call emit_b
    pop rax
    call emit_d
    ret

; emit_lea_rbp(cl = reg, edx = positive_offset) : lea reg64, [rbp - off]
emit_lea_rbp:
    push rdx
    mov al, cl
    shr al, 3
    shl al, 2
    or al, 0x48
    call emit_b
    mov al, 0x8D
    call emit_b
    mov al, cl
    and al, 7
    shl al, 3
    or al, 0x85
    call emit_b
    pop rax
    neg eax
    call emit_d
    ret

; emit_prologue(ecx = frame_size, must be multiple of 16, >= 0x40)
emit_prologue:
    push rcx
    ; push rbp (55); mov rbp, rsp (48 89 E5)
    mov al, 0x55
    call emit_b
    mov al, 0x48
    call emit_b
    mov al, 0x89
    call emit_b
    mov al, 0xE5
    call emit_b
    ; sub rsp, imm32 (48 81 EC imm32)
    mov al, 0x48
    call emit_b
    mov al, 0x81
    call emit_b
    mov al, 0xEC
    call emit_b
    pop rax
    call emit_d
    ret

; emit_zero_locals() : zeroes [rbp-0x200 .. rbp-8] (64 qwords) while preserving rcx,rdx,r8,r9,rdi
emit_zero_locals:
    push rcx
    mov al, 0x57                ; push rdi
    call emit_b
    mov al, 0x51                ; push rcx
    call emit_b
    mov ax, 0xC031              ; xor eax, eax
    call emit_w
    mov al, 0x48
    call emit_b
    mov ax, 0xBD8D              ; lea rdi, [rbp - 0x200]
    call emit_w
    mov eax, -0x200
    call emit_d
    mov al, 0xB9                ; mov ecx, 64
    call emit_b
    mov eax, 64
    call emit_d
    mov al, 0xF3                ; rep stosq
    call emit_b
    mov ax, 0xAB48
    call emit_w
    mov al, 0x59                ; pop rcx
    call emit_b
    mov al, 0x5F                ; pop rdi
    call emit_b
    pop rcx
    ret

; emit_epilogue() : mov rsp, rbp; pop rbp; ret
emit_epilogue:
    mov al, 0x48
    call emit_b
    mov al, 0x89
    call emit_b
    mov al, 0xEC
    call emit_b
    mov al, 0x5D
    call emit_b
    mov al, 0xC3
    call emit_b
    ret

; emit_jmp_placeholder() -> rax = offset of rel32 to patch
emit_jmp_placeholder:
    mov al, 0xE9
    call emit_b
    mov rax, [text_len]
    push rax
    xor eax, eax
    call emit_d
    pop rax
    ret

; emit_jcc_placeholder(cl = CC_*) -> rax = offset of rel32 to patch
emit_jcc_placeholder:
    push rcx
    mov al, 0x0F
    call emit_b
    pop rax
    add al, 0x80
    call emit_b
    mov rax, [text_len]
    push rax
    xor eax, eax
    call emit_d
    pop rax
    ret

; patch_rel32_here(rcx = patch_off)
patch_rel32_here:
    mov qword [peep_rbp_end], -1
    mov rax, [text_len]
    sub rax, rcx
    sub rax, 4
    mov r11, [text_buf]
    mov dword [r11 + rcx], eax
    ret

; emit_jmp_to(rcx = target_text_off)
emit_jmp_to:
    push rcx
    mov al, 0xE9
    call emit_b
    mov rdx, [text_len]
    add rdx, 4
    pop rax
    sub rax, rdx
    call emit_d
    ret

; emit_test_rax_rax() : 48 85 C0
emit_test_rax_rax:
    mov al, 0x48
    call emit_b
    mov al, 0x85
    call emit_b
    mov al, 0xC0
    call emit_b
    ret

; emit_cmp_rax_rcx() : cmp rcx, rax (48 39 C1) -> NOTE: lhs in rcx, rhs in rax
emit_cmp_rcx_rax:
    mov al, 0x48
    call emit_b
    mov al, 0x39
    call emit_b
    mov al, 0xC1
    call emit_b
    ret

; emit_setcc_rax(cl = CC_*) : setcc al; movzx rax, al
emit_setcc_rax:
    push rcx
    mov al, 0x0F
    call emit_b
    pop rax
    add al, 0x90
    call emit_b
    mov al, 0xC0
    call emit_b
    ; movzx eax, al (0F B6 C0)
    mov al, 0x0F
    call emit_b
    mov al, 0xB6
    call emit_b
    mov al, 0xC0
    call emit_b
    ret

; Convenience emitter aliases used by modular runtime backends
emit_call_imp:
    jmp emit_call_iat

emit_mov_rr:
    jmp emit_mov_reg_reg

emit_mov_reg_imm32:
    movsxd rdx, edx
    jmp emit_mov_reg_imm64

emit_xor_reg_reg:
    xor rdx, rdx
    jmp emit_mov_reg_imm64

; emit_test_reg_reg(cl = reg) : test reg64, reg64
emit_test_reg_reg:
    mov al, cl
    shr al, 3
    mov ah, al
    shl al, 2
    or al, ah
    or al, 0x48
    call emit_b
    mov al, 0x85
    call emit_b
    mov al, cl
    and al, 7
    mov ah, al
    shl al, 3
    or al, ah
    or al, 0xC0
    call emit_b
    ret

emit_jz_rel32:
emit_je_rel32:
    mov cl, CC_E
    jmp emit_jcc_placeholder

emit_jnz_rel32:
emit_jne_rel32:
    mov cl, CC_NE
    jmp emit_jcc_placeholder

emit_jmp_rel32:
    jmp emit_jmp_placeholder
