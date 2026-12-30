// Dessine les pages préparées par carte.cpp : node page.js <dossier> <Roboto-Bold en woff2> [largeur hauteur]
const { chromium } = require('playwright'), fs = require('fs'), path = require('path');
const [dir, police, L = '1920', H = '1080'] = process.argv.slice(2);
const art = path.join(__dirname, '../../Art/icones');
const img = f => 'data:image/png;base64,' + fs.readFileSync(f).toString('base64');
(async () => {
  const b = await chromium.launch();
  for (const f of fs.readdirSync(dir).filter(f => /^carte_.*\.json$/.test(f))) {
    const n = f.slice(0, -5), { wide, draws } = JSON.parse(fs.readFileSync(path.join(dir, f)));
    const h = n === 'carte_deck' ? 800 : +H, w = Math.round(wide * h / 1080), k = h / 1080;
    const p = await b.newPage({ viewport: { width: w, height: h } });
    const ic = {}; for (const d of draws) if (d.k === 2) ic[d.s] = img(path.join(art, 'carte', `T_Carte_${d.s}.png`));
    const faces = ['guerrier', 'mage'].map(c => img(fs.readdirSync(art, { recursive: true }).map(x => path.join(art, x)).find(x => x.endsWith(`T_Portrait_${c}.png`))));
    await p.setContent(`<style>@font-face{font-family:R;src:url(data:font/woff2;base64,${fs.readFileSync(police).toString('base64')})}body{margin:0;background:#3b2a22}</style><canvas id=c width=${w} height=${h}></canvas>`);
    const ppm = fs.readFileSync(path.join(dir, n + '.ppm')), N = +ppm.toString('latin1', 3, 12).split(' ')[0];
    await p.evaluate(async ({ draws, k, ic, faces, raw, N }) => {
      await document.fonts.load('20px R');
      const load = s => new Promise(r => { const i = new Image(); i.onload = () => r(i); i.src = s; });
      const I = {}; for (const s in ic) I[s] = await load(ic[s]);
      const F = []; for (const s of faces) F.push(await load(s));
      const c = document.getElementById('c').getContext('2d'); c.imageSmoothingQuality = 'high';
      const m = new OffscreenCanvas(N, N), mc = m.getContext('2d'), md = mc.createImageData(N, N), B = Uint8Array.from(atob(raw), x => x.charCodeAt(0)), off = B.length - N * N * 3;
      for (let i = 0; i < N * N; i++) { for (let j = 0; j < 3; j++) md.data[i * 4 + j] = B[off + i * 3 + j]; md.data[i * 4 + 3] = 255; } mc.putImageData(md, 0, 0);
      const say = (s, x, y, h, col, a, ink, mw) => { let px = h * k; c.font = px + 'px R'; let w = c.measureText(s).width; if (mw > 0 && w > mw * k) { px *= mw * k / w; c.font = px + 'px R'; w = mw * k; } c.textBaseline = 'middle'; const X = x * k - w * a; if (ink) { c.lineWidth = Math.max(2, px * .2); c.lineJoin = 'round'; c.strokeStyle = '#0a060c'; c.strokeText(s, X, y * k); } c.fillStyle = col; c.fillText(s, X, y * k); };
      for (const d of draws) {
        const col = `rgba(${d.c[0]},${d.c[1]},${d.c[2]},${d.c[3] / 255})`;
        if (d.k === 0) { c.fillStyle = col; c.fillRect(d.x * k, d.y * k, d.w * k, d.h * k); }
        if (d.k === 1) c.drawImage(m, d.x * k, d.y * k, d.w * k, d.h * k);
        if (d.k === 2) c.drawImage(I[d.s], (d.x - d.w / 2) * k, (d.y - d.w / 2) * k, d.w * k, d.w * k);
        if (d.k === 3) { const hex = (r, f) => { c.fillStyle = f; c.beginPath(); for (let i = 0; i < 6; i++) { const a = Math.PI / 3 * i + Math.PI / 6; c.lineTo((d.x + Math.cos(a) * r) * k, (d.y + Math.sin(a) * r) * k); } c.fill(); }; hex(d.w * .72, '#1a1016'); hex(d.w * .66, col); hex(d.w * .53, '#fff'); const s = d.w * 88 / .364 / 176; c.drawImage(F[d.i % F.length], (d.x - s / 2) * k, (d.y - s / 2) * k, s * k, s * k); }
        if (d.k === 4) say(d.s, d.x, d.y, d.h, col, d.a, d.o, d.w);
        if (d.k === 5) { c.font = d.h * k + 'px R'; let L = ''; let y = d.y; for (const w of d.s.split(' ')) { const t = L ? L + ' ' + w : w; if (c.measureText(t).width > d.w * k) { say(L, d.x, y, d.h, col, 0, 0, 0); y += d.h * 1.2; L = w; } else L = t; } say(L, d.x, y, d.h, col, 0, 0, 0); }
        if (d.k === 6) { c.strokeStyle = col; c.lineWidth = d.a * k; c.beginPath(); c.moveTo(d.x * k, d.y * k); c.lineTo(d.w * k, d.h * k); c.stroke(); }
        if (d.k === 7) { c.fillStyle = '#2b2338'; c.beginPath(); c.roundRect((d.x - 24) * k, (d.y - 19) * k, 48 * k, 38 * k, 8 * k); c.fill(); say(d.s, d.x, d.y, 24, '#f3e8cf', .5, 0, 0); }
      }
    }, { draws, k, ic, faces, raw: ppm.toString('base64'), N });
    await p.screenshot({ path: path.join(dir, n + '.png') });
    await p.close();
  }
  await b.close();
})();
