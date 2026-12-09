const fs = require('fs');
const path = require('path');

const rootDir = path.resolve(__dirname, '..');
const pkgPath = path.join(rootDir, 'package.json');

if (!fs.existsSync(pkgPath)) {
    console.error('Error: package.json not found at', pkgPath);
    process.exit(1);
}

const pkg = JSON.parse(fs.readFileSync(pkgPath, 'utf-8'));
const version = pkg.version;
const vVersion = 'v' + version;

console.log(`[sync-version] Using package.json as single source of truth: ${version} (${vVersion})`);

function syncJsonVersion(relPath) {
    const filePath = path.join(rootDir, relPath);
    if (!fs.existsSync(filePath)) return;
    try {
        const data = JSON.parse(fs.readFileSync(filePath, 'utf-8'));
        if (data.version !== version) {
            data.version = version;
            fs.writeFileSync(filePath, JSON.stringify(data, null, 2) + '\n', 'utf-8');
            console.log(`  ✓ ${relPath} -> ${version}`);
        } else {
            console.log(`  - ${relPath} is already up to date (${version})`);
        }
    } catch (e) {
        console.error(`Failed to update ${relPath}:`, e.message);
    }
}

function replaceAllInFile(relPath, replacements) {
    const filePath = path.join(rootDir, relPath);
    if (!fs.existsSync(filePath)) return;
    let content = fs.readFileSync(filePath, 'utf-8');
    let modified = false;
    for (const [regex, replacement] of replacements) {
        const next = content.replace(regex, replacement);
        if (next !== content) {
            content = next;
            modified = true;
        }
    }
    if (modified) {
        fs.writeFileSync(filePath, content, 'utf-8');
        console.log(`  ✓ ${relPath} -> ${vVersion}`);
    }
}

syncJsonVersion('config.json');
syncJsonVersion('extension/kuroba-support/package.json');
syncJsonVersion('web/package.json');

replaceAllInFile('web/src/utils/version.js', [
    [/KUROBA_VERSION = '[0-9.]+'/g, `KUROBA_VERSION = '${version}'`],
    [/KUROBA_V_VERSION = 'v[0-9.]+'/g, `KUROBA_V_VERSION = '${vVersion}'`]
]);

replaceAllInFile('README.md', [
    [/https:\/\/img\.shields\.io\/badge\/version-v[0-9.]+-blue\.svg/g, `https://img.shields.io/badge/version-${vVersion}-blue.svg`]
]);

replaceAllInFile('engine/main.c', [
    [/Kuroba \(KRB\) Native Engine — (Phase \d+) \(v[0-9.]+\)/g, `Kuroba (KRB) Native Engine — $1 (${vVersion})`]
]);

replaceAllInFile('engine/src/cli.c', [
    [/v[0-9.]+ Interactive Shell/g, `${vVersion} Interactive Shell`],
    [/Kuroba \(KRB\) v[0-9.]+ \(Native C Engine\)/g, `Kuroba (KRB) ${vVersion} (Native C Engine)`]
]);

const webDir = path.join(rootDir, 'web');
if (fs.existsSync(webDir)) {
    const htmlFiles = fs.readdirSync(webDir).filter(f => f.endsWith('.html'));
    for (const f of htmlFiles) {
        const rules = [
            [/<span class="version-badge">v[0-9.]+<\/span>/g, `<span class="version-badge">${vVersion}</span>`],
            [/version:\s*'[0-9.]+ \(Native C WASM\)'/g, `version: '${version} (Native C WASM)'`]
        ];
        if (f === 'updates.html') {
            rules.push(
                [/<span class="roadmap-stat-value moss">v[0-9.]+<\/span>/g, `<span class="roadmap-stat-value moss">${vVersion}</span>`],
                [/<div class="footer-version">Active Core: v[0-9.]+/g, `<div class="footer-version">Active Core: ${vVersion}`]
            );
        }
        if (f === 'playground.html') {
            rules.push(
                [/<div class="term-line sys">Kuroba \(KRB\) Web Runtime Engine v[0-9.]+<\/div>/g, `<div class="term-line sys">Kuroba (KRB) Web Runtime Engine ${vVersion}</div>`],
                [/Kuroba Native C WebAssembly Engine \(v[0-9.]+\) ready\./g, `Kuroba Native C WebAssembly Engine (${vVersion}) ready.`]
            );
        }
        replaceAllInFile(`web/${f}`, rules);
    }
}

console.log(`[sync-version] All version references are synchronized with package.json (${version})!`);
