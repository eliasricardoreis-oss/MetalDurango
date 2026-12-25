#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
static unsigned long long ns(int i) { return 0; }
#define clock_gettime_nsec_np(i) ns(i)
#include "../msl.h"
#include "../vs.h"
#include "../ps.h"
#include "../cpu.h"
#include "../pe.h"
static u64 pil[64];
static u64 chama(u64 obj, int s, u64 a, u64 b, u64 d, u64 e5, u64 e6) {
    CPU *c = &pe.c; int k = 0; while (d3d_vt[k] != *(u64*)obj) k++; pil[5] = e5; pil[6] = e6; c->r[4] = (u64)pil; c->r[1] = obj; c->r[2] = a; c->r[8] = b; c->r[9] = d; d3d_metodo(k, s); return c->r[0]; }
int main(void) {
    pe.vivo = 1; u64 sw = d3d_swap(64, 32), bb = 0, buf = 0, q = 0; static unsigned iid[4];
    chama(sw, 9, 0, (u64)iid, (u64)&bb, 0, 0); assert(bb == d_back);
    static unsigned desc[6] = {16}; static float v[4] = {1,2,3,4}; static u64 ini[2]; ini[0] = (u64)v;
    chama(d_dev, 3, (u64)desc, (u64)ini, (u64)&buf, 0, 0); static u64 m[2]; chama(d_ctx, 14, buf, 0, 4, 0, (u64)m); assert(((float*)m[0])[3] == 4);
    static unsigned st = 16, off; static u64 vb[1]; vb[0] = buf; chama(d_ctx, 18, 0, 1, (u64)vb, (u64)&st, (u64)&off); chama(d_ctx, 24, 4, 0, 0, 0, 0); chama(d_ctx, 13, 3, 0, 0, 0, 0);
    assert(n_draw == 1 && est.vb[0] == (Obj*)buf && est.stride[0] == 16 && est.topo == 4);
    static unsigned g[4] = {0x54ec77fa}; u64 dx = 0, ad = 0, fac = 0, sw2 = 0; chama(d_dev, 0, (u64)g, (u64)&dx, 0, 0, 0); chama(dx, 7, (u64)&ad, 0, 0, 0, 0); chama(ad, 6, 0, (u64)&fac, 0, 0, 0);
    static unsigned sd[2] = {128, 72}; chama(fac, 16, d_dev, 0, (u64)sd, 0, (u64)&sw2); assert(sw2 && pe.larg == 128 && pe.vivo);
    assert(traduzir(vs_dxbc, 1)); assert(traduzir(ps_dxbc, 0)); puts(msl); puts("OK");
}
