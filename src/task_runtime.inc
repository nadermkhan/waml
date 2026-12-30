; ============================================================================
; Waml Compiler - Background Worker Threads & UI-Thread Actor Marshaling
; Grounded in Ousterhout (USENIX ATC 1996) & Agha (1986) Actor Model:
;   - Blocking work executes on a native Win32 worker thread (CreateThread).
;   - GUI callbacks are marshaled back to the UI thread via PostMessageW(WM_APP+1)
;     so HWND mutations NEVER race across threads.
; Debray tree-shaken: emitted ONLY when task.* is called.
;
; Task packet layout (32 bytes on G_HEAP):
;   [0]  = work_fn  (dq)
;   [8]  = done_fn  (dq, 0 for task.spawn)
;   [16] = result   (dq)
;   [24] = hThread  (dq, set for task.spawn)
; ============================================================================

emit_task_runtime:
    push rbx
    push r12
    push r13
    push r14
    push r15

    ; ========================================================================
    ; 145. RT_TASK_TRAMPOLINE(rcx = task_ptr) -> DWORD 0 (Win32 thread entry)
    ; ========================================================================
    mov rcx, RT_TASK_TRAMPOLINE
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = task

    ; Call task->work_fn()
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x008B              ; mov rax, [rax] (work_fn)
    call emit_w
    mov ax, 0xD0FF              ; call rax
    call emit_w

    ; Promote any worker-arena string result to G_HEAP & tear down worker TLS arena BEFORE publishing result!
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, RT_ARENA_THREAD_CLEANUP
    call emit_call_rt

    ; Store promoted result into [task + 16]
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x10418948         ; mov [rcx+16], rax
    call emit_d

    ; Atomic decrement: lock dec qword [G_TASK_ACTIVE]
    mov cl, REG_RDX
    mov rdx, G_TASK_ACTIVE
    call emit_lea_data
    mov eax, 0x0AFF48F0         ; lock dec qword [rdx]
    call emit_d

    ; If done_fn ([task + 8]) == 0 -> spawned task, let task.join() read & free
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x08408B48         ; mov rax, [rax+8] (done_fn)
    call emit_d
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax                ; -> done_ret

    ; If G_HWND != 0 -> PostMessageW(G_HWND, 0x8001, task, 0) to marshal onto UI thread!
    mov cl, REG_RAX
    mov rdx, G_HWND
    call emit_mov_reg_data
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax                ; -> cli_cb
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg       ; hwnd
    mov cl, REG_RDX
    mov rdx, 0x8001             ; WM_APP + 1
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov edx, 8
    call emit_mov_reg_rbp       ; wParam = task_ptr
    mov cl, REG_R9
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, IMP_PostMessageW
    call emit_call_iat
    call emit_jmp_placeholder
    mov r14, rax                ; -> done_ret

    ; cli_cb: no window -> invoke done_fn(result) directly & free task
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x104A8B48         ; mov rcx, [rdx+16] (result)
    call emit_d
    mov eax, 0x08428B48         ; mov rax, [rdx+8]  (done_fn)
    call emit_d
    mov ax, 0xD0FF
    call emit_w
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt

    mov rcx, r14
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here
    ; Clean up any arena slabs created if cli_cb ran done_fn on this thread
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov rcx, RT_ARENA_THREAD_CLEANUP
    call emit_call_rt
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue

    ; ========================================================================
    ; 146. RT_TASK_RUN(rcx = work_fn, rdx = done_fn) -> rax = 1 if spawned
    ; ========================================================================
    mov rcx, RT_TASK_RUN
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; work_fn
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; done_fn

    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 32
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; task
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x0889              ; [task+0] = work_fn
    call emit_w
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov eax, 0x08488948         ; [task+8] = done_fn
    call emit_d

    ; lock inc qword [G_TASK_ACTIVE]
    mov cl, REG_RDX
    mov rdx, G_TASK_ACTIVE
    call emit_lea_data
    mov eax, 0x02FF48F0
    call emit_d

    ; CreateThread(0, 0, RT_TASK_TRAMPOLINE, task, 0, 0)
    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, RT_TASK_TRAMPOLINE
    call emit_lea_rt
    mov cl, REG_R9
    mov edx, 24
    call emit_mov_reg_rbp
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    xor edx, edx
    call emit_mov_rsp_imm32
    mov rcx, IMP_CreateThread
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax                ; -> spawn_fail
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_reg_reg
    mov rcx, IMP_CloseHandle
    call emit_call_iat
    mov cl, REG_RAX
    mov rdx, 1
    call emit_mov_reg_imm64
    call emit_epilogue

    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RDX
    mov rdx, G_TASK_ACTIVE
    call emit_lea_data
    mov eax, 0x0AFF48F0
    call emit_d
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue

    ; ========================================================================
    ; 147. RT_TASK_SPAWN(rcx = work_fn) -> rax = task handle (pass to task.join)
    ; ========================================================================
    mov rcx, RT_TASK_SPAWN
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; work_fn

    mov cl, REG_RCX
    mov rdx, G_HEAP
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov rdx, 8
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, 32
    call emit_mov_reg_imm64
    mov rcx, IMP_HeapAlloc
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r12, rax
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; task
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x0889              ; [task+0] = work_fn
    call emit_w

    mov cl, REG_RDX
    mov rdx, G_TASK_ACTIVE
    call emit_lea_data
    mov eax, 0x02FF48F0
    call emit_d

    mov cl, REG_RCX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_RDX
    xor rdx, rdx
    call emit_mov_reg_imm64
    mov cl, REG_R8
    mov rdx, RT_TASK_TRAMPOLINE
    call emit_lea_rt
    mov cl, REG_R9
    mov edx, 16
    call emit_mov_reg_rbp
    mov ecx, 0x20
    xor edx, edx
    call emit_mov_rsp_imm32
    mov ecx, 0x28
    xor edx, edx
    call emit_mov_rsp_imm32
    mov rcx, IMP_CreateThread
    call emit_call_iat
    call emit_test_rax_rax
    mov cl, CC_E
    call emit_jcc_placeholder
    mov r13, rax
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov eax, 0x18418948         ; [task+24] = hThread
    call emit_d
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_reg_reg
    call emit_epilogue

    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RDX
    mov rdx, G_TASK_ACTIVE
    call emit_lea_data
    mov eax, 0x0AFF48F0
    call emit_d
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt
    mov rcx, r12
    call patch_rel32_here
    mov cl, REG_RAX
    xor rdx, rdx
    call emit_mov_reg_imm64
    call emit_epilogue

    ; ========================================================================
    ; 148. RT_TASK_JOIN(rcx = task) -> rax = work_fn return value
    ; ========================================================================
    mov rcx, RT_TASK_JOIN
    call set_rt_entry
    mov ecx, 0x40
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

    mov eax, 0x18488B48         ; mov rcx, [rax+24] (hThread)
    call emit_d
    mov cl, REG_RDX
    mov rdx, -1                 ; INFINITE
    call emit_mov_reg_imm64
    mov rcx, IMP_WaitForSingleObject
    call emit_call_iat

    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x18488B48         ; hThread
    call emit_d
    mov rcx, IMP_CloseHandle
    call emit_call_iat

    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x10408B48         ; result = [task+16]
    call emit_d
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_STR_FREE
    call emit_call_rt

    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 149. RT_TASK_JOIN_STR(rcx = task) -> rax = string ("" if null)
    ; ========================================================================
    mov rcx, RT_TASK_JOIN_STR
    call set_rt_entry
    mov ecx, 0x30
    call emit_prologue
    mov rcx, RT_TASK_JOIN
    call emit_call_rt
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

    ; ========================================================================
    ; 150. RT_TASK_DISPATCH(rcx = task) -> runs done_fn(result) on Win32 UI thread!
    ; ========================================================================
    mov rcx, RT_TASK_DISPATCH
    call set_rt_entry
    mov ecx, 0x40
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

    mov eax, 0x10488B48         ; rcx = [task+16] (result)
    call emit_d
    mov cl, REG_RDX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x08428B48         ; rax = [task+8] (done_fn)
    call emit_d
    mov ax, 0xD0FF              ; call done_fn(result)
    call emit_w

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
