; ============================================================================
; Wintape Compiler - Native Windows PE64 Binary Emitter
; Emits standalone x86-64 PE32+ executable with:
;   - .text  (native x86-64 code)
;   - .rdata (strings + Win32 Import Directory / ILT / IAT)
;   - .data  (runtime globals, control table, scratch buffers, user vars)
;   - .rsrc  (RT_MANIFEST: Common Controls v6 + Per-Monitor DPI Awareness v2)
; ============================================================================

; Import table descriptor data for the 5 system DLLs (48 total Win32 APIs)
; Format: DLL name (zstr), count (dd), followed by `count` API names (zstr)
pe_import_spec:
    ; DLL 0: kernel32.dll (18 APIs: 0..17)
    db 'kernel32.dll', 0
    dd 18
    db 'ExitProcess', 0
    db 'GetModuleHandleA', 0
    db 'GetProcAddress', 0
    db 'GetTickCount64', 0
    db 'CreateFileA', 0
    db 'ReadFile', 0
    db 'WriteFile', 0
    db 'CloseHandle', 0
    db 'lstrlenA', 0
    db 'lstrcpynA', 0
    db 'lstrcatA', 0
    db 'lstrcmpA', 0
    db 'MulDiv', 0
    db 'GetStdHandle', 0
    db 'Sleep', 0
    db 'GetProcessHeap', 0
    db 'HeapAlloc', 0
    db 'HeapFree', 0

    ; DLL 1: user32.dll (33 APIs: 15..47)
    db 'user32.dll', 0
    dd 33
    db 'RegisterClassExA', 0
    db 'CreateWindowExA', 0
    db 'ShowWindow', 0
    db 'UpdateWindow', 0
    db 'GetMessageA', 0
    db 'TranslateMessage', 0
    db 'DispatchMessageA', 0
    db 'DefWindowProcA', 0
    db 'PostQuitMessage', 0
    db 'DestroyWindow', 0
    db 'MessageBoxA', 0
    db 'SetWindowTextA', 0
    db 'GetWindowTextA', 0
    db 'SendMessageA', 0
    db 'EnableWindow', 0
    db 'SetFocus', 0
    db 'SetTimer', 0
    db 'KillTimer', 0
    db 'MessageBeep', 0
    db 'LoadCursorA', 0
    db 'GetSystemMetrics', 0
    db 'AdjustWindowRectEx', 0
    db 'SetWindowPos', 0
    db 'GetDC', 0
    db 'ReleaseDC', 0
    db 'InvalidateRect', 0
    db 'CreateMenu', 0
    db 'CreatePopupMenu', 0
    db 'AppendMenuA', 0
    db 'SetMenu', 0
    db 'GetScrollPos', 0
    db 'SetScrollPos', 0
    db 'SetScrollRange', 0

    ; DLL 2: gdi32.dll (5 APIs: 48..52)
    db 'gdi32.dll', 0
    dd 5
    db 'CreateFontA', 0
    db 'DeleteObject', 0
    db 'GetDeviceCaps', 0
    db 'SetBkMode', 0
    db 'GetStockObject', 0

    ; DLL 3: comctl32.dll (1 API: 53)
    db 'comctl32.dll', 0
    dd 1
    db 'InitCommonControlsEx', 0

    ; DLL 4: shell32.dll (1 API: 54)
    db 'shell32.dll', 0
    dd 1
    db 'ShellExecuteA', 0

    ; DLL 5: comdlg32.dll (3 APIs: 55..57)
    db 'comdlg32.dll', 0
    dd 3
    db 'GetOpenFileNameA', 0
    db 'GetSaveFileNameA', 0
    db 'ChooseColorA', 0

    db 0 ; end of DLL list

; Embedded Application Manifest XML (Common Controls v6 + Per-Monitor DPI v2)
pe_manifest_xml:
    db '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>', 13, 10
    db '<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0" xmlns:asmv3="urn:schemas-microsoft-com:asm.v3">', 13, 10
    db '  <assemblyIdentity version="1.0.0.0" processorArchitecture="amd64" name="Wintape.App" type="win32"/>', 13, 10
    db '  <description>Wintape Native Win32 Application</description>', 13, 10
    db '  <dependency>', 13, 10
    db '    <dependentAssembly>', 13, 10
    db '      <assemblyIdentity type="win32" name="Microsoft.Windows.Common-Controls" version="6.0.0.0" processorArchitecture="amd64" publicKeyToken="6595b64144ccf1df" language="*"/>', 13, 10
    db '    </dependentAssembly>', 13, 10
    db '  </dependency>', 13, 10
    db '  <asmv3:application>', 13, 10
    db '    <asmv3:windowsSettings>', 13, 10
    db '      <dpiAware xmlns="http://schemas.microsoft.com/SMI/2005/WindowsSettings">true/pm</dpiAware>', 13, 10
    db '      <dpiAwareness xmlns="http://schemas.microsoft.com/SMI/2016/WindowsSettings">PerMonitorV2</dpiAwareness>', 13, 10
    db '    </asmv3:windowsSettings>', 13, 10
    db '  </asmv3:application>', 13, 10
    db '</assembly>', 13, 10
pe_manifest_xml_end:
PE_MANIFEST_LEN = pe_manifest_xml_end - pe_manifest_xml

; ----------------------------------------------------------------------------
; align_up(rax = val, rcx = align_pow2) -> rax
; ----------------------------------------------------------------------------
align_up:
    dec rcx
    add rax, rcx
    not rcx
    and rax, rcx
    ret

; ----------------------------------------------------------------------------
; build_rsrc_section(rcx = rva_rsrc) -> builds rsrc_buf and sets rsrc_len
; Layout of .rsrc:
;   0x00 (24 bytes): Dir1 (Type: 1 ID entry, ID=24 RT_MANIFEST -> 0x80000018)
;   0x18 (24 bytes): Dir2 (Name: 1 ID entry, ID=1  MANIFEST_ID -> 0x80000030)
;   0x30 (24 bytes): Dir3 (Lang: 1 ID entry, ID=1033 en-US     -> 0x00000048)
;   0x48 (16 bytes): IMAGE_RESOURCE_DATA_ENTRY (OffsetToData=rva_rsrc+0x58, Size=XML_LEN)
;   0x58 (XML_LEN) : UTF-8 Manifest XML
; ----------------------------------------------------------------------------
build_rsrc_section:
    push rdi
    push rsi
    push rcx

    mov rdi, [rsrc_buf]
    ; Zero header area (0x58 bytes)
    xor eax, eax
    mov ecx, 0x58 / 4
    rep stosd

    mov rdi, [rsrc_buf]
    ; Dir1 at +0x00 (IMAGE_RESOURCE_DIRECTORY: 16 bytes + 1 entry: 8 bytes)
    mov word [rdi + 0x0E], 1            ; NumberOfIdEntries = 1
    mov dword [rdi + 0x10], 24          ; Type = RT_MANIFEST (24)
    mov dword [rdi + 0x14], 0x80000018  ; Subdir at offset 0x18

    ; Dir2 at +0x18
    mov word [rdi + 0x18 + 0x0E], 1     ; NumberOfIdEntries = 1
    mov dword [rdi + 0x18 + 0x10], 1    ; Name/ID = 1
    mov dword [rdi + 0x18 + 0x14], 0x80000030 ; Subdir at offset 0x30

    ; Dir3 at +0x30
    mov word [rdi + 0x30 + 0x0E], 1     ; NumberOfIdEntries = 1
    mov dword [rdi + 0x30 + 0x10], 1033 ; Lang = 0x0409 (en-US)
    mov dword [rdi + 0x30 + 0x14], 0x48 ; Data entry at offset 0x48

    ; Data Entry at +0x48
    pop rcx                             ; rva_rsrc
    lea eax, [ecx + 0x58]
    mov dword [rdi + 0x48], eax         ; OffsetToData (RVA!)
    mov dword [rdi + 0x4C], PE_MANIFEST_LEN ; Size
    mov dword [rdi + 0x50], 0           ; CodePage
    mov dword [rdi + 0x54], 0           ; Reserved

    ; Copy XML at +0x58
    add rdi, 0x58
    lea rsi, [pe_manifest_xml]
    mov rcx, PE_MANIFEST_LEN
    rep movsb

    mov qword [rsrc_len], 0x58 + PE_MANIFEST_LEN
    pop rsi
    pop rdi
    ret

; ----------------------------------------------------------------------------
; build_pe64() : builds imports, patches all fixups, writes PE64 into pe_buf
; ----------------------------------------------------------------------------
build_pe64:
    push rbx
    push rbp
    push rsi
    push rdi
    push r12
    push r13
    push r14
    push r15

    ; 1. Align rdata_len to 8 bytes
    mov rax, [rdata_len]
    mov rcx, 8
    call align_up
    mov [rdata_len], rax

    ; Reserve IAT: PE_IAT_QWORDS qwords (58 APIs + 6 DLL null terminators)
    mov [pe_iat_off], rax
    add rax, PE_IAT_QWORDS * 8
    mov [pe_ilt_off], rax
    add rax, PE_IAT_QWORDS * 8
    mov [pe_idt_off], rax
    add rax, (PE_DLL_COUNT + 1) * 20    ; 6 DLL descriptors + 1 null descriptor
    ; Zero IAT + ILT + IDT area in rdata_buf
    mov rdi, [rdata_buf]
    add rdi, [pe_iat_off]
    mov rcx, rax
    sub rcx, [pe_iat_off]
    push rax
    xor al, al
    rep stosb
    pop rax
    mov [rdata_len], rax

    ; Walk pe_import_spec to emit DLL names & Hint/Name entries and record offsets
    lea rsi, [pe_import_spec]
    xor r12d, r12d                      ; dll_idx (0..4)
    xor r13d, r13d                      ; global imp_idx (0..47)
    mov r14, [pe_iat_off]               ; cur IAT rdata offset
    mov r15, [pe_ilt_off]               ; cur ILT rdata offset

.dll_loop:
    cmp byte [rsi], 0
    je .dlls_done
    ; Record dll's IAT/ILT start offsets
    lea rbx, [pe_dll_iat_off]
    mov [rbx + r12*8], r14
    lea rbx, [pe_dll_ilt_off]
    mov [rbx + r12*8], r15

    ; Add DLL name string to rdata
    call rdata_add_zstr
    lea rbx, [pe_dll_name_off]
    mov [rbx + r12*8], rax
    ; Advance rsi past DLL name + NUL
.skip_dll_name:
    lodsb
    test al, al
    jnz .skip_dll_name

    ; Read API count for this DLL
    mov ecx, dword [rsi]
    add rsi, 4
    lea rbx, [pe_dll_count]
    mov [rbx + r12*4], ecx

.api_loop:
    test ecx, ecx
    jz .dll_next
    push rcx

    ; Record this import's IAT offset in rdata
    lea rbx, [imp_iat_rdata_off]
    mov [rbx + r13*8], r14
    lea rbx, [imp_ilt_rdata_off]
    mov [rbx + r13*8], r15

    ; Align rdata_len to 2 bytes for IMAGE_IMPORT_BY_NAME
    mov rax, [rdata_len]
    inc rax
    and rax, -2
    mov [rdata_len], rax

    ; Record Hint/Name offset
    lea rbx, [imp_hname_rdata_off]
    mov [rbx + r13*8], rax

    ; Write 2-byte zero Hint
    mov rdi, [rdata_buf]
    add rdi, rax
    mov word [rdi], 0
    add qword [rdata_len], 2

    ; Write API name zstr
    call rdata_add_zstr
.skip_api_name:
    lodsb
    test al, al
    jnz .skip_api_name

    inc r13d
    add r14, 8
    add r15, 8
    pop rcx
    dec ecx
    jmp .api_loop

.dll_next:
    ; Skip null-terminator qword in IAT and ILT
    add r14, 8
    add r15, 8
    inc r12d
    jmp .dll_loop

.dlls_done:
    ; 2. Compute Section RVAs & Raw Offsets
    ; .text
    mov qword [pe_rva_text], 0x1000
    mov rax, [text_len]
    test rax, rax
    jnz .text_nz
    mov rax, 1
.text_nz:
    mov [pe_vsz_text], rax
    mov rcx, PE_FILE_ALIGN
    call align_up
    mov [pe_rsz_text], rax
    mov qword [pe_raw_text], PE_HEADER_SIZE

    ; .rdata
    mov rax, [pe_rva_text]
    add rax, [pe_vsz_text]
    mov rcx, PE_SECT_ALIGN
    call align_up
    mov [pe_rva_rdata], rax
    mov rax, [rdata_len]
    mov [pe_vsz_rdata], rax
    mov rcx, PE_FILE_ALIGN
    call align_up
    mov [pe_rsz_rdata], rax
    mov rax, [pe_raw_text]
    add rax, [pe_rsz_text]
    mov [pe_raw_rdata], rax

    ; .data
    mov rax, [pe_rva_rdata]
    add rax, [pe_vsz_rdata]
    mov rcx, PE_SECT_ALIGN
    call align_up
    mov [pe_rva_data], rax
    mov rax, [data_virt_len]
    mov rcx, PE_SECT_ALIGN
    call align_up
    mov [pe_vsz_data], rax
    mov qword [pe_rsz_data], PE_FILE_ALIGN
    mov rax, [pe_raw_rdata]
    add rax, [pe_rsz_rdata]
    mov [pe_raw_data], rax

    ; .rsrc
    mov rax, [pe_rva_data]
    add rax, [pe_vsz_data]
    mov rcx, PE_SECT_ALIGN
    call align_up
    mov [pe_rva_rsrc], rax
    mov rcx, rax
    call build_rsrc_section
    mov rax, [rsrc_len]
    mov [pe_vsz_rsrc], rax
    mov rcx, PE_FILE_ALIGN
    call align_up
    mov [pe_rsz_rsrc], rax
    mov rax, [pe_raw_data]
    add rax, [pe_rsz_data]
    mov [pe_raw_rsrc], rax

    ; SizeOfImage and total file size
    mov rax, [pe_rva_rsrc]
    add rax, [pe_vsz_rsrc]
    mov rcx, PE_SECT_ALIGN
    call align_up
    mov [pe_size_of_image], rax

    mov rax, [pe_raw_rsrc]
    add rax, [pe_rsz_rsrc]
    mov [pe_total_size], rax

    ; 3. Populate IDT (PE_DLL_COUNT descriptors) and IAT/ILT entries with exact RVAs
    mov rdi, [rdata_buf]
    add rdi, [pe_idt_off]
    xor r12d, r12d
.fill_idt:
    cmp r12d, PE_DLL_COUNT
    jae .idt_done
    lea rbx, [pe_dll_ilt_off]
    mov rax, [rbx + r12*8]
    add rax, [pe_rva_rdata]
    mov dword [rdi + 0], eax            ; OriginalFirstThunk
    mov dword [rdi + 4], 0              ; TimeDateStamp
    mov dword [rdi + 8], 0              ; ForwarderChain
    lea rbx, [pe_dll_name_off]
    mov rax, [rbx + r12*8]
    add rax, [pe_rva_rdata]
    mov dword [rdi + 12], eax           ; Name RVA
    lea rbx, [pe_dll_iat_off]
    mov rax, [rbx + r12*8]
    add rax, [pe_rva_rdata]
    mov dword [rdi + 16], eax           ; FirstThunk (IAT)
    add rdi, 20
    inc r12d
    jmp .fill_idt
.idt_done:

    ; Populate all 48 IAT and ILT qwords with Hint/Name RVA
    xor r13d, r13d
.fill_thunks:
    cmp r13d, IMP_COUNT
    jae .thunks_done
    lea rbx, [imp_hname_rdata_off]
    mov rax, [rbx + r13*8]
    add rax, [pe_rva_rdata]             ; RVA of IMAGE_IMPORT_BY_NAME

    lea rbx, [imp_iat_rdata_off]
    mov rdx, [rbx + r13*8]
    mov rdi, [rdata_buf]
    mov [rdi + rdx], rax

    lea rbx, [imp_ilt_rdata_off]
    mov rdx, [rbx + r13*8]
    mov [rdi + rdx], rax

    inc r13d
    jmp .fill_thunks
.thunks_done:

    ; 4. Patch all code fixups in text_buf!
    xor r12, r12
.fixup_loop:
    cmp r12, [fixup_count]
    jae .fixups_done
    imul rsi, r12, FIX_SIZE
    add rsi, [fixup_buf]
    mov eax, [rsi + FIX.kind]
    mov edx, [rsi + FIX.patch_off]      ; patch offset in text_buf
    mov r8, [rsi + FIX.target]

    cmp eax, FIX_IAT
    je .fix_iat
    cmp eax, FIX_RDATA
    je .fix_rdata
    cmp eax, FIX_DATA
    je .fix_data
    cmp eax, FIX_TEXT
    je .fix_text
    cmp eax, FIX_FUNC
    je .fix_func
    cmp eax, FIX_RT
    je .fix_rt
    jmp .fix_next

.fix_iat:
    lea rbx, [imp_iat_rdata_off]
    mov rax, [rbx + r8*8]
    add rax, [pe_rva_rdata]
    jmp .apply_disp32
.fix_rdata:
    mov rax, [pe_rva_rdata]
    add rax, r8
    jmp .apply_disp32
.fix_data:
    mov rax, [pe_rva_data]
    add rax, r8
    jmp .apply_disp32
.fix_text:
    mov rax, [pe_rva_text]
    add rax, r8
    jmp .apply_disp32
.fix_func:
    imul rbx, r8, FN_SIZE
    add rbx, [fn_table]
    cmp dword [rbx + FN.defined], 0
    je .undef_fn_err
    mov eax, [rbx + FN.text_off]
    add rax, [pe_rva_text]
    jmp .apply_disp32
.fix_rt:
    lea rbx, [rt_offsets]
    mov rax, [rbx + r8*8]
    add rax, [pe_rva_text]
    jmp .apply_disp32

.apply_disp32:
    ; disp32 = target_rva - (pe_rva_text + patch_off + 4)
    mov rcx, [pe_rva_text]
    mov r9d, edx
    add rcx, r9
    add rcx, 4
    sub rax, rcx
    mov rdi, [text_buf]
    mov dword [rdi + r9], eax

.fix_next:
    inc r12
    jmp .fixup_loop

.undef_fn_err:
    lea rcx, [err_undef_fn]
    call fatal_error

.fixups_done:
    ; 5. Assemble final PE64 file in pe_buf
    mov rax, [pe_total_size]
    cmp rax, PE_CAP
    jae .pe_overflow

    ; Zero entire output buffer
    mov rdi, [pe_buf]
    mov rcx, rax
    xor al, al
    rep stosb

    mov rdi, [pe_buf]
    ; --- DOS Header ---
    mov word [rdi + 0x00], 'MZ'
    mov word [rdi + 0x02], 0x90
    mov word [rdi + 0x04], 3
    mov word [rdi + 0x08], 4
    mov word [rdi + 0x0A], 0
    mov word [rdi + 0x0C], 0xFFFF
    mov word [rdi + 0x10], 0xB8
    mov word [rdi + 0x18], 0x40
    mov dword [rdi + 0x3C], 0x80        ; e_lfanew = 0x80

    ; --- PE Signature + COFF Header at 0x80 ---
    mov dword [rdi + 0x80], 0x00004550  ; "PE\0\0"
    mov word  [rdi + 0x84], 0x8664      ; Machine = AMD64
    mov word  [rdi + 0x86], 4           ; NumberOfSections = 4
    mov dword [rdi + 0x88], 0           ; TimeDateStamp
    mov dword [rdi + 0x8C], 0           ; PointerToSymbolTable
    mov dword [rdi + 0x90], 0           ; NumberOfSymbols
    mov word  [rdi + 0x94], 0xF0        ; SizeOfOptionalHeader = 240
    mov word  [rdi + 0x96], 0x0022      ; Characteristics = EXECUTABLE | LARGE_ADDRESS_AWARE

    ; --- Optional Header (PE32+) at 0x98 ---
    mov word  [rdi + 0x98], 0x020B      ; Magic = PE32+
    mov byte  [rdi + 0x9A], 1           ; MajorLinkerVersion
    mov byte  [rdi + 0x9B], 0           ; MinorLinkerVersion
    mov eax, dword [pe_rsz_text]
    mov dword [rdi + 0x9C], eax         ; SizeOfCode
    mov eax, dword [pe_rsz_rdata]
    add eax, dword [pe_rsz_data]
    add eax, dword [pe_rsz_rsrc]
    mov dword [rdi + 0xA0], eax         ; SizeOfInitializedData
    mov dword [rdi + 0xA4], 0           ; SizeOfUninitializedData
    ; AddressOfEntryPoint = pe_rva_text + rt_offsets[RT_START]
    lea rbx, [rt_offsets]
    mov rax, [rbx + RT_START*8]
    add rax, [pe_rva_text]
    mov dword [rdi + 0xA8], eax         ; AddressOfEntryPoint
    mov eax, dword [pe_rva_text]
    mov dword [rdi + 0xAC], eax         ; BaseOfCode
    mov rax, PE_IMAGE_BASE
    mov qword [rdi + 0xB0], rax         ; ImageBase
    mov dword [rdi + 0xB8], PE_SECT_ALIGN
    mov dword [rdi + 0xBC], PE_FILE_ALIGN
    mov word  [rdi + 0xC0], 6           ; MajorOperatingSystemVersion
    mov word  [rdi + 0xC2], 0           ; MinorOperatingSystemVersion
    mov word  [rdi + 0xC4], 1           ; MajorImageVersion
    mov word  [rdi + 0xC6], 0           ; MinorImageVersion
    mov word  [rdi + 0xC8], 6           ; MajorSubsystemVersion
    mov word  [rdi + 0xCA], 0           ; MinorSubsystemVersion
    mov dword [rdi + 0xCC], 0           ; Win32VersionValue
    mov eax, dword [pe_size_of_image]
    mov dword [rdi + 0xD0], eax         ; SizeOfImage
    mov dword [rdi + 0xD4], PE_HEADER_SIZE
    mov dword [rdi + 0xD8], 0           ; CheckSum
    mov ax, word [pe_subsystem]
    mov word  [rdi + 0xDC], ax          ; Subsystem (2=GUI, 3=CLI)
    mov word  [rdi + 0xDE], 0x0100      ; DllCharacteristics = NX_COMPAT
    mov qword [rdi + 0xE0], 0x100000    ; SizeOfStackReserve (1 MB)
    mov qword [rdi + 0xE8], 0x10000     ; SizeOfStackCommit (64 KB)
    mov qword [rdi + 0xF0], 0x100000    ; SizeOfHeapReserve (1 MB)
    mov qword [rdi + 0xF8], 0x1000      ; SizeOfHeapCommit (4 KB)
    mov dword [rdi + 0x100], 0          ; LoaderFlags
    mov dword [rdi + 0x104], 16         ; NumberOfRvaAndSizes

    ; Data Directories start at 0x108 (each 8 bytes: RVA, Size)
    ; [1] Import Table at 0x110
    mov rax, [pe_rva_rdata]
    add rax, [pe_idt_off]
    mov dword [rdi + 0x110], eax
    mov dword [rdi + 0x114], (PE_DLL_COUNT + 1) * 20

    ; [2] Resource Table at 0x118
    mov eax, dword [pe_rva_rsrc]
    mov dword [rdi + 0x118], eax
    mov eax, dword [pe_vsz_rsrc]
    mov dword [rdi + 0x11C], eax

    ; [12] IAT at 0x168
    mov rax, [pe_rva_rdata]
    add rax, [pe_iat_off]
    mov dword [rdi + 0x168], eax
    mov dword [rdi + 0x16C], PE_IAT_QWORDS * 8

    ; --- Section Headers at 0x188 (40 bytes each) ---
    ; Section 0: .text at 0x188
    mov dword [rdi + 0x188], '.tex'
    mov word  [rdi + 0x18C], 't'
    mov eax, dword [pe_vsz_text]
    mov dword [rdi + 0x188 + 8], eax
    mov eax, dword [pe_rva_text]
    mov dword [rdi + 0x188 + 12], eax
    mov eax, dword [pe_rsz_text]
    mov dword [rdi + 0x188 + 16], eax
    mov eax, dword [pe_raw_text]
    mov dword [rdi + 0x188 + 20], eax
    mov dword [rdi + 0x188 + 36], 0x60000020 ; CODE | EXECUTE | READ

    ; Section 1: .rdata at 0x1B0
    mov dword [rdi + 0x1B0], '.rda'
    mov word  [rdi + 0x1B4], 'ta'
    mov eax, dword [pe_vsz_rdata]
    mov dword [rdi + 0x1B0 + 8], eax
    mov eax, dword [pe_rva_rdata]
    mov dword [rdi + 0x1B0 + 12], eax
    mov eax, dword [pe_rsz_rdata]
    mov dword [rdi + 0x1B0 + 16], eax
    mov eax, dword [pe_raw_rdata]
    mov dword [rdi + 0x1B0 + 20], eax
    mov dword [rdi + 0x1B0 + 36], 0xC0000040 ; INITIALIZED_DATA | READ | WRITE

    ; Section 2: .data at 0x1D8
    mov dword [rdi + 0x1D8], '.dat'
    mov word  [rdi + 0x1DC], 'a'
    mov eax, dword [pe_vsz_data]
    mov dword [rdi + 0x1D8 + 8], eax
    mov eax, dword [pe_rva_data]
    mov dword [rdi + 0x1D8 + 12], eax
    mov eax, dword [pe_rsz_data]
    mov dword [rdi + 0x1D8 + 16], eax
    mov eax, dword [pe_raw_data]
    mov dword [rdi + 0x1D8 + 20], eax
    mov dword [rdi + 0x1D8 + 36], 0xC0000040 ; INITIALIZED_DATA | READ | WRITE

    ; Section 3: .rsrc at 0x200
    mov dword [rdi + 0x200], '.rsr'
    mov word  [rdi + 0x204], 'c'
    mov eax, dword [pe_vsz_rsrc]
    mov dword [rdi + 0x200 + 8], eax
    mov eax, dword [pe_rva_rsrc]
    mov dword [rdi + 0x200 + 12], eax
    mov eax, dword [pe_rsz_rsrc]
    mov dword [rdi + 0x200 + 16], eax
    mov eax, dword [pe_raw_rsrc]
    mov dword [rdi + 0x200 + 20], eax
    mov dword [rdi + 0x200 + 36], 0x40000040 ; INITIALIZED_DATA | READ

    ; Copy section payloads into pe_buf
    mov rdi, [pe_buf]
    add rdi, [pe_raw_text]
    mov rsi, [text_buf]
    mov rcx, [text_len]
    rep movsb

    mov rdi, [pe_buf]
    add rdi, [pe_raw_rdata]
    mov rsi, [rdata_buf]
    mov rcx, [rdata_len]
    rep movsb

    ; .data raw payload is already zeroed!

    mov rdi, [pe_buf]
    add rdi, [pe_raw_rsrc]
    mov rsi, [rsrc_buf]
    mov rcx, [rsrc_len]
    rep movsb

    pop r15
    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbp
    pop rbx
    ret

.pe_overflow:
    lea rcx, [err_pe_full]
    call fatal_error
