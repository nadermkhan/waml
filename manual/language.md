# Waml Language Reference

Waml script blocks (`<script>...</script>`, or standalone `.waml` files with no leading `<` markup) use a statically typed JavaScript/TypeScript-inspired syntax compiled directly to x86-64 machine code.

## 1. Variables, Mutability, and Reactive State

Four binding keywords are supported:

| Keyword | Scope | Reassignable | Special Behavior |
|---|---|---|---|
| `let` | Global or local | Yes | Standard mutable variable |
| `var` | Global or local | Yes | Alias for `let` |
| `const` | Global or local | No (`E0302`) | Compile-time immutability check |
| `state` | Global | Yes | Automatically calls `RT_SYNC_BINDINGS()` after every mutation inside a function or handler |

```js
let count: int = 0;
const limit: int = 100;
state status: string = "Ready";

// Type inference works when initialized to a non-null expression
let ratio = 2.5;         // inferred float
let names = ["a", "b"];  // inferred string[]
```

---

## 2. Static Types and Null Safety

### Primitive and Collection Types

| Type (Aliases) | Runtime Representation | Notes |
|---|---|---|
| `int` (`i64`, `number`) | 64-bit signed integer | Native x86-64 GPR |
| `float` (`f64`, `double`) | 64-bit IEEE-754 binary64 | Native SSE2 `xmm0`/`xmm1`; auto-widens `int` |
| `string` (`str`) | UTF-8 NUL-terminated pointer | Heap-copied on variable store; auto-converted to UTF-16LE for Win32 `*W` calls |
| `bool` (`boolean`) | 0 or 1 | Compatible with `int` conditions |
| `T[]` (`string[]`, `int[]`, `float[]`, `bool[]`, `Struct[]`) | Dynamic type-tagged array | Propagates element type (and struct schema) to `arr[i]` and `for..of` |
| `array` (`arr`) | Dynamic type-tagged array | Supports heterogeneous elements; use `.getStr(i)` for untyped string reads |
| `map` (`dict`) | Open-addressed FNV-1a hash map | Type-tagged values, 2x auto-resize at 70% load, tombstone deletion |
| `ptr` | Raw 64-bit pointer | `mem.alloc()`, FFI handles, `HWND`, `HMODULE` |

### Nullable Types (`T?`) and `??`

All types are non-nullable by default:
- Assigning `null` to a non-nullable binding or declaring `let x = null;` without `: T?` fails at compile time (`E0315`).
- Dereferencing, indexing, or doing arithmetic on a `T?` value without unwrapping fails at compile time (`E0316`).
- Use `??` (null-coalescing) to unwrap `T?` to `T`:

```js
function findLabel(ok: bool): string? {
    if (ok) {
        return "Found";
    }
    return null;
}

let maybe: string? = findLabel(false);
let safe: string = maybe ?? "Default";
```

---

## 3. Floating-Point Arithmetic and `Math.*`

`float` values use hardware SSE2 instructions (`addsd`, `subsd`, `mulsd`, `divsd`, `ucomisd`, `sqrtsd`). Mixing `int` and `float` widens the integer automatically via `cvtsi2sd`.

```js
let r: float = 3.5;
let area: float = 3.141592653589793 * r * r;
let root: float = Math.sqrt(area);
let parsed: float = Float("42.75");      // or parseFloat("42.75")
let truncated: int = Number(parsed);     // 42
```

Supported `Math.*` functions:
- `Math.sqrt(x: float): float`: hardware `sqrtsd`
- `Math.abs(x: int | float)`: integer or binary64 absolute value
- `Math.floor(x: float): float`, `Math.ceil(x: float): float`, `Math.round(x: float): float`: rounding primitives
- `Math.sin(rad: float): float`, `Math.cos(rad: float): float`: SSE2 range-reduced kernels (`< 6e-12` error)
- `Math.random([max: int]): int`: xorshift64 PRNG in `[0, max)`

---

## 4. Nominal Structs and Typed Struct Arrays (`Task[]`)

Declare fixed-layout records with `struct`. Field lookups happen at compile time (`E0305` with struct-scoped Levenshtein suggestions on typos) and lower to single O(1) `[reg + offset]` loads and stores.

```js
struct Task {
    title: string;
    priority: int;
    weight: float;
}

let tasks: Task[] = [];
tasks.push(new Task("Build", 1, 1.5));
tasks.push(new Task("Ship", 2, 2.5));

// Direct indexing preserves the Task schema
let firstTitle: string = tasks[0].title;

// Homogeneous array literals infer Task[] automatically
let batch = [new Task("Alpha", 5, 0.5), new Task("Beta", 7, 1.5)];

// Field mutation on string fields frees the previous heap copy automatically
let t: Task = tasks[0];
t.title = "Release";
```

Constructor calls (`new Task(...)`) check exact arity (`E0304`) and per-field type compatibility (`E0313`) at compile time. Structs can be passed to and returned from typed functions (`function makeTask(): Task`).

---

## 5. Control Flow: `if`, `while`, `for`, `for..of`, `break`, and `continue`

- Standard conditionals: `if (cond) { ... } else if (cond) { ... } else { ... }`
- Loops: `while (cond) { ... }`, `for (init; cond; step) { ... }`, and `for (let|const|var item [: T] of arrayExpr) { ... }`
- Loop jump control: `break;` exits the innermost enclosing loop; `continue;` jumps to the loop condition (`while`) or directly to the step/index increment (`for` and `for..of`), preventing skipped increments.
- Supports up to 32 nested loops. Using `break` or `continue` outside any loop is a compile-time error (`E0317`).

```js
let total: int = 0;
for (let i: int = 0; i < 10; i++) {
    if (i == 7) { break; }
    if ((i % 2) == 0) { continue; }
    total = total + i;
}

for (let t of tasks) {
    if (t.priority < 2) { continue; }
    console.log(t.title + ": " + String(t.weight));
}

for (let part of "one,two,three".split(",")) {
    console.log(part.toUpperCase());
}
```

---

## 6. Functions and Scoped LIFO `defer`

Functions (`function` or `fn`) support up to 8 typed parameters, optional return type annotations, forward calls (checked for definition by `E0303`), and arity/type validation (`E0304`, `E0313`, `E0314`).

### Scoped `defer` Cleanup

`defer` registers a statement or `{ ... }` block to execute right before the enclosing function or event handler exits (whether by early `return` or normal fallthrough) in strict LIFO (last-in, first-out) order.

```js
function loadName(): string {
    db.open(":memory:");
    defer db.close();

    let buf: ptr = mem.alloc(64);
    defer mem.free(buf);

    db.table("items", "id INTEGER PRIMARY KEY, name TEXT");
    let stmt: int = db.prepare("SELECT name FROM items WHERE id = 1");
    defer db.finalize(stmt);

    if (db.step(stmt) != 100) {
        return "Empty";  // runs db.finalize -> mem.free -> db.close automatically
    }
    return db.colText(stmt, 0);
}
```

Exact semantics:
1. `return expr;` evaluates `expr` **first**, snapshots the result, runs all `defer` statements registered prior to that `return` in LIFO order, runs Perceus local string drops, and returns the snapshotted value.
2. Mutating a local variable inside `defer` does not overwrite an already-evaluated `return v;` value.
3. Using `defer` at top level, nesting `defer` inside `defer`, or placing `return` inside `defer` fails at compile time (`E0318`).

---

## 7. Modules and Namespaces

Import reusable `.waml` modules either in markup or in script:

```html
<import src="math_mod.waml" as="math" />
```

```js
import "math_mod.waml" as math;

let sq: int = math.square(9);
```

- Relative paths resolve against the importing file's directory (missing files emit `E0401`).
- Circular or duplicate imports are deduplicated automatically (up to 128 modules / 2 MB).
- Errors inside an imported module report the module's own filename, line, and column.

---

## 8. Collections: Arrays and Maps

### Arrays (`T[]` and `array`)

- Literals: `[]`, `[1, 2, 3]`, `["a", "b"]`, `[new Task(...), ...]`
- Indexing: `arr[i]` read and `arr[i] = val` write
- Properties & methods: `.length` (or `.size`), `.push(val)`, `.pop()`, `.clear()`, `.getStr(i)`
- Strings pushed into or assigned into arrays are heap-duplicated (`RT_STR_DUP`), so transient control text or scratch buffers never alias or corrupt array entries.

### Maps (`map`)

- Literal: `{}`
- Properties & methods: `.size`, `.set(key, val)`, `.get(key)`, `.has(key)`, `.delete(key)` (or `.remove(key)`), `.clear()`
- Backed by an O(1) FNV-1a open-addressed hash table (`src/map_runtime.inc`) that auto-grows at 70% load and tracks per-entry value tags (`int`, `str`, `bool`, `array`, `map`, `null`, `float`, `struct`).

See [examples/tier1_lang_test.waml](../examples/tier1_lang_test.waml), [examples/float_struct_test.waml](../examples/float_struct_test.waml), [examples/tier2_defer_test.waml](../examples/tier2_defer_test.waml), and [examples/tier3_opt_test.waml](../examples/tier3_opt_test.waml) for executable tests covering every language feature.
