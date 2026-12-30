// 개 훈련: 로봇 넷에게 덤비며 진화 (작은 신경망, 유전 방식). 점수 = 상자를 떨어뜨리고, 물고, 문에서 멀리 끌고 간 정도
// clang -O3 -march=native -ffast-math -pthread -o /tmp/dog tools/dog.c && /tmp/dog 저장파일 세대 로봇두뇌4개...
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/c/learn.h"
#define POP 64
#define TH 4
static Body body[4]; static Brain *br[4]; static float pop[POP][DOGN], fit[POP]; static int gen, GAMES = 12; static __thread Env *E; static __thread Street *ST;
static float play(const float *g, u32 seed, int k, float *lost) {
  if (!E) { E = calloc(1, sizeof(Env)); ST = calloc(1, sizeof(Street)); } u32 r = seed * 7919 + 3; st_begin(ST, seed); st_add(ST, T_FLAT, 0, 2); st_add(ST, T_DOG, 0.5f, 5); if (rf(&r) < 0.5f) st_add(ST, T_ICE, 0.3f, 1.5f); st_add(ST, T_FLAT, 0, 2); st_end(ST);
  Rules ru = { 2, 1, 1, 1.4f, { .34f, .33f, .33f }, 2, 2, 0, 0, 1, 0 }; env_reset(E, &body[k], ST, &ru, seed * 31 + 5, 1); E->dogW = g; float a[MAXD]; while (!E->over && E->t < 13) { act_mean(br[k], E->obs, E->nobs, body[k].nd, a); env_step(E, a); }
  *lost = !E->w.tied; return (E->w.tied ? 0 : 1.5f) + 1.0f * (1 - E->cond) + 0.25f * mn(E->bites, 4) + 0.12f * mn(E->t, 13) * (E->over != END_DONE) + (E->w.tied ? 0 : 0.2f * mx(0, E->st->g.len - E->w.b[E->w.box].p.z)) + 0.4f * (E->falls > 0);
}
static void *job(void *p) { for (long i = (long)p; i < POP; i += TH) { float s = 0, l; for (int k = 0; k < GAMES; k++) s += play(pop[i], gen * 1000 + k, k % 4, &l); fit[i] = s / GAMES; } return 0; }
int main(int c, char **v) {
  int G = atoi(v[2]); for (int k = 0; k < 4; k++) { build(&body[k], k); br[k] = malloc(sizeof(Brain)); FILE *f = fopen(v[3 + k], "rb"); int h[4]; if (!f || fread(h, 4, 4, f) != 4 || fread(br[k], sizeof(Brain), 1, f) != 1) return 1; fclose(f); }
  u32 r = 77; float mu[DOGN], sd = 0.35f; for (int i = 0; i < DOGN; i++) mu[i] = rg(&r) * 0.15f; FILE *out = fopen(v[1], "wb");
  for (gen = 1; gen <= G; gen++) { static float eps[POP][DOGN]; for (int i = 0; i < POP; i += 2) for (int j = 0; j < DOGN; j++) { float e = rg(&r); eps[i][j] = e; eps[i + 1][j] = -e; } for (int i = 0; i < POP; i++) for (int j = 0; j < DOGN; j++) pop[i][j] = mu[j] + sd * eps[i][j];
    pthread_t t[TH]; for (long i = 0; i < TH; i++) pthread_create(&t[i], 0, job, (void *)i); for (int i = 0; i < TH; i++) pthread_join(t[i], 0);
    int id[POP]; for (int i = 0; i < POP; i++) id[i] = i; for (int i = 1; i < POP; i++) for (int j = i; j && fit[id[j]] > fit[id[j - 1]]; j--) { int q = id[j]; id[j] = id[j - 1]; id[j - 1] = q; } float g[DOGN] = { 0 }, w = 0; for (int i = 0; i < 16; i++) { float q = 16 - i; w += q; for (int j = 0; j < DOGN; j++) g[j] += q * pop[id[i]][j]; } for (int j = 0; j < DOGN; j++) mu[j] = g[j] / w; sd = mx(0.06f, sd * 0.992f);
    if (gen % 10 == 0 || gen == 1) { float s = 0, l, n = 0; for (int k = 0; k < 60; k++) { s += play(mu, 900000 + k, k % 4, &l); n += l; } printf("gen %d best %.2f mean %.2f lost %.2f\n", gen, fit[id[0]], s / 60, n / 60); fflush(stdout); } if (gen == 1 || gen == G / 6 || gen == G / 3 || gen == G) fwrite(mu, 4, DOGN, out); }
  fclose(out); return 0;
}
