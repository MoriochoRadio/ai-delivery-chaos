// 로봇 한 대, 상자 하나, 개 한 마리가 있는 골목. 한 번의 물리 계산
#pragma once
#include "robot.h"
#define CON 24          // 계산을 이어 갈 접촉 기억
typedef struct { V p, ang; float mot; } JL; // 관절 충격량
typedef struct {
  const Body *o; Ground g; B b[MAXB]; int nb, box, dog; // box, dog: 조각 번호
  JL jl[MAXJ]; Q tgt[MAXJ]; float wheelT; float ang[MAXD], vel[MAXD];
  C c[MAXC]; int nc; int key[MAXS + 16][2]; float mem[MAXS + 16][2][4];
  float foot[4], stub[4], footSlip[4]; int footMat[4]; // 발마다 받은 힘
  V boxH; float boxM, strapK, strapF; int tied; V strapL; V strapA; V slide; float slack; // 끈과 상자 속 쏠림
  float hitBox, hitBody, wetBox, impact; // 이번 생각 동안의 충격
  V wind; float power; // 모터 힘 배율
  int dogOn; float dogBite; V biteL; u32 slick;
  float t;
} World;

static void add_contact(World *w, int a, int b, int s, int slot, V p, V n, float depth, float mu, float vg, int mat) {
  if (w->nc >= MAXC) return; C *c = &w->c[w->nc++]; B *A = &w->b[a]; c->a = a; c->b = b; c->s = s * 2 + slot; c->n = n; c->mu = mu; c->vg = vg; c->mat = mat; c->ra = sub(p, A->p);
  V t = ab(n.x) > 0.7f ? v3(0, 0, 1) : v3(1, 0, 0); c->t1 = cross(n, t); c->t1 = mul(c->t1, 1 / len(c->t1)); c->t2 = cross(n, c->t1);
  float im = A->im; V rn = cross(c->ra, n), r1 = cross(c->ra, c->t1), r2 = cross(c->ra, c->t2); float kn = im + dot(rn, mv(&A->I, rn)), k1 = im + dot(r1, mv(&A->I, r1)), k2 = im + dot(r2, mv(&A->I, r2));
  if (b >= 0) { B *D = &w->b[b]; c->rb = sub(p, D->p); rn = cross(c->rb, n); r1 = cross(c->rb, c->t1); r2 = cross(c->rb, c->t2); kn += D->im + dot(rn, mv(&D->I, rn)); k1 += D->im + dot(r1, mv(&D->I, r1)); k2 += D->im + dot(r2, mv(&D->I, r2)); }
  c->kn = 1 / kn; c->k1 = 1 / k1; c->k2 = 1 / k2; c->bias = depth > 0.003f ? mn((depth - 0.003f) * 0.18f / DT, 1.2f) : depth < 0 ? depth / DT : 0;
  if (w->key[s][slot]) { float *m = w->mem[s][slot]; V f = v3(m[0], m[1], m[2]); c->ln = mx(0, dot(f, n)) * 0.9f; c->l1 = dot(f, c->t1) * 0.9f; c->l2 = dot(f, c->t2) * 0.9f; } else c->ln = c->l1 = c->l2 = 0;
}
// 공 하나와 길
static void ball_ground(World *w, int bi, int s, V p, float r, float mub) {
  const Ground *g = &w->g; int ce = cellof(p.z); int slot = 0; if (p.y - r > g->top[ce] + 0.03f) goto wall;
  { V cp[2]; for (int k = 0; k < g->nc[ce] && slot < 2; k++) { const Quad *q = &g->q[g->cell[ce][k]]; float ly = q->lift ? g->liftY : 0, y0 = q->y0 + ly;
    float t = ((p.z - q->z0) * q->dz + (p.y - y0) * q->dy) / q->L2, tc = cl(t, 0, 1), xc = cl(p.x, q->xa, q->xb); V c = v3(xc, y0 + tc * q->dy, q->z0 + tc * q->dz), d = sub(p, c); float s_ = d.y * q->ny + d.z * q->nz;
    if (s_ < -q->thick || s_ > r + 0.02f) continue; V n; float dep;
    if (t == tc && xc == p.x) { n = v3(0, q->ny, q->nz); dep = r - s_; } else { if (s_ < 0) continue; float l = len(d); if (l > r || l < 1e-5f) continue; n = mul(d, 1 / l); dep = r - l; }
    int dup = 0; for (int i = 0; i < slot; i++) { V e = sub(cp[i], c); if (dot(e, e) < 1e-6f) dup = 1; } if (dup) continue;
    cp[slot] = c; add_contact(w, bi, -1, s, slot, c, n, dep, q->mu * mub, q->lift ? g->liftV : 0, q->mat); slot++; } }
wall:
  if (slot < 2) { float o = ab(p.x) + r - g->W; if (o > 0) { float sg = p.x > 0 ? 1 : -1; add_contact(w, bi, -1, s, slot, v3(sg * g->W, p.y, p.z), v3(-sg, 0, 0), o, 0.4f, 0, M_ROAD); slot++; } }
  for (; slot < 2; slot++) w->key[s][slot] = 0;
}
// 공과 상자 모양
static void ball_box(World *w, int bi, int s, V p, float r, int xi, V h, float mu) {
  B *X = &w->b[xi]; V l = mtv(&X->R, sub(p, X->p)), c = v3(cl(l.x, -h.x, h.x), cl(l.y, -h.y, h.y), cl(l.z, -h.z, h.z)), d = sub(l, c); float D = dot(d, d); if (D > r * r) { w->key[s][0] = 0; return; } V n; float dep;
  if (D > 1e-9f) { D = sq(D); n = mul(d, 1 / D); dep = r - D; } else { float x = h.x - ab(l.x), y = h.y - ab(l.y), z = h.z - ab(l.z); if (x < y && x < z) { n = v3(l.x > 0 ? 1 : -1, 0, 0); dep = x + r; } else if (y < z) { n = v3(0, l.y > 0 ? 1 : -1, 0); dep = y + r; } else { n = v3(0, 0, l.z > 0 ? 1 : -1); dep = z + r; } }
  add_contact(w, bi, xi, s, 0, add(X->p, mv(&X->R, c)), mv(&X->R, n), dep, mu, 0, -1);
}
static V errvec(const Q *a, const Q *b, const Q *t) { Q r = qmul(qconj(*a), *b); if (t) r = qmul(qconj(*t), r); float s = r.w < 0 ? -2 : 2; return v3(r.x * s, r.y * s, r.z * s); }

static void substep(World *w) {
  const Body *o = w->o; const float h = DT; B *b = w->b; int nb = w->nb; float jk[MAXJ][3], jg[MAXJ][3], jb[MAXJ][3], jm[MAXJ][3]; V ax[MAXJ][3], ra[MAXJ], rb[MAXJ], pb[MAXJ]; M K[MAXJ];
  for (int i = 0; i < nb; i++) { b[i].v.y -= GRAV * h; refresh(&b[i]); }
  b[0].v = mad(b[0].v, w->wind, h * 0.5f * b[0].im); b[w->box].v = mad(b[w->box].v, w->wind, h * 0.5f * b[w->box].im);
  // 관절 준비
  for (int i = 0; i < o->nj; i++) { const J *j = &o->j[i]; B *A = &b[j->a], *D = &b[j->b]; ra[i] = mv(&A->R, j->ra); rb[i] = mv(&D->R, j->rb); pb[i] = mul(sub(add(D->p, rb[i]), add(A->p, ra[i])), 0.25f / h);
    float im = A->im + D->im; V r = ra[i], s = rb[i]; M k; // 점을 붙드는 3x3
    V c0 = cross(mv(&A->I, cross(r, v3(1, 0, 0))), r), c1 = cross(mv(&A->I, cross(r, v3(0, 1, 0))), r), c2 = cross(mv(&A->I, cross(r, v3(0, 0, 1))), r), d0 = cross(mv(&D->I, cross(s, v3(1, 0, 0))), s), d1 = cross(mv(&D->I, cross(s, v3(0, 1, 0))), s), d2 = cross(mv(&D->I, cross(s, v3(0, 0, 1))), s);
    k.a = v3(im + c0.x + d0.x, c1.x + d1.x, c2.x + d2.x); k.b = v3(c0.y + d0.y, im + c1.y + d1.y, c2.y + d2.y); k.c = v3(c0.z + d0.z, c1.z + d1.z, im + c2.z + d2.z); K[i] = inv3(&k);
    V e; if (j->wheel) { V x = colx(&A->R), y = coly(&A->R), z = colz(&A->R), cr = cross(x, colx(&D->R)); ax[i][0] = x; ax[i][1] = y; ax[i][2] = z; e = v3(0, dot(cr, y), dot(cr, z)); } else { e = errvec(&A->q, &D->q, &w->tgt[i]); ax[i][0] = colx(&D->R); ax[i][1] = coly(&D->R); ax[i][2] = colz(&D->R); }
    float ev[3] = { e.x, e.y, e.z }; static const int bit[3] = { 1, 4, 2 };
    for (int a = 0; a < 3; a++) { V u = ax[i][a]; float kk = dot(u, add(mv(&A->I, u), mv(&D->I, u)));
      if (j->wheel && a == 0) { jg[i][a] = 1 / (h * j->kd); jb[i][a] = -w->wheelT; jm[i][a] = j->T * w->power * h; }
      else if (j->drive & bit[a]) { float g = 1 / (h * (j->kd + h * j->kp)); jg[i][a] = g; jb[i][a] = ev[a] * j->kp / (j->kd + h * j->kp); jm[i][a] = j->T * w->power * h; }
      else { jg[i][a] = 0; jb[i][a] = ev[a] * 0.25f / h; jm[i][a] = 1e9f; }
      jk[i][a] = 1 / (kk + jg[i][a]); }
    JL *l = &w->jl[i]; l->p = mul(l->p, 0.95f); push(A, ra[i], mul(l->p, -1)); push(D, rb[i], l->p); V L = add(add(mul(ax[i][0], l->ang.x), mul(ax[i][1], l->ang.y)), mul(ax[i][2], l->ang.z)); A->w = sub(A->w, mv(&A->I, L)); D->w = add(D->w, mv(&D->I, L)); }
  // 꺾이는 한계
  float lim[MAXJ]; for (int i = 0; i < o->nj; i++) { const J *j = &o->j[i]; lim[i] = 0; if (j->wheel || j->drive != 1) continue; V e = errvec(&b[j->a].q, &b[j->b].q, 0); if (e.x < j->lo) lim[i] = (j->lo - e.x) * 0.2f / h; else if (e.x > j->hi) lim[i] = -(e.x - j->hi) * 0.2f / h; }
  // 상자 끈: 부드러운 스프링. 너무 당기면 끊어짐
  B *T = &b[0], *X = &b[w->box]; V sF = v3(0, 0, 0), sT = sF, s0 = sF, s1 = sF; float sg = 0, st = 0; V sb = sF, tb = sF; M SK;
  if (w->tied) { s0 = mv(&T->R, o->tray); s1 = mv(&X->R, v3(w->slide.x, -w->boxH.y, w->slide.z)); V d = sub(add(X->p, s1), add(T->p, s0)); float kp = w->strapK, kd = kp * 0.02f, q = h * (kd + h * kp); sg = 1 / q; sb = mul(d, kp / (kd + h * kp));
    float kq = kp * 0.035f, dq = kq * 0.025f; st = 1 / (h * (dq + h * kq)); V e = errvec(&T->q, &X->q, 0); tb = mul(mv(&X->R, e), kq / (dq + h * kq));
    float im = T->im + X->im + sg; V r = s0, s = s1; B *A = T, *D = X; M k; V c0 = cross(mv(&A->I, cross(r, v3(1, 0, 0))), r), c1 = cross(mv(&A->I, cross(r, v3(0, 1, 0))), r), c2 = cross(mv(&A->I, cross(r, v3(0, 0, 1))), r), d0 = cross(mv(&D->I, cross(s, v3(1, 0, 0))), s), d1 = cross(mv(&D->I, cross(s, v3(0, 1, 0))), s), d2 = cross(mv(&D->I, cross(s, v3(0, 0, 1))), s);
    k.a = v3(im + c0.x + d0.x, c1.x + d1.x, c2.x + d2.x); k.b = v3(c0.y + d0.y, im + c1.y + d1.y, c2.y + d2.y); k.c = v3(c0.z + d0.z, c1.z + d1.z, im + c2.z + d2.z); SK = inv3(&k); }
  // 부딪힘
  w->nc = 0; for (int i = 0; i < o->ns; i++) { const S *s = &o->s[i]; V p = add(b[s->b].p, mv(&b[s->b].R, s->p)); ball_ground(w, s->b, i, p, s->r, w->slick >> i & 1 ? 0.03f : s->foot ? 1 : 0.6f); }
  { V H = w->boxH; int k0 = MAXS; for (int i = 0; i < 8; i++) { V p = add(X->p, mv(&X->R, v3((i & 1 ? 1 : -1) * (H.x - 0.02f), (i & 2 ? 1 : -1) * (H.y - 0.02f), (i & 4 ? 1 : -1) * (H.z - 0.02f)))); ball_ground(w, w->box, k0 + i, p, 0.02f, 0.6f); if (!w->tied && !w->key[k0 + i][0]) ball_box(w, w->box, k0 + i, p, 0.02f, 0, o->half[0], 0.4f); }
    if (!w->tied) for (int i = 0; i < o->ns; i++) { const S *s = &o->s[i]; if (s->b == 0) continue; V p = add(b[s->b].p, mv(&b[s->b].R, s->p)), d = sub(p, X->p); if (dot(d, d) < 0.16f && !w->key[i][0]) ball_box(w, s->b, i, p, s->r, w->box, H, 0.4f); } }
  if (w->dogOn) { B *G = &b[w->dog]; ball_ground(w, w->dog, MAXS + 8, G->p, 0.16f, 1); int k = MAXS + 9; for (int i = 0; i < o->nb && k < MAXS + 16; i++) { B *A = &b[i]; float L = i ? o->half[i].y : 0, r = 0.16f + (i ? 0.045f : 0.17f); V u = coly(&A->R), d = sub(G->p, A->p); float t = cl(dot(d, u), -L, L); V c = mad(A->p, u, t); d = sub(G->p, c); float D = dot(d, d); if (D < r * r && D > 1e-6f) { D = sq(D); V n = mul(d, 1 / D); w->key[k][0] = 0; add_contact(w, w->dog, i, k, 0, mad(c, n, r - 0.16f), n, r - D, 0.2f, 0, -2); k++; } }
    if (w->dogBite > 0) { V p = add(X->p, mv(&X->R, w->biteL)), d = sub(add(G->p, v3(0, 0.05f, 0)), p); float l = len(d); if (l > 0.02f) { float F = mn(l * 500, 90); V u = mul(d, F * h / l); V v = sub(bvel(X, sub(p, X->p)), G->v); u = mad(u, v, -h * 6); push(X, sub(p, X->p), u); G->v = mad(G->v, u, -G->im); } if (l > 0.55f) w->dogBite = 0; } }
  for (int i = 0; i < w->nc; i++) { C *c = &w->c[i]; V f = add(add(mul(c->n, c->ln), mul(c->t1, c->l1)), mul(c->t2, c->l2)); push(&b[c->a], c->ra, f); if (c->b >= 0) push(&b[c->b], c->rb, mul(f, -1)); }
  // 풀기
  for (int it = 0; it < ITER; it++) {
    if (w->tied) { V dv = add(add(sub(bvel(X, s1), bvel(T, s0)), sb), mul(sF, sg)); V f = mul(mv(&SK, dv), -1); sF = add(sF, f); push(X, s1, f); push(T, s0, mul(f, -1)); V dw = add(add(sub(X->w, T->w), tb), mul(sT, st)); V a = X->iI, c = T->iI; float k = 1 / ((a.x + a.y + a.z + c.x + c.y + c.z) / 3 + st); f = mul(dw, -k); sT = add(sT, f); X->w = add(X->w, mv(&X->I, f)); T->w = sub(T->w, mv(&T->I, f)); }
    for (int i = 0; i < o->nj; i++) { const J *j = &o->j[i]; B *A = &b[j->a], *D = &b[j->b]; JL *l = &w->jl[i]; float *la = &l->ang.x; V wr = sub(D->w, A->w), L = v3(0, 0, 0);
      for (int a = 0; a < 3; a++) { V u = ax[i][a]; float s = -(dot(wr, u) + jb[i][a] + jg[i][a] * la[a]) * jk[i][a], n = cl(la[a] + s, -jm[i][a], jm[i][a]); s = n - la[a]; la[a] = n; V im = mul(u, s); A->w = sub(A->w, mv(&A->I, im)); D->w = add(D->w, mv(&D->I, im)); wr = sub(D->w, A->w); }
      if (lim[i] != 0) { V u = ax[i][0]; float v = dot(wr, u) - lim[i]; if (lim[i] * v < 0) { float kk = 1 / (1 / jk[i][0] - jg[i][0]); V im = mul(u, -v * kk); A->w = sub(A->w, mv(&A->I, im)); D->w = add(D->w, mv(&D->I, im)); } }
      (void)L; V dv = add(sub(bvel(D, rb[i]), bvel(A, ra[i])), pb[i]), f = mul(mv(&K[i], dv), -1); l->p = add(l->p, f); push(D, rb[i], f); push(A, ra[i], mul(f, -1)); }
    for (int i = 0; i < w->nc; i++) { C *c = &w->c[i]; B *A = &b[c->a]; V v = bvel(A, c->ra); if (c->b >= 0) v = sub(v, bvel(&b[c->b], c->rb)); v.y -= c->vg;
      float s = (c->bias - dot(v, c->n)) * c->kn, n = mx(0, c->ln + s); s = n - c->ln; c->ln = n; V f = mul(c->n, s);
      float a = c->l1 - dot(v, c->t1) * c->k1, d = c->l2 - dot(v, c->t2) * c->k2, m = c->mu * c->ln, l = sq(a * a + d * d); if (l > m) { l = m / (l + 1e-9f); a *= l; d *= l; } f = add(f, add(mul(c->t1, a - c->l1), mul(c->t2, d - c->l2))); c->l1 = a; c->l2 = d;
      push(A, c->ra, f); if (c->b >= 0) push(&b[c->b], c->rb, mul(f, -1)); }
  }
  // 기록
  for (int i = 0; i < w->nc; i++) { C *c = &w->c[i]; int s = c->s >> 1, k = c->s & 1; w->key[s][k] = 1; V f = add(add(mul(c->n, c->ln), mul(c->t1, c->l1)), mul(c->t2, c->l2)); float *m = w->mem[s][k]; m[0] = f.x; m[1] = f.y; m[2] = f.z;
    if (s < o->ns && c->b < 0) { int ft = o->s[s].foot; if (ft) { w->foot[ft - 1] += c->ln; w->footMat[ft - 1] = c->mat; if (c->n.y < 0.5f) w->stub[ft - 1] += c->ln; V v = bvel(&b[c->a], c->ra); if (c->ln > 0) w->footSlip[ft - 1] = mx(w->footSlip[ft - 1], sq(v.x * v.x + v.z * v.z)); } else if (o->s[s].b == 0) w->hitBody += c->ln; }
    else if (s >= MAXS && s < MAXS + 8) { if (c->mat == M_WATER || c->mat == M_PIT) w->wetBox += h; w->hitBox += mx(0, c->ln - X->m * GRAV * h) * X->im; } }
  if (w->tied) { float f = len(sF) / h; w->impact = mx(w->impact, f * X->im); V d = sub(add(X->p, s1), add(T->p, s0)); if (f > w->strapF || dot(d, d) > 0.02f) w->tied = 0;
    V g = mtv(&X->R, v3(0, -1, 0)); float r = h * 1.6f; if (ab(g.x) > 0.12f) w->slide.x -= (g.x * 0.5f * w->boxH.x * w->slack + w->slide.x) * r; if (ab(g.z) > 0.12f) w->slide.z -= (g.z * 0.5f * w->boxH.z * w->slack + w->slide.z) * r; }
  for (int i = 0; i < nb; i++) { float l = dot(b[i].w, b[i].w); if (l > 1600) b[i].w = mul(b[i].w, 40 / sq(l)); b[i].p = mad(b[i].p, b[i].v, h); turn(&b[i], h); }
  w->t += h;
}
// 행동 -> 관절 목표
static void drive(World *w, const float *a) {
  const Body *o = w->o; for (int i = 0; i < o->nj; i++) { const J *j = &o->j[i]; int d = j->dof; if (j->wheel) { w->wheelT = o->sc[d] * cl(a[d], -1.2f, 1.2f); continue; }
    float v[3] = { 0, 0, 0 }; static const int slot[3] = { 0, 2, 1 }; for (int k = 0; k < 3; k++) if (j->drive >> k & 1) { v[slot[k]] = o->nom[d] + o->sc[d] * cl(a[d], -1.2f, 1.2f); d++; }
    Q q = qaxis(0, cl(v[0], j->lo, j->hi)); if (j->drive & 2) q = qmul(qaxis(2, v[2]), q); if (j->drive & 4) q = qmul(qaxis(1, v[1]), q); w->tgt[i] = q; }
}
static void sense_joints(World *w) {
  const Body *o = w->o; for (int i = 0; i < o->nj; i++) { const J *j = &o->j[i]; const B *A = &w->b[j->a], *D = &w->b[j->b]; int d = j->dof; V wr = mtv(&D->R, sub(D->w, A->w)); if (j->wheel) { w->ang[d] = 0; w->vel[d] = dot(sub(D->w, A->w), colx(&A->R)); continue; }
    V e = errvec(&A->q, &D->q, 0); if (j->drive & 1) { w->ang[d] = e.x; w->vel[d++] = wr.x; } if (j->drive & 2) { w->ang[d] = e.z; w->vel[d++] = wr.z; } if (j->drive & 4) { w->ang[d] = e.y; w->vel[d++] = wr.y; } }
}
static void place(World *w, V at, float yaw) {
  const Body *o = w->o; w->nb = o->nb + 2; w->box = o->nb; w->dog = o->nb + 1; for (int i = 0; i < o->nb; i++) { w->b[i] = o->tmpl[i]; w->b[i].v = w->b[i].w = v3(0, 0, 0); } float a[MAXD] = { 0 }; drive(w, a);
  w->b[0].q = qaxis(1, yaw); w->b[0].p = v3(at.x, at.y + o->stand, at.z); refresh(&w->b[0]);
  for (int i = 0; i < o->nj; i++) { const J *j = &o->j[i]; B *A = &w->b[j->a], *D = &w->b[j->b]; D->q = j->wheel ? A->q : qmul(A->q, w->tgt[i]); refresh(D); D->p = sub(add(A->p, mv(&A->R, j->ra)), mv(&D->R, j->rb)); }
  for (int i = 0; i < o->nj; i++) w->jl[i].p = w->jl[i].ang = v3(0, 0, 0); for (int i = 0; i < MAXS + 16; i++) w->key[i][0] = w->key[i][1] = 0;
  B *X = &w->b[w->box]; mass_box(X, w->boxM, w->boxH); X->q = w->b[0].q; refresh(X); X->p = add(w->b[0].p, mv(&w->b[0].R, add(o->tray, v3(0, w->boxH.y, 0)))); X->v = X->w = v3(0, 0, 0); w->tied = 1; w->slide = v3(0, 0, 0);
  B *G = &w->b[w->dog]; G->m = 9; G->im = 1.f / 9; G->iI = v3(0, 0, 0); G->q = qaxis(1, 0); G->v = G->w = v3(0, 0, 0); if (!w->dogOn) { G->p = v3(0, -50, 0); w->nb--; } refresh(G);
}
