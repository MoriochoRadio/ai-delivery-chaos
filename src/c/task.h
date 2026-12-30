// 배달 한 번: 로봇이 보는 것, 별이 깎이는 순간, 끝나는 때
#pragma once
#include "street.h"
#define MAXO 112
// 손님이 무엇을 중요하게 보나. 셋을 더하면 1
typedef struct { float speed, care, manner; } Taste;
typedef struct {
  float grace;      // 넘어진 뒤 기다려 주는 시간
  float help;       // 앞으로 가면 주는 점수
  float tidy;       // 힘을 덜 쓰고 덜 떨게 하는 벌점
  float strict;     // 별점을 얼마나 크게 칠지. 다 자라면 1
  float pace;       // 이 빠르기까지만 점수
  Taste taste;
  float boxLo, boxHi, wind, push; int dog, mid;
 float flop; /* 배달을 못 한 판에서 남은 별 값의 몇 할을 깎을지 */ } Rules;
enum { END_NO, END_DONE, END_FALL, END_LOST, END_TIME, END_OUT };
typedef struct {
  World w; const Street *st; const Rules *ru; u32 rng; int alive;
  float act[MAXD], prev[MAXD]; float obs[MAXO]; int nobs;
  float t, down, lost, best, z0, cond, par; int over; u32 stepped; int tramples, falls, recovers, isdown; float bruise, paid; // cond: 상자 상태
  float rew, energy, windT, slideZ, stars, sSpeed, sCare, sManner; float phase; float airT[4], bodyT; float carry; int fail; float grip, wrap; float dogO[4], dogRest, dogTired; int bites, peeled; const float *dogW;
} Env;

// 개의 작은 신경망 (아래 dog_think). 자란 단계별로 여러 마리를 둘 수 있음
#define DI 13
#define DH 12
#define DO 4
#define DOGN (DI * DH + DH + DH * DO + DO)
#define NDOG 4
static float DOGW[NDOG][DOGN]; static int ndogs; // 0이면 타고난 버릇만
static V heading(const Env *e, float *sy, float *cy) { V f = colz(&e->w.b[0].R); float l = sq(f.x * f.x + f.z * f.z); if (l < 0.05f) { *sy = 0; *cy = 1; } else { *sy = f.x / l; *cy = f.z / l; } return f; }
static float under(const Env *e, float x, float z) { return height(&e->w.g, x, z, 0, 0); }
// 널빤지나 승강기까지 가까운 정도(0~1)와 지나갈 자리
static float path_at(const Street *S, float z, float *x, float *w) { *x = 0; *w = 1.4f; for (int i = 0; i < S->ns; i++) { const Seg *s = &S->s[i]; if ((s->type == T_PLANK || s->type == T_LIFT) && z > s->z0 - 2.2f && z < s->z1 + 0.1f) { *x = s->x; *w = s->w; return z > s->z0 - 0.4f ? 1 : (z - s->z0 + 2.2f) / 1.8f; } } return 0; }

// 승강기 앞의 빨간불: 승강기가 내 층에 없거나, 타고 있는데 아직 위층이 아니면 켜짐
static float lamp(const Env *e, float z) { const Street *S = e->st; if (S->liftHi > 0) for (int i = 0; i < S->ns; i++) { const Seg *L = &S->s[i]; if (L->type != T_LIFT) continue; float y = e->w.g.liftY; if (z > L->z0 - 1.3f && z < L->z0 - 0.1f && ab(y) > 0.1f) return 1; if (z >= L->z0 - 0.1f && z < L->z1 - 0.1f && ab(y - (L->y1 - L->y0)) > 0.1f) return 1; } return 0; }

static void observe(Env *e) {
  World *w = &e->w; const Body *o = w->o; float *p = e->obs, sy, cy; const B *t = &w->b[0], *X = &w->b[w->box]; int n = 0; heading(e, &sy, &cy); sense_joints(w);
#define PUT(v) (p[n++] = (v))
#define HX(v) ((v).x * cy - (v).z * sy)
#define HZZ(v) ((v).x * sy + (v).z * cy)
  V up = mtv(&t->R, v3(0, 1, 0)), wb = mtv(&t->R, t->w); PUT(up.x); PUT(up.y); PUT(up.z); PUT(HX(t->v)); PUT(t->v.y); PUT(HZZ(t->v)); PUT(wb.x * 0.25f); PUT(wb.y * 0.25f); PUT(wb.z * 0.25f);
  PUT(sy); PUT(cy); PUT(t->p.x);
  for (int i = 0; i < o->nd; i++) PUT(w->ang[i] - o->nom[i]);
  for (int i = 0; i < o->nd; i++) PUT(w->vel[i] * 0.08f);
  for (int i = 0; i < o->nd; i++) PUT(e->act[i]);
  for (int i = 0; i < o->nf; i++) { PUT(mn(w->foot[i] * 0.05f, 3)); PUT(mn(w->footSlip[i], 2)); }
  V s = sub(X->p, t->p), l = mtv(&t->R, s); PUT(w->tied); PUT((l.x - o->tray.x) * 3); PUT((l.y - o->tray.y - w->boxH.y) * 3); PUT((l.z - o->tray.z) * 3); PUT(w->slide.x * 10); PUT(w->slide.z * 10); PUT(w->boxM * 0.2f);
  if (w->tied) { PUT(0); PUT(0); } else { PUT(cl(HX(s), -2, 2)); PUT(cl(HZZ(s), -2, 2)); }
  float base = t->p.y - o->stand, foot = height(&w->g, t->p.x, t->p.z, 0, 0); static const float zs[8] = { -0.3f, -0.05f, 0.15f, 0.3f, 0.45f, 0.65f, 0.9f, 1.3f }; float mu;
  for (int i = 0; i < 8; i++) for (int k = -1; k <= 1; k += 2) { float x = t->p.x + k * 0.17f * cy + zs[i] * sy, z = t->p.z - k * 0.17f * sy + zs[i] * cy; mu = 0.9f; float h = height_from(&w->g, x, z, &mu, 0, foot); PUT(cl(h - base, -0.8f, 0.8f) * 2); if (k < 0 && (i == 1 || i == 3 || i == 5 || i == 7)) { for (int q = 0; q < e->st->nf; q++) { const Spot *f = &e->st->f[q]; if (f->kind == 1 && ab(f->z - z) < 0.3f && ab(f->x - x) < 0.3f) mu = 0.05f; } PUT((0.9f - mu) * 2); } }
  float px, pw, pn = path_at(e->st, t->p.z + 0.3f, &px, &pw); PUT((px - t->p.x) * pn); PUT((1.4f - pw) * pn);
  { const Spot *b[2] = { 0, 0 }; float d[2] = { 2.6f, 2.6f }; for (int q = 0; q < e->st->nf; q++) { const Spot *f = &e->st->f[q]; if (f->kind) continue; float dz = f->z - t->p.z; if (dz < -0.4f || dz > 2.6f) continue; if (dz < d[0]) { d[1] = d[0]; b[1] = b[0]; d[0] = dz; b[0] = f; } else if (dz < d[1]) { d[1] = dz; b[1] = f; } } // 가까운 화단 둘. 다가갈수록 서서히 크게 보임
    for (int k = 0; k < 2; k++) if (b[k]) { float near = 1 - mx(0, d[k]) / 2.6f; PUT(near); PUT((b[k]->x - t->p.x) * near); PUT(b[k]->r * 4 * near); } else { PUT(0); PUT(0); PUT(0); } }
  if (w->dogOn) { const B *G = &w->b[w->dog]; V d = sub(G->p, t->p); PUT(1); PUT(cl(d.x, -2, 2)); PUT(cl(d.z, -2, 2)); PUT(cl(G->v.x - t->v.x, -3, 3) * 0.5f); PUT(cl(G->v.z - t->v.z, -3, 3) * 0.5f); PUT(w->dogBite > 0); } else for (int i = 0; i < 6; i++) PUT(0);
  PUT(sn(e->phase)); PUT(cs(e->phase)); PUT(lamp(e, t->p.z)); PUT(mn(e->st->g.len - t->p.z, 3) * 0.4f);
  e->nobs = n;
  for (int i = 0; i < n; i++) if (!(p[i] > -20 && p[i] < 20)) p[i] = 0;
}
static float progress(const Env *e) { const World *w = &e->w; float a = w->b[0].p.z, b = w->b[w->box].p.z; return w->tied ? a : mn(b, a + 3.f); }

static void lift_step(Env *e, float h) { const Street *S = e->st; if (S->liftHi <= 0) return; float P = S->liftT, t = e->w.t + e->windT, k = t / P - __builtin_floorf(t / P), y, v; // 멈춤 30%, 오름 20%, 멈춤 30%, 내림 20%
  float H = S->liftHi; if (k < 0.3f) y = 0, v = 0; else if (k < 0.5f) { y = H * (k - 0.3f) / 0.2f; v = H / 0.2f / P; } else if (k < 0.8f) y = H, v = 0; else { y = H * (1 - (k - 0.8f) / 0.2f); v = -H / 0.2f / P; } (void)h; e->w.g.liftY = y; e->w.g.liftV = v; }

static void env_reset(Env *e, const Body *o, const Street *S, const Rules *ru, u32 seed, float power) {
  u32 r = seed ? seed : 1; __builtin_memset(e, 0, sizeof(*e)); World *w = &e->w; e->st = S; e->ru = ru; w->o = o; __builtin_memcpy(&w->g, &S->g, sizeof(Ground)); w->power = power; w->strapK = 5000; w->strapF = 420; w->slack = rf(&r);
  w->boxM = rr(&r, ru->boxLo, ru->boxHi); w->boxH = v3(rr(&r, 0.12f, 0.17f), rr(&r, 0.09f, 0.15f), rr(&r, 0.11f, 0.16f)); e->windT = rr(&r, 0, 7); e->phase = rr(&r, 0, 6.28f); lift_step(e, 0);
  float z = 0, x = rr(&r, -0.4f, 0.4f), W; if (ru->mid) { z = rr(&r, 0, S->g.len - 1.5f); x = rr(&r, -0.9f, 0.9f); float px, pw; path_at(S, z + 0.3f, &px, &pw); if (pw < 1.3f) x = px + rr(&r, -0.5f, 0.5f) * mx(0, pw - 0.15f); }
  float y = -9; for (int i = -3; i <= 3; i++) y = mx(y, under(e, x, z + i * 0.1f)); (void)W; w->dogOn = 0; if (ru->dog && S->hasDog) w->dogOn = 1;
  if (ndogs) e->dogW = DOGW[rnd(&r) % ndogs]; place(w, v3(x, y, z), rr(&r, -0.25f, 0.25f)); if (w->dogOn) { w->b[w->dog].p = v3(rr(&r, -1.2f, 1.2f), 0, z + rr(&r, 1.5f, 4)); w->b[w->dog].p.y = under(e, 0, w->b[w->dog].p.z) + 0.2f; if (w->b[w->dog].p.y < -8) w->b[w->dog].p.y = y; }
  if (ru->mid && ru->grace > 0 && rf(&r) < 0.12f) { // 넘어진 채로 시작해서 일어나기 연습
    Q q = qmul(qaxis(0, rr(&r, -2.6f, 2.6f)), qaxis(2, rr(&r, -2.6f, 2.6f))); M m = qmat(q); V c = w->b[0].p; for (int i = 0; i <= o->nb; i++) { w->b[i].p = add(add(c, mv(&m, sub(w->b[i].p, c))), v3(0, 0.12f, 0)); w->b[i].q = qmul(q, w->b[i].q); } e->isdown = 1; }
  float v0 = e->isdown ? 0 : ru->mid ? rr(&r, 0, 0.8f) : 0; for (int i = 0; i < w->nb; i++) if (i != w->dog) w->b[i].v = v3(0, 0, v0);
  e->grip = e->wrap = e->bruise = 1; e->rng = r; e->z0 = e->best = z; e->cond = 1; e->par = 2 + (S->g.len - z) / 0.75f; e->alive = 1; for (int i = 0; i < w->nb; i++) refresh(&w->b[i]); observe(e);
}
static void dog_step(Env *e, int first);
// 바나나 껍질 위에 있는 공은 미끄러움. 밟으면 껍질도 함께 밀림
static void peels(Env *e) { World *w = &e->w; const Body *o = w->o; w->slick = 0; for (int q = 0; q < e->st->nf; q++) { const Spot *f = &e->st->f[q]; if (f->kind != 1) continue; for (int i = 0; i < o->ns; i++) { const S *s = &o->s[i]; V p = add(w->b[s->b].p, mv(&w->b[s->b].R, s->p)); float dx = p.x - f->x, dz = p.z - f->z; if (dx * dx + dz * dz < (f->r + s->r) * (f->r + s->r)) { w->slick |= 1u << i; if (s->foot && w->foot[s->foot - 1] > 0) e->peeled = 1; } } } }
// 한 번 생각한 만큼 앞으로. 돌려주는 값은 이번에 받은 점수
static float env_step(Env *e, const float *a) {
  World *w = &e->w; const Body *o = w->o; const Rules *ru = e->ru; const float h = 1.f / HZ; float rate = 0, a0 = progress(e);
  for (int i = 0; i < o->nd; i++) { float v = cl(a[i], -1.2f, 1.2f), d = v - e->act[i]; rate += d * d; e->prev[i] = e->act[i]; e->act[i] = v; }
  drive(w, e->act); for (int i = 0; i < 4; i++) w->foot[i] = w->footSlip[i] = w->stub[i] = 0; w->hitBox = w->hitBody = w->impact = 0; float wet0 = w->wetBox;
  const Seg *sg = seg_at(e->st, w->b[0].p.z); w->wind = v3(0, 0, 0); if (sg && sg->type == T_WIND) { float q = sn(w->t * 1.7f + e->windT) + 0.6f * sn(w->t * 3.1f + 2 * e->windT); w->wind = v3(q * (8 + 26 * sg->d), 0, -ab(q) * 14 * sg->d); }
  w->wind = add(w->wind, v3(ru->wind * sn(w->t * 1.3f + e->windT), 0, 0));
  if (ru->push > 0 && rf(&e->rng) < 0.012f) w->b[0].v = add(w->b[0].v, v3(rr(&e->rng, -1, 1) * ru->push, 0, rr(&e->rng, -1, 1) * ru->push));
  float en = 0; for (int s = 0; s < SUB; s++) { lift_step(e, DT); if (w->dogOn) dog_step(e, s == 0); peels(e); substep(w); }
  for (int i = 0; i < o->nj; i++) { const J *j = &o->j[i]; V l = w->jl[i].ang; V wr = mtv(&w->b[j->b].R, sub(w->b[j->b].w, w->b[j->a].w)); if (j->wheel) en += ab(l.x * wr.x); else en += ab((j->drive & 1 ? l.x : 0) * wr.x) + ab((j->drive & 2 ? l.z : 0) * wr.z) + ab((j->drive & 4 ? l.y : 0) * wr.y); } en /= DT; e->energy += en * h;
  e->t += h; e->phase += 2 * PI * 1.7f * h; if (e->phase > 2 * PI) e->phase -= 2 * PI;
  const B *T = &w->b[0], *X = &w->b[w->box]; float a1 = progress(e), sy, cy; heading(e, &sy, &cy);
  // --- 별이 깎이는 일 ---
  float dc = 0; if (w->hitBox > 0.4f) dc += 0.05f * mn(w->hitBox - 0.4f, 4); if (w->impact > 45) dc += 0.0008f * mn(w->impact - 45, 100); dc += 0.25f * (w->wetBox - wet0); if (w->dogOn && w->dogBite > 0) dc += 0.06f * h; dc = mn(dc * e->wrap, e->cond); e->cond -= dc;
  int tr = 0; for (int i = 0; i < o->ns; i++) { const S *s = &o->s[i]; if (!s->foot || w->foot[s->foot - 1] <= 0) continue; V p = add(w->b[s->b].p, mv(&w->b[s->b].R, s->p)); for (int q = 0; q < e->st->nf; q++) { const Spot *f = &e->st->f[q]; if (f->kind || e->stepped >> q & 1) continue; float dx = p.x - f->x, dz = p.z - f->z; if (dx * dx + dz * dz < f->r * f->r) { e->stepped |= 1u << q; tr++; } } } e->tramples += tr;
  // 승강기가 다른 층에 있으면 기다리는 동안은 시간 벌점도, 앞으로 간 점수도 없음
  int waiting = lamp(e, T->p.z) > 0, pit = 0; if (waiting) for (int i = 0; i < e->st->ns; i++) { const Seg *L = &e->st->s[i]; if (L->type == T_LIFT && T->p.z > L->z0 - 0.3f && T->p.z < L->z1 && w->g.liftY > 0.1f && T->p.y - L->y0 - w->g.liftY < 0.2f) pit = 1; }
  float r = 0; const Taste *ta = &ru->taste; const float K = 8 * ru->strict; // 별 하나가 점수 둘
  { float c = (waiting ? 0 : ta->speed * h / e->par * 0.8f) + ta->care * dc + ta->manner * mx(0, mn(1, 0.34f * e->tramples) - mn(1, 0.34f * (e->tramples - tr))); e->paid += c; r -= K * c; } // 화단은 세 번까지만 (예의 별은 0보다 못 내려감)
  // --- 배우는 걸 돕는 점수 ---
  float v = (a1 - a0) / h, pace = ru->pace * (0.6f + 1.2f * ta->speed); /* 급한 손님일수록 더 빨리 간 것까지 쳐 줌 */ r += ru->help * (v > 0 ? (waiting ? 0 : mn(v, pace)) : v) * h;
  if (!waiting && v < 0.1f) r -= ru->help * 0.3f * h; // 겁먹고 서 있지 않기
  if (pit) r -= ru->help * 3 * mx(v, 0) * h; else if (waiting && ab(v) < 0.25f) r += ru->help * 0.5f * h; // 승강기가 올라가 있는데 구멍으로 걸어 들어가지 말고 앞에서 기다리기
  { float px, pw; path_at(e->st, T->p.z + 0.3f, &px, &pw); if (pw < 1.3f) r -= ru->help * 0.8f * h * mx(0, ab(T->p.x - px) - mx(0.05f, pw - 0.24f)); } r -= 0.10f * ru->help * h * (1 - mx(0, T->R.b.y)) * 4; r -= ru->tidy * h * (en * 0.0012f + rate * 0.35f + 0.02f * dot(T->w, T->w)); r -= ru->help * 0.3f * h * (sy * sy + (cy < 0 ? 1 : 0));
  // 화단을 아끼는 손님일수록 앞에 있는 화단에서 미리 비켜서기
  for (int q = 0; q < e->st->nf; q++) { const Spot *f = &e->st->f[q]; float dz = f->z - T->p.z; if (f->kind || dz < -0.1f || dz > 1.4f) continue; r -= ru->help * 4 * ta->manner * mx(v, 0) * h * mx(0, f->r + 0.26f - ab(f->x - T->p.x)); }
  // 발을 끌지 말고 들기: 발이 떠 있던 시간에 상, 턱에 발을 차면 벌 (바퀴는 빼고)
  for (int i = o->kind == K_WHEEL; i < o->nf; i++) { if (w->foot[i] > 0) { if (v > 0.15f) r += ru->help * 0.5f * mx(0, mn(e->airT[i], 0.45f) - 0.12f); e->airT[i] = 0; } else e->airT[i] += h; r -= ru->help * 0.008f * mn(w->stub[i], 3); }
  // 넘어짐
  e->bodyT = w->hitBody > 0 ? e->bodyT + h : 0;
  float floorY = under(e, T->p.x, T->p.z); int dn = T->R.b.y < 0.45f || T->p.y - floorY < 0.42f * o->stand || e->bodyT > 0.12f; if (dn && !e->isdown) { e->isdown = 1; e->falls++; w->power *= e->bruise; r -= 0.35f; e->down = 0; } if (dn) { e->down += h; r -= 0.5f * h; } else if (e->isdown) { e->carry += h; if (e->carry > 0.5f) { e->isdown = 0; e->recovers++; e->carry = 0; r += 0.3f; } }
  if (dn) e->carry = 0; if (!w->tied) { if (e->lost == 0) r -= 0.7f; e->lost += h; }
  float gl = e->st->g.len; e->fail = 0;
  if ((w->tied && T->p.z > gl) || (!w->tied && X->p.z > gl - 0.4f && dot(X->v, X->v) < 0.05f && ab(X->p.y - e->st->g.goalY) < 0.6f)) { e->over = END_DONE; }
  else if (e->isdown && e->down > ru->grace) { e->over = END_FALL; } else if (e->lost > 2.5f + (ru->grace > 1 ? 1.5f : 0)) { e->over = END_LOST; }
  else if (e->t > 3 * e->par) e->over = END_TIME;
  if (e->over) { e->sSpeed = cl(1.4f - 0.8f * e->t / e->par, 0, 1); e->sCare = e->cond; e->sManner = cl(1 - 0.34f * e->tramples, 0, 1); int ok = e->over == END_DONE; e->stars = ok ? 1 + 4 * (ta->speed * e->sSpeed + ta->care * e->sCare + ta->manner * e->sManner) : 1; if (!w->tied) e->stars = mx(1, e->stars - 1); r += ok ? 1.5f : e->over == END_TIME ? 0 : -1.0f; if (!ok) r -= ru->flop * K * mx(0, 1 - e->paid); /* 배달을 못 하면 별 하나짜리: 남은 별 값의 60%를 한꺼번에 */ }
  if (!(dot(T->p, T->p) < 1e6f)) { e->over = END_OUT; r = -1; }
  e->rew += r; observe(e); return r;
}
// ---------- 개 ----------
// 작은 신경망 하나. 상자와 로봇이 어디로 가는지 보고 달릴 방향, 뛸지, 놓을지를 정함
static void dog_think(Env *e, float *o) {
  World *w = &e->w; const B *G = &w->b[w->dog], *X = &w->b[w->box], *T = &w->b[0]; V d = sub(X->p, G->p), t = sub(T->p, G->p); float l = sq(d.x * d.x + d.z * d.z) + 1e-3f;
  float in[DI] = { cl(d.x, -3, 3), cl(d.z, -3, 3), d.y * 2, d.x / l, d.z / l, mn(l, 3), (X->v.x - G->v.x) * 0.5f, (X->v.z - G->v.z) * 0.5f, cl(t.x, -2, 2), cl(t.z, -2, 2), w->dogBite > 0, w->tied, 1 };
  const float *q = e->dogW; if (!q) { int hold = w->dogBite > 0; o[0] = hold ? -d.x / l * 0.6f : d.x / l; o[1] = hold ? -0.8f : d.z / l; o[2] = l < 0.55f && !hold ? 1 : -1; o[3] = -1; return; }
  float h[DH]; for (int j = 0; j < DH; j++) { float s = q[DI * DH + j]; for (int i = 0; i < DI; i++) s += q[j * DI + i] * in[i]; h[j] = th(s); } q += DI * DH + DH; for (int k = 0; k < DO; k++) { float s = q[DH * DO + k]; for (int j = 0; j < DH; j++) s += q[k * DH + j] * h[j]; o[k] = th(s); }
}
static void dog_step(Env *e, int first) {
  World *w = &e->w; B *G = &w->b[w->dog], *X = &w->b[w->box]; if (first) dog_think(e, e->dogO); const float *o = e->dogO; int gr = w->key[MAXS + 8][0]; float mu = 0.9f; height(&w->g, G->p.x, G->p.z, &mu, 0); e->dogRest = mx(0, e->dogRest - DT);
  if (gr) { float acc = 16 * mn(mu, 0.9f), sp = w->dogBite > 0 ? 1.8f : 2.9f, n = sq(o[0] * o[0] + o[1] * o[1]); n = n > 1 ? sp / n : sp; float vx = o[0] * n - G->v.x, vz = o[1] * n - G->v.z, k = sq(vx * vx + vz * vz) + 1e-3f, s = mn(acc * DT, k) / k; G->v.x += vx * s; G->v.z += vz * s; if (o[2] > 0.3f && e->dogRest <= 0 && w->dogBite <= 0) { G->v.y = 3.3f; e->dogRest = 0.7f; } }
  if (w->dogBite <= 0) { V m = add(G->p, v3(0, 0.06f, 0)), l = mtv(&X->R, sub(m, X->p)), h = w->boxH, c = v3(cl(l.x, -h.x, h.x), cl(l.y, -h.y, h.y), cl(l.z, -h.z, h.z)), d = sub(l, c); if (e->dogTired <= 0 && dot(d, d) < 0.2f * 0.2f) { w->dogBite = 1; w->biteL = c; e->bites++; e->dogTired = 2.2f; } else e->dogTired -= DT; }
  else { w->strapF -= w->strapF * 1.3f * DT; w->dogBite -= DT / (w->tied ? 1.5f : 4); if (o[3] > 0.6f) w->dogBite = 0; if (w->dogBite < 0) w->dogBite = 0; }
}
