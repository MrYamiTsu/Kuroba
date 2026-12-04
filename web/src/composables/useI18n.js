import { ref } from 'vue';

export const SUPPORTED_LANGS = [
  { code: 'en', label: 'EN', name: 'English' },
  { code: 'fr', label: 'FR', name: 'Français' },
  { code: 'es', label: 'ES', name: 'Español' },
  { code: 'pt', label: 'PT', name: 'Português' },
  { code: 'de', label: 'DE', name: 'Deutsch' }
];
const CODES = SUPPORTED_LANGS.map(l => l.code);
const STORAGE_KEY = 'kuroba_lang';

const bundles = {};
const loading = {};
const originals = new WeakMap();

const lang = ref(detectInitialLang());
const activePage = ref('index');
const rev = ref(0);

function detectInitialLang() {
  try {
    const q = new URLSearchParams(location.search).get('lang')?.toLowerCase().slice(0, 2);
    if (q && CODES.includes(q)) {
      localStorage.setItem(STORAGE_KEY, q);
      return q;
    }
  } catch (_) {}
  try {
    const saved = (localStorage.getItem(STORAGE_KEY) || '').toLowerCase();
    if (CODES.includes(saved)) return saved;
  } catch (_) {}
  const prefs = Array.isArray(navigator.languages) && navigator.languages.length
    ? navigator.languages
    : [navigator.language || 'en'];
  for (const p of prefs) {
    const code = String(p || '').toLowerCase().slice(0, 2);
    if (CODES.includes(code)) return code;
  }
  return 'en';
}

window.__krbI18nRegister = (l, name, data) => {
  if (!bundles[l]) bundles[l] = {};
  bundles[l][name] = data;
};

function loadBundle(l, name) {
  if (l === 'en') return Promise.resolve();
  if (bundles[l]?.[name]) return Promise.resolve();
  const key = `${l}/${name}`;
  if (loading[key]) return loading[key];
  loading[key] = new Promise(resolve => {
    const s = document.createElement('script');
    s.src = `./js/i18n/${l}/${name}.js`;
    s.async = true;
    s.onload = () => resolve();
    s.onerror = () => resolve();
    document.head.appendChild(s);
  });
  return loading[key];
}

export async function ensurePageBundles(page, targetLang = lang.value) {
  activePage.value = page;
  if (targetLang === 'en') {
    document.documentElement.lang = 'en';
    rev.value++;
    return;
  }
  const list = [loadBundle(targetLang, 'common'), loadBundle(targetLang, page)];
  if (page === 'learn') list.push(loadBundle(targetLang, 'lessons'));
  await Promise.all(list);
  document.documentElement.lang = targetLang;
  rev.value++;
}

export async function setLang(code) {
  const next = CODES.includes(code) ? code : 'en';
  try { localStorage.setItem(STORAGE_KEY, next); } catch (_) {}
  await ensurePageBundles(activePage.value, next);
  lang.value = next;
  rev.value++;
}

function lookup(key, page = activePage.value) {
  void rev.value;
  if (lang.value === 'en') return undefined;
  const d = bundles[lang.value];
  if (!d) return undefined;
  if (d[page] && Object.prototype.hasOwnProperty.call(d[page], key)) return d[page][key];
  if (d.common && Object.prototype.hasOwnProperty.call(d.common, key)) return d.common[key];
  return undefined;
}

const decEl = typeof document !== 'undefined' ? document.createElement('textarea') : null;
export function decodeEntities(str) {
  if (typeof str !== 'string' || !str.includes('&') || !decEl) return str;
  decEl.innerHTML = str;
  return decEl.value;
}

export function t(key, fallback, vars, page) {
  const found = lookup(key, page);
  let out = found !== undefined ? decodeEntities(found) : (fallback !== undefined ? fallback : key);
  if (vars && typeof out === 'string') {
    out = out.replace(/\{(\w+)\}/g, (m, k) => (k in vars ? vars[k] : m));
  }
  return out;
}

export function tHtml(key, fallback, page) {
  const found = lookup(key, page);
  return found !== undefined ? found : (fallback !== undefined ? fallback : key);
}

export function getLesson(id) {
  void rev.value;
  if (lang.value === 'en') return null;
  return bundles[lang.value]?.lessons?.lessons?.[id] || null;
}

export function getChapter(id) {
  void rev.value;
  if (lang.value === 'en') return null;
  return bundles[lang.value]?.lessons?.chapters?.[id] || null;
}

export function applyI18nToContainer(root, page = activePage.value) {
  if (!root) return;
  const nodes = root.querySelectorAll(
    '[data-i18n],[data-i18n-html],[data-i18n-placeholder],[data-i18n-title],[data-i18n-aria]'
  );
  for (let i = 0; i < nodes.length; i++) {
    const el = nodes[i];
    let snap = originals.get(el);
    if (!snap) {
      snap = {
        text: el.hasAttribute('data-i18n') ? el.textContent : null,
        html: el.hasAttribute('data-i18n-html') ? el.innerHTML : null,
        placeholder: el.hasAttribute('data-i18n-placeholder') ? el.getAttribute('placeholder') : null,
        title: el.hasAttribute('data-i18n-title') ? el.getAttribute('title') : null,
        aria: el.hasAttribute('data-i18n-aria') ? el.getAttribute('aria-label') : null
      };
      originals.set(el, snap);
    }
    if (el.hasAttribute('data-i18n')) {
      const v = lookup(el.getAttribute('data-i18n'), page);
      el.textContent = v !== undefined ? decodeEntities(v) : snap.text;
    }
    if (el.hasAttribute('data-i18n-html')) {
      const v = lookup(el.getAttribute('data-i18n-html'), page);
      el.innerHTML = v !== undefined ? v : snap.html;
    }
    if (el.hasAttribute('data-i18n-placeholder')) {
      const v = lookup(el.getAttribute('data-i18n-placeholder'), page);
      el.setAttribute('placeholder', v !== undefined ? decodeEntities(v) : (snap.placeholder || ''));
    }
    if (el.hasAttribute('data-i18n-title')) {
      const v = lookup(el.getAttribute('data-i18n-title'), page);
      el.setAttribute('title', v !== undefined ? decodeEntities(v) : (snap.title || ''));
    }
    if (el.hasAttribute('data-i18n-aria')) {
      const v = lookup(el.getAttribute('data-i18n-aria'), page);
      el.setAttribute('aria-label', v !== undefined ? decodeEntities(v) : (snap.aria || ''));
    }
  }
}

export function useI18n() {
  return {
    lang,
    rev,
    supported: SUPPORTED_LANGS,
    setLang,
    ensurePageBundles,
    t,
    tHtml,
    getLesson,
    getChapter,
    applyI18nToContainer
  };
}
