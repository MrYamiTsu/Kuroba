<script setup>
import { ref, onMounted, onBeforeUnmount, watch } from 'vue';
import { HOME_HTML } from '../data/pages-html.js';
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
  <div ref="rootEl" v-html="HOME_HTML"></div>
</template>
