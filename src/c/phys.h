// 강체, 관절 모터, 접촉. 1초를 200번으로 쪼개 충격량으로 풂
#pragma once
#include "vec.h"
#define HZ 40           // 1초에 생각하는 횟수
#define SUB 5           // 생각 한 번에 물리 다섯 번
#define DT (1.f / (HZ * SUB))
#define ITER 4
#define GRAV 9.81f
#define MAXB 12         // 로봇 조각 최대 9 + 상자 + 개
#define MAXJ 9
#define MAXD 12         // 관절 자유도 최대
#define MAXS 26         // 부딪힘을 재는 공
#define MAXC 40
#define MAXQ 160
#define CELL 0.25f
#define NCELL 200
#define PERC 14

// ---------- 길: (z, y) 꺾은선을 옆으로 늘린 판들 ----------
enum { M_ROAD, M_STEP, M_ICE, M_PLANK, M_WATER, M_LIFT, M_RAMP, M_PEEL, M_PIT };
typedef struct { float z0, y0, z1, y1, xa, xb, mu, dz, dy, L2, ny, nz, thick; int mat, lift; } Quad;
typedef struct {
  Quad q[MAXQ]; int nq; short cell[NCELL][PERC]; unsigned char nc[NCELL]; float top[NCELL];
  float len, goalY, W;
  float liftY, liftV; // 승강기가 있으면 지금 높이와 빠르기
} Ground;

typedef struct { V p, v, w, iI; Q q; float im, m; M R, I; } B;
typedef struct { // 관절 설계도
  int a, b, drive, wheel, dof; // drive: 1 앞뒤(x), 2 옆(z), 4 돌리기(y)
  V ra, rb; float kp, kd, T, lo, hi; // lo, hi: 앞뒤 각도 한계
} J;
typedef struct { int b; V p; float r; int foot; } S; // 충돌 공. foot: 1부터 발 번호, 0이면 몸
typedef struct { int a, b, s; V n, t1, t2, ra, rb; float kn, k1, k2, bias, mu, ln, l1, l2, vg; int mat; } C;

FN V bvel(const B *b, V r) { return add(b->v, cross(b->w, r)); }
FN void push(B *b, V r, V j) { b->v = mad(b->v, j, b->im); b->w = add(b->w, mv(&b->I, cross(r, j))); }
static void refresh(B *b) {
  b->R = qmat(b->q); M *r = &b->R; V d = b->iI;
  V x = v3(r->a.x * d.x, r->a.y * d.y, r->a.z * d.z), y = v3(r->b.x * d.x, r->b.y * d.y, r->b.z * d.z), z = v3(r->c.x * d.x, r->c.y * d.y, r->c.z * d.z);
  b->I.a = v3(dot(x, r->a), dot(x, r->b), dot(x, r->c)); b->I.b = v3(b->I.a.y, dot(y, r->b), dot(y, r->c)); b->I.c = v3(b->I.a.z, b->I.b.z, dot(z, r->c));
}
static void turn(B *b, float h) {
  Q w = { b->w.x, b->w.y, b->w.z, 0 }, d = qmul(w, b->q); float k = 0.5f * h; Q q = { b->q.x + d.x * k, b->q.y + d.y * k, b->q.z + d.z * k, b->q.w + d.w * k };
  float s = 1 / sq(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w); q.x *= s; q.y *= s; q.z *= s; q.w *= s; b->q = q;
}
static void mass_box(B *b, float m, V h) { b->m = m; b->im = 1 / m; b->iI = v3(3 / (m * (h.y * h.y + h.z * h.z)), 3 / (m * (h.x * h.x + h.z * h.z)), 3 / (m * (h.x * h.x + h.y * h.y))); }
static void mass_rod(B *b, float m, float r, float L) { float a = m * (L * L / 12 + r * r / 4) + 0.0008f, c = 0.5f * m * r * r + 0.0008f; b->m = m; b->im = 1 / m; b->iI = v3(1 / a, 1 / c, 1 / a); }

// ---------- 길 만들기 도구 ----------
static void quad(Ground *g, float z0, float y0, float z1, float y1, float xa, float xb, float mu, int mat) {
  if (g->nq >= MAXQ) return; Quad *q = &g->q[g->nq++]; q->z0 = z0; q->y0 = y0; q->z1 = z1; q->y1 = y1; q->xa = xa; q->xb = xb; q->mu = mu; q->mat = mat;
  q->dz = z1 - z0; q->dy = y1 - y0; q->L2 = q->dz * q->dz + q->dy * q->dy; float l = 1 / sq(q->L2); q->ny = q->dz * l; q->nz = -q->dy * l; q->thick = mat == M_PLANK ? 0.07f : 0.3f; q->lift = 0;
}
static void index_ground(Ground *g) {
  for (int c = 0; c < NCELL; c++) { g->nc[c] = 0; g->top[c] = -9; }
  for (int i = 0; i < g->nq; i++) { Quad *q = &g->q[i]; int a = (int)((mn(q->z0, q->z1) + 5 - 0.24f) / CELL), b = (int)((mx(q->z0, q->z1) + 5 + 0.24f) / CELL); float t = mx(q->y0, q->y1) + (q->lift ? 2.f : 0);
    for (int c = a < 0 ? 0 : a; c <= b && c < NCELL; c++) { if (g->nc[c] < PERC) g->cell[c][g->nc[c]++] = i; if (t > g->top[c]) g->top[c] = t; } }
}
FN int cellof(float z) { int c = (int)((z + 5) / CELL); return c < 0 ? 0 : c >= NCELL ? NCELL - 1 : c; }
// 위에서 내려다본 높이, 미끄러움, 종류
// from: 이 높이에서 걸어오는 눈. 승강기 판이 한 걸음에 못 디딜 높이면 없는 것으로 보고 아래 구덩이를 봄
static float height_from(const Ground *g, float x, float z, float *mu, int *mat, float from) {
  int c = cellof(z); float h = -9; for (int k = 0; k < g->nc[c]; k++) { const Quad *q = &g->q[g->cell[c][k]]; if (q->ny < 0.2f || z < q->z0 || z > q->z1 || x < q->xa || x > q->xb) continue;
    float y = q->y0 + (z - q->z0) / q->dz * q->dy + (q->lift ? g->liftY : 0); if (q->lift && ab(y - from) > 0.22f) continue; if (y > h) { h = y; if (mu) *mu = q->mu; if (mat) *mat = q->mat; } } return h;
}
static float height(const Ground *g, float x, float z, float *mu, int *mat) { int c = cellof(z); float r = height_from(g, x, z, mu, mat, 1e9f); for (int k = 0; k < g->nc[c]; k++) { const Quad *q = &g->q[g->cell[c][k]]; float y = q->y0 + g->liftY; if (q->lift && z >= q->z0 && z <= q->z1 && x >= q->xa && x <= q->xb && y > r) { r = y; if (mu) *mu = q->mu; if (mat) *mat = q->mat; } } return r; }
