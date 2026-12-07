<script setup>
import { ref, onMounted, watch } from 'vue';
import { useI18n } from '../composables/useI18n.js';

const rootEl = ref(null);
const { rev, applyI18nToContainer } = useI18n();

onMounted(() => {
  if (rootEl.value) applyI18nToContainer(rootEl.value, 'about');
});

watch(rev, () => {
  if (rootEl.value) applyI18nToContainer(rootEl.value, 'about');
});
</script>

<template>
  <div ref="rootEl">
<main class="about-container">
    <section class="about-hero">
      <div class="section-label" data-i18n="about.t.1">ABOUT KUROBA</div>
      <h1 data-i18n="about.t.2">A readable language engine built from scratch.</h1>
      <p data-i18n-html="about.t.3">
        <strong>Kuroba</strong> (literally <em>"Black Feather"</em>, abbreviated <strong>KRB</strong>) is an interpreted programming language created by <strong>MrYamiTsu</strong> featuring a high-performance standalone <strong>Native C Engine</strong> and a companion zero-dependency in-browser <strong>Web VM</strong>. It started with one clear goal: build an expressive, understandable language runtime with zero external dependencies that lets you write scripts, CLI utilities, and interactive text games comfortably.
      </p>
    </section>

    <section class="about-grid">
      <article class="about-card">
        <h3 data-i18n="about.t.4">Zero Black Boxes</h3>
        <p data-i18n-html="about.t.5">
          Kuroba ships with zero external dependencies. Every single part of the interpreter — from raw keyboard capture (<code>copyKey()</code>) and string interpolation (<code>~"..."</code>) to native collections and the browser runtime bundle — is transparent, robust, and readable.
        </p>
      </article>

      <article class="about-card">
        <h3 data-i18n="about.t.6">Safety Without Ceremony</h3>
        <p data-i18n-html="about.t.7">
          Infer variables rapidly with <code>ivar</code>, or lock critical invariants with strict non-nullability (<code>~(Type)</code>), runtime checks (<code>is</code>), constants (<code>iconst</code>), atomic swaps (<code>&lt;-&gt;</code>), and structured exception tables (<code>try / catch</code>).
        </p>
      </article>

      <article class="about-card">
        <h3 data-i18n="about.t.8">Built for Both Desktop &amp; Web</h3>
        <p data-i18n-html="about.t.9">
          Execute scripts at maximum speed using the standalone Native C Engine (<code>kuroba.cmd</code> / <code>krb.cmd</code>) on Windows, Linux, and macOS, or run directly inside your browser via WebAssembly (<code>kuroba-engine.wasm</code>) with an interactive virtual terminal.
        </p>
      </article>

      <article class="about-card">
        <h3 data-i18n="about.t.10">Practical Metaprogramming</h3>
        <p data-i18n-html="about.t.11">
          Native function hooks (<code>hook fn(...) then ... orig(...) end</code>), first-class closures, and symbol-driven namespaces allow clean modularity and instrumentation without complicated boilerplate.
        </p>
      </article>
    </section>

    <section id="architecture">
      <div class="section-label" data-i18n="about.t.12">ENGINE PIPELINE</div>
      <h2 class="section-heading" style="margin-bottom: 0.75rem;" data-i18n="about.t.13">How Kuroba executes your code</h2>
      <p style="color: var(--text-secondary); max-width: 720px; font-size: 0.96rem;" data-i18n-html="about.t.14">
        Every <code>.krb</code> source file flows cleanly through a high-performance 3-stage pipeline in <code>engine/src/</code>, backed by zero-dependency native standard library extensions (<code>stdlib_krb.c</code>):
      </p>

      <div class="about-pipeline">
        <div class="about-stage">
          <div class="about-stage-num" data-i18n="about.t.15">Stage 01</div>
          <h4 data-i18n="about.t.16">High-Speed Scanner</h4>
          <p data-i18n-html="about.t.17">Scans <code>~~</code> comments, interpolated strings (<code>~"{expr}"</code>), operators, type tokens, and line/column metadata for diagnostics.</p>
        </div>
        <div class="about-stage">
          <div class="about-stage-num" data-i18n="about.t.18">Stage 02</div>
          <h4 data-i18n="about.t.19">Single-Pass Bytecode Compiler</h4>
          <p data-i18n="about.t.20">Compiles source tokens directly into compact, cache-friendly bytecode instructions, resolving scopes, local offsets, closures, and interfaces.</p>
        </div>
        <div class="about-stage">
          <div class="about-stage-num" data-i18n="about.t.21">Stage 03</div>
          <h4 data-i18n="about.t.22">Stack-Based Virtual Machine</h4>
          <p data-i18n="about.t.23">Executes bytecode instructions with extreme speed, call frames, strict runtime type checking, and native standard library dispatch.</p>
        </div>
      </div>
    </section>

    <section class="about-cta-box">
      <div>
        <h3 data-i18n="about.t.24">Open Source under MIT License</h3>
        <p data-i18n="about.t.25">Follow every released feature and engine enhancement in our chronological update log.</p>
      </div>
      <div class="about-cta-actions">
        <a href="#/updates" class="btn-secondary" data-i18n="nav.updates">Update Log</a>
        <a href="#/docs" class="btn-secondary" data-i18n="about.t.26">Read Docs</a>
        <a href="#/playground" class="btn-primary" data-i18n="about.t.27">Open Playground ▶</a>
      </div>
    </section>
  </main>

  <!-- Footer -->
  </div>
</template>
