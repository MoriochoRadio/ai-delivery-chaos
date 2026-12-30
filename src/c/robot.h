// 로봇 넷의 몸. 뼈대, 관절, 무게만 정해 주고 걷는 법은 넣지 않음
#pragma once
#include "phys.h"
enum { K_QUAD, K_BIPED, K_WHEEL, K_TALL, NKIND };
typedef struct {
  int nb, nj, ns, nd, nf, kind; // 조각, 관절, 공, 자유도, 발
  J j[MAXJ]; S s[MAXS]; float m[MAXB]; V half[MAXB]; // half: 그림과 관성용 크기
  float nom[MAXD], sc[MAXD]; // 편한 자세와 움직일 수 있는 폭
  V tray; float stand, foot[4]; // 상자 놓는 자리, 선 키
  B tmpl[MAXB];
} Body;
static void limb(Body *o, int b, float m, float r, float L) { o->m[b] = m; o->half[b] = v3(r, L / 2, r); mass_rod(&o->tmpl[b], m, r, L); }
static void boxy(Body *o, int b, float m, V h) { o->m[b] = m; o->half[b] = h; mass_box(&o->tmpl[b], m, h); }
static int joint(Body *o, int a, int b, int drive, V ra, V rb, float kp, float kd, float T, float lo, float hi) {
  J *j = &o->j[o->nj++]; j->a = a; j->b = b; j->drive = drive; j->wheel = 0; j->ra = ra; j->rb = rb; j->kp = kp; j->kd = kd; j->T = T; j->lo = lo; j->hi = hi; j->dof = o->nd;
  o->nd += (drive & 1) + (drive >> 1 & 1) + (drive >> 2 & 1); return o->nj - 1;
}
static void ball(Body *o, int b, V p, float r, int foot) { S *s = &o->s[o->ns++]; s->b = b; s->p = p; s->r = r; s->foot = foot; }
static void corners(Body *o, int b, V h, V c, float r) { for (int i = 0; i < 8; i++) ball(o, b, v3(c.x + (i & 1 ? 1 : -1) * (h.x - r), c.y + (i & 2 ? 1 : -1) * (h.y - r), c.z + (i & 4 ? 1 : -1) * (h.z - r)), r, 0); }
static void build(Body *o, int kind) {
  __builtin_memset(o, 0, sizeof(*o)); o->kind = kind;
#define ND(a, b) (o->nom[n] = a, o->sc[n++] = b)
  int n = 0;
  if (kind == K_QUAD) { // 네 발 짐말
    V h = v3(0.16f, 0.085f, 0.30f); boxy(o, 0, 11, h); corners(o, 0, h, v3(0, 0, 0), 0.04f); o->nb = 1; const float a = 0.25f, c = 0.25f;
    for (int i = 0; i < 4; i++) { float sx = i & 1 ? 1 : -1, sz = i & 2 ? -1 : 1; int t = o->nb++, s = o->nb++; limb(o, t, 1.0f, 0.045f, a); limb(o, s, 0.45f, 0.028f, c);
      joint(o, 0, t, 3, v3(sx * 0.20f, -0.02f, sz * 0.23f), v3(0, a / 2, 0), 90, 2.5f, 45, -1.9f, 1.9f); ND(0.65f, 0.75f); ND(0, 0.45f);
      joint(o, t, s, 1, v3(0, -a / 2, 0), v3(0, c / 2, 0), 90, 2.0f, 45, -2.5f, -0.1f); ND(-1.3f, 0.95f);
      ball(o, s, v3(0, -c / 2, 0), 0.04f, i + 1); ball(o, s, v3(0, c / 2, 0), 0.04f, 0); }
    o->nf = 4; o->tray = v3(0, h.y, 0); o->stand = 0.02f + 2 * 0.25f * 0.796f + 0.04f;
  } else if (kind == K_BIPED || kind == K_TALL) { // 두 발, 키다리
    int T = kind == K_TALL; V h = T ? v3(0.13f, 0.10f, 0.11f) : v3(0.16f, 0.17f, 0.12f); boxy(o, 0, T ? 7 : 11, h); corners(o, 0, h, v3(0, 0, 0), 0.04f); o->nb = 1;
    const float a = T ? 0.46f : 0.30f, c = a, fz = T ? 0.13f : 0.115f, k = T ? 1.1f : 1.f, hx = T ? 0.085f : 0.10f; V f = v3(T ? 0.05f : 0.055f, 0.025f, fz);
    for (int i = 0; i < 2; i++) { float sx = i ? 1 : -1; int t = o->nb++, s = o->nb++, e = o->nb++; limb(o, t, T ? 1.8f : 2.0f, 0.05f, a); limb(o, s, T ? 1.1f : 1.2f, 0.038f, c); boxy(o, e, 0.7f, f); o->tmpl[e].iI = mul(o->tmpl[e].iI, 0.6f);
      joint(o, 0, t, 7, v3(sx * hx, -h.y, 0), v3(0, a / 2, 0), 220 * k, 6, 130, -2.2f, 1.2f); ND(-0.35f, 0.8f); ND(0, 0.35f); ND(0, 0.4f);
      joint(o, t, s, 1, v3(0, -a / 2, 0), v3(0, c / 2, 0), 220 * k, 5, 130, 0.02f, 2.4f); ND(0.7f, 0.85f);
      joint(o, s, e, 3, v3(0, -c / 2, 0), v3(0, 0.02f, -0.035f), 110 * k, 3, 55, -1.0f, 1.0f); ND(-0.35f, 0.55f); ND(0, 0.3f);
      for (int q = 0; q < 4; q++) ball(o, e, v3((q & 1 ? 1 : -1) * (f.x - 0.02f), -0.012f, (q & 2 ? 1 : -1) * (f.z - 0.02f)), 0.022f, i + 1); ball(o, s, v3(0, c / 2, 0), 0.045f, 0); }
    o->nf = 2; o->tray = v3(0, h.y, 0); o->stand = h.y + 2 * a * cs(0.35f) + 0.054f;
  } else { // 바퀴 하나 + 다리 하나
    V h = v3(0.17f, 0.13f, 0.15f); boxy(o, 0, 10, h); corners(o, 0, h, v3(0, 0, 0), 0.04f); o->nb = 5; const float a = 0.26f, R = 0.21f;
    limb(o, 1, 1.2f, 0.04f, 0.24f); joint(o, 0, 1, 1, v3(-0.21f, -0.08f, 0), v3(0, 0.12f, 0), 200, 5, 90, -1.5f, 1.5f); ND(0, 0.9f);
    o->m[2] = 1.7f; o->half[2] = v3(R, R, R); mass_box(&o->tmpl[2], 1.7f, v3(R * 0.8f, R * 0.8f, R * 0.8f)); int w = joint(o, 1, 2, 1, v3(0, -0.12f, 0), v3(0, 0, 0), 0, 1.8f, 32, 0, 0); o->j[w].wheel = 1; ND(0, 16); ball(o, 2, v3(0, 0, 0), R, 1);
    limb(o, 3, 1.4f, 0.045f, a); limb(o, 4, 0.7f, 0.03f, a);
    joint(o, 0, 3, 3, v3(0.18f, -0.10f, 0), v3(0, a / 2, 0), 200, 5, 100, -2.0f, 1.6f); ND(-0.76f, 1.0f); ND(0, 0.45f);
    joint(o, 3, 4, 1, v3(0, -a / 2, 0), v3(0, a / 2, 0), 200, 4, 100, 0.05f, 2.5f); ND(1.52f, 1.0f);
    ball(o, 4, v3(0, -a / 2, 0), 0.05f, 2); ball(o, 4, v3(0, a / 2, 0), 0.045f, 0); o->nf = 2; o->tray = v3(0, h.y, 0); o->stand = 0.08f + 0.24f + R;
  }
#undef ND
}
