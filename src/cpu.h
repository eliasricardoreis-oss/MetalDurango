/* cpu.h: interpretador x86-64 (subconjunto de inteiros, sem SSE/AVX) */
typedef unsigned long long u64; typedef long long i64; typedef unsigned char u8;
typedef struct { u64 r[16], ip, n; int zf, sf, cf, of, erro, gs, f3, f2, pf; u64 teb, x[16][4], xcr0; unsigned fcw, mxcsr; } CPU;   /* fcw/mxcsr guardados com xor do padrao */   /* x = YMM0-15 */
typedef struct { int eh_reg, idx, alto; u8 *p; } RM;
static u64 ler_m(const void *p, int s) { u64 v = 0; __builtin_memcpy(&v, p, s); return v; }
static i64 sx(u64 v, int s) { int k = 64 - s*8; return (i64)(v << k) >> k; }
static u64 corta(u64 v, int s) { return s == 8 ? v : v & ((1ULL << (s*8)) - 1); }
static u64 rg(CPU *c, int i, int s, int rex) { return s == 1 && !rex && i >= 4 && i < 8 ? (c->r[i-4] >> 8) & 255 : corta(c->r[i], s); }
static void wr(CPU *c, int i, int s, int rex, u64 v) {
    if (s == 1 && !rex && i >= 4 && i < 8) c->r[i-4] = (c->r[i-4] & ~0xff00ULL) | ((v & 255) << 8);
    else if (s >= 4) c->r[i] = corta(v, s);
    else { u64 m = corta(~0ULL, s); c->r[i] = (c->r[i] & ~m) | (v & m); }
}
static u64 get(CPU *c, RM *m, int s, int rex) { return m->eh_reg ? rg(c, m->idx, s, rex) : ler_m(m->p, s); }
static void put(CPU *c, RM *m, int s, int rex, u64 v) { if (m->eh_reg) wr(c, m->idx, s, rex, v); else __builtin_memcpy(m->p, &v, s); }
static int cond(CPU *c, int x) {
    if (x>>1 == 5) return (x&1) ? !c->pf : c->pf;
    int r = x>>1 == 0 ? c->of : x>>1 == 1 ? c->cf : x>>1 == 2 ? c->zf : x>>1 == 3 ? c->cf|c->zf : x>>1 == 4 ? c->sf : x>>1 == 6 ? c->sf != c->of : c->zf | (c->sf != c->of);
    return x&1 ? !r : r;
}
static void zs(CPU *c, u64 r, int s) { c->zf = corta(r,s) == 0; c->sf = (corta(r,s) >> (s*8-1)) & 1; }
static u64 alu(CPU *c, int op, u64 a, u64 b, int s) {   /* add or adc sbb and sub xor cmp */
    u64 r, t = 1ULL << (s*8-1), cin = c->cf; a = corta(a,s); b = corta(b,s);
    if (op == 0 || op == 2) { u64 k = op == 2 ? cin : 0; r = corta(a+b+k, s); c->cf = r < a || (k && r == a); c->of = (~(a^b) & (a^r) & t) != 0; }
    else if (op == 3 || op == 5 || op == 7) { u64 k = op == 3 ? cin : 0; r = corta(a-b-k, s); c->cf = a < b || (k && a == b); c->of = ((a^b) & (a^r) & t) != 0; }
    else { r = op == 1 ? a|b : op == 4 ? a&b : a^b; c->cf = c->of = 0; }
    zs(c, r, s); return r;
}
static const u8 *modrm(CPU *c, const u8 *p, int rex, int *reg, RM *m, int imm) {
    u8 b = *p++; int mod = b>>6, rm = b&7; *reg = (b>>3&7) | (rex&4)<<1; m->eh_reg = mod == 3; m->idx = rm | (rex&1)<<3;
    if (mod == 3) return p;
    u64 a = 0; int rip = 0;
    if (rm == 4) { u8 s = *p++; int i = (s>>3&7) | (rex&2)<<2, base = (s&7) | (rex&1)<<3; if (i != 4) a = c->r[i] << (s>>6);
        if ((s&7) == 5 && mod == 0) { a += sx(ler_m(p,4),4); p += 4; } else a += c->r[base]; }
    else if (rm == 5 && mod == 0) { a = sx(ler_m(p,4),4); p += 4; rip = 1; }
    else a = c->r[m->idx];
    if (mod == 1) a += (i64)(signed char)*p++; if (mod == 2) { a += sx(ler_m(p,4),4); p += 4; }
    if (rip) a += (u64)(p + imm);
    if (c->gs) a += c->teb;
    m->p = (u8*)a; return p;
}
static void push(CPU *c, u64 v) { c->r[4] -= 8; __builtin_memcpy((void*)c->r[4], &v, 8); }
static u64 pop(CPU *c) { u64 v = ler_m((void*)c->r[4], 8); c->r[4] += 8; return v; }
#include "cpu_avx.c"
#include "cpu_sse.h"
#include "cpu_vex2.h"
/* fora da faixa ou NaN: o x86 devolve o "inteiro indefinido" (o ARM daria outra coisa) */
static u64 float_int(double f, int n) { double m = n == 8 ? 9223372036854775808.0 : 2147483648.0; return f >= -m && f < m ? (u64)(i64)f : 1ULL << (n*8 - 1); }
static void passo(CPU *c) {
    const u8 *p = (const u8*)c->ip; int rex = 0, w16 = 0, reg; RM m;
    c->gs = c->f3 = c->f2 = 0;
    for (;;p++) { if (*p == 0x66) w16 = 1; else if (*p == 0xf3) c->f3 = 1; else if (*p == 0xf2) c->f2 = 1; else if (*p == 0x65) c->gs = 1; else if (*p != 0x2e && *p != 0x3e && *p != 0xf0 && *p != 0x67) break; }
    if (*p == 0xc4 || *p == 0xc5) {   /* VEX */
        VEX v; int longo = *p++ == 0xc4, b1 = *p++, b2 = longo ? *p++ : b1;
        rex = (~b1 >> 7 & 1) << 2 | (longo ? (~b1 >> 6 & 1) << 1 | (~b1 >> 5 & 1) : 0);
        v.map = longo ? b1 & 31 : 1; v.v = ~b2 >> 3 & 15; v.l = b2 >> 2 & 1; v.pp = b2 & 3; v.op = *p++; v.imm = 0; v.mem = 0; v.reg = v.rm = 0;
        if (!(v.map == 1 && v.op == 0x77)) { p = modrm(c, p, rex, &v.reg, &m, avx_tem_imm(v.map, v.op)); if (m.eh_reg) v.rm = m.idx; else v.mem = m.p; }
        if (avx_tem_imm(v.map, v.op)) v.imm = *p++;
        int esc = v.map == 1 && (v.op == 0x5a && v.pp >= 2 || v.pp == 3 && (v.op == 0x58 || v.op == 0x59 || v.op == 0x5c || v.op == 0x5e || v.op == 0x51 || v.op == 0x5d || v.op == 0x5f) || v.pp == 2 && (v.op == 0x51 || v.op == 0x5d || v.op == 0x5f));
        if (esc) {   /* escalares ss/sd e vcvtss2sd / vcvtsd2ss */
            const void *src = m.eh_reg ? (const void*)c->x[m.idx] : m.p; int dbl = v.pp == 3; u64 t[4] = { c->x[v.v][0], c->x[v.v][1], 0, 0 }; double x, y; float f;
            if (dbl) { __builtin_memcpy(&y, src, 8); __builtin_memcpy(&x, c->x[v.v], 8); } else { __builtin_memcpy(&f, src, 4); y = f; __builtin_memcpy(&f, c->x[v.v], 4); x = f; }
            int o = v.op; double r = o == 0x58 ? x+y : o == 0x59 ? x*y : o == 0x5c ? x-y : o == 0x5e ? x/y : o == 0x51 ? __builtin_sqrt(y) : o == 0x5d ? (x < y ? x : y) : o == 0x5f ? (x > y ? x : y) : y;
            if (o == 0x5a ? !dbl : dbl) __builtin_memcpy(t, &r, 8); else { f = r; __builtin_memcpy(t, &f, 4); }
            __builtin_memcpy(c->x[v.reg], t, 32);
        } else if (v.map == 1 && v.pp < 2 && (v.op == 0x2e || v.op == 0x2f)) {   /* v(u)comiss / sd */
            const void *src = m.eh_reg ? (const void*)c->x[m.idx] : m.p; double x, y;
            if (v.pp) { __builtin_memcpy(&x, c->x[v.reg], 8); __builtin_memcpy(&y, src, 8); } else { float f, g; __builtin_memcpy(&f, c->x[v.reg], 4); __builtin_memcpy(&g, src, 4); x = f; y = g; }
            int u = x != x || y != y; c->zf = u || x == y; c->cf = u || x < y; c->pf = u; c->of = c->sf = 0;
        } else if (v.map == 1 && v.pp >= 2 && (v.op == 0x2a || v.op == 0x2c || v.op == 0x2d)) {   /* vcvtsi2ss/sd, vcvt(t)ss2si */
            int dbl = v.pp == 3, n = longo && (b2 & 0x80) ? 8 : 4;
            if (v.op == 0x2a) { i64 i = sx(get(c,&m,n,rex),n); u64 t[4] = { c->x[v.v][0], c->x[v.v][1], 0, 0 };
                if (dbl) { double f = i; __builtin_memcpy(t, &f, 8); } else { float f = i; __builtin_memcpy(t, &f, 4); } __builtin_memcpy(c->x[v.reg], t, 32); }
            else { const void *src = m.eh_reg ? (const void*)c->x[m.idx] : m.p; double f; if (dbl) __builtin_memcpy(&f, src, 8); else { float g; __builtin_memcpy(&g, src, 4); f = g; }
                if (v.op == 0x2d) f = __builtin_rint(f); wr(c,v.reg,n,rex,float_int(f, n)); }
        } else if (v.map == 1 && v.pp == 1 && !v.l && (v.op == 0x6e || v.op == 0x7e || v.op == 0xd6)) {   /* vmovd / vmovq */
            int n = v.op == 0xd6 || (rex&8) || (longo && (b2 & 0x80)) ? 8 : 4; u64 *x = c->x[v.reg];
            if (v.op == 0x6e) { x[0] = get(c,&m,n,rex); x[1] = x[2] = x[3] = 0; }
            else if (m.eh_reg) { if (v.op == 0xd6) { c->x[m.idx][0] = x[0]; c->x[m.idx][1] = c->x[m.idx][2] = c->x[m.idx][3] = 0; } else wr(c,m.idx,n,rex,x[0]); }
            else __builtin_memcpy(m.p, x, n);
        } else if (v.map == 3 && v.pp == 1 && !v.l && (v.op == 0x16 || v.op == 0x22)) {   /* vpextrd/q, vpinsrd/q */
            int n = b2 & 0x80 ? 8 : 4, k = v.imm & (16/n - 1);
            if (v.op == 0x16) { u64 x = ler_m((u8*)c->x[v.reg] + k*n, n); if (m.eh_reg) wr(c,m.idx,n,rex,x); else __builtin_memcpy(m.p, &x, n); }
            else { u64 x = get(c,&m,n,rex), t[4] = { c->x[v.v][0], c->x[v.v][1], 0, 0 }; __builtin_memcpy((u8*)t + k*n, &x, n); __builtin_memcpy(c->x[v.reg], t, 32); }
        } else if (!vex2(c, v.map, v.pp, v.op, v.l, longo && (b2 & 0x80), v.reg, v.v, v.rm, v.mem, v.imm) && !avx_exec(c->x, &v)) { c->erro = 0xc400 | v.op; return; }   /* ip fica na instrucao */
        c->ip = (u64)p; c->n++; return; }
    if ((*p & 0xf0) == 0x40) rex = *p++;
    int op = *p++, s = rex&8 ? 8 : w16 ? 2 : 4, is = s == 2 ? 2 : 4;
#define RMOD(n) p = modrm(c, p, rex, &reg, &m, n)
#define IMM(n) ({ i64 v_ = sx(ler_m(p, n), n); p += n; v_; })
    if (op < 0x40 && (op&7) < 6) { int g = op>>3, f = op&7, z = f&1 ? s : 1;
        if (f >= 4) { u64 r = alu(c, g, c->r[0], IMM(z == 1 ? 1 : is), z); if (g != 7) wr(c, 0, z, rex, r); }
        else { RMOD(0); u64 a = get(c,&m,z,rex), b = rg(c,reg,z,rex), r = f < 2 ? alu(c,g,a,b,z) : alu(c,g,b,a,z);
            if (g != 7) { if (f < 2) put(c,&m,z,rex,r); else wr(c,reg,z,rex,r); } } }
    else if (op >= 0x50 && op < 0x58) push(c, c->r[(op&7) | (rex&1)<<3]);
    else if (op >= 0x58 && op < 0x60) c->r[(op&7) | (rex&1)<<3] = pop(c);
    else if (op == 0x63) { RMOD(0); wr(c, reg, s, rex, sx(get(c,&m,4,rex),4)); }
    else if (op == 0x68) push(c, IMM(4)); else if (op == 0x6a) push(c, IMM(1));
    else if (op == 0x69 || op == 0x6b) { int n = op == 0x6b ? 1 : is; RMOD(n); i64 a = sx(get(c,&m,s,rex),s); wr(c, reg, s, rex, a * IMM(n)); }
    else if (op >= 0x70 && op < 0x80) { i64 d = IMM(1); if (cond(c, op&15)) p += d; }
    else if (op == 0x80 || op == 0x81 || op == 0x83) { int z = op == 0x80 ? 1 : s, n = op == 0x81 ? is : 1; RMOD(n); u64 r = alu(c, reg&7, get(c,&m,z,rex), IMM(n), z); if ((reg&7) != 7) put(c,&m,z,rex,r); }
    else if (op == 0x84 || op == 0x85) { int z = op&1 ? s : 1; RMOD(0); alu(c, 4, get(c,&m,z,rex), rg(c,reg,z,rex), z); }
    else if (op == 0x86 || op == 0x87) { int z = op&1 ? s : 1; RMOD(0); u64 a = get(c,&m,z,rex); put(c,&m,z,rex, rg(c,reg,z,rex)); wr(c,reg,z,rex,a); }
    else if (op >= 0x88 && op <= 0x8b) { int z = op&1 ? s : 1; RMOD(0); if (op < 0x8a) put(c,&m,z,rex, rg(c,reg,z,rex)); else wr(c,reg,z,rex, get(c,&m,z,rex)); }
    else if (op == 0x8d) { RMOD(0); wr(c, reg, s, rex, (u64)m.p); }
    else if (op >= 0x90 && op < 0x98) { int i = (op&7) | (rex&1)<<3; if (i) { u64 t = c->r[0]; wr(c,0,s,rex,c->r[i]); wr(c,i,s,rex,t); } }
    else if (op == 0xd9 && *p < 0xc0 && ((*p>>3&7) == 5 || (*p>>3&7) == 7)) { RMOD(0); if ((reg&7) == 7) { unsigned short v = c->fcw ^ 0x27f; __builtin_memcpy(m.p, &v, 2); } else c->fcw = ler_m(m.p, 2) ^ 0x27f; }   /* FNSTCW / FLDCW */
    else if (op == 0x9b) ; else if (op == 0xdb && (*p == 0xe2 || *p == 0xe3)) { if (*p++ == 0xe3) c->fcw = 0x27f ^ 0x37f; }   /* FWAIT, FNCLEX, FNINIT */
    else if (op == 0xdf && *p == 0xe0) { p++; wr(c,0,2,rex,0); }   /* FNSTSW AX */
    else if (op == 0xdd && *p < 0xc0 && (*p>>3&7) == 7) { RMOD(0); __builtin_memset(m.p, 0, 2); }
    else if (op == 0x9c) push(c, 2 | c->cf | c->pf << 2 | c->zf << 6 | c->sf << 7 | c->of << 11);
    else if (op == 0x9d) { u64 f = pop(c); c->cf = f & 1; c->pf = f >> 2 & 1; c->zf = f >> 6 & 1; c->sf = f >> 7 & 1; c->of = f >> 11 & 1; }
    else if (op == 0x9e) { u64 f = c->r[0] >> 8; c->cf = f & 1; c->pf = f >> 2 & 1; c->zf = f >> 6 & 1; c->sf = f >> 7 & 1; }
    else if (op == 0x9f) wr(c,4,1,0, 2 | c->cf | c->pf << 2 | c->zf << 6 | c->sf << 7);
    else if (op == 0xa6 || op == 0xa7 || op == 0xae || op == 0xaf) { int z = op&1 ? s : 1, rep = c->f3 || c->f2;   /* CMPS / SCAS */
        while (!rep || c->r[1]) { u64 a = op < 0xae ? ler_m((void*)c->r[6], z) : c->r[0], b = ler_m((void*)c->r[7], z); alu(c,7,a,b,z); c->r[7] += z; if (op < 0xae) c->r[6] += z;
            if (!rep) break; c->r[1]--; if (c->f3 ? !c->zf : c->zf) break; } }
    else if (op >= 0xe0 && op <= 0xe3) { i64 d = IMM(1); int t; if (op == 0xe3) t = !c->r[1]; else t = --c->r[1] && (op == 0xe2 || c->zf == (op == 0xe1)); if (t) p += d; }
    else if (op == 0xf8 || op == 0xf9) c->cf = op & 1; else if (op == 0xf5) c->cf = !c->cf; else if (op == 0xfc) ;
    else if (op == 0xa4 || op == 0xa5 || op == 0xaa || op == 0xab) { int z = op&1 ? s : 1; u64 k = c->f3 ? c->r[1] : 1;
        if (k > (1<<24)) c->erro = op; else { for (; k; k--) { u64 v = op < 0xa8 ? ler_m((void*)c->r[6], z) : c->r[0]; __builtin_memcpy((void*)c->r[7], &v, z); c->r[7] += z; if (op < 0xa8) c->r[6] += z; } if (c->f3) c->r[1] = 0; } }
    else if (op == 0x98) wr(c, 0, s, rex, sx(c->r[0], s/2));
    else if (op == 0x99) wr(c, 2, s, rex, sx(c->r[0], s) < 0 ? ~0ULL : 0);
    else if (op == 0xa8 || op == 0xa9) { int z = op&1 ? s : 1; alu(c, 4, c->r[0], IMM(z == 1 ? 1 : is), z); }
    else if (op >= 0xb0 && op < 0xc0) { int z = op < 0xb8 ? 1 : s; wr(c, (op&7) | (rex&1)<<3, z, rex, ler_m(p, z)); p += z; }
    else if (op == 0xc0 || op == 0xc1 || (op >= 0xd0 && op <= 0xd3)) { int z = op&1 ? s : 1; RMOD(op < 0xd0); int k = op < 0xd0 ? *p++ : op < 0xd2 ? 1 : c->r[1]; k &= z == 8 ? 63 : 31;
        if (k && (reg&7) < 2) { u64 a = get(c,&m,z,rex); int bits = z*8, n = k % bits; if ((reg&7) == 1) n = (bits - n) % bits;   /* ROL/ROR */
            u64 r = corta(n ? (a << n) | (a >> (bits - n)) : a, z); put(c,&m,z,rex,r); c->cf = (reg&7) ? r >> (bits-1) & 1 : r & 1; }
        else if (k) { u64 a = get(c,&m,z,rex), r = 0; int g = reg&7, bits = z*8;
            if (g == 4) { r = a << k; c->cf = k <= bits && (a >> (bits-k) & 1); } else if (g == 5) { r = a >> k; c->cf = a >> (k-1) & 1; } else if (g == 7) { r = sx(a,z) >> k; c->cf = sx(a,z) >> (k-1) & 1; } else c->erro = op;
            r = corta(r,z); put(c,&m,z,rex,r); zs(c,r,z); c->of = g == 4 ? (r >> (bits-1) & 1) ^ c->cf : g == 5 ? a >> (bits-1) & 1 : 0; } }
    else if (op == 0xc3) { c->ip = pop(c); c->n++; return; }
    else if (op == 0xc2) { u64 k = ler_m(p,2); c->ip = pop(c); c->r[4] += k; c->n++; return; }
    else if (op == 0xc6 || op == 0xc7) { int z = op&1 ? s : 1, n = z == 1 ? 1 : is; RMOD(n); put(c,&m,z,rex, IMM(n)); }
    else if (op == 0xc9) { c->r[4] = c->r[5]; c->r[5] = pop(c); }
    else if (op == 0xe8) { i64 d = IMM(4); push(c, (u64)p); p += d; }
    else if (op == 0xe9) { i64 d = IMM(4); p += d; } else if (op == 0xeb) { i64 d = IMM(1); p += d; }
    else if (op == 0xf6 || op == 0xf7) { int z = op&1 ? s : 1; u8 g = *p>>3 & 7; int n = g < 2 ? (z == 1 ? 1 : is) : 0; RMOD(n); u64 a = get(c,&m,z,rex);
        if (g < 2) alu(c, 4, a, IMM(n), z); else if (g == 2) put(c,&m,z,rex, ~a); else if (g == 3) put(c,&m,z,rex, alu(c,5,0,a,z));
        else if (z < 4) c->erro = op;
        else if (g < 6) { unsigned __int128 r = g == 4 ? (unsigned __int128)corta(c->r[0],z) * a : (unsigned __int128)((__int128)sx(c->r[0],z) * sx(a,z)); wr(c,0,z,rex,(u64)r); wr(c,2,z,rex,(u64)(r >> (z*8))); }
        else if (!a) c->erro = op;
        else if (z == 8 && g == 6) { unsigned __int128 n = (unsigned __int128)c->r[2] << 64 | c->r[0]; if (c->r[2] >= a) c->erro = op; else { c->r[0] = (u64)(n / a); c->r[2] = (u64)(n % a); } }
        else if (z == 4) { u64 n64 = (c->r[2] << 32) | (c->r[0] & 0xffffffff); u64 q = g == 6 ? n64 / a : (u64)((i64)n64 / sx(a,4)), r = g == 6 ? n64 % a : (u64)((i64)n64 % sx(a,4)); wr(c,0,4,rex,q); wr(c,2,4,rex,r); }
        else { u64 n64 = c->r[0]; wr(c,0,8,rex, g == 6 ? n64 / a : (u64)((i64)n64 / (i64)a)); wr(c,2,8,rex, g == 6 ? n64 % a : (u64)((i64)n64 % (i64)a)); } }   /* RDX:RAX de 128 bits nao suportado */
    else if (op == 0xfe || op == 0xff) { int z = op&1 ? s : 1; RMOD(0); int g = reg&7;
        if (g < 2) { int cf = c->cf; put(c,&m,z,rex, alu(c, g ? 5 : 0, get(c,&m,z,rex), 1, z)); c->cf = cf; }
        else if (g == 2) { u64 alvo = get(c,&m,8,rex); push(c,(u64)p); p = (const u8*)alvo; }
        else if (g == 4) p = (const u8*)get(c,&m,8,rex); else if (g == 6) push(c, get(c,&m,8,rex)); else c->erro = op; }
    else if (op == 0x0f) { int o = *p++; const u8 *q = extra0f(c, p, o, rex, w16, s);
        if (q) p = q;
        else if (o == 0xae) { RMOD(0); if (!m.eh_reg && (reg&7) == 3) { unsigned v = c->mxcsr ^ 0x1f80; __builtin_memcpy(m.p, &v, 4); } else if (!m.eh_reg && (reg&7) == 2) c->mxcsr = ler_m(m.p, 4) ^ 0x1f80; }   /* STMXCSR, LDMXCSR, fences */
        else if (o == 0x01 && *p == 0xd0) { p++; if (c->r[1] & 0xffffffff) c->erro = 0x0f01; else { c->r[0] = c->xcr0; c->r[2] = 0; } }   /* XGETBV */
        else if (o == 0x31) { c->r[0] = c->n & 0xffffffff; c->r[2] = c->n >> 32; }
        else if (o == 0xa2) { u64 f = c->r[0] & 0xffffffff; c->r[0] = f ? 0 : 1; c->r[1] = c->r[3] = 0; c->r[2] = f == 1 ? (3u << 27) | (3u << 25) | (1 << 15) | (1 << 8) : 0; if (f == 1) c->r[0] = 0x600; }
        else if (o >= 0xc8 && o < 0xd0) { int i = (o&7) | (rex&1)<<3; c->r[i] = rex&8 ? __builtin_bswap64(c->r[i]) : __builtin_bswap32(c->r[i]); }
        else if (o == 0xbc || o == 0xbd) { RMOD(0); u64 a = get(c,&m,s,rex); c->zf = !a; if (a) wr(c,reg,s,rex, o == 0xbc ? __builtin_ctzll(a) : 63 - __builtin_clzll(a)); }
        else if (o == 0xb0 || o == 0xb1) { int z = o&1 ? s : 1; RMOD(0); u64 v = get(c,&m,z,rex); alu(c,7,c->r[0],v,z); if (c->zf) put(c,&m,z,rex, rg(c,reg,z,rex)); else wr(c,0,z,rex,v); }
        else if (o == 0xc0 || o == 0xc1) { int z = o&1 ? s : 1; RMOD(0); u64 v = get(c,&m,z,rex), r = alu(c,0,v,rg(c,reg,z,rex),z); wr(c,reg,z,rex,v); put(c,&m,z,rex,r); }
        else if (o==0x2a||o==0x2c||o==0x2d||o==0x2e||o==0x2f||o==0x51||o==0x54||o==0x55||o==0x56||(o>=0x58&&o<=0x5a)||(o>=0x5c&&o<=0x5f)) {   /* SSE ponto flutuante */
            RMOD(0); int d = c->f2 || (w16 && !c->f3), esc = c->f2 || c->f3, e = d ? 8 : 4; u8 a[16], b[16] = {0};
            __builtin_memcpy(a, c->x[reg], 16);
#define RD(v,i) ({ double r_; if (d) __builtin_memcpy(&r_, (v)+(i)*8, 8); else { float f_; __builtin_memcpy(&f_, (v)+(i)*4, 4); r_ = f_; } r_; })
#define WRF(v,i,x) do { if (d) { double r_ = (x); __builtin_memcpy((v)+(i)*8, &r_, 8); } else { float f_ = (x); __builtin_memcpy((v)+(i)*4, &f_, 4); } } while (0)
            if (o == 0x2a) { i64 v = sx(get(c,&m,rex&8?8:4,rex), rex&8?8:4); WRF(a,0,v); }
            else { int n = o == 0x2e || o == 0x2f ? (w16 ? 8 : 4) : o >= 0x54 && o <= 0x56 ? 16 : esc ? e : 16; if (m.eh_reg) __builtin_memcpy(b, c->x[m.idx], n); else __builtin_memcpy(b, m.p, n);
                if (o == 0x2c || o == 0x2d) { double v = RD(b,0); if (o == 0x2d) v = __builtin_rint(v); wr(c,reg,rex&8?8:4,rex,float_int(v, rex&8?8:4)); }
                else if (o == 0x2e || o == 0x2f) { d = w16; double x = RD(a,0), y = RD(b,0); int u = x != x || y != y; c->zf = u || x == y; c->cf = u || x < y; c->pf = u; c->of = c->sf = 0; }
                else if (o >= 0x54 && o <= 0x56) for (int i = 0; i < 16; i++) a[i] = o == 0x54 ? a[i]&b[i] : o == 0x55 ? ~a[i]&b[i] : a[i]|b[i];
                else if (o == 0x5a) { double v = RD(b,0); d = !d; WRF(a,0,v); }
                else for (int i = 0; i < (esc ? 1 : 16/e); i++) { double x = RD(a,i), y = RD(b,i); x = o==0x58 ? x+y : o==0x59 ? x*y : o==0x5c ? x-y : o==0x5e ? x/y : o==0x5d ? (x<y?x:y) : o==0x5f ? (x>y?x:y) : __builtin_sqrt(y); WRF(a,i,x); } }
            if (o != 0x2c && o != 0x2d && o != 0x2e && o != 0x2f) __builtin_memcpy(c->x[reg], a, 16); }
        else if (o==0x10||o==0x11||o==0x28||o==0x29||o==0x6f||o==0x7f||o==0x6e||o==0x7e||o==0xd6||o==0x57||o==0xef) {   /* SSE: so movimentos e xor */
            RMOD(0); int n = o==0x6e || (o==0x7e && !c->f3) ? (rex&8 ? 8 : 4) : o==0xd6 || (o==0x7e && c->f3) || ((o==0x10||o==0x11) && c->f2) ? 8 : (o==0x10||o==0x11) && c->f3 ? 4 : 16;
            u64 t[2] = {0,0}; int guarda = o==0x11||o==0x29||o==0x7f||o==0xd6||(o==0x7e && !c->f3);
            if (o==0x57 || o==0xef) { if (m.eh_reg) __builtin_memcpy(t, c->x[m.idx], 16); else __builtin_memcpy(t, m.p, 16); c->x[reg][0] ^= t[0]; c->x[reg][1] ^= t[1]; }
            else if (o==0x6e) { t[0] = get(c,&m,n,rex); c->x[reg][0] = t[0]; c->x[reg][1] = 0; }
            else if (guarda) { if (m.eh_reg) { if (o==0x7e) wr(c,m.idx,n,rex,c->x[reg][0]); else { __builtin_memcpy(c->x[m.idx], c->x[reg], n); if (o==0xd6) c->x[m.idx][1] = 0; } } else __builtin_memcpy(m.p, c->x[reg], n); }
            else { if (m.eh_reg) __builtin_memcpy(c->x[reg], c->x[m.idx], n); else { __builtin_memcpy(t, m.p, n); __builtin_memcpy(c->x[reg], t, 16); } if (o==0x7e) c->x[reg][1] = 0; } }
        else if (o >= 0x40 && o < 0x50) { RMOD(0); u64 v = cond(c,o&15) ? get(c,&m,s,rex) : rg(c,reg,s,rex); wr(c,reg,s,rex,v); }
        else if (o >= 0x80 && o < 0x90) { i64 d = IMM(4); if (cond(c,o&15)) p += d; }
        else if (o >= 0x90 && o < 0xa0) { RMOD(0); put(c,&m,1,rex, cond(c,o&15)); }
        else if (o == 0xba) { RMOD(1); int g = reg&7; u64 bit = 1ULL << (*p++ & (s*8-1)), a = get(c,&m,s,rex); c->cf = (a & bit) != 0;   /* BT/BTS/BTR/BTC imm8 */
            if (g == 5) put(c,&m,s,rex,a|bit); else if (g == 6) put(c,&m,s,rex,a&~bit); else if (g == 7) put(c,&m,s,rex,a^bit); else if (g != 4) c->erro = 0x0fba; }
        else if (o == 0x12 || o == 0x16 || o == 0x6c || o == 0x6d) { RMOD(0); u64 t[2]; if (m.eh_reg) __builtin_memcpy(t, c->x[m.idx], 16); else __builtin_memcpy(t, m.p, o < 0x20 ? 8 : 16);
            if (o == 0x6c) c->x[reg][1] = t[0]; else if (o == 0x6d) { c->x[reg][0] = c->x[reg][1]; c->x[reg][1] = t[1]; }
            else if (o == 0x12) c->x[reg][0] = m.eh_reg ? t[1] : t[0]; else c->x[reg][1] = t[0]; }
        else if (w16 && (o == 0x70 || o == 0x74 || o == 0x75 || o == 0x76 || o == 0xd4 || o == 0xfe || o == 0xfa || o == 0xfb || o == 0xdb || o == 0xdf || o == 0xeb || o == 0xd7)) {
            RMOD(o == 0x70); u8 a[16], b[16]; __builtin_memcpy(a, c->x[reg], 16); if (m.eh_reg) __builtin_memcpy(b, c->x[m.idx], 16); else __builtin_memcpy(b, m.p, 16);
            if (o == 0xd7) { unsigned k = 0; for (int i = 0; i < 16; i++) k |= (b[i] >> 7) << i; wr(c,reg,4,rex,k); }
            else { if (o == 0x70) { int k = *p++; for (int i = 0; i < 4; i++) __builtin_memcpy(a+4*i, b + 4*(k >> 2*i & 3), 4); }
                else if (o == 0x74) for (int i = 0; i < 16; i++) a[i] = a[i] == b[i] ? 255 : 0;
                else if (o == 0x75) for (int i = 0; i < 16; i += 2) a[i] = a[i+1] = a[i] == b[i] && a[i+1] == b[i+1] ? 255 : 0;
                else if (o == 0x76 || o == 0xfe || o == 0xfa) for (int i = 0; i < 16; i += 4) { unsigned x, y; __builtin_memcpy(&x, a+i, 4); __builtin_memcpy(&y, b+i, 4); x = o == 0x76 ? (x == y ? ~0u : 0) : o == 0xfe ? x+y : x-y; __builtin_memcpy(a+i, &x, 4); }
                else if (o == 0xd4 || o == 0xfb) for (int i = 0; i < 16; i += 8) { u64 x = ler_m(a+i,8), y = ler_m(b+i,8); x = o == 0xd4 ? x+y : x-y; __builtin_memcpy(a+i, &x, 8); }
                else for (int i = 0; i < 16; i++) a[i] = o == 0xdb ? a[i]&b[i] : o == 0xdf ? ~a[i]&b[i] : a[i]|b[i];
                __builtin_memcpy(c->x[reg], a, 16); } }
        else if ((w16 && (o >= 0x60 && o <= 0x62 || o >= 0x68 && o <= 0x6a)) || o == 0x14 || o == 0x15 || o == 0xc6) {   /* unpck / shufps */
            RMOD(o == 0xc6); u8 a[16], b[16], r[16]; __builtin_memcpy(a, c->x[reg], 16); if (m.eh_reg) __builtin_memcpy(b, c->x[m.idx], 16); else __builtin_memcpy(b, m.p, 16);
            if (o == 0xc6) { int k = *p++; if (w16) { __builtin_memcpy(r, a + 8*(k&1), 8); __builtin_memcpy(r+8, b + 8*(k>>1&1), 8); } else for (int i = 0; i < 4; i++) __builtin_memcpy(r+4*i, (i < 2 ? a : b) + 4*(k >> 2*i & 3), 4); }
            else { int e = o == 0x14 || o == 0x15 ? (w16 ? 8 : 4) : 1 << (o & 3), alto = o == 0x15 || (o >= 0x68 && o <= 0x6a);
                for (int i = 0; i < 8/e; i++) { __builtin_memcpy(r + 2*i*e, a + alto*8 + i*e, e); __builtin_memcpy(r + (2*i+1)*e, b + alto*8 + i*e, e); } }
            __builtin_memcpy(c->x[reg], r, 16); }
        else if (w16 && o >= 0x71 && o <= 0x73) {   /* deslocamentos SSE por imediato */
            RMOD(1); int k = *p++, g = reg&7, e = o == 0x71 ? 2 : o == 0x72 ? 4 : 8; u8 *x = (u8*)c->x[m.idx], t[16] = {0};
            if (o == 0x73 && (g == 3 || g == 7)) { for (int i = 0; i < 16; i++) { int j = g == 3 ? i + k : i - k; if (j >= 0 && j < 16) t[i] = x[j]; } __builtin_memcpy(x, t, 16); }
            else for (int i = 0; i < 16; i += e) { u64 v = ler_m(x+i, e); v = g == 6 ? (k < e*8 ? v << k : 0) : g == 2 ? (k < e*8 ? v >> k : 0) : (u64)(sx(v,e) >> (k < e*8 ? k : e*8-1)); __builtin_memcpy(x+i, &v, e); } }
        else if (o == 0x70 && !w16) { RMOD(1); unsigned short b[8], r[8]; __builtin_memcpy(b, m.eh_reg ? (void*)c->x[m.idx] : m.p, 16); __builtin_memcpy(r, b, 16); int k = *p++, h = c->f3 == 1 ? 4 : 0;   /* pshuflw/hw, pshufd sem prefixo */
            for (int i = 0; i < 4; i++) r[h+i] = b[h + (k >> 2*i & 3)]; __builtin_memcpy(c->x[reg], r, 16); }
        else if (o == 0xe6) { RMOD(0); const void *src = m.eh_reg ? (const void*)c->x[m.idx] : m.p; double d[2]; int i[4] = {0};   /* cvt(t)pd2dq, cvtdq2pd */
            if (c->f3 == 1 && !w16) { __builtin_memcpy(i, src, 8); d[0] = i[0]; d[1] = i[1]; __builtin_memcpy(c->x[reg], d, 16); }
            else { __builtin_memcpy(d, src, 16); for (int k = 0; k < 2; k++) i[k] = (int)(w16 ? d[k] : __builtin_rint(d[k])); __builtin_memcpy(c->x[reg], i, 16); } }
        else if (o == 0xb8 && c->f3) { RMOD(0); u64 a = get(c,&m,s,rex); wr(c,reg,s,rex,__builtin_popcountll(a)); c->zf = !a; c->cf = c->of = c->sf = 0; }
        else if (o == 0xa3 || o == 0xab || o == 0xb3 || o == 0xbb) { RMOD(0); if (!m.eh_reg) c->erro = 0x0f00 | o; else { u64 a = get(c,&m,s,rex), bit = 1ULL << (rg(c,reg,s,rex) & (s*8-1)); c->cf = (a & bit) != 0;
            if (o != 0xa3) put(c,&m,s,rex, o == 0xab ? a|bit : o == 0xb3 ? a&~bit : a^bit); } }
        else if (o == 0xaf) { RMOD(0); wr(c,reg,s,rex, sx(rg(c,reg,s,rex),s) * sx(get(c,&m,s,rex),s)); }
        else if (o == 0xb6 || o == 0xb7 || o == 0xbe || o == 0xbf) { int z = o&1 ? 2 : 1; RMOD(0); u64 v = get(c,&m,z,rex); wr(c,reg,s,rex, o >= 0xbe ? (u64)sx(v,z) : v); }
        else c->erro = 0x0f00 | o; }
    else c->erro = op;
    c->ip = (u64)p; c->n++;
}
/* chama codigo x86-64 com 2 argumentos; devolve eax, ou -1 se parar */
static int executar_x86(CPU *c, const u8 *cod, void *a0, int a1) {
    static u64 pilha[8192]; __builtin_memset(c->r, 0, sizeof c->r); c->erro = 0;
    c->xcr0 = 7; c->r[4] = (u64)(pilha + 8000); c->r[7] = (u64)a0; c->r[6] = a1; push(c, 0); c->ip = (u64)cod;
    for (u64 lim = c->n + 5000000; c->ip && !c->erro; passo(c)) if (c->n > lim) c->erro = -1;
    return c->erro ? -1 : (int)c->r[0];
}
