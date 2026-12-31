<div align="center">

<img src="web/public/assets/kuroba.png" alt="Kuroba Logo" width="110" />

# Kuroba (KRB)

**Write clean, fast, expressive software — zero dependencies, zero clutter.**

<br/>

[![Version](https://img.shields.io/badge/version-v1.1.4-blue.svg?style=for-the-badge&logo=semver)](package.json)
[![Website](https://img.shields.io/badge/website-live-success.svg?style=for-the-badge&logo=githubpages)](https://mryamitsu.github.io/Kuroba/)
[![Engine](https://img.shields.io/badge/engine-pure%20C99-00599C.svg?style=for-the-badge&logo=c)](engine/)
[![Dependencies](<https://img.shields.io/badge/dependencies-0%20(standalone)-orange.svg?style=for-the-badge>)](package.json)
[![License](https://img.shields.io/badge/license-MIT-purple.svg?style=for-the-badge)](LICENSE)

<br/>

[**Website**](https://mryamitsu.github.io/Kuroba/) •
[**52-Lesson Manual**](https://mryamitsu.github.io/Kuroba/#/learn) •
[**Live Playground**](https://mryamitsu.github.io/Kuroba/#/playground) •
[**Documentation**](https://mryamitsu.github.io/Kuroba/#/docs) •
[**Update Log**](https://mryamitsu.github.io/Kuroba/#/updates)

</div>

---

## Why Kuroba?

- **Performance**: Pure C99 bytecode VM (`< 250 KB` standalone binary, zero external dependencies) with sub-millisecond startup and identical in-browser WebAssembly execution.
- **Clarity & Safety**: Hybrid typing (`ivar`, `~Type` coercion, `~(Type)` non-nullability), counted & infinite sealed locks (`isealed`, `fuel.unlock(n)`, `fuel.lock(~)`), atomic swaps (`<->`), and structured `try / catch` diagnostics.
- **Expressiveness**: Multi-value `switch` with `~` wildcards, chained comparisons (`1 <= x < 10`), ternary (`? :`), `for/while ... else`, pipe `|>`, control-flow expressions (`switch`/`if`/`for`), C#-style OOP with operator overloading, native `hook`/`orig`, cooperative `async`/`await`/`yield` fibers, unified `Std` library (plus upcoming `Web` & `App` packages), REPL, and `*.test.krb` test runner.

---

## Quick Taste

```krb
import Std ~String;

~~ Hybrid typing, non-nullability & counted/infinite sealing
ivar~(String) pilot = "Raven";
isealed fuel = 100;
fuel.unlock(2);
fuel = 80; fuel = 60;              ~~ Auto-reseals after 2 writes

~~ Chained comparisons, ternary & atomic swap
ivar a = 10; ivar b = 99;
a <-> b;                           ~~ a = 99, b = 10
ivar status = 1 <= b < 50 ? "ok" : "high";

~~ Multi-value switch with partial ~ wildcards
switch 0, 42 then
    case 0, 0 then pasteLn("Origin"); break; end
    case 0, ~ then pasteLn("On Y axis"); break; end
    case ~    then pasteLn("Elsewhere"); end
end

~~ Cooperative async fibers & try/catch propagation
async function worker(ivar tag) then
    yield;
    return String.upper(tag);
end
pasteLn(await worker(pilot));      ~~ "RAVEN"
```

---

## Quickstart

```bash
git clone https://github.com/MrYamiTsu/Kuroba.git
cd Kuroba

# Launch the interactive REPL
.\krb.cmd

# Run a script or test suite (*.test.krb / directory)
.\krb.cmd path/to/script.krb --verbose
.\krb.cmd path/to/suite.test.krb

# Build native engine from source (0 warnings)
clang -O2 -Wall -Wextra engine/main.c engine/src/*.c -Iengine/include -lws2_32 -o engine/kuroba.exe

# Run the Vue 3 website locally
npm --prefix web run dev
```

| Flag / Command                     | Description                                                        |
| :--------------------------------- | :----------------------------------------------------------------- |
| `.\krb.cmd`                        | Launch interactive multi-line REPL (`help()`, `clear()`, `exit()`) |
| `.\krb.cmd <file.krb> [args...]`   | Run script with CLI `args` (`List<String>`)                        |
| `.\krb.cmd <file.test.krb \| dir>` | Auto-run `Std.Test` unit tests with formatted report               |
| `.\krb.cmd -v` / `-h`              | Show version / CLI help                                            |

---

## Architecture

```text
Source (.krb) ──▶ Scanner (UTF-8) ──▶ Single-Pass Compiler ──▶ Stack Bytecode VM (C99 / WASM)
```

```text
Kuroba/
├── engine/         # Pure C99 bytecode compiler, stack VM, event loop & native Std
├── web/            # Vue 3 + Vite + Vue Router site, 52-lesson manual, playground & 5-lang i18n
│   ├── src/        # Views, composables (useI18n, useKurobaWasm), shared highlighter & data
│   └── public/     # Compiled WASM runtime (kuroba-engine.wasm) & lazy i18n bundles
└── tools/          # build-wasm.js, sync-version.js, check-i18n.js
```

---

## Roadmap <a id="roadmap"></a>

<details>
<summary><strong>Completed Phases — v1.0.0 to v1.1.1 (Phases 0 – 10)</strong></summary>

- **v1.0.0 – v1.0.3 (Phases 0–3)**: Core expressions, `ivar`/`iconst`, `switch`/`case`, `<->` swap, `Int`/`Float`/`NULL`/`~(Type)` non-nullability, `[Type]` casting, loops (`for`/`while`/`do-while`/`skip`), `copyKey()`, `List`/`Stack`/`Queue`/`Table`, block scoping.
- **v1.0.4 – v1.0.7 (Phases 4–7)**: `try`/`catch`/`finally`/`throw`, `kill`, `is`, functions & lexical closures, C#-style OOP (`class`, `interface`, `enum`, `from`/`base`, access modifiers, getters/setters), `for ... in`, `hook`/`orig`, `isealed`/`unlock`/`lock`, `~"..."` interpolation, `args`, interactive REPL.
- **v1.0.8 – v1.1.1 (Phases 8–10)**: Pure C99 bytecode VM + Emscripten WASM runtime, native `Std` (`Math`, `Time`, `String`, `IO`, `Random`) & `StdE` (`Json`, `Path`, `Term`, `Process`, `Test`), `toString()`, operator overloading (`+`, `-`, `*`, `/`, `%`, `==`, `<`, `>`), `~Function` null-function coercion, multi-file `namespace`/`import`, CLI `*.test.krb` runner, 50+ interactive lessons.

</details>

### Phase 11: Native Asynchronism, Expressive Syntax & Diagnostics `(v1.1.2)`

- [x] Native Concurrency & Asynchronous Programming:
  - [x] Event loop integration & cooperative coroutines / fibers in C (`async function`, `await expr`, `yield`)
  - [x] Non-blocking native I/O & timer reactor (`io_loop.c`: Windows IOCP / Linux `epoll` / macOS `kqueue`, `Std.Time.delay(ms)`, `Std.IO.fileCopyAsync`, `Std.IO.filePasteAsync`)
  - [x] Asynchronous exception handling and timeout cancellation within `try / catch` (`task.timeout(ms)` → `TimeoutError`, `task.cancel()` → `CancelledError`, unhandled rejection warning)
- [x] Expressive Syntax & Value Constraints:
  - [x] Multi-value `switch` with partial `~` wildcards & `for ... else` / `while ... else` loop clauses
  - [x] Counted & infinite `.lock` / `.unlock` modifiers (`x.unlock;`, `x.unlock(n);`, `x.lock(n);`, `x.unlock(~);`, `x.lock(~);`)
  - [x] Ternary conditional operator (`cond ? exprTrue : exprFalse`)
  - [x] Chained comparisons (`1 <= x < 10`, `a == b == c` with single evaluation)
  - [x] Range literals & conditions (`0..100`, open bounds `~..100` / `0..~`, `x in 0..100`, `for (ivar i in 0..10)` & infinite `0..~`, `switch` range cases `case ~..0`, `case 1..25`, `case 26..~`)
  - [x] Range-constrained numeric variables (`ivar~Int[0..100]`, `ivar~Int[~..100]`, `ivar~Int[0..~]`, constraint dropped on type cast / core change)
  - [x] Null-coalescing (`??`, `??=`) & Optional Chaining (`?.`) integrated with `~(Type)` non-nullability
  - [x] Control-flow expressions: `switch` (`ivar label = switch x then case 1 then "A" end case ~ then "B" end end;`), `if / elif / else`, and `for` list comprehensions (`for (ivar i in 1..5) then i * i end`, with `skip` filtering)
  - [x] Destructuring declarations for Lists, Tables & Instances (`ivar [head, ..tail] = list;`, `ivar [~, second = 0] = list;`, `ivar { name as pName, pos as [x, y], ..rest } = player;`)
  - [x] Pipe operator for chaining transformations (`x |> f`, implicit 1st arg `x |> f(a)`, explicit `~` placeholder `x |> f(a, ~)`, compile-time warnings for redundant `f()` / `f(~)` / `f(~, a)`)
  - [x] Lua-style variadic functions (`function f(...)` binding `args`, `function f(ivar head, ...items)`, works on lambdas, methods & `async function`)
  - [x] Multi-return functions (`return x, y;` with `ivar a, b = getPos();`, single capture takes first value, extra variables copy last returned value)
- [x] Compiler & Runtime Warnings / Recommendations:
  - [x] Non-fatal ANSI yellow warnings (`[Warning: Line X] ...`, suppressible via `--no-warnings`) for multi-return padding/truncation, invalid string coercion, Float→Int truncation, unreachable code, `switch` Redirect Rule / post-default `case`, empty `catch`, variable shadowing, infinite loops without exit, self-swap, non-sealed `unlock`/`lock`, `await` on non-`Task`, missing keys/properties, and recursion depth limit
  - [x] Unified `Std` standard library (merged `StdE` into `Std` as part of Kuroba's 3-package architecture: `Std`, `Web`, `App`)
- [x] Website Modernization & Internationalization:
  - [x] Vue 3 + Vite + Vue Router website migration & 5-language `i18n` (`EN`, `FR`, `ES`, `PT`, `DE`)

### Phase 12: Full-Stack Web & Modern Module System `(v1.1.3)`

- [x] Language Ergonomics & Modern Module System:
  - [x] Lazy imports (`import ?Mod;`, `import Mod~(?Sub);`, `import ?Mod~(?SMod1, SMod2);` — defer loading until first access)
  - [x] File-level namespace headers (`namespace Routes;`, `namespace Routes ~Auth;`) & selective exports (`export ~name;`, `export ~(a, b);`)
  - [x] Import aliases (`import Std as S;`, `import Std ~(Json as J, ?Time as T);`) & direct relative path imports (`import "./routes/auth.krb";`)
  - [x] Nested dot-path imports & namespaces up to depth 8 (`import Std.Data ~(Json, Csv as C, ?Cbor);`, `namespace MyApp.Routes ~Users;`)
  - [x] Multi-line triple-quoted strings (`"""..."""` & `~"""..."""` with automatic dedent and unescaped quotes)
  - [x] Advanced `Std.Math` submodules (`Math.Linear` `Vec2`/`Vec3`/`Mat2`/`Mat3`/`Mat4` & 2D/3D transforms, `Math.Complex`, `Math.Calc` `derive`/`integrate`/`newton`/`solveLinear`, `Math.Stats` `mean`/`median`/`variance`/`stdDev`/`linReg`, plus `PHI`/`INF`)
  - [x] Unified `Std.Data` module (`Data.Json`, `Data.Csv`, `Data.Toml`, `Data.Xml`, `Data.Yaml`, `Data.MsgPack`, `Data.Cbor`, plus extension auto-detect `Data.read` / `Data.write`)
- [x] Full-Stack `Web` Package (Native HTTP, Security, Real-Time & Browser DOM — 8 submodules):
  - [x] `Web.Store` — Key-value & session store (`create`, `open`, `set`/`get`/`incr` with TTL expiration, JSON persistence)
  - [x] `Web.Url` — URL & query string utilities (`parse`, `encode`, `decode`, `query`)
  - [x] `Web.Security` — Native C99 cryptography & web security (`Hash`, `Password` PBKDF2, `Jwt` HS256, `Base64`, `randomToken`, `timingSafeEqual`, `escapeHtml`)
  - [x] `Web.Route` — Modular router (`get`/`post`/`put`/`patch`/`delete`, `:params`, `use` middlewares, `mount`)
  - [x] `Web.Server` — Native HTTP/1.1 server (default port `4056`, `req` with `params`/`query`/`headers`/`cookies`/`body`/`json()`, `res` with `status`/`header`/`cookie`/`text`/`html`/`json`/`redirect`/`sendFile`, `static`, CORS)
  - [x] `Web.Client` — High-performance HTTP/1.1 client (`fetch`, `get`, `post`, `put`, `patch`, `delete` with query params, headers, chunked decoding & auto-JSON)
  - [x] `Web.Socket` — Native RFC 6455 WebSockets (`Socket.server()` with rooms, `broadcast`, `onConnect`/`onMessage`/`onClose`, default port `4057` + `Socket.connect()` native & browser WASM)
  - [x] `Web.Dom` — Browser DOM bridge via WASM + native Virtual DOM (`select`, `selectAll`, `byId`, declarative `create(tag, props?, children?)`, `mount`, `fetch`, chainable `text`/`html`/`val`/`attr`/`style`/`addClass`/`removeClass`/`toggleClass`/`show`/`hide`/`append`/`remove`/`on`/`off`/`trigger`/`render`)

### Phase 13: Native `.kdat` Format, Developer Experience & Stdlib Polish `(v1.1.4)`

- [x] Native `Std.Data.Kdat` (`.kdat` v1.0):
  - [x] Dual-mode format under one extension: human-readable `@kdat 1 txt` (`~~` comments, 1-char type prefixes) and compact little-endian `@kdat 1 bin` with pre-allocated counts, `0xFF` EOF sentinel & **CRC32** integrity verification
  - [x] Mandatory fail-fast line-1 header + instant line-1 metadata reader (`Kdat.meta(path)`)
  - [x] Unified API (`read`, `write` / `writeBin`, `writeTxt`, `parse`, `stringify`, `encode`, `decode`, `meta`) integrated into `Data.read` / `Data.write`
- [x] Standard Library & Web Ergonomics:
  - [x] `Std.Process` lifecycle & `Std.Process.Env` submodule (`Process.exit`, `Process.onExit` for graceful shutdown / `Ctrl+C`, `Env.load([path])` native `.env` loader, `Env.get`, `Env.set`)
  - [x] `Std.IO` split into `Std.IO.File` (`copy`, `paste`, `pasteLn`, `append`, `exists`, `kill`, `stat`, `rename`, `copyAsync`, `pasteAsync`) & `Std.IO.Dir` (`create`, `list`, `exists`)
  - [x] `Std.String` additions: `padStart`, `padEnd`, `isBlank`, `.count()`, and zero-dependency `Std.String.Regex` (`Regex.test`, `Regex.match`, `Regex.findAll`, `Regex.replace` with groups, quantifiers, character classes, and `$1`..`$9` replacement)
  - [x] `Std.Time` duration conversion helpers (`Time.convert`, `Time.toMs`, `Time.toSeconds` supporting `"ms"`, `"s"`, `"m"`, `"h"`, `"d"`, `"w"`, `"y"` and compound strings like `"1h30m"`)
  - [x] `Web.Server` ergonomics & security: colorized HTTP request logger (`app.logger([enabled])` with high-resolution millisecond timing), `req.ip`, `res.clearCookie(name)`, global `app.onError(fn)`, canonical/URL-decoded static path traversal protection, and sanitized default `500` responses
  - [x] Native collection & string methods: `Table` (`.keys`, `.values`, `.delete`, `.clear`), `List` (`.removeAt`, `.shift`, `.slice`, `.splice`, `.indexOf`, `.reverse`, `.sort`, `.clear`), `String.count()`, `String.padStart`, `String.padEnd`, `String.isBlank`, plus stdlib/VM cleanup (removed legacy `len()`, `type()`, `push()`, `pop()` globals and `Std.Json` alias)
  - [x] Compiler syntax consistency: parentheses required around complex conditions (`if`/`elif`/`while`/`do ... while`, single flags like `flag`/`!flag` stay paren-free), dot-style sealed locks (`x.unlock;`, `x.unlock(n);`, `x.lock(~);`), `iconst`/`isealed` loop variables in `for ... in` loops & expressions, Table property shorthand (`{ a, b }`), full string escape decoding (`\n`, `\r`, `\t`, `\"`, `\'`, `\\`), single-line `if (cond) <stmt>;` without `then`/`end`, arbitrary default parameter expressions (`= expr`), removed inline `for (...) if (...) then` shortcut, and added `skip` expression support inside `for (...) then ... end` comprehensions
  - [x] Native code formatter (`kuroba fmt <file.krb | dir>` / `--fmt`, `--check` for CI, 4-space indentation, `< 16`-char single-line list collapse, plus VS Code `Shift+Alt+F`)
  - [x] Project scaffolder (`krb init [-cli | -web | -kdat | -lib] [-no-test] [-no-git] [-force] [name]` for instant composable CLI, Web API, `.kdat`, or library projects)
  - [x] Interactive Learning Manual 2.0: 64 progressive lessons covering `v1.1.4` features, synced in 5 languages, with hairline progress UI and built-in code formatter (`Shift+Alt+F`)

### Phase 14: Built-in `App` Package (Native 2D Engine) & Universal Distribution

- [ ] Built-in `App` Package (Native 2D Engine):
  - [ ] Native window creation with framerate and resolution control (`App.window`, `App.fps`)
  - [ ] 2D Canvas & graphical rendering (shapes, colors, sprites, text rendering style Raylib / SDL)
  - [ ] Game / application loop hooks (`App.onUpdate`, `App.onDraw`)
  - [ ] Real-time input handling for games and desktop apps (`App.isKeyDown`, `App.mousePos`)
- [ ] Universal Distribution, Tooling & Ecosystem:
  - [ ] Single self-contained native binary (`engine/kuroba.exe` on Windows, `kuroba` on macOS/Linux) with bundled `Std` / `Web` / `App` packages (zero external dependencies)
  - [ ] One-liner installation scripts (`irm ... | iex` on Windows PowerShell, `curl ... | bash` on macOS/Linux)
  - [ ] Official npm global distribution (`npm install -g kuroba`)
  - [ ] Package Manager & Developer Tooling (`kpm` / `krb install`, `krb publish`, `krb fmt`, VS Code LSP)
- [ ] Additional features to be announced (more coming in Phase 14)

---

## License

Licensed under the **MIT License** — see [LICENSE](LICENSE).
