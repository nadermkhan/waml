; ============================================================================
; Waml Compiler - 64-Bit IEEE-754 SSE2 Float & Math Runtime
; Grounded in:
;   - Goldberg (ACM Computing Surveys 1991), "What Every Computer Scientist
;     Should Know About Floating-Point Arithmetic"
;   - Debray et al. (TOPLAS 2000): Dead-code elimination — emitted ONLY when
;     float formatting, parsing, or Math.* transcendental helpers are used.
;
; Uniform 64-bit representation: float values carry IEEE-754 binary64 bit
; patterns in RAX/RCX and 8-byte slots, moving to/from XMM registers via MOVQ.
; ============================================================================

; Pure PIC blob: rt_atof_blob(rcx = utf8_zstr) -> rax = double_bits
rt_atof_blob:
    xorpd xmm0, xmm0            ; result = 0.0
    test rcx, rcx
    jz .ret_bits
    ; Skip leading whitespace
.ws:
    mov al, [rcx]
    cmp al, ' '
    je .ws_n
    cmp al, 9
    je .ws_n
    cmp al, 10
    je .ws_n
    cmp al, 13
    jne .sign
.ws_n:
    inc rcx
    jmp .ws
.sign:
    xor r8d, r8d                ; neg = 0
    cmp byte [rcx], '-'
    jne .chk_plus
    mov r8d, 1
    inc rcx
    jmp .init_c
.chk_plus:
    cmp byte [rcx], '+'
    jne .init_c
    inc rcx
.init_c:
    mov rax, 0x4024000000000000 ; 10.0
    movq xmm3, rax
    mov rax, 0x3FF0000000000000 ; 1.0
    movq xmm4, rax
    ; Integer part
.int_lp:
    movzx edx, byte [rcx]
    sub edx, '0'
    cmp edx, 9
    ja .chk_dot
    mulsd xmm0, xmm3            ; xmm0 *= 10.0
    cvtsi2sd xmm1, edx
    addsd xmm0, xmm1
    inc rcx
    jmp .int_lp
.chk_dot:
    cmp byte [rcx], '.'
    jne .chk_exp
    inc rcx
    xorpd xmm1, xmm1            ; frac = 0.0
    movapd xmm2, xmm4           ; pow10 = 1.0
.frac_lp:
    movzx edx, byte [rcx]
    sub edx, '0'
    cmp edx, 9
    ja .add_frac
    mulsd xmm1, xmm3            ; frac *= 10.0
    cvtsi2sd xmm5, edx
    addsd xmm1, xmm5
    mulsd xmm2, xmm3            ; pow10 *= 10.0
    inc rcx
    jmp .frac_lp
.add_frac:
    divsd xmm1, xmm2
    addsd xmm0, xmm1
.chk_exp:
    mov al, [rcx]
    cmp al, 'e'
    je .do_exp
    cmp al, 'E'
    jne .apply_sign
.do_exp:
    inc rcx
    xor r9d, r9d                ; exp_neg = 0
    cmp byte [rcx], '-'
    jne .exp_p
    mov r9d, 1
    inc rcx
    jmp .exp_d
.exp_p:
    cmp byte [rcx], '+'
    jne .exp_d
    inc rcx
.exp_d:
    xor r10d, r10d              ; exp_val = 0
.exp_lp:
    movzx edx, byte [rcx]
    sub edx, '0'
    cmp edx, 9
    ja .exp_apply
    cmp r10d, 308
    jae .exp_skip
    imul r10d, r10d, 10
    add r10d, edx
.exp_skip:
    inc rcx
    jmp .exp_lp
.exp_apply:
    test r10d, r10d
    jz .apply_sign
    test r9d, r9d
    jnz .exp_div
.exp_mul:
    mulsd xmm0, xmm3
    dec r10d
    jnz .exp_mul
    jmp .apply_sign
.exp_div:
    divsd xmm0, xmm3
    dec r10d
    jnz .exp_div
.apply_sign:
    movq rax, xmm0
    test r8d, r8d
    jz .done
    mov rdx, 0x8000000000000000
    xor rax, rdx
.done:
    ret
.ret_bits:
    xor eax, eax
    ret
rt_atof_blob_end:

; Pure PIC blob: rt_ftoa_core_blob(rcx = double_bits, rdx = out_buf) -> rax = out_buf
; Formats IEEE-754 double to decimal string (up to 6 fractional digits, trimmed).
rt_ftoa_core_blob:
    push rbx
    push rsi
    push rdi
    mov rdi, rdx                ; save start of out_buf
    mov r8, rdx                 ; write cursor
    mov rax, rcx                ; raw bits
    ; Check NaN / Inf (exp == 0x7FF)
    mov r9, rax
    shr r9, 52
    and r9d, 0x7FF
    cmp r9d, 0x7FF
    jne .finite
    mov r10, rax
    shl r10, 12
    test r10, r10
    jz .is_inf
    mov dword [r8], 0x004E614E  ; "NaN\0"
    jmp .fin
.is_inf:
    test rax, rax
    jns .pos_inf
    mov byte [r8], '-'
    inc r8
.pos_inf:
    mov dword [r8], 0x00666E49  ; "Inf\0"
    jmp .fin

.finite:
    ; Handle negative sign (ignore -0.0)
    mov r9, rax
    shl r9, 1
    test r9, r9
    jz .is_zero
    test rax, rax
    jns .nonneg
    mov byte [r8], '-'
    inc r8
    mov r9, 0x7FFFFFFFFFFFFFFF
    and rax, r9
.nonneg:
    movq xmm0, rax
    ; If |x| >= 1e12, print integer part only to avoid int64 overflow on x*1e6
    mov r9, 0x426D1A94A2000000  ; 1e12
    movq xmm1, r9
    ucomisd xmm0, xmm1
    jb .normal_scale
    cvttsd2si rax, xmm0
    xor r10, r10                ; frac = 0
    jmp .fmt_parts

.is_zero:
    mov word [r8], 0x0030       ; "0\0"
    jmp .fin

.normal_scale:
    mov r9, 0x412E848000000000  ; 1000000.0
    movq xmm1, r9
    mulsd xmm0, xmm1
    mov r9, 0x3FE0000000000000  ; 0.5
    movq xmm2, r9
    addsd xmm0, xmm2
    cvttsd2si rax, xmm0         ; scaled int64
    xor edx, edx
    mov r9, 1000000
    div r9                      ; rax = int_part, rdx = frac_part (0..999999)
    mov r10, rdx

.fmt_parts:
    ; Write int_part (rax >= 0) into [r8]
    mov rsi, r8                 ; start of int digits
    mov r9, 10
.int_div:
    xor edx, edx
    div r9
    add dl, '0'
    mov [r8], dl
    inc r8
    test rax, rax
    jnz .int_div
    ; Reverse [rsi .. r8-1]
    lea rcx, [r8 - 1]
.rev_lp:
    cmp rsi, rcx
    jae .rev_ok
    mov al, [rsi]
    mov bl, [rcx]
    mov [rsi], bl
    mov [rcx], al
    inc rsi
    dec rcx
    jmp .rev_lp
.rev_ok:
    test r10, r10
    jz .nul
    mov byte [r8], '.'
    inc r8
    ; Write exactly 6 fractional digits backward into [r8..r8+5]
    mov rax, r10
    mov rcx, 6
    mov r9, 10
.frac_div:
    dec rcx
    xor edx, edx
    div r9
    add dl, '0'
    mov [r8 + rcx], dl
    test rcx, rcx
    jnz .frac_div
    add r8, 6
    ; Trim trailing '0's
.trim0:
    cmp byte [r8 - 1], '0'
    jne .nul
    dec r8
    jmp .trim0
.nul:
    mov byte [r8], 0
.fin:
    mov rax, rdi
    pop rdi
    pop rsi
    pop rbx
    ret
rt_ftoa_core_blob_end:

; Pure PIC blob: rt_math_floor_blob(rcx = double_bits) -> rax = double_bits
rt_math_floor_blob:
    movq xmm0, rcx
    mov rax, 0x7FFFFFFFFFFFFFFF
    and rax, rcx
    mov rdx, 0x4330000000000000 ; 2^52
    cmp rax, rdx
    jae .ret_same
    cvttsd2si r8, xmm0
    cvtsi2sd xmm1, r8
    ucomisd xmm1, xmm0
    jbe .ok
    mov rax, 0x3FF0000000000000 ; 1.0
    movq xmm2, rax
    subsd xmm1, xmm2
.ok:
    movq rax, xmm1
    ret
.ret_same:
    mov rax, rcx
    ret
rt_math_floor_blob_end:

; Pure PIC blob: rt_math_ceil_blob(rcx = double_bits) -> rax = double_bits
rt_math_ceil_blob:
    movq xmm0, rcx
    mov rax, 0x7FFFFFFFFFFFFFFF
    and rax, rcx
    mov rdx, 0x4330000000000000 ; 2^52
    cmp rax, rdx
    jae .ret_same
    cvttsd2si r8, xmm0
    cvtsi2sd xmm1, r8
    ucomisd xmm1, xmm0
    jae .ok
    mov rax, 0x3FF0000000000000 ; 1.0
    movq xmm2, rax
    addsd xmm1, xmm2
.ok:
    movq rax, xmm1
    ret
.ret_same:
    mov rax, rcx
    ret
rt_math_ceil_blob_end:

; Pure PIC blob: rt_math_round_blob(rcx = double_bits) -> rax = double_bits
; JS-compatible Math.round(x) = floor(x + 0.5)
rt_math_round_blob:
    movq xmm0, rcx
    mov rax, 0x7FFFFFFFFFFFFFFF
    and rax, rcx
    mov rdx, 0x4330000000000000 ; 2^52
    cmp rax, rdx
    jae .ret_same
    mov rax, 0x3FE0000000000000 ; 0.5
    movq xmm2, rax
    addsd xmm0, xmm2
    cvttsd2si r8, xmm0
    cvtsi2sd xmm1, r8
    ucomisd xmm1, xmm0
    jbe .ok
    mov rax, 0x3FF0000000000000 ; 1.0
    movq xmm2, rax
    subsd xmm1, xmm2
.ok:
    movq rax, xmm1
    ret
.ret_same:
    mov rax, rcx
    ret
rt_math_round_blob_end:

; Pure PIC blob: rt_math_sin_blob(rcx = double_bits) -> rax = double_bits
; Range reduction to [-pi/2, pi/2] + 15th-order Horner Taylor polynomial (< 6e-12 error)
rt_math_sin_blob:
    movq xmm0, rcx
    ; k = round(x / (2*pi)); x -= k * 2*pi
    mov rax, 0x3FC45F306DC9C883 ; 1/(2*pi)
    movq xmm1, rax
    mulsd xmm1, xmm0
    cvtsd2si r8, xmm1
    cvtsi2sd xmm1, r8
    mov rax, 0x401921FB54442D18 ; 2*pi
    movq xmm2, rax
    mulsd xmm1, xmm2
    subsd xmm0, xmm1            ; x in [-pi, pi]

    ; Fold into [-pi/2, pi/2]: if x > pi/2 -> x = pi - x; if x < -pi/2 -> x = -pi - x
    mov rax, 0x3FF921FB54442D18 ; +pi/2
    movq xmm1, rax
    mov rax, 0x400921FB54442D18 ; +pi
    movq xmm2, rax
    ucomisd xmm0, xmm1
    jbe .chk_lo
    subsd xmm2, xmm0
    movapd xmm0, xmm2
    jmp .poly
.chk_lo:
    mov rax, 0xBFF921FB54442D18 ; -pi/2
    movq xmm1, rax
    ucomisd xmm0, xmm1
    jae .poly
    mov rax, 0xC00921FB54442D18 ; -pi
    movq xmm2, rax
    subsd xmm2, xmm0
    movapd xmm0, xmm2

.poly:
    ; x2 = x * x
    movapd xmm1, xmm0
    mulsd xmm1, xmm0
    ; Horner from c15 = -1/15! up to 1.0:
    mov rax, 0xBD6AE7F3E733B81F ; -1/1307674368000 (-1/15!)
    movq xmm2, rax
    mulsd xmm2, xmm1
    mov rax, 0x3DE6124613A86D09 ; +1/6227020800 (+1/13!)
    movq xmm3, rax
    addsd xmm2, xmm3
    mulsd xmm2, xmm1
    mov rax, 0xBE5AE64567F544E4 ; -1/39916800 (-1/11!)
    movq xmm3, rax
    addsd xmm2, xmm3
    mulsd xmm2, xmm1
    mov rax, 0x3EC71DE3A556C734 ; +1/362880 (+1/9!)
    movq xmm3, rax
    addsd xmm2, xmm3
    mulsd xmm2, xmm1
    mov rax, 0xBF2A01A01A01A01A ; -1/5040 (-1/7!)
    movq xmm3, rax
    addsd xmm2, xmm3
    mulsd xmm2, xmm1
    mov rax, 0x3F81111111111111 ; +1/120 (+1/5!)
    movq xmm3, rax
    addsd xmm2, xmm3
    mulsd xmm2, xmm1
    mov rax, 0xBFC5555555555555 ; -1/6 (-1/3!)
    movq xmm3, rax
    addsd xmm2, xmm3
    mulsd xmm2, xmm1
    mov rax, 0x3FF0000000000000 ; 1.0
    movq xmm3, rax
    addsd xmm2, xmm3
    mulsd xmm0, xmm2
    movq rax, xmm0
    ret
rt_math_sin_blob_end:

; ----------------------------------------------------------------------------
; emit_float_runtime() — Debray tree-shaken: emitted ONLY when float/Math used
; ----------------------------------------------------------------------------
emit_float_runtime:
    push rbx
    push r12

    ; 183. RT_FTOA(rcx = double_bits) -> rax = scratch utf8_zstr
    cmp byte [rt_used + RT_FTOA], 0
    je .skip_ftoa
    ; Emit core blob behind jump
    call emit_jmp_placeholder
    mov r12, rax
    mov rax, [text_len]
    mov [float_off_ftoa], eax
    lea rsi, [rt_ftoa_core_blob]
    mov rcx, rt_ftoa_core_blob_end - rt_ftoa_core_blob
    call emit_bytes
    mov rcx, r12
    call patch_rel32_here

    mov rcx, RT_FTOA
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = double_bits
    mov rcx, RT_ALLOC_SCRATCH
    call emit_call_rt
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_rr            ; rdx = scratch buf
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp       ; rcx = double_bits
    mov ecx, [float_off_ftoa]
    call emit_call_text_off
    call emit_epilogue
.skip_ftoa:

    ; 184. RT_ATOF(rcx = zstr) -> rax = double_bits
    cmp byte [rt_used + RT_ATOF], 0
    je .skip_atof
    mov rcx, RT_ATOF
    call set_rt_entry
    lea rsi, [rt_atof_blob]
    mov rcx, rt_atof_blob_end - rt_atof_blob
    call emit_bytes
.skip_atof:

    ; 185. RT_MATH_SIN(rcx = double_bits) -> rax = double_bits
    ; 186. RT_MATH_COS(rcx = double_bits) -> rax = double_bits (cos(x) = sin(x + pi/2))
    mov al, [rt_used + RT_MATH_SIN]
    or al, [rt_used + RT_MATH_COS]
    test al, al
    jz .skip_trig
    mov rcx, RT_MATH_SIN
    call set_rt_entry
    lea rsi, [rt_math_sin_blob]
    mov rcx, rt_math_sin_blob_end - rt_math_sin_blob
    call emit_bytes

    cmp byte [rt_used + RT_MATH_COS], 0
    je .skip_trig
    mov rcx, RT_MATH_COS
    call set_rt_entry
    ; movq xmm0, rcx; mov rax, pi/2; movq xmm1, rax; addsd xmm0, xmm1; movq rcx, xmm0; jmp RT_MATH_SIN
    mov cl, REG_RAX
    mov rdx, 0x3FF921FB54442D18
    call emit_mov_reg_imm64
    ; 66 48 0F 6E C1 (movq xmm0, rcx)
    mov eax, 0x6E0F4866
    call emit_d
    mov al, 0xC1
    call emit_b
    ; 66 48 0F 6E C8 (movq xmm1, rax)
    mov eax, 0x6E0F4866
    call emit_d
    mov al, 0xC8
    call emit_b
    ; F2 0F 58 C1 (addsd xmm0, xmm1)
    mov eax, 0xC1580FF2
    call emit_d
    ; 66 48 0F 7E C1 (movq rcx, xmm0)
    mov eax, 0x7E0F4866
    call emit_d
    mov al, 0xC1
    call emit_b
    mov rcx, [rt_offsets + RT_MATH_SIN*8]
    call emit_jmp_to
.skip_trig:

    ; 187. RT_MATH_FLOOR
    cmp byte [rt_used + RT_MATH_FLOOR], 0
    je .skip_floor
    mov rcx, RT_MATH_FLOOR
    call set_rt_entry
    lea rsi, [rt_math_floor_blob]
    mov rcx, rt_math_floor_blob_end - rt_math_floor_blob
    call emit_bytes
.skip_floor:

    ; 188. RT_MATH_CEIL
    cmp byte [rt_used + RT_MATH_CEIL], 0
    je .skip_ceil
    mov rcx, RT_MATH_CEIL
    call set_rt_entry
    lea rsi, [rt_math_ceil_blob]
    mov rcx, rt_math_ceil_blob_end - rt_math_ceil_blob
    call emit_bytes
.skip_ceil:

    ; 189. RT_MATH_ROUND
    cmp byte [rt_used + RT_MATH_ROUND], 0
    je .skip_round
    mov rcx, RT_MATH_ROUND
    call set_rt_entry
    lea rsi, [rt_math_round_blob]
    mov rcx, rt_math_round_blob_end - rt_math_round_blob
    call emit_bytes
.skip_round:

    pop r12
    pop rbx
    ret
