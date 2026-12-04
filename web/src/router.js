import { createRouter, createWebHashHistory } from 'vue-router';
import { ensurePageBundles, t } from './composables/useI18n.js';

import HomeView from './views/HomeView.vue';
import DocsView from './views/DocsView.vue';
import LearnView from './views/LearnView.vue';
import PlaygroundView from './views/PlaygroundView.vue';
import UpdatesView from './views/UpdatesView.vue';
import AboutView from './views/AboutView.vue';

const routes = [
  { path: '/', name: 'home', component: HomeView, meta: { page: 'index', title: 'Kuroba — Lightweight Interpreted Programming Language' } },
  { path: '/docs', name: 'docs', component: DocsView, meta: { page: 'docs', title: 'Technical Documentation — Kuroba', fullscreen: true } },
  { path: '/learn', name: 'learn', component: LearnView, meta: { page: 'learn', title: 'Interactive Learning Manual — Kuroba', fullscreen: true, bodyClass: 'ide-body learn-body' } },
  { path: '/playground', name: 'playground', component: PlaygroundView, meta: { page: 'playground', title: 'Interactive Playground — Kuroba', fullscreen: true, bodyClass: 'ide-body' } },
  { path: '/updates', name: 'updates', component: UpdatesView, meta: { page: 'updates', title: 'Update Log — Kuroba' } },
  { path: '/about', name: 'about', component: AboutView, meta: { page: 'about', title: 'About — Kuroba' } },
  { path: '/:pathMatch(.*)*', redirect: '/' }
];

const router = createRouter({
  history: createWebHashHistory(),
  routes,
  scrollBehavior(to) {
    if (to.hash) return { el: to.hash, behavior: 'smooth' };
    return { top: 0 };
  }
});

router.beforeEach(async (to) => {
  const page = to.meta?.page || 'index';
  await ensurePageBundles(page);
  document.title = t('page.title', to.meta?.title || 'Kuroba', null, page);
});

export default router;
