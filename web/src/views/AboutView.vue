<script setup>
import { ref, onMounted, watch } from 'vue';
import { ABOUT_HTML } from '../data/pages-html.js';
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
  <div ref="rootEl" v-html="ABOUT_HTML"></div>
</template>
