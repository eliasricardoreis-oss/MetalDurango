/* VEX generico: familias inteiras do AVX (128/256). 0 = nao e daqui. Conferido em testes/vex.c contra o processador real */
typedef union { u8 b[32]; signed char sb[32]; unsigned short w[16]; short sw[16]; unsigned d[8]; int sd[8]; u64 q[4]; long long sq[4]; float f[8]; double df[4]; } Vx;
static int vs_(long long v, long long lo, long long hi) { return v < lo ? lo : v > hi ? hi : v; }
static double arred(double x, int m) { return m == 0 ? __builtin_rint(x) : m == 1 ? __builtin_floor(x) : m == 2 ? __builtin_ceil(x) : __builtin_trunc(x); }
static int para_int(double x) { return x != x || x >= 2147483648.0 || x < -2147483648.0 ? (int)0x80000000 : (int)x; }
#define L(N, ...) for (int i = 0; i < (N); i++) { __VA_ARGS__; }
static int vex2(CPU *c, int map, int pp, int op, int l, int W, int reg, int vv, int rm, const void *mem, int imm) {
    int n = l ? 32 : 16, lanes = l ? 2 : 1, dst = reg; Vx a, b = {{0}}, r = {{0}};
#define IN(o, lo, hi) (op >= lo && op <= hi)
    /* bytes lidos da memoria */
    int tam = n;
    if (map == 1) { if ((op == 0x58 || op == 0x59 || op == 0x5c || op == 0x5d || op == 0x5e || op == 0x5f || op == 0x51 || op == 0xc2) && pp >= 2) tam = pp == 2 ? 4 : 8;
        else if (op == 0x52 || op == 0x53) tam = pp == 2 ? 4 : n; else if (op == 0x5a) tam = pp == 0 ? n/2 : pp == 1 ? n : pp == 2 ? 4 : 8; else if (op == 0xe6 && pp == 2) tam = n/2;
        else if (op == 0xc4) tam = 2; else if ((op >= 0xd1 && op <= 0xd3) || op == 0xe1 || op == 0xe2 || (op >= 0xf1 && op <= 0xf3)) tam = 16; }
    else if (map == 2) { if (op == 0x18 || op == 0x58) tam = 4; else if (op == 0x19 || op == 0x59) tam = 8; else if (op == 0x1a || op == 0x5a) tam = 16; else if (op == 0x78) tam = 1; else if (op == 0x79) tam = 2;
        else if ((op & 0xf0) == 0x20 && (op & 15) < 6 || (op & 0xf0) == 0x30 && (op & 15) < 6) { static const int div[] = {2,4,8,2,4,2}; tam = n / div[op & 15]; } }
    else if (map == 3) { if (op == 0x18 || op == 0x38) tam = 16; else if (op == 0x20) tam = 1; else if (op == 0x21) tam = 4; else if (op == 0x22) tam = W ? 8 : 4; else if (op == 0x0a) tam = 4; else if (op == 0x0b) tam = 8; }
    if (map == 1 && pp == 2 && op == 0x7e) { u64 x[4] = {0}; x[0] = mem ? ler_m(mem, 8) : c->x[rm][0]; __builtin_memcpy(c->x[reg], x, 32); return 1; }   /* vmovq */
    __builtin_memcpy(a.b, c->x[vv], 32);
    int gpr_src = map == 1 && op == 0xc4 || map == 3 && (op == 0x20 || op == 0x22);
    if (mem) { if (!((map == 3 && IN(op,0x14,0x19)) || map == 3 && op == 0x39 || map == 2 && (op == 0x2e || op == 0x2f))) __builtin_memcpy(b.b, mem, tam); }
    else if (gpr_src) b.q[0] = c->r[rm]; else __builtin_memcpy(b.b, c->x[rm], 32);
    int fl = pp == 0, dbl = pp == 1;
    if (map == 1) {
        if (pp == 1 && IN(op,0x60,0x6d)) { L(lanes, int k = 16*i;
                if (op <= 0x62 || IN(op,0x68,0x6a) || op >= 0x6c) { int e = op >= 0x6c ? 8 : 1 << (op <= 0x62 ? op - 0x60 : op - 0x68), alto = op >= 0x6c ? op & 1 : op >= 0x68;
                    for (int j = 0; j < 8/e; j++) { __builtin_memcpy(r.b+k+2*j*e, a.b+k+alto*8+j*e, e); __builtin_memcpy(r.b+k+(2*j+1)*e, b.b+k+alto*8+j*e, e); } }
                else for (int j = 0; j < 16; j++) { int u = k/2+j;
                    if (op == 0x63 && j < 16) r.b[k+j] = vs_(j < 8 ? a.sw[u] : b.sw[u-8], -128, 127); else if (op == 0x67) r.b[k+j] = vs_(j < 8 ? a.sw[u] : b.sw[u-8], 0, 255);
                    else if (op == 0x6b && j < 8) r.sw[k/2+j] = vs_(j < 4 ? a.sd[k/4+j] : b.sd[k/4+j-4], -32768, 32767);
                    else if (op == 0x64) r.b[k+j] = a.sb[k+j] > b.sb[k+j] ? 255 : 0; else if (op == 0x65 && j < 8) r.w[k/2+j] = a.sw[k/2+j] > b.sw[k/2+j] ? 0xffff : 0;
                    else if (op == 0x66 && j < 4) r.d[k/4+j] = a.sd[k/4+j] > b.sd[k/4+j] ? ~0u : 0; } ) }
        else if (op == 0x70 && pp) L(n/4, int k = i & ~3, j = i & 3; if (pp == 1) r.d[i] = b.d[k + (imm >> 2*j & 3)]; else { int hi = pp == 2; __builtin_memcpy(r.b+4*k, b.b+4*k, 16); for (int t = 0; t < 4; t++) r.w[2*k + 4*hi + t] = b.w[2*k + 4*hi + (imm >> 2*t & 3)]; i += 3; })
        else if (pp == 1 && IN(op,0x71,0x73)) { int g = reg & 7, e = op == 0x71 ? 2 : op == 0x72 ? 4 : 8; dst = vv;
            if (op == 0x73 && (g == 3 || g == 7)) L(n, int j = (i & 15) + (g == 3 ? imm : -imm); if (j >= 0 && j < 16) r.b[i] = b.b[(i & ~15) + j])
            else L(n/e, u64 x = ler_m(b.b+i*e, e); int bits = e*8; x = g == 6 ? (imm < bits ? x << imm : 0) : g == 2 ? (imm < bits ? x >> imm : 0) : (u64)(sx(x,e) >> (imm < bits ? imm : bits-1)); __builtin_memcpy(r.b+i*e, &x, e)) }
        else if (pp == 1 && (IN(op,0x74,0x76) || op >= 0xd1 && op != 0xd6 && op != 0xd7 && op != 0xe6 && op != 0xe7 && op != 0xf0 && op != 0xf7)) { u64 k = b.q[0];
            switch (op) {
            case 0x74: L(n, r.b[i] = a.b[i] == b.b[i] ? 255 : 0) break; case 0x75: L(n/2, r.w[i] = a.w[i] == b.w[i] ? 0xffff : 0) break; case 0x76: L(n/4, r.d[i] = a.d[i] == b.d[i] ? ~0u : 0) break;
            case 0xd1: L(n/2, r.w[i] = k < 16 ? a.w[i] >> k : 0) break; case 0xd2: L(n/4, r.d[i] = k < 32 ? a.d[i] >> k : 0) break; case 0xd3: L(n/8, r.q[i] = k < 64 ? a.q[i] >> k : 0) break;
            case 0xe1: L(n/2, r.sw[i] = a.sw[i] >> (k < 16 ? k : 15)) break; case 0xe2: L(n/4, r.sd[i] = a.sd[i] >> (k < 32 ? k : 31)) break;
            case 0xf1: L(n/2, r.w[i] = k < 16 ? a.w[i] << k : 0) break; case 0xf2: L(n/4, r.d[i] = k < 32 ? a.d[i] << k : 0) break; case 0xf3: L(n/8, r.q[i] = k < 64 ? a.q[i] << k : 0) break;
            case 0xd4: L(n/8, r.q[i] = a.q[i] + b.q[i]) break; case 0xfb: L(n/8, r.q[i] = a.q[i] - b.q[i]) break;
            case 0xfc: L(n, r.b[i] = a.b[i] + b.b[i]) break; case 0xfd: L(n/2, r.w[i] = a.w[i] + b.w[i]) break; case 0xfe: L(n/4, r.d[i] = a.d[i] + b.d[i]) break;
            case 0xf8: L(n, r.b[i] = a.b[i] - b.b[i]) break; case 0xf9: L(n/2, r.w[i] = a.w[i] - b.w[i]) break; case 0xfa: L(n/4, r.d[i] = a.d[i] - b.d[i]) break;
            case 0xd5: L(n/2, r.w[i] = (unsigned)a.w[i] * b.w[i]) break; case 0xe4: L(n/2, r.w[i] = (unsigned)a.w[i] * b.w[i] >> 16) break; case 0xe5: L(n/2, r.w[i] = (a.sw[i] * b.sw[i]) >> 16) break;
            case 0xf4: L(n/8, r.q[i] = (u64)a.d[2*i] * b.d[2*i]) break; case 0xf5: L(n/4, r.d[i] = (unsigned)(a.sw[2*i]*b.sw[2*i]) + (unsigned)(a.sw[2*i+1]*b.sw[2*i+1])) break;
            case 0xf6: L(n/8, unsigned t = 0; for (int j = 8*i; j < 8*i+8; j++) t += a.b[j] > b.b[j] ? a.b[j]-b.b[j] : b.b[j]-a.b[j]; r.q[i] = t) break;
            case 0xd8: L(n, r.b[i] = vs_(a.b[i] - b.b[i], 0, 255)) break; case 0xd9: L(n/2, r.w[i] = vs_(a.w[i] - b.w[i], 0, 65535)) break;
            case 0xdc: L(n, r.b[i] = vs_(a.b[i] + b.b[i], 0, 255)) break; case 0xdd: L(n/2, r.w[i] = vs_(a.w[i] + b.w[i], 0, 65535)) break;
            case 0xe8: L(n, r.b[i] = vs_(a.sb[i] - b.sb[i], -128, 127)) break; case 0xe9: L(n/2, r.w[i] = vs_(a.sw[i] - b.sw[i], -32768, 32767)) break;
            case 0xec: L(n, r.b[i] = vs_(a.sb[i] + b.sb[i], -128, 127)) break; case 0xed: L(n/2, r.w[i] = vs_(a.sw[i] + b.sw[i], -32768, 32767)) break;
            case 0xda: L(n, r.b[i] = a.b[i] < b.b[i] ? a.b[i] : b.b[i]) break; case 0xde: L(n, r.b[i] = a.b[i] > b.b[i] ? a.b[i] : b.b[i]) break;
            case 0xea: L(n/2, r.sw[i] = a.sw[i] < b.sw[i] ? a.sw[i] : b.sw[i]) break; case 0xee: L(n/2, r.sw[i] = a.sw[i] > b.sw[i] ? a.sw[i] : b.sw[i]) break;
            case 0xe0: L(n, r.b[i] = (a.b[i] + b.b[i] + 1) >> 1) break; case 0xe3: L(n/2, r.w[i] = (a.w[i] + b.w[i] + 1) >> 1) break;
            case 0xdb: L(n/8, r.q[i] = a.q[i] & b.q[i]) break; case 0xdf: L(n/8, r.q[i] = ~a.q[i] & b.q[i]) break; case 0xeb: L(n/8, r.q[i] = a.q[i] | b.q[i]) break; case 0xef: L(n/8, r.q[i] = a.q[i] ^ b.q[i]) break;
            default: return 0; } }
        else if (pp == 1 && op == 0xd7) { unsigned k = 0; L(n, k |= (unsigned)(b.b[i] >> 7) << i) c->r[reg] = k; return 1; }
        else if (pp < 2 && op == 0x50) { unsigned k = 0; if (fl) L(n/4, k |= (b.d[i] >> 31) << i) else L(n/8, k |= (unsigned)(b.q[i] >> 63) << i) c->r[reg] = k; return 1; }
        else if (pp == 1 && op == 0xc4) { r = a; r.w[imm & 7] = b.w[0]; __builtin_memset(r.b+16, 0, 16); }
        else if (pp == 1 && op == 0xc5 && !mem) { c->r[reg] = b.w[imm & 7]; return 1; }
        else if (op == 0x51 || IN(op,0x58,0x59) || IN(op,0x5c,0x5f)) {
#define OPF(x, y) (op == 0x58 ? x+y : op == 0x59 ? x*y : op == 0x5c ? x-y : op == 0x5e ? x/y : op == 0x5d ? (x<y?x:y) : (x>y?x:y))
            if (fl) L(n/4, r.f[i] = op == 0x51 ? __builtin_sqrtf(b.f[i]) : OPF(a.f[i], b.f[i])) else if (dbl) L(n/8, r.df[i] = op == 0x51 ? __builtin_sqrt(b.df[i]) : OPF(a.df[i], b.df[i]))
            else { r = a; __builtin_memset(r.b+16, 0, 16); if (pp == 2) r.f[0] = op == 0x51 ? __builtin_sqrtf(b.f[0]) : OPF(a.f[0], b.f[0]); else r.df[0] = op == 0x51 ? __builtin_sqrt(b.df[0]) : OPF(a.df[0], b.df[0]); } }
        else if ((op == 0x52 || op == 0x53) && (pp == 0 || pp == 2)) { int e = pp == 2; if (e) { r = a; __builtin_memset(r.b+16, 0, 16); } L(e ? 1 : n/4, r.f[i] = 1.0f / (op == 0x52 ? __builtin_sqrtf(b.f[i]) : b.f[i])) }
        else if (op == 0x5a) { if (pp == 0) L(n/8, r.df[i] = b.f[i]) else if (pp == 1) L(n/8, r.f[i] = b.df[i]) else { r = a; __builtin_memset(r.b+16, 0, 16); if (pp == 2) r.df[0] = b.f[0]; else r.f[0] = b.df[0]; } }
        else if (op == 0x5b && pp < 3) L(n/4, if (fl) r.f[i] = b.sd[i]; else r.sd[i] = para_int(dbl ? __builtin_rintf(b.f[i]) : b.f[i]))
        else if (op == 0xe6 && pp) { if (pp == 2) L(n/8, r.df[i] = b.sd[i]) else L(n/8, r.sd[i] = para_int(pp == 3 ? __builtin_rint(b.df[i]) : b.df[i])) }
        else if (op == 0xc2) { int k = imm & 31, sc = pp >= 2, d8 = pp & 1; if (sc) { r = a; __builtin_memset(r.b+16, 0, 16); } if (k >= 8) return 0;
            L(sc ? 1 : d8 ? n/8 : n/4, double x = d8 ? a.df[i] : a.f[i], y = d8 ? b.df[i] : b.f[i]; int u = x != x || y != y;
              int v = k == 0 ? x == y : k == 1 ? x < y : k == 2 ? x <= y : k == 3 ? u : k == 4 ? !(x == y) : k == 5 ? !(x < y) : k == 6 ? !(x <= y) : !u; if (d8) r.q[i] = v ? ~0ULL : 0; else r.d[i] = v ? ~0u : 0) }
        else if (op == 0xc6 && pp < 2) { if (fl) L(n/4, int k = i & ~3, j = i & 3; r.d[i] = (j < 2 ? a : b).d[k + (imm >> 2*j & 3)]) else L(n/8, r.q[i] = (i & 1 ? b : a).q[(i & ~1) + (imm >> i & 1)]) }
        else if ((op == 0x14 || op == 0x15) && pp < 2) { int h = op & 1; if (fl) L(n/4, int k = i & ~3, j = i & 3; r.d[i] = (j & 1 ? b : a).d[k + 2*h + j/2]) else L(n/8, r.q[i] = (i & 1 ? b : a).q[(i & ~1) + h]) }
        else if ((op == 0x7c || op == 0x7d) && (pp == 1 || pp == 3)) { int sub = op & 1;
            if (dbl) L(n/8, Vx *s = i & 1 ? &b : &a; int k = i & ~1; r.df[i] = sub ? s->df[k] - s->df[k+1] : s->df[k] + s->df[k+1])
            else L(n/4, int k = i & ~3, j = i & 3; Vx *s = j < 2 ? &a : &b; int t = k + 2*(j & 1); r.f[i] = sub ? s->f[t] - s->f[t+1] : s->f[t] + s->f[t+1]) }
        else return 0;
    } else if (map == 2 && pp == 1) {
        if (IN(op,0x00,0x0b) && op) L(lanes, int k = 16*i;
            if (op <= 0x07 && op != 4) { int e = op == 2 || op == 6 ? 4 : 2, m = 16/e;
                for (int j = 0; j < m; j++) { Vx *s = j < m/2 ? &a : &b; int t = 2*(j % (m/2));
                    if (e == 4) r.sd[k/4+j] = op < 4 ? (unsigned)s->sd[k/4+t] + s->sd[k/4+t+1] : (unsigned)s->sd[k/4+t] - s->sd[k/4+t+1];
                    else { int x = s->sw[k/2+t], y = s->sw[k/2+t+1], z = op < 4 ? x+y : x-y; r.sw[k/2+j] = op == 3 || op == 7 ? vs_(z, -32768, 32767) : z; } } }
            else if (op == 4) for (int j = 0; j < 8; j++) r.sw[k/2+j] = vs_(a.b[k+2*j]*b.sb[k+2*j] + a.b[k+2*j+1]*b.sb[k+2*j+1], -32768, 32767);
            else if (op == 8) for (int j = 0; j < 16; j++) r.b[k+j] = b.sb[k+j] < 0 ? -a.b[k+j] : b.b[k+j] ? a.b[k+j] : 0;
            else if (op == 9) for (int j = 0; j < 8; j++) r.w[k/2+j] = b.sw[k/2+j] < 0 ? -a.w[k/2+j] : b.w[k/2+j] ? a.w[k/2+j] : 0;
            else if (op == 10) for (int j = 0; j < 4; j++) r.d[k/4+j] = b.sd[k/4+j] < 0 ? -a.d[k/4+j] : b.d[k/4+j] ? a.d[k/4+j] : 0;
            else for (int j = 0; j < 8; j++) r.sw[k/2+j] = ((a.sw[k/2+j]*b.sw[k/2+j] >> 14) + 1) >> 1)
        else if (op == 0x00) L(n, r.b[i] = b.b[i] & 0x80 ? 0 : a.b[(i & ~15) + (b.b[i] & 15)])
        else if (op == 0x0c) L(n/4, r.d[i] = a.d[(i & ~3) + (b.d[i] & 3)])
        else if (op == 0x0d) L(n/8, r.q[i] = a.q[(i & ~1) + (b.q[i] >> 1 & 1)])
        else if (op == 0x17) { u64 z = 0, cf = 0; Vx x; __builtin_memcpy(x.b, c->x[reg], 32); L(n/8, z |= x.q[i] & b.q[i]; cf |= ~x.q[i] & b.q[i]) c->zf = !z; c->cf = !cf; c->of = c->sf = c->pf = 0; return 1; }
        else if (op == 0x18 || op == 0x58) L(n/4, r.d[i] = b.d[0]) else if (op == 0x19 || op == 0x59) L(n/8, r.q[i] = b.q[0]) else if (op == 0x1a || op == 0x5a) L(n/8, r.q[i] = b.q[i & 1])
        else if (op == 0x78) L(n, r.b[i] = b.b[0]) else if (op == 0x79) L(n/2, r.w[i] = b.w[0])
        else if (op == 0x1c) L(n, r.b[i] = b.sb[i] < 0 ? -b.b[i] : b.b[i]) else if (op == 0x1d) L(n/2, r.w[i] = b.sw[i] < 0 ? -b.w[i] : b.w[i]) else if (op == 0x1e) L(n/4, r.d[i] = b.sd[i] < 0 ? -b.d[i] : b.d[i])
        else if (IN(op,0x20,0x25) || IN(op,0x30,0x35)) { int z = op >= 0x30;
            switch (op & 15) { case 0: L(n/2, r.w[i] = z ? b.b[i] : b.sb[i]) break; case 1: L(n/4, r.d[i] = z ? b.b[i] : b.sb[i]) break; case 2: L(n/8, r.q[i] = z ? b.b[i] : (long long)b.sb[i]) break;
                case 3: L(n/4, r.d[i] = z ? b.w[i] : b.sw[i]) break; case 4: L(n/8, r.q[i] = z ? b.w[i] : (long long)b.sw[i]) break; case 5: L(n/8, r.q[i] = z ? b.d[i] : (long long)b.sd[i]) break; } }
        else if (op == 0x28) L(n/8, r.sq[i] = (long long)a.sd[2*i] * b.sd[2*i]) else if (op == 0x29) L(n/8, r.q[i] = a.q[i] == b.q[i] ? ~0ULL : 0) else if (op == 0x37) L(n/8, r.q[i] = a.sq[i] > b.sq[i] ? ~0ULL : 0)
        else if (op == 0x2b) L(n/2, int k = i & ~7, j = i & 7; r.w[i] = vs_(j < 4 ? a.sd[k/2+j] : b.sd[k/2+j-4], 0, 65535))
        else if (op == 0x2c || op == 0x2d) { if (!mem) return 0; int e = op == 0x2c ? 4 : 8; L(n/e, if (a.b[i*e+e-1] & 0x80) __builtin_memcpy(r.b+i*e, (const u8*)mem+i*e, e)) }
        else if (op == 0x2e || op == 0x2f) { if (!mem) return 0; int e = op == 0x2e ? 4 : 8; Vx s; __builtin_memcpy(s.b, c->x[reg], 32); L(n/e, if (a.b[i*e+e-1] & 0x80) __builtin_memcpy((u8*)mem+i*e, s.b+i*e, e)) return 1; }
        else if (op == 0x38) L(n, r.b[i] = a.sb[i] < b.sb[i] ? a.b[i] : b.b[i]) else if (op == 0x39) L(n/4, r.d[i] = a.sd[i] < b.sd[i] ? a.d[i] : b.d[i])
        else if (op == 0x3a) L(n/2, r.w[i] = a.w[i] < b.w[i] ? a.w[i] : b.w[i]) else if (op == 0x3b) L(n/4, r.d[i] = a.d[i] < b.d[i] ? a.d[i] : b.d[i])
        else if (op == 0x3c) L(n, r.b[i] = a.sb[i] > b.sb[i] ? a.b[i] : b.b[i]) else if (op == 0x3d) L(n/4, r.d[i] = a.sd[i] > b.sd[i] ? a.d[i] : b.d[i])
        else if (op == 0x3e) L(n/2, r.w[i] = a.w[i] > b.w[i] ? a.w[i] : b.w[i]) else if (op == 0x3f) L(n/4, r.d[i] = a.d[i] > b.d[i] ? a.d[i] : b.d[i])
        else if (op == 0x40) L(n/4, r.d[i] = a.d[i] * b.d[i])
        else if (op == 0x41) { int m = 0; L(8, if (b.w[i] < b.w[m]) m = i) r.w[0] = b.w[m]; r.w[1] = m; }
        else return 0;
    } else if (map == 3 && pp == 1) {
        if (op == 0x00 || op == 0x01) L(4, r.q[i] = b.q[imm >> 2*i & 3])
        else if (op == 0x02 || op == 0x0c) L(n/4, r.d[i] = imm >> i & 1 ? b.d[i] : a.d[i]) else if (op == 0x0d) L(n/8, r.q[i] = imm >> i & 1 ? b.q[i] : a.q[i]) else if (op == 0x0e) L(n/2, r.w[i] = imm >> (i & 7) & 1 ? b.w[i] : a.w[i])
        else if (op == 0x04) L(n/4, r.d[i] = b.d[(i & ~3) + (imm >> 2*(i & 3) & 3)]) else if (op == 0x05) L(n/8, r.q[i] = b.q[(i & ~1) + (imm >> i & 1)])
        else if (op == 0x06 || op == 0x46) L(2, int k = imm >> 4*i; Vx *s = k & 2 ? &b : &a; if (!(k & 8)) { r.q[2*i] = s->q[2*(k&1)]; r.q[2*i+1] = s->q[2*(k&1)+1]; })
        else if (IN(op,0x08,0x0b)) { int m = imm & 4 ? 0 : imm & 3; if (op == 0x08) L(n/4, r.f[i] = arred(b.f[i], m)) else if (op == 0x09) L(n/8, r.df[i] = arred(b.df[i], m)) else { r = a; __builtin_memset(r.b+16, 0, 16); if (op == 0x0a) r.f[0] = arred(b.f[0], m); else r.df[0] = arred(b.df[0], m); } }
        else if (op == 0x0f) L(n, int j = (i & 15) + imm, k = i & ~15; r.b[i] = j < 16 ? b.b[k+j] : j < 32 ? a.b[k+j-16] : 0)
        else if (IN(op,0x14,0x17) || op == 0x19 || op == 0x39) { Vx s; __builtin_memcpy(s.b, c->x[reg], 32);
            if (op == 0x19 || op == 0x39) { if (mem) __builtin_memcpy((void*)mem, s.b + 16*(imm&1), 16); else { __builtin_memcpy(c->x[rm], s.b + 16*(imm&1), 16); c->x[rm][2] = c->x[rm][3] = 0; } return 1; }
            int e = op == 0x14 ? 1 : op == 0x15 ? 2 : op == 0x17 ? 4 : W ? 8 : 4; u64 x = ler_m(s.b + e*(imm & (16/e - 1)), e); if (mem) __builtin_memcpy((void*)mem, &x, e); else c->r[rm] = x; return 1; }
        else if (op == 0x18 || op == 0x38) { r = a; __builtin_memcpy(r.b + 16*(imm&1), b.b, 16); }
        else if (op == 0x20 || op == 0x22) { r = a; int e = op == 0x20 ? 1 : W ? 8 : 4; __builtin_memcpy(r.b + e*(imm & (16/e - 1)), b.b, e); __builtin_memset(r.b+16, 0, 16); }
        else if (op == 0x21) { r = a; r.d[imm >> 4 & 3] = b.d[mem ? 0 : imm >> 6 & 3]; L(4, if (imm >> i & 1) r.d[i] = 0) __builtin_memset(r.b+16, 0, 16); }
        else if (op == 0x40) L(n/16, float s = 0, p[4]; for (int j = 0; j < 4; j++) p[j] = imm >> (4+j) & 1 ? a.f[4*i+j] * b.f[4*i+j] : 0; s = (p[0]+p[1]) + (p[2]+p[3]); for (int j = 0; j < 4; j++) r.f[4*i+j] = imm >> j & 1 ? s : 0)
        else if (op == 0x42) L(n/2, int k = i & ~7, j = i & 7, h = imm >> (l && k ? 3 : 0); int ai = k*2 + (h >> 2 & 1)*4 + j, bi = k*2 + (h & 3)*4; unsigned t = 0; for (int m = 0; m < 4; m++) t += a.b[ai+m] > b.b[bi+m] ? a.b[ai+m]-b.b[bi+m] : b.b[bi+m]-a.b[ai+m]; r.w[i] = t)
        else if (op == 0x4a || op == 0x4b || op == 0x4c) return 0;
        else return 0;
    } else return 0;
    if (!l) __builtin_memset(r.b+16, 0, 16);
    __builtin_memcpy(c->x[dst], r.b, 32); return 1;
}
#undef L
#undef IN
#undef OPF
