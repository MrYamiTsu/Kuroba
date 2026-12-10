<script setup>
import { ref, onMounted, watch } from 'vue';
import { useI18n } from '../composables/useI18n.js';

const rootEl = ref(null);
const avatarSrc = ref('https://github.com/MrYamiTsu.png?size=240');
const { rev, applyI18nToContainer } = useI18n();

function onAvatarError() {
  avatarSrc.value = './assets/kuroba.png';
}

onMounted(() => {
  if (rootEl.value) applyI18nToContainer(rootEl.value, 'about');
});

watch(rev, () => {
  if (rootEl.value) applyI18nToContainer(rootEl.value, 'about');
});
</script>

<template>
  <div ref="rootEl">
    <main class="about-container">
      <section class="about-hero">
        <div class="section-label" data-i18n="about.t.1">ABOUT KUROBA</div>
        <h1 data-i18n="about.t.2">Why build a language from scratch?</h1>
        <p data-i18n-html="about.t.3">
          <strong>Kuroba</strong> (literally <em>"Black Feather"</em>) started as a simple dare: build a real programming language from scratch without pulling half the internet into a dependency folder. What began as a weekend experiment quietly snowballed into a standalone C engine, a browser WebAssembly runtime, a VS Code extension, four terminal games, and a suspicious number of late nights negotiating with pointers.
        </p>
      </section>

      <section class="about-creator">
        <img
          :src="avatarSrc"
          alt="MrYamiTsu"
          class="about-avatar"
          loading="lazy"
          @error="onAvatarError"
        />
        <div class="about-creator-info">
          <div class="about-creator-head">
            <h2>MrYamiTsu</h2>
            <span class="about-creator-role" data-i18n="about.t.4">Creator &amp; Lead Maintainer</span>
          </div>
          <p data-i18n="about.t.5">
            Solo developer behind Kuroba. Built an entire language mostly to prove it could ship with zero external dependencies — and partially because existing languages didn't have a black feather as a logo.
          </p>
          <div class="about-creator-links">
            <a href="https://github.com/MrYamiTsu" target="_blank" rel="noopener noreferrer" class="about-link">GitHub @MrYamiTsu ↗</a>
            <a href="https://github.com/MrYamiTsu/Kuroba" target="_blank" rel="noopener noreferrer" class="about-link">Repository ↗</a>
            <a href="https://github.com/MrYamiTsu/Kuroba/issues" target="_blank" rel="noopener noreferrer" class="about-link" data-i18n="about.t.6">Say hi / Report a bug ↗</a>
          </div>
        </div>
      </section>

      <section class="about-pillars">
        <article class="about-pillar">
          <span class="about-pillar-num">01</span>
          <h3 data-i18n="about.t.7">The Name</h3>
          <p data-i18n-html="about.t.8">
            <em>Kuroba</em> means "Black Feather" — light enough to carry anywhere, sharp enough to actually write with. (No, it is not a specialty coffee brand. Yet.)
          </p>
        </article>

        <article class="about-pillar">
          <span class="about-pillar-num">02</span>
          <h3 data-i18n="about.t.9">Allergic to Bloat</h3>
          <p data-i18n="about.t.10">
            No 400 MB runtime, no dependency tree deeper than a dungeon crawl. One self-contained engine you can clone, build, and read from top to bottom without needing a map.
          </p>
        </article>

        <article class="about-pillar">
          <span class="about-pillar-num">03</span>
          <h3 data-i18n="about.t.11">Made to Ship Small Things</h3>
          <p data-i18n="about.t.12">
            Designed for scripts, CLI tools, and terminal games — the kind of side projects you start at 11 PM and actually finish before 2 AM.
          </p>
        </article>
      </section>

      <section class="about-cta-box">
        <div class="about-cta-copy">
          <span class="about-license-tag">MIT LICENSE</span>
          <h3 data-i18n="about.t.24">Open Source &amp; Free to Use</h3>
          <p data-i18n="about.t.25">Inspect the engine, follow every release, or try Kuroba directly in your browser.</p>
        </div>
        <div class="about-cta-actions">
          <a href="#/updates" class="btn-secondary" data-i18n="nav.updates">Update Log</a>
          <a href="#/docs" class="btn-secondary" data-i18n="about.t.26">Documentation</a>
          <a href="#/playground" class="btn-primary" data-i18n="about.t.27">Open Playground</a>
        </div>
      </section>
    </main>
  </div>
</template>
