; ============================================================================
; Waml Compiler - Hanson (1990) Lifetime Arena & Perceus-Style Collection Frees
; Grounded in:
;   - Hanson (1990), "Fast Allocation and Deallocation of Memory Based on Object
;     Lifetimes" (SPE 20(1)): O(1) bump-pointer slabs reset after every event/tick.
;   - Reinking et al. (PLDI 2021), "Perceus: Garbage Free Reference Counting with
;     Reuse": deterministic reclamation with zero stop-the-world GC pauses.
;
; Slab header layout (24 bytes + data[]):
;   [0]  = next_slab (dq)
;   [8]  = cap       (dq, usable data bytes)
;   [16] = used      (dq, bump offset)
;   [24] = data...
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
    ; 152. RT_ARENA_ALLOC(rcx = size) -> rax = 8-byte aligned zeroed arena ptr
    ; ========================================================================
    mov rcx, RT_ARENA_ALLOC
    call set_rt_entry
    mov ecx, 0x50
    call emit_prologue
    ; aligned = (size + 7) & ~7, min 8 -> [rbp-8]
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    mov eax, 0x07C08348         ; add rax, 7
    call emit_d
    mov eax, 0xF8E08348         ; and rax, -8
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

    ; Fast path: check G_ARENA_CUR != 0 && (cur.used + aligned <= cur.cap)
    mov cl, REG_RCX
    mov rdx, G_ARENA_CUR
    call emit_mov_reg_data
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax                ; -> slow_path (no slab yet)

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
    mov rdx, G_ARENA_CUR
    call emit_mov_reg_data
    mov eax, 0x08518B48         ; rdx = cur.cap
    call emit_d
    ; cmp rax, rdx; ja slow_path
    mov al, 0x48
    call emit_b
    mov ax, 0xD039              ; cmp rax, rdx
    call emit_w
    mov cl, CC_A
    call emit_jcc_placeholder
    mov r13, rax                ; -> slow_path (slab full)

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
    ; Zero the allocated qwords (for clean reuse after RT_ARENA_RESET!)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp       ; aligned
    mov ecx, [arena_off_zero]
    call emit_call_text_off     ; returns ptr in rax
    call emit_epilogue

    ; Slow path: allocate new slab of cap = max(65536, aligned)
    mov rcx, r12
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp       ; aligned
    mov cl, REG_RCX
    mov rdx, 65536
    call emit_mov_reg_imm64
    call emit_cmp_rcx_rax       ; cmp 65536, aligned
    mov cl, CC_L
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg       ; cap = 65536
    pop rcx
    call patch_rel32_here
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-24] = slab_cap

    ; HeapAlloc(G_HEAP, HEAP_ZERO_MEMORY=8, slab_cap + 24)
    mov eax, 0x18C08348         ; add rax, 24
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

    ; Init header: [new+8] = slab_cap, [new+16] = aligned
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

    ; Link into G_ARENA_HEAD / G_ARENA_CUR
    mov cl, REG_RCX
    mov rdx, G_ARENA_HEAD
    call emit_mov_reg_data
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r14, rax
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, G_ARENA_HEAD
    mov dl, REG_RAX
    call emit_mov_data_reg
    call emit_jmp_placeholder
    mov r15, rax
    mov rcx, r14
    call patch_rel32_here
    mov cl, REG_RCX
    mov rdx, G_ARENA_CUR
    call emit_mov_reg_data
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x0189              ; cur.next = new_slab
    call emit_w
    mov rcx, r15
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, G_ARENA_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg
    ; Return new_slab + 24
    mov eax, 0x18C08348
    call emit_d
    call emit_epilogue

    ; ========================================================================
    ; 153. RT_ARENA_RESET() -> frees overflow slabs, resets head.used = 0 in O(1)
    ; ========================================================================
    mov rcx, RT_ARENA_RESET
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    ; Increment G_ARENA_RESETS
    mov cl, REG_RAX
    mov rdx, G_ARENA_RESETS
    call emit_mov_reg_data
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov rcx, G_ARENA_RESETS
    mov dl, REG_RAX
    call emit_mov_data_reg

    mov cl, REG_RAX
    mov rdx, G_ARENA_HEAD
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax

    ; Walk overflow slabs starting at head.next ([rax])
    mov al, 0x48
    call emit_b
    mov ax, 0x008B              ; rax = head.next
    call emit_w
    mov ecx, 8
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-8] = p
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
    mov ax, 0x088B              ; rcx = p.next
    call emit_w
    mov ecx, 16
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; save next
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
    ; Reset head.next = 0, head.used = 0, G_ARENA_CUR = head
    mov cl, REG_RAX
    mov rdx, G_ARENA_HEAD
    call emit_mov_reg_data
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov al, 0x48
    call emit_b
    mov ax, 0x0889              ; head.next = 0
    call emit_w
    mov eax, 0x10488948         ; head.used = 0
    call emit_d
    mov rcx, G_ARENA_CUR
    mov dl, REG_RAX
    call emit_mov_data_reg

    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 154. RT_ARENA_USED() -> rax = total bytes used across arena slabs
    ; ========================================================================
    mov rcx, RT_ARENA_USED
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov cl, REG_RCX
    mov rdx, G_ARENA_HEAD
    call emit_mov_reg_data
    mov ecx, [arena_off_used]
    call emit_call_text_off
    call emit_epilogue

    ; ========================================================================
    ; 155. RT_ARENA_SLABS() -> rax = active slab count
    ; ========================================================================
    mov rcx, RT_ARENA_SLABS
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov cl, REG_RCX
    mov rdx, G_ARENA_HEAD
    call emit_mov_reg_data
    mov ecx, [arena_off_slabs]
    call emit_call_text_off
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
    call emit_mov_rbp_q_imm     ; i = 0
    mov r13, [text_len]
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x008B              ; count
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
    mov eax, 0x18508B48         ; rdx = arr.tags
    call emit_d
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp       ; i
    ; movzx eax, byte [rdx + rcx] (0F B6 04 0A)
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
    mov eax, 0x10508B48         ; rdx = arr.data
    call emit_d
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov eax, 0xCA0C8B48         ; mov rcx, [rdx + rcx*8] (48 8B 0C CA)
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
    mov eax, 0x18488B48         ; arr.tags
    call emit_d
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x10488B48         ; arr.data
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
    call emit_mov_rbp_q_imm     ; i = 0
    mov r13, [text_len]
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x08408B48         ; cap
    call emit_d
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_cmp_rcx_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    mov r14, rax
    ; entry = entries + i * 24 -> [rbp-24]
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
    mov eax, 0x10428B48         ; tag
    call emit_d
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> mf_next_1
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 3
    call emit_b
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> mf_next_2
    ; Free key
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x088B
    call emit_w
    mov rcx, RT_STR_FREE
    call emit_call_rt
    ; If tag == 2, free val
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
    pop rcx                     ; mf_next_2
    call patch_rel32_here
    pop rcx                     ; mf_next_1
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
    mov eax, 0x10488B48         ; map.entries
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
