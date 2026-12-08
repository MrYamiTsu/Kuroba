<script setup>
import { useI18n } from '../composables/useI18n.js';
import { KUROBA_V_VERSION } from '../utils/version.js';

const { lang, supported, setLang, t } = useI18n();
</script>

<template>
  <footer class="site-footer">
    <div class="footer-inner">
      <div class="footer-grid">
        <div class="footer-col footer-brand-col">
          <div class="footer-brand">
            <img src="/assets/kuroba.png" alt="Kuroba Logo" class="footer-logo" />
            <span class="footer-brand-name">Kuroba</span>
          </div>
          <p class="footer-desc">
            {{ t('footer.desc', 'A lightweight, zero-dependency interpreted language with a high-performance Native C Engine and Web VM.') }}
          </p>
          <div class="footer-version">Active Core: {{ KUROBA_V_VERSION }}</div>
        </div>

        <div class="footer-col">
          <h4>{{ t('footer.lang', 'Language') }}</h4>
          <ul class="footer-links">
            <li><RouterLink to="/">{{ t('nav.home', 'Home') }}</RouterLink></li>
            <li><RouterLink to="/docs">{{ t('nav.docs', 'Documentation') }}</RouterLink></li>
            <li><RouterLink to="/learn">{{ t('nav.learn', 'Learn') }}</RouterLink></li>
            <li><RouterLink to="/playground">{{ t('nav.playground', 'Playground ▶') }}</RouterLink></li>
          </ul>
        </div>

        <div class="footer-col">
          <h4>{{ t('footer.project', 'Project') }}</h4>
          <ul class="footer-links">
            <li><RouterLink to="/about">{{ t('nav.about', 'About') }}</RouterLink></li>
            <li><RouterLink to="/updates">{{ t('nav.updates', 'Update Log') }}</RouterLink></li>
            <li><RouterLink to="/docs#errors">{{ t('footer.errors', 'Error Diagnostics') }}</RouterLink></li>
          </ul>
        </div>

        <div class="footer-col">
          <h4>{{ t('footer.community', 'Community') }}</h4>
          <ul class="footer-links">
            <li><a href="https://github.com/MrYamiTsu/Kuroba" target="_blank" rel="noopener noreferrer">{{ t('footer.github', 'GitHub Repository ↗') }}</a></li>
            <li><a href="https://github.com/MrYamiTsu/Kuroba/issues" target="_blank" rel="noopener noreferrer">{{ t('footer.issues', 'Report an Issue ↗') }}</a></li>
            <li><a href="https://github.com/MrYamiTsu/Kuroba/releases" target="_blank" rel="noopener noreferrer">{{ t('footer.releases', 'Releases ↗') }}</a></li>
            <li><a href="https://github.com/MrYamiTsu/Kuroba/blob/main/LICENSE" target="_blank" rel="noopener noreferrer">{{ t('footer.license', 'MIT License ↗') }}</a></li>
          </ul>
        </div>
      </div>

      <div class="footer-bottom">
        <span>{{ t('footer.copy', 'Kuroba (KRB) • Created by MrYamiTsu • MIT Licensed') }}</span>
        <span class="footer-bottom-meta">{{ t('footer.meta', 'Native C Engine & Web VM • Zero External Dependencies') }}</span>
        <select
          id="krb-lang-switcher"
          class="lang-switcher"
          aria-label="Language"
          :value="lang"
          @change="setLang($event.target.value)"
        >
          <option v-for="l in supported" :key="l.code" :value="l.code">
            {{ l.label }} · {{ l.name }}
          </option>
        </select>
      </div>
    </div>
  </footer>
</template>
