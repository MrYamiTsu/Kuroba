const FLOW_KEYWORDS = new Set([
  'if', 'elif', 'else', 'then', 'end', 'switch', 'case', 'break', 'skip',
  'for', 'in', 'while', 'do', 'try', 'catch', 'finally', 'throw',
  'function', 'operator', 'return', 'async', 'await', 'yield',
  'hook', 'this', 'import', 'export', 'namespace', 'class', 'interface', 'enum', 'as',
  'public', 'protected', 'private', 'isolated', 'exclusive',
  'from', 'base', 'orig', 'shared', 'get', 'set', 'is',
  'TRUE', 'FALSE', 'NULL', 'unlock', 'lock', 'kill'
]);

export function escHtml(str) {
  return String(str)
    .replace(/&/g, '&amp;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;');
}

export function highlightKuroba(code) {
  let html = '';
  let i = 0;
  while (i < code.length) {
    if (code[i] === '~' && code[i + 1] === '~') {
      if (code[i + 2] === '{' && code[i + 3] === '{') {
        let end = code.indexOf('}}', i + 4);
        end = end === -1 ? code.length : end + 2;
        html += `<span style="color:#A396B3;">${escHtml(code.slice(i, end))}</span>`;
        i = end;
        continue;
      }
      let end = code.indexOf('\n', i);
      if (end === -1) end = code.length;
      html += `<span style="color:#A396B3;">${escHtml(code.slice(i, end))}</span>`;
      i = end;
      continue;
    }
    if ((code[i] === '~' && code[i + 1] === '"') || code[i] === '"') {
      const start = i;
      const isInterp = code[i] === '~';
      i += isInterp ? 2 : 1;
      if (code[i] === '"' && code[i + 1] === '"') {
        i += 2;
        while (i < code.length && !(code[i] === '"' && code[i + 1] === '"' && code[i + 2] === '"' && code[i - 1] !== '\\')) {
          i++;
        }
        if (i < code.length) i += 3;
      } else {
        while (i < code.length && code[i] !== '"') {
          if (code[i] === '\\' && i + 1 < code.length) i += 2;
          else i++;
        }
        if (i < code.length) i++;
      }
      html += `<span style="color:#E6D3B3;">${escHtml(code.slice(start, i))}</span>`;
      continue;
    }
    if (code.slice(i, i + 3) === '<->' || code.slice(i, i + 2) === '|>') {
      const len = code[i] === '<' ? 3 : 2;
      html += `<span style="color:#C9B8A3;">${escHtml(code.slice(i, i + len))}</span>`;
      i += len;
      continue;
    }
    if (/[a-zA-Z_]/.test(code[i])) {
      const start = i;
      while (i < code.length && /[a-zA-Z0-9_]/.test(code[i])) i++;
      let word = code.slice(start, i);
      if (word === 'ivar' || word === 'iconst' || word === 'isealed') {
        if (code[i] === '~') {
          let tEnd = i + 1;
          if (code[tEnd] === '(') {
            while (tEnd < code.length && code[tEnd] !== ')') tEnd++;
            if (tEnd < code.length) tEnd++;
          } else {
            while (tEnd < code.length && /[a-zA-Z0-9_<>]/.test(code[tEnd])) tEnd++;
          }
          word = code.slice(start, tEnd);
          i = tEnd;
        }
        html += `<span style="color:#C9B8A3;">${escHtml(word)}</span>`;
        continue;
      }
      if (FLOW_KEYWORDS.has(word)) {
        html += `<span style="color:#68CD46; font-weight:600;">${escHtml(word)}</span>`;
        continue;
      }
      html += escHtml(word);
      continue;
    }
    html += escHtml(code[i]);
    i++;
  }
  return html;
}
