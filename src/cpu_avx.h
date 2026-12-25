/* cpu_avx.h: subconjunto VEX (AVX). y[i] = YMMi; os 128 bits de baixo sao o XMMi */
#ifndef CPU_AVX_H
#define CPU_AVX_H
typedef struct { int map, pp, op, l, reg, v, rm, imm; void *mem; } VEX;   /* mem == 0: rm e registrador */
static int avx_exec(unsigned long long y[16][4], const VEX *i);             /* 0 = nao suportada */
static int avx_tem_imm(int map, int op) { return map == 3 || (map == 1 && (op == 0xc6 || op == 0x70 || op == 0xc2 || (op >= 0x71 && op <= 0x73) || op == 0xc4 || op == 0xc5)); }
#endif
