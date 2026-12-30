// 골목 만들기: 조각(계단, 빙판, 널빤지 ...)을 이어 붙임. 조각마다 어려운 정도 0~1
#pragma once
#include "world.h"
enum { T_FLAT, T_UP, T_DOWN, T_ICE, T_HILL, T_DROP, T_PLANK, T_PUDDLE, T_FLOWER, T_LIFT, T_WIND, T_DOG, T_BUMP, NSEG };
#define MAXF 24
#define MAXG 24
typedef struct { float x, z, r; int kind; } Spot;           // 화단, 바나나
typedef struct { int type; float d, z0, z1, y0, y1, x, w; } Seg; // x, w: 지나갈 수 있는 가운데와 반폭
typedef struct { Ground g; Seg s[MAXG]; int ns; Spot f[MAXF]; int nf; float z, y; float liftLo, liftHi, liftT; u32 rng; int hasDog; } Street;

static void st_begin(Street *S, u32 seed) { S->g.nq = 0; S->ns = S->nf = 0; S->rng = seed * 2654435761u + 12345u; if (!S->rng) S->rng = 1; S->hasDog = 0; S->g.W = 1.6f; S->g.liftY = S->g.liftV = 0; S->liftLo = S->liftHi = 0; S->liftT = 6; S->z = 0; S->y = 0; quad(&S->g, -4, 0, 0, 0, -1.6f, 1.6f, 0.9f, M_ROAD); }
static void lay(Street *S, float dz, float dy, float mu, int mat) { quad(&S->g, S->z, S->y, S->z + dz, S->y + dy, -1.6f, 1.6f, mu, mat); S->z += dz; S->y += dy; }
static void st_add(Street *S, int type, float d, float L) {
  if (S->ns >= MAXG) return; u32 *r = &S->rng; Seg *s = &S->s[S->ns++]; s->type = type; s->d = d; s->z0 = S->z; s->y0 = S->y; s->x = 0; s->w = 1.4f;
  switch (type) {
    case T_UP: case T_DOWN: { int n = (int)(3 + L); float rise = 0.05f + 0.13f * d, run = 0.42f - 0.12f * d; if (n > 12) n = 12; for (int i = 0; i < n; i++) { if (type == T_UP) { lay(S, 0, rise, 0.8f, M_STEP); lay(S, run, 0, 0.8f, M_STEP); } else { lay(S, 0, -rise, 0.8f, M_STEP); lay(S, run, 0, 0.8f, M_STEP); } } break; }
    case T_ICE: lay(S, L, 0, 0.30f - 0.23f * d, M_ICE); break;
    case T_HILL: lay(S, L, L * (0.06f + 0.30f * d), 0.9f, M_RAMP); break;
    case T_DROP: lay(S, L, -L * (0.06f + 0.30f * d), 0.9f, M_RAMP); break;
    case T_PLANK: { float hw = 0.62f - 0.36f * d, x = rr(r, -0.7f, 0.7f) * (0.3f + 0.7f * d), z = S->z, y = S->y; s->x = x; s->w = hw; lay(S, 0, -0.55f, 0.6f, M_PIT); lay(S, L, 0, 0.6f, M_WATER); lay(S, 0, 0.55f, 0.6f, M_PIT); quad(&S->g, z - 0.12f, y + 0.015f, z + L + 0.12f, y + 0.015f, x - hw, x + hw, 0.75f, M_PLANK); break; }
    case T_PUDDLE: lay(S, L, 0, 0.5f - 0.15f * d, M_WATER); break;
    case T_FLOWER: { int n = 1 + (int)(L * (0.35f + 0.55f * d)); float side = rf(r) < 0.5f ? -1 : 1; for (int i = 0; i < n && S->nf < MAXF; i++) { Spot *f = &S->f[S->nf++]; f->kind = 0; f->r = 0.2f + 0.14f * d; f->x = side * rr(r, 0.1f, 0.95f); f->z = S->z + (i + 0.5f) * L / n; if (rf(r) < 0.6f) side = -side; } lay(S, L, 0, 0.9f, M_ROAD); break; }
    case T_LIFT: { float H = 0.5f + 1.2f * d, z = S->z, y = S->y; S->liftLo = 0; S->liftHi = H; S->liftT = 7; quad(&S->g, z, y - 0.5f, z + 2.0f, y - 0.5f, -1.6f, 1.6f, 0.6f, M_PIT); quad(&S->g, z, y, z, y - 0.5f, -1.6f, 1.6f, 0.5f, M_PIT); quad(&S->g, z + 0.02f, y, z + 1.98f, y, -1.0f, 1.0f, 0.8f, M_LIFT); S->g.q[S->g.nq - 1].lift = 1; S->g.q[S->g.nq - 1].thick = 0.1f; quad(&S->g, z + 2.0f, y - 0.5f, z + 2.0f, y + H, -1.6f, 1.6f, 0.03f, M_PIT); /* 통로 벽은 기름칠 */ S->z += 2.0f; S->y += H; s->w = 0.95f; break; }
    case T_WIND: case T_DOG: lay(S, L, 0, 0.9f, M_ROAD); if (type == T_DOG) S->hasDog = 1; break;
    case T_BUMP: { int n = (int)(L / 0.45f); float y = S->y; for (int i = 0; i < n; i++) { float t = y + (rf(r) < 0.45f ? 0 : rr(r, 0.01f, 0.03f + 0.07f * d)); if (i == n - 1) t = y; if (ab(t - S->y) > 0.004f) lay(S, 0, t - S->y, 0.85f, M_ROAD); lay(S, 0.45f, 0, 0.85f, M_ROAD); } break; }
    default: lay(S, L, 0, 0.9f, M_ROAD);
  }
  s->z1 = S->z; s->y1 = S->y;
}
static void st_end(Street *S) { S->g.len = S->z + 0.5f; S->g.goalY = S->y; lay(S, 4.f, 0, 0.9f, M_ROAD); index_ground(&S->g); }
static const Seg *seg_at(const Street *S, float z) { for (int i = 0; i < S->ns; i++) if (z < S->s[i].z1) return &S->s[i]; return 0; }
// 훈련용 골목: 평지 사이사이에 조각을 무작위로. mask에 든 종류만
static void st_random(Street *S, u32 seed, u32 mask, float dmax, float total) {
  st_begin(S, seed); u32 *r = &S->rng; int kinds[NSEG], n = 0, lift = 0; for (int i = 1; i < NSEG; i++) if (mask >> i & 1) kinds[n++] = i;
  st_add(S, T_FLAT, 0, rr(r, 0.8f, 1.6f)); while (S->z < total && S->ns < MAXG - 2 && S->g.nq < MAXQ - 40) { if (n) { int k = kinds[rnd(r) % n]; float q = rf(r); if (q < 0.10f && mask >> T_UP & 1) k = T_UP; else if (q < 0.24f && mask >> T_LIFT & 1 && !lift) k = T_LIFT; else if (q < 0.40f && mask >> T_PLANK & 1) k = T_PLANK; /* 어려운 셋은 더 자주 */ if (k == T_LIFT && lift++) k = T_FLAT; float d = dmax * sq(rf(r)); st_add(S, k, d, rr(r, 1.0f, 3.0f)); } st_add(S, T_FLAT, 0, rr(r, 0.5f, 1.4f)); }
  st_end(S);
}
