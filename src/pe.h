/* pe.h: carregador PE (exe + DLLs), APIs do Windows e um comeco de D3D11 */
extern void *calloc(unsigned long, unsigned long); extern void free(void*); extern int strcmp(const char*, const char*); extern int strcasecmp(const char*, const char*);
extern char *strstr(const char*, const char*); extern unsigned long strlen(const char*);
extern int snprintf(char*, unsigned long, const char*, ...);
#ifndef clock_gettime_nsec_np
#ifndef clock_gettime_nsec_np
extern u64 clock_gettime_nsec_np(int);
#endif
#endif
#define API_BASE 0xF000000000000000ULL
#define PROXIMO 999
#define COM 4096
static const char CONHECIDAS[] = " EtxRegister EtxUnregister EtxEventWrite EtxFillCommonFields_v7 AcpHalAllocateShapeContexts AcpHalCreate ApuIsVirtualAddressValid ApuMapVirtualAddress ApuFree ApuAlloc AcpHalReleaseShapeContexts BCryptCreateHash BCryptHashData BCryptFinishHash BCryptDestroyHash BCryptCloseAlgorithmProvider GetUserDefaultLocaleName GetSystemDefaultLocaleName GetUserGeoID GetGeoInfoW GetUserDefaultGeoName ExitProcess Sleep GetTickCount GetTickCount64 timeGetTime QueryPerformanceCounter QueryPerformanceFrequency VirtualAlloc VirtualFree HeapCreate HeapAlloc HeapReAlloc HeapFree GetProcessHeap malloc calloc realloc free memcpy memmove memset memcmp strlen strcmp GetModuleHandleA GetModuleHandleW LoadLibraryA GetProcAddress FreeLibrary DisableThreadLibraryCalls StretchDIBits GetDC ReleaseDC RegisterClassA RegisterClassW RegisterClassExA RegisterClassExW CreateWindowExA CreateWindowExW ShowWindow UpdateWindow PeekMessageA PeekMessageW TranslateMessage DispatchMessageA DispatchMessageW DefWindowProcA DefWindowProcW GetAsyncKeyState GetSystemMetrics InitializeCriticalSection InitializeCriticalSectionEx InitializeCriticalSectionAndSpinCount EnterCriticalSection LeaveCriticalSection DeleteCriticalSection TryEnterCriticalSection InitializeSRWLock AcquireSRWLockExclusive ReleaseSRWLockExclusive AcquireSRWLockShared ReleaseSRWLockShared InitializeSListHead SetUnhandledExceptionFilter UnhandledExceptionFilter GetLastError SetLastError GetCurrentProcess GetCurrentProcessId GetCurrentThreadId IsDebuggerPresent IsProcessorFeaturePresent CloseHandle TlsAlloc TlsSetValue TlsGetValue TlsFree FlsAlloc FlsSetValue FlsGetValue FlsFree EncodePointer DecodePointer GetSystemTimeAsFileTime OutputDebugStringA MessageBoxA D3D11CreateDeviceAndSwapChain D3D11CreateDevice CreateThread _beginthreadex ResumeThread ExitThread _endthreadex SleepEx InitializeConditionVariable WakeConditionVariable WakeAllConditionVariable SleepConditionVariableCS SleepConditionVariableSRW CreateEventA CreateEventW CreateSemaphoreA CreateSemaphoreW CreateMutexA CreateMutexW SetEvent ResetEvent ReleaseSemaphore ReleaseMutex WaitForSingleObject WaitForSingleObjectEx WaitForMultipleObjects WaitForMultipleObjectsEx ";
typedef struct { char nome[64]; u8 *img; u64 tam, entrada; } Mod;
typedef struct { CPU c; const char *api[2048]; int era; int ordem[24], nordem, app_passo; u64 com_vt, fonte, view, view_out, app_ret; char winrt[96], url[160]; int napi, vivo, larg, alt, nmod, init, nfalta, ntls; u64 total, tlsn[64], tlsz[64]; u8 *tlsini[64]; unsigned *tela; char msg[300], faltam[900]; void *mem[8192]; int nmem; Mod mod[24]; u64 vtls[64]; u8 teb[0x2000]; u64 pilha[131072]; } PE;
static PE pe;
static void http_limpar(void); static void d3d_limpar(void);
#include "win_threads.h"
static struct { char nome[64]; u8 *d; u64 n; } arqs[32]; static int narqs;
static u64 le(const u8 *p, int n) { return ler_m(p, n); }
static int falhar(const char *m, const char *x) { snprintf(pe.msg, sizeof pe.msg, "%s %s", m, x); pe.vivo = 0; return 0; }
static void guardar_dll(const char *nome, const void *d, u64 n) { if (narqs >= 32) return; snprintf(arqs[narqs].nome, 64, "%s", nome); arqs[narqs].d = calloc(1, n ? n : 1); __builtin_memcpy(arqs[narqs].d, d, n); arqs[narqs++].n = n; }
static void soltar_dlls(void) { while (narqs) free(arqs[--narqs].d); }
static u64 livres[32];
static u64 total_instr; static void eventos_limpar(void); static void fechar_pe(void) { http_limpar(); d3d_limpar(); eventos_limpar(); total_instr = 0; for (int i = 0; i < pe.nmem; i++) free(pe.mem[i]); for (int i = 0; i < pe.nmod; i++) free(pe.mod[i].img); free(pe.tela); __builtin_memset(&pe, 0, sizeof pe); __builtin_memset(livres, 0, sizeof livres); }
/* blocos por potencia de 2, tirados de pedacos grandes; cabecalho: tamanho, classe */
static u64 alocar(u64 n) {
    if (n > (256u<<20)) return 0; int k = 5; while ((1ULL << k) < n + 16) k++; u64 *p;
    if (livres[k]) { p = (u64*)livres[k]; livres[k] = p[0]; }
    else if (k <= 16) { static u8 *ped; static u64 resto; if (!pe.nmem) resto = 0; if (resto < (1ULL << k)) { if (pe.nmem >= 8192 || pe.total > (1350u<<20)) return 0; ped = calloc(1, 4<<20); if (!ped) return 0; pe.mem[pe.nmem++] = ped; pe.total += 4<<20; resto = 4<<20; } p = (u64*)ped; ped += 1ULL << k; resto -= 1ULL << k; }
    else {   /* bloco grande: tamanho exato (k = 31 marca isso), devolvido de verdade no liberar */
        u64 t = (n + 16 + 4095) & ~4095ULL; if (pe.nmem >= 8192 || pe.total + t > (1400u<<20)) return 0; p = calloc(1, t); if (!p) return 0; pe.mem[pe.nmem++] = p; pe.total += t; p[0] = n; p[1] = 31; return (u64)(p + 2); }
    __builtin_memset(p, 0, 1ULL << k); p[0] = n; p[1] = k; return (u64)(p + 2); }
static void liberar(u64 q) { if (!q) return; u64 *p = (u64*)q - 2; int k = p[1]; if (k == 31) { for (int i = 0; i < pe.nmem; i++) if ((void*)pe.mem[i] == (void*)p) { pe.total -= (p[0] + 16 + 4095) & ~4095ULL; pe.mem[i] = pe.mem[--pe.nmem]; free(p); break; } return; } if (k < 5 || k > 31) return; p[1] = 0; p[0] = livres[k]; livres[k] = (u64)p; }
static u64 exportado(Mod *m, const char *nome, u64 ord) {
    const u8 *op = m->img + le(m->img+0x3c,4) + 24; u64 e = le(op+112,4); if (!e) return 0; const u8 *x = m->img + e; u64 i = ord - le(x+16,4);
    if (nome) { u64 k = 0, nn = le(x+24,4); for (; k < nn && strcmp((char*)m->img + le(m->img+le(x+32,4)+4*k,4), nome); k++); if (k == nn) return 0; i = le(m->img+le(x+36,4)+2*k,2); }
    return i < le(x+20,4) ? (u64)m->img + le(m->img+le(x+28,4)+4*i,4) : 0;
}
static Mod *mapear(const char *nome, const u8 *f, u64 n) {
    if (n < 0x200 || le(f,2) != 0x5a4d) { falhar("arquivo nao e PE:", nome); return 0; }
    u64 nt = le(f+0x3c,4); if (nt + 0x108 > n || le(f+nt,4) != 0x4550 || le(f+nt+4,2) != 0x8664) { falhar("so PE de 64 bits (x64):", nome); return 0; }
    const u8 *op = f+nt+24, *sec = op + le(f+nt+20,2); u64 tam = le(op+56,4);
    if (pe.nmod >= 24 || tam < 0x1000 || tam > (256u<<20)) { falhar("imagem grande demais:", nome); return 0; }
    Mod *m = &pe.mod[pe.nmod++]; snprintf(m->nome, 64, "%s", nome); m->tam = tam; m->img = calloc(1, tam); if (!m->img) { falhar("sem memoria", ""); return 0; }
    __builtin_memcpy(m->img, f, le(op+60,4) <= n && le(op+60,4) <= tam ? le(op+60,4) : 0x200);
    for (int i = 0; i < (int)le(f+nt+6,2) && sec + 40*(i+1) <= f+n; i++) { const u8 *s = sec + 40*i; u64 va = le(s+12,4), sz = le(s+16,4), off = le(s+20,4); if (va + sz <= tam && off + sz <= n) __builtin_memcpy(m->img+va, f+off, sz); }
    u8 *g = m->img; u64 delta = (u64)g - le(op+24,8), rv = le(op+112+40,4), rs = le(op+112+44,4);
    if (!rs && (le(f+nt+22,2) & 1)) { falhar("sem tabela de relocacao:", nome); return 0; }
    for (u64 p = rv; p+8 <= rv+rs && p+8 <= tam;) { u64 pg = le(g+p,4), bl = le(g+p+4,4); if (bl < 8) break;
        for (u64 k = 8; k < bl; k += 2) { u64 e = le(g+p+k,2), a = pg + (e&0xfff); if ((e>>12) == 10 && a+8 <= tam) { u64 v = le(g+a,8) + delta; __builtin_memcpy(g+a, &v, 8); } } p += bl; }
    m->entrada = le(op+16,4) ? (u64)g + le(op+16,4) : 0;
    for (u64 d = le(op+112+8,4); d && d+20 <= tam && le(g+d+12,4); d += 20) {
        const char *dn = (char*)g + le(g+d+12,4); Mod *dep = 0;
        for (int i = 0; i < pe.nmod; i++) if (!strcasecmp(pe.mod[i].nome, dn)) dep = &pe.mod[i];
        for (int i = 0; !dep && i < narqs; i++) if (!strcasecmp(arqs[i].nome, dn)) { dep = mapear(dn, arqs[i].d, arqs[i].n); if (!dep) return 0; }
        u64 ilt = le(g+d,4), iat = le(g+d+16,4); if (!ilt) ilt = iat;
        for (; ilt+8 <= tam && iat+8 <= tam; ilt += 8, iat += 8) { u64 t = le(g+ilt,8); if (!t) break;
            const char *fn = t >> 63 ? 0 : (char*)g + t + 2; u64 v = dep ? exportado(dep, fn, t & 0xffff) : 0;
            if (!strcasecmp(dn, "d3d11_x.dll")) pe.era = 1;
            if (!v && fn && !strcmp(fn, "IID_IDXGIFactory2")) { v = alocar(16); __builtin_memcpy((void*)v, "\x1c\x3a\xc8\x50\x72\xe0\x48\x4c\x87\xb0\x36\x30\xfa\x36\xa6\xd0", 16); }
            if (!v && fn && !strcmp(fn, "IID_IDXGIDevice")) { v = alocar(16); __builtin_memcpy((void*)v, "\xfa\x77\xec\x54\x77\x13\xe6\x44\x8c\x32\x88\xfd\x5f\x44\xc8\x4c", 16); }   /* importacao de DADOS (GUID), nao de funcao */
            if (!v && fn && !strcmp(fn, "IID_IDXGIDevice1")) { v = alocar(16); __builtin_memcpy((void*)v, "\x0f\x97\xdb\x77\x76\x62\xba\x48\xba\x28\x07\x01\x43\xb4\x39\x2c", 16); }   /* importacao de DADOS (GUID), nao de funcao */
            if (!v) { if (pe.napi >= 2048) { falhar("importacoes demais", ""); return 0; } pe.api[pe.napi] = fn ? fn : "(ordinal)";
                char k[96]; snprintf(k, sizeof k, " %s ", pe.api[pe.napi]); if (!strstr(CONHECIDAS, k)) { int u = strlen(pe.faltam); if (pe.nfalta++ < 30) snprintf(pe.faltam+u, sizeof pe.faltam-u, "%s ", pe.api[pe.napi]); }
                v = API_BASE + 16*pe.napi++; }
            __builtin_memcpy(g+iat, &v, 8); } }
    u64 td = le(op+112+72,4);   /* TLS estatico */
    if (td && td+40 <= tam && pe.ntls < 64) { u64 ini = le(g+td,8), fim = le(g+td+8,8), idx = le(g+td+16,8), z = le(g+td+32,4); u64 b = alocar(fim-ini+z); if (b) { __builtin_memcpy((void*)b, (void*)ini, fim-ini); unsigned i = pe.ntls; __builtin_memcpy((void*)idx, &i, 4); pe.tlsini[pe.ntls] = (u8*)ini; pe.tlsn[pe.ntls] = fim-ini; pe.tlsz[pe.ntls] = fim-ini+z; pe.vtls[pe.ntls++] = b; } }
    if (m != &pe.mod[0]) pe.ordem[pe.nordem++] = m - pe.mod;   /* DllMain: dependencias primeiro */
    return m;
}
static void chamar_inicio(void) {   /* DllMain de cada DLL (dependencias primeiro), depois o .exe */
    CPU *c = &pe.c; int i = 0; while (!i && pe.init < pe.nordem) { int k = pe.ordem[pe.init++]; if (pe.mod[k].entrada) i = k; }
    c->r[4] = (u64)(pe.pilha + 130000) & ~15ULL;
    if (i > 0) { c->r[1] = (u64)pe.mod[i].img; c->r[2] = 1; c->r[8] = 0; push(c, API_BASE + 16*PROXIMO); c->ip = pe.mod[i].entrada; } else { push(c, 0); c->ip = pe.mod[0].entrada; }
}
static int carregar(const u8 *f, u64 n) {
    fechar_pe(); pe.vivo = 1; if (!mapear("exe", f, n) || !pe.vivo) { pe.vivo = 0; return 0; }
    CPU *c = &pe.c; c->teb = (u64)pe.teb; c->xcr0 = 7; u64 *t = (u64*)pe.teb; t[0x30/8] = c->teb; t[0x58/8] = (u64)pe.vtls; t[0x60/8] = c->teb + 0x1000; t[0x1010/8] = (u64)pe.mod[0].img;
    chamar_inicio(); __builtin_memset(tds, 0, sizeof tds); nth = 1; cur = 0; nob = 1; tds[0].vivo = 1; tds[0].id = 1; return 1;
}
static void sair(u64 r) { pe.c.r[0] = r; if (pe.vivo) pe.c.ip = pop(&pe.c); }
static void escrever(u64 p, u64 v) { if (p) __builtin_memcpy((void*)p, &v, 8); }
#include "win_threads.c"
extern int strncmp(const char*, const char*, unsigned long);
#include "vfs.h"
#include "hash.h"
#include "win_api.c"
#include "http.h"
#include "win_winrt.c"
#include "d3d.h"
static int chamar_api(const char *nm) {
    CPU *c = &pe.c; u64 a = c->r[1], b = c->r[2], d = c->r[8], r = 0, *sp = (u64*)c->r[4]; int parar = 0;
#define E(s) !strcmp(nm, s)
    if (E("ExitProcess")) falhar("o programa terminou sozinho", "");
    else if (E("GetTickCount") || E("GetTickCount64") || E("timeGetTime")) r = clock_gettime_nsec_np(4)/1000000;
    else if (E("QueryPerformanceCounter")) { escrever(a, clock_gettime_nsec_np(4)); r = 1; }
    else if (E("QueryPerformanceFrequency")) { escrever(a, 1000000000); r = 1; }
    else if (E("GetSystemTimeAsFileTime")) escrever(a, clock_gettime_nsec_np(0)/100 + 116444736000000000ULL);
    else if (E("VirtualAlloc")) r = a ? a : alocar(b);
    else if (E("malloc")) r = alocar(a); else if (E("calloc")) r = alocar(a*b); else if (E("HeapAlloc")) r = alocar(d);
    else if (E("realloc") || E("HeapReAlloc")) { u64 velho = E("realloc") ? a : d, n = E("realloc") ? b : c->r[9]; r = alocar(n); if (r && velho) { u64 t = ((u64*)velho)[-2]; __builtin_memcpy((void*)r, (void*)velho, t < n ? t : n); } }
    else if (E("memcpy") || E("memmove")) { __builtin_memmove((void*)a, (void*)b, d); r = a; }
    else if (E("memset")) { __builtin_memset((void*)a, b, d); r = a; }
    else if (E("memcmp")) r = __builtin_memcmp((void*)a, (void*)b, d);
    else if (E("strlen")) r = strlen((char*)a); else if (E("strcmp")) r = strcmp((char*)a, (char*)b);
    else if (E("GetModuleHandleA") || E("LoadLibraryA")) { r = a ? 0 : (u64)pe.mod[0].img; for (int i = 0; a && i < pe.nmod; i++) if (!strcasecmp(pe.mod[i].nome, (char*)a)) r = (u64)pe.mod[i].img; }
    else if (E("GetModuleHandleW")) r = (u64)pe.mod[0].img;
    else if (E("GetProcAddress")) { for (int i = 0; i < pe.nmod; i++) if ((u64)pe.mod[i].img == a) r = exportado(&pe.mod[i], b >> 16 ? (char*)b : 0, b); }
    else if (E("EncodePointer") || E("DecodePointer")) r = a;
    else if (E("GetCurrentProcess")) r = ~0ULL; else if (E("GetCurrentProcessId")) r = 1;
    else if (E("OutputDebugStringA")) snprintf(pe.msg, sizeof pe.msg, "log: %s", (char*)a);
    else if (E("MessageBoxA")) falhar("o programa mostrou:", (char*)b);
    else if (E("D3D11CreateDeviceAndSwapChain")) { const unsigned *sd = (const unsigned*)sp[8]; u64 sw = d3d_swap(sd ? sd[0] : 0, sd ? sd[1] : 0); escrever(sp[9], sw); escrever(sp[10], d_dev); escrever(sp[12], d_ctx); if (sp[11]) *(unsigned*)sp[11] = 0xb000; }
    else if (E("D3D11XCreateDeviceX")) { n_d3d_xcreate++; pe.era = 1; d3d_base(); escrever(b, d_dev); escrever(d, d_ctx); }
    else if (E("DXGIXPresentArray")) { n_present++; gpu_apresentar((Obj*)d_back); era_reiniciar_lote(); parar = 1; }
    else if (E("D3D11CreateDevice")) { d3d_base(); escrever(sp[8], d_dev); if (sp[9]) *(unsigned*)sp[9] = 0xb000; escrever(sp[10], d_ctx); }
    else if (E("StretchDIBits")) { const u8 *px = (const u8*)sp[10], *bi = (const u8*)sp[11]; int w = le(bi+4,4), h = (int)le(bi+8,4), baixo = h > 0; if (h < 0) h = -h;
        if (le(bi+14,2) != 32 || w < 1 || w > 4096 || h < 1 || h > 4096) falhar("StretchDIBits: so 32 bits", "");
        else { if (w != pe.larg || h != pe.alt) { free(pe.tela); pe.tela = calloc((u64)w*h, 4); pe.larg = w; pe.alt = h; }
            for (int y = 0; y < h; y++) __builtin_memcpy(pe.tela + (u64)y*w, px + (u64)(baixo ? h-1-y : y)*w*4, (u64)w*4); r = h; parar = 1; } }
    else if (E("GetDC") || E("GetProcessHeap") || E("HeapCreate") || E("RegisterClassA") || E("RegisterClassW") || E("RegisterClassExA") || E("RegisterClassExW") || E("CreateWindowExA") || E("CreateWindowExW")) r = 0x1234;
    else { char k[96]; snprintf(k, sizeof k, " %s ", nm); if (!strstr(CONHECIDAS, k)) falhar("API do Windows ainda nao existe:", nm);
        else if (strstr(" ReleaseDC ShowWindow UpdateWindow HeapFree VirtualFree FreeLibrary CloseHandle DisableThreadLibraryCalls InitializeCriticalSectionEx InitializeCriticalSectionAndSpinCount TryEnterCriticalSection ", k)) r = 1; }
    sair(r); return parar;
}
#ifndef TRACE
#define TRACE(n)
#endif
#ifndef PASSO
#define PASSO() ((void)0)
#endif
#ifndef ORCAMENTO_NS
#define ORCAMENTO_NS 13000000ULL
#endif
static void rodar(void) {
    CPU *c = &pe.c; if (!pe.vivo) return; int fatia = 0, ociosas = 0;
    http_despachar();
    u64 limite = clock_gettime_nsec_np(4) + ORCAMENTO_NS;   /* quanto de cada quadro vai para o jogo */
    for (u64 i = 0; pe.vivo; i++) {
        if (!(i & 0xffff) && i && clock_gettime_nsec_np(4) >= limite) return;
        if (!tds[cur].vivo || tds[cur].susp || tds[cur].acorda || ++fatia > 20000) {
            fatia = 0; if (!tds[cur].vivo || tds[cur].susp || !tds[cur].acorda || tds[cur].acorda > clock_gettime_nsec_np(4)) { if (!trocar_thread()) return; } else tds[cur].acorda = 0; }
        if (c->ip >= API_BASE) { u64 k = (c->ip - API_BASE)/16;
            if (k == PROXIMO) chamar_inicio();
            else if (k == FIM_THREAD) { fim_thread(); if (!trocar_thread()) return; }
            else if (k >= COM && k < COM+5*NS) { if (d3d_metodo((k-COM)/NS, (k-COM)%NS)) return; }
            else if (k == RET_GUEST) retorno_guest();
            else if (k < (u64)pe.napi) { TRACE(pe.api[k]); int q = threads_api(pe.api[k]);
                if (q == 2) { fatia = 0; if (++ociosas > 2*nth || !trocar_thread()) return; }
                else { ociosas = 0; if (!q && !win_api(pe.api[k]) && !winrt_api(pe.api[k]) && chamar_api(pe.api[k])) return; } }
            else { falhar("chamada invalida", ""); return; }
            continue; }
        int dentro = 0; for (int m = 0; m < pe.nmod; m++) dentro |= c->ip >= (u64)pe.mod[m].img && c->ip < (u64)pe.mod[m].img + pe.mod[m].tam;
        if (!dentro) { falhar(c->ip ? "saltou para fora do programa" : "o programa terminou", ""); return; }
        u64 ip = c->ip; ociosas = 0; (PASSO(), passo(c)); total_instr++;
        if (c->erro) { const u8 *p = (const u8*)ip; snprintf(pe.msg, sizeof pe.msg, "instrucao nao emulada%s: %02x %02x %02x %02x %02x", p[0]==0xc4||p[0]==0xc5 ? " (AVX)" : "", p[0],p[1],p[2],p[3],p[4]); pe.vivo = 0; }
    }
}
