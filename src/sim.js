// 물리와 두뇌(WebAssembly)를 부르는 얇은 껍데기
DC_PART(function (root) {
  'use strict';
  const DC = root.DC;
  DC.SEG = ['평지', '오르막 계단', '내리막 계단', '빙판', '오르막', '내리막', '널빤지', '물웅덩이', '화단', '낡은 승강기', '골바람', '개', '깨진 보도'];
  DC.KIND = ['상다리', '성큼이', '굴렁이', '장대'];
  DC.END = { 1: '배달', 2: '넘어짐', 3: '짐을 놓침', 4: '시간 초과', 5: '골목 밖' };
  let mod = null;
  const bytes = () => { const s = root.atob(root.CHAOS_WASM), b = new Uint8Array(s.length); for (let i = 0; i < b.length; i++) b[i] = s.charCodeAt(i); return b; };
  DC.machine = function () {
    if (!mod) mod = new WebAssembly.Module(bytes());
    const x = new WebAssembly.Instance(mod, {}).exports, F = (p, n) => new Float32Array(x.memory.buffer, p, n), BL = x.brainlen();
    const m = {
      x, BL, NACT: x.npact(), NPAR: x.npar(),
      shape(k) { const g = F(x.shape(k), 60), nb = g[0], o = { nb, nd: g[1], tray: [g[2], g[3], g[4]], stand: g[5], part: [] }; for (let i = 0; i < nb; i++) o.part.push({ half: [g[6 + i * 4], g[7 + i * 4], g[8 + i * 4]], mass: g[9 + i * 4] }); return o; },
      // segs: [[종류, 어려움, 길이], ...]
      street(segs, seed, spots) { x.st_begin(seed >>> 0); for (const s of segs) x.st_add(s[0], s[1], s[2]); x.st_end(); for (const f of spots || []) x.st_spot(-1, f[0], f[1], f[2], f[3]); return m.readStreet(); },
      randomStreet(seed, mask, d, len) { x.st_random(seed >>> 0, mask, d, len); return m.readStreet(); },
      readStreet() { const q = F(x.st_quads(), x.st_nq() * 9), s = F(x.st_segs(), x.st_ns() * 8), f = F(x.st_spots(), x.st_nf() * 4), o = { quads: [], segs: [], spots: [], len: 0 };
        for (let i = 0; i < q.length; i += 9) o.quads.push({ z0: q[i], y0: q[i + 1], z1: q[i + 2], y1: q[i + 3], xa: q[i + 4], xb: q[i + 5], mu: q[i + 6], mat: q[i + 7], lift: q[i + 8] });
        for (let i = 0; i < s.length; i += 8) o.segs.push({ type: s[i], d: s[i + 1], z0: s[i + 2], z1: s[i + 3], y0: s[i + 4], y1: s[i + 5], x: s[i + 6], w: s[i + 7] });
        for (let i = 0; i < f.length; i += 4) o.spots.push({ x: f[i], z: f[i + 1], r: f[i + 2], kind: f[i + 3] }); o.len = o.segs.length ? o.segs[o.segs.length - 1].z1 + 0.5 : 1; return o; },
      height: (a, b) => x.height(a, b),
      setBrain(i, b) { const t = F(x.brainp(i), BL); t.fill(0); t.set(b); },
      spawn(i, o) { const t = o.taste || [0.34, 0.33, 0.33]; x.rule(i, t[0], t[1], t[2], o.grace === undefined ? 3 : o.grace, o.dog ? 1 : 0); if (o.brain) m.setBrain(i, o.brain); x.spawn(i, o.kind, o.seed >>> 0, o.power || 1, o.mass || 2); const g = o.gear || {}; x.gear(i, g.grip || 1, g.strap || 1, g.wrap || 1, g.helmet ? 1 : 0); if (o.dogStage !== undefined) x.dogpick(i, o.dogStage); },
      dogs(list) { for (let i = 0; i < 4; i++) F(x.dogp(i, 4), x.dogn()).set(list[i]); },
      peel(i, a, b) { x.peel(i, a, b); }, rain(i, on) { x.rain(i, on ? 1 : 0); }, shove(i, a, b) { x.shove(i, a, b); }, release(i, a, b) { x.dogin(i, a, b); },
      tick: i => x.tick(i),
      look(i) { const s = F(x.look(i), 150), n = s[90]; return { raw: s, nb: n, box: n * 7, dog: (n + 1) * 7, tied: s[91] > 0, cond: s[92], t: s[93], par: s[94], falls: s[95], recovers: s[96], tramples: s[97], over: s[98], stars: s[99], part: [s[100], s[101], s[102]], dogOn: s[103] > 0, bite: s[104], liftY: s[105], hitBox: s[106], hitBody: s[107], down: s[108] > 0, z: s[109], len: s[110], boxH: [s[111], s[112], s[113]], boxM: s[114], stepped: s[115], wet: s[116], wind: s[117], energy: s[118], foot: [s[120], s[121], s[122], s[123]], mat: [s[124], s[125], s[126], s[127]], slip: [s[128], s[129], s[130], s[131]], impact: s[135], bites: s[136] }; },
      // 훈련
      train(o) { const t = o.taste || [0.34, 0.33, 0.33]; x.rule(-1, t[0], t[1], t[2], o.grace || 0, o.dog ? 1 : 0); if (o.brain) { const b = F(x.t_brain(), BL); b.fill(0); b.set(o.brain); } else x.t_new(o.seed || 1); if (o.segs) m.street(o.segs, o.streetSeed || 1); x.t_init(o.kind, o.seed >>> 0 || 1, o.mask || 0, o.d || 0, o.len || 9, o.segs ? 1 : 0, o.push || 0, o.warm || 0, o.strict === undefined ? 1 : o.strict, o.all || 0, o.keep || 0); x.t_calm(o.target || 0.015, o.avg || 0, o.flop === undefined ? 0.6 : o.flop); },
      iter(lr) { const s = F(x.t_iter(lr || 0), 14); return { done: s[0], stars: s[1], fall: s[2], lost: s[3], dist: s[4], ret: s[5], time: s[6], tr: s[7], cond: s[8], speed: s[9], kl: s[10], std: s[11], lr: s[12], total: s[13] }; },
      trained() { return new Float32Array(F(x.t_avg(), BL)); }
    }; return m;
  };
});
