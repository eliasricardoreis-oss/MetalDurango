#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <time.h>
static unsigned long long clock_gettime_nsec_np(int i) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec*1000000000ULL + t.tv_nsec; }
#define clock_gettime_nsec_np(i) clock_gettime_nsec_np(i)
#include "../msl.h"
#include "../cpu.h"
#include "../pe.h"
int main(int c, char **v) { static unsigned char b[1<<22]; FILE *f = fopen(v[1], "rb"); size_t n = fread(b, 1, sizeof b, f);
    carregar(b, n); unsigned long long t = clock_gettime_nsec_np(4); int q = 0; while (pe.vivo && q < 100000) { rodar(); q++; }
    printf("quadros=%d (a 60 fps: %.1f s) cpu=%.2f s saida=%llu\n", q, q/60.0, (clock_gettime_nsec_np(4)-t)/1e9, pe.c.r[1]); return pe.c.r[1] != 42; }
