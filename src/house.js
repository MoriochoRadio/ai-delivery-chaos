// 배송소 규칙: 손님, 짐, 골목, 별점과 후기, 코인, 저장
DC_PART(function (root) {
  'use strict';
  const DC = root.DC;
  DC.rand = s => { let a = s >>> 0 || 1; const f = () => { a |= 0; a = a + 0x6D2B79F5 | 0; let t = Math.imul(a ^ a >>> 15, 1 | a); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; }; f.pick = a => a[f() * a.length | 0]; f.range = (a, b) => a + f() * (b - a); return f; };
  // 손님은 모두 지어낸 사람. taste: [빠르기, 상자, 예의]
  DC.GUESTS = [
    { id: 'bolt', name: '번개표 분식', want: '빨리 오는 게 최고예요', taste: [0.8, 0.1, 0.1], way: [[7, 1.5], [4, 2.5], [12, 2]], gate: '#e4502b' },
    { id: 'pot', name: '항아리 공방', want: '상자를 살살 다뤄 주세요', taste: [0.1, 0.8, 0.1], way: [[2, 2], [12, 2.5], [5, 2]], gate: '#8a5a2c', fragile: true },
    { id: 'garden', name: '화단 있는 집', want: '꽃은 밟지 말아 주세요', taste: [0.1, 0.15, 0.75], way: [[8, 3], [1, 1.5], [8, 3]], gate: '#2f7d6d' },
    { id: 'attic', name: '옥탑방 303호', want: '계단이 좀 많아요', taste: [0.34, 0.33, 0.33], way: [[1, 4], [0, 1], [1, 4]], gate: '#4b5d8f' },
    { id: 'ice', name: '빙수 가게', want: '가게 앞이 얼었어요', taste: [0.45, 0.4, 0.15], way: [[3, 2.5], [4, 2], [3, 3]], gate: '#2c7be5' },
    { id: 'dog', name: '백구네', want: '개는 안 물어요 (상자는 물어요)', taste: [0.3, 0.55, 0.15], way: [[11, 3], [1, 2], [11, 2.5]], gate: '#c98d4e' },
    { id: 'creek', name: '개울 건넛집', want: '널빤지를 건너오세요', taste: [0.2, 0.6, 0.2], way: [[6, 1.8], [10, 3], [6, 2]], gate: '#3c9a6a' },
    { id: 'top', name: '언덕 끝집', want: '바람이 세고 길이 가팔라요', taste: [0.5, 0.25, 0.25], way: [[4, 3], [10, 2.5], [2, 3]], gate: '#8d3d8f' },
    { id: 'lift', name: '승강기 빌라', want: '승강기가 낡아서 제멋대로예요', taste: [0.33, 0.33, 0.34], way: [[12, 1.5], [9, 1], [7, 1.5]], gate: '#6b7180' }
  ];
  DC.CARGO = [ { name: '솜이불', mass: 1.2, soft: 0.4 }, { name: '수박 한 통', mass: 4.2, soft: 1.2 }, { name: '생일 케이크', mass: 1.6, soft: 1.7 }, { name: '쌀 한 포대', mass: 5, soft: 0.5 }, { name: '중고 모니터', mass: 3.4, soft: 1.5 }, { name: '운동화', mass: 1.1, soft: 0.6 }, { name: '달걀 두 판', mass: 2, soft: 1.9 }, { name: '김치통', mass: 4.6, soft: 0.8 }, { name: '전집 열두 권', mass: 4.4, soft: 0.6 } ];
  DC.GEAR = [ { id: 'grip', name: '미끄럼 방지 신발', cost: 120, tell: '빙판과 젖은 길에서 덜 미끄러져요' }, { id: 'strap', name: '두꺼운 고무 끈', cost: 90, tell: '상자가 덜 떨어지고 개가 물어도 오래 버텨요' }, { id: 'wrap', name: '뽁뽁이', cost: 80, tell: '부딪혀도 상자가 절반만 상해요' }, { id: 'helmet', name: '양은냄비 헬멧', cost: 70, tell: '넘어져도 힘이 빠지지 않아요' } ];
  DC.gearOf = r => ({ grip: r.gear.grip ? 1.6 : 1, strap: r.gear.strap ? 1.7 : 1, wrap: r.gear.wrap ? 0.5 : 1, helmet: !!r.gear.helmet });
  const KEY = 'ai-delivery-chaos-1', josa = (w, a, b) => { const c = w.charCodeAt(w.length - 1); return w + (c >= 0xac00 && (c - 0xac00) % 28 ? a : b); }; DC.josa = josa;
  // 하루치 배달 세 건
  DC.makeJobs = function (day, seed) {
    const r = DC.rand(seed), left = DC.GUESTS.slice(), jobs = []; if (day < 3) left.splice(left.findIndex(g => g.id === 'lift'), 1); if (day < 2) left.splice(left.findIndex(g => g.id === 'dog'), 1);
    while (jobs.length < 3) { const g = left.splice(r() * left.length | 0, 1)[0], c = g.fragile ? { name: '유약 바른 항아리', mass: 3, soft: 1.8 } : r.pick(DC.CARGO), d = Math.min(0.9, 0.12 + 0.03 * day + r() * 0.15); jobs.push({ guest: g.id, cargo: c, segs: DC.wayOf(g, d, r), seed: r() * 1e9 | 0, d, robot: -1, done: null }); }
    return jobs;
  };
  DC.wayOf = (g, d, r) => { const s = [[0, 0, 1.4]]; g.way.forEach(w => { s.push([w[0], +Math.min(1, d * (0.85 + r() * 0.3)).toFixed(3), +(w[1] * (0.85 + r() * 0.3)).toFixed(2)]); s.push([0, 0, +(0.6 + r() * 0.6).toFixed(2)]); }); return s; };
  DC.guest = id => DC.GUESTS.find(g => g.id === id);
  // ---------- 배달 한 건을 돌리는 틀. 화면이 없어도 돌아감 ----------
  // o: {segs, seed, kind, brain(펴진 것), taste, mass, soft, gear, dogStage, script:[[번째, 할 일, ...]]}
  const gapOf = (e, z) => Math.max(0, e.z0 - z, z - e.z1);
  DC.run = function (m, i, o) {
    const R = { i, o, n: 0, over: 0, log: (o.script || []).slice(), at: 0, laugh: 0, hi: { v: 0, n: 0 }, air: 0, spin: 0, slideD: 0, ev: {}, last: null, best: [] };
    R.start = () => { R.st = m.street(o.segs, o.seed); const g = Object.assign({}, o.gear); g.wrap = (g.wrap || 1) * (o.soft || 1); m.spawn(i, { kind: o.kind, brain: o.brain, seed: o.seed + 1, mass: o.mass, taste: o.taste, grace: 3.2, dog: true, gear: g, dogStage: o.dogStage === undefined ? -1 : o.dogStage }); R.s = m.look(i); return R; };
    const act = a => { if (a[1] === 'rain') m.rain(i, a[2]); else if (a[1] === 'peel') m.peel(i, a[2], a[3]); else if (a[1] === 'shove') m.shove(i, a[2], a[3]); else if (a[1] === 'dog') m.release(i, a[2], a[3]); if (a[2] !== 0) R.ev[a[1]] = (R.ev[a[1]] || 0) + 1; if (R.onact) R.onact(a); };
    R.trouble = (...a) => { const e = [R.n].concat(a); R.log.push(e); R.at = R.log.length; act(e); };
    R.step = () => {
      if (R.over) return R.over; while (R.at < R.log.length && R.log[R.at][0] <= R.n) act(R.log[R.at++]);
      R.over = m.tick(i); R.n++; const s = R.s = m.look(i), p = R.last, r = s.raw, v = { y: r[1], up: 1 - 2 * (r[3] * r[3] + r[5] * r[5]), z: r[2], x: r[0], falls: s.falls, tied: s.tied, tr: s.tramples, bz: r[s.box + 2], by: r[s.box + 1], bites: s.bites };
      let g = 0; if (p) { const flip = Math.abs(v.up - p.up), drop = Math.max(0, p.y - v.y); if (s.down) g += flip * 6 + drop * 9 + Math.hypot(v.x - p.x, v.z - p.z) * 4; if (v.falls > p.falls) g += 3; if (!v.tied && p.tied) g += 5; if (!v.tied) g += Math.hypot(v.bz - p.bz, v.by - p.by) * 5; if (v.tr > p.tr) g += 1; if (v.bites > p.bites) g += 3; } R.last = v; R.laugh += g; R.best.push(g); if (R.best.length > 60) R.best.shift(); let q = 0; for (const b of R.best) q += b; if (q > R.hi.v) R.hi = { v: q, n: R.n }; return R.over;
    };
    R.result = () => { const s = R.s, near = R.st.segs.filter(e => e.type).sort((a, b) => gapOf(a, s.z) - gapOf(b, s.z)), seg = near[0] && gapOf(near[0], s.z) < 2 ? near[0] : null; return { end: s.over, ok: s.over === 1, stars: Math.round(s.stars * 2) / 2, raw: s.stars, t: s.t, par: s.par, cond: s.cond, falls: s.falls, gets: s.recovers, tr: s.tramples, tied: s.tied, bites: s.bites, wet: s.wet, part: s.part, ahead: r2(s.raw[s.box + 2] - s.raw[2]), left: r2(Math.max(0, s.len - s.z)), where: seg ? DC.SEG[seg.type] : '골목길', laugh: Math.round(R.laugh), hi: R.hi.n, n: R.n, ev: R.ev }; }; const r2 = x => Math.round(x * 10) / 10;
    return R;
  };
  // ---------- 후기: 미리 써 둔 문장에 실제로 일어난 일을 끼움 ----------
  const RV = [
    [r => !r.ok && !r.tied, r => `상자만 혼자 굴러다니고 있었어요. 문까지 ${r.left}m 남기고요.`],
    [r => !r.ok && r.end === 2, r => `기다리다 나가 보니 ${r.where} 앞에 누워 있었어요. 문까지 ${r.left}m였는데요.`],
    [r => !r.ok && r.end === 4, r => `${Math.round(r.t)}초를 기다렸는데 ${r.where}에서 서성이고만 있었어요.`],
    [r => r.ok && !r.tied && r.ahead > 0.4, r => `상자가 로봇보다 ${r.ahead}m 먼저 왔어요. 던지신 거죠?`],
    [r => r.ok && !r.tied, () => '상자가 문 앞에 떨어져 있었어요. 배달은 배달이네요.'],
    [r => r.bites > 0, r => `상자 모서리에 이빨 자국이 ${r.bites}군데 있어요.`],
    [r => r.wet > 0.2, () => '상자에서 물이 뚝뚝 떨어져요. 헤엄쳐 왔나요?'],
    [r => r.falls >= 3, r => `넘어지는 소리를 ${r.falls}번 셌어요. 이웃들도 창문을 열었어요.`],
    [r => r.falls > 0 && r.gets > 0 && r.ok, r => `${r.falls === 1 ? '한 번' : r.falls + '번'} 넘어지고도 일어나서 왔어요. 박수 쳤어요.`],
    [r => r.falls > 0 && r.ok, () => '넘어진 채로 도착했어요. 문턱을 베고 누워 있네요.'],
    [r => r.tr >= 2, r => `화단 ${r.tr}곳이 납작해졌어요. 이름도 지어 준 꽃이었는데.`],
    [r => r.tr === 1, () => '꽃밭에 발자국이 하나 찍혔어요. 사이즈도 알겠어요.'],
    [r => r.cond < 0.5, r => `상자가 ${Math.round((1 - r.cond) * 100)}% 찌그러져서 왔어요. 안에서 소리가 나요.`],
    [r => r.cond < 0.85, () => '상자 귀퉁이가 조금 눌렸어요. 내용물은 비밀로 할게요.'],
    [r => r.ev.peel && r.ok, () => '골목에 바나나 껍질이 있던데 그걸 지나왔어요?'],
    [r => r.ok && r.t > r.par * 1.15, r => `${Math.round(r.t)}초 걸렸어요. 라면 물 올렸다가 다 먹었어요.`],
    [r => r.ok && r.t < r.par * 0.7, r => `${Math.round(r.t)}초 만에 왔어요. 아직 결제도 안 끝났는데요.`],
    [r => r.ok && r.stars >= 4.5, () => '흠잡을 데가 없어요. 다음에도 이 로봇으로 보내 주세요.'],
    [r => r.ok, () => '무난하게 받았어요.'], [() => true, () => '아직 못 받았어요.']
  ];
  DC.review = (r, seed) => { const a = RV.filter(q => q[0](r)), o = [a[0][1](r)], b = a.slice(1, a.length - 1).filter(q => q !== a[0]); if (b.length && r.ok && r.stars < 5) o.push(b[(seed >>> 0) % Math.min(2, b.length)][1](r)); return o.join(' '); };
  DC.pay = (r, d) => ({ fare: r.ok ? Math.round(r.stars * 8 * (1 + d)) : 0, show: Math.min(60, Math.round(r.laugh * 0.6)) });
  // 별이 낮을수록 밤에 오래 연습
  DC.nightSteps = stars => Math.round((6 - stars) * 160) * 1000;
  // ---------- 저장 ----------
  DC.fresh = seed => ({ v: 1, seed: seed || (Date.now() % 1e9 | 0), day: 1, coins: 100, robots: DC.KIND.map((n, k) => ({ kind: k, name: n, brain: null, days: 0, steps: 0, gear: {}, stars: [], likes: [0, 0, 0], past: [] })), jobs: null, wall: [], hist: [], dog: 0, opt: { ghost: false } });
  DC.load = () => { try { const t = root.localStorage.getItem(KEY); const s = t && JSON.parse(t); return s && s.v === 1 ? s : null; } catch (e) { return null; } };
  DC.save = s => { try { root.localStorage.setItem(KEY, JSON.stringify(s)); return true; } catch (e) { while (s.wall.length > 4) s.wall.pop(); try { root.localStorage.setItem(KEY, JSON.stringify(s)); return true; } catch (q) { return false; } } };
  DC.wipe = () => { try { root.localStorage.removeItem(KEY); } catch (e) { /* 저장을 막은 브라우저 */ } };
  // 연습에 쓸 길: 그 길에 있던 종류들로 새 골목을 계속 만듦
  DC.maskOf = segs => segs.reduce((a, s) => s[0] ? a | 1 << s[0] : a, 0);
  // 같은 시험길 n개를 화면 없이 돌려 배달 성공률을 잼
  DC.exam = function (m, i, kind, brain, segsList, o) { let ok = 0, st = 0, fall = 0; segsList.forEach((g, k) => { m.street(g, 7000 + k); m.spawn(i, Object.assign({ kind, brain: k ? undefined : brain, seed: 9000 + k, mass: 2.5, grace: 2, dog: true }, o)); let e = 0; while (!(e = m.tick(i))); const s = m.look(i); ok += e === 1; st += s.stars; fall += s.falls; }); const n = segsList.length; return { ok: ok / n, stars: st / n, falls: fall / n }; };
  // 벌써 잘 다니는 길이면 배울 게 보이도록 더 어려운 시험길을 고름 (8판으로 미리 재 봄)
  DC.hardWays = function (m, i, kind, brain, segs, n, seed, o) { let L = 1, out; for (const k of [1, 1.5, 2.2, 3.2]) { L = k; const g = k === 1 ? segs : segs.map(s => [s[0], s[0] ? Math.min(0.95, Math.max(0.15, s[1]) * k) : 0, s[2]]); out = DC.examWays(g, n, seed); if (k === 3.2 || DC.exam(m, i, kind, brain, out.slice(0, 8), o).ok < 0.8) return { ways: out, hard: L, segs: g }; } };
  DC.examWays = (segs, n, seed) => { const r = DC.rand(seed), o = []; for (let i = 0; i < n; i++) o.push(segs.map(s => [s[0], s[0] ? Math.min(1, s[1] * (0.8 + r() * 0.4)) : 0, s[2]])); return o; };
});
