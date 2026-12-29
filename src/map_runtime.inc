; ============================================================================
; Waml Compiler - O(1) Open-Addressed FNV-1a Hash Map with 2x Dynamic Resizing
; Replaces the fixed 64-slot linear-scan map (Celis, Larson & Munro 1985).
; Entry layout (24 bytes):
;   [entry + 0]  = key_ptr (heap-allocated UTF-8 zstr)
;   [entry + 8]  = val     (int64 / ptr / heap-allocated string)
;   [entry + 16] = tag     (0=empty, 1=active non-str, 2=active heap str, 3=tombstone)
; ============================================================================

; Pure PIC blob: RT_HASH_STR(rcx = zstr) -> rax = 64-bit FNV-1a hash
rt_hash_str_blob:
    mov rax, 0xCBF29CE484222325
    test rcx, rcx
    jz .done
    mov r8, 0x00000100000001B3
.lp:
    movzx edx, byte [rcx]
    test dl, dl
    jz .done
    xor rax, rdx
    imul rax, r8
    inc rcx
    jmp .lp
.done:
    ret
rt_hash_str_blob_end:

emit_map_runtime:

    ; ========================================================================
    ; 116. RT_HASH_STR(rcx=zstr) -> rax = FNV-1a 64-bit hash
    ; ========================================================================
    mov rcx, RT_HASH_STR
    call set_rt_entry
    lea rsi, [rt_hash_str_blob]
    mov rcx, rt_hash_str_blob_end - rt_hash_str_blob
    call emit_bytes

    ; ========================================================================
    ; 117. RT_MAP_GROW(rcx=map) -> doubles cap (64->128->256->...), rehashes active entries
    ; ========================================================================
    mov rcx, RT_MAP_GROW
    call set_rt_entry
    mov ecx, 0x80
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8]  = map
    ; Save oldCap -> [rbp-16], oldEntries -> [rbp-24]
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x08508B48         ; mov rdx, [rax+8] (oldCap)
    call emit_d
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x10508B48         ; mov rdx, [rax+16] (oldEntries)
    call emit_d
    mov ecx, 24
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    ; newCap = oldCap * 2 -> [rbp-32], mask = newCap - 1 -> [rbp-40]
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xE0D1              ; shl rax, 1
    call emit_w
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov al, 0x48
    call emit_b
    mov ax, 0xC8FF              ; dec rax
    call emit_w
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    ; HeapAlloc(G_HEAP, HEAP_ZERO_MEMORY=8, newCap * 24) -> [rbp-48]
    mov cl, REG_R8
    mov edx, 32
    call emit_mov_reg_rbp
    mov eax, 0x18C06B4D         ; imul r8, r8, 24
    call emit_d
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
    call emit_mov_rbp_reg       ; [rbp-48] = newEntries
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax                ; -> oom_ret

    ; Rehash loop: idx = [rbp-56] from 0 .. oldCap-1
    mov ecx, 56
    xor edx, edx
    call emit_mov_rbp_q_imm
    mov r13, [text_len]         ; grow_lp
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp       ; oldCap
    call emit_cmp_rcx_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    push rax                    ; -> grow_done

    ; oldEntry = oldEntries + idx * 24 -> [rbp-64]
    mov eax, 0x18C96B48         ; imul rcx, rcx, 24
    call emit_d
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC801              ; add rax, rcx
    call emit_w
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    ; Check active tag: skip empty (0) or tombstone (3)
    mov eax, 0x10408B48         ; mov rax, [rax+16]
    call emit_d
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r14, rax                ; -> grow_next (empty)
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 3
    call emit_b
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> grow_next_tomb (tombstone)

    ; slot = RT_HASH_STR(oldEntry.key) & mask -> [rbp-72]
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x088B              ; mov rcx, [rax]
    call emit_w
    mov rcx, RT_HASH_STR
    call emit_call_rt
    mov cl, REG_RDX
    mov edx, 40
    call emit_mov_reg_rbp       ; mask
    mov al, 0x48
    call emit_b
    mov ax, 0xD021              ; and rax, rdx
    call emit_w
    mov ecx, 72
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Probe newEntries until [dst+16] == 0
    mov r15, [text_len]         ; probe_new
    mov cl, REG_RCX
    mov edx, 72
    call emit_mov_reg_rbp
    mov eax, 0x18C96B48         ; imul rcx, rcx, 24
    call emit_d
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp       ; newEntries
    mov al, 0x48
    call emit_b
    mov ax, 0xCA01              ; add rdx, rcx -> rdx = dstEntry
    call emit_w
    mov eax, 0x10428B48         ; mov rax, [rdx+16]
    call emit_d
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax                    ; -> found_empty_new
    ; slot = (slot + 1) & mask
    mov cl, REG_RAX
    mov edx, 72
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF              ; inc rax
    call emit_w
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC821              ; and rax, rcx
    call emit_w
    mov ecx, 72
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r15
    call emit_jmp_to

    pop rcx                     ; found_empty_new (rdx = dstEntry)
    call patch_rel32_here
    ; Copy 3 qwords from oldEntry ([rbp-64]) -> dstEntry (rdx)
    mov cl, REG_RCX
    mov edx, 64
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x018B              ; mov rax, [rcx]
    call emit_w
    mov al, 0x48
    call emit_b
    mov ax, 0x0289              ; mov [rdx], rax
    call emit_w
    mov eax, 0x08418B48         ; mov rax, [rcx+8]
    call emit_d
    mov eax, 0x08428948         ; mov [rdx+8], rax
    call emit_d
    mov eax, 0x10418B48         ; mov rax, [rcx+16]
    call emit_d
    mov eax, 0x10428948         ; mov [rdx+16], rax
    call emit_d

    pop rcx                     ; grow_next_tomb
    call patch_rel32_here
    mov rcx, r14                ; grow_next
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov rcx, r13
    call emit_jmp_to

    pop rcx                     ; grow_done
    call patch_rel32_here
    ; Update map.cap = newCap, map.entries = newEntries, HeapFree(oldEntries)
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov eax, 0x08488948         ; mov [rax+8], rcx
    call emit_d
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov eax, 0x10488948         ; mov [rax+16], rcx
    call emit_d
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp       ; oldEntries
    mov rcx, RT_STR_FREE
    call emit_call_rt

    mov rcx, r12                ; oom_ret
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 39. RT_MAP_SET(rcx=map, rdx=key, r8=val, r9=tag: 1=non-str, 2=heap str)
    ;     O(1) FNV-1a open-addressed hash table with automatic 2x growth at 70% load!
    ; ========================================================================
    mov rcx, RT_MAP_SET
    call set_rt_entry
    mov ecx, 0x90
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX             ; [rbp-8]  = map
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_RDX             ; [rbp-16] = key
    call emit_mov_rbp_reg
    mov ecx, 24
    mov dl, REG_R8              ; [rbp-24] = val
    call emit_mov_rbp_reg
    mov ecx, 72
    mov dl, REG_R9              ; [rbp-72] = tag (1=non-str, 2=heap str)
    call emit_mov_rbp_reg
    ; Guard map != 0 && key != 0
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax

    ; If tag == 2 (VAL_STR), duplicate value onto heap
    mov cl, REG_RAX
    mov edx, 72
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 2
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_STR_DUP
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    pop rcx
    call patch_rel32_here

    ; Auto-grow if (map.count + 1) * 10 >= map.cap * 7
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x088B              ; mov rcx, [rax] (count)
    call emit_w
    mov al, 0x48
    call emit_b
    mov ax, 0xC1FF              ; inc rcx
    call emit_w
    mov eax, 0x0AC96B48         ; imul rcx, rcx, 10
    call emit_d
    mov eax, 0x08408B48         ; mov rax, [rax+8] (cap)
    call emit_d
    mov eax, 0x07C06B48         ; imul rax, rax, 7
    call emit_d
    call emit_cmp_rcx_rax
    mov cl, CC_L
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_MAP_GROW
    call emit_call_rt
    pop rcx
    call patch_rel32_here

    ; Compute initial slot = RT_HASH_STR(key) & (cap - 1) -> [rbp-80], steps=[rbp-32]=0, first_free=[rbp-40]=0
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_HASH_STR
    call emit_call_rt
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x08528B48         ; mov rdx, [rdx+8] (cap)
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xCAFF              ; dec rdx (mask = cap - 1)
    call emit_w
    mov ecx, 88
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-88] = mask
    mov al, 0x48
    call emit_b
    mov ax, 0xD021              ; and rax, rdx
    call emit_w
    mov ecx, 80
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-80] = slot
    mov ecx, 32
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-32] = steps = 0
    mov ecx, 40
    xor edx, edx
    call emit_mov_rbp_q_imm     ; [rbp-40] = first_free = 0

    ; Probe loop
    mov r13, [text_len]         ; set_probe_top
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x08408B48         ; cap
    call emit_d
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp       ; steps
    call emit_cmp_rcx_rax
    mov cl, CC_GE
    call emit_jcc_placeholder
    mov r14, rax                ; -> not_found

    ; entry = entries + slot * 24 -> [rbp-48]
    mov cl, REG_RCX
    mov edx, 80
    call emit_mov_reg_rbp
    mov eax, 0x18C96B48
    call emit_d
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x10508B48         ; entries
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xCA01              ; add rdx, rcx
    call emit_w
    mov ecx, 48
    mov dl, REG_RDX
    call emit_mov_rbp_reg

    ; tag = [entry+16]
    mov eax, 0x10428B48
    call emit_d
    ; If tag == 0 (empty): save first_free if 0, then break to not_found!
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax                    ; -> chk_tomb
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov edx, 48
    call emit_mov_reg_rbp
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    pop rcx
    call patch_rel32_here
    call emit_jmp_placeholder
    push rax                    ; -> empty_break (patched at not_found)

    ; chk_tomb: if tag == 3 (tombstone): save first_free if 0, continue probing!
    pop rbx                     ; keep empty_break in rbx temporarily? No: push/pop cleanly!
    pop rcx                     ; chk_tomb
    push rbx                    ; empty_break back on stack
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 48
    call emit_mov_reg_rbp
    mov eax, 0x10408B48
    call emit_d
    mov al, 0x48
    call emit_b
    mov ax, 0xF883
    call emit_w
    mov al, 3
    call emit_b
    mov cl, CC_NE
    call emit_jcc_placeholder
    mov r15, rax                ; -> active_slot
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax
    mov cl, REG_RAX
    mov edx, 48
    call emit_mov_reg_rbp
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    pop rcx
    call patch_rel32_here
    call emit_jmp_placeholder
    push rax                    ; -> tomb_next

    ; active_slot: lstrcmpA(entry.key, key)
    mov rcx, r15
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 48
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x088B
    call emit_w
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, IMP_lstrcmpA
    call emit_call_iat
    mov ax, 0xC085
    call emit_w
    mov cl, CC_NE
    call emit_jcc_placeholder
    push rax                    ; -> cmp_ne
    ; Match! Free old string if old tag == 2, then overwrite val & tag!
    mov cl, REG_RAX
    mov edx, 48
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
    mov edx, 48
    call emit_mov_reg_rbp
    mov eax, 0x08488B48         ; mov rcx, [rax+8]
    call emit_d
    mov rcx, RT_STR_FREE
    call emit_call_rt
    pop rcx
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 48
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov eax, 0x08488948
    call emit_d
    mov cl, REG_RCX
    mov edx, 72
    call emit_mov_reg_rbp
    mov eax, 0x10488948
    call emit_d
    call emit_epilogue

    pop rcx                     ; cmp_ne
    call patch_rel32_here
    pop rcx                     ; tomb_next
    call patch_rel32_here
    ; slot = (slot + 1) & mask; steps++
    mov cl, REG_RAX
    mov edx, 80
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC0FF
    call emit_w
    mov cl, REG_RCX
    mov edx, 88
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0xC821
    call emit_w
    mov ecx, 80
    mov dl, REG_RAX
    call emit_mov_rbp_reg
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

    ; not_found: insert at [rbp-40] (first_free)
    pop rcx                     ; empty_break
    call patch_rel32_here
    mov rcx, r14                ; steps >= cap
    call patch_rel32_here
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    push rax
    ; key_copy = RT_STR_DUP(key) -> [rbp-64]
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_STR_DUP
    call emit_call_rt
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    mov edx, 64
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x0889
    call emit_w
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov eax, 0x08488948
    call emit_d
    mov cl, REG_RCX
    mov edx, 72
    call emit_mov_reg_rbp
    mov eax, 0x10488948
    call emit_d
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x00FF              ; inc qword [rax] (count++)
    call emit_w
    pop rcx
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 40. RT_MAP_GET(rcx=map, rdx=key) -> rax = val or 0  (O(1) FNV-1a probe!)
    ; 41. RT_MAP_HAS(rcx=map, rdx=key) -> rax = 1 or 0
    ; 42. RT_MAP_DEL(rcx=map, rdx=key) -> frees key (+ string val) & sets tombstone=3
    ; ========================================================================
    macro emit_map_lookup rt_id, mode {
        mov rcx, rt_id
        call set_rt_entry
        mov ecx, 0x70
        call emit_prologue
        mov ecx, 8
        mov dl, REG_RCX         ; [rbp-8]  = map
        call emit_mov_rbp_reg
        mov ecx, 16
        mov dl, REG_RDX         ; [rbp-16] = key
        call emit_mov_rbp_reg
        mov cl, REG_RAX
        mov dl, REG_RCX
        call emit_mov_reg_reg
        call emit_test_rax_rax
        mov cl, CC_E
        call emit_jcc_placeholder
        mov r12, rax
        ; Compute slot = RT_HASH_STR(key) & (cap - 1) -> [rbp-40], mask -> [rbp-48], steps -> [rbp-24]
        mov cl, REG_RCX
        mov edx, 16
        call emit_mov_reg_rbp
        mov rcx, RT_HASH_STR
        call emit_call_rt
        mov cl, REG_RDX
        mov edx, 8
        call emit_mov_reg_rbp
        mov eax, 0x08528B48     ; cap
        call emit_d
        mov al, 0x48
        call emit_b
        mov ax, 0xCAFF          ; mask = cap - 1
        call emit_w
        mov ecx, 48
        mov dl, REG_RDX
        call emit_mov_rbp_reg
        mov al, 0x48
        call emit_b
        mov ax, 0xD021          ; and rax, rdx
        call emit_w
        mov ecx, 40
        mov dl, REG_RAX
        call emit_mov_rbp_reg
        mov ecx, 24
        xor edx, edx
        call emit_mov_rbp_q_imm

        mov r13, [text_len]     ; probe_top
        mov cl, REG_RAX
        mov edx, 8
        call emit_mov_reg_rbp
        mov eax, 0x08408B48     ; cap
        call emit_d
        mov cl, REG_RCX
        mov edx, 24
        call emit_mov_reg_rbp   ; steps
        call emit_cmp_rcx_rax
        mov cl, CC_GE
        call emit_jcc_placeholder
        mov r14, rax            ; -> not_found

        mov cl, REG_RCX
        mov edx, 40
        call emit_mov_reg_rbp   ; slot
        mov eax, 0x18C96B48
        call emit_d
        mov cl, REG_RAX
        mov edx, 8
        call emit_mov_reg_rbp
        mov eax, 0x10508B48     ; entries
        call emit_d
        mov al, 0x48
        call emit_b
        mov ax, 0xCA01          ; rdx = entry
        call emit_w
        mov ecx, 32
        mov dl, REG_RDX
        call emit_mov_rbp_reg
        ; tag == 0 -> early exit not_found!
        mov eax, 0x10428B48
        call emit_d
        call emit_test_rax_rax
        mov cl, CC_E
        call emit_jcc_placeholder
        push rax                ; -> empty_exit
        ; tag == 3 (tombstone) -> skip
        mov al, 0x48
        call emit_b
        mov ax, 0xF883
        call emit_w
        mov al, 3
        call emit_b
        mov cl, CC_E
        call emit_jcc_placeholder
        mov r15, rax            ; -> skip_tomb
        ; Compare key
        mov cl, REG_RAX
        mov edx, 32
        call emit_mov_reg_rbp
        mov al, 0x48
        call emit_b
        mov ax, 0x088B
        call emit_w
        mov cl, REG_RDX
        mov edx, 16
        call emit_mov_reg_rbp
        mov rcx, IMP_lstrcmpA
        call emit_call_iat
        mov ax, 0xC085
        call emit_w
        mov cl, CC_NE
        call emit_jcc_placeholder
        push rax                ; -> cmp_ne
        if mode = 0
            mov cl, REG_RAX
            mov edx, 32
            call emit_mov_reg_rbp
            mov eax, 0x10508B48 ; mov rdx, [rax+16] (tag)
            call emit_d
            mov eax, 0x08408B48 ; mov rax, [rax+8] (val)
            call emit_d
        else if mode = 1
            mov cl, REG_RAX
            mov rdx, 1
            call emit_mov_reg_imm64
        else
            ; DEL: free key, free val if tag==2, set tag=3 (tombstone), map.count--
            mov cl, REG_RAX
            mov edx, 32
            call emit_mov_reg_rbp
            mov al, 0x48
            call emit_b
            mov ax, 0x088B
            call emit_w
            mov rcx, RT_STR_FREE
            call emit_call_rt
            mov cl, REG_RAX
            mov edx, 32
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
            mov edx, 32
            call emit_mov_reg_rbp
            mov eax, 0x08488B48
            call emit_d
            mov rcx, RT_STR_FREE
            call emit_call_rt
            pop rcx
            call patch_rel32_here
            mov cl, REG_RAX
            mov edx, 32
            call emit_mov_reg_rbp
            mov cl, REG_RCX
            mov rdx, 3          ; tombstone!
            call emit_mov_reg_imm64
            mov eax, 0x10488948
            call emit_d
            mov cl, REG_RAX
            mov edx, 8
            call emit_mov_reg_rbp
            mov al, 0x48
            call emit_b
            mov ax, 0x08FF      ; dec qword [rax]
            call emit_w
        end if
        call emit_epilogue
        pop rcx                 ; cmp_ne
        call patch_rel32_here
        mov rcx, r15            ; skip_tomb
        call patch_rel32_here
        ; slot = (slot + 1) & mask; steps++
        mov cl, REG_RAX
        mov edx, 40
        call emit_mov_reg_rbp
        mov al, 0x48
        call emit_b
        mov ax, 0xC0FF
        call emit_w
        mov cl, REG_RCX
        mov edx, 48
        call emit_mov_reg_rbp
        mov al, 0x48
        call emit_b
        mov ax, 0xC821
        call emit_w
        mov ecx, 40
        mov dl, REG_RAX
        call emit_mov_rbp_reg
        mov cl, REG_RAX
        mov edx, 24
        call emit_mov_reg_rbp
        mov al, 0x48
        call emit_b
        mov ax, 0xC0FF
        call emit_w
        mov ecx, 24
        mov dl, REG_RAX
        call emit_mov_rbp_reg
        mov rcx, r13
        call emit_jmp_to

        pop rcx                 ; empty_exit
        call patch_rel32_here
        mov rcx, r14            ; steps >= cap
        call patch_rel32_here
        mov rcx, r12            ; map == 0
        call patch_rel32_here
        mov cl, REG_RAX
        xor rdx, rdx
        call emit_mov_reg_imm64
        if mode = 0
            mov cl, REG_RDX
            call emit_xor_reg_reg
        end if
        call emit_epilogue
    }
    emit_map_lookup RT_MAP_GET, 0
    emit_map_lookup RT_MAP_HAS, 1
    emit_map_lookup RT_MAP_DEL, 2
    ret
