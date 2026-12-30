// 진짜 브라우저 없이 3D 장면을 그려 PNG로 남김 (headless-gl, xvfb 필요)
const Module = require('module'), path = require('path'), fs = require('fs'), vm = require('vm'); const need = n => { try { return require(n); } catch (e) { return require(path.join(process.env.HOME, 'lab/node_modules', n)); } };
const { createCanvas } = need('@napi-rs/canvas'), load = require('../tools/load.cjs'); void Module;
module.exports = function (W, H) {
  const gl = need('gl')(W, H, { preserveDrawingBuffer: true, antialias: true, alpha: false }), mk = () => { const c = createCanvas(300, 150); c.style = {}; c.addEventListener = () => {}; return c; };
  const up = gl.texImage2D.bind(gl); gl.texImage2D = (...a) => { const c = a[a.length - 1]; if (c && c.getContext) { const g = c.getContext('2d'), d = g.getImageData(0, 0, c.width, c.height).data, b = new Uint8Array(d.length), w = c.width * 4; for (let y = 0; y < c.height; y++) b.set(d.subarray(y * w, y * w + w), (c.height - 1 - y) * w); return up(a[0], a[1], a[2], c.width, c.height, 0, a[3], a[4], b); } return up(...a); };
  const view = { width: W, height: H, style: {}, addEventListener() {}, removeEventListener() {}, getContext: k => k === 'webgl2' ? null : gl }; globalThis.document = { createElement: mk, createElementNS: (n, k) => mk(k) };
  globalThis.HTMLCanvasElement = createCanvas(1, 1).constructor; const DC = load(); vm.runInThisContext(fs.readFileSync(path.join(__dirname, '../vendor/three.min.js'), 'utf8'), { filename: 'three' }); for (const f of ['robots3d.js', 'town.js', 'render.js']) vm.runInThisContext(fs.readFileSync(path.join(__dirname, '../src', f), 'utf8'), { filename: f });
  const V = DC.makeView(view); if (!V) throw new Error('WebGL 없음'); V.size(W, H); const grab = () => { const px = new Uint8Array(W * H * 4); gl.readPixels(0, 0, W, H, gl.RGBA, gl.UNSIGNED_BYTE, px); const c = createCanvas(W, H), g = c.getContext('2d'), d = g.createImageData(W, H); for (let y = 0; y < H; y++) d.data.set(px.subarray((H - 1 - y) * W * 4, (H - y) * W * 4), y * W * 4); g.putImageData(d, 0, 0); return c; };
  return { DC, V, gl, grab, createCanvas, load };
};
