# Runtime, Memory Management, Concurrency, and Crash Reporting

Waml ships no garbage collector and no external runtime DLL. Instead, it combines four deterministic memory and concurrency mechanisms directly in generated x86-64 code: per-thread bump-pointer arenas, compile-time scope-exit drops, process-heap long-lived containers, and UI-thread actor marshaling.

![Waml Memory and Concurrency Architecture](assets/runtime-memory-model.png)

## 1. Hybrid Memory Architecture

| Storage Tier | Backing Allocator | Lifetime | Used For |
|---|---|---|---|
| Thread-local 64 KB Hanson arena | `TlsAlloc` + 64 KB `HeapAlloc` slabs (`src/arena_runtime.inc`) | Transient (reset per daemon tick, worker exit, or `arena.reset()`) | String transforms (`trim`, `toUpperCase`, `slice`, `replace`), `json.stringify()`, escaped local string returns |
| Perceus-managed local/global `string` | `G_HEAP` via `RT_STR_DUP` / `RT_STR_FREE` | Variable scope / reassignment | `let`/`state` string variables, struct string fields, array string elements, map keys & string values |
| Dynamic collections & structs | `G_HEAP` (`HeapAlloc` / `HeapFree`) | Explicit or process lifetime | `array`/`T[]`, resizing FNV-1a `map`, `new Struct(...)`, `mem.alloc(n)` |
| UTF-16LE Win32 bridge buffers | 4x 8 KB static ring in `.data` (`G_WIDE_BASE`), dynamic `HeapAlloc` spillover for `> 4095` UTF-16 units | Single Win32 API call (`RT_WIDE_FREE_IF_HEAP`) | All `*W` Win32 APIs (`SetWindowTextW`, `GetWindowTextW`, `CreateFileW`, `DrawTextW`) |

### Hoard/TLS Per-Thread Hanson Arenas (`src/arena_runtime.inc`)

- At startup (`RT_INIT_RUNTIME`), the main thread allocates one OS TLS slot (`TlsAlloc`) stored in `G_ARENA_TLS_IDX`.
- Each thread lazily allocates a 32-byte `ARENA_CTX` struct (`head`, `cur`, `resets`, `reserved`) and chains 64 KB bump-pointer slabs (`[0]=next`, `[8]=used`, `[16]=cap`, `[24..]=payload`), 8-byte aligned.
- Multiple concurrent `task.spawn` / `task.run` worker threads allocate from completely independent TLS arenas with zero cross-thread locks or false sharing.
- Expose metrics and manual rewind via `arena.reset()`, `arena.used()`, `arena.slabs()`, and `arena.resets()`.

### Perceus Scope-Exit Local Drops and Escape Promotion

- Whenever a string variable is reassigned, `emit_store_sym` duplicates the incoming string (`RT_STR_DUP`), stores it, and frees the previous heap copy (`RT_STR_FREE`), tracking live variable allocations in `G_STR_LIVE` (`mem.liveStrings()`).
- Before every `return` and function/handler epilogue, `emit_drop_locals` frees every non-parameter local `string` variable in `cur_scope`.
- If a function returns a local `string` (`return localStr;`), `emit_drop_locals` detects the pointer alias, copies the string into the current thread's Hanson arena first, and then frees the local heap slot.
- When a background worker thread exits (`RT_TASK_TRAMPOLINE` in `src/task_runtime.inc`), `RT_ARENA_THREAD_CLEANUP(ret_val)` scans the worker's TLS slab chain (Tofte & Talpin 1997): if the worker's return value points inside any worker slab, it promotes that string to `G_HEAP` via `RT_STR_DUP` **before** freeing all worker slabs, eliminating cross-thread use-after-free bugs in `task.joinStr(h)` and `task.run(workFn, doneFn)`.

### Manual Memory and Collection Cleanup (`mem.*`)

```js
let p: ptr = mem.alloc(64);
defer mem.free(p);
mem.write64(p, 0, 0x12345678);
let v: int = mem.read64(p, 0);

// Explicit collection teardown for long-running loops or daemons
mem.freeArr(items);
mem.freeMap(cache);
let liveVars: int = mem.liveStrings();
let liveBlocks: int = mem.allocs();
```

---

## 2. O(1) FNV-1a Resizing Hash Map (`src/map_runtime.inc`)

Waml `map` values use an open-addressed hash table instead of linear search:
- Hash function: 64-bit FNV-1a (`offset = 0xcbf29ce484222325`, `prime = 0x100000001b3`).
- Initial capacity: 32 buckets (1024 bytes), doubling (`RT_MAP_GROW`) whenever `(count + tombstones) * 10 >= capacity * 7` (70% load factor).
- Bucket layout (32 bytes): `[0]=key_ptr`, `[8]=val64`, `[16]=hash`, `[24]=val_tag` (`1=int`, `2=str`, `4=bool`, `5=array`, `6=map`, `7=null`, `8=float`, `9=struct`), `[28]=state` (`0=empty`, `1=occupied`, `2=tombstone`).
- Ownership: Keys and string values (`tag == 2`) are heap-copied on `map.set`; overwriting or deleting a key frees the replaced heap string immediately.

---

## 3. Native Worker Threads and Win32 Actor UI Marshaling (`src/task_runtime.inc`)

Win32 `HWND` handles have thread affinity and must only be mutated from the thread that created them. Waml enforces actor-style isolation:

### GUI Background Tasks (`task.run`)

```js
function fetchWork(): int {
    task.sleep(100);
    return 42;
}

function onDone(result: int) {
    // Runs safely on the main Win32 UI thread!
    statusLbl.text = "Finished: " + String(result);
}

task.run(fetchWork, onDone);
```

1. `task.run(workFn, doneFn)` spawns a native Win32 OS thread (`CreateThread`) and atomically increments `G_TASK_ACTIVE`.
2. The worker executes `workFn()` inside its own Hoard/TLS Hanson arena, promotes any escaping string return value, tears down its worker slabs, and posts `PostMessageW(G_HWND, WM_APP + 1, taskPtr, 0)` to the main window.
3. `RT_WNDPROC` receives `WM_APP + 1` on the UI thread, invokes `doneFn(result)` safely against Win32 controls, frees the task descriptor, and decrements `G_TASK_ACTIVE`.

### Joinable Parallel Workers (`task.spawn` / `task.join` / `task.joinStr`)

```js
let h1: int = task.spawn(workerA);
let h2: int = task.spawn(workerB);
let resA: string = task.joinStr(h1);
let resB: int = task.join(h2);
```

---

## 4. ASLR-Safe PC-to-Line Crash Stack Traces (`src/runtime.inc`)

At startup, every generated binary registers `RT_CRASH_HANDLER` via `AddVectoredExceptionHandler(1, RT_CRASH_HANDLER)`:
- Non-fatal Windows/debugger notifications (`ExceptionCode < 0xC0000000`) return `EXCEPTION_CONTINUE_SEARCH` (`0`).
- Fatal hardware faults (`0xC0000005` Access Violation, `0xC0000094` integer divide-by-zero, etc.) unwind back to the faulting `.waml` line without PDB files or `dbghelp.dll`:
  1. Computes the ASLR-relocated `.text` base via a RIP-relative `FIX_TEXT` reference (`offset 0`).
  2. Checks `CONTEXT.Rip` (`[ContextRecord + 0xF8]`). If inside user `.text`, maps it directly.
  3. If the fault occurred inside a runtime helper (such as `RT_MEM_READ64`), inspects the leaf return address at `[CONTEXT.Rsp]` (`+0x98`) and walks up to 4 `[CONTEXT.Rbp + 8]` (`+0xA0`) stack frames until a user `.text` return address is found.
  4. Scans the compact 8-byte-per-entry `(text_off, line)` table in `.rdata` (`off_linetab`) for the exact 1-based line number.
  5. Reports `waml crash: exception 0xC0000005 at tier2_crash_test.waml:6` to stdout (CLI) or a native `MB_ICONERROR` dialog (GUI), then calls `ExitProcess(ExceptionCode)`.

See [examples/arena_mem_test.waml](../examples/arena_mem_test.waml), [examples/os_tls_test.waml](../examples/os_tls_test.waml), [examples/task_layout_test.waml](../examples/task_layout_test.waml), and [examples/tier2_crash_test.waml](../examples/tier2_crash_test.waml).
