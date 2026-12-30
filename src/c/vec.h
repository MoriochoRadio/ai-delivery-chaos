// 벡터, 쿼터니언, 난수, 근사 함수. 표준 라이브러리 없이 씀 (브라우저의 WebAssembly와 훈련기가 같은 코드)
#pragma once
typedef unsigned int u32;
#define PI 3.14159265f
#define FN static inline __attribute__((always_inline))
FN float sq(float x) { return __builtin_sqrtf(x); }
FN float ab(float x) { return __builtin_fabsf(x); }
FN float mn(float a, float b) { return a < b ? a : b; }
FN float mx(float a, float b) { return a > b ? a : b; }
FN float cl(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static float sn(float x) { float k = __builtin_floorf(x / (2 * PI) + 0.5f); x -= k * 2 * PI; if (x > PI / 2) x = PI - x; else if (x < -PI / 2) x = -PI - x; float y = x * x; return x * (1 + y * (-1.f / 6 + y * (1.f / 120 + y * (-1.f / 5040 + y / 362880)))); }
FN float cs(float x) { return sn(x + PI / 2); }
FN float th(float x) { x = cl(x, -4.5f, 4.5f); float y = x * x; return x * (135135 + y * (17325 + y * (378 + y))) / (135135 + y * (62370 + y * (3150 + y * 28))); }
static float ex(float x) { x = cl(x, -30, 30); union { float f; int i; } u; float k = __builtin_floorf(x * 1.44269504f + 0.5f), r = x - k * 0.693147181f; u.i = ((int)k + 127) << 23; return u.f * (1 + r * (1 + r * (0.5f + r * (1.f / 6 + r * (1.f / 24 + r / 120))))); }
static float ln(float x) { union { float f; int i; } u; u.f = x; int e = ((u.i >> 23) & 255) - 127; u.i = (u.i & 0x7fffff) | 0x3f800000; float m = u.f; if (m > 1.41421356f) { m *= 0.5f; e++; } float t = (m - 1) / (m + 1), y = t * t; return e * 0.693147181f + 2 * t * (1 + y * (1.f / 3 + y * (1.f / 5 + y * (1.f / 7 + y / 9)))); }

typedef struct { float x, y, z; } V;
typedef struct { float x, y, z, w; } Q;
typedef struct { V a, b, c; } M; // 행 셋
FN V v3(float x, float y, float z) { V r = { x, y, z }; return r; }
FN V add(V a, V b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
FN V sub(V a, V b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
FN V mul(V a, float s) { return v3(a.x * s, a.y * s, a.z * s); }
FN V mad(V a, V b, float s) { return v3(a.x + b.x * s, a.y + b.y * s, a.z + b.z * s); }
FN float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
FN V cross(V a, V b) { return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
FN float len(V a) { return sq(dot(a, a)); }
FN Q qmul(Q a, Q b) { Q r = { a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z }; return r; }
FN Q qconj(Q a) { Q r = { -a.x, -a.y, -a.z, a.w }; return r; }
static Q qaxis(int ax, float t) { float s = sn(t * 0.5f); Q r = { ax == 0 ? s : 0, ax == 1 ? s : 0, ax == 2 ? s : 0, cs(t * 0.5f) }; return r; }
FN M qmat(Q q) {
  float x2 = q.x + q.x, y2 = q.y + q.y, z2 = q.z + q.z, xx = q.x * x2, xy = q.x * y2, xz = q.x * z2, yy = q.y * y2, yz = q.y * z2, zz = q.z * z2, wx = q.w * x2, wy = q.w * y2, wz = q.w * z2;
  M m = { { 1 - yy - zz, xy - wz, xz + wy }, { xy + wz, 1 - xx - zz, yz - wx }, { xz - wy, yz + wx, 1 - xx - yy } }; return m;
}
FN V mv(const M *m, V v) { return v3(dot(m->a, v), dot(m->b, v), dot(m->c, v)); }
FN V mtv(const M *m, V v) { return v3(m->a.x * v.x + m->b.x * v.y + m->c.x * v.z, m->a.y * v.x + m->b.y * v.y + m->c.y * v.z, m->a.z * v.x + m->b.z * v.y + m->c.z * v.z); }
FN V colx(const M *m) { return v3(m->a.x, m->b.x, m->c.x); }
FN V coly(const M *m) { return v3(m->a.y, m->b.y, m->c.y); }
FN V colz(const M *m) { return v3(m->a.z, m->b.z, m->c.z); }
FN M inv3(const M *m) { V a = m->a, b = m->b, c = m->c, r0 = cross(b, c), r1 = cross(c, a), r2 = cross(a, b); float d = 1 / dot(a, r0); M r = { { r0.x * d, r1.x * d, r2.x * d }, { r0.y * d, r1.y * d, r2.y * d }, { r0.z * d, r1.z * d, r2.z * d } }; return r; }

FN u32 rnd(u32 *s) { u32 x = *s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *s = x; }
FN float rf(u32 *s) { return (rnd(s) >> 8) * (1.f / 16777216.f); }
FN float rr(u32 *s, float a, float b) { return a + (b - a) * rf(s); }
static float rg(u32 *s) { float u = 1 - rf(s); return sq(-2 * ln(u)) * cs(2 * PI * rf(s)); }
