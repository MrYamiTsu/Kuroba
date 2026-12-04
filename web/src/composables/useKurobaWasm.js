import { ref } from 'vue';
import { KUROBA_VERSION } from '../utils/version.js';

const isReady = ref(false);
let loadPromise = null;

export function useKurobaWasm() {
  function initWasm() {
    if (window.Kuroba && window.Kuroba.isReady) {
      isReady.value = true;
      return Promise.resolve(window.Kuroba);
    }
    if (loadPromise) return loadPromise;

    loadPromise = new Promise(resolve => {
      const outBytes = [];
      const errBytes = [];
      const utf8Decoder = new TextDecoder('utf-8');

      function flushBuffer(buf, isErr, hasNewline) {
        if (buf.length === 0 && !hasNewline) return;
        const text = utf8Decoder.decode(new Uint8Array(buf));
        buf.length = 0;
        if (isErr) {
          if (window.__kuroba_error) window.__kuroba_error(text);
          else console.error(text);
        } else {
          if (window.__kuroba_print) window.__kuroba_print(text, hasNewline);
          else console.log(text);
        }
      }

      window.Module = {
        locateFile(path) {
          return './js/' + path;
        },
        preRun: [() => {
          window.Module.FS.init(
            null,
            ch => {
              if (ch === null) return;
              if (ch === 10) flushBuffer(outBytes, false, true);
              else if (ch !== 13) outBytes.push(ch & 0xff);
            },
            ch => {
              if (ch === null) return;
              if (ch === 10) flushBuffer(errBytes, true, true);
              else if (ch !== 13) errBytes.push(ch & 0xff);
            }
          );
        }],
        onRuntimeInitialized() {
          window.Module._krb_wasm_init();
          window.Kuroba = {
            version: `${KUROBA_VERSION} (Native C WASM)`,
            isReady: true,
            run(code, options) {
              const onPrint = (options && options.onPrint) || (() => {});
              const onError = (options && options.onError) || (err => onPrint(err, true));
              outBytes.length = 0;
              errBytes.length = 0;
              window.__kuroba_print = onPrint;
              window.__kuroba_error = onError;

              if (options && options.files && window.Module.FS) {
                for (const f of Object.keys(options.files)) {
                  try { window.Module.FS.writeFile(f, options.files[f]); } catch (_) {}
                }
              }

              try {
                return window.Module.ccall('krb_wasm_run', 'number', ['string'], [code]);
              } finally {
                if (outBytes.length > 0) flushBuffer(outBytes, false, false);
                if (errBytes.length > 0) flushBuffer(errBytes, true, false);
                window.__kuroba_print = null;
                window.__kuroba_error = null;
              }
            },
            reset() {
              outBytes.length = 0;
              errBytes.length = 0;
              if (window.Module._krb_wasm_reset) window.Module._krb_wasm_reset();
            },
            abort() {}
          };
          isReady.value = true;
          resolve(window.Kuroba);
        }
      };

      const script = document.createElement('script');
      script.src = './js/kuroba-engine.js';
      script.async = true;
      document.head.appendChild(script);
    });

    return loadPromise;
  }

  return { isReady, initWasm };
}
