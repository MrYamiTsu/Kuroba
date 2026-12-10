<script setup>
import { useI18n } from '../composables/useI18n.js';

const { t } = useI18n();
</script>

<template>
  <header class="site-header">
    <RouterLink to="/" class="brand">
      <img src="/assets/kuroba.png" alt="Kuroba Logo" class="logo" />
      <span class="brand-name">Kuroba</span>
    </RouterLink>

    <nav class="main-nav">
      <RouterLink to="/" class="nav-link" exact-active-class="active">{{ t('nav.home', 'Home') }}</RouterLink>
      <RouterLink to="/docs" class="nav-link" active-class="active">{{ t('nav.docs', 'Documentation') }}</RouterLink>
      <RouterLink to="/learn" class="nav-link" active-class="active">{{ t('nav.learn', 'Learn') }}</RouterLink>
      <RouterLink to="/playground" class="nav-link" active-class="active">{{ t('nav.playground', 'Playground') }}</RouterLink>
      <span class="nav-divider" aria-hidden="true"></span>
      <a
        href="https://github.com/MrYamiTsu/Kuroba"
        target="_blank"
        rel="noopener noreferrer"
        class="nav-icon-link"
        title="GitHub Repository"
        aria-label="GitHub Repository"
      >
        <svg viewBox="0 0 24 24" fill="currentColor" aria-hidden="true">
          <path d="M12 .5C5.65.5.5 5.65.5 12c0 5.08 3.29 9.39 7.86 10.91.57.1.78-.25.78-.55v-1.95c-3.2.7-3.87-1.36-3.87-1.36-.52-1.33-1.28-1.69-1.28-1.69-1.05-.72.08-.7.08-.7 1.16.08 1.77 1.19 1.77 1.19 1.03 1.76 2.7 1.25 3.36.96.1-.75.4-1.25.73-1.54-2.55-.29-5.23-1.28-5.23-5.68 0-1.25.45-2.28 1.18-3.08-.12-.29-.51-1.46.11-3.04 0 0 .97-.31 3.16 1.18a10.98 10.98 0 0 1 5.76 0c2.19-1.49 3.16-1.18 3.16-1.18.62 1.58.23 2.75.11 3.04.74.8 1.18 1.83 1.18 3.08 0 4.41-2.69 5.39-5.25 5.67.41.36.78 1.06.78 2.14v3.17c0 .31.21.66.79.55A11.51 11.51 0 0 0 23.5 12C23.5 5.65 18.35.5 12 .5Z"/>
        </svg>
      </a>
    </nav>
  </header>
</template>
