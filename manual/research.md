# Research Bibliography and Engineering Mapping

Waml's compiler passes, runtime data structures, diagnostic format, UI controls, standard library, and system APIs are grounded in 42 peer-reviewed papers and foundational systems texts. Each section below maps the published research directly to the engineering problem it solved and the file in `src/` where it is implemented.

---

## 1. Compiler Diagnostics, Readability, and IDE Tooling

| # | Citation | Engineering Application in Waml | Source File |
|---|---|---|---|
| 1 | Barik, Ford, Murphy-Hill, and Parnin (2018). *"How Should Compilers Explain Problems to Developers?"* ESEC/FSE 2018. | Structures error output around Toulmin components: concise claim, exact source evidence, optional warrant (`= note:`), and concrete fix (`= help:`). | `src/diag.inc` |
| 2 | Barik et al. (2017). *"Do Developers Read Compiler Error Messages?"* ICSE 2017. | Visual hierarchy using ANSI color separation and short context windows so developers locate the fault immediately. | `src/diag.inc` |
| 3 | Becker et al. (2019). *"Compiler Error Messages Considered Unhelpful."* ITiCSE-WGR 2019. | Plain-language titles replacing raw parser state jargon (for example, `cannot assign 'null' to non-nullable type`). | `src/diag.inc` |
| 4 | Traver (2010). *"On Compiler Error Messages: What They Say and What They Mean."* Advances in HCI (`10.1155/2010/602570`). | Pairs symptom locations with root-cause declarations (such as first `id` or `const` declaration line). | `src/diag.inc` |
| 5 | Marceau, Fisler, and Krishnamurthi (2011). *"Measuring the Effectiveness of Error Messages Designed for Novice Programmers."* SIGCSE 2011. | Construct-aligned caret spans (`^^^^^^`) anchored to exact token byte offsets rather than line starts. | `src/lexer.inc`, `src/diag.inc` |
| 6 | Levenshtein (1966). *"Binary Codes Capable of Correcting Deletions, Insertions, and Reversals."* *Soviet Physics Doklady*, 10(8), 707–710. | Case-insensitive Wagner-Fischer dynamic programming engine written in x86-64 for typo suggestions. | `src/diag.inc` (`levenshtein_dist`) |
| 24 | Denny, Becker, Prather et al. (2021). *"On Designing Programming Error Messages for Novices: Readability and its Constituent Factors"* (CHI 2021); Prather et al. (ICER 2017); Kohn (SIGCSE 2019), *"The Error Behind The Message"*. | Eliminated repetitive multi-line boilerplate, added length-scaled edit-distance thresholds (`sugg_init`), and scoped field suggestions exclusively to the target `struct`. | `src/diag.inc` (`sugg_init`, `suggest_struct_field`) |
| 27 | Erdweg et al. (2013). *"The State of the Art in Language Workbenches."* SLE 2013. | Single-source compiler frontend (`waml --check --json`) serving diagnostics, 17-bit control masks, structs, inferred symbols, and module exports directly to `vscode-waml`. | `src/diag.inc` (`dump_json_report`), `vscode-waml/` |

---

## 2. Compiler Optimization and Code Compaction

| # | Citation | Engineering Application in Waml | Source File |
|---|---|---|---|
| 10 | McKeeman (1965). *"Peephole Optimization."* *Communications of the ACM*, 8(7), 443–444. | Tracks the latest local stack store (`peep_rbp_*`) to elide redundant reloads, forward registers (`mov reg, reg`), and skip self-moves. | `src/codegen.inc` |
| 11 | Debray, Evans, Muth, and De Sutter (2000). *"Compiler Techniques for Code Compaction."* *ACM TOPLAS*, 22(2), 378–415. | Per-binary runtime tree-shaking via `rt_used[RT_MAX]`, emitting optional subsystems (`db`, `http`, `json`, `gfx`, `float`, `task`, `arena`, `os`, `dialog`, `daemon`, `uac`) only when referenced. | `src/runtime.inc` |
| 28 | Muchnick (1997). *Advanced Compiler Design and Implementation.* Morgan Kaufmann. | Compile-time integer constant folding (`+`, `-`, `*`, `/`, `%`, unary `-`, `!`), algebraic identity elimination (`x+0`, `x-0`, `x*1`, `x*0`), power-of-two `shl` strength reduction, and spill-free immediate ALU lowering. | `src/parser.inc` |

---

## 3. Type Systems, DSL Schemas, Floating Point, and Resource Safety

| # | Citation | Engineering Application in Waml | Source File |
|---|---|---|---|
| 21 | Goldberg (1991). *"What Every Computer Scientist Should Know About Floating-Point Arithmetic."* *ACM Computing Surveys*, 23(1), 5–48. | Native x86-64 SSE2 binary64 `float` arithmetic, `ucomisd` comparisons, `int`-to-`float` widening, and range-reduced `Math.*` kernels. | `src/float_runtime.inc`, `src/parser.inc` |
| 22 | Cardelli (1997). *"Type Systems"* (*Handbook of CS & E*); Pierce (2002), *Types and Programming Languages* (MIT Press). | Compile-time nominal `struct` records lowered to O(1) `[reg + offset]` loads/stores, typed `T[]` / `Task[]` arrays, and non-null `T?` enforcement (`E0315`, `E0316`). | `src/struct_canvas_parser.inc`, `src/parser.inc` |
| 23 | Visser (2008 / 2009). *"WebDSL: A Case Study in Domain-Specific Language Engineering"* (GTTSE 2008) & *"Separation of Concerns and Linguistic Integration in the WebDSL Web Programming Language"* (*IEEE Software*, 2009). | Cross-layer DSL validation via a 32-bit per-control attribute capability table (`E0207`) and matching script-side member validation (`E0306`) coupled 1-to-1 with backend lowering across all 35 Win32 controls. | `src/html_parser.inc`, `src/parser.inc` |
| 26 | Weimer and Necula (2004). *"Finding and Preventing Run-Time Error Handling Mistakes."* OOPSLA 2004. | Lexical LIFO `defer` compensation statements emitted before every early `return` and function/handler exit while preserving the pre-defer return value. | `src/parser.inc` |

---

## 4. Memory Management, Hash Tables, and Concurrency

| # | Citation | Engineering Application in Waml | Source File |
|---|---|---|---|
| 12 | Celis, Larson, and Munro (1985). *"Robin Hood Hashing."* FOCS 1985. | Motivated replacing the original fixed 64-slot linear-scan map with an O(1) open-addressed FNV-1a hash map featuring tombstone deletion and 2x auto-resizing at 70% load. | `src/map_runtime.inc` |
| 16 | Ousterhout (1996). *"Why Threads Are a Bad Idea (for Most Purposes)"* (USENIX ATC 1996); Agha (1986), *Actors* (MIT Press). | Isolates Win32 UI thread affinity from blocking worker threads by executing `task.run` work off-thread and marshaling completion callbacks to `RT_WNDPROC` via `PostMessageW(WM_APP + 1)`. | `src/task_runtime.inc` |
| 18 | Hanson (1990). *"Fast Allocation and Deallocation of Memory Based on Object Lifetimes"* (*SPE*, 20(1), 5–12); Reinking, Xie, de Moura, and Leijen (2021), *"Perceus: Garbage Free Reference Counting with Reuse"* (PLDI 2021). | 64 KB bump-pointer slab arenas for transient strings (reset per daemon tick or worker exit) combined with deterministic compile-time scope-exit drops for non-escaping local `string` bindings. | `src/arena_runtime.inc`, `src/parser.inc` |
| 19 | Berger, McKinley, Blumofe, and Wilson (2000). *"Hoard: A Scalable Memory Allocator for Multithreaded Applications."* ASPLOS 2000. | Thread-local TLS Hanson arenas (`TlsAlloc`/`TlsGetValue`) eliminating cross-thread allocation races and false sharing among concurrent `task.spawn` workers. | `src/arena_runtime.inc` |
| 25 | Tofte and Talpin (1997). *"Region-Based Memory Management."* *Information and Computation*, 132(2), 109–176. | Region escape analysis at worker teardown: `RT_ARENA_THREAD_CLEANUP` promotes any escaping worker-slab string return value to `G_HEAP` before freeing the worker's TLS slabs. | `src/arena_runtime.inc`, `src/task_runtime.inc` |

---

## 5. GUI Toolkits, Reactive State, Layout, and 2D Graphics

| # | Citation | Engineering Application in Waml | Source File |
|---|---|---|---|
| 13 | Harel (1987). *"Statecharts: A Visual Formalism for Complex Systems."* *Science of Computer Programming*, 8(3), 231–274. | Deterministic teardown ordering (`KillTimer` for all active `<timer>` handles before `onunload` and `PostQuitMessage`) and strict `onstart -> ontick -> onstop` transitions for `<daemon>`/`<service>`. | `src/runtime.inc` |
| 14 | Myers (1991). *"Separating Application Code from Toolkits: Eliminating the Spaghetti of Callbacks."* UIST 1991. | Declarative `<item shortcut="Ctrl+S">` bindings unified with menu commands through native Win32 accelerator tables (`CreateAcceleratorTableW` / `TranslateAcceleratorW`). | `src/html_parser.inc`, `src/runtime.inc` |
| 17 | Badros, Borning, and Stuckey (2001). *"The Cassowary Linear Arithmetic Constraint Solving Algorithm."* *ACM TOCHI*, 8(4), 267–306. | Declarative `anchor` and `flex` responsive child geometry applied atomically on `WM_SIZE` via `BeginDeferWindowPos`/`DeferWindowPos`/`EndDeferWindowPos`. | `src/runtime.inc`, `src/html_parser.inc` |
| 20 | Porter and Duff (1984). *"Compositing Digital Images."* SIGGRAPH 1984. | Flicker-free off-screen double-buffered `<canvas>` compositing (`CreateCompatibleDC` + `BitBlt` on `WM_PAINT`) and GDI+ `<img>` decoding. | `src/gfx_runtime.inc` |
| 29 | Czaplicki and Chong (2013). *"Asynchronous Functional Reactive Programming for GUIs."* PLDI 2013 (Elm). | Reactive `state` globals and `{{var}}` / `checked={{...}}` / `disabled={{...}}` / `visible={{...}}` bindings lowered directly to static Win32 control sync calls (`RT_SYNC_BINDINGS`) with lifecycle-scoped `<dialog>` HWND disposal on unmount. | `src/html_parser.inc`, `src/parser.inc`, `src/runtime.inc` |
| 41 | Meyerovich et al. (2009). *"Flapjax: A Programming Language for Ajax Applications"* (OOPSLA 2009); Bainomugisha et al. (2013), *"A Survey on Reactive Programming"* (*ACM CSUR*, 45(4)). | Compile-time per-variable dependency filtering in `RT_SYNC_BINDINGS(changed_sym_off)`, focus guards (`GetFocus()`) preventing user-input caret clobbering, and struct-field/collection reactive invalidation (`{{prof.name}}`, `{{items.length}}`). | `src/parser.inc` |
| 42 | Tidwell, Brewer, and Valencia (2020). *Designing Interfaces* (3rd ed., O'Reilly). | Desktop surface/card containers (`<panel bg border>`), drag-and-drop targets (`<dropzone ondrop>`), owner-drawn pill `<toggle>` switches, multi-part `<statusbar>`, `<table checkboxes>`, `<listbox multiple>`, and `<select editable>`. | `src/ui_ext2_runtime.inc`, `src/html_parser.inc` |
| 30 | Nielsen (1993). *Usability Engineering* (Ch. 5, Response Times: 0.1s / 1.0s / 10s). Academic Press. | Indeterminate `<progress indeterminate />` (`PBS_MARQUEE` / `PBM_SETMARQUEE`) providing immediate animated liveness feedback for operations longer than 1 second with unknown duration. | `src/ui_ext_runtime.inc`, `src/html_parser.inc` |
| 31 | Furnas and Bederson (1995). *"Space-Scale Diagrams: Understanding Multiscale Interfaces."* CHI 1995. | Native `<scrollview>` / `<div scrollable>` (`WamlScrollClass` with `ScrollWindowEx` and `WM_MOUSEWHEEL`) and `<splitter><pane>...</pane></splitter>` (`WamlSplitClass`) for bounded viewport navigation of large forms and master-detail layouts. | `src/ui_ext_runtime.inc`, `src/html_parser.inc` |
| 32 | Shneiderman (1992, 1998). *"Tree Visualization with Tree-Maps"* (*ACM TOG*, 1992) & *Designing the User Interface* (Direct Manipulation, 3rd ed., 1998). | Multi-column HTML `<table>` (`<thead>`/`<th>`/`<tr>`/`<td>` + `LVS_EX_FULLROWSELECT \| LVS_EX_GRIDLINES`), nested `<tree>` (`addChild`/`expand`), direct-manipulation `<toolbar>`, `<commandlink>`, and `<splitbutton>`. | `src/ui_ext_runtime.inc`, `src/parser.inc` |
| 33 | Norman (1988). *The Design of Everyday Things* (Constraints, Affordances & Natural Mapping). Basic Books. | Forcing-function numeric constraints via `<input type="number" min=.. max=..>` (`ES_NUMBER` + auto-buddied `msctls_updown32`), explicit mutual exclusion via `<radiogroup>` (`WS_GROUP`), and clear action affordances via `taskDialog(...)` and `<commandlink note="...">`. | `src/ui_ext_runtime.inc`, `src/html_parser.inc` |
| 34 | Tufte (1983). *The Visual Display of Quantitative Information.* Graphics Press. | Visual hierarchy and typographic contrast through semantic HTML headings (`<h1>`–`<h3>`), `bold`, `size`, `color="#RRGGBB"`, `align`, and color-coded `<richedit>` log/code output (`ed.append(text, rgb)`). | `src/ui_ext_runtime.inc`, `src/runtime.inc` |

---

## 6. Systems Security, Daemons, Networking, and Parsing

| # | Citation | Engineering Application in Waml | Source File |
|---|---|---|---|
| 7 | Saltzer and Schroeder (1975). *"The Protection of Information in Computer Systems."* *Proceedings of the IEEE*, 63(9), 1278–1308. | Least-privilege `asInvoker` default manifest and compile-time warning `W0110` whenever static `uac="admin"` is declared. | `src/pe_emit.inc`, `src/diag.inc` |
| 8 | Motiee, Hawkey, and Beznosov (2010). *"Do Windows Users Follow the Principle of Least Privilege?"* SOUPS 2010. | Explicit `<button shield>` (`BCM_SETSHIELD`) elevation cues paired with on-demand `uac.isElevated()` and `uac.elevate()`. | `src/runtime.inc` |
| 9 | Candea et al. (2004). *"Microreboot — A Technique for Cheap Recovery"* (OSDI 2004); Stevens and Rago, *Advanced Programming in the UNIX Environment* (APUE). | Stateless headless daemons, single-instance named mutexes, responsive `<=50ms` SCM stop polling, and atomic `FILE_APPEND_DATA` logging. | `src/runtime.inc` |
| 15 | Fielding (2000). *Architectural Styles and the Design of Network-based Software Architectures* (UC Irvine); Langdale and Lemire (2019), *"Parsing Gigabytes of JSON per Second"* (*VLDB Journal*, 28(6), 941–960). | Stateless WinHTTP client semantics (`http.*`) and strict RFC 8259 JSON escape, UTF-8, nesting-depth, and trailing-token validation (`json.*`). | `src/http_runtime.inc`, `src/json_runtime.inc` |
| 35 | Furr and Foster (2005 / 2008). *"Checking Type Safety of Foreign Function Calls."* PLDI 2005 / *ACM TOPLAS* 2008; Tan and Morrisett (2007), *"ILEA: Inter-Language Analysis across Java and C"* (ICFP 2007). | Motivated pre-wrapping error-prone Win32 FFI protocols (UTF-16LE buffers, C structs, handle cleanup) into type-safe `crypto.*`, `reg.*`, `sys.*`, `time.*`, and `path.*` builtins. | `src/stdlib_ext_runtime.inc` |
| 36 | Stylos and Myers (2008). *"The Implications of Method Placement on API Learnability"* (FSE 2008); Myers and Stylos (2016), *"Improving API Usability"* (*CACM*, 59(6), 62–69). | Cohesive one-call namespace APIs (`reg.getStr`, `sys.knownFolder`, `time.iso`) replacing multi-step Win32 handle/buffer orchestration. | `src/stdlib_ext_runtime.inc`, `src/stdlib_ext_parser.inc` |
| 37 | Green and Smith (2016). *"Developers are Not the Enemy!: The Need for Usable Security APIs."* *IEEE Security & Privacy*, 14(5), 40–46. | Fail-safe high-level cryptography (`crypto.sha256`, `crypto.hmacSha256`, `crypto.randomHex`, DPAPI `crypto.protect`/`unprotect`) backed by Windows CNG (`bcrypt.dll`) and `crypt32.dll`. | `src/stdlib_ext_runtime.inc` |
| 38 | Parnas (1972). *"On the Criteria to Be Used in Decomposing Systems into Modules"* (*CACM*, 15(12), 1053–1058); Bloch (2006), *"How to Design a Good API and Why it Matters"* (OOPSLA 2006). | Keeps `std/*.waml` sources cleanly modular in the repository while embedding them directly inside the standalone `waml.exe` binary (zero external header files needed at compile time). | `src/waml.asm`, `src/es6_import.inc`, `std/*.waml` |
| 39 | Cardelli (1997). *"Program Fragments, Linking, and Modularization."* POPL 1997. | Explicit ES6 named/aliased/namespace imports (`import { a, b as c } from std.crypto;`, `import * as net from std.net;`) with hidden internal module namespaces and compile-time binding collision checks (`E0311`). | `src/es6_import.inc`, `src/parser.inc` |
| 40 | Green and Petre (1996). *"Usability Analysis of Visual Programming Environments: A 'Cognitive Dimensions' Framework."* *JVLC*, 7(2), 131–174. | Closeness of mapping to standard ES6+ JavaScript/TypeScript import syntax with zero-overhead compile-time alias expansion preserving exact source spans for `E0305` typo suggestions. | `src/es6_import.inc`, `src/lexer.inc` |
