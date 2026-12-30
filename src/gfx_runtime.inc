; ============================================================================
; Waml Compiler - Windows 11 Dark Mode & 2D Graphics Runtime (<img>, <canvas>)
; Grounded in:
;   - Debray et al. (TOPLAS 2000): Dead-code elimination — Dark Mode and GDI+
;     graphics routines are emitted ONLY when theme="dark" or <img>/<canvas>
;     appear in the document.
;   - Porter & Duff (SIGGRAPH 1984): Off-screen double-buffered compositing
;     (CreateCompatibleDC + BitBlt on WM_PAINT) eliminates flicker on <canvas>.
; ============================================================================

; ----------------------------------------------------------------------------
; emit_dark_runtime() — emitted only when [win_dark_mode] != 0
; ----------------------------------------------------------------------------
emit_dark_runtime:
    push rbx
    push r12
    push r13

    ; Add lazy .rdata strings for Dark Mode
    lea rsi, [drk_s_dwmapi]
    mov rcx, 10
    call rdata_add_cstr
    mov [off_s_dwmapi], rax

    lea rsi, [drk_s_dwm_attr]
    mov rcx, 21
    call rdata_add_cstr
    mov [off_s_dwm_attr], rax

    lea rsi, [drk_s_uxtheme]
    mov rcx, 11
    call rdata_add_cstr
    mov [off_s_uxtheme], rax

    lea rsi, [drk_s_set_theme]
    mov rcx, 14
    call rdata_add_cstr
    mov [off_s_set_theme], rax

    lea rsi, [drk_s_dark_expl]
    mov rcx, 17
    call rdata_add_cstr
    mov [off_s_dark_expl], rax

    ; ========================================================================
    ; 171. RT_DARK_INIT() — DWMWA_USE_IMMERSIVE_DARK_MODE + dark HBRUSHes
    ; ========================================================================
    mov rcx, RT_DARK_INIT
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue

    ; G_DARK_BRUSH = CreateSolidBrush(0x00202020)
    mov cl, REG_RCX
    mov edx, 0x00202020
    call emit_mov_reg_imm32
    mov rcx, IMP_CreateSolidBrush
    call emit_call_imp
    mov rcx, G_DARK_BRUSH
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; G_DARK_EDIT_BRUSH = CreateSolidBrush(0x002D2D2D)
    mov cl, REG_RCX
    mov edx, 0x002D2D2D
    call emit_mov_reg_imm32
    mov rcx, IMP_CreateSolidBrush
    call emit_call_imp
    mov rcx, G_DARK_EDIT_BRUSH
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; LoadLibraryA("dwmapi.dll")
    mov cl, REG_RCX
    mov rdx, [off_s_dwmapi]
    call emit_lea_rdata
    mov rcx, IMP_LoadLibraryA
    call emit_call_imp
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    mov r12, rax

    ; GetProcAddress(hDwm, "DwmSetWindowAttribute")
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_rr
    mov cl, REG_RDX
    mov rdx, [off_s_dwm_attr]
    call emit_lea_rdata
    mov rcx, IMP_GetProcAddress
    call emit_call_imp
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    mov r13, rax

    ; [rbp-8] = 1 (BOOL TRUE)
    ; mov dword [rbp-8], 1 -> C7 45 F8 01 00 00 00
    mov eax, 0x01F845C7
    call emit_d
    mov al, 0
    call emit_b
    xor ax, ax
    call emit_w

    ; DwmSetWindowAttribute(G_HWND, 20, &[rbp-8], 4)
    mov cl, REG_RCX
    mov rdx, G_HWND
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 20
    call emit_mov_reg_imm32
    mov eax, 0xF8458D4C         ; lea r8, [rbp-8]
    call emit_d
    mov cl, REG_R9
    mov edx, 4
    call emit_mov_reg_imm32
    mov ax, 0xD0FF              ; call rax
    call emit_w

    mov rcx, r12
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 172. RT_DARK_APPLY_CTRL(rcx = hwnd) — SetWindowTheme(hwnd, L"DarkMode_Explorer", 0)
    ; ========================================================================
    mov rcx, RT_DARK_APPLY_CTRL
    call set_rt_entry
    mov ecx, 0x40
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = hwnd

    mov cl, REG_RCX
    mov rdx, [off_s_uxtheme]
    call emit_lea_rdata
    mov rcx, IMP_LoadLibraryA
    call emit_call_imp
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    mov r12, rax

    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_rr
    mov cl, REG_RDX
    mov rdx, [off_s_set_theme]
    call emit_lea_rdata
    mov rcx, IMP_GetProcAddress
    call emit_call_imp
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    mov r13, rax
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-16] = SetWindowTheme

    ; wtheme = RT_UTF8_TO_WIDE("DarkMode_Explorer")
    mov cl, REG_RCX
    mov rdx, [off_s_dark_expl]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; SetWindowTheme(hwnd, wtheme, NULL)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_R8
    call emit_xor_reg_reg
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0xD0FF              ; call rax
    call emit_w

    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt

    mov rcx, r12
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
    call emit_epilogue

    pop r13
    pop r12
    pop rbx
    ret

; ----------------------------------------------------------------------------
; emit_gfx_runtime() — emitted only when [has_gfx_ctrls] != 0
; ----------------------------------------------------------------------------
emit_gfx_runtime:
    push rbx
    push r12
    push r13
    push r14
    push r15

    ; Add lazy .rdata strings for GDI+ and WamlGfxClass
    lea rsi, [gfx_s_gdip_dll]
    mov rcx, 11
    call rdata_add_cstr
    mov [off_s_gdip_dll], rax

    lea rsi, [gfx_s_gdip_start]
    mov rcx, 14
    call rdata_add_cstr
    mov [off_s_gdip_start], rax

    lea rsi, [gfx_s_gdip_load]
    mov rcx, 21
    call rdata_add_cstr
    mov [off_s_gdip_load], rax

    lea rsi, [gfx_s_gdip_fromhdc]
    mov rcx, 17
    call rdata_add_cstr
    mov [off_s_gdip_fromhdc], rax

    lea rsi, [gfx_s_gdip_draw]
    mov rcx, 18
    call rdata_add_cstr
    mov [off_s_gdip_draw], rax

    lea rsi, [gfx_s_gdip_delg]
    mov rcx, 18
    call rdata_add_cstr
    mov [off_s_gdip_delg], rax

    lea rsi, [gfx_s_gdip_disp]
    mov rcx, 16
    call rdata_add_cstr
    mov [off_s_gdip_disp], rax

    lea rsi, [gfx_s_gdip_loadstream]
    mov rcx, 23
    call rdata_add_cstr
    mov [off_s_gdip_loadstream], rax

    cmp qword [off_s_cls_gfx], 0
    jne .cls_already_added
    lea rsi, [gfx_s_cls]
    mov rcx, 12
    call rdata_add_cstr
    mov [off_s_cls_gfx], rax
.cls_already_added:

    ; ========================================================================
    ; 173. RT_GFX_INIT() — Register WamlGfxClass & start gdiplus.dll
    ; ========================================================================
    mov rcx, RT_GFX_INIT
    call set_rt_entry
    mov ecx, 0xC0
    call emit_prologue

    ; If G_GFX_INIT_DONE != 0 -> return
    mov cl, REG_RAX
    mov rdx, G_GFX_INIT_DONE
    call emit_mov_reg_data
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jnz_rel32
    mov r12, rax

    mov cl, REG_RAX
    mov edx, 1
    call emit_mov_reg_imm32
    mov rcx, G_GFX_INIT_DONE
    mov dl, REG_RAX
    call emit_mov_data_reg

    ; Zero WNDCLASSEXW at [rbp-80 .. rbp-1] (10 qwords)
    ; xor eax, eax; lea rdi, [rbp-80]; mov ecx, 10; rep stosq
    mov cl, REG_RAX
    call emit_xor_reg_reg
    mov eax, 0xB07D8D48         ; lea rdi, [rbp-80]
    call emit_d
    mov al, 0xB9                ; mov ecx, 10
    call emit_b
    mov eax, 10
    call emit_d
    mov al, 0xF3
    call emit_b
    mov ax, 0xAB48              ; rep stosq
    call emit_w

    ; cbSize = 80, style = 3 (CS_HREDRAW | CS_VREDRAW)
    ; mov dword [rbp-80], 80; mov dword [rbp-76], 3
    mov eax, 0x50B045C7
    call emit_d
    mov al, 0
    call emit_b
    xor ax, ax
    call emit_w
    mov eax, 0x03B445C7
    call emit_d
    mov al, 0
    call emit_b
    xor ax, ax
    call emit_w

    ; lpfnWndProc ([rbp-72]) = RT_GFX_WNDPROC
    mov cl, REG_RAX
    mov rdx, RT_GFX_WNDPROC
    call emit_lea_rt
    mov ecx, 72
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; hInstance ([rbp-56]) = G_HINST
    mov cl, REG_RAX
    mov rdx, G_HINST
    call emit_mov_reg_data
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; hCursor ([rbp-40]) = LoadCursorA(0, 32512)
    mov cl, REG_RCX
    call emit_xor_reg_reg
    mov cl, REG_RDX
    mov edx, 32512
    call emit_mov_reg_imm32
    mov rcx, IMP_LoadCursorA
    call emit_call_imp
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; lpszClassName ([rbp-16]) = RT_UTF8_TO_WIDE("WamlGfxClass")
    mov cl, REG_RCX
    mov rdx, [off_s_cls_gfx]
    call emit_lea_rdata
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; RegisterClassExW(&[rbp-80])
    mov eax, 0xB04D8D48         ; lea rcx, [rbp-80]
    call emit_d
    mov rcx, IMP_RegisterClassExW
    call emit_call_imp

    ; Load gdiplus.dll
    mov cl, REG_RCX
    mov rdx, [off_s_gdip_dll]
    call emit_lea_rdata
    mov rcx, IMP_LoadLibraryA
    call emit_call_imp
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    mov r13, rax
    mov rcx, G_GDIP_DLL
    mov dl, REG_RAX
    call emit_mov_data_reg
    mov ecx, 88
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-88] = hGdip

    ; Resolve GDI+ entry points
    macro gdip_resolve off_str, g_slot {
        mov cl, REG_RCX
        mov edx, 88
        call emit_mov_reg_rbp
        mov cl, REG_RDX
        mov rdx, [off_str]
        call emit_lea_rdata
        mov rcx, IMP_GetProcAddress
        call emit_call_imp
        mov rcx, g_slot
        mov dl, REG_RAX
        call emit_mov_data_reg
    }
    gdip_resolve off_s_gdip_load,       G_GDIP_FN_LOAD
    gdip_resolve off_s_gdip_loadstream, G_GDIP_FN_LOADSTREAM
    gdip_resolve off_s_gdip_fromhdc,    G_GDIP_FN_FROMHDC
    gdip_resolve off_s_gdip_draw,       G_GDIP_FN_DRAW
    gdip_resolve off_s_gdip_delg,       G_GDIP_FN_DELG
    gdip_resolve off_s_gdip_disp,       G_GDIP_FN_DISPOSE

    ; GdiplusStartup(&G_GDIP_TOKEN, &input, 0)
    mov cl, REG_RCX
    mov edx, 88
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov rdx, [off_s_gdip_start]
    call emit_lea_rdata
    mov rcx, IMP_GetProcAddress
    call emit_call_imp
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    mov r14, rax
    mov ecx, 96
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-96] = GdiplusStartup

    ; Build GdiplusStartupInput (24 bytes) at [rbp-120]: version=1, rest=0
    mov cl, REG_RAX
    call emit_xor_reg_reg
    mov ecx, 104
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov ecx, 112
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RAX
    mov edx, 1
    call emit_mov_reg_imm32
    mov ecx, 120
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    mov cl, REG_RCX
    mov rdx, G_GDIP_TOKEN
    call emit_lea_data
    mov eax, 0x88558D48         ; lea rdx, [rbp-120]
    call emit_d
    mov cl, REG_R8
    call emit_xor_reg_reg
    mov cl, REG_RAX
    mov edx, 96
    call emit_mov_reg_rbp
    mov ax, 0xD0FF              ; call rax
    call emit_w

    mov rcx, r14
    call patch_rel32_here
    mov rcx, r13
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 174. RT_GFX_WNDPROC(rcx=hwnd, edx=msg, r8=wparam, r9=lparam)
    ; ========================================================================
    mov rcx, RT_GFX_WNDPROC
    call set_rt_entry
    mov ecx, 0x100              ; [rbp-8..rbp-128] locals + [rsp+0..0x58] outgoing args
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = hwnd
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-16] = msg
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg
    mov ecx, 32
    mov dl, REG_R9
    call emit_mov_rbp_reg

    ; If msg == WM_PAINT (0x000F) -> handle paint
    ; cmp dword [rbp-16], 0x0F -> 83 7D F0 0F
    mov eax, 0x0FF07D83
    call emit_d
    call emit_je_rel32
    mov r12, rax

    ; Default: DefWindowProcW(hwnd, msg, wparam, lparam)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, IMP_DefWindowProcW
    call emit_call_imp
    call emit_epilogue

    ; WM_PAINT handler:
    mov rcx, r12
    call patch_rel32_here

    ; hdc = BeginPaint(hwnd, &[rbp-128])  (PAINTSTRUCT = 72 bytes at rbp-128..rbp-57)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    ; lea rdx, [rbp-128] -> 48 8D 95 80 FF FF FF
    mov eax, 0x80958D48
    call emit_d
    mov ax, 0xFFFF
    call emit_w
    mov al, 0xFF
    call emit_b
    mov rcx, IMP_BeginPaint
    call emit_call_imp
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-40] = hdc

    ; Find ctrl index i in G_CTRL_TABLE where CMETA.hwnd == hwnd
    ; r10 = G_NUM_CTRLS, r11 = 0, r8 = G_CTRL_TABLE, rcx = hwnd
    mov cl, REG_R10
    mov rdx, G_NUM_CTRLS
    call emit_mov_reg_data
    mov cl, REG_R8
    mov rdx, G_CTRL_TABLE
    call emit_lea_data
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov cl, REG_R11
    call emit_xor_reg_reg
    mov r14, [text_len]         ; loop start
    ; cmp r11, r10; jae .end_paint
    mov al, 0x4D
    call emit_b
    mov ax, 0xD339              ; cmp r11, r10
    call emit_w
    ; jae rel32 (0F 83)
    mov ax, 0x830F
    call emit_w
    mov r13, [text_len]
    xor eax, eax
    call emit_d

    ; rax = r11 * 32; cmp [r8 + rax], rcx; je .found
    mov cl, REG_RAX
    mov dl, REG_R11
    call emit_mov_rr
    mov eax, 0x05E0C148         ; shl rax, 5
    call emit_d
    mov eax, 0x000C3949         ; cmp [r8+rax], rcx
    call emit_d
    call emit_je_rel32
    mov r15, rax

    ; inc r11; jmp loop
    mov al, 0x49
    call emit_b
    mov ax, 0xC3FF              ; inc r11
    call emit_w
    mov rcx, r14
    call emit_jmp_to

    ; .found: r11 = ctrl_idx, rax = r11*32
    mov rcx, r15
    call patch_rel32_here
    mov ecx, 48
    mov dl, REG_R11
    call emit_mov_rbp_reg       ; [rbp-48] = ctrl_idx

    ; Get aux0 = G_GFX_AUX_TABLE[ctrl_idx * 16] -> [rbp-56]
    mov cl, REG_R9
    mov rdx, G_GFX_AUX_TABLE
    call emit_lea_data
    mov cl, REG_RAX
    mov dl, REG_R11
    call emit_mov_rr
    mov eax, 0x04E0C148         ; shl rax, 4
    call emit_d
    mov eax, 0x01048B49         ; mov rax, [r9+rax]
    call emit_d
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    push rax                    ; save jz_no_aux
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-56] = aux0 (memDC or GpImage*)

    ; GetClientRect(hwnd, &[rbp-144]) -> RECT at [rbp-144] (right=[rbp-136], bottom=[rbp-132])
    ; Wait: [rbp-128] is PAINTSTRUCT (72B -> rbp-128..rbp-57). So RECT at [rbp-144..rbp-129]!
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    ; lea rdx, [rbp-144] -> 48 8D 95 70 FF FF FF
    mov eax, 0x70958D48
    call emit_d
    mov ax, 0xFFFF
    call emit_w
    mov al, 0xFF
    call emit_b
    mov rcx, IMP_GetClientRect
    call emit_call_imp

    ; Check kind = dword [G_CTRL_TABLE + ctrl_idx*32 + 24]
    mov cl, REG_R8
    mov rdx, G_CTRL_TABLE
    call emit_lea_data
    mov cl, REG_RAX
    mov edx, 48
    call emit_mov_reg_rbp
    mov eax, 0x05E0C148         ; shl rax, 5
    call emit_d
    ; mov eax, [r8+rax+24] -> 41 8B 44 00 18
    mov eax, 0x00448B41
    call emit_d
    mov al, 0x18
    call emit_b
    ; cmp eax, CTRL_CANVAS (25)
    mov al, 0x3D
    call emit_b
    mov eax, CTRL_CANVAS
    call emit_d
    call emit_jne_rel32
    push rax                    ; save jne_is_img

    ; --- CTRL_CANVAS: BitBlt(hdc, 0, 0, rc.right, rc.bottom, memDC, 0, 0, SRCCOPY) ---
    ; [rsp+0x20] = rc.bottom ([rbp-132] = rbp - 0x84)
    mov ax, 0x858B
    call emit_w
    mov eax, -132
    call emit_d
    mov eax, 0x20244489         ; mov [rsp+0x20], eax
    call emit_d
    ; [rsp+0x28] = aux0 (memDC)
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov eax, 0x28244489         ; mov [rsp+0x28], rax
    call emit_d
    ; [rsp+0x30] = 0, [rsp+0x38] = 0, [rsp+0x40] = 0x00CC0020
    mov cl, REG_RAX
    call emit_xor_reg_reg
    mov al, 0x48
    call emit_b
    mov eax, 0x30244489
    call emit_d
    mov al, 0x48
    call emit_b
    mov eax, 0x38244489
    call emit_d
    mov cl, REG_RAX
    mov edx, 0x00CC0020
    call emit_mov_reg_imm32
    mov al, 0x48
    call emit_b
    mov eax, 0x40244489
    call emit_d
    ; rcx = hdc, edx = 0, r8d = 0, r9d = rc.right ([rbp-136])
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    call emit_xor_reg_reg
    mov cl, REG_R8
    call emit_xor_reg_reg
    ; mov r9d, [rbp-136] -> 44 8B 8D 78 FF FF FF
    mov al, 0x44
    call emit_b
    mov ax, 0x8D8B
    call emit_w
    mov eax, -136
    call emit_d
    mov rcx, IMP_BitBlt
    call emit_call_imp
    call emit_jmp_rel32
    push rax                    ; save jmp_paint_done

    ; --- CTRL_IMG: GdipCreateFromHDC + GdipDrawImageRectI + GdipDeleteGraphics ---
    pop rbx                     ; jmp_paint_done
    pop rcx                     ; jne_is_img
    push rbx
    call patch_rel32_here

    mov cl, REG_RAX
    mov rdx, G_GDIP_FN_FROMHDC
    call emit_mov_reg_data
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    push rax                    ; jz_no_gdip

    ; GdipCreateFromHDC(hdc, &[rbp-152])
    mov cl, REG_RAX
    call emit_xor_reg_reg
    mov al, 0x48
    call emit_b
    mov ax, 0x8589              ; mov [rbp-152], rax
    call emit_w
    mov eax, -152
    call emit_d

    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x958D              ; lea rdx, [rbp-152]
    call emit_w
    mov eax, -152
    call emit_d
    mov cl, REG_RAX
    mov rdx, G_GDIP_FN_FROMHDC
    call emit_mov_reg_data
    mov ax, 0xD0FF
    call emit_w

    ; Check gfx ([rbp-152]) != 0
    mov al, 0x48
    call emit_b
    mov ax, 0x858B              ; mov rax, [rbp-152]
    call emit_w
    mov eax, -152
    call emit_d
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    push rax                    ; jz_no_gfx

    ; GdipDrawImageRectI(gfx, aux0, 0, 0, rc.right, rc.bottom)
    ; [rsp+0x20] = rc.right ([rbp-136]), [rsp+0x28] = rc.bottom ([rbp-132])
    mov ax, 0x858B
    call emit_w
    mov eax, -136
    call emit_d
    mov eax, 0x20244489
    call emit_d
    mov ax, 0x858B
    call emit_w
    mov eax, -132
    call emit_d
    mov eax, 0x28244489
    call emit_d
    ; rcx = [rbp-152] (gfx)
    mov al, 0x48
    call emit_b
    mov ax, 0x8D8B
    call emit_w
    mov eax, -152
    call emit_d
    mov cl, REG_RDX
    mov edx, 56
    call emit_mov_reg_rbp       ; aux0 (GpImage*)
    mov cl, REG_R8
    call emit_xor_reg_reg
    mov cl, REG_R9
    call emit_xor_reg_reg
    mov cl, REG_RAX
    mov rdx, G_GDIP_FN_DRAW
    call emit_mov_reg_data
    mov ax, 0xD0FF
    call emit_w

    ; GdipDeleteGraphics(gfx)
    mov al, 0x48
    call emit_b
    mov ax, 0x8D8B
    call emit_w
    mov eax, -152
    call emit_d
    mov cl, REG_RAX
    mov rdx, G_GDIP_FN_DELG
    call emit_mov_reg_data
    mov ax, 0xD0FF
    call emit_w

    pop rcx                     ; jz_no_gfx
    call patch_rel32_here
    pop rcx                     ; jz_no_gdip
    call patch_rel32_here
    pop rcx                     ; jmp_paint_done
    call patch_rel32_here
    pop rcx                     ; jz_no_aux
    call patch_rel32_here

    ; .end_paint:
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x80958D48         ; lea rdx, [rbp-128]
    call emit_d
    mov ax, 0xFFFF
    call emit_w
    mov al, 0xFF
    call emit_b
    mov rcx, IMP_EndPaint
    call emit_call_imp
    mov cl, REG_RAX
    call emit_xor_reg_reg
    call emit_epilogue

    ; ========================================================================
    ; 191. RT_GDIP_LOAD_IMG(rcx = utf8_path) -> rax = GpImage* (0 on failure)
    ; Loads from PE .rsrc RT_RCDATA when path starts with "embed:#<id>",
    ; otherwise loads from disk via GdipLoadImageFromFile.
    ; ========================================================================
    mov rcx, RT_GDIP_LOAD_IMG
    call set_rt_entry
    mov ecx, 0xA0
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = utf8_path
    ; [rbp-16] = gpImg = 0
    mov cl, REG_RAX
    call emit_xor_reg_reg
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Validate path != 0 && *path != 0
    mov cl, REG_RCX
    call emit_test_reg_reg
    call emit_jz_rel32
    push rax                    ; jz_ret_zero_1
    ; cmp byte [rcx], 0 -> 80 39 00
    mov ax, 0x3980
    call emit_w
    mov al, 0
    call emit_b
    call emit_je_rel32
    push rax                    ; jz_ret_zero_2

    ; Check "embed:#" prefix (bytes 0..3 == 'embe', 4..5 == 'd:', 6 == '#')
    ; cmp dword [rcx], 0x65626D65 -> 81 39 65 6D 62 65
    mov ax, 0x3981
    call emit_w
    mov eax, 'embe'
    call emit_d
    call emit_jne_rel32
    push rax                    ; jne_file_1
    ; cmp word [rcx+4], 'd:' -> 66 81 79 04 64 3A
    mov eax, 0x04798166
    call emit_d
    mov ax, 'd:'
    call emit_w
    call emit_jne_rel32
    push rax                    ; jne_file_2
    ; cmp byte [rcx+6], '#' -> 80 79 06 23
    mov eax, 0x23067980
    call emit_d
    call emit_jne_rel32
    push rax                    ; jne_file_3

    ; --- Embedded RT_RCDATA path ("embed:#<id>") ---
    mov cl, REG_RAX
    mov rdx, G_GDIP_FN_LOADSTREAM
    call emit_mov_reg_data
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    push rax                    ; jz_emb_fail_1

    ; id = RT_ATOI(path + 7)
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x07C18348         ; add rcx, 7
    call emit_d
    mov rcx, RT_ATOI
    call emit_call_rt
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    push rax                    ; jz_emb_fail_2

    ; hRes = FindResourceA(G_HINST, id, 10 /* RT_RCDATA */)
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_rr
    mov cl, REG_RCX
    mov rdx, G_HINST
    call emit_mov_reg_data
    mov cl, REG_R8
    mov edx, 10
    call emit_mov_reg_imm32
    mov rcx, IMP_FindResourceA
    call emit_call_imp
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    push rax                    ; jz_emb_fail_3
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-24] = hRes

    ; resSize = SizeofResource(G_HINST, hRes)
    mov cl, REG_RCX
    mov rdx, G_HINST
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_SizeofResource
    call emit_call_imp
    mov ax, 0xC089              ; zero-extend eax -> rax
    call emit_w
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    push rax                    ; jz_emb_fail_4
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-40] = resSize

    ; hLoaded = LoadResource(G_HINST, hRes)
    mov cl, REG_RCX
    mov rdx, G_HINST
    call emit_mov_reg_data
    mov cl, REG_RDX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_LoadResource
    call emit_call_imp
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    push rax                    ; jz_emb_fail_5

    ; resPtr = LockResource(hLoaded)
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_rr
    mov rcx, IMP_LockResource
    call emit_call_imp
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    push rax                    ; jz_emb_fail_6
    mov ecx, 32
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-32] = resPtr

    ; hGlobal = GlobalAlloc(GMEM_MOVEABLE=2, resSize)
    mov cl, REG_RCX
    mov edx, 2
    call emit_mov_reg_imm32
    mov cl, REG_RDX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, IMP_GlobalAlloc
    call emit_call_imp
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    push rax                    ; jz_emb_fail_7
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-48] = hGlobal

    ; pDst = GlobalLock(hGlobal)
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_rr
    mov rcx, IMP_GlobalLock
    call emit_call_imp
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    push rax                    ; jz_emb_fail_8

    ; RT_MEM_COPY(pDst, resPtr, resSize)
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_rr
    mov cl, REG_RDX
    mov edx, 32
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, RT_MEM_COPY
    call emit_call_rt

    ; GlobalUnlock(hGlobal)
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, IMP_GlobalUnlock
    call emit_call_imp

    ; pStream = 0; CreateStreamOnHGlobal(hGlobal, 1, &[rbp-56])
    mov cl, REG_RAX
    call emit_xor_reg_reg
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 1
    call emit_mov_reg_imm32
    mov eax, 0xC8458D4C         ; lea r8, [rbp-56]
    call emit_d
    mov rcx, IMP_CreateStreamOnHGlobal
    call emit_call_imp
    ; Check HRESULT == 0 (S_OK) and pStream != 0
    mov ax, 0xC085              ; test eax, eax
    call emit_w
    call emit_jnz_rel32
    push rax                    ; jnz_emb_fail_9
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    push rax                    ; jz_emb_fail_10

    ; GdipLoadImageFromStream(pStream, &[rbp-16])
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov eax, 0xF0558D48         ; lea rdx, [rbp-16]
    call emit_d
    mov cl, REG_RAX
    mov rdx, G_GDIP_FN_LOADSTREAM
    call emit_mov_reg_data
    mov ax, 0xD0FF
    call emit_w
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    push rax                    ; jz_stream_ok
    mov cl, REG_RAX
    call emit_xor_reg_reg
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    pop rcx
    call patch_rel32_here

    ; pStream->Release() (IUnknown vtable slot 2 = offset 16)
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov al, 0x48
    call emit_b
    mov ax, 0x018B              ; mov rax, [rcx]
    call emit_w
    mov ax, 0x50FF              ; call qword [rax + 16]
    call emit_w
    mov al, 0x10
    call emit_b

    ; Patch all 10 embedded failure jumps -> return [rbp-16]
    mov ecx, 10
.patch_emb_fails:
    pop rdx
    push rcx
    mov rcx, rdx
    call patch_rel32_here
    pop rcx
    dec ecx
    jnz .patch_emb_fails

    call emit_jmp_rel32
    push rax                    ; jmp_done_emb

    ; --- Disk file path (GdipLoadImageFromFile) ---
    pop rbx                     ; save jmp_done_emb
    pop rcx                     ; jne_file_3
    call patch_rel32_here
    pop rcx                     ; jne_file_2
    call patch_rel32_here
    pop rcx                     ; jne_file_1
    call patch_rel32_here
    push rbx                    ; restore jmp_done_emb

    mov cl, REG_RAX
    mov rdx, G_GDIP_FN_LOAD
    call emit_mov_reg_data
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    push rax                    ; jz_no_gdip_load

    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-24] = wpath

    ; GdipLoadImageFromFile(wpath, &[rbp-16])
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov eax, 0xF0558D48         ; lea rdx, [rbp-16]
    call emit_d
    mov cl, REG_RAX
    mov rdx, G_GDIP_FN_LOAD
    call emit_mov_reg_data
    mov ax, 0xD0FF
    call emit_w
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    push rax
    mov cl, REG_RAX
    call emit_xor_reg_reg
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    pop rcx
    call patch_rel32_here

    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt

    pop rcx                     ; jz_no_gdip_load
    call patch_rel32_here
    pop rcx                     ; jmp_done_emb
    call patch_rel32_here
    pop rcx                     ; jz_ret_zero_2
    call patch_rel32_here
    pop rcx                     ; jz_ret_zero_1
    call patch_rel32_here

    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    call emit_epilogue

    ; ========================================================================
    ; 175. RT_IMG_SET_SRC(rcx = ctrl_idx, rdx = utf8_path)
    ; ========================================================================
    mov rcx, RT_IMG_SET_SRC
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = ctrl_idx
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-16] = utf8_path

    ; Ensure RT_GFX_INIT
    mov rcx, RT_GFX_INIT
    call emit_call_rt

    ; Dispose old image if G_GFX_AUX_TABLE[idx*16] != 0
    mov cl, REG_R8
    mov rdx, G_GFX_AUX_TABLE
    call emit_lea_data
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x04E0C148         ; shl rax, 4
    call emit_d
    ; r9 = &G_GFX_AUX_TABLE[idx*16] -> lea r9, [r8+rax] -> 4D 8D 0C 00
    mov eax, 0x000C8D4D
    call emit_d
    mov ecx, 24
    mov dl, REG_R9
    call emit_mov_rbp_reg       ; [rbp-24] = aux_slot_ptr
    ; mov rcx, [r9] -> 49 8B 09
    mov al, 0x49
    call emit_b
    mov ax, 0x098B
    call emit_w
    mov cl, REG_RCX
    call emit_test_reg_reg
    call emit_jz_rel32
    mov r12, rax
    mov cl, REG_RAX
    mov rdx, G_GDIP_FN_DISPOSE
    call emit_mov_reg_data
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    mov r13, rax
    mov ax, 0xD0FF
    call emit_w
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_R9
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    call emit_xor_reg_reg
    ; mov [r9], rax -> 49 89 01
    mov al, 0x49
    call emit_b
    mov ax, 0x0189
    call emit_w
    mov rcx, r12
    call patch_rel32_here

    ; Load image from file OR embedded PE .rsrc RT_RCDATA via RT_GDIP_LOAD_IMG
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, RT_GDIP_LOAD_IMG
    call emit_call_rt
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    mov r12, rax

    ; Store GpImage* into *[rbp-24]
    mov cl, REG_R9
    mov edx, 24
    call emit_mov_reg_rbp
    mov al, 0x49
    call emit_b
    mov ax, 0x0189              ; mov [r9], rax
    call emit_w
    mov rcx, r12
    call patch_rel32_here

    ; InvalidateRect(G_CTRL_TABLE[idx*32].hwnd, 0, 1)
    mov cl, REG_R8
    mov rdx, G_CTRL_TABLE
    call emit_lea_data
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x05E0C148         ; shl rax, 5
    call emit_d
    mov eax, 0x000C8B49         ; mov rcx, [r8+rax]
    call emit_d
    mov cl, REG_RDX
    call emit_xor_reg_reg
    mov cl, REG_R8
    mov edx, 1
    call emit_mov_reg_imm32
    mov rcx, IMP_InvalidateRect
    call emit_call_imp
    call emit_epilogue

    ; ========================================================================
    ; 176. RT_CANVAS_INIT(rcx = ctrl_idx) — Create off-screen backbuffer DC/BMP
    ; ========================================================================
    mov rcx, RT_CANVAS_INIT
    call set_rt_entry
    mov ecx, 0x60
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = ctrl_idx

    ; hwnd = G_CTRL_TABLE[idx*32]
    mov cl, REG_R8
    mov rdx, G_CTRL_TABLE
    call emit_lea_data
    mov cl, REG_RAX
    mov dl, REG_RCX
    call emit_mov_rr
    mov eax, 0x05E0C148
    call emit_d
    mov eax, 0x00048B49         ; mov rax, [r8+rax]
    call emit_d
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    mov r12, rax
    mov ecx, 16
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-16] = hwnd

    ; GetClientRect(hwnd, &[rbp-48]) -> right=[rbp-40], bottom=[rbp-36]
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_rr
    mov eax, 0xD0558D48         ; lea rdx, [rbp-48]
    call emit_d
    mov rcx, IMP_GetClientRect
    call emit_call_imp

    ; Clamp w,h >= 1
    mov eax, 0x01D87D83         ; cmp dword [rbp-40], 1
    call emit_d
    ; jge +7 -> 7D 07; mov dword [rbp-40], 1
    mov ax, 0x077D
    call emit_w
    mov eax, 0x01D845C7
    call emit_d
    mov al, 0
    call emit_b
    xor ax, ax
    call emit_w
    mov eax, 0x01DC7D83         ; cmp dword [rbp-36], 1
    call emit_d
    mov ax, 0x077D
    call emit_w
    mov eax, 0x01DC45C7
    call emit_d
    mov al, 0
    call emit_b
    xor ax, ax
    call emit_w

    ; hdc = GetDC(hwnd) -> [rbp-24]
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov rcx, IMP_GetDC
    call emit_call_imp
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; memDC = CreateCompatibleDC(hdc) -> [rbp-56]
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_rr
    mov rcx, IMP_CreateCompatibleDC
    call emit_call_imp
    mov ecx, 56
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; bmp = CreateCompatibleBitmap(hdc, w, h) -> [rbp-64]
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov ax, 0x558B              ; mov edx, [rbp-40]
    call emit_w
    mov al, 0xD8
    call emit_b
    mov eax, 0xDC458B44         ; mov r8d, [rbp-36]
    call emit_d
    mov rcx, IMP_CreateCompatibleBitmap
    call emit_call_imp
    mov ecx, 64
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; SelectObject(memDC, bmp)
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 64
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_imp

    ; ReleaseDC(hwnd, hdc)
    mov cl, REG_RCX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_ReleaseDC
    call emit_call_imp

    ; Store memDC & bmp into G_GFX_AUX_TABLE[idx*16]
    mov cl, REG_R8
    mov rdx, G_GFX_AUX_TABLE
    call emit_lea_data
    mov cl, REG_RAX
    mov edx, 8
    call emit_mov_reg_rbp
    mov eax, 0x04E0C148
    call emit_d
    mov eax, 0x000C8D4D         ; lea r9, [r8+rax]
    call emit_d
    mov cl, REG_RAX
    mov edx, 56
    call emit_mov_reg_rbp
    mov al, 0x49
    call emit_b
    mov ax, 0x0189              ; mov [r9], rax
    call emit_w
    mov cl, REG_RAX
    mov edx, 64
    call emit_mov_reg_rbp
    mov eax, 0x08418949         ; mov [r9+8], rax
    call emit_d

    ; Clear to initial bg (0x202020 if dark, else 0xFFFFFF)
    mov cl, REG_RDX
    mov edx, 0x00FFFFFF
    call emit_mov_reg_imm32
    mov cl, REG_RAX
    mov rdx, G_DARK_BRUSH
    call emit_mov_reg_data
    mov cl, REG_RAX
    call emit_test_reg_reg
    mov ax, 0x0574              ; jz +5
    call emit_w
    mov al, 0xBA                ; mov edx, 0x00202020
    call emit_b
    mov eax, 0x00202020
    call emit_d
    mov cl, REG_RCX
    mov edx, 8
    call emit_mov_reg_rbp
    mov rcx, RT_CANVAS_CLEAR
    call emit_call_rt

    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; Helper macro: load canvas memDC ([rbp-56]) and hwnd ([rbp-64]) from ctrl_idx in [rbp-8]
    ; Jumps to fail_j (patched by caller) if memDC == 0
    macro canvas_load_dc fail_reg {
        mov cl, REG_R8
        mov rdx, G_CTRL_TABLE
        call emit_lea_data
        mov cl, REG_RAX
        mov edx, 8
        call emit_mov_reg_rbp
        mov eax, 0x05E0C148
        call emit_d
        mov eax, 0x00048B49     ; mov rax, [r8+rax]
        call emit_d
        mov ecx, 64
        mov dl, REG_RAX
        call emit_mov_rbp_reg   ; [rbp-64] = hwnd

        mov cl, REG_R8
        mov rdx, G_GFX_AUX_TABLE
        call emit_lea_data
        mov cl, REG_RAX
        mov edx, 8
        call emit_mov_reg_rbp
        mov eax, 0x04E0C148
        call emit_d
        mov eax, 0x00048B49     ; mov rax, [r8+rax]
        call emit_d
        mov cl, REG_RAX
        call emit_test_reg_reg
        call emit_jz_rel32
        mov fail_reg, rax
        mov ecx, 56
        mov dl, REG_RAX
        call emit_mov_rbp_reg   ; [rbp-56] = memDC
    }

    ; Helper macro: RGB 0x00RRGGBB in eax -> COLORREF 0x00BBGGRR in eax
    macro emit_rgb_to_colorref {
        mov ax, 0xC80F          ; bswap eax
        call emit_w
        mov al, 0xC1
        call emit_b
        mov ax, 0x08E8          ; shr eax, 8
        call emit_w
    }

    ; Helper macro: InvalidateRect(hwnd=[rbp-64], 0, 0)
    macro canvas_invalidate {
        mov cl, REG_RCX
        mov edx, 64
        call emit_mov_reg_rbp
        mov cl, REG_RDX
        call emit_xor_reg_reg
        mov cl, REG_R8
        call emit_xor_reg_reg
        mov rcx, IMP_InvalidateRect
        call emit_call_imp
    }

    ; ========================================================================
    ; 177. RT_CANVAS_CLEAR(rcx = idx, rdx = rgb)
    ; ========================================================================
    mov rcx, RT_CANVAS_CLEAR
    call set_rt_entry
    mov ecx, 0x80
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg

    canvas_load_dc r12

    ; GetClientRect(hwnd, &[rbp-80])
    mov cl, REG_RCX
    mov edx, 64
    call emit_mov_reg_rbp
    mov eax, 0xB0558D48         ; lea rdx, [rbp-80]
    call emit_d
    mov rcx, IMP_GetClientRect
    call emit_call_imp

    ; brush = CreateSolidBrush(rgb2cr(rgb)) -> [rbp-24]
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    emit_rgb_to_colorref
    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_rr
    mov rcx, IMP_CreateSolidBrush
    call emit_call_imp
    mov ecx, 24
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; FillRect(memDC, &[rbp-80], brush)
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov eax, 0xB0558D48         ; lea rdx, [rbp-80]
    call emit_d
    mov cl, REG_R8
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_FillRect
    call emit_call_imp

    ; DeleteObject(brush)
    mov cl, REG_RCX
    mov edx, 24
    call emit_mov_reg_rbp
    mov rcx, IMP_DeleteObject
    call emit_call_imp

    canvas_invalidate
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 178. RT_CANVAS_RECT(rcx=idx, rdx=x, r8=y, r9=w, [rbp+48]=h, [rbp+56]=rgb, [rbp+64]=filled)
    ; ========================================================================
    mov rcx, RT_CANVAS_RECT
    call set_rt_entry
    mov ecx, 0x90
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg       ; [rbp-8] = idx
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; [rbp-16] = x
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; [rbp-24] = y
    mov ecx, 32
    mov dl, REG_R9
    call emit_mov_rbp_reg       ; [rbp-32] = w

    canvas_load_dc r12

    ; Build RECT at [rbp-80]: left=x, top=y, right=x+w, bottom=y+h
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0x4589
    call emit_w
    mov al, 0xB0                ; mov [rbp-80], eax (left)
    call emit_b
    mov cl, REG_RDX
    mov edx, 32
    call emit_mov_reg_rbp
    mov ax, 0xD001              ; add eax, edx
    call emit_w
    mov ax, 0x4589
    call emit_w
    mov al, 0xB8                ; mov [rbp-72], eax (right)
    call emit_b

    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov ax, 0x4589
    call emit_w
    mov al, 0xB4                ; mov [rbp-76], eax (top)
    call emit_b
    ; add eax, [rbp+48] (h) -> 03 45 30
    mov ax, 0x4503
    call emit_w
    mov al, 0x30
    call emit_b
    mov ax, 0x4589
    call emit_w
    mov al, 0xBC                ; mov [rbp-68], eax (bottom)
    call emit_b

    ; Convert rgb ([rbp+56]) -> colorref in [rbp-40]
    mov eax, 0x38458B48         ; mov rax, [rbp+56]
    call emit_d
    emit_rgb_to_colorref
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Check filled ([rbp+64]) != 0
    mov eax, 0x40458B48         ; mov rax, [rbp+64]
    call emit_d
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    mov r13, rax

    ; Filled: brush = CreateSolidBrush(cr); FillRect(memDC, &[rbp-80], brush); DeleteObject(brush)
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, IMP_CreateSolidBrush
    call emit_call_imp
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov eax, 0xB0558D48
    call emit_d
    mov cl, REG_R8
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, IMP_FillRect
    call emit_call_imp
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, IMP_DeleteObject
    call emit_call_imp
    call emit_jmp_rel32
    mov r14, rax

    ; Stroked: pen = CreatePen(0, 1, cr); select pen & NULL_BRUSH; Rectangle; restore; DeleteObject(pen)
    mov rcx, r13
    call patch_rel32_here
    mov cl, REG_RCX
    call emit_xor_reg_reg
    mov cl, REG_RDX
    mov edx, 1
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, IMP_CreatePen
    call emit_call_imp
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-48] = pen

    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_imp
    mov ecx, 88
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-88] = oldPen

    mov cl, REG_RCX
    mov edx, 5                  ; NULL_BRUSH
    call emit_mov_reg_imm32
    mov rcx, IMP_GetStockObject
    call emit_call_imp
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_rr
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_imp
    mov ecx, 96
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-96] = oldBrush

    ; Rectangle(memDC, left, top, right, bottom)
    ; [rsp+0x20] = bottom ([rbp-68])
    mov ax, 0x458B
    call emit_w
    mov al, 0xBC
    call emit_b
    mov eax, 0x20244489
    call emit_d
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov ax, 0x558B              ; mov edx, [rbp-80] (left)
    call emit_w
    mov al, 0xB0
    call emit_b
    mov eax, 0xB4458B44         ; mov r8d, [rbp-76] (top)
    call emit_d
    mov eax, 0xB84D8B44         ; mov r9d, [rbp-72] (right)
    call emit_d
    mov rcx, IMP_Rectangle
    call emit_call_imp

    ; Restore oldPen, oldBrush, delete pen
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 88
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_imp
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 96
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_imp
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, IMP_DeleteObject
    call emit_call_imp

    mov rcx, r14
    call patch_rel32_here
    canvas_invalidate
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 179. RT_CANVAS_LINE(rcx=idx, rdx=x1, r8=y1, r9=x2, [rbp+48]=y2, [rbp+56]=rgb)
    ; ========================================================================
    mov rcx, RT_CANVAS_LINE
    call set_rt_entry
    mov ecx, 0x80
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg
    mov ecx, 32
    mov dl, REG_R9
    call emit_mov_rbp_reg

    canvas_load_dc r12

    mov eax, 0x38458B48         ; rgb = [rbp+56]
    call emit_d
    emit_rgb_to_colorref
    mov cl, REG_R8
    mov dl, REG_RAX
    call emit_mov_rr
    mov cl, REG_RCX
    call emit_xor_reg_reg
    mov cl, REG_RDX
    mov edx, 2
    call emit_mov_reg_imm32
    mov rcx, IMP_CreatePen
    call emit_call_imp
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-40] = pen

    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_rr
    mov rcx, IMP_SelectObject
    call emit_call_imp
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-48] = oldPen

    ; MoveToEx(memDC, x1, y1, 0)
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_R9
    call emit_xor_reg_reg
    mov rcx, IMP_MoveToEx
    call emit_call_imp

    ; LineTo(memDC, x2, y2)
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 32
    call emit_mov_reg_rbp
    mov eax, 0x30458B4C         ; mov r8, [rbp+48] (y2)
    call emit_d
    mov rcx, IMP_LineTo
    call emit_call_imp

    ; Restore & delete pen
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_imp
    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, IMP_DeleteObject
    call emit_call_imp

    canvas_invalidate
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 180. RT_CANVAS_CIRCLE(rcx=idx, rdx=cx, r8=cy, r9=r, [rbp+48]=rgb)
    ; ========================================================================
    mov rcx, RT_CANVAS_CIRCLE
    call set_rt_entry
    mov ecx, 0x90
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; cx
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; cy
    mov ecx, 32
    mov dl, REG_R9
    call emit_mov_rbp_reg       ; r

    canvas_load_dc r12

    mov eax, 0x30458B48         ; rgb = [rbp+48]
    call emit_d
    emit_rgb_to_colorref
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-40] = colorref

    mov cl, REG_RCX
    mov dl, REG_RAX
    call emit_mov_rr
    mov rcx, IMP_CreateSolidBrush
    call emit_call_imp
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-48] = brush

    mov cl, REG_RCX
    call emit_xor_reg_reg
    mov cl, REG_RDX
    mov edx, 1
    call emit_mov_reg_imm32
    mov cl, REG_R8
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, IMP_CreatePen
    call emit_call_imp
    mov ecx, 72
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-72] = pen

    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_imp
    mov ecx, 80
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-80] = oldBrush

    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 72
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_imp
    mov ecx, 88
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-88] = oldPen

    ; Ellipse(memDC, cx-r, cy-r, cx+r, cy+r)
    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp       ; cy
    mov cl, REG_RDX
    mov edx, 32
    call emit_mov_reg_rbp       ; r
    mov ax, 0xD001              ; add eax, edx -> cy+r
    call emit_w
    mov eax, 0x20244489         ; [rsp+0x20] = cy+r
    call emit_d

    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp       ; cx
    mov cl, REG_R9
    mov dl, REG_RAX
    call emit_mov_rr
    ; add r9d, edx (r) -> 41 01 D1
    mov al, 0x41
    call emit_b
    mov ax, 0xD101
    call emit_w                 ; r9d = cx+r

    mov cl, REG_R8
    mov edx, 24
    call emit_mov_reg_rbp       ; cy
    ; sub r8d, edx (r) -> 41 29 D0
    mov al, 0x41
    call emit_b
    mov ax, 0xD029
    call emit_w                 ; r8d = cy-r

    ; sub eax, edx (cx-r) -> 29 D0; mov edx, eax
    mov ax, 0xD029
    call emit_w
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_rr
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov rcx, IMP_Ellipse
    call emit_call_imp

    ; Restore & delete
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 80
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_imp
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 88
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_imp
    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov rcx, IMP_DeleteObject
    call emit_call_imp
    mov cl, REG_RCX
    mov edx, 72
    call emit_mov_reg_rbp
    mov rcx, IMP_DeleteObject
    call emit_call_imp

    canvas_invalidate
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 181. RT_CANVAS_TEXT(rcx=idx, rdx=x, r8=y, r9=utf8_str, [rbp+48]=rgb)
    ; ========================================================================
    mov rcx, RT_CANVAS_TEXT
    call set_rt_entry
    mov ecx, 0x90
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; x
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; y
    mov ecx, 32
    mov dl, REG_R9
    call emit_mov_rbp_reg       ; text

    canvas_load_dc r12

    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov cl, REG_RCX
    call emit_test_reg_reg
    call emit_jz_rel32
    mov r13, rax

    ; SetBkMode(memDC, TRANSPARENT=1)
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 1
    call emit_mov_reg_imm32
    mov rcx, IMP_SetBkMode
    call emit_call_imp

    ; SetTextColor(memDC, rgb2cr([rbp+48]))
    mov eax, 0x30458B48
    call emit_d
    emit_rgb_to_colorref
    mov cl, REG_RDX
    mov dl, REG_RAX
    call emit_mov_rr
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov rcx, IMP_SetTextColor
    call emit_call_imp

    ; Select G_FONT if non-zero
    mov cl, REG_RDX
    mov rdx, G_FONT
    call emit_mov_reg_data
    mov cl, REG_RDX
    call emit_test_reg_reg
    call emit_jz_rel32
    mov r14, rax
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov rcx, IMP_SelectObject
    call emit_call_imp
    mov rcx, r14
    call patch_rel32_here

    ; wstr = RT_UTF8_TO_WIDE(text) -> [rbp-40]
    mov cl, REG_RCX
    mov edx, 32
    call emit_mov_reg_rbp
    mov rcx, RT_UTF8_TO_WIDE
    call emit_call_rt
    mov ecx, 40
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; Build RECT at [rbp-80]: left=x, top=y, right=x+4096, bottom=y+256
    mov cl, REG_RAX
    mov edx, 16
    call emit_mov_reg_rbp
    mov ax, 0x4589
    call emit_w
    mov al, 0xB0
    call emit_b
    mov al, 0x05                ; add eax, 4096
    call emit_b
    mov eax, 4096
    call emit_d
    mov ax, 0x4589
    call emit_w
    mov al, 0xB8
    call emit_b

    mov cl, REG_RAX
    mov edx, 24
    call emit_mov_reg_rbp
    mov ax, 0x4589
    call emit_w
    mov al, 0xB4
    call emit_b
    mov al, 0x05                ; add eax, 256
    call emit_b
    mov eax, 256
    call emit_d
    mov ax, 0x4589
    call emit_w
    mov al, 0xBC
    call emit_b

    ; DrawTextW(memDC, wstr, -1, &[rbp-80], 0x0820)
    mov eax, 0x202444C7         ; mov dword [rsp+0x20], 0x0820
    call emit_d
    mov eax, 0x00000820
    call emit_d
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 40
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, -1
    call emit_mov_reg_imm32
    mov eax, 0xB04D8D4C         ; lea r9, [rbp-80]
    call emit_d
    mov rcx, IMP_DrawTextW
    call emit_call_imp

    mov cl, REG_RCX
    mov edx, 40
    call emit_mov_reg_rbp
    mov rcx, RT_WIDE_FREE_IF_HEAP
    call emit_call_rt

    canvas_invalidate
    mov rcx, r13
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    ; ========================================================================
    ; 182. RT_CANVAS_IMAGE(rcx=idx, rdx=x, r8=y, r9=w, [rbp+48]=h, [rbp+56]=path)
    ; ========================================================================
    mov rcx, RT_CANVAS_IMAGE
    call set_rt_entry
    mov ecx, 0x90
    call emit_prologue
    mov ecx, 8
    mov dl, REG_RCX
    call emit_mov_rbp_reg
    mov ecx, 16
    mov dl, REG_RDX
    call emit_mov_rbp_reg       ; x
    mov ecx, 24
    mov dl, REG_R8
    call emit_mov_rbp_reg       ; y
    mov ecx, 32
    mov dl, REG_R9
    call emit_mov_rbp_reg       ; w

    canvas_load_dc r12

    mov eax, 0x384D8B48         ; rcx = [rbp+56] (path)
    call emit_d
    mov rcx, RT_GDIP_LOAD_IMG
    call emit_call_rt
    mov cl, REG_RAX
    call emit_test_reg_reg
    call emit_jz_rel32
    mov r13, rax
    mov ecx, 48
    mov dl, REG_RAX
    call emit_mov_rbp_reg       ; [rbp-48] = img

    ; [rbp-72] = gfx = 0
    mov cl, REG_RAX
    call emit_xor_reg_reg
    mov ecx, 72
    mov dl, REG_RAX
    call emit_mov_rbp_reg

    ; GdipCreateFromHDC(memDC, &[rbp-72])
    mov cl, REG_RCX
    mov edx, 56
    call emit_mov_reg_rbp
    mov eax, 0xB8558D48         ; lea rdx, [rbp-72]
    call emit_d
    mov cl, REG_RAX
    mov rdx, G_GDIP_FN_FROMHDC
    call emit_mov_reg_data
    mov ax, 0xD0FF
    call emit_w

    ; GdipDrawImageRectI(gfx, img, x, y, w, h)
    mov cl, REG_RAX
    mov edx, 32
    call emit_mov_reg_rbp
    mov eax, 0x20244489         ; [rsp+0x20] = w
    call emit_d
    mov eax, 0x30458B48         ; h = [rbp+48]
    call emit_d
    mov eax, 0x28244489         ; [rsp+0x28] = h
    call emit_d
    mov cl, REG_RCX
    mov edx, 72
    call emit_mov_reg_rbp
    mov cl, REG_RDX
    mov edx, 48
    call emit_mov_reg_rbp
    mov cl, REG_R8
    mov edx, 16
    call emit_mov_reg_rbp
    mov cl, REG_R9
    mov edx, 24
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    mov rdx, G_GDIP_FN_DRAW
    call emit_mov_reg_data
    mov ax, 0xD0FF
    call emit_w

    ; GdipDeleteGraphics(gfx); GdipDisposeImage(img)
    mov cl, REG_RCX
    mov edx, 72
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    mov rdx, G_GDIP_FN_DELG
    call emit_mov_reg_data
    mov ax, 0xD0FF
    call emit_w

    mov cl, REG_RCX
    mov edx, 48
    call emit_mov_reg_rbp
    mov cl, REG_RAX
    mov rdx, G_GDIP_FN_DISPOSE
    call emit_mov_reg_data
    mov ax, 0xD0FF
    call emit_w

    canvas_invalidate

    mov rcx, r13
    call patch_rel32_here
    mov rcx, r12
    call patch_rel32_here
    call emit_epilogue

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; Dark Mode & GDI+ String Constants
drk_s_dwmapi        db 'dwmapi.dll', 0
drk_s_dwm_attr      db 'DwmSetWindowAttribute', 0
drk_s_uxtheme       db 'uxtheme.dll', 0
drk_s_set_theme     db 'SetWindowTheme', 0
drk_s_dark_expl     db 'DarkMode_Explorer', 0

gfx_s_gdip_dll      db 'gdiplus.dll', 0
gfx_s_gdip_start    db 'GdiplusStartup', 0
gfx_s_gdip_load     db 'GdipLoadImageFromFile', 0
gfx_s_gdip_loadstream db 'GdipLoadImageFromStream', 0
gfx_s_gdip_fromhdc  db 'GdipCreateFromHDC', 0
gfx_s_gdip_draw     db 'GdipDrawImageRectI', 0
gfx_s_gdip_delg     db 'GdipDeleteGraphics', 0
gfx_s_gdip_disp     db 'GdipDisposeImage', 0
gfx_s_cls           db 'WamlGfxClass', 0
