<script setup>
import { ref, computed, watch, onMounted, onBeforeUnmount, nextTick } from 'vue';
import { useRoute } from 'vue-router';
import docsData from '../data/docs.json';
import CodeCard from '../components/CodeCard.vue';
import { useI18n } from '../composables/useI18n.js';

const route = useRoute();
const { rev, t, tHtml, applyI18nToContainer } = useI18n();

const guideIds = docsData.sections.filter(s => s.scope === 'guide').map(s => s.id);
const libIds = docsData.sections.filter(s => s.scope === 'libraries').map(s => s.id);

const activeScope = ref('guide');
const activeId = ref(guideIds[0] || 'quickstart');
const lastGuideId = ref(guideIds[0] || 'quickstart');
const lastLibId = ref(libIds[0] || 'std-math');
const searchQuery = ref('');
const selectedResultIdx = ref(0);
const mobileOpen = ref(false);
const collapsedGroups = ref({});
const searchInputRef = ref(null);
const articleRef = ref(null);

const activeSection = computed(() =>
  docsData.sections.find(s => s.id === activeId.value) || docsData.sections[0]
);

const activeGroupLabel = computed(() => {
  const groups = activeScope.value === 'guide' ? docsData.guideGroups : docsData.libraryGroups;
  const g = groups.find(gr => gr.items.some(it => it.id === activeId.value));
  if (!g) return '';
  return stripHtml(g.i18n ? t(g.i18n, g.label, null, 'docs') : g.label);
});

const sectionToc = computed(() => {
  void rev.value;
  const sec = activeSection.value;
  if (!sec || !sec.blocks) return [];
  const items = [];
  sec.blocks.forEach((blk, bi) => {
    if (blk.type === 'h3') {
      const text = stripHtml(blk.i18n ? t(blk.i18n, blk.html, null, 'docs') : blk.html);
      if (text) items.push({ text, blockIdx: bi });
    }
  });
  return items;
});

function scrollToBlock(bi) {
  const el = articleRef.value?.querySelector(`[data-block-idx="${bi}"]`);
  if (el) el.scrollIntoView({ behavior: 'smooth', block: 'start' });
}

const currentGroups = computed(() =>
  activeScope.value === 'guide' ? docsData.guideGroups : docsData.libraryGroups
);

function stripHtml(html) {
  return String(html || '').replace(/<[^>]+>/g, ' ').replace(/&amp;/g, '&').replace(/&lt;/g, '<').replace(/&gt;/g, '>').replace(/&quot;/g, '"').replace(/\s+/g, ' ').trim();
}

function escapeHtml(str) {
  return String(str).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
}

function highlightMatch(text, tokens) {
  let safe = escapeHtml(text);
  for (const tok of tokens) {
    if (!tok) continue;
    const esc = tok.replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
    safe = safe.replace(new RegExp(`(${esc})`, 'gi'), '<mark>$1</mark>');
  }
  return safe;
}

const searchIndex = computed(() => {
  void rev.value;
  return docsData.sections.map(sec => {
    const title = stripHtml(sec.titleI18n ? t(sec.titleI18n, sec.title, null, 'docs') : sec.title);
    const headings = [];
    const chunks = [];
    (sec.blocks || []).forEach((blk, bi) => {
      if (blk.type === 'h3' || blk.type === 'h4') {
        const text = stripHtml(blk.i18n ? t(blk.i18n, blk.html, null, 'docs') : blk.html);
        if (text) headings.push({ text, lower: text.toLowerCase(), blockIdx: bi });
      } else if (blk.type === 'p') {
        const text = stripHtml(blk.i18n ? t(blk.i18n, blk.html, null, 'docs') : blk.html);
        if (text) chunks.push({ text, lower: text.toLowerCase(), blockIdx: bi });
      } else if (blk.type === 'ul' || blk.type === 'ol') {
        (blk.items || []).forEach(li => {
          const text = stripHtml(li.i18n ? t(li.i18n, li.html, null, 'docs') : li.html);
          if (text) chunks.push({ text, lower: text.toLowerCase(), blockIdx: bi });
        });
      } else if (blk.type === 'code' && blk.code) {
        const text = blk.code.replace(/\s+/g, ' ').trim();
        chunks.push({ text, lower: text.toLowerCase(), blockIdx: bi, isCode: true });
      } else if (blk.type === 'html' && blk.html) {
        const text = stripHtml(blk.html);
        if (text) chunks.push({ text, lower: text.toLowerCase(), blockIdx: bi });
      }
    });
    const fullLower = [
      sec.id.toLowerCase(),
      title.toLowerCase(),
      ...headings.map(h => h.lower),
      ...chunks.map(c => c.lower)
    ].join(' ');
    return { id: sec.id, scope: sec.scope, title, titleLower: title.toLowerCase(), headings, chunks, fullLower };
  });
});

const searchTokens = computed(() =>
  searchQuery.value.trim().toLowerCase().split(/\s+/).filter(Boolean)
);

const searchResults = computed(() => {
  const tokens = searchTokens.value;
  if (!tokens.length) return [];
  const fullQ = tokens.join(' ');
  const results = [];

  for (const entry of searchIndex.value) {
    if (!tokens.every(tok => entry.fullLower.includes(tok))) continue;

    let score = 0;
    let snippet = '';
    let matchBlockIdx = null;

    if (entry.titleLower === fullQ || entry.id === fullQ) score += 100;
    else if (entry.titleLower.includes(fullQ)) score += 60;
    else if (tokens.every(tok => entry.titleLower.includes(tok) || entry.id.includes(tok))) score += 40;

    const matchedHeading =
      entry.headings.find(h => h.lower.includes(fullQ)) ||
      entry.headings.find(h => tokens.every(tok => h.lower.includes(tok))) ||
      entry.headings.find(h => tokens.some(tok => h.lower.includes(tok)));

    if (matchedHeading) {
      score += matchedHeading.lower.includes(fullQ) ? 35 : 20;
      snippet = matchedHeading.text;
      matchBlockIdx = matchedHeading.blockIdx;
    } else {
      const matchedChunk =
        entry.chunks.find(c => c.lower.includes(fullQ)) ||
        entry.chunks.find(c => tokens.every(tok => c.lower.includes(tok))) ||
        entry.chunks.find(c => tokens.some(tok => c.lower.includes(tok)));
      if (matchedChunk) {
        score += matchedChunk.isCode ? 10 : 12;
        const pos = matchedChunk.lower.indexOf(tokens[0]);
        const start = Math.max(0, pos - 28);
        const end = Math.min(matchedChunk.text.length, start + 96);
        snippet = (start > 0 ? '…' : '') + matchedChunk.text.slice(start, end) + (end < matchedChunk.text.length ? '…' : '');
        matchBlockIdx = matchedChunk.blockIdx;
      }
    }

    results.push({
      id: entry.id,
      scope: entry.scope,
      titleHtml: highlightMatch(entry.title, tokens),
      snippetHtml: snippet ? highlightMatch(snippet, tokens) : '',
      matchBlockIdx,
      score
    });
  }

  return results.sort((a, b) => b.score - a.score);
});

watch(searchQuery, () => {
  selectedResultIdx.value = 0;
});

function selectResult(res) {
  showSection(res.id, res.matchBlockIdx);
}

function clearSearch() {
  searchQuery.value = '';
  searchInputRef.value?.focus();
}

function onSearchKeyDown(e) {
  const list = searchResults.value;
  if (e.key === 'Escape') {
    searchQuery.value = '';
    searchInputRef.value?.blur();
    return;
  }
  if (!list.length) return;
  if (e.key === 'ArrowDown') {
    e.preventDefault();
    selectedResultIdx.value = (selectedResultIdx.value + 1) % list.length;
  } else if (e.key === 'ArrowUp') {
    e.preventDefault();
    selectedResultIdx.value = (selectedResultIdx.value - 1 + list.length) % list.length;
  } else if (e.key === 'Enter') {
    e.preventDefault();
    const res = list[selectedResultIdx.value] || list[0];
    if (res) selectResult(res);
  }
}

const scopeList = computed(() => (activeScope.value === 'guide' ? guideIds : libIds));
const activeIdx = computed(() => scopeList.value.indexOf(activeId.value));
const prevSection = computed(() =>
  activeIdx.value > 0 ? docsData.sections.find(s => s.id === scopeList.value[activeIdx.value - 1]) : null
);
const nextSection = computed(() =>
  activeIdx.value >= 0 && activeIdx.value < scopeList.value.length - 1
    ? docsData.sections.find(s => s.id === scopeList.value[activeIdx.value + 1])
    : null
);

function setScope(scope) {
  activeScope.value = scope;
  showSection(scope === 'guide' ? lastGuideId.value : lastLibId.value);
}

function showSection(id, targetBlockIdx = null) {
  const sec = docsData.sections.find(s => s.id === id);
  if (!sec) return;
  activeScope.value = sec.scope;
  activeId.value = sec.id;
  if (sec.scope === 'guide') lastGuideId.value = sec.id;
  else lastLibId.value = sec.id;
  mobileOpen.value = false;
  nextTick(() => {
    if (articleRef.value) applyI18nToContainer(articleRef.value, 'docs');
    if (targetBlockIdx !== null && articleRef.value) {
      const targetEl = articleRef.value.querySelector(`[data-block-idx="${targetBlockIdx}"]`);
      if (targetEl) {
        targetEl.scrollIntoView({ behavior: 'smooth', block: 'center' });
        return;
      }
    }
    window.scrollTo({ top: 0, behavior: 'smooth' });
  });
}

function onKeyDown(e) {
  const tag = document.activeElement?.tagName;
  if (e.ctrlKey || e.metaKey || e.altKey) return;
  if (tag === 'INPUT' || tag === 'TEXTAREA' || tag === 'SELECT' || document.activeElement?.isContentEditable) return;

  if (e.key === '/') {
    e.preventDefault();
    searchInputRef.value?.focus();
    return;
  }

  const k = e.key.length === 1 ? e.key.toLowerCase() : e.key;
  if (k === 'a' || k === 'w' || k === 'ArrowUp' || k === 'ArrowLeft' || k === 'Backspace') {
    if (prevSection.value) {
      e.preventDefault();
      showSection(prevSection.value.id);
    }
  } else if (k === 'd' || k === 's' || k === 'ArrowDown' || k === 'ArrowRight' || k === ' ') {
    if (nextSection.value) {
      e.preventDefault();
      showSection(nextSection.value.id);
    }
  }
}

watch([rev, activeId], () => {
  nextTick(() => {
    if (articleRef.value) applyI18nToContainer(articleRef.value, 'docs');
  });
});

onMounted(() => {
  const hash = (route.hash || '').replace(/^#/, '');
  if (hash && docsData.sections.some(s => s.id === hash)) {
    showSection(hash);
  } else {
    nextTick(() => {
      if (articleRef.value) applyI18nToContainer(articleRef.value, 'docs');
    });
  }
  window.addEventListener('keydown', onKeyDown);
});

onBeforeUnmount(() => {
  window.removeEventListener('keydown', onKeyDown);
});
</script>

<template>
  <div class="docs-layout">
    <aside class="docs-sidebar" :class="{ 'mobile-open': mobileOpen }">
      <div class="docs-sidebar-top">
        <div class="docs-search">
          <svg class="docs-search-icon" viewBox="0 0 20 20" fill="none" aria-hidden="true">
            <circle cx="9" cy="9" r="6" stroke="currentColor" stroke-width="1.8" />
            <path d="M13.5 13.5L17.5 17.5" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" />
          </svg>
          <input
            ref="searchInputRef"
            v-model="searchQuery"
            type="text"
            :placeholder="t('docs.attr.1', 'Search docs...', null, 'docs')"
            @keydown="onSearchKeyDown"
          />
          <button
            v-if="searchQuery"
            type="button"
            class="docs-search-clear"
            aria-label="Clear search"
            @click="clearSearch"
          >&times;</button>
          <kbd v-else class="docs-search-kbd">/</kbd>
        </div>

        <div v-if="!searchTokens.length" class="docs-scope-switcher" role="tablist">
          <button
            class="docs-scope-btn"
            :class="{ active: activeScope === 'guide' }"
            type="button"
            @click="setScope('guide')"
          >
            <span>{{ t('docs.t.3', 'Guide', null, 'docs') }}</span>
          </button>
          <button
            class="docs-scope-btn"
            :class="{ active: activeScope === 'libraries' }"
            type="button"
            @click="setScope('libraries')"
          >
            <span>{{ t('docs.t.4', 'Libraries', null, 'docs') }}</span>
          </button>
        </div>

        <button class="docs-mobile-menu-btn" type="button" @click="mobileOpen = !mobileOpen">
          <span>{{ activeScope === 'guide' ? `Browse Chapters (${guideIds.length})` : `Browse Modules (${libIds.length})` }}</span>
          <span class="docs-mobile-chevron">▾</span>
        </button>
      </div>

      <div class="docs-sidebar-nav-scope">
        <template v-if="searchTokens.length">
          <div class="docs-search-meta">
            {{ searchResults.length }} {{ searchResults.length === 1 ? 'result' : 'results' }}
          </div>
          <div v-if="searchResults.length" class="docs-search-results">
            <a
              v-for="(res, rIdx) in searchResults"
              :key="res.id"
              :href="'#' + res.id"
              class="docs-search-item"
              :class="{ active: activeId === res.id, selected: rIdx === selectedResultIdx }"
              @mouseenter="selectedResultIdx = rIdx"
              @click.prevent="selectResult(res)"
            >
              <div class="docs-search-item-head">
                <span class="docs-search-item-title" v-html="res.titleHtml"></span>
                <span class="docs-search-scope-tag">{{ res.scope === 'libraries' ? 'Lib' : 'Guide' }}</span>
              </div>
              <div v-if="res.snippetHtml" class="docs-search-item-snippet" v-html="res.snippetHtml"></div>
            </a>
          </div>
          <div v-else class="docs-search-empty">
            No match for <code>{{ searchQuery.trim() }}</code>
          </div>
        </template>

        <template v-else>
          <div
            v-for="group in currentGroups"
            :key="group.id"
            class="docs-group"
            :class="{ collapsed: collapsedGroups[group.id] }"
          >
            <div class="docs-group-label" @click="collapsedGroups[group.id] = !collapsedGroups[group.id]">
              <span v-html="group.i18n ? tHtml(group.i18n, group.label, 'docs') : group.label"></span>
              <span class="docs-group-toggle">▾</span>
            </div>
            <a
              v-for="item in group.items"
              :key="item.id"
              :href="'#' + item.id"
              class="docs-item-link"
              :class="{ active: activeId === item.id }"
              @click.prevent="showSection(item.id)"
              v-html="item.i18n ? tHtml(item.i18n, item.label, 'docs') : item.label"
            ></a>
          </div>
        </template>
      </div>
    </aside>

    <main class="docs-content">
      <div class="docs-main-wrap">
      <article ref="articleRef" class="docs-article-body" v-if="activeSection">
        <div class="docs-breadcrumb">
          <span>{{ activeScope === 'libraries' ? t('docs.t.4', 'Libraries', null, 'docs') : t('docs.t.3', 'Guide', null, 'docs') }}</span>
          <template v-if="activeGroupLabel">
            <span class="docs-breadcrumb-sep">/</span>
            <span>{{ activeGroupLabel }}</span>
          </template>
        </div>
        <section :id="activeSection.id">
          <h2 v-if="activeSection.scope !== 'libraries'" v-html="activeSection.titleI18n ? tHtml(activeSection.titleI18n, activeSection.title, 'docs') : activeSection.title"></h2>

          <template v-for="(blk, bi) in activeSection.blocks" :key="bi">
            <h3 v-if="blk.type === 'h3'" :data-block-idx="bi" v-html="blk.i18n ? tHtml(blk.i18n, blk.html, 'docs') : blk.html"></h3>
            <h4 v-else-if="blk.type === 'h4'" :data-block-idx="bi" v-html="blk.i18n ? tHtml(blk.i18n, blk.html, 'docs') : blk.html"></h4>
            <p v-else-if="blk.type === 'p'" :data-block-idx="bi" v-html="blk.i18n ? tHtml(blk.i18n, blk.html, 'docs') : blk.html"></p>
            <CodeCard
              v-else-if="blk.type === 'code'"
              :data-block-idx="bi"
              :code="blk.code"
              :lang="blk.lang || 'kuroba'"
              :title="blk.title || ''"
            />
            <ul v-else-if="blk.type === 'ul'" :data-block-idx="bi">
              <li v-for="(li, liIdx) in blk.items" :key="liIdx" v-html="li.i18n ? tHtml(li.i18n, li.html, 'docs') : li.html"></li>
            </ul>
            <ol v-else-if="blk.type === 'ol'" :data-block-idx="bi">
              <li v-for="(li, liIdx) in blk.items" :key="liIdx" v-html="li.i18n ? tHtml(li.i18n, li.html, 'docs') : li.html"></li>
            </ol>
            <div v-else-if="blk.type === 'html'" :data-block-idx="bi" v-html="blk.html"></div>
          </template>

          <nav class="docs-chapter-nav">
            <a v-if="prevSection" class="docs-nav-card prev" :href="'#' + prevSection.id" @click.prevent="showSection(prevSection.id)">
              <span class="docs-nav-sub">{{ t(activeScope === 'libraries' ? 'docs.nav.prevModule' : 'docs.nav.prevChapter', activeScope === 'libraries' ? '← Previous Module' : '← Previous Chapter', null, 'docs') }}</span>
              <span class="docs-nav-title" v-html="prevSection.titleI18n ? tHtml(prevSection.titleI18n, prevSection.title, 'docs') : prevSection.title"></span>
            </a>
            <a v-else-if="activeScope === 'libraries'" class="docs-nav-card prev" href="#quickstart" @click.prevent="setScope('guide')">
              <span class="docs-nav-sub">{{ t('docs.nav.returnGuide', '← Return to Curriculum', null, 'docs') }}</span>
              <span class="docs-nav-title">{{ t('docs.nav.guideTour', 'Language Guide Tour', null, 'docs') }}</span>
            </a>
            <div v-else></div>

            <a v-if="nextSection" class="docs-nav-card next" :href="'#' + nextSection.id" @click.prevent="showSection(nextSection.id)">
              <span class="docs-nav-sub">{{ t(activeScope === 'libraries' ? 'docs.nav.nextModule' : 'docs.nav.nextChapter', activeScope === 'libraries' ? 'Next Module →' : 'Next Chapter →', null, 'docs') }}</span>
              <span class="docs-nav-title" v-html="nextSection.titleI18n ? tHtml(nextSection.titleI18n, nextSection.title, 'docs') : nextSection.title"></span>
            </a>
            <a v-else-if="activeScope === 'guide'" class="docs-nav-card next" href="#std-math" @click.prevent="setScope('libraries')">
              <span class="docs-nav-sub">{{ t('docs.nav.nextRealm', 'Next Realm →', null, 'docs') }}</span>
              <span class="docs-nav-title">{{ t('docs.nav.exploreLibs', 'Explore Standard Libraries (Std)', null, 'docs') }}</span>
            </a>
            <RouterLink v-else class="docs-nav-card next" to="/playground">
              <span class="docs-nav-sub">{{ t('docs.nav.practiceIde', 'Practice in Interactive IDE →', null, 'docs') }}</span>
              <span class="docs-nav-title">{{ t('docs.nav.openPlayground', 'Open Web Playground ▶', null, 'docs') }}</span>
            </RouterLink>
          </nav>
        </section>
      </article>

      <aside v-if="sectionToc.length >= 2" class="docs-toc" aria-label="On this page">
        <div class="docs-toc-title">On this page</div>
        <nav class="docs-toc-list">
          <a
            v-for="item in sectionToc"
            :key="item.blockIdx"
            href="#"
            class="docs-toc-link"
            @click.prevent="scrollToBlock(item.blockIdx)"
          >{{ item.text }}</a>
        </nav>
      </aside>
      </div>
    </main>
  </div>
</template>
