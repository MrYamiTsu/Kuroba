<script setup>
import { ref, onMounted, onBeforeUnmount, watch } from 'vue';
import { useRoute } from 'vue-router';
import { DOCS_HTML } from '../data/pages-html.js';
import { highlightKuroba } from '../utils/highlight.js';
import { useI18n } from '../composables/useI18n.js';

const rootEl = ref(null);
const route = useRoute();
const { rev, t, applyI18nToContainer } = useI18n();

let onKeyDown = null;

onMounted(() => {
  const root = rootEl.value;
  if (!root) return;
  applyI18nToContainer(root, 'docs');

  // 1. Highlight & wrap code blocks
  root.querySelectorAll('pre code').forEach(codeBlock => {
    const rawCode = codeBlock.textContent.trim();
    const pre = codeBlock.parentElement;
    const isKuroba = codeBlock.classList.contains('language-kuroba') || !codeBlock.className;
    if (isKuroba) codeBlock.innerHTML = highlightKuroba(rawCode);

    const card = document.createElement('div');
    card.className = 'doc-code-card';

    const header = document.createElement('div');
    header.className = 'doc-code-header';

    const title = document.createElement('div');
    title.className = 'doc-code-title';
    title.innerHTML = `<span class="badge-dot"></span><span>${codeBlock.dataset.title || (isKuroba ? 'kuroba' : 'shell')}</span>`;

    const actions = document.createElement('div');
    actions.className = 'doc-code-actions';

    const copyBtn = document.createElement('button');
    copyBtn.className = 'doc-btn-copy';
    copyBtn.setAttribute('data-i18n', 'btn.copy');
    copyBtn.textContent = t('btn.copy', 'Copy');
    copyBtn.addEventListener('click', () => {
      navigator.clipboard.writeText(rawCode).then(() => {
        copyBtn.textContent = t('btn.copied', '✓ Copied');
        setTimeout(() => { copyBtn.textContent = t('btn.copy', 'Copy'); }, 1800);
      });
    });
    actions.appendChild(copyBtn);

    if (isKuroba) {
      const runLink = document.createElement('a');
      runLink.className = 'doc-btn-run';
      runLink.setAttribute('data-i18n', 'btn.runPlayground');
      runLink.textContent = t('btn.runPlayground', 'Run in Playground ▶');
      runLink.href = `#/playground?code=${encodeURIComponent(rawCode)}`;
      actions.appendChild(runLink);
    }

    header.appendChild(title);
    header.appendChild(actions);
    pre.classList.add('doc-code-pre');
    pre.parentNode.insertBefore(card, pre);
    card.appendChild(header);
    card.appendChild(pre);
  });

  // 2. Scope & Section navigation
  const allSections = Array.from(root.querySelectorAll('.docs-article-body > section[id]'));
  const sectionById = {};
  allSections.forEach(s => { sectionById[s.id] = s; });

  const sidebar = root.querySelector('#docs-sidebar');
  const navLinks = Array.from(root.querySelectorAll('.docs-item-link'));
  const btnGuide = root.querySelector('#btn-scope-guide');
  const btnLibs = root.querySelector('#btn-scope-libraries');
  const scopeGuide = root.querySelector('#scope-nav-guide');
  const scopeLibs = root.querySelector('#scope-nav-libraries');
  const searchInput = root.querySelector('#docs-search-input');
  const btnMobile = root.querySelector('#btn-docs-mobile-menu');
  const mobileLabel = root.querySelector('#docs-mobile-menu-label');

  const GUIDE_SECTIONS = allSections.filter(s => !s.id.startsWith('std-') && !s.id.startsWith('stde-')).map(s => s.id);
  const LIBRARY_SECTIONS = allSections.filter(s => s.id.startsWith('std-') || s.id.startsWith('stde-')).map(s => s.id);

  let activeScope = 'guide';
  let lastGuideId = GUIDE_SECTIONS[0] || 'quickstart';
  let lastLibId = LIBRARY_SECTIONS[0] || 'std-math';

  function setScope(scope, autoSelect = false) {
    activeScope = scope;
    btnGuide?.classList.toggle('active', scope === 'guide');
    btnLibs?.classList.toggle('active', scope === 'libraries');
    if (scopeGuide) scopeGuide.style.display = scope === 'guide' ? 'block' : 'none';
    if (scopeLibs) scopeLibs.style.display = scope === 'libraries' ? 'block' : 'none';
    if (mobileLabel) {
      mobileLabel.textContent = scope === 'guide'
        ? `Browse Chapters (${GUIDE_SECTIONS.length})`
        : `Browse Modules (${LIBRARY_SECTIONS.length})`;
    }
    if (autoSelect) {
      showSection(scope === 'guide' ? lastGuideId : lastLibId, true);
    }
  }

  function showSection(id, scrollTop = true) {
    if (!sectionById[id]) return;
    const isLib = LIBRARY_SECTIONS.includes(id);
    if (isLib) lastLibId = id;
    else lastGuideId = id;
    if ((isLib && activeScope !== 'libraries') || (!isLib && activeScope !== 'guide')) {
      setScope(isLib ? 'libraries' : 'guide', false);
    }
    allSections.forEach(s => { s.style.display = s.id === id ? 'block' : 'none'; });
    navLinks.forEach(a => {
      a.classList.toggle('active', a.getAttribute('href') === `#${id}`);
    });
    sidebar?.classList.remove('mobile-open');
    if (scrollTop) window.scrollTo({ top: 0, behavior: 'smooth' });
  }

  btnGuide?.addEventListener('click', () => setScope('guide', true));
  btnLibs?.addEventListener('click', () => setScope('libraries', true));
  btnMobile?.addEventListener('click', () => sidebar?.classList.toggle('mobile-open'));

  root.querySelectorAll('.docs-group-label').forEach(lbl => {
    lbl.addEventListener('click', () => lbl.parentElement?.classList.toggle('collapsed'));
  });

  navLinks.forEach(a => {
    a.addEventListener('click', e => {
      const target = (a.getAttribute('href') || '').replace(/^#/, '');
      if (sectionById[target]) {
        e.preventDefault();
        showSection(target, true);
      }
    });
  });

  // Search filter
  searchInput?.addEventListener('input', () => {
    const q = searchInput.value.trim().toLowerCase();
    navLinks.forEach(a => {
      const match = !q || a.textContent.toLowerCase().includes(q);
      a.style.display = match ? '' : 'none';
    });
  });

  onKeyDown = (e) => {
    if (e.key === '/' && document.activeElement !== searchInput && !['INPUT', 'TEXTAREA'].includes(document.activeElement?.tagName)) {
      e.preventDefault();
      searchInput?.focus();
    }
  };
  window.addEventListener('keydown', onKeyDown);

  // Prev / Next chapter cards
  function getSectionTitle(sec) {
    return sec?.querySelector('h2, h1')?.textContent?.trim() || sec?.id || '';
  }

  function attachNavCards(list, isLib) {
    list.forEach((secId, idx) => {
      const sec = sectionById[secId];
      if (!sec) return;
      const nav = document.createElement('nav');
      nav.className = 'docs-chapter-nav';
      const prevId = idx > 0 ? list[idx - 1] : null;
      const nextId = idx < list.length - 1 ? list[idx + 1] : null;

      if (prevId && sectionById[prevId]) {
        const a = document.createElement('a');
        a.className = 'docs-nav-card prev';
        a.href = `#${prevId}`;
        a.innerHTML = `<span class="docs-nav-sub" data-i18n="${isLib ? 'docs.nav.prevModule' : 'docs.nav.prevChapter'}">${t(isLib ? 'docs.nav.prevModule' : 'docs.nav.prevChapter', isLib ? '← Previous Module' : '← Previous Chapter', null, 'docs')}</span><span class="docs-nav-title">${getSectionTitle(sectionById[prevId])}</span>`;
        a.addEventListener('click', e => { e.preventDefault(); showSection(prevId, true); });
        nav.appendChild(a);
      } else {
        nav.appendChild(document.createElement('div'));
      }

      if (nextId && sectionById[nextId]) {
        const a = document.createElement('a');
        a.className = 'docs-nav-card next';
        a.href = `#${nextId}`;
        a.innerHTML = `<span class="docs-nav-sub" data-i18n="${isLib ? 'docs.nav.nextModule' : 'docs.nav.nextChapter'}">${t(isLib ? 'docs.nav.nextModule' : 'docs.nav.nextChapter', isLib ? 'Next Module →' : 'Next Chapter →', null, 'docs')}</span><span class="docs-nav-title">${getSectionTitle(sectionById[nextId])}</span>`;
        a.addEventListener('click', e => { e.preventDefault(); showSection(nextId, true); });
        nav.appendChild(a);
      } else if (!isLib) {
        const a = document.createElement('a');
        a.className = 'docs-nav-card next';
        a.href = '#std-math';
        a.innerHTML = `<span class="docs-nav-sub" data-i18n="docs.nav.nextRealm">${t('docs.nav.nextRealm', 'Next Realm →', null, 'docs')}</span><span class="docs-nav-title" data-i18n="docs.nav.exploreLibs">${t('docs.nav.exploreLibs', 'Explore Standard Libraries (Std & StdE)', null, 'docs')}</span>`;
        a.addEventListener('click', e => { e.preventDefault(); setScope('libraries', true); });
        nav.appendChild(a);
      } else {
        const a = document.createElement('a');
        a.className = 'docs-nav-card next';
        a.href = '#/playground';
        a.innerHTML = `<span class="docs-nav-sub" data-i18n="docs.nav.practiceIde">${t('docs.nav.practiceIde', 'Practice in Interactive IDE →', null, 'docs')}</span><span class="docs-nav-title" data-i18n="docs.nav.openPlayground">${t('docs.nav.openPlayground', 'Open Web Playground ▶', null, 'docs')}</span>`;
        nav.appendChild(a);
      }
      sec.appendChild(nav);
    });
  }

  attachNavCards(GUIDE_SECTIONS, false);
  attachNavCards(LIBRARY_SECTIONS, true);

  const initHash = (route.hash || '').replace(/^#/, '');
  showSection(sectionById[initHash] ? initHash : (GUIDE_SECTIONS[0] || 'quickstart'), false);
});

watch(rev, () => {
  if (rootEl.value) applyI18nToContainer(rootEl.value, 'docs');
});

onBeforeUnmount(() => {
  if (onKeyDown) window.removeEventListener('keydown', onKeyDown);
});
</script>

<template>
  <div ref="rootEl" v-html="DOCS_HTML"></div>
</template>
