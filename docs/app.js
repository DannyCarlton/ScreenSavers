// app.js - runs the screensavers (compiled to WebAssembly from the same C source as the .scr files) on a canvas.
import { createGdi } from './gdi.js';

const SAVERS = {
  ops: {
    groups: ['All panels', 'Operations', 'Lab', 'Engineering'],
    colors: ['Blue', 'Green', 'Amber', 'Red'],
  },
  qterm: {
    groups: ['All windows', 'Field operations', 'Technical branch', 'Intelligence'],
    colors: ['Green phosphor', 'Amber phosphor'],
  },
};

const $ = id => document.getElementById(id);
const canvas = $('screen'), ctx = canvas.getContext('2d', { alpha: false });
const ui = { saver: $('saver'), group: $('group'), color: $('color'), speed: $('speed') };
const modules = {};
let app = null, last = 0, resizeTimer = 0, idleTimer = 0;

// ---- settings in the URL, so each monitor's window can be bookmarked ----
function readParams() {
  const p = new URLSearchParams(location.search);
  const saver = SAVERS[p.get('saver')] ? p.get('saver') : 'ops';
  return {
    saver,
    group: clampInt(p.get('group'), -1, 2, -1),
    color: clampInt(p.get('color'), 0, SAVERS[saver].colors.length - 1, 0),
    speed: clampInt(p.get('speed'), 0, 2, 1),
  };
}
function clampInt(v, lo, hi, def) { const n = parseInt(v, 10); return Number.isFinite(n) ? Math.min(hi, Math.max(lo, n)) : def; }
function writeParams(s) {
  const p = new URLSearchParams({ saver: s.saver, group: s.group, color: s.color, speed: s.speed });
  history.replaceState(null, '', '?' + p.toString());
}
function current() {
  return { saver: ui.saver.value, group: +ui.group.value, color: +ui.color.value, speed: +ui.speed.value };
}

function fillMenus(s) {
  const def = SAVERS[s.saver];
  ui.saver.value = s.saver;
  ui.group.innerHTML = def.groups.map((g, i) => `<option value="${i - 1}">${g}</option>`).join('');
  ui.color.innerHTML = def.colors.map((c, i) => `<option value="${i}">${c}</option>`).join('');
  ui.group.value = s.group;
  ui.color.value = Math.min(s.color, def.colors.length - 1);
  ui.speed.value = s.speed;
  document.body.classList.toggle('qterm', s.saver === 'qterm');
}

// ---- WebAssembly ----
async function loadModule(name) {
  if (!modules[name]) {
    const url = `${name}.wasm`;
    modules[name] = (WebAssembly.compileStreaming
      ? WebAssembly.compileStreaming(fetch(url)).catch(async () => WebAssembly.compile(await (await fetch(url)).arrayBuffer()))
      : fetch(url).then(r => r.arrayBuffer()).then(b => WebAssembly.compile(b)));
  }
  return modules[name];
}

async function start(s) {
  $('msg').textContent = 'Loading...';
  $('msg').style.display = 'flex';
  const mod = await loadModule(s.saver);
  let memory = null;
  const gdi = createGdi(ctx, (w, h) => { const c = document.createElement('canvas'); c.width = w; c.height = h; return c; }, () => memory);
  const stub = () => 0;
  const instance = await WebAssembly.instantiate(mod, {
    gdi: gdi.imports,
    wasi_snapshot_preview1: { fd_close: stub, fd_seek: stub, fd_write: stub, proc_exit: stub },
  });
  memory = instance.exports.memory;
  app = { s, exports: instance.exports, gdi };
  sizeAndInit();
  $('msg').style.display = 'none';
}

function sizeAndInit() {
  if (!app) return;
  const dpr = Math.min(window.devicePixelRatio || 1, 2);
  canvas.width = Math.max(320, Math.round(innerWidth * dpr));
  canvas.height = Math.max(200, Math.round(innerHeight * dpr));
  const s = app.s;
  app.exports.init(canvas.width, canvas.height, s.group, s.color, s.speed, (Math.random() * 0xffffffff) >>> 0);
}

function loop(t) {
  requestAnimationFrame(loop);
  if (!app) return;
  const dt = last ? Math.min(0.1, (t - last) / 1000) : 1 / 60;
  last = t;
  app.exports.frame(dt);
  app.gdi.flush();
}

// ---- UI ----
function applySettings() {
  const s = current();
  writeParams(s);
  start(s);
}
ui.saver.addEventListener('change', () => {
  const s = { ...current(), group: -1, color: 0 };
  fillMenus(s);
  writeParams(s);
  start(s);
});
for (const k of ['group', 'color', 'speed']) ui[k].addEventListener('change', applySettings);

function toggleFullscreen() {
  if (document.fullscreenElement) document.exitFullscreen();
  else document.documentElement.requestFullscreen().catch(() => {});
}
$('full').addEventListener('click', toggleFullscreen);
$('another').addEventListener('click', () => {
  const s = current();
  const next = s.group >= 2 ? 0 : s.group + 1;
  const p = new URLSearchParams({ saver: s.saver, group: next, color: s.color, speed: s.speed });
  window.open('?' + p.toString(), '_blank', 'popup,width=1280,height=720');
});
document.addEventListener('keydown', e => {
  if (e.key === 'f' || e.key === 'F') toggleFullscreen();
});

function wake() {
  document.body.classList.remove('idle');
  clearTimeout(idleTimer);
  idleTimer = setTimeout(() => {
    if (!$('panel').matches(':hover') && !document.activeElement?.closest?.('#panel')) document.body.classList.add('idle');
    else wake();
  }, 3500);
}
for (const ev of ['mousemove', 'mousedown', 'touchstart', 'keydown']) document.addEventListener(ev, wake, { passive: true });
window.addEventListener('resize', () => { clearTimeout(resizeTimer); resizeTimer = setTimeout(sizeAndInit, 250); });

// ---- go ----
if (typeof WebAssembly !== 'object') {
  $('msg').textContent = 'This browser does not support WebAssembly.';
} else {
  const s = readParams();
  fillMenus(s);
  writeParams(s);
  start(s).catch(err => { $('msg').textContent = 'Could not start: ' + err.message; });
  requestAnimationFrame(loop);
  wake();
}
