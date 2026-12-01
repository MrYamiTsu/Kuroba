/* ============================================================================
   Kuroba — Lightweight Zero-Dependency i18n Runtime (EN, FR, ES, PT, DE)
   Works identically over HTTP(S) and local file:// via dynamic <script> bundles
   ============================================================================ */
(function () {
  const SUPPORTED = [
    { code: 'en', label: 'EN', name: 'English' },
    { code: 'fr', label: 'FR', name: 'Français' },
    { code: 'es', label: 'ES', name: 'Español' },
    { code: 'pt', label: 'PT', name: 'Português' },
    { code: 'de', label: 'DE', name: 'Deutsch' }
  ];
  const CODES = SUPPORTED.map(l => l.code);
  const STORAGE_KEY = 'kuroba_lang';

  const bundles = {};      // bundles[lang][name] = { key: val, ... }
  const loading = {};      // "lang/name" -> Promise
  const originals = new WeakMap();
  const listeners = [];
  let origTitle = null;
  let currentLang = 'en';
  let reqSeq = 0;

  function detectPage() {
    const file = (location.pathname.split('/').pop() || 'index.html').toLowerCase();
    if (file.includes('docs')) return 'docs';
    if (file.includes('learn')) return 'learn';
    if (file.includes('playground')) return 'playground';
    if (file.includes('updates')) return 'updates';
    if (file.includes('about')) return 'about';
    return 'index';
  }
  const PAGE = detectPage();

  function detectInitialLang() {
    try {
      const params = new URLSearchParams(location.search);
      const q = (params.get('lang') || '').toLowerCase().slice(0, 2);
      if (CODES.includes(q)) {
        try { localStorage.setItem(STORAGE_KEY, q); } catch (_) {}
        return q;
      }
    } catch (_) {}
    try {
      const saved = (localStorage.getItem(STORAGE_KEY) || '').toLowerCase();
      if (CODES.includes(saved)) return saved;
    } catch (_) {}
    const nav = ((navigator.language || 'en').toLowerCase()).slice(0, 2);
    return CODES.includes(nav) ? nav : 'en';
  }

  window.__krbI18nRegister = function (lang, name, data) {
    if (!bundles[lang]) bundles[lang] = {};
    bundles[lang][name] = data;
  };

  function loadBundle(lang, name) {
    if (lang === 'en') return Promise.resolve();
    if (bundles[lang] && bundles[lang][name]) return Promise.resolve();
    const key = lang + '/' + name;
    if (loading[key]) return loading[key];
    loading[key] = new Promise(resolve => {
      const s = document.createElement('script');
      s.src = 'js/i18n/' + lang + '/' + name + '.js';
      s.async = true;
      s.onload = () => resolve();
      s.onerror = () => resolve();
      document.head.appendChild(s);
    });
    return loading[key];
  }

  function loadPageBundles(lang) {
    if (lang === 'en') return Promise.resolve();
    const list = [loadBundle(lang, 'common'), loadBundle(lang, PAGE)];
    if (PAGE === 'learn') list.push(loadBundle(lang, 'lessons'));
    return Promise.all(list);
  }

  function lookup(key) {
    if (currentLang === 'en') return undefined;
    const langData = bundles[currentLang];
    if (!langData) return undefined;
    if (langData[PAGE] && Object.prototype.hasOwnProperty.call(langData[PAGE], key)) {
      return langData[PAGE][key];
    }
    if (langData.common && Object.prototype.hasOwnProperty.call(langData.common, key)) {
      return langData.common[key];
    }
    return undefined;
  }

  function interpolate(str, vars) {
    if (!vars || typeof str !== 'string') return str;
    return str.replace(/\{(\w+)\}/g, (m, k) => (k in vars ? vars[k] : m));
  }

  function t(key, fallback, vars) {
    const found = lookup(key);
    const out = found !== undefined ? found : (fallback !== undefined ? fallback : key);
    return interpolate(out, vars);
  }

  function snapshot(el) {
    if (originals.has(el)) return originals.get(el);
    const snap = {
      text: el.hasAttribute('data-i18n') ? el.textContent : null,
      html: el.hasAttribute('data-i18n-html') ? el.innerHTML : null,
      placeholder: el.hasAttribute('data-i18n-placeholder') ? el.getAttribute('placeholder') : null,
      title: el.hasAttribute('data-i18n-title') ? el.getAttribute('title') : null,
      aria: el.hasAttribute('data-i18n-aria') ? el.getAttribute('aria-label') : null
    };
    originals.set(el, snap);
    return snap;
  }

  const decEl = typeof document !== 'undefined' ? document.createElement('textarea') : null;
  function decodeEntities(str) {
    if (typeof str !== 'string' || str.indexOf('&') === -1 || !decEl) return str;
    decEl.innerHTML = str;
    return decEl.value;
  }

  function applyDom() {
    document.documentElement.lang = currentLang;
    if (origTitle === null) origTitle = document.title;
    const titleTrans = lookup('page.title');
    document.title = titleTrans !== undefined ? decodeEntities(titleTrans) : origTitle;

    const nodes = document.querySelectorAll(
      '[data-i18n],[data-i18n-html],[data-i18n-placeholder],[data-i18n-title],[data-i18n-aria]'
    );
    for (let i = 0; i < nodes.length; i++) {
      const el = nodes[i];
      const snap = snapshot(el);
      if (el.hasAttribute('data-i18n')) {
        const v = lookup(el.getAttribute('data-i18n'));
        el.textContent = v !== undefined ? decodeEntities(v) : snap.text;
      }
      if (el.hasAttribute('data-i18n-html')) {
        const v = lookup(el.getAttribute('data-i18n-html'));
        el.innerHTML = v !== undefined ? v : snap.html;
      }
      if (el.hasAttribute('data-i18n-placeholder')) {
        const v = lookup(el.getAttribute('data-i18n-placeholder'));
        el.setAttribute('placeholder', v !== undefined ? decodeEntities(v) : (snap.placeholder || ''));
      }
      if (el.hasAttribute('data-i18n-title')) {
        const v = lookup(el.getAttribute('data-i18n-title'));
        el.setAttribute('title', v !== undefined ? decodeEntities(v) : (snap.title || ''));
      }
      if (el.hasAttribute('data-i18n-aria')) {
        const v = lookup(el.getAttribute('data-i18n-aria'));
        el.setAttribute('aria-label', v !== undefined ? decodeEntities(v) : (snap.aria || ''));
      }
    }

    const sel = document.getElementById('krb-lang-switcher');
    if (sel && sel.value !== currentLang) sel.value = currentLang;
  }

  function injectSwitcher() {
    const nav = document.querySelector('.main-nav');
    if (!nav || document.getElementById('krb-lang-switcher')) return;
    const sel = document.createElement('select');
    sel.id = 'krb-lang-switcher';
    sel.className = 'lang-switcher';
    sel.setAttribute('aria-label', 'Language');
    SUPPORTED.forEach(l => {
      const opt = document.createElement('option');
      opt.value = l.code;
      opt.textContent = l.label + ' · ' + l.name;
      sel.appendChild(opt);
    });
    sel.value = currentLang;
    sel.addEventListener('change', () => setLang(sel.value));
    nav.appendChild(sel);
  }

  async function setLang(code) {
    const next = CODES.includes(code) ? code : 'en';
    const seq = ++reqSeq;
    try { localStorage.setItem(STORAGE_KEY, next); } catch (_) {}
    await loadPageBundles(next);
    if (seq !== reqSeq) return;
    currentLang = next;
    applyDom();
    listeners.forEach(fn => { try { fn(currentLang); } catch (_) {} });
  }

  function getLesson(id) {
    if (currentLang === 'en') return null;
    const data = bundles[currentLang] && bundles[currentLang].lessons;
    return (data && data.lessons && data.lessons[id]) || null;
  }

  function getChapter(id) {
    if (currentLang === 'en') return null;
    const data = bundles[currentLang] && bundles[currentLang].lessons;
    return (data && data.chapters && data.chapters[id]) || null;
  }

  const initial = detectInitialLang();
  currentLang = initial;

  let resolveReady;
  const ready = new Promise(r => { resolveReady = r; });

  function boot() {
    injectSwitcher();
    if (currentLang === 'en') {
      applyDom();
      resolveReady(currentLang);
    } else {
      setLang(currentLang).then(() => resolveReady(currentLang));
    }
  }

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', boot);
  } else {
    boot();
  }

  window.KrbI18n = {
    get lang() { return currentLang; },
    get page() { return PAGE; },
    supported: SUPPORTED,
    t,
    setLang,
    applyDom,
    getLesson,
    getChapter,
    onChange(fn) {
      if (typeof fn === 'function') listeners.push(fn);
    },
    ready
  };
})();
