#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <time.h>
static unsigned long long ns(int i) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec*1000000000ULL + t.tv_nsec; }
#define clock_gettime_nsec_np(i) ns(i)
#include "../msl.h"
#include "../cpu.h"
#include "../pe.h"
int main(int c, char **v) { static unsigned char b[1<<22]; FILE *f = fopen(v[1], "rb"); size_t n = fread(b, 1, sizeof b, f);
    carregar(b, n); for (int i = 0; i < 2000 && pe.vivo; i++) rodar();
    printf("era=%d draws=%u eventos=%d/%d exit=%llu msg=%s ultimo=%s faltam=%s\n", pe.era, n_draw, n_eventos, nev, pe.c.r[1], pe.msg, d3d_ult, pe.faltam);
    return !(n_draw == 6 && pe.c.r[1] == 42); }
