// 브라우저에서 부르는 문. tools/build.sh 가 src/chaos.wasm.js 로 바꿈
#include "learn.h"
#define E(n) __attribute__((export_name(#n)))
#define ACT 4          // 화면에 한꺼번에 나오는 배달 수 (주인공, 어제의 나 ...)
#define SNAP 150
void *memset(void *d, int c, unsigned long n) { char *p = d; while (n--) *p++ = (char)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { char *p = d; const char *q = s; while (n--) *p++ = *q++; return d; }
static Body body[NKIND]; static int ready; static Learner L;
static Street work; static Street stage[ACT]; static Env env[ACT]; static Brain brain[ACT]; static Rules rules[ACT]; static float snap[ACT][SNAP], geo[MAXB * 8 + MAXS * 6 + 40];
static void init(void) { if (!ready) { for (int k = 0; k < NKIND; k++) build(&body[k], k); ready = 1; } }
E(npar) int npar(void) { return NPAR; } E(npact) int npact(void) { return NP_ACT; } E(brainlen) int brainlen(void) { return sizeof(Brain) / 4; } E(maxo) int maxo(void) { return MAXO; }
E(brainp) float *brainp(int i) { return (float *)&brain[i]; }
E(nobs) int nobs(int k) { init(); static Street S; static Env e; static Rules r; r.boxLo = r.boxHi = 1; st_begin(&S, 1); st_add(&S, 0, 0, 2); st_end(&S); env_reset(&e, &body[k], &S, &r, 1, 1); return e.nobs; }
E(nd) int nd(int k) { init(); return body[k].nd; }
// 몸 생김새: 조각 수, 받침, 선 키, 조각마다 반 크기와 무게
E(shape) float *shape(int k) { init(); const Body *o = &body[k]; float *g = geo; int n = 0; g[n++] = o->nb; g[n++] = o->nd; g[n++] = o->tray.x; g[n++] = o->tray.y; g[n++] = o->tray.z; g[n++] = o->stand; for (int i = 0; i < o->nb; i++) { g[n++] = o->half[i].x; g[n++] = o->half[i].y; g[n++] = o->half[i].z; g[n++] = o->tmpl[i].m; } return geo; }
// 길
E(st_begin) void e_begin(u32 seed) { st_begin(&work, seed); }
E(st_add) void e_add(int t, float d, float l) { st_add(&work, t, d, l); }
E(st_end) float e_end(void) { st_end(&work); return work.g.len; }
E(st_random) float e_random(u32 seed, u32 mask, float d, float len) { st_random(&work, seed, mask, d, len); return work.g.len; }
E(st_spot) void e_spot(int i, float x, float z, float r, int kind) { Street *S = i < 0 ? &work : &stage[i]; if (S->nf < MAXF) { Spot *f = &S->f[S->nf++]; f->x = x; f->z = z; f->r = r; f->kind = kind; } }
E(st_quads) float *e_quads(void) { static float o[MAXQ * 9]; for (int i = 0; i < work.g.nq; i++) { Quad *q = &work.g.q[i]; float *p = o + i * 9; p[0] = q->z0; p[1] = q->y0; p[2] = q->z1; p[3] = q->y1; p[4] = q->xa; p[5] = q->xb; p[6] = q->mu; p[7] = q->mat; p[8] = q->lift; } return o; }
E(st_nq) int e_nq(void) { return work.g.nq; }
E(st_segs) float *e_segs(void) { static float o[MAXG * 8 + 2]; for (int i = 0; i < work.ns; i++) { Seg *s = &work.s[i]; float *p = o + i * 8; p[0] = s->type; p[1] = s->d; p[2] = s->z0; p[3] = s->z1; p[4] = s->y0; p[5] = s->y1; p[6] = s->x; p[7] = s->w; } return o; }
E(st_ns) int e_ns(void) { return work.ns; }
E(st_spots) float *e_spots(void) { static float o[MAXF * 4]; for (int i = 0; i < work.nf; i++) { Spot *s = &work.f[i]; o[i * 4] = s->x; o[i * 4 + 1] = s->z; o[i * 4 + 2] = s->r; o[i * 4 + 3] = s->kind; } return o; }
E(st_nf) int e_nf(void) { return work.nf; }
E(height) float e_height(float x, float z) { return height(&work.g, x, z, 0, 0); }
// 배달
E(rule) void e_rule(int i, float sp, float ca, float ma, float grace, float dog) { Rules *r = i < 0 ? &L.ru : &rules[i]; r->taste = (Taste){ sp, ca, ma }; r->grace = grace; r->help = 0.7f; r->tidy = 1; r->pace = 1; r->strict = 1; r->dog = dog; r->boxLo = 1; r->boxHi = 4; }
E(spawn) void e_spawn(int i, int kind, u32 seed, float power, float mass) { init(); memcpy(&stage[i], &work, sizeof(Street)); rules[i].boxLo = rules[i].boxHi = mass; rules[i].mid = 0; rules[i].push = 0; rules[i].wind = 0; env_reset(&env[i], &body[kind], &stage[i], &rules[i], seed, power); }
E(gear) void e_gear(int i, float grip, float strap, float wrap, int helmet) { Env *e = &env[i]; e->grip = grip; e->w.strapF *= strap; e->wrap = wrap; e->bruise = helmet ? 1 : 0.93f; for (int k = 0; k < e->w.g.nq; k++) { Quad *q = &e->w.g.q[k]; q->mu = mn(mx(q->mu, 1), q->mu * grip); } }
E(shove) void e_shove(int i, float x, float z) { World *w = &env[i].w; for (int k = 0; k < w->o->nb; k++) w->b[k].v = add(w->b[k].v, v3(x, 0, z)); }
E(rain) void e_rain(int i, int on) { Street *S = &stage[i]; for (int k = 0; k < S->g.nq; k++) { (void)on; Quad *q = &env[i].w.g.q[k]; q->mu = mn(1, S->g.q[k].mu * env[i].grip) * (on ? (q->mat == M_ICE ? 0.7f : 0.45f) : 1); } }
E(dogin) void e_dogin(int i, float x, float z) { World *w = &env[i].w; if (w->dogOn) return; w->dogOn = 1; w->nb = w->o->nb + 2; B *G = &w->b[w->dog]; G->p = v3(x, height(&w->g, x, z, 0, 0) + 0.2f, z); G->v = v3(0, 0, 0); }
E(peel) void e_peel(int i, float x, float z) { World *w = &env[i].w; e_spot(i, x, z, 0.16f, 1); (void)w; }
E(tick) int e_tick(int i) { Env *e = &env[i]; float a[MAXD]; if (e->over) return e->over; act_mean(&brain[i], e->obs, e->nobs, e->w.o->nd, a); env_step(e, a); return e->over; }
E(look) float *e_look(int i) { Env *e = &env[i]; World *w = &e->w; float *p = snap[i]; for (int b = 0; b < w->o->nb + 2; b++) { B *q = &w->b[b]; float *s = p + b * 7; s[0] = q->p.x; s[1] = q->p.y; s[2] = q->p.z; s[3] = q->q.x; s[4] = q->q.y; s[5] = q->q.z; s[6] = q->q.w; }
  float *s = p + 90; s[0] = w->o->nb; s[1] = w->tied; s[2] = e->cond; s[3] = e->t; s[4] = e->par; s[5] = e->falls; s[6] = e->recovers; s[7] = e->tramples; s[8] = e->over; s[9] = e->stars; s[10] = e->sSpeed; s[11] = e->sCare; s[12] = e->sManner; s[13] = w->dogOn; s[14] = w->dogBite; s[15] = w->g.liftY; s[16] = w->hitBox; s[17] = w->hitBody; s[18] = e->isdown; s[19] = progress(e); s[20] = e->st->g.len; s[21] = w->boxH.x; s[22] = w->boxH.y; s[23] = w->boxH.z; s[24] = w->boxM; s[25] = e->stepped; s[26] = w->wetBox; s[27] = w->wind.x; s[28] = e->energy; for (int k = 0; k < 4; k++) { s[30 + k] = w->foot[k]; s[34 + k] = w->footMat[k]; s[38 + k] = w->footSlip[k]; } s[42] = w->slide.x; s[43] = w->slide.z; s[44] = e->rew; s[45] = w->impact; s[46] = e->bites; return p; }
E(dogp) float *dogp(int i, int n) { ndogs = n; return DOGW[i]; } E(dogn) int dogn(void) { return DOGN; } E(dogpick) void dogpick(int i, int k) { env[i].dogW = k < 0 ? 0 : DOGW[k]; }
// 훈련
E(t_brain) float *t_brain(void) { return (float *)&L.b; }
E(t_init) void t_init(int kind, u32 seed, u32 mask, float d, float len, int custom, float push, int warm, float strict, u32 all, float keep) { init(); L.all = all; L.nall = (int)(keep * NENV); L.mask = mask; L.dmax = d; L.streetLen = len; L.custom = custom; if (custom) memcpy(&L.mine, &work, sizeof(Street)); L.ru.mid = 1; L.ru.push = push; for (int i = 0; i < NPAR; i++) L.g[i] = L.m[i] = L.v[i] = 0; L.total = L.ep = L.epDone = L.epStars = L.epFall = L.epDist = L.epRet = L.epLost = L.epTime = L.epTr = L.epCond = L.epSpeed = 0; learner_init(&L, &body[kind], seed); L.warm = warm; L.ru.strict = strict; }
// 밤 연습은 짧아서 두뇌가 출렁거림: 조금씩만 바꾸고(target), 지나온 두뇌들의 평균(avg)을 씀
static Brain avg; static float ema; E(t_avg) float *t_avg(void) { return (float *)(ema > 0 ? &avg : &L.b); } E(t_calm) void t_calm(float target, float k, float flop) { L.ru.flop = flop; L.target = target; ema = k; memcpy(&avg, &L.b, sizeof(Brain)); }
E(t_new) void t_new(u32 seed) { brain_init(&L.b, seed, 0.5f); }
E(t_iter) float *t_iter(float lr) { static float o[14]; if (lr > 0) L.lr = lr; collect(&L); improve(&L); if (ema > 0) { float *a = (float *)&avg, *b = (float *)&L.b; for (int i = 0; i < (int)(sizeof(Brain) / 4); i++) a[i] += (b[i] - a[i]) * ema; } float z[] = { L.epDone, L.epStars, L.epFall, L.epLost, L.epDist, L.epRet, L.epTime, L.epTr, L.epCond, L.epSpeed, L.kl, L.ent, L.lr, L.total }; for (int i = 0; i < 14; i++) o[i] = z[i]; return o; }
