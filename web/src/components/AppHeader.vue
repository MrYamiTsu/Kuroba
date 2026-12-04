<script setup>
import { useI18n } from '../composables/useI18n.js';
import { KUROBA_V_VERSION } from '../utils/version.js';

const { t } = useI18n();
</script>

<template>
  <header class="site-header">
    <RouterLink to="/" class="brand">
      <img src="/assets/kuroba.png" alt="Kuroba Logo" class="logo" />
      <span class="brand-name">Kuroba</span>
      <span class="version-badge">{{ KUROBA_V_VERSION }}</span>
    </RouterLink>

    <nav class="main-nav">
      <RouterLink to="/" class="nav-link" exact-active-class="active">{{ t('nav.home', 'Home') }}</RouterLink>
      <RouterLink to="/docs" class="nav-link" active-class="active">{{ t('nav.docs', 'Documentation') }}</RouterLink>
      <RouterLink to="/learn" class="nav-link" active-class="active">{{ t('nav.learn', 'Learn') }}</RouterLink>
      <RouterLink to="/playground" class="nav-link" active-class="active">{{ t('nav.playground', 'Playground ▶') }}</RouterLink>
    </nav>
  </header>
</template>
