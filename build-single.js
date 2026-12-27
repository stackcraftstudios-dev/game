// build-single.js — assembles shonen-overdrive.html: a fully self-contained,
// offline, file://-safe single game file (Three.js UMD + all game modules
// inlined as classic scripts, CSS inlined, no external references).
// Run: node build-single.js
const fs = require('fs');

const three = fs.readFileSync('vendor/three.min.js', 'utf8');
const css = fs.readFileSync('styles.css', 'utf8');
let html = fs.readFileSync('index.html', 'utf8');

// Dependency order for classic-script concatenation.
const order = ['util', 'config', 'audio', 'input', 'scarf', 'character', 'world', 'effects', 'ui', 'game', 'main'];
const parts = [];
for (const name of order) {
  let src = fs.readFileSync(`src/${name}.js`, 'utf8');
  if (name === 'world') {
    // world.js imports PALETTE as P — provide the alias as a plain const.
    src = src.replace("import { PALETTE as P } from './config.js';", 'const P = PALETTE;');
  }
  if (name === 'main') {
    // dynamic import -> direct call (setBgmOn is in the same script scope now)
    src = src.replace("import('./audio.js').then((m) => m.setBgmOn(e.target.checked))", 'setBgmOn(e.target.checked)');
  }
  // strip static import statements (single- and multi-line)
  src = src.replace(/^import\s[\s\S]*?from\s+['"][^'"]+['"];?/gm, '');
  // strip export prefixes
  src = src.replace(/^export\s+/gm, '');
  // sanity: nothing module-only should remain
  if (/^import\s/m.test(src)) throw new Error(`unstripped import left in ${name}.js`);
  if (/^export\s/m.test(src)) throw new Error(`unstripped export left in ${name}.js`);
  parts.push(`/* ================= src/${name}.js ================= */\n` + src);
}
const gameCode = parts.join('\n');

// Escape anything that could prematurely close the <script> tag.
const safe = (s) => s.replace(/<\/script>/gi, '<\\/script>').replace(/<!--/g, '<\\!--');

// 1) inline the stylesheet
if (!html.includes('<link rel="stylesheet" href="styles.css">')) throw new Error('stylesheet link not found');
html = html.replace('<link rel="stylesheet" href="styles.css">', () => `<style>\n${css}\n</style>`);

// 2) drop the import map (not needed — THREE is a global now)
if (!/<script type="importmap">/.test(html)) throw new Error('importmap not found');
html = html.replace(/<script type="importmap">[\s\S]*?<\/script>/, '');

// 3) replace the module entry with two classic inline scripts
const entry = '<script type="module" src="src/main.js"></script>';
if (!html.includes(entry)) throw new Error('module entry not found');
html = html.replace(entry, () =>
  `<script>\n/* ===== Three.js r128 (UMD, MIT) ===== */\n${safe(three)}\n</script>\n` +
  `<script>\n/* ===== SHONEN OVERDRIVE game code (classic-script build) ===== */\n${safe(gameCode)}\n</script>`);

// sanity: no external/local file references may remain (check real refs, not comments)
for (const bad of ['src="src/', 'href="styles.css"', 'vendor/three', 'importmap', 'type="module"']) {
  if (html.includes(bad)) throw new Error(`external reference remains: ${bad}`);
}

fs.writeFileSync('shonen-overdrive.html', html);
fs.writeFileSync('_gamecode_check.js', gameCode); // for node --check
console.log('wrote shonen-overdrive.html —', (html.length / 1024).toFixed(0) + 'KB');
