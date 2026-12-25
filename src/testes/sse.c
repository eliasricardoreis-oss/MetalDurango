/* compara o interpretador com o processador real */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include "../cpu.h"
static u8 *cod;
int main(void) {
    cod = mmap(0, 4096, 7, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0); static const int ops[] = {0x63,0x64,0x65,0x66,0x67,0x6b,0xd1,0xd2,0xd3,0xd4,0xd5,0xd8,0xd9,0xda,0xdb,0xdc,0xdd,0xde,0xdf,0xe0,0xe1,0xe2,0xe3,0xe4,0xe5,0xe6,0xe8,0xe9,0xea,0xeb,0xec,0xed,0xee,0xef,0xf1,0xf2,0xf3,0xf4,0xf5,0xf6,0xf8,0xf9,0xfa,0xfb,0xfc,0xfd,0xfe};
    int falhas = 0, total = 0; srand(1);
    /* SSE: movdqu xmm0,[rdi]; movdqu xmm1,[rdi+16]; OP; movdqu [rdi],xmm0; ret */
    struct { int pre, op, imm; } t[80]; int n = 0;
    for (unsigned i = 0; i < sizeof ops/sizeof *ops; i++) t[n].pre = 0x66, t[n].op = ops[i], t[n++].imm = -1;
    for (int k = 0; k < 8; k++) t[n].pre = 0, t[n].op = 0xc2, t[n++].imm = k;
    t[n].pre = 0, t[n].op = 0x5b, t[n++].imm = -1; t[n].pre = 0xf3, t[n].op = 0x5b, t[n++].imm = -1; t[n].pre = 0x66, t[n].op = 0x5b, t[n++].imm = -1;
    for (int i = 0; i < n; i++) for (int v = 0; v < 500; v++, total++) {
        u8 d[32], e[32]; for (int k = 0; k < 32; k++) d[k] = rand();
        if (v & 1) { memset(d+16, 0, 8); d[16] = rand() % 70; }
        if (t[i].op == 0xc2 || t[i].op == 0x5b || t[i].op == 0xe6) { float f[8]; double g[2] = {rand()%1000/7.0-70, rand()%1000/3.0}; for (int k = 0; k < 8; k++) f[k] = rand()%8 - 3.5f; if (t[i].op == 0xe6) memcpy(d+16, g, 16); else if (!(t[i].op == 0x5b && !t[i].pre)) memcpy(d, f, 32); }
        u8 *p = cod; memcpy(p, "\xf3\x0f\x6f\x07\xf3\x0f\x6f\x4f\x10", 9); p += 9; if (t[i].pre) *p++ = t[i].pre; *p++ = 0x0f; *p++ = t[i].op; *p++ = 0xc1; if (t[i].imm >= 0) *p++ = t[i].imm; memcpy(p, "\xf3\x0f\x7f\x07\xc3", 5);
        memcpy(e, d, 32); ((void(*)(u8*))cod)(e);
        static u64 pilha[64]; CPU c = {0}; c.r[7] = (u64)d; c.r[4] = (u64)(pilha+32); pilha[32] = 0; c.ip = (u64)cod;
        while (c.ip && !c.erro) passo(&c);
        if (c.erro || memcmp(d, e, 16)) { if (!falhas++ || v < 2) printf("difere: %02x 0f %02x imm=%d erro=%x\n", t[i].pre, t[i].op, t[i].imm, c.erro); break; }
    }
    /* SHLD/SHRD 32 e 64 bits */
    for (int v = 0; v < 4000; v++, total++) {
        int w = v & 1, op = v & 2 ? 0xac : 0xa4; unsigned long long a = (u64)rand()*rand()*7, b = (u64)rand()*rand()*13; u8 *p = cod;
        memcpy(p, "\x48\x89\xf8", 3); p += 3; if (w) *p++ = 0x48; *p++ = 0x0f; *p++ = op; *p++ = 0xf0; *p++ = 1 + rand() % (w ? 63 : 31); *p++ = 0xc3;
        u64 real = ((u64(*)(u64,u64))cod)(a,b); static u64 pilha[64]; CPU c = {0}; c.r[7] = a; c.r[6] = b; c.r[4] = (u64)(pilha+32); pilha[32] = 0; c.ip = (u64)cod;
        while (c.ip && !c.erro) passo(&c);
        if (c.erro || c.r[0] != real) { if (falhas++ < 10) puts("difere: shld/shrd"); }
    }
    /* o prefetch da tela: 0f 18 84 11 disp32 */
    { static u8 k[] = {0x0f,0x18,0x84,0x11,0,1,0,0,0xc3}; static u64 pilha[64]; CPU c = {0}; c.r[4] = (u64)(pilha+32); c.ip = (u64)k; passo(&c); if (c.erro || c.ip != (u64)k+8) falhas++; }
    printf("%d casos, %d falhas\n", total, falhas); return falhas != 0;
}
