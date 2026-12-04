#!/usr/bin/env node
/* ============================================================================
   Kuroba Web i18n Validator — Zero Dependencies
   Verifies syntax, key parity, and clean UTF-8 across FR, ES, PT, DE bundles.
   Usage: node tools/check-i18n.js
   ============================================================================ */
const fs = require('fs');
const path = require('path');
const vm = require('vm');

const I18N_DIR = path.join(__dirname, '..', 'web', 'public', 'js', 'i18n');
const LANGS = ['fr', 'es', 'pt', 'de'];
const BUNDLES = ['common', 'index', 'about', 'playground', 'learn', 'updates', 'docs', 'lessons'];
const JP_RE = /[\u3040-\u30ff\u3400-\u4dbf\u4e00-\u9fff\uff66-\uff9f]/;

let errors = 0;
const loaded = {}; // loaded[lang][bundle] = obj

for (const lang of LANGS) {
  loaded[lang] = {};
  for (const bundle of BUNDLES) {
    const file = path.join(I18N_DIR, lang, `${bundle}.js`);
    if (!fs.existsSync(file)) {
      console.error(`[MISSING] ${lang}/${bundle}.js`);
      errors++;
      continue;
    }
    const raw = fs.readFileSync(file, 'utf8');
    if (JP_RE.test(raw)) {
      console.error(`[FORBIDDEN CHAR] Non-Latin/CJK character found in ${lang}/${bundle}.js`);
      errors++;
    }
    let registered = null;
    const sandbox = {
      window: {
        __krbI18nRegister(l, b, data) {
          if (l !== lang || b !== bundle) {
            console.error(`[MISMATCH] ${lang}/${bundle}.js registered as (${l}, ${b})`);
            errors++;
          }
          registered = data;
        }
      }
    };
    try {
      vm.runInNewContext(raw, sandbox, { filename: file });
      if (!registered || typeof registered !== 'object') {
        console.error(`[EMPTY] ${lang}/${bundle}.js did not register an object`);
        errors++;
      } else {
        loaded[lang][bundle] = registered;
      }
    } catch (e) {
      console.error(`[SYNTAX ERROR] ${lang}/${bundle}.js: ${e.message}`);
      errors++;
    }
  }
}

// Cross-check key parity across all 4 languages (using fr as reference)
for (const bundle of BUNDLES) {
  const ref = loaded.fr && loaded.fr[bundle];
  if (!ref) continue;
  const refKeys = bundle === 'lessons'
    ? Object.keys(ref.lessons || {})
    : Object.keys(ref);

  for (const lang of LANGS.slice(1)) {
    const cur = loaded[lang] && loaded[lang][bundle];
    if (!cur) continue;
    const curObj = bundle === 'lessons' ? (cur.lessons || {}) : cur;
    const missing = refKeys.filter(k => !(k in curObj));
    if (missing.length > 0) {
      console.error(`[KEY PARITY] ${lang}/${bundle}.js missing ${missing.length} keys vs fr (first: ${missing.slice(0, 5).join(', ')})`);
      errors++;
    }
  }
}

if (errors > 0) {
  console.error(`\ni18n check FAILED with ${errors} error(s).`);
  process.exit(1);
}
console.log(`i18n check PASSED (${LANGS.length} languages x ${BUNDLES.length} bundles = ${LANGS.length * BUNDLES.length} files).`);
