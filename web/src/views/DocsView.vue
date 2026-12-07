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
const mobileOpen = ref(false);
const collapsedGroups = ref({});
const searchInputRef = ref(null);
const articleRef = ref(null);

const activeSection = computed(() =>
  docsData.sections.find(s => s.id === activeId.value) || docsData.sections[0]
);

const currentGroups = computed(() =>
  activeScope.value === 'guide' ? docsData.guideGroups : docsData.libraryGroups
);

const filteredGroups = computed(() => {
  const q = searchQuery.value.trim().toLowerCase();
  if (!q) return currentGroups.value;
  return currentGroups.value
    .map(g => ({
      ...g,
      items: g.items.filter(it => {
        const lbl = it.i18n ? t(it.i18n, it.label, null, 'docs') : it.label;
        return lbl.toLowerCase().includes(q) || it.id.toLowerCase().includes(q);
      })
    }))
    .filter(g => g.items.length > 0);
});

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

function showSection(id) {
  const sec = docsData.sections.find(s => s.id === id);
  if (!sec) return;
  activeScope.value = sec.scope;
  activeId.value = sec.id;
  if (sec.scope === 'guide') lastGuideId.value = sec.id;
  else lastLibId.value = sec.id;
  mobileOpen.value = false;
  window.scrollTo({ top: 0, behavior: 'smooth' });
  nextTick(() => {
    if (articleRef.value) applyI18nToContainer(articleRef.value, 'docs');
  });
}

function onKeyDown(e) {
  if (e.key === '/' && document.activeElement !== searchInputRef.value && !['INPUT', 'TEXTAREA'].includes(document.activeElement?.tagName)) {
    e.preventDefault();
    searchInputRef.value?.focus();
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
          <input
            ref="searchInputRef"
            v-model="searchQuery"
            type="text"
            :placeholder="t('docs.attr.1', 'Search docs (press / to focus)...', null, 'docs')"
          />
        </div>

        <div class="docs-scope-switcher" role="tablist">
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
        <div
          v-for="group in filteredGroups"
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
      </div>
    </aside>

    <main class="docs-content">
      <article ref="articleRef" class="docs-article-body" v-if="activeSection">
        <section :id="activeSection.id">
          <h2 v-html="activeSection.titleI18n ? tHtml(activeSection.titleI18n, activeSection.title, 'docs') : activeSection.title"></h2>

          <template v-for="(blk, bi) in activeSection.blocks" :key="bi">
            <h3 v-if="blk.type === 'h3'" v-html="blk.i18n ? tHtml(blk.i18n, blk.html, 'docs') : blk.html"></h3>
            <h4 v-else-if="blk.type === 'h4'" v-html="blk.i18n ? tHtml(blk.i18n, blk.html, 'docs') : blk.html"></h4>
            <p v-else-if="blk.type === 'p'" v-html="blk.i18n ? tHtml(blk.i18n, blk.html, 'docs') : blk.html"></p>
            <CodeCard
              v-else-if="blk.type === 'code'"
              :code="blk.code"
              :lang="blk.lang || 'kuroba'"
              :title="blk.title || ''"
            />
            <ul v-else-if="blk.type === 'ul'">
              <li v-for="(li, liIdx) in blk.items" :key="liIdx" v-html="li.i18n ? tHtml(li.i18n, li.html, 'docs') : li.html"></li>
            </ul>
            <ol v-else-if="blk.type === 'ol'">
              <li v-for="(li, liIdx) in blk.items" :key="liIdx" v-html="li.i18n ? tHtml(li.i18n, li.html, 'docs') : li.html"></li>
            </ol>
            <div v-else-if="blk.type === 'html'" v-html="blk.html"></div>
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
              <span class="docs-nav-title">{{ t('docs.nav.exploreLibs', 'Explore Standard Libraries (Std & StdE)', null, 'docs') }}</span>
            </a>
            <RouterLink v-else class="docs-nav-card next" to="/playground">
              <span class="docs-nav-sub">{{ t('docs.nav.practiceIde', 'Practice in Interactive IDE →', null, 'docs') }}</span>
              <span class="docs-nav-title">{{ t('docs.nav.openPlayground', 'Open Web Playground ▶', null, 'docs') }}</span>
            </RouterLink>
          </nav>
        </section>
      </article>
    </main>
  </div>
</template>
