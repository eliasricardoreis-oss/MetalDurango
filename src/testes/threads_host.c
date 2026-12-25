#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
static unsigned long long clock_gettime_nsec_np(int i) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec*1000000000ULL + t.tv_nsec; }
#define clock_gettime_nsec_np(i) clock_gettime_nsec_np(i)
#include "../cpu.h"
#include "../pe.h"
int main(int c, char **v) { static u8 b[1<<22]; FILE *f = fopen(v[1], "rb"); size_t n = fread(b, 1, sizeof b, f);
    carregar(b, n); for (int i = 0; i < 2000 && pe.vivo; i++) { rodar(); struct timespec t = {0, 1000000}; nanosleep(&t, 0); }
    printf("threads=%d eax=%llu msg=%s\n", nth, pe.c.r[1], pe.msg); return 0; }
