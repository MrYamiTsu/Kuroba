<script setup>
import { watch, onMounted, onBeforeUnmount } from 'vue';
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

const GLOW_SELECTOR = '.doc-code-card, .hero-code-card, .about-creator, .about-cta-box, .roadmap-card, .roadmap-overview-card, .docs-nav-card, .btn-secondary';
let rafId = 0;
let lastX = -9999;
let lastY = -9999;

function updateGlow() {
  rafId = 0;
  const root = document.documentElement;
  root.style.setProperty('--mx', `${lastX}px`);
  root.style.setProperty('--my', `${lastY}px`);

  const els = document.querySelectorAll(GLOW_SELECTOR);
  const pad = 160;
  for (let i = 0; i < els.length; i++) {
    const el = els[i];
    const r = el.getBoundingClientRect();
    const near = lastX >= r.left - pad && lastX <= r.right + pad && lastY >= r.top - pad && lastY <= r.bottom + pad;
    if (near) {
      el.style.setProperty('--rx', `${lastX - r.left}px`);
      el.style.setProperty('--ry', `${lastY - r.top}px`);
      if (el.dataset.glow !== '1') el.dataset.glow = '1';
    } else if (el.dataset.glow) {
      delete el.dataset.glow;
    }
  }
}

function onPointerMove(e) {
  if (e.pointerType && e.pointerType !== 'mouse') return;
  lastX = e.clientX;
  lastY = e.clientY;
  if (!rafId) rafId = requestAnimationFrame(updateGlow);
}

function onPointerLeave() {
  lastX = -9999;
  lastY = -9999;
  if (!rafId) rafId = requestAnimationFrame(updateGlow);
}

onMounted(() => {
  window.addEventListener('pointermove', onPointerMove, { passive: true });
  document.addEventListener('mouseleave', onPointerLeave, { passive: true });
});

onBeforeUnmount(() => {
  window.removeEventListener('pointermove', onPointerMove);
  document.removeEventListener('mouseleave', onPointerLeave);
  if (rafId) cancelAnimationFrame(rafId);
});
</script>

<template>
  <div class="cursor-glow" aria-hidden="true"></div>
  <AppHeader />
  <RouterView />
  <AppFooter v-if="!route.meta?.fullscreen" />
</template>
