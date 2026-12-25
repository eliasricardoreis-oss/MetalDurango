/* SSE2 e outros 0F que faltavam. p aponta depois do opcode; devolve o novo p, ou 0 */
static int sat(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static const u8 *extra0f(CPU *c, const u8 *p, int o, int rex, int w16, int s) {
    int reg, g, imm = o == 0xa4 || o == 0xac || o == 0xc2 || o == 0xc4 || o == 0xc5; RM m;
    if (o == 0x0d || (o >= 0x18 && o <= 0x1f)) return modrm(c, p, rex, &reg, &m, 0);   /* prefetch e NOPs de dica */
    if (o == 0x77) return p;
    int inteiro = w16 && ((o >= 0x63 && o <= 0x67) || o == 0x6b || (o >= 0xd1 && o <= 0xfd) || o == 0xc4 || o == 0xc5);
    if (!(inteiro || o == 0xa4 || o == 0xa5 || o == 0xac || o == 0xad || o == 0xc3 || o == 0xc7 || o == 0x13 || o == 0x17 || o == 0x2b || o == 0xc2 || o == 0x50 || o == 0x52 || o == 0x53 || o == 0x5b)) return 0;
    p = modrm(c, p, rex, &reg, &m, imm); g = reg & 7;
    if (o == 0xa4 || o == 0xa5 || o == 0xac || o == 0xad) {   /* SHLD / SHRD */
        int bits = s*8, k = (o & 1 ? c->r[1] : *p++) & (s == 8 ? 63 : 31); if (!k || k > bits) return p;
        u64 a = get(c,&m,s,rex), b = rg(c,reg,s,rex), r;
        if (o < 0xa8) { r = k == bits ? b : (a << k) | (b >> (bits-k)); c->cf = a >> (bits-k) & 1; }
        else { r = k == bits ? b : (a >> k) | (b << (bits-k)); c->cf = a >> (k-1) & 1; }
        r = corta(r,s); put(c,&m,s,rex,r); zs(c,r,s); c->of = (r ^ a) >> (bits-1) & 1; return p; }
    if (o == 0xc3) { put(c,&m,s,rex, rg(c,reg,s,rex)); return p; }   /* MOVNTI */
    if (o == 0xc7) {   /* CMPXCHG8B / 16B */
        if (g != 1 || m.eh_reg) return 0; int n = rex & 8 ? 8 : 4; u64 lo = ler_m(m.p, n), hi = ler_m(m.p+n, n);
        c->zf = lo == corta(c->r[0],n) && hi == corta(c->r[2],n);
        if (c->zf) { __builtin_memcpy(m.p, &c->r[3], n); __builtin_memcpy(m.p+n, &c->r[1], n); } else { c->r[0] = lo; c->r[2] = hi; } return p; }
    if (o == 0x13 || o == 0x17) { if (m.eh_reg) return 0; __builtin_memcpy(m.p, &c->x[reg][o == 0x17], 8); return p; }
    if (o == 0x2b || o == 0xe7) { if (m.eh_reg) return 0; __builtin_memcpy(m.p, c->x[reg], 16); return p; }
    union { u8 b[16]; signed char sb[16]; unsigned short w[8]; short sw[8]; unsigned d[4]; int sd[4]; u64 q[2]; float f[4]; double df[2]; } a, b = {{0}}, r;
    __builtin_memcpy(a.b, c->x[reg], 16); r = a;
    int esc = c->f3 || c->f2, n = o == 0xc4 ? 2 : o == 0xc2 && esc ? (c->f3 ? 4 : 8) : (o == 0x52 || o == 0x53) && c->f3 ? 4 : 16;
    if (o == 0xc4 && m.eh_reg) b.d[0] = c->r[m.idx]; else if (m.eh_reg) __builtin_memcpy(b.b, c->x[m.idx], 16); else __builtin_memcpy(b.b, m.p, n);
#define L(N, ...) for (int i = 0; i < (N); i++) { __VA_ARGS__; }
    if (o == 0xc4) r.w[*p++ & 7] = b.w[0];
    else if (o == 0xc5) { wr(c,reg,4,rex, b.w[*p++ & 7]); return p; }
    else if (o == 0x50) { unsigned k = 0; if (w16) L(2, k |= (b.q[i] >> 63) << i) else L(4, k |= (b.d[i] >> 31) << i) wr(c,reg,4,rex,k); return p; }
    else if (o == 0x5b) { if (w16) L(4, r.sd[i] = __builtin_rintf(b.f[i])) else if (c->f3) L(4, r.sd[i] = b.f[i]) else L(4, r.f[i] = b.sd[i]) }
    else if (o == 0x52) L(c->f3 ? 1 : 4, r.f[i] = 1.0f / __builtin_sqrtf(b.f[i]))
    else if (o == 0x53) L(c->f3 ? 1 : 4, r.f[i] = 1.0f / b.f[i])
    else if (o == 0xc2) { int k = *p++ & 7, dbl = c->f2 || (w16 && !c->f3); L(esc ? 1 : dbl ? 2 : 4,
            double x = dbl ? a.df[i] : a.f[i], y = dbl ? b.df[i] : b.f[i]; int u = x != x || y != y;
            int v = k == 0 ? x == y : k == 1 ? x < y : k == 2 ? x <= y : k == 3 ? u : k == 4 ? !(x == y) : k == 5 ? !(x < y) : k == 6 ? !(x <= y) : !u;
            if (dbl) r.q[i] = v ? ~0ULL : 0; else r.d[i] = v ? ~0u : 0) }
    else switch (o) {
    case 0x63: L(16, r.b[i] = sat(i < 8 ? a.sw[i] : b.sw[i-8], -128, 127)) break;
    case 0x67: L(16, r.b[i] = sat(i < 8 ? a.sw[i] : b.sw[i-8], 0, 255)) break;
    case 0x6b: L(8, r.sw[i] = sat(i < 4 ? a.sd[i] : b.sd[i-4], -32768, 32767)) break;
    case 0x64: L(16, r.b[i] = a.sb[i] > b.sb[i] ? 255 : 0) break;
    case 0x65: L(8, r.w[i] = a.sw[i] > b.sw[i] ? 0xffff : 0) break;
    case 0x66: L(4, r.d[i] = a.sd[i] > b.sd[i] ? ~0u : 0) break;
    case 0xd1: L(8, r.w[i] = b.q[0] < 16 ? a.w[i] >> b.q[0] : 0) break;
    case 0xd2: L(4, r.d[i] = b.q[0] < 32 ? a.d[i] >> b.q[0] : 0) break;
    case 0xd3: L(2, r.q[i] = b.q[0] < 64 ? a.q[i] >> b.q[0] : 0) break;
    case 0xe1: L(8, r.sw[i] = a.sw[i] >> (b.q[0] < 16 ? b.q[0] : 15)) break;
    case 0xe2: L(4, r.sd[i] = a.sd[i] >> (b.q[0] < 32 ? b.q[0] : 31)) break;
    case 0xf1: L(8, r.w[i] = b.q[0] < 16 ? a.w[i] << b.q[0] : 0) break;
    case 0xf2: L(4, r.d[i] = b.q[0] < 32 ? a.d[i] << b.q[0] : 0) break;
    case 0xf3: L(2, r.q[i] = b.q[0] < 64 ? a.q[i] << b.q[0] : 0) break;
    case 0xd5: L(8, r.w[i] = (unsigned)a.w[i] * b.w[i]) break;
    case 0xe4: L(8, r.w[i] = (unsigned)a.w[i] * b.w[i] >> 16) break;
    case 0xe5: L(8, r.w[i] = (a.sw[i] * b.sw[i]) >> 16) break;
    case 0xf4: L(2, r.q[i] = (u64)a.d[2*i] * b.d[2*i]) break;
    case 0xf5: L(4, r.d[i] = (unsigned)(a.sw[2*i] * b.sw[2*i]) + (unsigned)(a.sw[2*i+1] * b.sw[2*i+1])) break;
    case 0xf6: L(2, unsigned t = 0; for (int k = 8*i; k < 8*i+8; k++) t += a.b[k] > b.b[k] ? a.b[k]-b.b[k] : b.b[k]-a.b[k]; r.q[i] = t) break;
    case 0xd4: L(2, r.q[i] = a.q[i] + b.q[i]) break;
    case 0xfb: L(2, r.q[i] = a.q[i] - b.q[i]) break;
    case 0xfc: L(16, r.b[i] = a.b[i] + b.b[i]) break;
    case 0xfd: L(8, r.w[i] = a.w[i] + b.w[i]) break;
    case 0xf8: L(16, r.b[i] = a.b[i] - b.b[i]) break;
    case 0xf9: L(8, r.w[i] = a.w[i] - b.w[i]) break;
    case 0xd8: L(16, r.b[i] = sat(a.b[i] - b.b[i], 0, 255)) break;
    case 0xd9: L(8, r.w[i] = sat(a.w[i] - b.w[i], 0, 65535)) break;
    case 0xdc: L(16, r.b[i] = sat(a.b[i] + b.b[i], 0, 255)) break;
    case 0xdd: L(8, r.w[i] = sat(a.w[i] + b.w[i], 0, 65535)) break;
    case 0xe8: L(16, r.b[i] = sat(a.sb[i] - b.sb[i], -128, 127)) break;
    case 0xe9: L(8, r.w[i] = sat(a.sw[i] - b.sw[i], -32768, 32767)) break;
    case 0xec: L(16, r.b[i] = sat(a.sb[i] + b.sb[i], -128, 127)) break;
    case 0xed: L(8, r.w[i] = sat(a.sw[i] + b.sw[i], -32768, 32767)) break;
    case 0xda: L(16, r.b[i] = a.b[i] < b.b[i] ? a.b[i] : b.b[i]) break;
    case 0xde: L(16, r.b[i] = a.b[i] > b.b[i] ? a.b[i] : b.b[i]) break;
    case 0xea: L(8, r.sw[i] = a.sw[i] < b.sw[i] ? a.sw[i] : b.sw[i]) break;
    case 0xee: L(8, r.sw[i] = a.sw[i] > b.sw[i] ? a.sw[i] : b.sw[i]) break;
    case 0xe0: L(16, r.b[i] = (a.b[i] + b.b[i] + 1) >> 1) break;
    case 0xe3: L(8, r.w[i] = (a.w[i] + b.w[i] + 1) >> 1) break;
    case 0xdb: L(2, r.q[i] = a.q[i] & b.q[i]) break;
    case 0xdf: L(2, r.q[i] = ~a.q[i] & b.q[i]) break;
    case 0xeb: L(2, r.q[i] = a.q[i] | b.q[i]) break;
    case 0xef: L(2, r.q[i] = a.q[i] ^ b.q[i]) break;
    case 0xfa: L(4, r.d[i] = a.d[i] - b.d[i]) break;
    case 0xfe: L(4, r.d[i] = a.d[i] + b.d[i]) break;
    case 0xd7: { unsigned k = 0; L(16, k |= (b.b[i] >> 7) << i) wr(c,reg,4,rex,k); return p; }
    case 0xd6: if (m.eh_reg) { c->x[m.idx][0] = c->x[reg][0]; c->x[m.idx][1] = 0; } else __builtin_memcpy(m.p, c->x[reg], 8); return p;
    case 0xe6: L(2, r.sd[i] = b.df[i]) r.q[1] = 0; break;
    default: return 0; }
    __builtin_memcpy(c->x[reg], r.b, 16); return p;
}
