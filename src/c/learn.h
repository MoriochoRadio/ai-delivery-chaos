// 신경망과 PPO. 훈련기와 브라우저가 같은 코드를 씀
#pragma once
#include "task.h"
#define H1 128
#define H2 64
#define NENV 48
#define TLEN 48
#define NSAMP (NENV * TLEN)
#define NP_ACT (MAXO * H1 + H1 + H1 * H2 + H2 + H2 * MAXD + MAXD + MAXD)
#define NP_CRI (MAXO * H1 + H1 + H1 * H2 + H2 + H2 + 1)
#define NPAR (NP_ACT + NP_CRI)
typedef struct { float w[NPAR]; float mean[MAXO], var[MAXO]; float cnt; } Brain;
typedef struct { float *W1, *b1, *W2, *b2, *W3, *b3, *ls; } Lay;
static Lay lay_act(float *w) { Lay l; l.W1 = w; l.b1 = w + MAXO * H1; l.W2 = l.b1 + H1; l.b2 = l.W2 + H1 * H2; l.W3 = l.b2 + H2; l.b3 = l.W3 + H2 * MAXD; l.ls = l.b3 + MAXD; return l; }
static Lay lay_cri(float *w) { Lay l; w += NP_ACT; l.W1 = w; l.b1 = w + MAXO * H1; l.W2 = l.b1 + H1; l.b2 = l.W2 + H1 * H2; l.W3 = l.b2 + H2; l.b3 = l.W3 + H2; l.ls = 0; return l; }

// 가중치 줄을 네 개씩 묶어 더함
static void mulrows(float *restrict h, const float *restrict W, const float *restrict x, int n, int m) {
  int i = 0; for (; i + 4 <= n; i += 4) { float a = x[i], b = x[i + 1], c = x[i + 2], d = x[i + 3]; const float *restrict p = W + i * m, *restrict q = p + m, *restrict r = q + m, *restrict s = r + m; for (int j = 0; j < m; j++) h[j] += a * p[j] + b * q[j] + c * r[j] + d * s[j]; }
  for (; i < n; i++) { float a = x[i]; const float *restrict p = W + i * m; for (int j = 0; j < m; j++) h[j] += a * p[j]; }
}
static void fwd(const Lay *l, const float *restrict x, int no, int na, float *restrict h1, float *restrict h2, float *restrict y) {
  for (int j = 0; j < H1; j++) h1[j] = l->b1[j]; mulrows(h1, l->W1, x, no, H1); for (int j = 0; j < H1; j++) h1[j] = th(h1[j]);
  for (int j = 0; j < H2; j++) h2[j] = l->b2[j]; mulrows(h2, l->W2, h1, H1, H2); for (int j = 0; j < H2; j++) h2[j] = th(h2[j]);
  for (int k = 0; k < na; k++) { float s = l->b3[k]; const float *restrict w = l->W3 + k * H2; for (int j = 0; j < H2; j++) s += w[j] * h2[j]; y[k] = s; }
}
// 네 장면의 기울기를 한 번에
typedef struct { const float *x[4]; float h1[4][H1], h2[4][H2], dy[4][MAXD]; } Quad4;
static void bwd4(const Lay *l, const Lay *g, const Quad4 *z, int no, int na) {
  float d2[4][H2], d1[4][H1];
  for (int e = 0; e < 4; e++) { float *restrict d = d2[e]; const float *restrict h = z->h2[e]; for (int j = 0; j < H2; j++) d[j] = 0; for (int k = 0; k < na; k++) { float s = z->dy[e][k]; const float *restrict w = l->W3 + k * H2; float *restrict q = g->W3 + k * H2; for (int j = 0; j < H2; j++) { d[j] += s * w[j]; q[j] += s * h[j]; } g->b3[k] += s; } for (int j = 0; j < H2; j++) { d[j] *= 1 - h[j] * h[j]; g->b2[j] += d[j]; } }
  const float *restrict a = d2[0], *restrict b = d2[1], *restrict c = d2[2], *restrict d = d2[3];
  for (int i = 0; i < H1; i++) { const float *restrict w = l->W2 + i * H2; float *restrict q = g->W2 + i * H2; float s0 = 0, s1 = 0, s2 = 0, s3 = 0, t0 = z->h1[0][i], t1 = z->h1[1][i], t2 = z->h1[2][i], t3 = z->h1[3][i]; for (int j = 0; j < H2; j++) { s0 += w[j] * a[j]; s1 += w[j] * b[j]; s2 += w[j] * c[j]; s3 += w[j] * d[j]; q[j] += t0 * a[j] + t1 * b[j] + t2 * c[j] + t3 * d[j]; } d1[0][i] = s0 * (1 - t0 * t0); d1[1][i] = s1 * (1 - t1 * t1); d1[2][i] = s2 * (1 - t2 * t2); d1[3][i] = s3 * (1 - t3 * t3); }
  a = d1[0]; b = d1[1]; c = d1[2]; d = d1[3]; for (int j = 0; j < H1; j++) g->b1[j] += a[j] + b[j] + c[j] + d[j];
  for (int i = 0; i < no; i++) { float t0 = z->x[0][i], t1 = z->x[1][i], t2 = z->x[2][i], t3 = z->x[3][i]; float *restrict q = g->W1 + i * H1; for (int j = 0; j < H1; j++) q[j] += t0 * a[j] + t1 * b[j] + t2 * c[j] + t3 * d[j]; }
}
static void brain_init(Brain *b, u32 seed, float std) {
  u32 r = seed * 7919 + 17; __builtin_memset(b, 0, sizeof(*b)); for (int i = 0; i < MAXO; i++) b->var[i] = 1; b->cnt = 1e-3f;
  for (int c = 0; c < 2; c++) { Lay l = c ? lay_cri(b->w) : lay_act(b->w); for (int i = 0; i < MAXO * H1; i++) l.W1[i] = rg(&r) * 0.09f; for (int i = 0; i < H1 * H2; i++) l.W2[i] = rg(&r) * 0.10f; int n = c ? H2 : H2 * MAXD; for (int i = 0; i < n; i++) l.W3[i] = rg(&r) * (c ? 0.1f : 0.004f); if (!c) for (int i = 0; i < MAXD; i++) l.ls[i] = ln(std); }
}
FN void normx(const Brain *b, const float *o, int n, float *x) { for (int i = 0; i < n; i++) x[i] = cl((o[i] - b->mean[i]) / sq(b->var[i] + 1e-3f), -6, 6); }
static void act_mean(Brain *b, const float *obs, int no, int na, float *y) { float x[MAXO], h1[H1], h2[H2]; normx(b, obs, no, x); Lay l = lay_act(b->w); fwd(&l, x, no, na, h1, h2, y); }

typedef struct {
  Brain b; float g[NPAR], m[NPAR], v[NPAR]; float step, lr;
  const Body *o; int no, na; Env env[NENV]; Street st[NENV]; Rules ru; u32 rng, mask; float dmax, streetLen; int fresh; int custom; u32 all; int nall; /* 뒤쪽 nall 판은 all 골목에서: 배운 걸 까먹지 않게 */ Street mine; // custom: 정해진 골목만
  float X[NSAMP][MAXO], A[NSAMP][MAXD], LP[NSAMP], R[NSAMP], D[NSAMP], VV[NSAMP + NENV], ADV[NSAMP], RET[NSAMP]; int idx[NSAMP];
  // 요즘 성적
  float ep, epDone, epStars, epFall, epDist, epRet, epLost, epTime, epTr, epCond, epSpeed; float kl, ent, total;
  float clip, gamma, lam, entc; int epochs, mb, warm; float target; // warm: 이만큼은 평가하는 쪽만 다시 맞추고 몸 쓰는 쪽은 그대로 둠
} Learner;

static void new_street(Learner *L, int i) { if (L->custom) { __builtin_memcpy(&L->st[i], &L->mine, sizeof(Street)); return; } st_random(&L->st[i], rnd(&L->rng), i >= NENV - L->nall ? L->all : L->mask, L->dmax, L->streetLen); }
static void learner_init(Learner *L, const Body *o, u32 seed) {
  L->o = o; L->na = o->nd; L->rng = seed * 92821 + 7; L->lr = 3e-4f; L->clip = 0.2f; L->gamma = 0.985f; L->lam = 0.95f; L->entc = 0.002f; L->epochs = 4; L->mb = 576; L->target = 0.012f; L->step = 0;
  for (int i = 0; i < NENV; i++) { new_street(L, i); env_reset(&L->env[i], o, &L->st[i], &L->ru, rnd(&L->rng), 1); L->env[i].t = 0; } L->no = L->env[0].nobs;
}
static void collect(Learner *L) {
  int no = L->no, na = L->na; Lay a = lay_act(L->b.w), c = lay_cri(L->b.w); float h1[H1], h2[H2], y[MAXD], sd[MAXD]; for (int k = 0; k < na; k++) sd[k] = ex(a.ls[k]);
  // 보이는 값의 평균과 흔들림을 따라감
  static const float slow = 0.02f; float mo[MAXO], so[MAXO]; for (int i = 0; i < no; i++) mo[i] = so[i] = 0;
  for (int t = 0; t < TLEN; t++) for (int e = 0; e < NENV; e++) { Env *E = &L->env[e]; int s = t * NENV + e; float *x = L->X[s]; for (int i = 0; i < no; i++) { mo[i] += E->obs[i]; so[i] += E->obs[i] * E->obs[i]; } normx(&L->b, E->obs, no, x);
    fwd(&a, x, no, na, h1, h2, y); float lp = 0; for (int k = 0; k < na; k++) { float z = rg(&L->rng); L->A[s][k] = y[k] + sd[k] * z; lp -= 0.5f * z * z + a.ls[k]; } L->LP[s] = lp; float v; fwd(&c, x, no, 1, h1, h2, &v); L->VV[s] = v;
    float r = env_step(E, L->A[s]); L->D[s] = E->over ? 1 : 0;
    if (E->over || E->t > 14) { if (!E->over || E->over == END_TIME) { float q[MAXO], vv; normx(&L->b, E->obs, no, q); fwd(&c, q, no, 1, h1, h2, &vv); r += L->gamma * vv; }
      L->D[s] = 1; float k = 0.02f; L->ep++; if (E->over) { L->epDone += k * ((E->over == END_DONE) - L->epDone); L->epStars += k * (E->stars - L->epStars); } L->epFall += k * ((E->falls > 0) - L->epFall); L->epLost += k * ((E->w.tied == 0) - L->epLost); L->epDist += k * (progress(E) - E->z0 - L->epDist); L->epRet += k * (E->rew - L->epRet); L->epTime += k * (E->t - L->epTime); L->epTr += k * (E->tramples - L->epTr); L->epCond += k * (E->cond - L->epCond); L->epSpeed += k * ((progress(E) - E->z0) / E->t - L->epSpeed);
      if (rf(&L->rng) < 0.25f) new_street(L, e); env_reset(E, L->o, &L->st[e], &L->ru, rnd(&L->rng), 1); }
    L->R[s] = r; }
  L->total += NSAMP; float n = 1.f / NSAMP, k = mx(slow * 0.3f, 1 / (1 + L->b.cnt)); L->b.cnt += 1;
  for (int e = 0; e < NENV; e++) { float q[MAXO], v; normx(&L->b, L->env[e].obs, no, q); fwd(&c, q, no, 1, h1, h2, &v); L->VV[NSAMP + e] = v; float adv = 0; for (int t = TLEN - 1; t >= 0; t--) { int s = t * NENV + e; float nt = 1 - L->D[s], d = L->R[s] + L->gamma * L->VV[s + NENV] * nt - L->VV[s]; adv = d + L->gamma * L->lam * nt * adv; L->ADV[s] = adv; L->RET[s] = adv + L->VV[s]; } }
  if (!L->fresh) for (int i = 0; i < no; i++) { float m = mo[i] * n, va = so[i] * n - m * m, d = m - L->b.mean[i]; L->b.mean[i] += k * d; L->b.var[i] += k * (va + d * d * (1 - k) - L->b.var[i]); }
}
static void adam(Learner *L) {
  if (L->warm > 0) for (int i = 0; i < NP_ACT; i++) L->g[i] = 0;
  float gn = 0; for (int i = 0; i < NPAR; i++) gn += L->g[i] * L->g[i]; gn = sq(gn); float s = gn > 0.6f ? 0.6f / gn : 1; if (!(gn < 1e6f)) { for (int i = 0; i < NPAR; i++) L->g[i] = 0; return; } L->step++; float c1 = 1 - ex(L->step * -0.105360516f), c2 = 1 - ex(L->step * -0.00100050033f), lr = L->lr / c1, i2 = 1 / c2;
  for (int i = 0; i < NPAR; i++) { float g = L->g[i] * s; L->m[i] += 0.1f * (g - L->m[i]); L->v[i] += 0.001f * (g * g - L->v[i]); L->b.w[i] -= lr * L->m[i] / (sq(L->v[i] * i2) + 1e-5f); L->g[i] = 0; }
  Lay a = lay_act(L->b.w); for (int k = 0; k < MAXD; k++) a.ls[k] = cl(a.ls[k], -2.6f, 0);
}
static void improve(Learner *L) {
  int no = L->no, na = L->na; Lay a = lay_act(L->b.w), c = lay_cri(L->b.w), ga = lay_act(L->g), gc = lay_cri(L->g); float m = 0, s2 = 0; for (int i = 0; i < NSAMP; i++) m += L->ADV[i]; m /= NSAMP; for (int i = 0; i < NSAMP; i++) s2 += (L->ADV[i] - m) * (L->ADV[i] - m); float is = 1 / (sq(s2 / NSAMP) + 1e-4f);
  for (int i = 0; i < NSAMP; i++) L->idx[i] = i; float y[MAXD]; float kls = 0; int kn = 0;
  for (int ep = 0; ep < L->epochs; ep++) { for (int i = NSAMP - 1; i > 0; i--) { int j = rnd(&L->rng) % (i + 1), t = L->idx[i]; L->idx[i] = L->idx[j]; L->idx[j] = t; }
    for (int st = 0; st + L->mb <= NSAMP; st += L->mb) { float iv[MAXD], f = 1.f / L->mb, kl = 0; for (int k = 0; k < na; k++) iv[k] = ex(-a.ls[k]);
      static __thread Quad4 P, Z; for (int q = st; q < st + L->mb; q += 4) { for (int e = 0; e < 4; e++) { int s = L->idx[q + e]; const float *x = P.x[e] = Z.x[e] = L->X[s]; float *d = P.dy[e], z[MAXD]; fwd(&a, x, no, na, P.h1[e], P.h2[e], y); float lp = 0; for (int k = 0; k < na; k++) { z[k] = (L->A[s][k] - y[k]) * iv[k]; lp -= 0.5f * z[k] * z[k] + a.ls[k]; }
        float dl = lp - L->LP[s], ra = ex(cl(dl, -5, 5)), ad = (L->ADV[s] - m) * is; kl += (ra - 1) - dl; int cut = (ad > 0 && ra > 1 + L->clip) || (ad < 0 && ra < 1 - L->clip); float co = cut ? 0 : -ad * ra * f;
        for (int k = 0; k < na; k++) { d[k] = co * z[k] * iv[k]; if (ab(y[k]) > 1.2f) d[k] += 0.02f * f * (y[k] - (y[k] > 0 ? 1.2f : -1.2f)); ga.ls[k] += co * (z[k] * z[k] - 1) - L->entc * f; }
        float v; fwd(&c, x, no, 1, Z.h1[e], Z.h2[e], &v); Z.dy[e][0] = cl(v - L->RET[s], -3, 3) * f; } bwd4(&a, &ga, &P, no, na); bwd4(&c, &gc, &Z, no, 1); }
      kls += kl * f; kn++; adam(L); } }
  if (L->warm > 0) { L->warm--; if (!L->warm) L->step = 0; return; } L->kl = kls / kn; if (L->kl > L->target * 2) L->lr = mx(L->lr / 1.4f, 1e-5f); else if (L->kl < L->target * 0.5f) L->lr = mn(L->lr * 1.25f, 1.5e-3f); float en = 0; for (int k = 0; k < na; k++) en += a.ls[k]; L->ent = en / na;
}
