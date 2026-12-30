// 두뇌를 작게 접어 글자로 저장하고 다시 펴기. 배달에는 늘 접었다 편 두뇌를 써서 다시 보기가 똑같이 재현됨
DC_PART(function (root) {
  'use strict';
  const DC = root.DC, O = 112, H1 = 128, H2 = 64, D = 12;
  const ACT = O * H1 + H1 + H1 * H2 + H2 + H2 * D + D + D, NP = ACT + O * H1 + H1 + H1 * H2 + H2 + H2 + 1;
  // [시작, 길이] 묶음마다 눈금을 따로 둠
  const parts = (no, critic) => { const r = []; for (let c = 0; c < (critic ? 2 : 1); c++) { let p = c ? ACT : 0; const out = c ? 1 : D; r.push([p, no * H1]); p += O * H1; for (const n of [H1, H1 * H2, H2, H2 * out, out].concat(c ? [] : [D])) { r.push([p, n]); p += n; } } return r; };
  DC.b64 = u8 => { let s = ''; for (let i = 0; i < u8.length; i += 8192) s += String.fromCharCode.apply(null, u8.subarray(i, i + 8192)); return root.btoa(s); };
  DC.unb64 = t => { const s = root.atob(t), b = new Uint8Array(s.length); for (let i = 0; i < b.length; i++) b[i] = s.charCodeAt(i); return b; };
  DC.floats = t => new Float32Array(DC.unb64(t).buffer);
  DC.pack = function (b, no, bits, critic) {
    const ps = parts(no, critic), n = ps.reduce((a, p) => a + p[1], 0), K = bits === 8 ? 127 : 32767, head = new Float32Array(4 + 2 * no + ps.length), q = bits === 8 ? new Int8Array(n) : new Int16Array(n); head.set([no, bits, critic ? 1 : 0, 0]); head.set(b.subarray(NP, NP + no), 4); head.set(b.subarray(NP + O, NP + O + no), 4 + no); let w = 0;
    ps.forEach((p, k) => { let m = 1e-9; for (let i = p[0]; i < p[0] + p[1]; i++) m = Math.max(m, Math.abs(b[i])); head[4 + 2 * no + k] = m / K; for (let i = p[0]; i < p[0] + p[1]; i++) q[w++] = Math.round(b[i] / m * K); });
    const h = new Uint8Array(head.buffer), d = new Uint8Array(q.buffer), o = new Uint8Array(h.length + d.length); o.set(h); o.set(d, h.length); return DC.b64(o);
  };
  DC.unpack = function (t) {
    const u = DC.unb64(t), f = new Float32Array(u.buffer.slice(0, 16)), no = f[0], bits = f[1], critic = f[2] > 0, ps = parts(no, critic), hl = 4 + 2 * no + ps.length, head = new Float32Array(u.buffer.slice(0, hl * 4)), q = bits === 8 ? new Int8Array(u.buffer.slice(hl * 4)) : new Int16Array(u.buffer.slice(hl * 4)), b = new Float32Array(NP + 2 * O + 1); b.fill(1, NP + O, NP + 2 * O); b.set(head.subarray(4, 4 + no), NP); b.set(head.subarray(4 + no, 4 + 2 * no), NP + O); b[NP + 2 * O] = 1e5; let r = 0;
    ps.forEach((p, k) => { const s = head[4 + 2 * no + k]; for (let i = p[0]; i < p[0] + p[1]; i++) b[i] = q[r++] * s; }); return b;
  };
});
