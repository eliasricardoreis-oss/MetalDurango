#ifdef __linux__
#include <stdlib.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <dirent.h>
#include <sys/stat.h>
static unsigned long long ns(int i) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec*1000000000ULL + t.tv_nsec; }
#define clock_gettime_nsec_np(i) ns(i)
static const char *ult[8]; static unsigned nu;
#define TRACE(x) (ult[nu++ % 8] = (x))
static unsigned long long hist[32][2]; static unsigned nh;
#define PASSO() (hist[nh%32][0] = pe.c.ip, hist[nh%32][1] = pe.c.r[4], nh++)
#define HOST_HTTP
#include "../cpu.h"
#include "../pe.h"
static void host_http(Req *r) { static const char j[] = "{\"applicationSettings\":{}}"; r->status = 200; r->erro = 0; r->resp = (u8*)j; r->nresp = sizeof j - 1; strcpy(r->hresp, "Content-Type: application/json\r\n"); r->estado = H_PRONTO; }
static void host_http_cancelar(Req *r) {}
static unsigned char *ler(const char *p, long *n) { FILE *f = fopen(p, "rb"); if (!f) exit(2); fseek(f,0,SEEK_END); *n = ftell(f); rewind(f); unsigned char *b = malloc(*n); fread(b,1,*n,f); fclose(f); return b; }
#include <signal.h>
#include <unistd.h>
static void onde(void) { for (int m = 0; m < pe.nmod; m++) if (pe.c.ip >= (u64)pe.mod[m].img && pe.c.ip < (u64)pe.mod[m].img + pe.mod[m].tam) printf("em %s+0x%llx\n", pe.mod[m].nome, pe.c.ip - (u64)pe.mod[m].img); }
static void segv(int s) { const u8 *p = (const u8*)pe.c.ip; printf("SEGV apos %llu instrucoes; bytes %02x %02x %02x %02x\n", pe.c.n, p[0],p[1],p[2],p[3]); onde(); printf("ultimas APIs:"); for (unsigned k = nu > 8 ? nu-8 : 0; k < nu; k++) printf(" %s", ult[k%8]); puts(""); fflush(stdout); _exit(0); }
static void pastas(const char *raiz, const char *rel) { char p[1024], r[768]; snprintf(p, 1024, "%s/%s", raiz, rel); DIR *d = opendir(p); if (!d) return; struct dirent *e;
  while ((e = readdir(d))) { if (e->d_name[0] == '.') continue; snprintf(r, 768, "%s/%s", rel, e->d_name); snprintf(p, 1024, "%s/%s", raiz, r); struct stat st; stat(p, &st);
    if (S_ISDIR(st.st_mode)) pastas(raiz, r); else { long n; unsigned char *b = ler(p, &n); arq_guardar(r, b, n); free(b); } } closedir(d); }
int main(int c, char **v) {
    { const char *q[] = {"shaders","content","ExtraContent","PlatformContent"}; for (int i = 0; i < 4; i++) pastas(v[1], q[i]); }
    signal(SIGSEGV, segv); signal(SIGFPE, segv); setvbuf(stdout,0,_IOLBF,0);
    long n; char p[512]; const char *d[] = {"ucrtbase.dll","vcruntime140.dll","msvcp140.dll","vccorlib140.dll"};
    for (int i = 0; i < 4; i++) { snprintf(p, 512, "%s/%s", v[1], d[i]); unsigned char *b = ler(p, &n); guardar_dll(d[i], b, n); free(b); }
    snprintf(p, 512, "%s/XboxClient.exe", v[1]); unsigned char *e = ler(p, &n); carregar(e, n);
    printf("modulos=%d faltam=%d: %s\n", pe.nmod, pe.nfalta, pe.faltam);
    for (int i = 0; i < 20000 && pe.vivo; i++) { rodar(); struct timespec w = {0, 1000000}; nanosleep(&w, 0); }
    printf("threads=%d:", nth); for (int i = 0; i < nth; i++) { u64 ip = i == cur ? pe.c.ip : tds[i].c.ip; if (ip >= API_BASE && ip < API_BASE + 16*(u64)pe.napi) printf(" %d:%s", tds[i].vivo, pe.api[(ip-API_BASE)/16]); else printf(" %d:codigo", tds[i].vivo); } puts("");
    for (unsigned k = nh > 12 ? nh-12 : 0; k < nh; k++) { u64 ip = hist[k%32][0]; int m = 0; while (m < pe.nmod && !(ip >= (u64)pe.mod[m].img && ip < (u64)pe.mod[m].img + pe.mod[m].tam)) m++; const u8 *p = (u8*)ip; printf("  %s+%llx: %02x %02x %02x %02x %02x %02x %02x  rsp=%llx\n", m < pe.nmod ? pe.mod[m].nome : "?", m < pe.nmod ? ip-(u64)pe.mod[m].img : ip, p[0],p[1],p[2],p[3],p[4],p[5],p[6], hist[k%32][1]); }
    printf("arquivos %d aberto=%s faltou=%s\n", nvfs, arq_ok, arq_falta); printf("url: %s\n", pe.url); printf("instrucoes=%llu\n%s\nwinrt: %s passo %d\n", pe.c.n, pe.msg, pe.winrt, pe.app_passo);
    for (int m = 0; m < pe.nmod; m++) if (pe.c.ip >= (u64)pe.mod[m].img && pe.c.ip < (u64)pe.mod[m].img + pe.mod[m].tam) printf("em %s+0x%llx\n", pe.mod[m].nome, pe.c.ip - (u64)pe.mod[m].img);
}
