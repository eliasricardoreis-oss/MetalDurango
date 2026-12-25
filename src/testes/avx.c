/* x86: gera vetores com a CPU real e compara. ARM64: compara com os vetores gravados. */
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include "../cpu.h"
#define CASOS(X) X("vmovaps %ymm1,%ymm0") X("vmovups (%rsi),%ymm0") X("vmovups %ymm1,(%rsi)") X("vmovdqa (%rsi),%xmm0") X("vmovdqu %ymm2,(%rsi)") \
 X("vxorps %ymm2,%ymm1,%ymm0") X("vxorpd %xmm2,%xmm1,%xmm0") X("vpxor (%rsi),%ymm1,%ymm0") X("vaddps %ymm2,%ymm1,%ymm0") X("vaddps %xmm2,%xmm1,%xmm0") \
 X("vsubps (%rsi),%ymm1,%ymm0") X("vmulps %ymm2,%ymm1,%ymm0") X("vdivps %ymm2,%ymm1,%ymm0") X("vaddss %xmm2,%xmm1,%xmm0") X("vmulss (%rsi),%xmm1,%xmm0") \
 X("vmovss (%rsi),%xmm0") X("vmovsd %xmm2,%xmm1,%xmm0") X("vbroadcastss (%rsi),%ymm0") X("vbroadcastss (%rsi),%xmm0") X("vzeroupper") \
 X("vextractf128 $1,%ymm1,%xmm0") X("vextractf128 $1,%ymm2,(%rsi)") X("vinsertf128 $1,%xmm2,%ymm1,%ymm0") X("vinsertf128 $0,(%rsi),%ymm1,%ymm0")
typedef struct { char nome[48]; unsigned char cod[16]; int n; float ent[32], sai[32]; } T;   /* 3 ymm + 32 bytes de memoria */
#ifdef __x86_64__
#define A(s) __asm__(".pushsection .rodata\n1: " s "\n2:\n.popsection"); { const unsigned char *i, *f; __asm__("lea 1b(%%rip),%0; lea 2b(%%rip),%1" : "=r"(i), "=r"(f)); add(s, i, f - i); }
static T t[64]; static int nt;
static void add(const char *s, const unsigned char *cod, int n) {
    T *x = &t[nt++]; snprintf(x->nome, 48, "%s", s); memcpy(x->cod, cod, n); x->n = n;
    for (int k = 0; k < 32; k++) x->ent[k] = (k + 1) * (k & 1 ? -0.75f : 1.5f) + nt;
    static const unsigned char antes[] = {0xc5,0xfc,0x10,0x07, 0xc5,0xfc,0x10,0x4f,0x20, 0xc5,0xfc,0x10,0x57,0x40};
    static const unsigned char depois[] = {0xc5,0xfc,0x11,0x07, 0xc5,0xfc,0x11,0x4f,0x20, 0xc5,0xfc,0x11,0x57,0x40, 0xc3};
    unsigned char *m = mmap(0, 4096, 7, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0), *p = m;
    memcpy(p, antes, sizeof antes); p += sizeof antes; memcpy(p, cod, n); p += n; memcpy(p, depois, sizeof depois);
    memcpy(x->sai, x->ent, sizeof x->ent); ((void(*)(float*, float*))m)(x->sai, x->sai + 24); munmap(m, 4096);
}
#endif
int main(int argc, char **argv) {
#ifdef __x86_64__
    CASOS(A)
    FILE *f = fopen(argv[1], "wb"); fwrite(t, sizeof *t, nt, f); fclose(f);
#else
    static T t[64]; FILE *f = fopen(argv[1], "rb"); int nt = fread(t, sizeof *t, 64, f); fclose(f);
#endif
    int falhas = 0;
    for (int i = 0; i < nt; i++) {
        static CPU c; float mem[32]; memcpy(mem, t[i].ent, sizeof mem); memset(&c, 0, sizeof c);
        for (int r = 0; r < 3; r++) memcpy(c.x[r], mem + 8*r, 32);
        c.r[6] = (u64)(mem + 24); c.ip = (u64)t[i].cod; passo(&c);
        for (int r = 0; r < 3; r++) memcpy(mem + 8*r, c.x[r], 32);
        if (c.erro || c.ip != (u64)t[i].cod + t[i].n || memcmp(mem, t[i].sai, sizeof mem)) { printf("FALHOU %s (erro %x)\n", t[i].nome, c.erro); falhas++; }
    }
    printf("%d/%d iguais a CPU real\n", nt - falhas, nt); return falhas != 0;
}
