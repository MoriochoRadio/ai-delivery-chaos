// 페이지 전체를 켜고 하루를 보냄 (jsdom + headless-gl). 글꼴과 배치는 확인하지 못함
const test = require('node:test'), assert = require('node:assert'), open = require('./browserish.cjs');
test.after(() => { open.closeAll(); setTimeout(() => process.exit(), 200).unref(); });
const run = (p, s) => { for (let i = 0; i < s * 30; i++) p.app.step(1 / 30); };
for (const webgl of [true, false]) test(webgl ? '3D 화면에서 하루를 보냄' : 'WebGL이 없어도 평면 화면으로 하루를 보냄', { timeout: 240000 }, async () => {
  const p = open({ width: 480, height: 300, webgl }), A = p.app, $ = p.$; assert.equal(A.state.view.three, webgl); run(p, 1); p.click('첫 출근'); const S = A.state.S; assert.equal(S.jobs.length, 3);
  for (let i = 0; i < 3; i++) { A.ACT.pick({ i, k: i }); A.ACT.send({ i }); assert.equal(A.state.mode, 'run'); run(p, 1.5); for (const d of ['rain', 'peel', 'shove', 'dog']) p.w.document.querySelector(`[data-do=${d}]`).click(); let n = 0; while (A.state.mode === 'run' && n++ < 90) run(p, 1); assert.equal(A.state.mode, 'result'); assert.ok(S.jobs[i].done.stars >= 1); if (i < 2) A.ACT.next(); }
  const steps = S.robots.map(r => r.steps); A.ACT.night(); await p.until(() => A.state.night.list.some(n => n.done > 30000), 90000, '연습'); run(p, 1); A.ACT.sleep(); await p.until(() => A.state.night.over, 60000, '재우기'); assert.ok(S.robots.some((r, k) => r.steps > steps[k] + 30000)); A.ACT.morning(); assert.equal(S.day, 2); assert.equal(A.state.mode, 'idle');
  A.ACT.comp(); run(p, 2); assert.equal(A.state.mode, 'comp'); A.ACT.stop(); for (const t of ['crew', 'wall', 'grow', 'jobs']) { $('tab-' + t).click(); assert.ok($('page-' + t).textContent.length > 10); } if (S.wall.length) { const w = S.wall[0]; A.ACT.shame({ i: 0 }); run(p, 1); assert.equal(A.state.mode, 'replay'); const R = A.state.R; while (!R.over) R.step(); const q = R.result(); assert.equal(q.falls, w.falls); assert.equal(q.laugh, w.laugh); A.ACT.stop(); }
  const saved = p.w.localStorage.getItem('ai-delivery-chaos-1'); assert.ok(saved.length < 2.5e6, String(saved.length)); assert.deepEqual(p.errors, []); p.close();
  const q = open({ width: 480, height: 300, webgl, store: { 'ai-delivery-chaos-1': saved } }); run(q, 1); assert.equal(q.app.state.S.day, 2); assert.deepEqual(q.errors, []); q.close();
});
