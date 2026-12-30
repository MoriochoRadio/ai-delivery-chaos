// 미리 훈련하기 (리눅스): clang -O3 -march=native -ffast-math -pthread -o /tmp/train tools/train.c -lm
// /tmp/train 로봇번호 씨앗 백만걸음 저장폴더 [key=값 ...]
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include "../src/c/learn.h"
#define TH 4
static Learner *L[TH]; static Body body; static pthread_barrier_t bar; static double total, budget; static int stop, nth = 4; static char dir[200]; static u32 seed;
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
static double T0; static int it;
static float A_smax = 1, A_fresh = 0, A_drill = 0, A_mask = 0, A_d = 0.3f, A_grace = 0, A_help = 1, A_tidy = 1, A_pace = 1.0f, A_curr = 1, A_boxlo = 1, A_boxhi = 4, A_push = 0.3f, A_dog = 0, A_sp = 0.34f, A_ca = 0.33f, A_ma = 0.33f, A_lr = 3e-4f, A_std = 0.5f, A_len = 9, A_gamma = 0.99f, A_plan2 = 1; static char A_from[300];
static void save(const char *name) { char p[400]; sprintf(p, "%s/%s", dir, name); FILE *f = fopen(p, "wb"); int h[4] = { body.kind, L[0]->no, L[0]->na, MAXO }; fwrite(h, 4, 4, f); fwrite(&L[0]->b, sizeof(Brain), 1, f); fclose(f); }

static void setup(void) { double fr = total / budget; for (int i = 0; i < nth; i++) { if (A_plan2 > 1.5f) { L[i]->ru.strict = mn(A_smax, 0.3f + fr * 1.4f); L[i]->ru.help = fr < 0.5f ? 1 : 0.7f; L[i]->mask = (u32)A_mask; A_grace = 2.5f; L[i]->ru.dog = 1; } // 이어서 훈련할 때
  else if (A_plan2 > 0) { L[i]->mask = fr < 0.15f ? (u32)A_mask & 5630 : fr < 0.3f ? (u32)A_mask & 6142 : (u32)A_mask; A_grace = fr < 0.2f ? 0 : 2.5f; L[i]->ru.dog = fr > 0.3f; L[i]->ru.strict = mn(1, 0.1f + fr * 1.8f); L[i]->ru.help = fr < 0.4f ? 1 : fr < 0.7f ? 1 - (fr - 0.4f) : 0.7f; } if (A_drill && (A_plan2 > 1.5f || fr > 0.3f) && i >= nth / 2) L[i]->mask = (u32)A_drill; /* 두 갈래는 약한 곳만 */ L[i]->ru.pace = A_pace; L[i]->dmax = A_curr ? A_d * mn(1, 0.15f + fr * 1.6f) : A_d; L[i]->ru.grace = A_grace; } }
static void merge(void) { // 네 갈래가 따로 배운 것을 평균
  float *a = L[0]->b.w; int n = NPAR; for (int i = 0; i < n; i++) { float s = 0, m = 0, v = 0; for (int t = 0; t < nth; t++) { s += L[t]->b.w[i]; m += L[t]->m[i]; v += L[t]->v[i]; } s /= nth; m /= nth; v /= nth; for (int t = 0; t < nth; t++) { L[t]->b.w[i] = s; L[t]->m[i] = m; L[t]->v[i] = v; } } (void)a;
  for (int i = 0; i < MAXO; i++) { float m = 0, v = 0; for (int t = 0; t < nth; t++) m += L[t]->b.mean[i], v += L[t]->b.var[i]; for (int t = 0; t < nth; t++) L[t]->b.mean[i] = m / nth, L[t]->b.var[i] = v / nth; } float lr = 0; for (int t = 0; t < nth; t++) lr += L[t]->lr; for (int t = 0; t < nth; t++) L[t]->lr = lr / nth;
  total = 0; for (int t = 0; t < nth; t++) total += L[t]->total; it++;
  if (it % 100 == 0 || total >= budget) { float q[12] = { 0 }; for (int t = 0; t < nth; t++) { Learner *l = L[t]; float z[] = { l->epDone, l->epStars, l->epFall, l->epLost, l->epDist, l->epRet, l->epTime, l->epTr, l->epCond, l->epSpeed, l->kl, l->ent }; for (int i = 0; i < 12; i++) q[i] += z[i] / nth; }
    printf("%6.1fM %5.0fs done %.2f star %.2f fall %.2f lost %.2f dist %5.2f v %.2f ret %6.2f T %4.1f tr %.2f cond %.2f kl %.4f ls %.2f lr %.1e d %.2f\n", total / 1e6, now() - T0, q[0], q[1], q[2], q[3], q[4], q[9], q[5], q[6], q[7], q[8], q[10], q[11], L[0]->lr, L[0]->dmax); fflush(stdout); }
  static int day = 1; while (day <= 30 && total >= budget * pow(day / 30.0, 2.5)) { char nm[40]; sprintf(nm, "day%02d.bin", day++); save(nm); } static double mark = 0; if (total >= mark) { char nm[40]; sprintf(nm, "m%03d.bin", (int)(mark / 1e6)); save(nm); mark += 5e6; } if (total >= budget) { stop = 1; save("last.bin"); } setup();
}
static void *run(void *p) { long i = (long)p; while (!stop) { collect(L[i]); improve(L[i]); if (pthread_barrier_wait(&bar) == PTHREAD_BARRIER_SERIAL_THREAD) merge(); pthread_barrier_wait(&bar); } return 0; }
int main(int c, char **v) {
  int kind = atoi(v[1]); seed = atoi(v[2]); budget = atof(v[3]) * 1e6; strcpy(dir, v[4]);
  struct { const char *k; float *p; } K[] = { { "mask", &A_mask }, { "drill", &A_drill }, { "fresh", &A_fresh }, { "smax", &A_smax }, { "d", &A_d }, { "grace", &A_grace }, { "help", &A_help }, { "tidy", &A_tidy }, { "pace", &A_pace }, { "curr", &A_curr }, { "boxlo", &A_boxlo }, { "boxhi", &A_boxhi }, { "push", &A_push }, { "dog", &A_dog }, { "speed", &A_sp }, { "care", &A_ca }, { "manner", &A_ma }, { "lr", &A_lr }, { "std", &A_std }, { "len", &A_len }, { "gamma", &A_gamma }, { "plan", &A_plan2 } };
  for (int i = 5; i < c; i++) { char *e = strchr(v[i], '='); if (!e) continue; *e = 0; if (!strcmp(v[i], "from")) strcpy(A_from, e + 1); if (!strcmp(v[i], "dogs")) { FILE *f = fopen(e + 1, "rb"); if (f) { ndogs = fread(DOGW, sizeof DOGW[0], NDOG, f); fclose(f); } } if (!strcmp(v[i], "th")) nth = atoi(e + 1); for (u32 k = 0; k < sizeof K / sizeof *K; k++) if (!strcmp(v[i], K[k].k)) *K[k].p = atof(e + 1); }
  build(&body, kind); T0 = now(); pthread_barrier_init(&bar, 0, nth);
  for (int i = 0; i < nth; i++) { Learner *l = L[i] = calloc(1, sizeof(Learner)); brain_init(&l->b, seed, A_std); if (A_from[0]) { FILE *f = fopen(A_from, "rb"); int h[4]; if (!f || fread(h, 4, 4, f) != 4 || fread(&l->b, sizeof(Brain), 1, f) != 1) { puts("no brain"); return 1; } fclose(f); if (A_fresh) { Env *E = calloc(1, sizeof(Env)); Street *S = calloc(1, sizeof(Street)); st_random(S, 1, 0, 0, 8); env_reset(E, &body, S, &l->ru, 1, 1); int q = E->nobs - 2; Lay y[2] = { lay_act(l->b.w), lay_cri(l->b.w) }; l->b.mean[q] = 0; l->b.var[q] = 0.05f; for (int c = 0; c < 2; c++) for (int h = 0; h < H1; h++) y[c].W1[q * H1 + h] = 0; } }
    l->ru.taste = (Taste){ A_sp, A_ca, A_ma }; l->ru.help = A_help; l->ru.tidy = A_tidy; l->ru.strict = 1; l->ru.pace = A_pace; l->ru.flop = 0.6f; l->ru.boxLo = A_boxlo; l->ru.boxHi = A_boxhi; l->ru.push = A_push; l->ru.mid = 1; l->ru.dog = A_dog; l->mask = (u32)A_mask; l->dmax = A_d * 0.15f; l->streetLen = A_len; l->rng = seed * 100 + i + 1; learner_init(l, &body, seed * 100 + i + 1); l->lr = A_lr; l->gamma = A_gamma; }
  setup(); pthread_t th[TH]; for (long i = 0; i < nth; i++) pthread_create(&th[i], 0, run, (void *)i); for (int i = 0; i < nth; i++) pthread_join(th[i], 0); return 0;
}
