<script setup>
import { ref, onMounted, onBeforeUnmount, watch } from 'vue';
import { SNIPPETS } from '../data/snippets.js';
import { highlightKuroba } from '../utils/highlight.js';
import { useI18n } from '../composables/useI18n.js';

const rootEl = ref(null);
const { rev, t, applyI18nToContainer } = useI18n();

let currentIdx = 0;
let activeTimer = null;
let animRunId = 0;
let startSnippetTyping = null;

onMounted(() => {
  const root = rootEl.value;
  if (!root) return;
  applyI18nToContainer(root, 'index');

  const codeContent = root.querySelector('#hero-code-content');
  const outputText = root.querySelector('#hero-output-text');
  const codeIndexEl = root.querySelector('#hero-code-index');
  const codeTitleEl = root.querySelector('#hero-code-title');
  const btnHeroPrev = root.querySelector('#btn-hero-prev');
  const btnHeroNext = root.querySelector('#btn-hero-next');
  const btnHeroCopy = root.querySelector('#btn-hero-copy');
  const btnHeroRun = root.querySelector('#btn-hero-run');
  const btnQuickstartCopy = root.querySelector('#btn-quickstart-copy');

  function getHumanDelay(ch, nextCh) {
    if (ch === '\n') return 210 + Math.random() * 110;
    if (ch === ';') return 160 + Math.random() * 100;
    if (ch === ' ' && nextCh === ' ') return 10;
    if (' (){}=,.'.includes(ch)) return 50 + Math.random() * 35;
    return 25 + Math.random() * 26;
  }

  startSnippetTyping = (idx) => {
    if (activeTimer) clearTimeout(activeTimer);
    animRunId++;
    const runId = animRunId;
    currentIdx = (idx + SNIPPETS.length) % SNIPPETS.length;
    const base = SNIPPETS[currentIdx];
    const snippet = {
      title: t(`snippet.${currentIdx}.title`, base.title, null, 'index'),
      raw: t(`snippet.${currentIdx}.raw`, base.raw, null, 'index'),
      output: t(`snippet.${currentIdx}.output`, base.output, null, 'index')
    };

    const pad = n => String(n).padStart(2, '0');
    if (codeIndexEl) codeIndexEl.textContent = `${pad(currentIdx + 1)}/${pad(SNIPPETS.length)}`;
    if (codeTitleEl) codeTitleEl.textContent = snippet.title;
    if (btnHeroRun) btnHeroRun.href = `#/playground?code=${encodeURIComponent(snippet.raw)}`;

    if (outputText) {
      outputText.classList.remove('visible');
      outputText.textContent = '';
    }
    if (codeContent) codeContent.innerHTML = '';

    const fullCode = snippet.raw;
    let charIndex = 0;

    function typeNext() {
      if (runId !== animRunId) return;
      if (charIndex < fullCode.length) {
        charIndex++;
        if (codeContent) codeContent.innerHTML = highlightKuroba(fullCode.slice(0, charIndex));
        activeTimer = setTimeout(typeNext, getHumanDelay(fullCode[charIndex - 1], fullCode[charIndex]));
        return;
      }
      if (outputText) {
        outputText.textContent = snippet.output;
        outputText.classList.add('visible');
      }
      activeTimer = setTimeout(() => {
        if (runId === animRunId) eraseAndAdvance();
      }, 3000);
    }

    function eraseAndAdvance() {
      if (runId !== animRunId) return;
      if (outputText) outputText.classList.remove('visible');
      if (charIndex > 0) {
        charIndex = Math.max(0, charIndex - 4);
        if (codeContent) codeContent.innerHTML = highlightKuroba(fullCode.slice(0, charIndex));
        activeTimer = setTimeout(eraseAndAdvance, 12);
        return;
      }
      activeTimer = setTimeout(() => {
        if (runId === animRunId) startSnippetTyping(currentIdx + 1);
      }, 260);
    }

    activeTimer = setTimeout(typeNext, 180);
  };

  btnHeroPrev?.addEventListener('click', () => startSnippetTyping(currentIdx - 1));
  btnHeroNext?.addEventListener('click', () => startSnippetTyping(currentIdx + 1));

  btnHeroCopy?.addEventListener('click', () => {
    const raw = t(`snippet.${currentIdx}.raw`, SNIPPETS[currentIdx].raw, null, 'index');
    navigator.clipboard.writeText(raw).then(() => {
      btnHeroCopy.textContent = t('btn.copied', '✓ Copied');
      setTimeout(() => { btnHeroCopy.textContent = t('btn.copy', 'Copy'); }, 1800);
    });
  });

  btnQuickstartCopy?.addEventListener('click', () => {
    navigator.clipboard.writeText('git clone https://github.com/MrYamiTsu/Kuroba.git && cd Kuroba').then(() => {
      btnQuickstartCopy.textContent = t('btn.copied', '✓ Copied');
      setTimeout(() => { btnQuickstartCopy.textContent = t('btn.copy', 'Copy'); }, 1800);
    });
  });

  const pills = root.querySelectorAll('.syntax-filter-pill');
  const rows = root.querySelectorAll('.syntax-table tbody tr');
  pills.forEach(pill => {
    pill.addEventListener('click', () => {
      pills.forEach(p => p.classList.remove('active'));
      pill.classList.add('active');
      const cat = pill.dataset.filter;
      rows.forEach(r => {
        r.style.display = (cat === 'all' || r.dataset.category === cat) ? '' : 'none';
      });
    });
  });

  root.querySelectorAll('.pillar-card pre code').forEach(el => {
    el.innerHTML = highlightKuroba(el.textContent.trim());
  });

  startSnippetTyping(0);
});

watch(rev, () => {
  if (rootEl.value) applyI18nToContainer(rootEl.value, 'index');
  if (startSnippetTyping) startSnippetTyping(currentIdx);
});

onBeforeUnmount(() => {
  animRunId++;
  if (activeTimer) clearTimeout(activeTimer);
});
</script>

<template>
  <div ref="rootEl">
<section class="hero-section">
    <div class="hero-grid">
      <div class="hero-content">
        <div class="hero-badges">
          <span class="arch-badge" data-i18n-html="index.t.1"><span class="badge-dot"></span>Zero Dependencies</span>
          <span class="arch-badge" data-i18n-html="index.t.2"><span class="badge-dot"></span>Native C &amp; Web</span>
          <span class="arch-badge" data-i18n-html="index.t.3"><span class="badge-dot"></span>OOP &amp; Functional</span>
        </div>

        <h1 class="hero-title" data-i18n="index.t.4">Write scripts, tools, and games with zero dependencies.</h1>
        <p class="hero-lead" data-i18n-html="index.t.5">
          Kuroba is an interpreted language powered by a high-performance <strong>Native C99 Bytecode Engine</strong> on desktop/CLI and an in-browser <strong>WebAssembly Runtime</strong>. It combines readable <code>then ... end</code> blocks, object-oriented classes with operator overloading, optional type enforcement, atomic swaps, and native function hooks.
        </p>

        <div class="hero-actions">
          <a href="#/learn" class="btn-primary" data-i18n="index.t.6">Start Interactive Tour ▶</a>
          <a href="#/playground" class="btn-secondary" data-i18n="index.t.7">Live Playground</a>
          <a href="#/docs" class="btn-secondary" data-i18n="index.t.8">Read Docs</a>
        </div>
      </div>

      <!-- Interactive Hero Code Preview Card -->
      <div class="hero-code-card">
        <div class="hero-code-header">
          <div class="hero-code-nav">
            <button id="btn-hero-prev" class="hero-nav-btn" title="Previous snippet" aria-label="Previous snippet" data-i18n-aria="index.attr.10" data-i18n-title="index.attr.9">&lsaquo;</button>
            <button id="btn-hero-next" class="hero-nav-btn" title="Next snippet" aria-label="Next snippet" data-i18n-aria="index.attr.13" data-i18n-title="index.attr.12">&rsaquo;</button>
            <div class="hero-code-title-wrap">
              <span id="hero-code-index" class="hero-code-index">01/10</span>
              <span id="hero-code-title" class="hero-code-title" data-i18n="index.t.15">Hello, Kuroba!</span>
            </div>
          </div>
          <div class="hero-code-actions">
            <button id="btn-hero-copy" class="copy-btn-inline" title="Copy snippet" data-i18n="btn.copy" data-i18n-title="index.attr.16">Copy</button>
            <a href="#/playground" id="btn-hero-run" class="copy-btn-inline btn-hero-run" title="Open snippet in playground" data-i18n="btn.run" data-i18n-title="index.attr.17">Run ▶</a>
          </div>
        </div>
        <pre class="hero-code-body"><code id="hero-code-content"></code><span class="hero-cursor"></span></pre>
        <div class="hero-code-output">
          <span class="hero-output-prompt">&gt;</span>
          <span id="hero-output-text" class="hero-output-text"></span>
        </div>
      </div>
    </div>
  </section>

  <!-- ========================================================================
       Section : Quickstart Strip (Direct Setup below Hero)
       ======================================================================== -->
  <section class="quickstart-section">
    <div class="quickstart-strip">
      <div class="quickstart-info">
        <span class="quickstart-badge" data-i18n="index.t.18">NATIVE C RUNTIME</span>
        <h2 class="quickstart-title" data-i18n="index.t.19">Start in seconds on your machine.</h2>
        <p class="quickstart-desc" data-i18n-html="index.t.20">
          Zero dependencies, instant execution. Clone the repository and run scripts directly with the standalone <code>kuroba</code> native engine.
        </p>
      </div>

      <div class="quickstart-terminal">
        <div class="quickstart-term-header">
          <span class="term-dot"></span>
          <span class="term-title" data-i18n="index.t.21">terminal</span>
        </div>
        <div class="quickstart-term-body">
          <code>git clone https://github.com/MrYamiTsu/Kuroba.git &amp;&amp; cd Kuroba</code>
          <button id="btn-quickstart-copy" class="term-copy-btn" title="Copy command" data-i18n="btn.copy" data-i18n-title="index.attr.22">Copy</button>
        </div>
      </div>
    </div>
  </section>

  <!-- ========================================================================
       Section : Core Engineering Principles (8 Pillars)
       ======================================================================== -->
  <section class="pillars-section">
    <div class="section-label" data-i18n="index.t.23">CORE ARCHITECTURE</div>
    <h2 class="section-heading" data-i18n="index.t.24">Designed for clarity, built from scratch.</h2>

    <div class="pillars-grid">
      <div class="pillar-card">
        <span class="pillar-tag" data-i18n="index.t.25">ARCHITECTURE</span>
        <h3 data-i18n="index.t.26">Native C99 &amp; WebAssembly</h3>
        <p data-i18n-html="index.t.27">A self-contained native C bytecode engine (<code>engine/kuroba.exe</code>) for raw speed on desktop/CLI, compiled directly to WebAssembly in the browser. Zero <code>node_modules</code>.</p>
        <pre><code>~~ Run directly with native C binary
./kuroba main.krb</code></pre>
      </div>

      <div class="pillar-card">
        <span class="pillar-tag" data-i18n="index.t.28">TYPE SAFETY</span>
        <h3 data-i18n="index.t.29">Gradual &amp; Strict Types</h3>
        <p data-i18n-html="index.t.30">Type inference for rapid prototyping (<code>ivar</code>), automatic coercion (<code>ivar~Int</code>), first-class function contracts (<code>ivar~Function</code>), and strict non-nullability (<code>ivar~(String)</code>).</p>
        <pre><code>ivar~Int count = "42";      ~~ Coerced
ivar~(String) user = "Yami"; ~~ Non-null</code></pre>
      </div>

      <div class="pillar-card">
        <span class="pillar-tag" data-i18n="index.t.31">ERGONOMICS</span>
        <h3 data-i18n="index.t.32">Atomic Value Swap</h3>
        <p data-i18n="index.t.33">Swap values between two variables, list elements, or table properties atomically in a single statement without declaring temporary variables.</p>
        <pre><code>ivar a = 1; ivar b = 2;
a &lt;-&gt; b;             ~~ a=2, b=1
list[i] &lt;-&gt; list[j]; ~~ In-place</code></pre>
      </div>

      <div class="pillar-card">
        <span class="pillar-tag" data-i18n="index.t.34">OBJECT-ORIENTED</span>
        <h3 data-i18n="index.t.35">Classes &amp; Operators</h3>
        <p data-i18n-html="index.t.36">C#-style constructors without <code>new</code>, <code>toString()</code>, operator overloading (<code>operator +</code>), property accessors (<code>get</code> / <code>set</code>), and 5 visibility levels.</p>
        <pre><code>class Vec2 then
  public ivar~Float x = 0;
  operator +(ivar o) then return Vec2(this.x + o.x); end
end</code></pre>
      </div>

      <div class="pillar-card">
        <span class="pillar-tag" data-i18n="index.t.37">METAPROGRAMMING</span>
        <h3 data-i18n="index.t.38">Non-Invasive Hooks</h3>
        <p data-i18n-html="index.t.39">Intercept any unlocked function or class method at runtime with <code>hook</code> and delegate through <code>orig(...)</code>, or guard critical APIs with <code>iconst</code> / <code>isealed</code>.</p>
        <pre><code>hook compute(ivar x) then
  pasteLn(~"Hooked: {x}");
  return orig(x);
end</code></pre>
      </div>

      <div class="pillar-card">
        <span class="pillar-tag" data-i18n="index.t.40">LANGUAGE CORE</span>
        <h3 data-i18n="index.t.41">Enums &amp; Pattern Matching</h3>
        <p data-i18n-html="index.t.42">Type-safe immutable enumerations with optional custom values, verified at runtime with the <code>is</code> operator and branched via concise <code>switch ... case</code> statements.</p>
        <pre><code>enum Role then ADMIN, GUEST end
switch role then
  case Role.ADMIN then
    pasteLn("Admin access");
    break;
  end
end</code></pre>
      </div>

      <div class="pillar-card">
        <span class="pillar-tag" data-i18n="index.t.43">GAMING &amp; MATH</span>
        <h3 data-i18n="index.t.44">Deterministic PRNG</h3>
        <p data-i18n-html="index.t.45">Decoupled from <code>Std.Math</code>, <code>Std.Random</code> provides a 32-bit Mulberry32 pseudo-random engine with seed reproducibility, Fisher-Yates shuffle, and RFC4122 UUID generation.</p>
        <pre><code>import Std ~Random;
Random.seed(42);
ivar roll = Random.int(1, 20);</code></pre>
      </div>

      <div class="pillar-card">
        <span class="pillar-tag" data-i18n="index.t.46">PERSISTENCE &amp; I/O</span>
        <h3 data-i18n="index.t.47">Synchronous I/O &amp; JSON</h3>
        <p data-i18n-html="index.t.48">Read terminal prompts (<code>copy</code>, <code>copyKey</code>), sleep with 0% CPU burn, and read/write files or JSON structures with zero async callback overhead.</p>
        <pre><code>import StdE ~Json;
Json.write("save.json", data);
ivar save = Json.read("save.json");</code></pre>
      </div>
    </div>
  </section>

  <!-- ========================================================================
       Section : Syntax Reference Table
       ======================================================================== -->
  <section class="syntax-table-section">
    <div class="section-label" data-i18n="index.t.49">SYNTAX CHEAT SHEET</div>
    <h2 class="section-heading" data-i18n="index.t.50">Expressive, readable, concise.</h2>

    <div class="syntax-filters">
      <button class="syntax-filter-pill active" data-filter="all" data-i18n="index.t.51">All Features (10)</button>
      <button class="syntax-filter-pill" data-filter="basics" data-i18n="index.t.52">Basics &amp; Control</button>
      <button class="syntax-filter-pill" data-filter="oop" data-i18n="index.t.53">OOP &amp; Functions</button>
      <button class="syntax-filter-pill" data-filter="collections" data-i18n="index.t.54">Collections</button>
      <button class="syntax-filter-pill" data-filter="stdlib" data-i18n="index.t.55">Std &amp; StdE Modules</button>
    </div>

    <div class="table-wrapper">
      <table class="syntax-table">
        <thead>
          <tr>
            <th style="width: 22%;" data-i18n="index.t.56">Category / Concept</th>
            <th style="width: 38%;" data-i18n="index.t.57">Kuroba Syntax</th>
            <th style="width: 40%;" data-i18n="index.t.58">Runtime Behavior &amp; Semantics</th>
          </tr>
        </thead>
        <tbody>
          <tr data-category="basics">
            <td data-i18n-html="index.t.59"><strong>Variables, Const &amp; Sealed</strong></td>
            <td><code>ivar x = 10;</code> / <code>iconst MAX = 100;</code><br/><code>isealed s = 1;</code> / <code>s is lock</code></td>
            <td data-i18n-html="index.t.60">Inferred mutable variables, immutable constants, and sealed entities requiring explicit <code>unlock</code> (inspectable via <code>is lock</code> / <code>is unlock</code>).</td>
          </tr>
          <tr data-category="basics">
            <td data-i18n-html="index.t.61"><strong>Types, Cast &amp; Nullability</strong></td>
            <td><code>ivar~Int count = "42";</code> / <code>ivar~Function cb;</code><br/><code>[String]count = 100;</code> / <code>[Int]val</code></td>
            <td data-i18n-html="index.t.62">Contract typing at declaration (<code>~Type</code>), non-nullability (<code>~(Type)</code>), <code>Function</code> typing, and prefix type casting (<code>[Type]var</code>).</td>
          </tr>
          <tr data-category="basics">
            <td data-i18n-html="index.t.63"><strong>Atomic Swap</strong></td>
            <td><code>a &lt;-&gt; b;</code><br/><code>list[i] &lt;-&gt; list[j];</code></td>
            <td data-i18n="index.t.64">In-place atomic value exchange across variables, lists, or tables without temporary variables.</td>
          </tr>
          <tr data-category="basics">
            <td data-i18n-html="index.t.65"><strong>Interactive Console I/O</strong></td>
            <td><code>pasteLn(~"Hello {name}");</code><br/><code>copy("Prompt: ");</code> / <code>copyKey();</code></td>
            <td data-i18n-html="index.t.66">Formatted stdout with string interpolation (<code>~"..."</code>), line input (<code>copy</code>), and single keystroke capture (<code>copyKey</code>).</td>
          </tr>
          <tr data-category="basics">
            <td data-i18n-html="index.t.67"><strong>Control Flow &amp; Pattern Match</strong></td>
            <td><code>switch x then case 1 ... case ~ end</code><br/><code>for (item in list) ... if (c) skip; end</code></td>
            <td data-i18n-html="index.t.68">Pattern matching with fallback branch (<code>case ~</code>), conditionals, and collection loops with <code>skip</code> / <code>break;</code>.</td>
          </tr>
          <tr data-category="basics">
            <td data-i18n-html="index.t.69"><strong>Exception Trapping</strong></td>
            <td><code>try ... catch (ivar e) then ... finally ... end</code><br/><code>throw "error message";</code></td>
            <td data-i18n-html="index.t.70">Structured exception safety trapping runtime errors as metadata tables (<code>eName</code>, <code>eContext</code>).</td>
          </tr>
          <tr data-category="oop">
            <td data-i18n-html="index.t.71"><strong>Classes, OOP &amp; Operators</strong></td>
            <td><code>class Player from Entity then ... end</code><br/><code>operator +(o)</code> / <code>function toString()</code></td>
            <td data-i18n-html="index.t.72">C#-style constructors, inheritance (<code>from</code> / <code>base</code>), <code>toString()</code>, operator overloading, accessors, and 5 visibility modifiers.</td>
          </tr>
          <tr data-category="oop">
            <td data-i18n-html="index.t.73"><strong>Functions, Closures &amp; Hooks</strong></td>
            <td><code>function f(ivar x)</code> / <code>isealed~Function cb</code><br/><code>hook Class.method(ivar x) then return orig(x); end</code></td>
            <td data-i18n-html="index.t.74">Named functions, lockable tilde lambdas (<code>iconst</code> / <code>isealed</code>), null-function checks (<code>is NULL</code>), and runtime hooks via <code>orig(...)</code>.</td>
          </tr>
          <tr data-category="collections">
            <td data-i18n-html="index.t.75"><strong>Typed Collections</strong></td>
            <td><code>List&lt;T&gt;</code>, <code>Stack&lt;T&gt;</code>, <code>Queue&lt;T&gt;</code>, <code>Table</code></td>
            <td data-i18n="index.t.76">Dynamic arrays, LIFO stacks, FIFO queues, and key-value tables with bracket/dot access and iteration.</td>
          </tr>
          <tr data-category="stdlib">
            <td data-i18n-html="index.t.77"><strong>Standard Libraries (Std / StdE)</strong></td>
            <td><code>Std.Math</code>, <code>Std.String</code>, <code>Std.IO</code>, <code>Std.Random</code><br/><code>StdE.Json</code>, <code>StdE.Path</code>, <code>StdE.Test</code></td>
            <td data-i18n="index.t.78">Decoupled PRNG with seed reproducibility, JSON storage, cross-platform filesystem, and process controls.</td>
          </tr>
        </tbody>
      </table>
    </div>
  </section>


  <!-- ========================================================================
       Footer
       ======================================================================== -->
  </div>
</template>
