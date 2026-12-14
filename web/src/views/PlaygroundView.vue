<script setup>
import { ref, computed, onMounted, onUnmounted, nextTick } from 'vue';
import { useRoute } from 'vue-router';
import { useI18n } from '../composables/useI18n.js';
import { useKurobaWasm } from '../composables/useKurobaWasm.js';
import { KUROBA_V_VERSION } from '../utils/version.js';
import { highlightKuroba, escHtml } from '../utils/highlight.js';

const route = useRoute();
const { t } = useI18n();
const { isReady, initWasm } = useKurobaWasm();

const ENTRY_FILE = 'main.krb';
const STORAGE_KEY = 'kuroba_playground_workspace_v1';

const files = ref({ [ENTRY_FILE]: '~~ Welcome to Kuroba\nivar name = "Kuroba";\npasteLn(~"Hello, {name}!");\n' });
const fileOrder = ref([ENTRY_FILE]);
const activeFile = ref(ENTRY_FILE);
const isRunning = ref(false);
const timingMs = ref(null);
const cursorLine = ref(1);
const cursorCol = ref(1);
const termLines = ref([
  { cls: 'sys', key: 'playground.t.17', text: `Kuroba (KRB) Web Runtime Engine ${KUROBA_V_VERSION}` },
  { cls: 'sys', key: 'playground.t.18', text: 'Type your code on the left and click [Run ▶] or press [Ctrl + Enter].' }
]);

const editorRef = ref(null);
const gutterRef = ref(null);
const highlightRef = ref(null);
const termRef = ref(null);
const fileInputRef = ref(null);
const workspaceRef = ref(null);

const splitPct = ref(50);
const isDraggingSplit = ref(false);

function startSplitDrag(e) {
  e.preventDefault();
  isDraggingSplit.value = true;
  document.body.style.cursor = 'col-resize';
  document.body.style.userSelect = 'none';
  window.addEventListener('pointermove', onSplitMove);
  window.addEventListener('pointerup', stopSplitDrag);
}

function onSplitMove(e) {
  const el = workspaceRef.value;
  if (!el) return;
  const rect = el.getBoundingClientRect();
  const pct = ((e.clientX - rect.left) / rect.width) * 100;
  splitPct.value = Math.min(75, Math.max(25, pct));
}

function stopSplitDrag() {
  isDraggingSplit.value = false;
  document.body.style.cursor = '';
  document.body.style.userSelect = '';
  window.removeEventListener('pointermove', onSplitMove);
  window.removeEventListener('pointerup', stopSplitDrag);
}

const highlightedHtml = computed(() => {
  const src = activeCode.value;
  const rendered = activeFile.value.endsWith('.json') ? escHtml(src) : highlightKuroba(src);
  return rendered + '\n';
});

const activeCode = computed({
  get: () => files.value[activeFile.value] ?? '',
  set: (v) => {
    files.value[activeFile.value] = v;
    saveWorkspace();
  }
});

const lineCount = computed(() => Math.max(1, activeCode.value.split('\n').length));

function loadWorkspace() {
  try {
    const saved = localStorage.getItem(STORAGE_KEY);
    if (saved) {
      const parsed = JSON.parse(saved);
      if (parsed?.files && typeof parsed.files[ENTRY_FILE] === 'string') {
        files.value = parsed.files;
        const order = Array.isArray(parsed.order)
          ? parsed.order.filter(f => f in parsed.files)
          : Object.keys(parsed.files);
        if (!order.includes(ENTRY_FILE)) order.unshift(ENTRY_FILE);
        fileOrder.value = order;
        activeFile.value = (parsed.active && parsed.active in parsed.files) ? parsed.active : ENTRY_FILE;
      }
    }
  } catch (_) {}

  if (typeof route.query.code === 'string' && route.query.code.trim()) {
    files.value[ENTRY_FILE] = route.query.code;
    activeFile.value = ENTRY_FILE;
    saveWorkspace();
  }
}

function saveWorkspace() {
  try {
    localStorage.setItem(STORAGE_KEY, JSON.stringify({
      files: files.value,
      order: fileOrder.value,
      active: activeFile.value
    }));
  } catch (_) {}
}

const addingFile = ref(false);
const newFileName = ref('');
const newFileInputRef = ref(null);
const pendingDelete = ref(null);

function startAddFile() {
  pendingDelete.value = null;
  addingFile.value = true;
  newFileName.value = '';
  nextTick(() => {
    newFileInputRef.value?.focus();
  });
}

function cancelAddFile() {
  addingFile.value = false;
  newFileName.value = '';
}

function confirmAddFile() {
  const raw = newFileName.value;
  cancelAddFile();
  if (!raw) return;
  let clean = raw.trim().replace(/[^a-zA-Z0-9_.-]/g, '');
  if (!clean) return;
  if (!clean.includes('.')) clean += '.krb';
  if (clean in files.value) {
    activeFile.value = clean;
    return;
  }
  files.value[clean] = '';
  fileOrder.value.push(clean);
  activeFile.value = clean;
  saveWorkspace();
}

function deleteFile(name) {
  if (name === ENTRY_FILE) return;
  const hasCode = (files.value[name] || '').trim().length > 0;
  if (hasCode && pendingDelete.value !== name) {
    pendingDelete.value = name;
    return;
  }
  pendingDelete.value = null;
  delete files.value[name];
  fileOrder.value = fileOrder.value.filter(f => f !== name);
  if (activeFile.value === name) activeFile.value = ENTRY_FILE;
  saveWorkspace();
}

function updateCursor() {
  const el = editorRef.value;
  if (!el) return;
  const before = el.value.slice(0, el.selectionStart);
  const parts = before.split('\n');
  cursorLine.value = parts.length;
  cursorCol.value = parts[parts.length - 1].length + 1;
}

function syncScroll() {
  if (!editorRef.value) return;
  if (gutterRef.value) gutterRef.value.scrollTop = editorRef.value.scrollTop;
  if (highlightRef.value) {
    highlightRef.value.scrollTop = editorRef.value.scrollTop;
    highlightRef.value.scrollLeft = editorRef.value.scrollLeft;
  }
}

function clearEditor() {
  activeCode.value = '';
}

function saveActiveFile() {
  const blob = new Blob([activeCode.value], { type: 'text/plain;charset=utf-8' });
  const url = URL.createObjectURL(blob);
  const a = document.createElement('a');
  a.href = url;
  a.download = activeFile.value;
  a.click();
  URL.revokeObjectURL(url);
}

function triggerLoadFile() {
  fileInputRef.value?.click();
}

async function handleFileLoad(e) {
  const picked = Array.from(e.target.files || []);
  e.target.value = '';
  if (!picked.length) return;
  let lastLoaded = activeFile.value;
  for (const file of picked) {
    const clean = file.name.trim().replace(/[^a-zA-Z0-9_.-]/g, '') || ENTRY_FILE;
    const text = await file.text();
    files.value[clean] = text;
    if (!fileOrder.value.includes(clean)) fileOrder.value.push(clean);
    lastLoaded = clean;
  }
  activeFile.value = lastLoaded;
  pendingDelete.value = null;
  saveWorkspace();
}

function clearTerminal() {
  timingMs.value = null;
  termLines.value = [
    { cls: 'sys', key: 'playground.t.17', text: `Kuroba (KRB) Web Runtime Engine ${KUROBA_V_VERSION}` },
    { cls: 'sys', key: 'playground.cleared', text: 'Terminal output cleared. Ready for execution.' }
  ];
}

function appendLine(text, cls = 'out') {
  termLines.value.push({ cls, text });
  nextTick(() => {
    if (termRef.value) termRef.value.scrollTop = termRef.value.scrollHeight;
  });
}

async function runCode() {
  if (!window.Kuroba || !window.Kuroba.isReady) {
    appendLine(t('learn.wasmLoading', 'WebAssembly runtime is still loading, please wait a moment...'), 'err');
    return;
  }
  isRunning.value = true;
  termLines.value = [];
  const t0 = performance.now();
  let pending = '';

  try {
    const extraFiles = {};
    for (const f of fileOrder.value) {
      if (f !== ENTRY_FILE) extraFiles[f] = files.value[f];
    }
    window.Kuroba.run(files.value[ENTRY_FILE] || '', {
      files: extraFiles,
      onPrint(text, hasNewline) {
        pending += text;
        if (hasNewline) {
          appendLine(pending, 'out');
          pending = '';
        }
      },
      onError(err) {
        if (pending) { appendLine(pending, 'out'); pending = ''; }
        appendLine(err, 'err');
      }
    });
    if (pending) appendLine(pending, 'out');
  } catch (e) {
    appendLine(String(e), 'err');
  } finally {
    timingMs.value = (performance.now() - t0).toFixed(1);
    isRunning.value = false;
  }
}

function handleEditorKeydown(e) {
  if ((e.ctrlKey || e.metaKey) && e.key === 'Enter') {
    e.preventDefault();
    runCode();
  } else if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 's') {
    e.preventDefault();
    saveActiveFile();
  } else if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'l') {
    e.preventDefault();
    clearTerminal();
  } else if (e.key === 'Tab') {
    e.preventDefault();
    const el = editorRef.value;
    const start = el.selectionStart;
    const end = el.selectionEnd;
    activeCode.value = activeCode.value.slice(0, start) + '    ' + activeCode.value.slice(end);
    nextTick(() => { el.selectionStart = el.selectionEnd = start + 4; updateCursor(); });
  }
}

onMounted(() => {
  loadWorkspace();
  initWasm().then(() => {
    termLines.value.push({
      cls: 'ok',
      key: 'playground.wasmReady',
      text: `>> Kuroba Native C WebAssembly Engine (${KUROBA_V_VERSION}) ready.`
    });
  });
});
onUnmounted(() => {
  stopSplitDrag();
});
</script>

<template>
  <main
    ref="workspaceRef"
    class="playground-fullscreen"
    :style="{ '--split-x': splitPct + '%' }"
  >
    <div class="ide-panel ide-panel-editor">
      <div class="ide-toolbar">
        <div class="ide-toolbar-left">
          <span class="ide-toolbar-title">{{ t('playground.t.1', 'Editor', null, 'playground') }}</span>
        </div>
        <div class="ide-toolbar-right">
          <input
            ref="fileInputRef"
            type="file"
            accept=".krb,.txt,.json"
            multiple
            style="display: none"
            @change="handleFileLoad"
          />
          <button class="ide-btn" @click="triggerLoadFile">{{ t('playground.load', 'Load', null, 'playground') }}</button>
          <button class="ide-btn" @click="saveActiveFile">{{ t('playground.save', 'Save', null, 'playground') }}</button>
          <button class="ide-btn" @click="clearEditor">{{ t('playground.t.3', 'Clear', null, 'playground') }}</button>
          <button class="ide-btn ide-btn-run" :disabled="isRunning || !isReady" @click="runCode">
            {{ isRunning ? t('playground.running', 'Running...', null, 'playground') : t('playground.t.7', 'Run main.krb ▶', null, 'playground') }}
          </button>
        </div>
      </div>

      <div class="ide-file-tabs">
        <div class="ide-file-tabs-list">
          <div
            v-for="fname in fileOrder"
            :key="fname"
            class="ide-file-tab"
            :class="{ active: fname === activeFile }"
            @click="activeFile = fname; pendingDelete = null"
          >
            <span class="ide-file-tab-label">{{ fname }}</span>
            <span v-if="fname === ENTRY_FILE" class="ide-file-tab-badge">entry</span>
            <button
              v-else
              class="ide-file-tab-close"
              :class="{ confirming: pendingDelete === fname }"
              :title="pendingDelete === fname ? 'Click again to delete' : 'Delete file'"
              @click.stop="deleteFile(fname)"
              @mouseleave="pendingDelete === fname && (pendingDelete = null)"
            >{{ pendingDelete === fname ? 'Delete?' : '×' }}</button>
          </div>
        </div>
        <form v-if="addingFile" class="ide-new-file-form" @submit.prevent="confirmAddFile">
          <input
            ref="newFileInputRef"
            v-model="newFileName"
            type="text"
            class="ide-new-file-input"
            placeholder="module.krb"
            @keydown.esc.prevent="cancelAddFile"
            @blur="newFileName.trim() ? confirmAddFile() : cancelAddFile()"
          />
        </form>
        <button v-else class="ide-add-file-btn" @click="startAddFile">{{ t('playground.t.9', '+ New File', null, 'playground') }}</button>
      </div>

      <div class="ide-editor-container">
        <div ref="gutterRef" class="ide-line-numbers">
          <div v-for="n in lineCount" :key="n">{{ n }}</div>
        </div>
        <div class="ide-code-stack">
          <pre ref="highlightRef" class="ide-highlight-layer" aria-hidden="true" v-html="highlightedHtml"></pre>
          <textarea
            ref="editorRef"
            v-model="activeCode"
            class="ide-textarea"
            spellcheck="false"
            :placeholder="t('playground.attr.10', 'Write Kuroba (.krb) code here...', null, 'playground')"
            @scroll="syncScroll"
            @click="updateCursor"
            @keyup="updateCursor"
            @keydown="handleEditorKeydown"
          ></textarea>
        </div>
      </div>

      <div class="ide-statusbar">
        <span class="ide-status-item">
          <span class="status-indicator">●</span>
          {{ activeFile === ENTRY_FILE
            ? t('playground.entry', 'Entry: {file}', { file: ENTRY_FILE }, 'playground')
            : t('playground.editing', 'Editing: {file} (Run executes {entry})', { file: activeFile, entry: ENTRY_FILE }, 'playground')
          }}
        </span>
        <span class="ide-status-item">Ln {{ cursorLine }}, Col {{ cursorCol }}</span>
        <span class="ide-status-item ide-shortcuts-hint">[Ctrl+Enter] Run • [Ctrl+S] Save • [Ctrl+L] Clear</span>
      </div>
    </div>

    <div
      class="split-handle split-handle-v"
      :class="{ dragging: isDraggingSplit }"
      title="Drag to resize • Double-click to reset"
      @pointerdown="startSplitDrag"
      @dblclick="splitPct = 50"
    ></div>

    <div class="ide-panel ide-panel-terminal">
      <div class="ide-toolbar">
        <div class="ide-toolbar-left">
          <span class="ide-toolbar-title">{{ t('playground.t.14', 'Virtual Terminal', null, 'playground') }}</span>
          <span v-if="timingMs !== null" class="ide-timing-badge">• {{ timingMs }} ms</span>
        </div>
        <div class="ide-toolbar-right">
          <button class="ide-btn" @click="clearTerminal">{{ t('playground.t.16', 'Clear Console', null, 'playground') }}</button>
        </div>
      </div>

      <div ref="termRef" class="ide-terminal-area">
        <div v-for="(line, i) in termLines" :key="i" class="term-line" :class="line.cls">
          {{ line.key ? t(line.key, line.text, null, 'playground') : line.text }}
        </div>
      </div>
    </div>
  </main>
</template>
