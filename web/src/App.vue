<script setup>
import { watch } from 'vue';
import { useRoute } from 'vue-router';
import AppHeader from './components/AppHeader.vue';
import AppFooter from './components/AppFooter.vue';
import { useI18n } from './composables/useI18n.js';

const route = useRoute();
const { rev, t } = useI18n();

watch(
  () => [route.fullPath, rev.value],
  () => {
    document.body.className = route.meta?.bodyClass || '';
    const page = route.meta?.page || 'index';
    document.title = t('page.title', route.meta?.title || 'Kuroba', null, page);
  },
  { immediate: true }
);
</script>

<template>
  <AppHeader />
  <RouterView />
  <AppFooter v-if="!route.meta?.fullscreen" />
</template>
