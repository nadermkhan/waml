; ============================================================================
; Waml Compiler - Hoard/TLS Thread-Local Hanson (1990) Lifetime Arena &
;                 Perceus-Style (Reinking et al. 2021) Collection Destructors
;
; Grounded in:
;   - Berger et al. (ASPLOS 2000), "Hoard": per-thread TLS arena descriptors so
;     concurrent task.spawn/task.run workers NEVER race on bump pointers!
;   - Hanson (SPE 1990): O(1) 64KB bump-pointer slabs reset per event/tick.
;   - Reinking et al. (PLDI 2021): deterministic heap reclamation.
;
; Per-thread ArenaCtx (24 bytes on G_HEAP, stored in TLS slot G_ARENA_TLS_IDX-1):
;   [ctx + 0]  = head_slab (dq)
;   [ctx + 8]  = cur_slab  (dq)
;   [ctx + 16] = resets    (dq)
;
; Slab header (24 bytes + data[]):
;   [slab + 0]  = next_slab (dq)
;   [slab + 8]  = cap       (dq, usable data bytes)
;   [slab + 16] = used      (dq, bump offset)
;   [slab + 24] = data...
; ============================================================================

; Pure PIC blob: zero-fill rcx bytes at rdx (rcx is multiple of 8), returns rax = rdx
rt_zero_qwords_blob:
    mov rax, rdx
    push rdi
    mov rdi, rdx
    shr rcx, 3
    xor r8d, r8d
    xchg rax, r8
    rep stosq
    mov rax, r8
    pop rdi
    ret
rt_zero_qwords_blob_end:

; Pure PIC blob: walk slab list in rcx -> rax = total used bytes
rt_arena_used_blob:
    xor rax, rax
.lp:
    test rcx, rcx
    jz .done
    add rax, [rcx + 16]
    mov rcx, [rcx]
    jmp .lp
.done:
    ret
rt_arena_used_blob_end:

; Pure PIC blob: walk slab list in rcx -> rax = slab count
rt_arena_slabs_blob:
    xor rax, rax
.lp:
    test rcx, rcx
    jz .done
    inc rax
    mov rcx, [rcx]
    jmp .lp
.done:
    ret
rt_arena_slabs_blob_end:

emit_arena_runtime:
    push rbx
    push r12
    push r13
    push r14
    push r15

    ; Emit tiny PIC helper blobs behind a jump
    call emit_jmp_placeholder
    push rax
    mov rax, [text_len]
    mov [arena_off_zero], eax
    lea rsi, [rt_zero_qwords_blob]
    mov rcx, rt_zero_qwords_blob_end - rt_zero_qwords_blob
    call emit_bytes
    mov rax, [text_len]
    mov [arena_off_used], eax
    lea rsi, [rt_arena_used_blob]
    mov rcx, rt_arena_used_blob_end - rt_arena_used_blob
    call emit_bytes
    mov rax, [text_len]
    mov [arena_off_slabs], eax
    lea rsi, [rt_arena_slabs_blob]
    mov rcx, rt_arena_slabs_blob_end - rt_arena_slabs_blob
    call emit_bytes
    pop rcx
    call patch_rel32_here

    ; ========================================================================
    ; 158. RT_ARENA_GET_CTX() -> rax = current thread's ArenaCtx* (lazy TLS!)
    ; ========================================================================
    mov rcx, RT_ARENA_GET_CTX
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    ; Ensure G_ARENA_TLS_IDX != 0 (normally initialized in RT_INIT_RUNTIME, safe fallback here)
    mov cl, REG_RAX
    mov rdx, G_ARENA_TLS_IDX
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r12, rax
    mov rcx, IMP_TlsAlloc
    call emit_call_iat
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF              ; idx + 1
    call emit_w
    mov rcx, G_ARENA_TLS_IDX
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov rcx, r12
    call patch_rel32_here

    ; rcx = G_ARENA_TLS_IDX - 1 -> TlsGetValue(rcx)
    mov cl, REG_RCX
    mov rdx, G_ARENA_TLS_IDX
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xC9FF              ; dec rcx
    call emit_w
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = tls_idx
    mov rcx, IMP_TlsGetValue
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    call emit_epilogue          ; fast path: ctx already exists!

    mov rcx, r12
    call patch_rel32_here
    ; Allocate 24-byte ArenaCtx for this thread and bind to TLS
    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 24
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-16] = ctx
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp       ; tls_idx
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_reg_reg       ; ctx
    mov rcx, IMP_TlsSetValue
    call emit_call_iat
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_epilogue

    ; ========================================================================
    ; 160. RT_ARENA_THREAD_CLEANUP(rcx = ret_val) -> rax = promoted ret_val
    ; Promotes any pointer inside the worker's TLS arena slabs via RT_STR_DUP
    ; before freeing all slabs & ArenaCtx (prevents cross-thread UAF!).
    ; ========================================================================
    mov rcx, RT_ARENA_THREAD_CLEANUP
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 40
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-40] = ret_val (default return unchanged)
    mov cl, REG_RAX
    mov rdx, G_ARENA_TLS_IDX
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov al, 0x48
    call emit_b
    mov ax, 0xC8FF              ; dec rax
    call emit_w
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; tls_idx
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_TlsGetValue
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; ctx

    ; Pass 1: check if [rbp-40] lies inside any slab [p+24 .. p+24+p->cap) -> promote via RT_STR_DUP
    mov al, 0x48
    call emit_b
    mov ax, 0x008B              ; p = ctx->head
    call emit_w
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov r14, [text_len]         ; esc_lp
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r15, rax                ; -> esc_done
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp       ; rcx = ret_val
    ; rdx = p + 24; cmp rcx, rdx; jb .esc_next
    mov eax, 0x18508D48         ; lea rdx, [rax+24]
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xD139              ; cmp rcx, rdx
    call emit_w
    mov cl, CC_B
    call emit_jcc_placeholder
    push rax                    ; -> esc_next1
    ; rdx += [rax + 16] (cap); cmp rcx, rdx; jae .esc_next
    mov eax, 0x10500348         ; add rdx, [rax+16]
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xD139              ; cmp rcx, rdx
    call emit_w
    mov cl, CC_AE
    call emit_jcc_placeholder
    push rax                    ; -> esc_next2
    ; Escaping arena string! Promote to G_HEAP via RT_STR_DUP(rcx)
    mov rcx, RT_STR_DUP
    call emit_call_rt
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    call emit_jmp_placeholder
    push rax                    ; -> esc_promoted
    pop rbx                     ; esc_promoted
    pop rcx                     ; esc_next2
    call patch_rel32_here
    pop rcx                     ; esc_next1
    call patch_rel32_here
    push rbx                    ; keep esc_promoted
    ; p = [p]
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x008B
    call emit_w
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r14
    call emit_jmp_to
    pop rcx                     ; esc_promoted
    call patch_rel32_here
    mov rcx, r15                ; esc_done
    call patch_rel32_here

    ; Pass 2: Free all slabs starting at [ctx + 0]
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x008B              ; head
    call emit_w
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; p
    mov r14, [text_len]
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r15, rax
    mov al, 0x48
    call emit_b
    mov ax, 0x088B              ; next = [p]
    call emit_w
    mov ecx, 32
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r14
    call emit_jmp_to
    mov rcx, r15
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_TlsSetValue
    call emit_call_iat
    mov rcx, r13
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp       ; return promoted (or original) ret_val
    call emit_epilogue

    ; ========================================================================
    ; 152. RT_ARENA_ALLOC(rcx = size) -> rax = 8-byte aligned zeroed thread-local arena ptr
    ; ========================================================================
    mov rcx, RT_ARENA_ALLOC
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    ; aligned = (size + 7) & ~7, min 8 -> [rbp-8]
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    mov eax, 0x07C08348
    call emit_d
    mov eax, 0xF8E08348
    call emit_d
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov rdx, 8
    call emit_mov_reg_imm64
    pop rcx
    call patch_rel32_here
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-8] = aligned

    ; Load per-thread ArenaCtx* -> [rbp-40]
    mov rcx, RT_ARENA_GET_CTX
    call emit_call_rt
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-40] = ctx

    ; Fast path: cur = [ctx + 8]; if cur != 0 && cur.used + aligned <= cur.cap
    mov eax, 0x08488B48         ; rcx = [ctx + 8] (cur)
    call emit_d
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax                ; -> slow_path

    mov eax, 0x10418B48         ; rax = cur.used
    call emit_d
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-16] = old_used
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp       ; aligned
    mov al, 0x48
    call emit_b
    mov ax, 0xD001              ; rax = old_used + aligned
    call emit_w
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov eax, 0x08498B48         ; rcx = [ctx + 8] (cur)
    call emit_d
    mov eax, 0x08518B48         ; rdx = cur.cap
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xD039              ; cmp rax, rdx
    call emit_w
    mov cl, CC_A
    call emit_jcc_placeholder
    mov r13, rax                ; -> slow_path

    ; Commit fast-path bump: cur.used = rax, ptr = cur + 24 + old_used
    mov eax, 0x10418948         ; cur.used = rax
    call emit_d
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp       ; old_used
    mov al, 0x48
    call emit_b
    mov ax, 0xCA01              ; rdx = cur + old_used
    call emit_w
    mov eax, 0x18C28348         ; add rdx, 24
    call emit_d
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov ecx, [arena_off_zero]
    call emit_call_text_off
    call emit_epilogue

    ; Slow path: allocate new slab of cap = max(65536, aligned)
    mov rcx, r12
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov rdx, 65536
    call emit_mov_reg_imm64
    call emit_cmp_rcx_rax
    mov cl, CC_L
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    pop rcx
    call patch_rel32_here
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-24] = slab_cap

    mov eax, 0x18C08348         ; slab_cap + 24
    call emit_d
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
    call emit_mov_rbp_reg       ; [rbp-32] = new_slab

    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov eax, 0x08488948
    call emit_d
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x10488948
    call emit_d

    ; Link into ctx->head ([ctx+0]) / ctx->cur ([ctx+8])
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp       ; ctx
    mov al, 0x48
    call emit_b
    mov ax, 0x018B              ; rax = ctx->head
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r14, rax
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x0189              ; ctx->head = new_slab
    call emit_w
    call emit_jmp_placeholder
    mov r15, rax
    mov rcx, r14
    call patch_rel32_here
    mov eax, 0x08498B48         ; rcx = ctx->cur
    call emit_d
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x0189              ; cur->next = new_slab
    call emit_w
    mov rcx, r15
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp       ; ctx
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp       ; new_slab
    mov eax, 0x08418948         ; ctx->cur = new_slab
    call emit_d
    mov eax, 0x18C08348         ; return new_slab + 24
    call emit_d
    call emit_epilogue

    ; ========================================================================
    ; 153. RT_ARENA_RESET() -> frees overflow slabs, resets thread head.used = 0
    ; ========================================================================
    mov rcx, RT_ARENA_RESET
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov rcx, RT_ARENA_GET_CTX
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-24] = ctx
    ; ctx->resets++
    mov eax, 0x1040FF48         ; inc qword [rax+16] (48 FF 40 10)
    call emit_d

    mov al, 0x48
    call emit_b
    mov ax, 0x008B              ; rax = ctx->head
    call emit_w
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax

    ; Walk overflow slabs starting at head.next
    mov al, 0x48
    call emit_b
    mov ax, 0x008B
    call emit_w
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov r13, [text_len]
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r14, rax
    mov al, 0x48
    call emit_b
    mov ax, 0x088B
    call emit_w
    mov ecx, 16
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r13
    call emit_jmp_to

    mov rcx, r14
    call patch_rel32_here
    mov cl, REG_RDX
    mov edx, 24
    call emit_mov_reg_rbp       ; ctx
    mov al, 0x48
    call emit_b
    mov ax, 0x028B              ; rax = ctx->head
    call emit_w
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov al, 0x48
    call emit_b
    mov ax, 0x0889              ; head.next = 0
    call emit_w
    mov eax, 0x10488948         ; head.used = 0
    call emit_d
    mov cl, REG_RDX
    mov edx, 24
    call emit_mov_reg_rbp
    mov eax, 0x08428948         ; ctx->cur = head
    call emit_d

    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 154. RT_ARENA_USED() / 155. RT_ARENA_SLABS() / 159. RT_ARENA_RESETS_GET()
    ; ========================================================================
    mov rcx, RT_ARENA_USED
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov rcx, RT_ARENA_GET_CTX
    call emit_call_rt
    mov al, 0x48
    call emit_b
    mov ax, 0x088B              ; rcx = ctx->head
    call emit_w
    mov ecx, [arena_off_used]
    call emit_call_text_off
    call emit_epilogue

    mov rcx, RT_ARENA_SLABS
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov rcx, RT_ARENA_GET_CTX
    call emit_call_rt
    mov al, 0x48
    call emit_b
    mov ax, 0x088B
    call emit_w
    mov ecx, [arena_off_slabs]
    call emit_call_text_off
    call emit_epilogue

    mov rcx, RT_ARENA_RESETS_GET
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov rcx, RT_ARENA_GET_CTX
    call emit_call_rt
    mov eax, 0x10408B48         ; rax = ctx->resets
    call emit_d
    call emit_epilogue

    ; ========================================================================
    ; 156. RT_ARR_FREE(rcx = arr) -> frees string elements (tag 2), tags, data, hdr
    ; ========================================================================
    mov rcx, RT_ARR_FREE
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax

    mov ecx, 16
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov r13, [text_len]
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x008B
    call emit_w
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_cmp_rcx_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    mov r14, rax
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x18508B48
    call emit_d
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov eax, 0x0A04B60F
    call emit_d
    mov al, 0x3D
    call emit_b
    mov eax, 2
    call emit_d
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x10508B48
    call emit_d
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov eax, 0xCA0C8B48
    call emit_d
    mov rcx, RT_STR_FREE
    call emit_call_rt
    pop rcx
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r13
    call emit_jmp_to

    mov rcx, r14
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x18488B48
    call emit_d
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x10488B48
    call emit_d
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 157. RT_MAP_FREE(rcx = map) -> frees keys, string vals (tag 2), entries, hdr
    ; ========================================================================
    mov rcx, RT_MAP_FREE
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax

    mov ecx, 16
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov r13, [text_len]
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x08408B48
    call emit_d
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_cmp_rcx_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    mov r14, rax
    mov eax, 0x18C96B48
    call emit_d
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x10508B48
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xCA01
    call emit_w
    mov ecx, 24
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    mov eax, 0x10428B48
    call emit_d
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 3
    call emit_b
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x088B
    call emit_w
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov eax, 0x10408B48
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 2
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov eax, 0x08488B48
    call emit_d
    mov rcx, RT_STR_FREE
    call emit_call_rt
    pop rcx
    call patch_rel32_here
    pop rcx
    call patch_rel32_here
    pop rcx
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r13
    call emit_jmp_to

    mov rcx, r14
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x10488B48
    call emit_d
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret
