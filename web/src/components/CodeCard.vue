<script setup>
import { ref, computed } from 'vue';
import { highlightKuroba, escHtml } from '../utils/highlight.js';
import { useI18n } from '../composables/useI18n.js';

const props = defineProps({
  code: { type: String, required: true },
  lang: { type: String, default: 'kuroba' },
  title: { type: String, default: '' }
});

const { t } = useI18n();
const copied = ref(false);

const isKuroba = computed(() => props.lang === 'kuroba');
const headerTitle = computed(() => props.title || (isKuroba.value ? 'kuroba' : 'shell'));
const highlighted = computed(() => (isKuroba.value ? highlightKuroba(props.code) : escHtml(props.code)));
const runHref = computed(() => `#/playground?code=${encodeURIComponent(props.code)}`);

function copy() {
  navigator.clipboard.writeText(props.code).then(() => {
    copied.value = true;
    setTimeout(() => { copied.value = false; }, 1800);
  });
}
</script>

<template>
  <div class="doc-code-card">
    <div class="doc-code-header">
      <div class="doc-code-title">
        <span class="badge-dot"></span>
        <span>{{ headerTitle }}</span>
      </div>
      <div class="doc-code-actions">
        <button class="doc-btn-copy" @click="copy">
          {{ copied ? t('btn.copied', '✓ Copied') : t('btn.copy', 'Copy') }}
        </button>
        <a v-if="isKuroba" class="doc-btn-run" :href="runHref">
          {{ t('btn.runPlayground', 'Run in Playground ▶') }}
        </a>
      </div>
    </div>
    <pre class="doc-code-pre"><code v-html="highlighted"></code></pre>
  </div>
</template>
