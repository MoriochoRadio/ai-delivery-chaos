// 시험: 훈련 때 쓰지 않은 씨앗의 골목에서 잼. 배달 성공률, 넘어진 횟수, 별점
// clang -O3 -march=native -ffast-math -pthread -o /tmp/exam tools/exam.c -lm && /tmp/exam [n=판수] [dogs=파일] 두뇌파일...
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/c/learn.h"
#define TH 4
static int N = 60, nf; static char *files[64]; static Body body[4]; static Brain br[64]; static int kind[64]; static float D = 0.6f; static Taste taste = { .34f, .33f, .33f };
#define NT (NSEG + 2)
static float res[64][NT][8]; static int next; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER; static float power = 1, mass = 2;
static void street(Street *S, int t, u32 seed) { if (t == NSEG) { st_random(S, seed, 8190 & ~(1u << T_DOG | 1u << T_LIFT), D, 11); return; } if (t == NSEG + 1) { st_random(S, seed, 8190, D, 11); return; } st_begin(S, seed); st_add(S, T_FLAT, 0, 1.6f); st_add(S, t, D, 2.5f); st_add(S, T_FLAT, 0, 1.2f); st_end(S); }
static void *job(void *p) { (void)p; Env *E = calloc(1, sizeof(Env)); Street *S = calloc(1, sizeof(Street)); for (;;) { pthread_mutex_lock(&mu); int j = next++; pthread_mutex_unlock(&mu); if (j >= nf * NT) break; int f = j / NT, t = j % NT; float *r = res[f][t]; const Body *o = &body[kind[f]]; Rules ru = { 2.5f, 1, 1, 1, 1, taste, mass, mass, 0, 0, 1, 0 };
    for (int i = 0; i < N; i++) { street(S, t, 40000000u + i * 13 + t * 1000); env_reset(E, o, S, &ru, 50000000u + i * 17, power); float a[MAXD]; while (!E->over) { act_mean(&br[f], E->obs, E->nobs, o->nd, a); env_step(E, a); } r[0] += E->over == END_DONE; r[1] += E->falls; r[2] += E->stars; r[3] += E->t; r[4] += E->cond; r[5] += E->tramples; r[6] += E->recovers; r[7] += !E->w.tied; } for (int k = 0; k < 8; k++) r[k] /= N; } return 0; }
int main(int c, char **v) {
  int full = 0; const char *json = 0; for (int i = 1; i < c; i++) { if (!strncmp(v[i], "n=", 2)) N = atoi(v[i] + 2); else if (!strncmp(v[i], "d=", 2)) D = atof(v[i] + 2); else if (!strncmp(v[i], "mass=", 5)) mass = atof(v[i] + 5); else if (!strcmp(v[i], "full")) full = 1; else if (!strncmp(v[i], "json=", 5)) json = v[i] + 5; else if (!strncmp(v[i], "dogs=", 5)) { FILE *f = fopen(v[i] + 5, "rb"); if (f) { ndogs = fread(DOGW, sizeof DOGW[0], NDOG, f); fclose(f); } } else files[nf++] = v[i]; }
  for (int k = 0; k < 4; k++) build(&body[k], k); for (int i = 0; i < nf; i++) { FILE *f = fopen(files[i], "rb"); int h[4]; if (!f || fread(h, 4, 4, f) != 4 || fread(&br[i], sizeof(Brain), 1, f) != 1) return 1; kind[i] = h[0]; fclose(f); }
  pthread_t t[TH]; for (int i = 0; i < TH; i++) pthread_create(&t[i], 0, job, 0); for (int i = 0; i < TH; i++) pthread_join(t[i], 0);
  if (json) { FILE *f = fopen(json, "w"); fprintf(f, "{\"n\":%d,\"d\":%.2f,\"rows\":[", N, D); for (int i = 0; i < nf; i++) { fprintf(f, "%s{\"file\":\"%s\",\"kind\":%d,\"r\":[", i ? "," : "", files[i], kind[i]); for (int k = 0; k < NT; k++) { fprintf(f, "%s[", k ? "," : ""); for (int m = 0; m < 8; m++) fprintf(f, "%s%.3f", m ? "," : "", res[i][k][m]); fprintf(f, "]"); } fprintf(f, "]}"); } fprintf(f, "]}\n"); fclose(f); return 0; }
  const char *nm[NT] = { "flat", "up", "down", "ice", "hill", "drop", "plank", "puddl", "flowr", "lift", "wind", "dog", "bump", "MIX-", "MIX+" };
  printf("%-22s", "done%"); for (int k = 0; k < NT; k++) printf("%6s", nm[k]); puts(""); for (int i = 0; i < nf; i++) { const char *s = files[i]; int l = strlen(s); printf("%-22s", l > 21 ? s + l - 21 : s); for (int k = 0; k < NT; k++) printf("%6.0f", res[i][k][0] * 100); puts(""); if (full) { const char *q[] = { "falls", "stars", "time", "cond", "tramp", "getup", "lost" }; for (int m = 1; m < 8; m++) { printf("   %-19s", q[m - 1]); for (int k = 0; k < NT; k++) printf("%6.2f", res[i][k][m]); puts(""); } } }
}
