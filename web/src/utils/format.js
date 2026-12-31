function collapseShortLists(src) {
  let out = '';
  let i = 0;
  const n = src.length;
  while (i < n) {
    if (src.startsWith('"""', i)) {
      const end = src.indexOf('"""', i + 3);
      const stop = end === -1 ? n : end + 3;
      out += src.slice(i, stop);
      i = stop;
      continue;
    }
    if (src[i] === '"' || src[i] === "'") {
      const q = src[i];
      let j = i + 1;
      while (j < n && src[j] !== q) {
        if (src[j] === '\\' && j + 1 < n) j++;
        j++;
      }
      if (j < n) j++;
      out += src.slice(i, j);
      i = j;
      continue;
    }
    if (src[i] === '~' && src[i + 1] === '~') {
      const nl = src.indexOf('\n', i);
      const stop = nl === -1 ? n : nl;
      out += src.slice(i, stop);
      i = stop;
      continue;
    }
    if (src[i] === '[') {
      let j = i + 1;
      let hasNewline = false;
      let canCollapse = true;
      while (j < n && src[j] !== ']') {
        const ch = src[j];
        if (ch === '\n') hasNewline = true;
        else if (ch === '[' || ch === '{' || ch === '(') { canCollapse = false; break; }
        else if (ch === '~' && src[j + 1] === '~') { canCollapse = false; break; }
        else if (ch === '"' || ch === "'") {
          const q = ch; j++;
          while (j < n && src[j] !== q) {
            if (src[j] === '\\' && j + 1 < n) j++;
            if (src[j] === '\n') { canCollapse = false; break; }
            j++;
          }
          if (!canCollapse || j >= n) { canCollapse = false; break; }
        }
        j++;
      }
      if (canCollapse && hasNewline && j < n && src[j] === ']') {
        const inner = src.slice(i + 1, j);
        const parts = [];
        let cur = '';
        let inS = false, q = '';
        for (let k = 0; k < inner.length; k++) {
          const c = inner[k];
          if (inS) {
            cur += c;
            if (c === '\\' && k + 1 < inner.length) cur += inner[++k];
            else if (c === q) inS = false;
          } else if (c === '"' || c === "'") {
            inS = true; q = c; cur += c;
          } else if (c === ',') {
            const t = cur.trim();
            if (t) parts.push(t);
            cur = '';
          } else {
            cur += c;
          }
        }
        const last = cur.trim();
        if (last) parts.push(last);
        const collapsed = '[' + parts.join(', ') + ']';
        if (collapsed.length < 16) {
          out += collapsed;
          i = j + 1;
          continue;
        }
      }
    }
    out += src[i++];
  }
  return out;
}

export function formatKurobaSource(rawSrc) {
  const pre = collapseShortLists(rawSrc).replace(/\r\n/g, '\n');
  const lines = pre.split('\n');
  const out = [];
  const indentStack = [];
  let indent = 0;
  let inTriple = false;
  let consecutiveBlanks = 0;

  for (const rawLine of lines) {
    const rtrim = rawLine.replace(/[ \t]+$/, '');
    if (inTriple) {
      out.push(rtrim);
      const matches = rtrim.match(/"""/g);
      if (matches && matches.length % 2 === 1) inTriple = false;
      consecutiveBlanks = 0;
      continue;
    }

    const line = rtrim.trimStart();
    if (!line) {
      consecutiveBlanks++;
      if (consecutiveBlanks <= 1 && out.length > 0) out.push('');
      continue;
    }
    consecutiveBlanks = 0;

    const events = [];
    let atLineStart = true;
    let lineHasThen = false, lineHasTry = false, lineHasCatch = false;
    let lineHasElse = false, lineHasFinally = false, lineStartsWhile = false;

    for (let k = 0; k < line.length; ) {
      const c = line[k];
      if (c === '~' && line[k + 1] === '~') break;
      if (line.startsWith('"""', k)) { inTriple = !inTriple; k += 3; atLineStart = false; continue; }
      if (c === '"' || c === "'") {
        const q = c; k++;
        while (k < line.length && line[k] !== q) {
          if (line[k] === '\\' && k + 1 < line.length) k++;
          k++;
        }
        if (k < line.length) k++;
        atLineStart = false;
        continue;
      }
      if ('{[('.includes(c)) {
        events.push({ kind: 'open', leading: false });
        atLineStart = false;
        k++;
        continue;
      }
      if ('}])'.includes(c)) {
        events.push({ kind: 'close', leading: atLineStart });
        k++;
        continue;
      }
      if (/[A-Za-z0-9_]/.test(c)) {
        const ws = k;
        while (k < line.length && /[A-Za-z0-9_]/.test(line[k])) k++;
        const w = line.slice(ws, k);
        const isProp = ws > 0 && line[ws - 1] === '.';
        if (!isProp) {
          if (atLineStart && (w === 'elif' || w === 'else' || w === 'catch' || w === 'finally')) {
            events.push({ kind: 'mid', leading: true });
          } else if (atLineStart && w === 'while') {
            lineStartsWhile = true;
          }
          if (w === 'then') { lineHasThen = true; events.push({ kind: 'open', leading: false }); }
          else if (w === 'do') events.push({ kind: 'open', leading: false });
          else if (w === 'try') lineHasTry = true;
          else if (w === 'catch') lineHasCatch = true;
          else if (w === 'else') lineHasElse = true;
          else if (w === 'finally') lineHasFinally = true;
          else if (w === 'end') {
            events.push({ kind: 'close', leading: atLineStart });
            continue;
          }
        }
        atLineStart = false;
        continue;
      }
      if (c !== ' ' && c !== '\t') atLineStart = false;
      k++;
    }

    if (lineHasTry && !lineHasThen) events.push({ kind: 'open', leading: false });
    if (lineHasCatch && !lineHasThen) events.push({ kind: 'open', leading: false });
    if (lineHasElse && !lineHasThen) events.push({ kind: 'open', leading: false });
    if (lineHasFinally && !lineHasThen) events.push({ kind: 'open', leading: false });
    if (lineStartsWhile && !lineHasThen) events.unshift({ kind: 'close', leading: true });

    let idx = 0;
    while (idx < events.length && events[idx].leading) {
      const popped = indentStack.length > 0 ? indentStack.pop() : 0;
      indent = Math.max(0, indent - popped);
      idx++;
    }

    out.push(' '.repeat(indent * 4) + line);

    let lineOpens = 0;
    for (; idx < events.length; idx++) {
      if (events[idx].kind === 'open') {
        const step = lineOpens === 0 ? 1 : 0;
        lineOpens++;
        indentStack.push(step);
        indent += step;
      } else if (events[idx].kind === 'close') {
        const popped = indentStack.length > 0 ? indentStack.pop() : 0;
        indent = Math.max(0, indent - popped);
        if (lineOpens > 0) lineOpens--;
      }
    }
  }

  while (out.length > 0 && out[out.length - 1] === '') out.pop();
  return out.join('\n') + '\n';
}
