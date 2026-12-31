<script setup>
import { ref, computed, watch, onMounted, onUnmounted, nextTick } from 'vue';
import { CHAPTERS, LESSONS } from '../data/lessons.js';
import { highlightKuroba } from '../utils/highlight.js';
import { formatKurobaSource } from '../utils/format.js';
import { useI18n } from '../composables/useI18n.js';
import { useKurobaWasm } from '../composables/useKurobaWasm.js';

const STORAGE_KEY = 'kuroba_learn_state_v3';
const { t, getLesson, getChapter } = useI18n();
const { isReady, initWasm } = useKurobaWasm();

const currentId = ref(1);
const completed = ref({});
const drafts = ref({});
const drawerOpen = ref(false);
const searchQuery = ref('');
const drawerFilter = ref('all'); // 'all' | 'todo' | 'boss'
const showHint = ref(false);
const checkResults = ref(null);
const showSuccess = ref(false);
const timingMs = ref(null);
const activeFile = ref('main.krb');
const currentFiles = ref({ 'main.krb': '' });
const cursorLine = ref(1);
const cursorCol = ref(1);
const termLines = ref([]);

const editorRef = ref(null);
const gutterRef = ref(null);
const highlightRef = ref(null);
const termRef = ref(null);
const bodyRef = ref(null);
const workspaceRef = ref(null);
const idePaneRef = ref(null);

const splitX = ref(45);
const splitY = ref(60);
const dragAxis = ref(null);

function startLearnDrag(axis, e) {
  e.preventDefault();
  dragAxis.value = axis;
  document.body.style.cursor = axis === 'x' ? 'col-resize' : 'row-resize';
  document.body.style.userSelect = 'none';
  window.addEventListener('pointermove', onLearnDragMove);
  window.addEventListener('pointerup', stopLearnDrag);
}

function onLearnDragMove(e) {
  if (dragAxis.value === 'x' && workspaceRef.value) {
    const rect = workspaceRef.value.getBoundingClientRect();
    splitX.value = Math.min(68, Math.max(26, ((e.clientX - rect.left) / rect.width) * 100));
  } else if (dragAxis.value === 'y' && idePaneRef.value) {
    const rect = idePaneRef.value.getBoundingClientRect();
    splitY.value = Math.min(80, Math.max(28, ((e.clientY - rect.top) / rect.height) * 100));
  }
}

function stopLearnDrag() {
  dragAxis.value = null;
  document.body.style.cursor = '';
  document.body.style.userSelect = '';
  window.removeEventListener('pointermove', onLearnDragMove);
  window.removeEventListener('pointerup', stopLearnDrag);
}

function syncEditorScroll() {
  if (!editorRef.value) return;
  if (gutterRef.value) gutterRef.value.scrollTop = editorRef.value.scrollTop;
  if (highlightRef.value) {
    highlightRef.value.scrollTop = editorRef.value.scrollTop;
    highlightRef.value.scrollLeft = editorRef.value.scrollLeft;
  }
}

const highlightedHtml = computed(() => highlightKuroba(activeCode.value) + '\n');

const rawLesson = computed(() => LESSONS.find(l => l.id === currentId.value) || LESSONS[0]);
const locLesson = computed(() => {
  const l = rawLesson.value;
  const o = getLesson(l.id);
  if (!o) return l;
  return {
    ...l,
    title: o.title || l.title,
    summary: o.summary || l.summary,
    body: o.body || l.body,
    hint: o.hint || l.hint,
    checks: (l.checks || []).map((c, i) => (o.checks && o.checks[i]) ? { ...c, label: o.checks[i] } : c)
  };
});

const locChapter = computed(() => {
  const ch = CHAPTERS.find(c => c.id === rawLesson.value.chapter);
  if (!ch) return { id: rawLesson.value.chapter, title: '' };
  const o = getChapter(ch.id);
  return o ? { ...ch, title: o.title || ch.title, shortTitle: o.shortTitle || ch.shortTitle } : ch;
});

const lessonIdx = computed(() => LESSONS.findIndex(l => l.id === rawLesson.value.id));
const lessonNum = computed(() => lessonIdx.value + 1);
const lessonNumById = computed(() => {
  const map = {};
  LESSONS.forEach((l, i) => { map[l.id] = i + 1; });
  return map;
});
const doneCount = computed(() => LESSONS.filter(l => completed.value[l.id]).length);
const progressPct = computed(() => Math.round((doneCount.value / LESSONS.length) * 100));

const activeCode = computed({
  get: () => currentFiles.value[activeFile.value] ?? '',
  set: (v) => {
    currentFiles.value[activeFile.value] = v;
    drafts.value[rawLesson.value.id] = { ...currentFiles.value };
    saveState();
  }
});
const lineCount = computed(() => Math.max(1, activeCode.value.split('\n').length));

const drawerChapters = computed(() => {
  const q = searchQuery.value.trim().toLowerCase();
  const mode = drawerFilter.value;
  return CHAPTERS.map(rawCh => {
    const oCh = getChapter(rawCh.id);
    const ch = oCh ? { ...rawCh, title: oCh.title || rawCh.title, shortTitle: oCh.shortTitle || rawCh.shortTitle } : rawCh;
    const allInCh = LESSONS.filter(l => l.chapter === ch.id);
    const chDone = allInCh.filter(l => completed.value[l.id]).length;
    const filtered = allInCh.map(l => {
      const oL = getLesson(l.id);
      return oL ? { ...l, title: oL.title || l.title, summary: oL.summary || l.summary } : l;
    }).filter(l => {
      if (mode === 'todo' && completed.value[l.id]) return false;
      if (mode === 'boss' && !l.isBoss) return false;
      return !q || l.title.toLowerCase().includes(q) || l.summary.toLowerCase().includes(q) || ch.title.toLowerCase().includes(q);
    });
    return { ...ch, chDone, total: allInCh.length, lessons: filtered };
  }).filter(c => c.lessons.length > 0);
});

function loadState() {
  try {
    const raw = localStorage.getItem(STORAGE_KEY);
    if (raw) {
      const p = JSON.parse(raw);
      if (p?.currentId && LESSONS.some(l => l.id === p.currentId)) currentId.value = p.currentId;
      if (p?.completed) completed.value = p.completed;
      if (p?.drafts) drafts.value = p.drafts;
    }
  } catch (_) {}
}

function saveState() {
  try {
    localStorage.setItem(STORAGE_KEY, JSON.stringify({
      currentId: currentId.value,
      completed: completed.value,
      drafts: drafts.value
    }));
  } catch (_) {}
}

function buildFreshFiles(lesson, useSolution = false) {
  const f = { 'main.krb': useSolution ? lesson.solution : lesson.starter };
  const extra = useSolution ? (lesson.solutionFiles || lesson.extraFiles) : lesson.extraFiles;
  if (extra) Object.assign(f, extra);
  return f;
}

function highlightBodyBlocks() {
  nextTick(() => {
    bodyRef.value?.querySelectorAll('pre code.language-kuroba').forEach(b => {
      b.innerHTML = highlightKuroba(b.textContent.trim());
    });
  });
}

function loadLesson(id) {
  const lesson = LESSONS.find(l => l.id === id) || LESSONS[0];
  currentId.value = lesson.id;
  saveState();
  drawerOpen.value = false;
  showHint.value = false;
  showSuccess.value = false;
  checkResults.value = null;
  timingMs.value = null;

  if (drafts.value[lesson.id] && typeof drafts.value[lesson.id]['main.krb'] === 'string') {
    currentFiles.value = { ...drafts.value[lesson.id] };
  } else {
    currentFiles.value = buildFreshFiles(lesson, false);
  }
  activeFile.value = 'main.krb';
  const padId = String(lessonNumById.value[lesson.id] || lesson.id).padStart(2, '0');
  const total = String(LESSONS.length).padStart(2, '0');
  termLines.value = [
    { cls: 'sys', text: t('learn.termLesson', 'Lesson {padId}/{total}: {title}', { padId, total, title: locLesson.value.title }, 'learn') },
    { cls: 'sys', text: t('learn.termHint', 'Click [Verify ✓] or press [Ctrl + Enter] to run and validate your code.', null, 'learn') }
  ];
  highlightBodyBlocks();
}

function appendTerm(text, cls = 'out') {
  termLines.value.push({ cls, text });
  nextTick(() => { if (termRef.value) termRef.value.scrollTop = termRef.value.scrollHeight; });
}

function stripComments(src) {
  return src.replace(/~~\{\{[\s\S]*?\}\}/g, '').replace(/~~.*$/gm, '');
}

function runUserCode(gradeMode) {
  if (!window.Kuroba || !window.Kuroba.isReady) {
    appendTerm(t('learn.wasmLoading', 'WebAssembly runtime is still loading, please wait a moment...', null, 'learn'), 'err');
    return;
  }
  termLines.value = [];
  const lesson = rawLesson.value;
  const userMain = currentFiles.value['main.krb'] || '';
  const extraFiles = {};
  for (const k of Object.keys(currentFiles.value)) {
    if (k !== 'main.krb') extraFiles[k] = currentFiles.value[k];
  }

  let stdout = '';
  let hadErr = false;
  let pending = '';
  const t0 = performance.now();

  window.Kuroba.run(userMain, {
    files: extraFiles,
    onPrint(txt, nl) {
      pending += txt;
      if (nl) {
        stdout += (stdout ? '\n' : '') + pending;
        appendTerm(pending, 'out');
        pending = '';
      }
    },
    onError(err) {
      hadErr = true;
      if (pending) { stdout += (stdout ? '\n' : '') + pending; appendTerm(pending, 'out'); pending = ''; }
      appendTerm(err, 'err');
    }
  });
  if (pending) { stdout += (stdout ? '\n' : '') + pending; appendTerm(pending, 'out'); }
  const elapsed = (performance.now() - t0).toFixed(1);
  timingMs.value = elapsed;

  if (!gradeMode) return;

  const cleanSrc = stripComments(userMain);
  const results = (lesson.checks || []).map(chk => {
    if (chk.type === 'code') {
      const ok = chk.pattern.test(cleanSrc);
      return { passed: ok, reason: ok ? '' : 'Expected syntax pattern not found.' };
    }
    if (chk.type === 'stdout') {
      const normOut = stdout.trim().replace(/\r\n/g, '\n');
      if (chk.exact !== undefined) {
        const ok = !hadErr && normOut === chk.exact.trim();
        return { passed: ok, reason: ok ? '' : `Expected output:\n${chk.exact}` };
      }
      if (chk.contains !== undefined) {
        const ok = !hadErr && normOut.includes(chk.contains);
        return { passed: ok, reason: ok ? '' : `Output must contain "${chk.contains}".` };
      }
      if (chk.pattern) {
        const ok = !hadErr && chk.pattern.test(normOut);
        return { passed: ok, reason: ok ? '' : 'Output format mismatch.' };
      }
    }
    if (chk.type === 'krb') {
      if (hadErr) return { passed: false, reason: 'Runtime error during execution.' };
      const probe = chk.script || `if (${chk.expr}) then pasteLn("__KRB_OK__"); end`;
      let probeOut = '';
      let probeErr = false;
      window.Kuroba.run(userMain + '\n' + probe, {
        files: extraFiles,
        onPrint(txt, nl) { probeOut += txt + (nl ? '\n' : ''); },
        onError() { probeErr = true; }
      });
      const ok = !probeErr && probeOut.includes('__KRB_OK__');
      return { passed: ok, reason: ok ? '' : 'Runtime state check did not pass.' };
    }
    return { passed: false, reason: 'Unknown check type.' };
  });

  checkResults.value = results;
  const allPassed = results.length > 0 && results.every(r => r.passed);
  if (allPassed) {
    completed.value[lesson.id] = true;
    saveState();
    showSuccess.value = true;
    appendTerm(t('learn.allPassed', '✓ All {n}/{n} objectives passed in {elapsed} ms!', { n: results.length, elapsed }, 'learn'), 'ok');
  } else {
    showSuccess.value = false;
    const failed = results.filter(r => !r.passed).length;
    appendTerm(t(failed > 1 ? 'learn.failedPlural' : 'learn.failedSingular', `✗ ${failed} objective(s) still failing.`, { n: failed }, 'learn'), 'exc');
  }
}

const confirmReset = ref(false);
const confirmSolution = ref(false);

function revealSolution() {
  if (!confirmSolution.value) {
    confirmSolution.value = true;
    return;
  }
  confirmSolution.value = false;
  currentFiles.value = buildFreshFiles(rawLesson.value, true);
  activeFile.value = 'main.krb';
  drafts.value[rawLesson.value.id] = { ...currentFiles.value };
  saveState();
}

function resetCode() {
  currentFiles.value = buildFreshFiles(rawLesson.value, false);
  activeFile.value = 'main.krb';
  drafts.value[rawLesson.value.id] = { ...currentFiles.value };
  saveState();
}

function resetProgress() {
  if (!confirmReset.value) {
    confirmReset.value = true;
    return;
  }
  confirmReset.value = false;
  completed.value = {};
  saveState();
}

function updateCursor() {
  const el = editorRef.value;
  if (!el) return;
  const parts = el.value.slice(0, el.selectionStart).split('\n');
  cursorLine.value = parts.length;
  cursorCol.value = parts[parts.length - 1].length + 1;
}

function formatCode() {
  activeCode.value = formatKurobaSource(activeCode.value);
  nextTick(() => updateCursor());
}

function handleKeydown(e) {
  if ((e.ctrlKey || e.metaKey) && e.key === 'Enter') {
    e.preventDefault();
    runUserCode(e.shiftKey);
  } else if (e.shiftKey && e.altKey && (e.key === 'F' || e.key === 'f')) {
    e.preventDefault();
    formatCode();
  } else if (e.altKey && e.key === 'ArrowLeft' && lessonIdx.value > 0) {
    e.preventDefault();
    loadLesson(LESSONS[lessonIdx.value - 1].id);
  } else if (e.altKey && e.key === 'ArrowRight' && lessonIdx.value < LESSONS.length - 1) {
    e.preventDefault();
    loadLesson(LESSONS[lessonIdx.value + 1].id);
  } else if (e.key === 'Tab') {
    e.preventDefault();
    const el = editorRef.value;
    const s = el.selectionStart;
    activeCode.value = activeCode.value.slice(0, s) + '    ' + activeCode.value.slice(el.selectionEnd);
    nextTick(() => { el.selectionStart = el.selectionEnd = s + 4; updateCursor(); });
  } else if (e.key === 'Enter') {
    const el = editorRef.value;
    const s = el.selectionStart;
    const before = activeCode.value.slice(0, s);
    const curLine = before.slice(before.lastIndexOf('\n') + 1);
    const baseIndent = (curLine.match(/^[ \t]*/) || [''])[0];
    const trimmed = curLine.replace(/~~.*$/, '').trim();
    const extra = /(\b(?:then|do|try|else|finally)\s*$|[{\[(]\s*$)/.test(trimmed) ? '    ' : '';
    e.preventDefault();
    const ins = '\n' + baseIndent + extra;
    activeCode.value = before + ins + activeCode.value.slice(el.selectionEnd);
    nextTick(() => { el.selectionStart = el.selectionEnd = s + ins.length; updateCursor(); syncEditorScroll(); });
  }
}

watch(locLesson, () => highlightBodyBlocks());

onMounted(() => {
  loadState();
  loadLesson(currentId.value);
  initWasm().then(() => {
    appendTerm(t('learn.wasmReady', '>> Kuroba Native C99 WebAssembly Engine ready.', null, 'learn'), 'ok');
  });
});
onUnmounted(() => {
  stopLearnDrag();
});
</script>

<template>
  <div class="learn-topbar">
    <div class="learn-topbar-left">
      <button class="learn-curriculum-btn" @click="drawerOpen = !drawerOpen" title="Open curriculum">
        <span class="learn-curriculum-icon">☰</span>
        <span class="learn-curriculum-num">{{ String(lessonNum).padStart(2, '0') }}/{{ LESSONS.length }}</span>
        <span class="learn-curriculum-sep">/</span>
        <span class="learn-curriculum-title">{{ locLesson.title }}</span>
        <span class="learn-chevron">▾</span>
      </button>
    </div>

    <div class="learn-topbar-right">
      <span class="learn-progress-text">{{ doneCount }}/{{ LESSONS.length }} ({{ progressPct }}%)</span>
      <div class="learn-nav-group">
        <button class="ide-btn" title="Alt+←" :disabled="lessonIdx <= 0" @click="loadLesson(LESSONS[lessonIdx - 1].id)">{{ t('learn.t.4', '← Prev', null, 'learn') }}</button>
        <button class="ide-btn" title="Alt+→" :disabled="lessonIdx >= LESSONS.length - 1" @click="loadLesson(LESSONS[lessonIdx + 1].id)">{{ t('learn.t.6', 'Next →', null, 'learn') }}</button>
      </div>
    </div>

    <div class="learn-topbar-rail" aria-hidden="true">
      <div class="learn-topbar-rail-fill" :style="{ width: progressPct + '%' }"></div>
    </div>
  </div>

  <div v-if="drawerOpen" class="learn-drawer-backdrop" @click.self="drawerOpen = false">
    <div class="learn-drawer" role="dialog">
      <div class="learn-drawer-header">
        <div>
          <div class="section-label" style="margin-bottom: 0.2rem;">{{ t('learn.t.8', "THE RAVEN'S MANUAL", null, 'learn') }}</div>
          <h3 class="learn-drawer-heading">Tour of Kuroba — {{ LESSONS.length }} Lessons</h3>
        </div>
        <div class="learn-drawer-actions">
          <div class="learn-seg" role="tablist">
            <button class="learn-seg-btn" :class="{ active: drawerFilter === 'all' }" @click="drawerFilter = 'all'">All</button>
            <button class="learn-seg-btn" :class="{ active: drawerFilter === 'todo' }" @click="drawerFilter = 'todo'">Todo</button>
            <button class="learn-seg-btn" :class="{ active: drawerFilter === 'boss' }" @click="drawerFilter = 'boss'">Boss</button>
          </div>
          <input v-model="searchQuery" type="search" class="learn-search-input" :placeholder="t('learn.attr.10', 'Filter lessons...', null, 'learn')" autocomplete="off" />
          <button
            class="ide-btn"
            :class="{ 'ide-btn-danger': confirmReset }"
            @click="resetProgress"
            @mouseleave="confirmReset = false"
          >{{ confirmReset ? t('learn.confirmResetShort', 'Confirm Reset?', null, 'learn') : t('learn.t.12', 'Reset Progress', null, 'learn') }}</button>
          <button class="ide-btn" @click="drawerOpen = false; confirmReset = false">{{ t('learn.t.13', 'Close ✕', null, 'learn') }}</button>
        </div>
      </div>
      <div class="learn-drawer-grid">
        <div v-for="ch in drawerChapters" :key="ch.id" class="learn-chapter-card">
          <div class="learn-chapter-card-head">
            <span class="learn-chapter-card-title">{{ ch.shortTitle }}</span>
            <span class="learn-chapter-card-count">{{ ch.chDone }}/{{ ch.total }}</span>
          </div>
          <div class="learn-chapter-lessons">
            <button
              v-for="l in ch.lessons"
              :key="l.id"
              class="learn-drawer-item"
              :class="{ current: l.id === rawLesson.id, done: !!completed[l.id], boss: l.isBoss }"
              @click="loadLesson(l.id)"
            >
              <span class="learn-drawer-check">{{ completed[l.id] ? '✓' : String(lessonNumById[l.id]).padStart(2, '0') }}</span>
              <span class="learn-drawer-label">{{ l.isBoss ? '★ ' : '' }}{{ l.title }}</span>
            </button>
          </div>
        </div>
      </div>
    </div>
  </div>

  <main
    ref="workspaceRef"
    class="learn-workspace"
    :style="{ '--learn-split-x': splitX + '%' }"
  >
    <section class="learn-pane-guide">
      <div class="learn-guide-scroll">
        <div class="learn-meta-row">
          <span class="learn-chapter-badge">{{ t('learn.chapterFull', 'Chapter {id}: {title}', { id: locChapter.id, title: locChapter.title }, 'learn') }}</span>
          <span v-if="rawLesson.isBoss" class="learn-boss-badge">{{ t('learn.t.15', '★ Boss Challenge', null, 'learn') }}</span>
          <span class="learn-status-pill" :class="{ done: !!completed[rawLesson.id] }">
            {{ completed[rawLesson.id] ? t('learn.completed', '✓ Completed', null, 'learn') : t('learn.inProgress', 'In Progress', null, 'learn') }}
          </span>
        </div>

        <h1 class="learn-lesson-title">{{ lessonNum }}. {{ locLesson.title }}</h1>
        <p class="learn-lesson-summary">{{ locLesson.summary }}</p>
        <div ref="bodyRef" class="learn-lesson-body" v-html="locLesson.body"></div>

        <div class="learn-objectives-card">
          <div class="learn-objectives-header">
            <span class="learn-objectives-title">{{ t('learn.t.18', 'Challenge Objectives', null, 'learn') }}</span>
            <span class="learn-objectives-score">
              {{ checkResults
                ? t('learn.passed', '{passed} / {total} Passed', { passed: checkResults.filter(r => r.passed).length, total: locLesson.checks.length }, 'learn')
                : t(locLesson.checks.length > 1 ? 'learn.objectivesPlural' : 'learn.objectivesSingular', `${locLesson.checks.length} Objectives`, { count: locLesson.checks.length }, 'learn')
              }}
            </span>
          </div>
          <ul class="learn-objectives-list">
            <li
              v-for="(chk, idx) in locLesson.checks"
              :key="idx"
              class="learn-objective-item"
              :class="checkResults ? (checkResults[idx]?.passed ? 'pass' : 'fail') : ''"
            >
              <span class="learn-objective-icon">{{ checkResults ? (checkResults[idx]?.passed ? '✓' : '✗') : '○' }}</span>
              <div class="learn-objective-text">
                <span>{{ chk.label }}</span>
                <div v-if="checkResults && !checkResults[idx]?.passed && checkResults[idx]?.reason" class="learn-objective-reason">
                  {{ checkResults[idx].reason }}
                </div>
              </div>
            </li>
          </ul>
        </div>

        <div v-if="showSuccess" class="learn-success-banner">
          <div>
            <strong>
              {{ rawLesson.isBoss
                ? t('learn.bossConquered', '★ Boss Challenge Conquered! ({id}/{total})', { id: lessonNum, total: LESSONS.length }, 'learn')
                : t('learn.lessonDone', '✓ Lesson {id} Completed!', { id: lessonNum }, 'learn')
              }}
            </strong>
            <p>
              {{ lessonIdx < LESSONS.length - 1
                ? t('learn.nextUp', 'Next up: {title}', { title: (getLesson(LESSONS[lessonIdx + 1].id)?.title || LESSONS[lessonIdx + 1].title) }, 'learn')
                : t('learn.allComplete', 'Congratulations — you have completed all {total} lessons of the Kuroba Manual!', { total: LESSONS.length }, 'learn')
              }}
            </p>
          </div>
          <button v-if="lessonIdx < LESSONS.length - 1" class="ide-btn ide-btn-run" @click="loadLesson(LESSONS[lessonIdx + 1].id)">
            {{ t('learn.t.22', 'Next Lesson →', null, 'learn') }}
          </button>
        </div>

        <div class="learn-help-bar">
          <button class="ide-btn" @click="showHint = !showHint">
            {{ showHint ? t('learn.hideHint', 'Hide Hint', null, 'learn') : t('learn.showHint', 'Show Hint', null, 'learn') }}
          </button>
          <button
            class="ide-btn"
            :class="{ 'ide-btn-danger': confirmSolution }"
            @click="revealSolution"
            @mouseleave="confirmSolution = false"
          >{{ confirmSolution ? t('learn.confirmSolutionShort', 'Replace code?', null, 'learn') : t('learn.t.24', 'Reveal Solution', null, 'learn') }}</button>
        </div>
        <div v-if="showHint" class="learn-hint-box">
          <strong>{{ t('learn.hintLabel', 'Hint:', null, 'learn') }}</strong> {{ locLesson.hint }}
        </div>
      </div>
    </section>

    <div
      class="split-handle split-handle-v"
      :class="{ dragging: dragAxis === 'x' }"
      title="Drag to resize • Double-click to reset"
      @pointerdown="startLearnDrag('x', $event)"
      @dblclick="splitX = 45"
    ></div>

    <section ref="idePaneRef" class="learn-pane-ide">
      <div class="ide-panel ide-panel-editor" :style="{ flex: `0 0 ${splitY}%`, borderRight: 'none' }">
        <div class="ide-toolbar">
          <div class="ide-toolbar-left">
            <template v-if="Object.keys(currentFiles).length <= 1">
              <span class="ide-toolbar-title">main.krb</span>
            </template>
            <template v-else>
              <button
                v-for="fname in Object.keys(currentFiles)"
                :key="fname"
                class="learn-file-tab"
                :class="{ active: fname === activeFile }"
                @click="activeFile = fname"
              >{{ fname }}</button>
            </template>
          </div>
          <div class="ide-toolbar-right">
            <button class="ide-btn" title="Shift+Alt+F" @click="formatCode">Format</button>
            <button class="ide-btn" @click="resetCode">{{ t('learn.t.27', 'Reset Code', null, 'learn') }}</button>
            <button class="ide-btn" title="Ctrl+Enter" :disabled="!isReady" @click="runUserCode(false)">{{ t('learn.t.29', 'Run ▶', null, 'learn') }}</button>
            <button class="ide-btn ide-btn-run" title="Ctrl+Shift+Enter" :disabled="!isReady" @click="runUserCode(true)">{{ t('learn.t.31', 'Verify ✓', null, 'learn') }}</button>
          </div>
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
              @scroll="syncEditorScroll"
              @click="updateCursor"
              @keyup="updateCursor"
              @keydown="handleKeydown"
            ></textarea>
          </div>
        </div>

        <div class="ide-statusbar">
          <span class="ide-status-item">
            <span class="status-indicator" :style="{ color: isReady ? 'var(--text-moss)' : '' }">●</span>
            {{ isReady ? t('learn.wasmReadyBadge', 'WASM Ready', null, 'learn') : 'Loading WASM...' }}
          </span>
          <span class="ide-status-item learn-kbd-hint">
            <kbd>Ctrl+↵</kbd> Run
            <kbd>Ctrl+⇧+↵</kbd> Verify
            <kbd>⇧+Alt+F</kbd> Format
          </span>
          <span class="ide-status-item">Ln {{ cursorLine }}, Col {{ cursorCol }}</span>
        </div>
      </div>

      <div
        class="split-handle split-handle-h"
        :class="{ dragging: dragAxis === 'y' }"
        title="Drag to resize • Double-click to reset"
        @pointerdown="startLearnDrag('y', $event)"
        @dblclick="splitY = 60"
      ></div>

      <div class="ide-panel ide-panel-terminal" style="flex: 1 1 0; min-height: 0;">
        <div class="ide-toolbar">
          <div class="ide-toolbar-left">
            <span class="ide-toolbar-title">{{ t('learn.t.34', 'Console & Grading Output', null, 'learn') }}</span>
            <span v-if="timingMs !== null" class="ide-timing-badge">• {{ timingMs }} ms</span>
          </div>
          <div class="ide-toolbar-right">
            <button class="ide-btn" @click="termLines = []">{{ t('learn.t.35', 'Clear', null, 'learn') }}</button>
          </div>
        </div>
        <div ref="termRef" class="ide-terminal-area">
          <div v-for="(line, i) in termLines" :key="i" class="term-line" :class="line.cls">{{ line.text }}</div>
        </div>
      </div>
    </section>
  </main>
</template>
