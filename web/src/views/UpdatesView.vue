<script setup>
import { ref, onMounted, watch } from 'vue';
import { UPDATES_HTML } from '../data/pages-html.js';
import { highlightKuroba } from '../utils/highlight.js';
import { useI18n } from '../composables/useI18n.js';

const rootEl = ref(null);
const { rev, t, applyI18nToContainer } = useI18n();

onMounted(() => {
  const root = rootEl.value;
  if (!root) return;
  applyI18nToContainer(root, 'updates');

  root.querySelectorAll('pre code').forEach(codeBlock => {
    const rawCode = codeBlock.textContent.trim();
    const pre = codeBlock.parentElement;
    const customTitle = codeBlock.dataset.title || 'kuroba';
    codeBlock.innerHTML = highlightKuroba(rawCode);

    const card = document.createElement('div');
    card.className = 'doc-code-card';
    card.style.margin = '1rem 0 0.5rem';

    const header = document.createElement('div');
    header.className = 'doc-code-header';

    const title = document.createElement('div');
    title.className = 'doc-code-title';
    title.innerHTML = `<span class="badge-dot"></span><span>${customTitle}</span>`;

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

    const runLink = document.createElement('a');
    runLink.className = 'doc-btn-run';
    runLink.setAttribute('data-i18n', 'btn.runPlayground');
    runLink.textContent = t('btn.runPlayground', 'Run in Playground ▶');
    runLink.href = `#/playground?code=${encodeURIComponent(rawCode)}`;

    actions.appendChild(copyBtn);
    actions.appendChild(runLink);
    header.appendChild(title);
    header.appendChild(actions);

    pre.classList.add('doc-code-pre');
    pre.parentNode.insertBefore(card, pre);
    card.appendChild(header);
    card.appendChild(pre);
  });

  const cards = Array.from(root.querySelectorAll('.roadmap-card'));
  const filterBtns = root.querySelectorAll('.roadmap-filter-btn');
  const toggleAllBtn = root.querySelector('#btn-toggle-completed');

  cards.forEach(card => {
    card.querySelector('.roadmap-card-header')?.addEventListener('click', () => {
      card.classList.toggle('collapsed');
    });
  });

  filterBtns.forEach(btn => {
    btn.addEventListener('click', () => {
      filterBtns.forEach(b => b.classList.remove('active'));
      btn.classList.add('active');
      const filter = btn.dataset.filter;
      cards.forEach(c => {
        c.style.display = (filter === 'all' || filter === c.dataset.version) ? 'block' : 'none';
      });
    });
  });

  let allExpanded = false;
  toggleAllBtn?.addEventListener('click', () => {
    allExpanded = !allExpanded;
    cards.forEach(c => {
      if (allExpanded) c.classList.remove('collapsed');
      else if (c.dataset.version !== 'v111') c.classList.add('collapsed');
    });
    toggleAllBtn.textContent = allExpanded
      ? t('updates.collapseAll', 'Collapse Older Logs', null, 'updates')
      : t('updates.expandAll', 'Expand All Logs', null, 'updates');
  });
});

watch(rev, () => {
  if (rootEl.value) applyI18nToContainer(rootEl.value, 'updates');
});
</script>

<template>
  <div ref="rootEl" v-html="UPDATES_HTML"></div>
</template>
