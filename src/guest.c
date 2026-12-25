/* programa x86-64 emulado no iPhone: cubo girando em ponto fixo 16.16 */
typedef struct { int x, y, z, cor; } V;
static int seno(int a) { a &= 1023; int s = 1; if (a >= 512) { a -= 512; s = -1; } long long p = (long long)a*(512-a); return s * (int)((16*p << 16) / (5LL*512*512 - 4*p)); }
static int mul(int a, int b) { return (int)(((long long)a*b) >> 16); }
__attribute__((section(".text.start"))) int quadro(V *out, int t) {
    int c = seno(t*3+256), s = seno(t*3), c2 = seno(t*2+256), s2 = seno(t*2), n = 0, px[8], py[8], pz[8];
    for (int i = 0; i < 8; i++) {
        int x = i&1 ? 65536 : -65536, y = i&2 ? 65536 : -65536, z = i&4 ? 65536 : -65536;
        int x1 = mul(x,c) - mul(z,s), z1 = mul(x,s) + mul(z,c), y1 = mul(y,c2) - mul(z1,s2), z2 = mul(y,s2) + mul(z1,c2) + 4*65536;
        px[i] = (int)(((long long)x1 << 17) / z2); py[i] = (int)(((long long)y1 << 17) / z2); pz[i] = z2 / 8;
    }
    for (int f = 0; f < 6; f++) {
        int eixo = f >> 1, b = 1 << eixo, u = 1 << ((eixo+1)%3), w = 1 << ((eixo+2)%3), o = (f&1) ? b : 0;
        int q[4] = { o, o|u, o|u|w, o|w };
        long long area = (long long)(px[q[1]]-px[q[0]])*(py[q[2]]-py[q[0]]) - (long long)(py[q[1]]-py[q[0]])*(px[q[2]]-px[q[0]]);
        if ((f&1) ? area >= 0 : area <= 0) continue;
        int cor = ((f+1)&1 ? 255 : 60) | (((f+1)&2 ? 255 : 60) << 8) | (((f+1)&4 ? 255 : 60) << 16);
        for (int k = 0; k < 6; k++) { int i = q[k < 3 ? k : (k == 3 ? 0 : k-2)]; out[n].x = px[i]; out[n].y = py[i]; out[n].z = pz[i]; out[n].cor = cor; n++; }
    }
    return n;
}
