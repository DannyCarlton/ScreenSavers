// gdi.js - implements the Win32 GDI subset used by the screensavers (see web/gdiweb.h) on an HTML canvas.
// createGdi(ctx, makeCanvas, memory) returns the "gdi" import object for the WebAssembly module.

export function createGdi(ctx, makeCanvas, getMemory) {
  const objs = [null, { id: 1, k: 'pen', none: true }, { id: 2, k: 'brush', none: true }];
  const st = { pen: objs[1], brush: objs[2], font: null, color: 0, cx: 0, cy: 0 };
  const stack = [];
  const scratch = makeCanvas(8, 8).getContext('2d');
  let pathOpen = false, pathPen = null, ctxFont = null, tmp = null;

  const css = c => `rgb(${c & 255},${(c >>> 8) & 255},${(c >>> 16) & 255})`;
  const u8 = () => new Uint8Array(getMemory().buffer);
  const i32 = (p, n) => new Int32Array(getMemory().buffer, p, n);
  const add = o => { o.id = objs.length; objs.push(o); return o.id; };
  const str = (p, n) => { const b = u8(); let s = ''; for (let i = 0; i < n; i++) s += String.fromCharCode(b[p + i]); return s; };
  const cstr = p => { const b = u8(); let s = ''; while (b[p]) s += String.fromCharCode(b[p++]); return s; };
  const useFont = () => { const f = st.font; if (f && ctxFont !== f.css) { ctx.font = f.css; ctxFont = f.css; } };

  function flush() {
    if (!pathOpen) return;
    const p = pathPen;
    if (!p.none) { ctx.strokeStyle = p.css; ctx.lineWidth = p.w; ctx.stroke(); }
    pathOpen = false;
  }
  function openPath() {
    if (pathOpen && pathPen === st.pen) return;
    flush();
    ctx.beginPath();
    pathOpen = true;
    pathPen = st.pen;
  }
  const off = () => (st.pen.w % 2 === 1 ? 0.5 : 0);
  function fillStroke() {
    if (!st.brush.none) { ctx.fillStyle = st.brush.css; ctx.fill(); }
    if (!st.pen.none) { ctx.strokeStyle = st.pen.css; ctx.lineWidth = st.pen.w; ctx.stroke(); }
  }

  function fontStack(face) {
    if (/lucida/i.test(face)) return '"Lucida Console", "DejaVu Sans Mono", Menlo, Consolas, "Liberation Mono", monospace';
    return 'Consolas, "Lucida Console", Menlo, "DejaVu Sans Mono", "Liberation Mono", monospace';
  }

  // Box-drawing and block characters are drawn as shapes so they line up in any font.
  function boxChar(c, x, y, w, h) {
    const lw = Math.max(1, Math.round(w / 7)), mx = Math.round(x + w / 2 - lw / 2), my = Math.round(y + h / 2 - lw / 2);
    const g = Math.max(2, Math.round(w / 4));
    const H = (x1, x2, yy) => ctx.fillRect(x1, yy, x2 - x1, lw);
    const V = (y1, y2, xx) => ctx.fillRect(xx, y1, lw, y2 - y1);
    switch (c) {
      case 0x2500: H(x, x + w, my); return true;
      case 0x2502: V(y, y + h, mx); return true;
      case 0x250C: H(mx, x + w, my); V(my, y + h, mx); return true;
      case 0x2510: H(x, mx + lw, my); V(my, y + h, mx); return true;
      case 0x2514: H(mx, x + w, my); V(y, my + lw, mx); return true;
      case 0x2518: H(x, mx + lw, my); V(y, my + lw, mx); return true;
      case 0x2550: H(x, x + w, my - g / 2); H(x, x + w, my + g / 2); return true;
      case 0x2551: V(y, y + h, mx - g / 2); V(y, y + h, mx + g / 2); return true;
      case 0x2554: H(mx - g / 2, x + w, my - g / 2); V(my - g / 2, y + h, mx - g / 2); H(mx + g / 2, x + w, my + g / 2); V(my + g / 2, y + h, mx + g / 2); return true;
      case 0x2557: H(x, mx + g / 2 + lw, my - g / 2); V(my - g / 2, y + h, mx + g / 2); H(x, mx - g / 2 + lw, my + g / 2); V(my + g / 2, y + h, mx - g / 2); return true;
      case 0x255A: H(mx - g / 2, x + w, my + g / 2); V(y, my + g / 2 + lw, mx - g / 2); H(mx + g / 2, x + w, my - g / 2); V(y, my - g / 2 + lw, mx + g / 2); return true;
      case 0x255D: H(x, mx + g / 2 + lw, my + g / 2); V(y, my + g / 2 + lw, mx + g / 2); H(x, mx - g / 2 + lw, my - g / 2); V(y, my - g / 2 + lw, mx - g / 2); return true;
      case 0x2588: ctx.fillRect(x, y, w, h); return true;
      case 0x2580: ctx.fillRect(x, y, w, Math.round(h / 2)); return true;
      case 0x2584: ctx.fillRect(x, y + Math.round(h / 2), w, h - Math.round(h / 2)); return true;
      case 0x2591: case 0x2592: case 0x2593: {
        const a = ctx.globalAlpha;
        ctx.globalAlpha = a * (c === 0x2591 ? 0.25 : c === 0x2592 ? 0.5 : 0.75);
        ctx.fillRect(x, y, w, h);
        ctx.globalAlpha = a;
        return true;
      }
      case 0x25A0: { const s = Math.round(w * 0.7); ctx.fillRect(x + (w - s) / 2, y + (h - s) / 2, s, s); return true; }
      case 0x25BC: ctx.beginPath(); ctx.moveTo(x + 1, y + h * 0.3); ctx.lineTo(x + w - 1, y + h * 0.3); ctx.lineTo(x + w / 2, y + h * 0.75); ctx.closePath(); ctx.fill(); return true;
      default: return false;
    }
  }

  const gdi = {
    createPen(style, w, c) { return add({ k: 'pen', w: Math.max(1, w), css: css(c) }); },
    createBrush(c) { return add({ k: 'brush', css: css(c) }); },
    createFont(h, weight, faceP) {
      const face = cstr(faceP);
      const f = { k: 'font', size: h, css: `${weight >= 700 ? 'bold ' : ''}${h}px ${fontStack(face)}` };
      scratch.font = f.css;
      const m = scratch.measureText('Mg');
      f.ascent = m.fontBoundingBoxAscent || m.emHeightAscent || h * 0.8;
      const desc = m.fontBoundingBoxDescent || m.emHeightDescent || h * 0.22;
      f.height = Math.max(1, Math.round(f.ascent + desc));
      f.adv = scratch.measureText('xxxxxxxxxx').width / 10;
      f.width = Math.max(1, Math.round(f.adv));
      return add(f);
    },
    stockObject(i) { return i === 8 ? 1 : 2; },
    selectObject(id) {
      const o = objs[id];
      if (!o) return 0;
      let old = 0;
      if (o.k === 'pen') { old = st.pen.id; if (pathOpen && pathPen !== o) flush(); st.pen = o; }
      else if (o.k === 'brush') { old = st.brush.id; st.brush = o; }
      else if (o.k === 'font') { old = st.font ? st.font.id : 0; st.font = o; }
      return old;
    },
    moveTo(x, y) { st.cx = x; st.cy = y; },
    lineTo(x, y) {
      if (!st.pen.none) { openPath(); const o = off(); ctx.moveTo(st.cx + o, st.cy + o); ctx.lineTo(x + o, y + o); }
      st.cx = x; st.cy = y;
    },
    polyline(p, n) {
      if (n < 2 || st.pen.none) return;
      const a = i32(p, n * 2), o = off();
      openPath();
      ctx.moveTo(a[0] + o, a[1] + o);
      for (let i = 1; i < n; i++) ctx.lineTo(a[i * 2] + o, a[i * 2 + 1] + o);
    },
    polygon(p, n) {
      if (n < 3) return;
      flush();
      const a = i32(p, n * 2), o = off();
      ctx.beginPath();
      ctx.moveTo(a[0] + o, a[1] + o);
      for (let i = 1; i < n; i++) ctx.lineTo(a[i * 2] + o, a[i * 2 + 1] + o);
      ctx.closePath();
      fillStroke();
    },
    ellipse(l, t, r, b) {
      flush();
      const rx = (r - l) / 2, ry = (b - t) / 2;
      if (rx <= 0 || ry <= 0) return;
      ctx.beginPath();
      ctx.ellipse(l + rx, t + ry, rx, ry, 0, 0, Math.PI * 2);
      fillStroke();
    },
    rectangle(l, t, r, b) {
      flush();
      if (!st.brush.none) { ctx.fillStyle = st.brush.css; ctx.fillRect(l, t, r - l, b - t); }
      if (!st.pen.none) { const o = off(); ctx.strokeStyle = st.pen.css; ctx.lineWidth = st.pen.w; ctx.strokeRect(l + o, t + o, r - l - 1, b - t - 1); }
    },
    fillRect(l, t, r, b, id) {
      const br = objs[id];
      if (!br || br.none) return;
      flush();
      ctx.fillStyle = br.css;
      ctx.fillRect(l, t, r - l, b - t);
    },
    setTextColor(c) { st.color = css(c); },
    textOut(x, y, p, n) {
      flush();
      useFont();
      ctx.fillStyle = st.color;
      ctx.fillText(str(p, n), x, y + (st.font ? st.font.ascent : 0));
    },
    textOutW(x, y, p, n, dxp) {
      flush();
      useFont();
      const f = st.font, chars = new Uint16Array(getMemory().buffer, p, n), dx = i32(dxp, n);
      const cw = dx[0] || f.width, sx = cw / f.adv, base = y + f.ascent;
      ctx.fillStyle = st.color;
      let run = '', runX = x, cx = x;
      const emit = () => {
        if (!run.trim()) { run = ''; return; }
        if (Math.abs(sx - 1) < 0.002) ctx.fillText(run, runX, base);
        else { ctx.save(); ctx.translate(runX, base); ctx.scale(sx, 1); ctx.fillText(run, 0, 0); ctx.restore(); }
        run = '';
      };
      for (let i = 0; i < n; i++) {
        const c = chars[i];
        if (c >= 0x2500 && c <= 0x25FF) {
          emit();
          if (!boxChar(c, cx, y, dx[i] || cw, f.height)) ctx.fillText(String.fromCharCode(c), cx, base);
          runX = cx + (dx[i] || cw);
        } else {
          if (!run) runX = cx;
          run += String.fromCharCode(c);
        }
        cx += dx[i] || cw;
      }
      emit();
    },
    textWidth(p, n) { useFont(); return Math.round(ctx.measureText(str(p, n)).width); },
    fontHeight() { return st.font ? st.font.height : 12; },
    fontWidth() { return st.font ? st.font.width : 7; },
    saveDC() { flush(); ctx.save(); stack.push({ ...st }); return stack.length; },
    restoreDC(id) {
      flush();
      while (stack.length >= id && stack.length > 0) { ctx.restore(); Object.assign(st, stack.pop()); }
      ctxFont = null;
    },
    clipRect(l, t, r, b) { flush(); ctx.beginPath(); ctx.rect(l, t, r - l, b - t); ctx.clip(); },
    now(p) {
      const d = new Date(), a = i32(p, 8);
      a[0] = d.getUTCFullYear(); a[1] = d.getUTCMonth() + 1; a[2] = d.getUTCDay(); a[3] = d.getUTCDate();
      a[4] = d.getUTCHours(); a[5] = d.getUTCMinutes(); a[6] = d.getUTCSeconds(); a[7] = d.getUTCMilliseconds();
    },
    stretch(x, y, w, h, sx, sy, sw, sh, bits, bw, bh, smooth) {
      flush();
      if (bw <= 0 || bh <= 0) return;
      if (!tmp || tmp.width !== bw || tmp.height !== bh) { tmp = makeCanvas(bw, bh); }
      const tc = tmp.getContext('2d'), img = tc.createImageData(bw, bh), src = new Uint32Array(getMemory().buffer, bits, bw * bh), d = img.data;
      for (let i = 0, j = 0; i < src.length; i++, j += 4) { const v = src[i]; d[j] = (v >>> 16) & 255; d[j + 1] = (v >>> 8) & 255; d[j + 2] = v & 255; d[j + 3] = 255; }
      tc.putImageData(img, 0, 0);
      ctx.imageSmoothingEnabled = !!smooth;
      ctx.drawImage(tmp, sx, sy, sw, sh, x, y, w, h);
      ctx.imageSmoothingEnabled = true;
    },
  };
  return { imports: gdi, flush };
}
