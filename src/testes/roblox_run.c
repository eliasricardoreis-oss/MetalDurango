/* roda o XboxClient.exe de verdade: ./run <pasta do pacote> [quadros] */
#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <time.h>
#include <dirent.h>
#include <signal.h>
#include <sys/stat.h>
static unsigned long long ns(int i) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec*1000000000ULL + t.tv_nsec; }
#define clock_gettime_nsec_np(i) ns(i)
#define HOST_HTTP
#include "../msl.h"
#include "../cpu.h"
#include "../pe.h"
static int npedidos;
static void host_http(Req *r) { fprintf(stderr, "HTTP %s %s\n", r->met, r->url); npedidos++;
    static char js[] = "{\"applicationSettings\":{}}"; r->erro = !strstr(r->url, "clientsettings"); r->status = 200; r->resp = (u8*)js; r->nresp = sizeof js - 1; r->estado = H_PRONTO; }
static void host_http_cancelar(Req *r) {}
static u8 *ler_arq(const char *p, size_t *n) { FILE *f = fopen(p, "rb"); if (!f) return 0; fseek(f, 0, SEEK_END); *n = ftell(f); rewind(f); u8 *d = malloc(*n + 1); fread(d, 1, *n, f); fclose(f); return d; }
static int raiz_len;
static void andar(const char *d) { DIR *x = opendir(d); if (!x) return; struct dirent *e; while ((e = readdir(x))) { if (e->d_name[0] == '.') continue; char p[1024]; snprintf(p, sizeof p, "%s/%s", d, e->d_name); struct stat s; stat(p, &s);
    if (S_ISDIR(s.st_mode)) andar(p); else if (s.st_size < 64u<<20 && !strcasestr(p, ".exe") && !strcasestr(p, ".dll")) { size_t n; u8 *b = ler_arq(p, &n); arq_guardar(p + raiz_len, b, n); free(b); } } closedir(x); }
static void caiu(int s) { fprintf(stderr, "SEGFAULT no emulador: ip=%llx exe+%llx bytes %02x %02x %02x %02x\n", pe.c.ip, pe.c.ip - (u64)pe.mod[0].img, ((u8*)pe.c.ip)[0], ((u8*)pe.c.ip)[1], ((u8*)pe.c.ip)[2], ((u8*)pe.c.ip)[3]);
    for (int i = 0; i < 16; i++) fprintf(stderr, "r%d=%llx ", i, pe.c.r[i]); for (int i = 0; i < pe.nmem; i++) { u64 *p = (u64*)pe.mem[i]; if (p[1] == 31 && pe.c.r[0] - (u64)p < p[0] + (1u<<20)) fprintf(stderr, "\nbloco %llx tam %llu", (u64)(p+2), p[0]); } fprintf(stderr, "\n");
    for (int i = 0; i < pe.nmod; i++) if (pe.c.ip - (u64)pe.mod[i].img < pe.mod[i].tam) fprintf(stderr, "  em %s+%llx winrt=%s\n", pe.mod[i].nome, pe.c.ip - (u64)pe.mod[i].img, pe.winrt); _exit(3); }
int main(int argc, char **v) {
    signal(SIGSEGV, caiu); signal(SIGBUS, caiu); setvbuf(stdout, 0, _IOLBF, 0);
    char m[600], p[900]; snprintf(m, sizeof m, "%s/Mount", v[1]); raiz_len = strlen(m) + 1; andar(m);
    const char *dl[] = {"vccorlib140.dll", "vcruntime140.dll", "ucrtbase.dll", "msvcp140.dll"}; const char *nm[] = {"vccorlib140.DLL", "VCRUNTIME140.dll", "ucrtbase.dll", "MSVCP140.dll"};
    for (int i = 0; i < 4; i++) { snprintf(p, sizeof p, "%s/EmbeddedXvd/Windows/System32/%s", v[1], dl[i]); size_t n; u8 *d = ler_arq(p, &n); if (!d) { printf("falta %s\n", p); return 1; } guardar_dll(nm[i], d, n); free(d); }
    snprintf(p, sizeof p, "%s/XboxClient.exe", m); size_t n; u8 *d = ler_arq(p, &n); int ok = carregar(d, n); soltar_dlls(); printf("carregou=%d arquivos=%d msg=%s\n", ok, nvfs, pe.msg);
    int q = argc > 2 ? atoi(v[2]) : 3000; unsigned long long t0 = ns(0); int i;
    for (i = 0; i < q && pe.vivo && ns(0) - t0 < 100e9; i++) rodar();
    printf("quadros=%d vivo=%d draws=%u instr=%llu mi http=%d\nmsg=%s\nwinrt=%s\nd3d=%s\nfalta_arq=%s\nthreads=%d\n", i, pe.vivo, n_draw, pe.c.n/1000000, npedidos, pe.msg, pe.winrt, d3d_ult, arq_falta, nth);
}
