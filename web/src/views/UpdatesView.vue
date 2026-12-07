<script setup>
import { ref, computed } from 'vue';
import updatesData from '../data/updates.json';
import CodeCard from '../components/CodeCard.vue';
import { useI18n } from '../composables/useI18n.js';
import { KUROBA_V_VERSION } from '../utils/version.js';

const { t, tHtml } = useI18n();

const activeFilter = ref('all');
const allExpanded = ref(false);
const collapsedMap = ref(
  Object.fromEntries(updatesData.releases.map(r => [r.version, !!r.collapsed]))
);

const visibleReleases = computed(() =>
  activeFilter.value === 'all'
    ? updatesData.releases
    : updatesData.releases.filter(r => r.filter === activeFilter.value)
);

function toggleCard(version) {
  collapsedMap.value[version] = !collapsedMap.value[version];
}

function toggleAll() {
  allExpanded.value = !allExpanded.value;
  updatesData.releases.forEach(r => {
    collapsedMap.value[r.version] = allExpanded.value ? false : !r.isActive;
  });
}
</script>

<template>
  <main class="roadmap-container">
    <div class="roadmap-hero">
      <div class="section-label">{{ t('updates.t.1', 'RELEASE TIMELINE & ENGINE LOG', null, 'updates') }}</div>
      <h1>{{ t('updates.t.2', 'Kuroba Update Log', null, 'updates') }}</h1>
      <p class="roadmap-hero-lead">
        {{ t('updates.t.3', 'Chronological release history and engine changelog. Every syntax addition, runtime enhancement, and bug fix documented directly from the codebase.', null, 'updates') }}
      </p>
    </div>

    <section class="roadmap-overview-card">
      <div class="roadmap-stats-row">
        <div class="roadmap-stat-group">
          <div class="roadmap-stat-item">
            <span class="roadmap-stat-value moss">{{ KUROBA_V_VERSION }}</span>
            <span class="roadmap-stat-label">{{ t('updates.t.5', 'Current Version', null, 'updates') }}</span>
          </div>
          <div class="roadmap-stat-item">
            <span class="roadmap-stat-value">{{ updatesData.releases.length }} {{ t('updates.t.6', '11 Releases', null, 'updates').replace(/^\d+\s*/, '') }}</span>
            <span class="roadmap-stat-label">{{ t('updates.t.7', 'Shipped Cycles', null, 'updates') }}</span>
          </div>
          <div class="roadmap-stat-item">
            <span class="roadmap-stat-value sand">{{ t('updates.t.8', 'Native C', null, 'updates') }}</span>
            <span class="roadmap-stat-label">{{ t('updates.t.9', 'Compiled Standalone CLI', null, 'updates') }}</span>
          </div>
          <div class="roadmap-stat-item">
            <span class="roadmap-stat-value">{{ t('updates.t.10', 'C + Web', null, 'updates') }}</span>
            <span class="roadmap-stat-label">{{ t('updates.t.11', 'Dual Runtime Architecture', null, 'updates') }}</span>
          </div>
        </div>
      </div>
    </section>

    <div class="roadmap-controls">
      <div class="roadmap-filters" role="group">
        <button
          v-for="f in updatesData.filters"
          :key="f.id"
          class="roadmap-filter-btn"
          :class="{ active: activeFilter === f.id }"
          @click="activeFilter = f.id"
        >
          {{ f.i18n ? t(f.i18n, f.label, null, 'updates') : f.label }}
        </button>
      </div>
      <button class="roadmap-toggle-completed" @click="toggleAll">
        {{ allExpanded ? t('updates.collapseAll', 'Collapse Older Logs', null, 'updates') : t('updates.expandAll', 'Expand All Logs', null, 'updates') }}
      </button>
    </div>

    <div class="roadmap-list">
      <article
        v-for="rel in visibleReleases"
        :key="rel.version"
        class="roadmap-card"
        :class="{ 'is-active': rel.isActive, collapsed: collapsedMap[rel.version] }"
      >
        <div class="roadmap-card-header" @click="toggleCard(rel.version)">
          <div class="roadmap-card-title-wrap">
            <span class="roadmap-version-pill">{{ rel.version }}</span>
            <span class="roadmap-card-title" v-html="rel.titleI18n ? tHtml(rel.titleI18n, rel.title, 'updates') : rel.title"></span>
            <span v-if="rel.badge" class="roadmap-status-badge" :class="rel.badgeClass">
              {{ rel.badgeI18n ? t(rel.badgeI18n, rel.badge, null, 'updates') : rel.badge }}
            </span>
          </div>
          <div class="roadmap-card-meta">
            <span class="roadmap-chevron">▾</span>
          </div>
        </div>

        <div class="roadmap-card-body">
          <div v-if="rel.tags.length" class="log-tag-list">
            <span v-for="(tag, ti) in rel.tags" :key="ti" class="log-tag" :class="tag.kind">
              {{ tag.i18n ? t(tag.i18n, tag.text, null, 'updates') : tag.text }}
            </span>
          </div>

          <div v-if="rel.paragraphs.length" class="log-narrative">
            <p v-for="(p, pi) in rel.paragraphs" :key="pi" v-html="p.i18n ? tHtml(p.i18n, p.html, 'updates') : p.html"></p>
          </div>

          <div v-if="rel.features.length" class="log-features-grid">
            <div v-for="(feat, fi) in rel.features" :key="fi" class="log-feature-item">
              <span class="log-feature-title" v-html="feat.titleI18n ? tHtml(feat.titleI18n, feat.title, 'updates') : feat.title"></span>
              <p v-html="feat.descI18n ? tHtml(feat.descI18n, feat.desc, 'updates') : feat.desc"></p>
            </div>
          </div>

          <CodeCard
            v-for="(cb, ci) in rel.codeBlocks"
            :key="ci"
            :code="cb.code"
            :title="cb.title"
            style="margin: 1rem 0 0.5rem;"
          />
        </div>
      </article>
    </div>
  </main>
</template>
