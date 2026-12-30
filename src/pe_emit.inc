; ============================================================================
; waml Compiler - Production-Grade Native Windows PE64 Binary Emitter
; Created by Nader Mahbub Khan
; Emits standalone x86-64 PE32+ executable with:
;   - .text  (native x86-64 RIP-relative PIC code)
;   - .rdata (read-only strings + Win32 Import Directory / ILT / IAT)
;   - .data  (runtime globals, control table, scratch buffers, user vars)
;   - .rsrc  (RT_ICON, RT_GROUP_ICON, RT_VERSION, RT_MANIFEST [ComCtl6 + DPIv2])
;   - .reloc (base relocation directory for ASLR + High-Entropy 64-bit VA)
;   - Security hardening: HIGH_ENTROPY_VA | DYNAMIC_BASE | NX_COMPAT | TSA
;   - Valid PE32+ CheckSum & real Unix TimeDateStamp
; ============================================================================

; Import table descriptor data for 8 system DLLs (155 total Win32 APIs, Unicode *W GUI)
pe_import_spec:
    ; DLL 0: kernel32.dll (55 APIs: 0..54)
    db 'kernel32.dll', 0
    dd 55
    db 'ExitProcess', 0
    db 'GetModuleHandleA', 0
    db 'GetProcAddress', 0
    db 'GetTickCount64', 0
    db 'CreateFileW', 0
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
    db 'LoadLibraryA', 0
    db 'FreeLibrary', 0
    db 'GetModuleFileNameA', 0
    db 'CreateMutexA', 0
    db 'GetLastError', 0
    db 'GetCurrentProcess', 0
    db 'MultiByteToWideChar', 0
    db 'WideCharToMultiByte', 0
    db 'SetConsoleOutputCP', 0
    db 'AddVectoredExceptionHandler', 0
    db 'GetFileSizeEx', 0
    db 'CreateThread', 0
    db 'WaitForSingleObject', 0
    db 'TlsAlloc', 0
    db 'TlsGetValue', 0
    db 'TlsSetValue', 0
    db 'GetCommandLineW', 0
    db 'LocalFree', 0
    db 'GetEnvironmentVariableW', 0
    db 'GetFileAttributesW', 0
    db 'CreateDirectoryW', 0
    db 'DeleteFileW', 0
    db 'RemoveDirectoryW', 0
    db 'FindFirstFileW', 0
    db 'FindNextFileW', 0
    db 'FindClose', 0
    db 'CreatePipe', 0
    db 'SetHandleInformation', 0
    db 'CreateProcessW', 0
    db 'GetExitCodeProcess', 0
    db 'GlobalAlloc', 0
    db 'GlobalLock', 0
    db 'GlobalUnlock', 0
    db 'FindResourceA', 0
    db 'LoadResource', 0
    db 'LockResource', 0
    db 'SizeofResource', 0

    ; DLL 1: user32.dll (61 APIs: 55..115 — Unicode *W!)
    db 'user32.dll', 0
    dd 61
    db 'RegisterClassExW', 0
    db 'CreateWindowExW', 0
    db 'ShowWindow', 0
    db 'UpdateWindow', 0
    db 'GetMessageW', 0
    db 'TranslateMessage', 0
    db 'DispatchMessageW', 0
    db 'DefWindowProcW', 0
    db 'PostQuitMessage', 0
    db 'DestroyWindow', 0
    db 'MessageBoxW', 0
    db 'SetWindowTextW', 0
    db 'GetWindowTextW', 0
    db 'SendMessageW', 0
    db 'EnableWindow', 0
    db 'SetFocus', 0
    db 'SetTimer', 0
    db 'KillTimer', 0
    db 'MessageBeep', 0
    db 'LoadCursorA', 0
    db 'LoadIconA', 0
    db 'GetSystemMetrics', 0
    db 'AdjustWindowRectEx', 0
    db 'SetWindowPos', 0
    db 'GetDC', 0
    db 'ReleaseDC', 0
    db 'InvalidateRect', 0
    db 'CreateMenu', 0
    db 'CreatePopupMenu', 0
    db 'AppendMenuW', 0
    db 'SetMenu', 0
    db 'GetScrollPos', 0
    db 'SetScrollPos', 0
    db 'SetScrollRange', 0
    db 'GetKeyState', 0
    db 'CreateAcceleratorTableW', 0
    db 'TranslateAcceleratorW', 0
    db 'PostMessageW', 0
    db 'BeginDeferWindowPos', 0
    db 'DeferWindowPos', 0
    db 'EndDeferWindowPos', 0
    db 'OpenClipboard', 0
    db 'CloseClipboard', 0
    db 'EmptyClipboard', 0
    db 'GetClipboardData', 0
    db 'SetClipboardData', 0
    db 'GetCursorPos', 0
    db 'TrackPopupMenuEx', 0
    db 'SetForegroundWindow', 0
    db 'BeginPaint', 0
    db 'EndPaint', 0
    db 'GetClientRect', 0
    db 'FillRect', 0
    db 'DrawTextW', 0
    db 'IsDialogMessageW', 0
    db 'GetWindowLongPtrW', 0
    db 'SetWindowLongPtrW', 0
    db 'ScrollWindowEx', 0
    db 'SetCapture', 0
    db 'ReleaseCapture', 0
    db 'GetFocus', 0

    ; DLL 2: gdi32.dll (19 APIs: 116..134)
    db 'gdi32.dll', 0
    dd 19
    db 'CreateFontA', 0
    db 'DeleteObject', 0
    db 'GetDeviceCaps', 0
    db 'SetBkMode', 0
    db 'GetStockObject', 0
    db 'CreateSolidBrush', 0
    db 'SetTextColor', 0
    db 'SetBkColor', 0
    db 'CreateCompatibleDC', 0
    db 'CreateCompatibleBitmap', 0
    db 'SelectObject', 0
    db 'DeleteDC', 0
    db 'BitBlt', 0
    db 'CreatePen', 0
    db 'MoveToEx', 0
    db 'LineTo', 0
    db 'Rectangle', 0
    db 'Ellipse', 0
    db 'RoundRect', 0

    ; DLL 3: comctl32.dll (1 API: 123)
    db 'comctl32.dll', 0
    dd 1
    db 'InitCommonControlsEx', 0

    ; DLL 4: shell32.dll (9 APIs: 124..132)
    db 'shell32.dll', 0
    dd 9
    db 'ShellExecuteW', 0
    db 'SHBrowseForFolderA', 0
    db 'SHGetPathFromIDListA', 0
    db 'ShellAboutW', 0
    db 'Shell_NotifyIconA', 0
    db 'DragAcceptFiles', 0
    db 'DragQueryFileW', 0
    db 'DragFinish', 0
    db 'CommandLineToArgvW', 0

    ; DLL 5: comdlg32.dll (5 APIs: 69..73)
    db 'comdlg32.dll', 0
    dd 5
    db 'GetOpenFileNameA', 0
    db 'GetSaveFileNameA', 0
    db 'ChooseColorA', 0
    db 'ChooseFontA', 0
    db 'PrintDlgA', 0

    ; DLL 6: ole32.dll (2 APIs: 143..144)
    db 'ole32.dll', 0
    dd 2
    db 'CoTaskMemFree', 0
    db 'CreateStreamOnHGlobal', 0

    ; DLL 7: advapi32.dll (10 APIs: 145..154) - UAC + Windows Service Control Manager (SCM)
    db 'advapi32.dll', 0
    dd 10
    db 'OpenProcessToken', 0
    db 'GetTokenInformation', 0
    db 'StartServiceCtrlDispatcherA', 0
    db 'RegisterServiceCtrlHandlerA', 0
    db 'SetServiceStatus', 0
    db 'OpenSCManagerA', 0
    db 'CreateServiceA', 0
    db 'OpenServiceA', 0
    db 'DeleteService', 0
    db 'CloseServiceHandle', 0

    db 0 ; end of DLL list

; Manifest XML template chunks (dynamically assembled with app name, version & description)
mf_p1:
    db '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>', 13, 10
    db '<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0" xmlns:asmv3="urn:schemas-microsoft-com:asm.v3">', 13, 10
    db '  <assemblyIdentity version="', 0
mf_p2:
    db '" processorArchitecture="amd64" name="', 0
mf_p3:
    db '" type="win32"/>', 13, 10
    db '  <description>', 0
mf_p4:
    db '</description>', 13, 10
    db '  <trustInfo xmlns="urn:schemas-microsoft-com:asm.v3">', 13, 10
    db '    <security>', 13, 10
    db '      <requestedPrivileges>', 13, 10
    db '        <requestedExecutionLevel level="', 0
mf_uac_invoker  db 'asInvoker', 0
mf_uac_highest  db 'highestAvailable', 0
mf_uac_admin    db 'requireAdministrator', 0
mf_p5:
    db '" uiAccess="false"/>', 13, 10
    db '      </requestedPrivileges>', 13, 10
    db '    </security>', 13, 10
    db '  </trustInfo>', 13, 10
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
    db '</assembly>', 13, 10, 0

; VS_VERSION_INFO string keys
vk_root         db 'VS_VERSION_INFO', 0
vk_sfi          db 'StringFileInfo', 0
vk_lang         db '040904B0', 0
vk_vfi          db 'VarFileInfo', 0
vk_trans        db 'Translation', 0
vk_company      db 'CompanyName', 0
vk_desc         db 'FileDescription', 0
vk_fver         db 'FileVersion', 0
vk_iname        db 'InternalName', 0
vk_copy         db 'LegalCopyright', 0
vk_orig         db 'OriginalFilename', 0
vk_pname        db 'ProductName', 0
vk_pver         db 'ProductVersion', 0
vk_copy_pre     db 'Copyright (C) ', 0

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
; load_icon_file(rsi = path_ptr, rcx = path_len, edx = src_off)
; Loads a .ico file into ico_buf, builds grp_icon_buf + ico_img_ptrs/sizes
; ----------------------------------------------------------------------------
load_icon_file:
    push rbp
    mov rbp, rsp
    push rbx
    push rsi
    push rdi
    push r12
    push r13
    push r14
    push r15
    sub rsp, 16                 ; [rbp - 64] = hFile
    and rsp, -16
    sub rsp, 0x50

    mov r12, rsi                ; path_ptr
    mov r13, rcx                ; path_len
    mov r14d, edx               ; src_off
    mov dword [ico_count], 0

    test r13, r13
    jz .done
    cmp r13, 240
    jae .done

    ; Resolve relative to input .waml file directory first
    lea rdi, [mod_path_tmp]
    mov rsi, [in_path_ptr]
    test rsi, rsi
    jz .try_raw
    xor rbx, rbx
.cp_dir:
    mov al, [rsi]
    test al, al
    jz .got_dir
    mov [rdi], al
    cmp al, '\'
    je .mk_sl
    cmp al, '/'
    je .mk_sl
    jmp .nx_dir
.mk_sl:
    lea rbx, [rdi + 1]
.nx_dir:
    inc rsi
    inc rdi
    jmp .cp_dir
.got_dir:
    test rbx, rbx
    jnz .have_dir
    lea rbx, [mod_path_tmp]
.have_dir:
    mov rdi, rbx
    mov rsi, r12
    mov rcx, r13
    rep movsb
    mov byte [rdi], 0

    invoke CreateFileA, mod_path_tmp, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0
    cmp rax, INVALID_HANDLE_VALUE
    jne .opened

.try_raw:
    lea rdi, [mod_path_tmp]
    mov rsi, r12
    mov rcx, r13
    rep movsb
    mov byte [rdi], 0
    invoke CreateFileA, mod_path_tmp, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0
    cmp rax, INVALID_HANDLE_VALUE
    jne .opened

.err_ico:
    ; E0402: Cannot load or parse custom icon file
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0402]
    mov [diag_req_code], rax
    lea rax, [em_bad_icon]
    mov [diag_req_msg], rax
    mov [diag_req_subj_ptr], r12
    mov [diag_req_subj_len], r13
    mov [diag_req_off], r14d
    mov [diag_req_span], r13d
    lea rax, [el_bad_icon]
    mov [diag_req_label], rax
    lea rax, [eh_bad_icon]
    mov [diag_req_help], rax
    call diag_emit
    jmp .done

.opened:
    mov [rbp - 64], rax
    mov qword [io_bytes], 0
    invoke ReadFile, qword [rbp - 64], [ico_buf], 262144, io_bytes, 0
    invoke CloseHandle, qword [rbp - 64]

    mov r15, [io_bytes]         ; total bytes read
    cmp r15, 22                 ; min: 6-byte ICONDIR + 16-byte ICONDIRENTRY
    jb .err_ico

    mov rsi, [ico_buf]
    cmp word [rsi + 0], 0       ; idReserved == 0
    jne .err_ico
    cmp word [rsi + 2], 1       ; idType == 1 (ICO)
    jne .err_ico
    movzx ebx, word [rsi + 4]   ; idCount
    test ebx, ebx
    jz .err_ico
    cmp ebx, 32
    jbe .cnt_ok
    mov ebx, 32
.cnt_ok:
    ; Verify directory fits in file
    mov eax, ebx
    shl eax, 4
    add eax, 6
    cmp rax, r15
    ja .err_ico

    ; Build GRPICONDIR in grp_icon_buf
    lea rdi, [grp_icon_buf]
    mov word [rdi + 0], 0
    mov word [rdi + 2], 1
    mov word [rdi + 4], bx
    add rdi, 6

    xor ecx, ecx                ; i = 0..ebx-1
.ico_lp:
    cmp ecx, ebx
    jae .ico_ok
    mov eax, ecx
    shl eax, 4
    lea r8, [rsi + 6 + rax]     ; ICONDIRENTRY*
    mov edx, dword [r8 + 8]     ; dwBytesInRes
    mov r9d, dword [r8 + 12]    ; dwImageOffset
    ; Validate bounds
    mov rax, r9
    add rax, rdx
    cmp rax, r15
    ja .err_ico
    ; Save image ptr and size
    lea r10, [rsi + r9]
    lea r11, [ico_img_ptrs]
    mov [r11 + rcx*8], r10
    lea r11, [ico_img_sizes]
    mov [r11 + rcx*4], edx
    ; Copy first 12 bytes of ICONDIRENTRY -> GRPICONDIRENTRY
    mov rax, qword [r8 + 0]
    mov qword [rdi + 0], rax
    mov eax, dword [r8 + 8]
    mov dword [rdi + 8], eax
    lea eax, [ecx + 1]          ; nId = 1..ico_count
    mov word [rdi + 12], ax
    add rdi, 14
    inc ecx
    jmp .ico_lp

.ico_ok:
    mov [ico_count], ebx
    mov eax, ebx
    imul eax, eax, 14
    add eax, 6
    mov [grp_icon_len], eax

.done:
    lea rsp, [rbp - 56]
    pop r15
    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbx
    mov rsp, rbp
    pop rbp
    ret

; ----------------------------------------------------------------------------
; embed_maybe_transform(rsi = str_ptr, rcx = str_len, edx = src_off) -> rax = rdata_off
; If string starts with "embed:", reads the asset file into embed_buf, registers
; an RT_RCDATA resource (ID 101..116), and emits "embed:#<id>" into .rdata.
; Otherwise behaves identically to rdata_add_cstr(rsi, rcx).
; ----------------------------------------------------------------------------
embed_maybe_transform:
    cmp rcx, 7
    jb rdata_add_cstr
    cmp dword [rsi], 'embe'
    jne rdata_add_cstr
    cmp word [rsi + 4], 'd:'
    jne rdata_add_cstr

    push rbp
    mov rbp, rsp
    push rbx
    push rsi
    push rdi
    push r12
    push r13
    push r14
    push r15
    sub rsp, 32                 ; [rbp-64]=hFile, [rbp-80..rbp-65]=id_str_buf
    and rsp, -16
    sub rsp, 0x50

    lea r12, [rsi + 6]          ; asset path ptr (after "embed:")
    lea r13, [rcx - 6]          ; asset path len
    mov r14d, edx               ; src_off

    cmp dword [embed_count], EMBED_CAP
    jae .err_embed
    test r13, r13
    jz .err_embed
    cmp r13, 240
    jae .err_embed

    ; Resolve relative to input .waml file directory first
    lea rdi, [mod_path_tmp]
    mov rsi, [in_path_ptr]
    test rsi, rsi
    jz .try_raw
    xor rbx, rbx
.cp_dir:
    mov al, [rsi]
    test al, al
    jz .got_dir
    mov [rdi], al
    cmp al, '\'
    je .mk_sl
    cmp al, '/'
    je .mk_sl
    jmp .nx_dir
.mk_sl:
    lea rbx, [rdi + 1]
.nx_dir:
    inc rsi
    inc rdi
    jmp .cp_dir
.got_dir:
    test rbx, rbx
    jnz .have_dir
    lea rbx, [mod_path_tmp]
.have_dir:
    mov rdi, rbx
    mov rsi, r12
    mov rcx, r13
    rep movsb
    mov byte [rdi], 0

    invoke CreateFileA, mod_path_tmp, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0
    cmp rax, INVALID_HANDLE_VALUE
    jne .opened

.try_raw:
    lea rdi, [mod_path_tmp]
    mov rsi, r12
    mov rcx, r13
    rep movsb
    mov byte [rdi], 0
    invoke CreateFileA, mod_path_tmp, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0
    cmp rax, INVALID_HANDLE_VALUE
    jne .opened

.err_embed:
    call diag_reset_req
    mov dword [diag_req_sev], 1
    lea rax, [ec_E0403]
    mov [diag_req_code], rax
    lea rax, [em_bad_embed]
    mov [diag_req_msg], rax
    mov [diag_req_subj_ptr], r12
    mov [diag_req_subj_len], r13
    mov [diag_req_off], r14d
    lea eax, [r13d + 6]
    mov [diag_req_span], eax
    lea rax, [el_bad_embed]
    mov [diag_req_label], rax
    lea rax, [eh_bad_embed]
    mov [diag_req_help], rax
    call diag_emit
    mov rax, [off_s_empty]
    jmp .done

.opened:
    mov [rbp - 64], rax
    mov r15, [embed_buf_len]
    mov rbx, EMBED_BUF_CAP
    sub rbx, r15
    cmp rbx, 16
    jb .close_err

    mov rdi, [embed_buf]
    add rdi, r15
    mov qword [io_bytes], 0
    invoke ReadFile, qword [rbp - 64], rdi, ebx, io_bytes, 0
    invoke CloseHandle, qword [rbp - 64]

    mov rcx, [io_bytes]
    test rcx, rcx
    jz .err_embed
    cmp rcx, rbx
    jae .err_embed

    ; Register embedded asset entry
    mov eax, [embed_count]
    lea rdx, [embed_ptrs]
    mov [rdx + rax*8], rdi
    lea rdx, [embed_sizes]
    mov [rdx + rax*4], ecx
    add [embed_buf_len], rcx
    inc dword [embed_count]

    ; Format "embed:#<101+idx>" into [rbp-80] (IDs 101..116 -> 3 digits!)
    add eax, 101
    lea rdi, [rbp - 80]
    mov dword [rdi], 'embe'
    mov word [rdi + 4], 'd:'
    mov byte [rdi + 6], '#'
    ; Convert 3-digit integer eax (101..116) to ASCII
    xor edx, edx
    mov ecx, 100
    div ecx
    add al, '0'
    mov [rdi + 7], al
    mov eax, edx
    xor edx, edx
    mov ecx, 10
    div ecx
    add al, '0'
    mov [rdi + 8], al
    add dl, '0'
    mov [rdi + 9], dl
    mov byte [rdi + 10], 0

    mov rsi, rdi
    mov rcx, 10
    call rdata_add_cstr
    jmp .done

.close_err:
    invoke CloseHandle, qword [rbp - 64]
    jmp .err_embed

.done:
    lea rsp, [rbp - 56]
    pop r15
    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbx
    mov rsp, rbp
    pop rbp
    ret

; ----------------------------------------------------------------------------
; parse_ver_quad(rsi = ascii "A.B.C.D") -> sets ver_maj, ver_min, ver_pat, ver_bld
; ----------------------------------------------------------------------------
parse_ver_quad:
    push rbx
    push rsi
    mov word [ver_maj], 1
    mov word [ver_min], 0
    mov word [ver_pat], 0
    mov word [ver_bld], 0
    xor ecx, ecx                ; part index 0..3
    lea rbx, [ver_maj]
.part_lp:
    cmp ecx, 4
    jae .done
    xor eax, eax
    xor edx, edx                ; saw digit
.dig_lp:
    movzx r8d, byte [rsi]
    cmp r8b, '0'
    jb .end_part
    cmp r8b, '9'
    ja .end_part
    imul eax, eax, 10
    sub r8d, '0'
    add eax, r8d
    mov edx, 1
    inc rsi
    jmp .dig_lp
.end_part:
    test edx, edx
    jz .done
    mov word [rbx + rcx*2], ax
    inc ecx
    cmp byte [rsi], '.'
    jne .done
    inc rsi
    jmp .part_lp
.done:
    pop rsi
    pop rbx
    ret

; ----------------------------------------------------------------------------
; Helpers for building UTF-16LE VS_VERSION_INFO in ver_info_buf
; rdi = write ptr inside ver_info_buf
; ----------------------------------------------------------------------------
; ver_align4: pads rdi to 4-byte boundary relative to ver_info_buf
ver_align4:
    lea rax, [ver_info_buf]
    mov rcx, rdi
    sub rcx, rax
    test rcx, 3
    jz .ok
    mov word [rdi], 0
    add rdi, 2
.ok:
    ret

; ver_write_wstr(rsi = ascii zstr) -> writes UTF-16LE + NUL at rdi, returns eax = wchar count (incl NUL)
ver_write_wstr:
    xor eax, eax
.lp:
    movzx ecx, byte [rsi]
    mov word [rdi], cx
    add rdi, 2
    inc eax
    inc rsi
    test ecx, ecx
    jnz .lp
    ret

; ver_emit_str(rsi = key zstr, rdx = val zstr) -> emits a String child block inside StringTable
ver_emit_str:
    push rbx
    push r12
    call ver_align4
    mov rbx, rdi                ; block start
    mov word [rdi + 0], 0       ; wLength (patched at end)
    mov word [rdi + 2], 0       ; wValueLength (patched below)
    mov word [rdi + 4], 1       ; wType = 1 (text)
    add rdi, 6
    call ver_write_wstr         ; key
    call ver_align4
    mov rsi, rdx
    call ver_write_wstr         ; val -> eax = wchar count incl NUL
    mov word [rbx + 2], ax      ; wValueLength in WCHARs!
    mov rax, rdi
    sub rax, rbx
    mov word [rbx + 0], ax      ; wLength in bytes!
    pop r12
    pop rbx
    ret

; build_ver_info() -> writes full VS_VERSION_INFO into ver_info_buf, sets ver_info_len
build_ver_info:
    push rbx
    push rbp
    push rsi
    push rdi
    push r12
    push r13
    push r14

    lea rsi, [app_ver_buf]
    call parse_ver_quad

    ; Build "Copyright (C) <author>" in ver_copy_buf (empty if no author specified!)
    lea rdi, [ver_copy_buf]
    mov byte [rdi], 0
    cmp byte [app_author_buf], 0
    je .cp_done
    lea rsi, [vk_copy_pre]
.cp1:
    lodsb
    test al, al
    jz .cp2_start
    stosb
    jmp .cp1
.cp2_start:
    lea rsi, [app_author_buf]
.cp2:
    lodsb
    stosb
    test al, al
    jnz .cp2
.cp_done:

    ; Extract basename of out_path_ptr into ver_orig_buf
    mov rsi, [out_path_ptr]
    mov rbx, rsi
.bn_scan:
    mov al, [rsi]
    test al, al
    jz .bn_copy
    cmp al, '\'
    je .bn_sl
    cmp al, '/'
    je .bn_sl
    inc rsi
    jmp .bn_scan
.bn_sl:
    inc rsi
    mov rbx, rsi
    jmp .bn_scan
.bn_copy:
    lea rdi, [ver_orig_buf]
    mov rsi, rbx
.bn_cp:
    lodsb
    stosb
    test al, al
    jnz .bn_cp

    ; Start emitting VS_VERSION_INFO at ver_info_buf
    lea rdi, [ver_info_buf]
    mov r12, rdi                ; root start
    mov word [rdi + 0], 0       ; wLength
    mov word [rdi + 2], 52      ; wValueLength = sizeof(VS_FIXEDFILEINFO)
    mov word [rdi + 4], 0       ; wType = 0 (binary)
    add rdi, 6
    lea rsi, [vk_root]
    call ver_write_wstr
    call ver_align4

    ; VS_FIXEDFILEINFO (52 bytes)
    mov dword [rdi + 0], 0xFEEF04BD     ; dwSignature
    mov dword [rdi + 4], 0x00010000     ; dwStrucVersion
    movzx eax, word [ver_maj]
    shl eax, 16
    movzx ecx, word [ver_min]
    or eax, ecx
    mov dword [rdi + 8], eax            ; dwFileVersionMS
    mov dword [rdi + 16], eax           ; dwProductVersionMS
    movzx eax, word [ver_pat]
    shl eax, 16
    movzx ecx, word [ver_bld]
    or eax, ecx
    mov dword [rdi + 12], eax           ; dwFileVersionLS
    mov dword [rdi + 20], eax           ; dwProductVersionLS
    mov dword [rdi + 24], 0x0000003F    ; dwFileFlagsMask
    mov dword [rdi + 28], 0             ; dwFileFlags
    mov dword [rdi + 32], 0x00040004    ; dwFileOS = VOS_NT_WINDOWS32
    mov dword [rdi + 36], 1             ; dwFileType = VFT_APP
    mov dword [rdi + 40], 0             ; dwFileSubtype
    mov dword [rdi + 44], 0             ; dwFileDateMS
    mov dword [rdi + 48], 0             ; dwFileDateLS
    add rdi, 52

    ; Child 1: StringFileInfo
    call ver_align4
    mov r13, rdi                ; StringFileInfo start
    mov word [rdi + 0], 0
    mov word [rdi + 2], 0
    mov word [rdi + 4], 1
    add rdi, 6
    lea rsi, [vk_sfi]
    call ver_write_wstr
    call ver_align4

    ; StringTable "040904B0"
    mov r14, rdi                ; StringTable start
    mov word [rdi + 0], 0
    mov word [rdi + 2], 0
    mov word [rdi + 4], 1
    add rdi, 6
    lea rsi, [vk_lang]
    call ver_write_wstr
    call ver_align4

    lea rsi, [vk_company]
    lea rdx, [app_author_buf]
    call ver_emit_str

    lea rsi, [vk_desc]
    lea rdx, [app_desc_buf]
    call ver_emit_str

    lea rsi, [vk_fver]
    lea rdx, [app_ver_buf]
    call ver_emit_str

    lea rsi, [vk_iname]
    lea rdx, [app_name_buf]
    call ver_emit_str

    lea rsi, [vk_copy]
    lea rdx, [ver_copy_buf]
    call ver_emit_str

    lea rsi, [vk_orig]
    lea rdx, [ver_orig_buf]
    call ver_emit_str

    lea rsi, [vk_pname]
    lea rdx, [app_name_buf]
    call ver_emit_str

    lea rsi, [vk_pver]
    lea rdx, [app_ver_buf]
    call ver_emit_str

    ; Patch StringTable & StringFileInfo lengths
    mov rax, rdi
    sub rax, r14
    mov word [r14 + 0], ax
    mov rax, rdi
    sub rax, r13
    mov word [r13 + 0], ax

    ; Child 2: VarFileInfo -> Translation (0x0409, 0x04B0)
    call ver_align4
    mov r13, rdi                ; VarFileInfo start
    mov word [rdi + 0], 0
    mov word [rdi + 2], 0
    mov word [rdi + 4], 1
    add rdi, 6
    lea rsi, [vk_vfi]
    call ver_write_wstr
    call ver_align4

    mov r14, rdi                ; Var start
    mov word [rdi + 0], 0
    mov word [rdi + 2], 4       ; 4 bytes (2 words)
    mov word [rdi + 4], 0       ; binary
    add rdi, 6
    lea rsi, [vk_trans]
    call ver_write_wstr
    call ver_align4
    mov word [rdi + 0], 0x0409  ; en-US
    mov word [rdi + 2], 0x04B0  ; UTF-16 Unicode
    add rdi, 4

    mov rax, rdi
    sub rax, r14
    mov word [r14 + 0], ax
    mov rax, rdi
    sub rax, r13
    mov word [r13 + 0], ax

    ; Patch root VS_VERSION_INFO length
    mov rax, rdi
    sub rax, r12
    mov word [r12 + 0], ax
    mov [ver_info_len], eax

    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbp
    pop rbx
    ret

; ----------------------------------------------------------------------------
; build_manifest_xml() -> dynamically builds manifest_buf with app metadata
; ----------------------------------------------------------------------------
mf_append_zstr:
.lp:
    lodsb
    test al, al
    jz .done
    stosb
    jmp .lp
.done:
    ret

; Append XML-safe ASCII (replaces < > & " with safe chars for manifest identity/description)
mf_append_xml_safe:
.lp:
    lodsb
    test al, al
    jz .done
    cmp al, '<'
    je .sub_sp
    cmp al, '>'
    je .sub_sp
    cmp al, '&'
    je .sub_sp
    cmp al, '"'
    je .sub_sp
    stosb
    jmp .lp
.sub_sp:
    mov byte [rdi], ' '
    inc rdi
    jmp .lp
.done:
    ret

build_manifest_xml:
    push rsi
    push rdi
    lea rdi, [manifest_buf]
    lea rsi, [mf_p1]
    call mf_append_zstr
    lea rsi, [app_ver_buf]
    call mf_append_xml_safe
    lea rsi, [mf_p2]
    call mf_append_zstr
    lea rsi, [app_name_buf]
    call mf_append_xml_safe
    lea rsi, [mf_p3]
    call mf_append_zstr
    lea rsi, [app_desc_buf]
    call mf_append_xml_safe
    lea rsi, [mf_p4]
    call mf_append_zstr
    lea rsi, [mf_uac_invoker]
    cmp dword [uac_level], UAC_HIGHEST
    jne .mf_chk_adm
    lea rsi, [mf_uac_highest]
    jmp .mf_uac_put
.mf_chk_adm:
    cmp dword [uac_level], UAC_ADMIN
    jne .mf_uac_put
    lea rsi, [mf_uac_admin]
.mf_uac_put:
    call mf_append_zstr
    lea rsi, [mf_p5]
    call mf_append_zstr
    lea rax, [manifest_buf]
    sub rdi, rax
    mov [manifest_len], edi
    pop rdi
    pop rsi
    ret

; ----------------------------------------------------------------------------
; build_rsrc_section(rcx = rva_rsrc) -> builds complete 3-level .rsrc tree:
;   RT_ICON (3) [if ico_count > 0], RT_RCDATA (10) [if embed_count > 0],
;   RT_GROUP_ICON (14) [if ico_count > 0], RT_VERSION (16), RT_MANIFEST (24)
;   (Strictly ascending ID order as required by Windows resource loader!)
; ----------------------------------------------------------------------------
build_rsrc_section:
    push rbx
    push rbp
    push rsi
    push rdi
    push r12
    push r13
    push r14
    push r15

    mov r12, rcx                ; rva_rsrc
    call build_ver_info
    call build_manifest_xml

    ; Zero initial header space (8 KB covers up to 64 resource leaves)
    mov rdi, [rsrc_buf]
    xor eax, eax
    mov ecx, 8192 / 4
    rep stosd

    mov rbx, [rsrc_buf]
    ; Count top-level resource types: 2 (ver+manifest) + 2 if ico + 1 if embed
    mov r13d, 2
    cmp dword [ico_count], 0
    je .t_chk_emb
    add r13d, 2
.t_chk_emb:
    cmp dword [embed_count], 0
    je .t_cnt_ok
    inc r13d
.t_cnt_ok:
    mov word [rbx + 0x0E], r13w ; Dir1 NumberOfIdEntries
    mov r14d, 0x10              ; Dir1 entry write cursor
    mov r15d, r13d
    shl r15d, 3
    add r15d, 16                ; r15d = next free offset in rsrc_buf (after Dir1)

    ; Zero leaf tracking table (up to 64 leaves: entry_off[i], payload_ptr[i], payload_size[i])
    xor ebp, ebp                ; ebp = leaf_count

    ; --- Optional Type 3: RT_ICON (IDs 1..ico_count) ---
    cmp dword [ico_count], 0
    je .do_rcdata

    mov dword [rbx + r14 + 0], 3        ; RT_ICON
    mov eax, r15d
    or eax, 0x80000000
    mov dword [rbx + r14 + 4], eax
    add r14d, 8

    mov ecx, [ico_count]
    mov word [rbx + r15 + 0x0E], cx     ; Dir2(RT_ICON) NumberOfIdEntries
    lea r8d, [r15d + 16]                ; Dir2 entry cursor
    mov eax, ecx
    shl eax, 3
    add r15d, 16
    add r15d, eax                       ; after Dir2(RT_ICON)

    xor r9d, r9d                        ; i = 0..ico_count-1
.rt_ico_lp:
    cmp r9d, [ico_count]
    jae .do_rcdata
    lea eax, [r9d + 1]
    mov dword [rbx + r8 + 0], eax       ; ID = 1..ico_count
    mov eax, r15d
    or eax, 0x80000000
    mov dword [rbx + r8 + 4], eax       ; -> Dir3
    add r8d, 8

    ; Emit Dir3 (24 bytes) + DataEntry (16 bytes) at r15d
    mov word [rbx + r15 + 0x0E], 1
    mov dword [rbx + r15 + 0x10], 1033  ; en-US
    lea eax, [r15d + 24]
    mov dword [rbx + r15 + 0x14], eax   ; -> DataEntry

    ; Record leaf
    lea r10, [rsrc_leaf_doff]
    mov [r10 + rbp*4], eax
    lea r10, [ico_img_ptrs]
    mov rax, [r10 + r9*8]
    lea r10, [rsrc_leaf_ptr]
    mov [r10 + rbp*8], rax
    lea r10, [ico_img_sizes]
    mov eax, [r10 + r9*4]
    lea r10, [rsrc_leaf_sz]
    mov [r10 + rbp*4], eax
    inc ebp

    add r15d, 40
    inc r9d
    jmp .rt_ico_lp

    ; --- Optional Type 10: RT_RCDATA (embedded assets, IDs 101..100+embed_count) ---
.do_rcdata:
    cmp dword [embed_count], 0
    je .do_grp_ico

    mov dword [rbx + r14 + 0], 10       ; RT_RCDATA
    mov eax, r15d
    or eax, 0x80000000
    mov dword [rbx + r14 + 4], eax
    add r14d, 8

    mov ecx, [embed_count]
    mov word [rbx + r15 + 0x0E], cx     ; Dir2(RT_RCDATA) NumberOfIdEntries
    lea r8d, [r15d + 16]                ; Dir2 entry cursor
    mov eax, ecx
    shl eax, 3
    add r15d, 16
    add r15d, eax                       ; after Dir2(RT_RCDATA)

    xor r9d, r9d
.rt_emb_lp:
    cmp r9d, [embed_count]
    jae .do_grp_ico
    lea eax, [r9d + 101]                ; Resource ID = 101, 102, ...
    mov dword [rbx + r8 + 0], eax
    mov eax, r15d
    or eax, 0x80000000
    mov dword [rbx + r8 + 4], eax       ; -> Dir3
    add r8d, 8

    mov word [rbx + r15 + 0x0E], 1
    mov dword [rbx + r15 + 0x10], 1033  ; en-US
    lea eax, [r15d + 24]
    mov dword [rbx + r15 + 0x14], eax   ; -> DataEntry

    lea r10, [rsrc_leaf_doff]
    mov [r10 + rbp*4], eax
    lea r10, [embed_ptrs]
    mov rax, [r10 + r9*8]
    lea r10, [rsrc_leaf_ptr]
    mov [r10 + rbp*8], rax
    lea r10, [embed_sizes]
    mov eax, [r10 + r9*4]
    lea r10, [rsrc_leaf_sz]
    mov [r10 + rbp*4], eax
    inc ebp

    add r15d, 40
    inc r9d
    jmp .rt_emb_lp

    ; --- Optional Type 14: RT_GROUP_ICON (ID 1) ---
.do_grp_ico:
    cmp dword [ico_count], 0
    je .do_ver
    mov dword [rbx + r14 + 0], 14       ; RT_GROUP_ICON
    mov eax, r15d
    or eax, 0x80000000
    mov dword [rbx + r14 + 4], eax
    add r14d, 8

    ; Dir2 (24B) + Dir3 (24B) + DataEntry (16B) = 64B
    mov word [rbx + r15 + 0x0E], 1
    mov dword [rbx + r15 + 0x10], 1     ; ID = 1
    lea eax, [r15d + 24]
    or eax, 0x80000000
    mov dword [rbx + r15 + 0x14], eax
    mov word [rbx + r15 + 24 + 0x0E], 1
    mov dword [rbx + r15 + 24 + 0x10], 1033
    lea eax, [r15d + 48]
    mov dword [rbx + r15 + 24 + 0x14], eax

    lea r10, [rsrc_leaf_doff]
    mov [r10 + rbp*4], eax
    lea rax, [grp_icon_buf]
    lea r10, [rsrc_leaf_ptr]
    mov [r10 + rbp*8], rax
    mov eax, [grp_icon_len]
    lea r10, [rsrc_leaf_sz]
    mov [r10 + rbp*4], eax
    inc ebp
    add r15d, 64

    ; --- Type 16: RT_VERSION (ID 1) ---
.do_ver:
    mov dword [rbx + r14 + 0], 16       ; RT_VERSION
    mov eax, r15d
    or eax, 0x80000000
    mov dword [rbx + r14 + 4], eax
    add r14d, 8

    mov word [rbx + r15 + 0x0E], 1
    mov dword [rbx + r15 + 0x10], 1
    lea eax, [r15d + 24]
    or eax, 0x80000000
    mov dword [rbx + r15 + 0x14], eax
    mov word [rbx + r15 + 24 + 0x0E], 1
    mov dword [rbx + r15 + 24 + 0x10], 1033
    lea eax, [r15d + 48]
    mov dword [rbx + r15 + 24 + 0x14], eax

    lea r10, [rsrc_leaf_doff]
    mov [r10 + rbp*4], eax
    lea rax, [ver_info_buf]
    lea r10, [rsrc_leaf_ptr]
    mov [r10 + rbp*8], rax
    mov eax, [ver_info_len]
    lea r10, [rsrc_leaf_sz]
    mov [r10 + rbp*4], eax
    inc ebp
    add r15d, 64

    ; --- Type 24: RT_MANIFEST (ID 1) ---
    mov dword [rbx + r14 + 0], 24       ; RT_MANIFEST
    mov eax, r15d
    or eax, 0x80000000
    mov dword [rbx + r14 + 4], eax
    add r14d, 8

    mov word [rbx + r15 + 0x0E], 1
    mov dword [rbx + r15 + 0x10], 1
    lea eax, [r15d + 24]
    or eax, 0x80000000
    mov dword [rbx + r15 + 0x14], eax
    mov word [rbx + r15 + 24 + 0x0E], 1
    mov dword [rbx + r15 + 24 + 0x10], 1033
    lea eax, [r15d + 48]
    mov dword [rbx + r15 + 24 + 0x14], eax

    lea r10, [rsrc_leaf_doff]
    mov [r10 + rbp*4], eax
    lea rax, [manifest_buf]
    lea r10, [rsrc_leaf_ptr]
    mov [r10 + rbp*8], rax
    mov eax, [manifest_len]
    lea r10, [rsrc_leaf_sz]
    mov [r10 + rbp*4], eax
    inc ebp
    add r15d, 64

    ; --- Append all leaf payloads 4-byte aligned & patch DataEntries ---
    xor r9d, r9d
.copy_leaves:
    cmp r9d, ebp
    jae .leaves_done
    ; align r15d to 4
    add r15d, 3
    and r15d, -4
    lea r10, [rsrc_leaf_doff]
    mov r8d, [r10 + r9*4]               ; DataEntry offset
    lea r10, [rsrc_leaf_sz]
    mov ecx, [r10 + r9*4]               ; payload size
    ; Check RSRC_CAP
    mov eax, r15d
    add eax, ecx
    cmp eax, RSRC_CAP
    jae .leaves_done
    ; Fill DataEntry
    lea eax, [r12d + r15d]              ; RVA = rva_rsrc + payload_off
    mov dword [rbx + r8 + 0], eax
    mov dword [rbx + r8 + 4], ecx
    mov dword [rbx + r8 + 8], 0
    mov dword [rbx + r8 + 12], 0
    ; Copy payload
    lea rdi, [rbx + r15]
    lea r10, [rsrc_leaf_ptr]
    mov rsi, [r10 + r9*8]
    push rcx
    rep movsb
    pop rcx
    add r15d, ecx
    inc r9d
    jmp .copy_leaves

.leaves_done:
    mov [rsrc_len], r15
    pop r15
    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbp
    pop rbx
    ret

; ----------------------------------------------------------------------------
; compute_unix_timestamp() -> eax = current Unix epoch seconds
; ----------------------------------------------------------------------------
compute_unix_timestamp:
    push rbp
    mov rbp, rsp
    sub rsp, 0x30
    lea rcx, [rbp - 8]
    call [GetSystemTimeAsFileTime]
    mov rax, [rbp - 8]
    mov rcx, 116444736000000000         ; FILETIME offset from 1601 to 1970
    sub rax, rcx
    xor rdx, rdx
    mov rcx, 10000000                   ; 100-ns ticks per second
    div rcx
    mov rsp, rbp
    pop rbp
    ret

; ----------------------------------------------------------------------------
; compute_pe_checksum(rsi = pe_buf, rcx = pe_total_size) -> eax = PE32+ CheckSum
; Standard Windows MapFileAndCheckSum / RFC 1071 carry-folded 16-bit sum + size
; ----------------------------------------------------------------------------
compute_pe_checksum:
    push rbx
    push rsi
    push rcx
    mov dword [rsi + 0xD8], 0           ; ensure CheckSum field is 0 while summing
    xor eax, eax
    mov rbx, rcx
    shr rcx, 1                          ; count of 16-bit words
.lp:
    test rcx, rcx
    jz .fold
    movzx edx, word [rsi]
    add eax, edx
    mov edx, eax
    shr edx, 16
    and eax, 0xFFFF
    add eax, edx
    add rsi, 2
    dec rcx
    jmp .lp
.fold:
    mov edx, eax
    shr edx, 16
    and eax, 0xFFFF
    add eax, edx
    add eax, ebx                        ; + FileSize
    pop rcx
    pop rsi
    pop rbx
    ret

; ----------------------------------------------------------------------------
; build_pe64() : builds imports, patches all fixups, writes production PE64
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

    ; Reserve IAT + ILT + IDT in .rdata
    mov [pe_iat_off], rax
    add rax, PE_IAT_QWORDS * 8
    mov [pe_ilt_off], rax
    add rax, PE_IAT_QWORDS * 8
    mov [pe_idt_off], rax
    add rax, (PE_DLL_COUNT + 1) * 20
    mov rdi, [rdata_buf]
    add rdi, [pe_iat_off]
    mov rcx, rax
    sub rcx, [pe_iat_off]
    push rax
    xor al, al
    rep stosb
    pop rax
    mov [rdata_len], rax

    ; Walk pe_import_spec
    lea rsi, [pe_import_spec]
    xor r12d, r12d
    xor r13d, r13d
    mov r14, [pe_iat_off]
    mov r15, [pe_ilt_off]

.dll_loop:
    cmp byte [rsi], 0
    je .dlls_done
    lea rbx, [pe_dll_iat_off]
    mov [rbx + r12*8], r14
    lea rbx, [pe_dll_ilt_off]
    mov [rbx + r12*8], r15

    call rdata_add_zstr
    lea rbx, [pe_dll_name_off]
    mov [rbx + r12*8], rax
.skip_dll_name:
    lodsb
    test al, al
    jnz .skip_dll_name

    mov ecx, dword [rsi]
    add rsi, 4
    lea rbx, [pe_dll_count]
    mov [rbx + r12*4], ecx

.api_loop:
    test ecx, ecx
    jz .dll_next
    push rcx

    lea rbx, [imp_iat_rdata_off]
    mov [rbx + r13*8], r14
    lea rbx, [imp_ilt_rdata_off]
    mov [rbx + r13*8], r15

    mov rax, [rdata_len]
    inc rax
    and rax, -2
    mov [rdata_len], rax

    lea rbx, [imp_hname_rdata_off]
    mov [rbx + r13*8], rax

    mov rdi, [rdata_buf]
    add rdi, rax
    mov word [rdi], 0
    add qword [rdata_len], 2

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
    add r14, 8
    add r15, 8
    inc r12d
    jmp .dll_loop

.dlls_done:
    ; 2. Compute Section RVAs & Raw Offsets (5 sections: .text, .rdata, .data, .rsrc, .reloc)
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

    ; .reloc (12-byte valid empty base-relocation block for ASLR / HIGH_ENTROPY_VA)
    mov rax, [pe_rva_rsrc]
    add rax, [pe_vsz_rsrc]
    mov rcx, PE_SECT_ALIGN
    call align_up
    mov [pe_rva_reloc], rax
    mov qword [pe_vsz_reloc], 12
    mov qword [pe_rsz_reloc], PE_FILE_ALIGN
    mov rax, [pe_raw_rsrc]
    add rax, [pe_rsz_rsrc]
    mov [pe_raw_reloc], rax

    ; SizeOfImage and total file size
    mov rax, [pe_rva_reloc]
    add rax, [pe_vsz_reloc]
    mov rcx, PE_SECT_ALIGN
    call align_up
    mov [pe_size_of_image], rax

    mov rax, [pe_raw_reloc]
    add rax, [pe_rsz_reloc]
    mov [pe_total_size], rax

    ; 3. Populate IDT and IAT/ILT entries
    mov rdi, [rdata_buf]
    add rdi, [pe_idt_off]
    xor r12d, r12d
.fill_idt:
    cmp r12d, PE_DLL_COUNT
    jae .idt_done
    lea rbx, [pe_dll_ilt_off]
    mov rax, [rbx + r12*8]
    add rax, [pe_rva_rdata]
    mov dword [rdi + 0], eax
    mov dword [rdi + 4], 0
    mov dword [rdi + 8], 0
    lea rbx, [pe_dll_name_off]
    mov rax, [rbx + r12*8]
    add rax, [pe_rva_rdata]
    mov dword [rdi + 12], eax
    lea rbx, [pe_dll_iat_off]
    mov rax, [rbx + r12*8]
    add rax, [pe_rva_rdata]
    mov dword [rdi + 16], eax
    add rdi, 20
    inc r12d
    jmp .fill_idt
.idt_done:

    xor r13d, r13d
.fill_thunks:
    cmp r13d, IMP_COUNT
    jae .thunks_done
    lea rbx, [imp_hname_rdata_off]
    mov rax, [rbx + r13*8]
    add rax, [pe_rva_rdata]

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

    ; 4. Patch all RIP-relative code fixups in text_buf
    xor r12, r12
.fixup_loop:
    cmp r12, [fixup_count]
    jae .fixups_done
    imul rsi, r12, FIX_SIZE
    add rsi, [fixup_buf]
    mov eax, [rsi + FIX.kind]
    mov edx, [rsi + FIX.patch_off]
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

    mov rdi, [pe_buf]
    mov rcx, rax
    xor al, al
    rep stosb

    ; Real Unix timestamp
    call compute_unix_timestamp
    mov r12d, eax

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
    mov word  [rdi + 0x86], 5           ; NumberOfSections = 5 (.text, .rdata, .data, .rsrc, .reloc)
    mov dword [rdi + 0x88], r12d        ; TimeDateStamp (real build UTC timestamp)
    mov dword [rdi + 0x8C], 0
    mov dword [rdi + 0x90], 0
    mov word  [rdi + 0x94], 0xF0        ; SizeOfOptionalHeader = 240
    mov word  [rdi + 0x96], 0x0022      ; EXECUTABLE | LARGE_ADDRESS_AWARE

    ; --- Optional Header (PE32+) at 0x98 ---
    mov word  [rdi + 0x98], 0x020B      ; Magic = PE32+
    mov byte  [rdi + 0x9A], 3           ; MajorLinkerVersion (waml 3.0)
    mov byte  [rdi + 0x9B], 0           ; MinorLinkerVersion
    mov eax, dword [pe_rsz_text]
    mov dword [rdi + 0x9C], eax         ; SizeOfCode
    mov eax, dword [pe_rsz_rdata]
    add eax, dword [pe_rsz_data]
    add eax, dword [pe_rsz_rsrc]
    add eax, dword [pe_rsz_reloc]
    mov dword [rdi + 0xA0], eax         ; SizeOfInitializedData
    mov dword [rdi + 0xA4], 0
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
    mov word  [rdi + 0xC0], 6           ; MajorOperatingSystemVersion (6.0+)
    mov word  [rdi + 0xC2], 0
    mov ax, word [ver_maj]
    mov word  [rdi + 0xC4], ax          ; MajorImageVersion
    mov ax, word [ver_min]
    mov word  [rdi + 0xC6], ax          ; MinorImageVersion
    mov word  [rdi + 0xC8], 6           ; MajorSubsystemVersion (6.0+)
    mov word  [rdi + 0xCA], 0
    mov dword [rdi + 0xCC], 0
    mov eax, dword [pe_size_of_image]
    mov dword [rdi + 0xD0], eax         ; SizeOfImage
    mov dword [rdi + 0xD4], PE_HEADER_SIZE
    mov dword [rdi + 0xD8], 0           ; CheckSum (computed after payloads!)
    mov ax, word [pe_subsystem]
    mov word  [rdi + 0xDC], ax          ; Subsystem (2=GUI, 3=CLI)
    mov word  [rdi + 0xDE], 0x8160      ; HIGH_ENTROPY_VA | DYNAMIC_BASE | NX_COMPAT | TERMINAL_SERVER_AWARE
    mov qword [rdi + 0xE0], 0x100000    ; SizeOfStackReserve (1 MB)
    mov qword [rdi + 0xE8], 0x10000     ; SizeOfStackCommit (64 KB)
    mov qword [rdi + 0xF0], 0x100000    ; SizeOfHeapReserve (1 MB)
    mov qword [rdi + 0xF8], 0x1000      ; SizeOfHeapCommit (4 KB)
    mov dword [rdi + 0x100], 0
    mov dword [rdi + 0x104], 16         ; NumberOfRvaAndSizes

    ; Data Directories at 0x108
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

    ; [5] Base Relocation Table at 0x130
    mov eax, dword [pe_rva_reloc]
    mov dword [rdi + 0x130], eax
    mov eax, dword [pe_vsz_reloc]
    mov dword [rdi + 0x134], eax

    ; [12] IAT at 0x168
    mov rax, [pe_rva_rdata]
    add rax, [pe_iat_off]
    mov dword [rdi + 0x168], eax
    mov dword [rdi + 0x16C], PE_IAT_QWORDS * 8

    ; --- Section Headers at 0x188 (40 bytes each, 5 sections -> ends at 0x250 < 0x400) ---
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

    ; Section 1: .rdata at 0x1B0 (strictly READ-ONLY!)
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
    mov dword [rdi + 0x1B0 + 36], 0x40000040 ; INITIALIZED_DATA | READ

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

    ; Section 4: .reloc at 0x228
    mov dword [rdi + 0x228], '.rel'
    mov word  [rdi + 0x22C], 'oc'
    mov eax, dword [pe_vsz_reloc]
    mov dword [rdi + 0x228 + 8], eax
    mov eax, dword [pe_rva_reloc]
    mov dword [rdi + 0x228 + 12], eax
    mov eax, dword [pe_rsz_reloc]
    mov dword [rdi + 0x228 + 16], eax
    mov eax, dword [pe_raw_reloc]
    mov dword [rdi + 0x228 + 20], eax
    mov dword [rdi + 0x228 + 36], 0x42000040 ; INITIALIZED_DATA | DISCARDABLE | READ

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

    mov rdi, [pe_buf]
    add rdi, [pe_raw_rsrc]
    mov rsi, [rsrc_buf]
    mov rcx, [rsrc_len]
    rep movsb

    ; Write 12-byte empty base-relocation block into .reloc (VirtualAddress=0x1000, Size=12, 2x IMAGE_REL_BASED_ABSOLUTE padding)
    mov rdi, [pe_buf]
    add rdi, [pe_raw_reloc]
    mov dword [rdi + 0], 0x1000
    mov dword [rdi + 4], 12
    mov dword [rdi + 8], 0

    ; 6. Compute and write production PE32+ CheckSum at +0xD8!
    mov rsi, [pe_buf]
    mov rcx, [pe_total_size]
    call compute_pe_checksum
    mov rdi, [pe_buf]
    mov dword [rdi + 0xD8], eax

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
