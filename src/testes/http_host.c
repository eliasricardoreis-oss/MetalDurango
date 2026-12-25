#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
static unsigned long long ns(int i) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec*1000000000ULL + t.tv_nsec; }
#define clock_gettime_nsec_np(i) ns(i)
#define HOST_HTTP
#include "../cpu.h"
#include "../pe.h"
static int falha; static char visto[64];
static void host_http(Req *r) { snprintf(visto, 64, "%s %llu %.*s", r->met, r->ncorpo, (int)r->ncorpo, r->corpo ? (char*)r->corpo : "");
    r->erro = falha; r->status = 200; r->resp = (u8*)"ola do servidor"; r->nresp = 15; r->estado = H_PRONTO; }
static void host_http_cancelar(Req *r) {}
extern char _bin[]; static unsigned char cod[4096];
int main(void) {
    FILE *f = fopen("/tmp/g.bin", "rb"); size_t n = fread(cod, 1, sizeof cod, f); fclose(f); assert(n);
    u64 off[5]; FILE *s = fopen("/tmp/g.sym", "r"); for (int i = 0; i < 5; i++) assert(fscanf(s, "%llx", &off[i]) == 1); fclose(s);
    for (falha = 0; falha < 2; falha++) for (int post = 0; post < 2; post++) {
        pe.nmod = 0; fechar_pe(); pe.vivo = 1; pe.nmod = 1; pe.mod[0].img = cod; pe.mod[0].tam = sizeof cod; nth = 1; cur = 0; nob = 1; memset(tds, 0, sizeof tds); tds[0].vivo = 1; tds[0].id = 1;
        static u64 vcb[8], vst[4], cb[16], st[1]; u64 B = (u64)cod;
        vcb[3] = B+off[1]; vcb[4] = B+off[0]; vcb[5] = B+off[1]; vcb[6] = B+off[2]; vcb[7] = B+off[3]; vst[3] = B+off[4];
        memset(cb, 0, sizeof cb); cb[0] = (u64)vcb; st[0] = (u64)vst;
        static unsigned short m[] = {'P','O','S','T',0}, u[] = {'h','t','t','p',':','/','/','x',0};
        com("http"); u64 x = http_novo(pe.com_vt); assert(x);
        CPU *c = &pe.c; c->r[4] = (u64)(pe.pilha + 1000); push(c, 0); c->r[2] = (u64)m; c->r[8] = (u64)u; c->r[9] = (u64)cb; assert(http_metodo(x, 3));
        push(c, API_BASE + 16*FIM_THREAD); c->r[2] = post ? (u64)st : 0; c->r[8] = post ? 5 : 0; assert(http_metodo(x, 4));
        for (int i = 0; i < 50 && !cb[4]; i++) { if (!pe.vivo) pe.vivo = 1; rodar(); }
        printf("msg=[%s] passo=%d estado=%d\n", pe.msg, reqs[0].passo, reqs[0].estado);
        printf("falha=%d post=%d pedido=[%s] status=%llu erro=%llx n=%llu txt=%s\n", falha, post, visto, cb[1], cb[2], cb[3], (char*)&cb[5]);
        assert(cb[4] && (falha ? cb[2] == 0x80072ee7 : cb[1] == 200 && cb[3] == 15));
    }
    puts("OK");
}
