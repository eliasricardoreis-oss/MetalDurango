#include "cpu_avx.h"
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif
typedef unsigned long long q;
static void conta(q *d, const q *a, const q *b, int op) {   /* 4 floats */
#ifdef __ARM_NEON
    float32x4_t x = vld1q_f32((const float*)a), y = vld1q_f32((const float*)b);
    x = op == 0x58 ? vaddq_f32(x,y) : op == 0x59 ? vmulq_f32(x,y) : op == 0x5c ? vsubq_f32(x,y) : vdivq_f32(x,y);
    vst1q_f32((float*)d, x);
#else
    float x[4], y[4]; __builtin_memcpy(x, a, 16); __builtin_memcpy(y, b, 16);
    for (int k = 0; k < 4; k++) x[k] = op == 0x58 ? x[k]+y[k] : op == 0x59 ? x[k]*y[k] : op == 0x5c ? x[k]-y[k] : x[k]/y[k];
    __builtin_memcpy(d, x, 16);
#endif
}
static void xor128(q *d, const q *a, const q *b) {
#ifdef __ARM_NEON
    vst1q_u64((uint64_t*)d, veorq_u64(vld1q_u64((const uint64_t*)a), vld1q_u64((const uint64_t*)b)));
#else
    d[0] = a[0]^b[0]; d[1] = a[1]^b[1];
#endif
}
static int avx_exec(q y[16][4], const VEX *i) {
    int n = i->l ? 32 : 16, op = i->op, pp = i->pp; q s[4] = {0}, r[4] = {0};
    const void *rm = i->mem ? i->mem : (const void*)y[i->rm];
#define ZERA_ALTO(t) do { if (!i->l) y[t][2] = y[t][3] = 0; } while (0)
    if (i->map == 1) {
        {   int un = (pp < 2 && (op == 0x14 || op == 0x15)), in = pp == 1 && (op == 0x74 || op == 0x76 || op == 0xfe || op == 0xfa || op == 0xdb || op == 0xdf || op == 0xeb);
            if (un || in || (op == 0xc6 && pp == 0) || (op == 0x70 && pp == 1)) {
                __builtin_memcpy(s, rm, n);
                for (int h = 0; h < n/16; h++) { unsigned a[4], b[4], o[4] = {0}; __builtin_memcpy(a, y[i->v] + 2*h, 16); __builtin_memcpy(b, s + 2*h, 16);
                    if (un && pp == 0) { int k = op == 0x15 ? 2 : 0; o[0] = a[k]; o[1] = b[k]; o[2] = a[k+1]; o[3] = b[k+1]; }
                    else if (un) { q *u = (q*)a, *v = (q*)b, *w = (q*)o; w[0] = u[op == 0x15]; w[1] = v[op == 0x15]; }
                    else if (op == 0xc6) for (int k = 0; k < 4; k++) o[k] = (k < 2 ? a : b)[i->imm >> 2*k & 3];
                    else if (op == 0x70) for (int k = 0; k < 4; k++) o[k] = b[i->imm >> 2*k & 3];
                    else if (op == 0x74) for (int k = 0; k < 16; k++) ((u8*)o)[k] = ((u8*)a)[k] == ((u8*)b)[k] ? 255 : 0;
                    else for (int k = 0; k < 4; k++) o[k] = op == 0x76 ? (a[k] == b[k] ? ~0u : 0) : op == 0xfe ? a[k]+b[k] : op == 0xfa ? a[k]-b[k] : op == 0xdb ? a[k]&b[k] : op == 0xdf ? ~a[k]&b[k] : a[k]|b[k];
                    __builtin_memcpy(r + 2*h, o, 16); }
                __builtin_memcpy(y[i->reg], r, 32); return 1; } }
        if (op == 0xc2) {   /* vcmpps/pd/ss/sd */
            int e = pp & 1 ? 8 : 4, cnt = pp >= 2 ? 1 : n/e, k = i->imm & 7; __builtin_memcpy(r, y[i->v], pp >= 2 ? 16 : n); __builtin_memcpy(s, rm, pp >= 2 ? e : n);
            for (int j = 0; j < cnt; j++) { double a, b; if (e == 8) { __builtin_memcpy(&a, (char*)y[i->v] + j*8, 8); __builtin_memcpy(&b, (char*)s + j*8, 8); } else { float f, g; __builtin_memcpy(&f, (char*)y[i->v] + j*4, 4); __builtin_memcpy(&g, (char*)s + j*4, 4); a = f; b = g; }
                int u = a != a || b != b, v = (k&3) == 0 ? !u && a == b : (k&3) == 1 ? !u && a < b : (k&3) == 2 ? !u && a <= b : u; if (k & 4) v = !v; q m = v ? ~0ULL : 0; __builtin_memcpy((char*)r + j*e, &m, e); }
            __builtin_memcpy(y[i->reg], r, 32); return 1; }
        if ((op == 0x12 && pp >= 2) || (op == 0x16 && pp == 2)) {   /* vmovddup, vmovsldup, vmovshdup */
            unsigned in[8] = {0}, out[8] = {0}; __builtin_memcpy(in, i->mem ? (const void*)i->mem : (const void*)y[i->rm], pp == 3 && !i->l ? 8 : n);
            for (int k = 0; k < n/4; k++) out[k] = in[pp == 3 ? (k & ~3) + (k & 1) : (k & ~1) + (op == 0x16)];
            __builtin_memcpy(y[i->reg], out, 32); return 1; }
        if (pp < 2 && (op == 0x13 || op == 0x17)) { int h = op == 0x17; if (!i->mem) return 0; __builtin_memcpy(i->mem, &y[i->reg][h], 8); return 1; }   /* vmovlp/hp store */
        if (pp < 2 && (op == 0x12 || op == 0x16)) { q v; __builtin_memcpy(&v, i->mem ? i->mem : (void*)&y[i->rm][op == 0x12], 8);
            r[0] = y[i->v][0]; r[1] = y[i->v][1]; r[op == 0x16] = v; __builtin_memcpy(y[i->reg], r, 32); return 1; }
        if (pp == 1 && (op == 0xd4 || op == 0xfb)) { __builtin_memcpy(s, rm, n); for (int k = 0; k < n/8; k++) r[k] = op == 0xd4 ? y[i->v][k] + s[k] : y[i->v][k] - s[k]; __builtin_memcpy(y[i->reg], r, 32); return 1; }
        if (op == 0x77 && pp == 0) { for (int k = 0; k < 16; k++) { if (i->l) y[k][0] = y[k][1] = 0; y[k][2] = y[k][3] = 0; } return 1; }
        if ((op == 0x10 || op == 0x11) && pp >= 2) {                    /* vmovss / vmovsd */
            int e = pp == 2 ? 4 : 8;
            if (i->mem) { if (op == 0x11) { __builtin_memcpy(i->mem, y[i->reg], e); return 1; }
                __builtin_memcpy(r, i->mem, e); __builtin_memcpy(y[i->reg], r, 32); return 1; }
            int dst = op == 0x10 ? i->reg : i->rm, src = op == 0x10 ? i->rm : i->reg;
            __builtin_memcpy(r, y[i->v], 16); __builtin_memcpy(r, y[src], e); __builtin_memcpy(y[dst], r, 32); return 1; }
        int carga = (pp < 2 && (op == 0x10 || op == 0x28)) || ((pp == 1 || pp == 2) && op == 0x6f);
        int grava = (pp < 2 && (op == 0x11 || op == 0x29)) || ((pp == 1 || pp == 2) && op == 0x7f);
        if (carga) { __builtin_memcpy(r, rm, n); __builtin_memcpy(y[i->reg], r, 32); return 1; }
        if (grava) { if (i->mem) __builtin_memcpy(i->mem, y[i->reg], n); else { __builtin_memcpy(r, y[i->reg], n); __builtin_memcpy(y[i->rm], r, 32); } return 1; }
        if (op >= 0x54 && op <= 0x56 && pp < 2) { __builtin_memcpy(s, rm, n);   /* vand, vandn, vor */
            for (int k = 0; k < n/8; k++) r[k] = op == 0x54 ? y[i->v][k] & s[k] : op == 0x55 ? ~y[i->v][k] & s[k] : y[i->v][k] | s[k];
            __builtin_memcpy(y[i->reg], r, 32); return 1; }
        if ((op == 0x57 && pp < 2) || (op == 0xef && pp == 1)) {
            __builtin_memcpy(s, rm, n); xor128(r, y[i->v], s); if (i->l) xor128(r+2, y[i->v]+2, s+2);
            __builtin_memcpy(y[i->reg], r, 32); return 1; }
        if ((op == 0x58 || op == 0x59 || op == 0x5c || op == 0x5e) && (pp == 0 || pp == 2)) {
            if (pp == 2) { float a, b = 0; __builtin_memcpy(&a, y[i->v], 4); __builtin_memcpy(&b, rm, 4);
                a = op == 0x58 ? a+b : op == 0x59 ? a*b : op == 0x5c ? a-b : a/b;
                __builtin_memcpy(r, y[i->v], 16); __builtin_memcpy(r, &a, 4); }
            else { __builtin_memcpy(s, rm, n); conta(r, y[i->v], s, op); if (i->l) conta(r+2, y[i->v]+2, s+2, op); }
            __builtin_memcpy(y[i->reg], r, 32); return 1; }
        if (pp == 1 && !i->l && (op == 0x6c || op == 0x6d)) { __builtin_memcpy(s, rm, 16); int h = op == 0x6d;   /* vpunpck[lh]qdq */
            r[0] = y[i->v][h]; r[1] = s[h]; __builtin_memcpy(y[i->reg], r, 32); return 1; }
    } else if (i->map == 2 && pp == 1 && op == 0x29) {                    /* vpcmpeqq */
        q s2[4] = {0}; __builtin_memcpy(s2, rm, n); for (int k = 0; k < n/8; k++) r[k] = y[i->v][k] == s2[k] ? ~0ULL : 0; __builtin_memcpy(y[i->reg], r, 32); return 1;
    } else if (i->map == 2 && pp == 1 && op == 0x18) {                   /* vbroadcastss */
        unsigned f; __builtin_memcpy(&f, rm, 4);
        for (int k = 0; k < n/4; k++) __builtin_memcpy((char*)r + 4*k, &f, 4);
        __builtin_memcpy(y[i->reg], r, 32); return 1;
    } else if (i->map == 3 && pp == 1 && op >= 0x4a && op <= 0x4c) {      /* vblendvps/pd, vpblendvb */
        int e = op == 0x4a ? 4 : op == 0x4b ? 8 : 1; __builtin_memcpy(s, rm, n); __builtin_memcpy(r, y[i->v], n);
        for (int j = 0; j < n; j += e) if (((u8*)y[i->imm >> 4 & 15])[j+e-1] & 0x80) __builtin_memcpy((u8*)r + j, (u8*)s + j, e);
        __builtin_memcpy(y[i->reg], r, 32); return 1;
    } else if (i->map == 3 && pp == 1 && i->l) {
        int h = (i->imm & 1) * 2;
        if (op == 0x19) { s[0] = y[i->reg][h]; s[1] = y[i->reg][h+1];   /* vextractf128 */
            if (i->mem) __builtin_memcpy(i->mem, s, 16); else __builtin_memcpy(y[i->rm], s, 32); return 1; }
        if (op == 0x18) { __builtin_memcpy(s, rm, 16); __builtin_memcpy(r, y[i->v], 32);   /* vinsertf128 */
            r[h] = s[0]; r[h+1] = s[1]; __builtin_memcpy(y[i->reg], r, 32); return 1; }
    }
    return 0;
}
