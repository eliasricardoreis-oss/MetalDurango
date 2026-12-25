/* cada forma VEX do XboxClient.exe (../formas.txt) no processador real e no interpretador */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <setjmp.h>
#include <sys/mman.h>
#include <stddef.h>
#include "../cpu.h"
typedef struct { u8 y[16][32]; u64 g[4], fl; u8 mem[64]; } E;
static sigjmp_buf j; static void s(int x) { siglongjmp(j, 1); }
int main(void) {
    u8 *cod = mmap(0, 4096, 7, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0); struct sigaction sa = {0}; sa.sa_handler = s; sa.sa_flags = SA_NODEFER; sigaction(SIGSEGV,&sa,0); sigaction(SIGILL,&sa,0); sigaction(SIGBUS,&sa,0); sigaction(SIGFPE,&sa,0);
    static char visto[1<<16]; char ln[512]; int casos = 0, ruins = 0, pulos = 0; FILE *f = fopen("../formas.txt", "r");
    while (fgets(ln, sizeof ln, f)) {
        char hex[64]; unsigned long long end; int cnt; if (sscanf(ln, "%llx %d %63[0-9a-f]|", &end, &cnt, hex) != 3) continue;
        u8 k[16]; int len = strlen(hex)/2; for (int i = 0; i < len; i++) { unsigned v; sscanf(hex+2*i, "%2x", &v); k[i] = v; }
        if (k[0] != 0xc4 && k[0] != 0xc5) continue; int longo = k[0] == 0xc4, map = longo ? k[1] & 31 : 1, b2 = longo ? k[2] : k[1], op = k[longo ? 3 : 2], m = k[longo ? 4 : 3];
        int pp = b2 & 3, l = b2 >> 2 & 1, W = longo && b2 >> 7, mem = (m >> 6) != 3, grupo = map == 1 && op >= 0x71 && op <= 0x73, ext = grupo ? m >> 3 & 7 : 1;
        if (map > 3 || (map == 1 && op == 0x77)) continue; int key = (map | pp<<2 | l<<4 | W<<5 | mem<<6 | (grupo?ext:0)<<7) << 8 | op; if (visto[key & 0xffff]++) continue;
        int semv = 0; /* formas sem operando vvvv */
        u8 ins[8]; int n = 0; int vv = 2; { static const u8 s1[] = {0x10,0x11,0x28,0x29,0x2b,0x6f,0x7f,0x70,0x50,0xd7,0xc5,0x5b,0x17,0x13,0xae,0x6e,0x7e,0xd6,0xe7,0x2c,0x2d,0x2e,0x2f,0xe6};
          if (map == 1) { for (unsigned i = 0; i < sizeof s1; i++) if (op == s1[i]) semv = 1; if ((op == 0x51 || op == 0x52 || op == 0x53 || op == 0x5a) && pp < 2) semv = 1; if ((op == 0x10 || op == 0x11) && pp >= 2 && !mem) semv = 0; if ((op == 0x12 || op == 0x16) && pp >= 2) semv = 1; if (op == 0x57) semv = 0; }
          if (map == 2 && ((op >= 0x17 && op <= 0x1e) || (op >= 0x20 && op <= 0x25) || (op >= 0x30 && op <= 0x35) || op == 0x58 || op == 0x59 || op == 0x5a || op == 0x78 || op == 0x79 || op == 0x41)) semv = 1;
          if (map == 3 && (op <= 0x01 || op == 4 || op == 5 || op == 8 || op == 9 || (op >= 0x14 && op <= 0x17) || op == 0x19 || op == 0x39 || op == 0x62 || op == 0x63 || op == 0x60 || op == 0x61 || op == 0xdf)) semv = 1; }
        if (semv) vv = 0;
        ins[n++] = 0xc4; ins[n++] = 0xe0 | map; ins[n++] = W<<7 | ((~vv & 15) << 3) | l<<2 | pp; ins[n++] = op; ins[n++] = (mem ? 0x07 : 0xc3) | (ext << 3); int ti = avx_tem_imm(map, op), blendv = map == 3 && op >= 0x4a && op <= 0x4c; int pi = n; if (ti) ins[n++] = 0;
        int falhou = 0;
        for (int t = 0; t < 60 && !falhou; t++) {
            static E a, r, e; for (int i = 0; i < sizeof a; i++) ((u8*)&a)[i] = rand();
            if (t & 1) for (int i = 0; i < 16; i++) for (int q = 0; q < 8; q++) { if ((i + t/2) & 1) { float v = (rand()%64 - 32) / 4.0f; memcpy(a.y[i]+4*q, &v, 4); } else if (q < 4) { double v = (rand()%64 - 32) / 4.0; memcpy(a.y[i]+8*q, &v, 8); } }
            if (t % 3 == 2) { memset(a.y[3]+1, 0, 15); memset(a.mem+1, 0, 15); a.y[3][0] = a.mem[0] = rand() % 70; memcpy(a.y[2], a.y[3], 8); }
            if (t & 1) memcpy(a.mem, a.y[3], 32);
            a.fl = 0; if (ti) ins[pi] = blendv ? 0x40 : (map == 1 && op == 0xc2) ? rand() % 8 : rand();
            u8 *p = cod; for (int i = 0; i < 16; i++) { u8 c[] = {0xc5, i < 8 ? 0xfe : 0x7e, 0x6f, 0x86 | (i&7)<<3, 0,0,0,0}; int d = 32*i; memcpy(c+4, &d, 4); memcpy(p, c, 8); p += 8; }
#define G(opc, r_, off) { u8 c[] = {0x48, opc, 0x86 | (r_)<<3, 0,0,0,0}; int d = off; memcpy(c+3, &d, 4); memcpy(p, c, 7); p += 7; }
            for (int i = 0; i < 4; i++) G(0x8b, i, 512 + 8*i)
            memcpy(p, "\x53\x48\x8d\xbe\x28\x02\x00\x00", 8); p += 1; { int d = (int)offsetof(E, mem); u8 c[] = {0x48,0x8d,0xbe,0,0,0,0}; memcpy(c+3, &d, 4); memcpy(p, c, 7); p += 7; }
            { u8 c[] = {0x53}; (void)c; } p = p; memcpy(p, "\x85\xe4", 2); p += 2;   /* test esp,esp: zf=0 cf=0 */
            memcpy(p, ins, n); p += n; *p++ = 0x9c; { u8 c[] = {0x8f,0x86,0,0,0,0}; int d = offsetof(E, fl); memcpy(c+2, &d, 4); memcpy(p, c, 6); p += 6; }
            for (int i = 0; i < 4; i++) G(0x89, i, 512 + 8*i)
            for (int i = 0; i < 16; i++) { u8 c[] = {0xc5, i < 8 ? 0xfe : 0x7e, 0x7f, 0x86 | (i&7)<<3, 0,0,0,0}; int d = 32*i; memcpy(c+4, &d, 4); memcpy(p, c, 8); p += 8; }
            memcpy(p, "\x5b\xc5\xf8\x77\xc3", 5);
            r = a; if (sigsetjmp(j, 1)) { pulos++; goto prox; } ((void(*)(u64, E*))cod)(0, &r); 
            e = a; static CPU c; memset(&c, 0, sizeof c); memcpy(c.x, e.y, 512); memcpy(c.r, e.g, 32); c.r[7] = (u64)e.mem; c.ip = (u64)ins; casos++;
            if (sigsetjmp(j, 1)) { falhou = 2; break; }
            passo(&c); if (c.erro) { falhou = 3; break; } memcpy(e.y, c.x, 512); memcpy(e.g, c.r, 32);
            int dif = memcmp(e.y, r.y, 512) || memcmp(e.g, r.g, 32) || memcmp(e.mem, r.mem, 64) || (map == 2 && op == 0x17 && (c.zf != (r.fl>>6&1) || c.cf != (r.fl&1)));
            if (dif && ((map == 1 && (op == 0x52 || op == 0x53)))) { dif = 0; for (int i = 0; i < 8; i++) { float x, y; memcpy(&x, e.y[1]+4*i, 4); memcpy(&y, r.y[1]+4*i, 4); if (x != y && !(x != x && y != y) && __builtin_fabsf(x-y) > 0.001f*__builtin_fabsf(y)) dif = 1; } }
            if (dif && (t & 1) == 0 && (map == 1 && (op == 0x51 || (op >= 0x58 && op <= 0x5f) || op == 0x7c || op == 0x7d) || map == 3 && (op == 0x40 || op <= 0x0b && op >= 8))) dif = 0;   /* payload de NaN */
            if (dif) falhou = 1;
        }
    prox: if (falhou) { ruins++; printf("m%d pp%d op%02x l%d W%d mem%d %s: %s", map, pp, op, l, W, mem, falhou == 1 ? "difere" : falhou == 2 ? "segv" : "sem suporte", ln); }
    }
    printf("%d execucoes, %d formas com problema, %d puladas\n", casos, ruins, pulos);
}
