<script setup>
import { ref, onMounted, onBeforeUnmount, watch } from 'vue';
import { SNIPPETS } from '../data/snippets.js';
import { highlightKuroba } from '../utils/highlight.js';
import { useI18n } from '../composables/useI18n.js';
import CodeCard from '../components/CodeCard.vue';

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
        if (codeContent) {
          codeContent.innerHTML = highlightKuroba(fullCode.slice(0, charIndex));
          const pre = codeContent.parentElement;
          if (pre) pre.scrollTop = pre.scrollHeight;
        }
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
        <h1 class="hero-title" data-i18n="index.t.4">Write scripts, tools, and games with zero dependencies.</h1>
        <p class="hero-lead" data-i18n="index.t.79">
          A high-performance interpreted language powered by a Native C Engine on desktop and a Web VM in the browser.
        </p>

        <div class="hero-actions">
          <a href="#/learn" class="btn-primary" data-i18n="index.t.6">Start Interactive Tour ▶</a>
          <a href="#/playground" class="btn-secondary" data-i18n="index.t.7">Live Playground</a>
          <a href="#/docs" class="btn-secondary" data-i18n="index.t.8">Read Docs</a>
        </div>

        <CodeCard lang="shell" code="git clone https://github.com/MrYamiTsu/Kuroba.git" />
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

  <section class="home-highlights">
    <div class="highlights-grid">
      <div class="highlight-item">
        <span class="highlight-num">01</span>
        <h3 data-i18n="index.t.26">Native C99 &amp; WebAssembly</h3>
        <p data-i18n-html="index.t.27">A self-contained native C bytecode engine (<code>engine/kuroba.exe</code>) for raw speed on desktop/CLI, compiled directly to WebAssembly in the browser. Zero <code>node_modules</code>.</p>
      </div>

      <div class="highlight-item">
        <span class="highlight-num">02</span>
        <h3 data-i18n="index.t.29">Gradual &amp; Strict Types</h3>
        <p data-i18n-html="index.t.30">Type inference for rapid prototyping (<code>ivar</code>), automatic coercion (<code>ivar~Int</code>), first-class function contracts (<code>ivar~Function</code>), and strict non-nullability (<code>ivar~(String)</code>).</p>
      </div>

      <div class="highlight-item">
        <span class="highlight-num">03</span>
        <h3 data-i18n="index.t.35">Classes &amp; Operators</h3>
        <p data-i18n-html="index.t.36">C#-style constructors without <code>new</code>, <code>toString()</code>, operator overloading (<code>operator +</code>), property accessors (<code>get</code> / <code>set</code>), and 5 visibility levels.</p>
      </div>

      <div class="highlight-item">
        <span class="highlight-num">04</span>
        <h3 data-i18n="index.t.38">Non-Invasive Hooks</h3>
        <p data-i18n-html="index.t.39">Intercept any unlocked function or class method at runtime with <code>hook</code> and delegate through <code>orig(...)</code>, or guard critical APIs with <code>iconst</code> / <code>isealed</code>.</p>
      </div>
    </div>
  </section>
  </div>
</template>
