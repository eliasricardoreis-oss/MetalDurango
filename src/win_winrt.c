/* WinRT falso (porte do loader.c): objetos COM cujos metodos sao enderecos especiais "@00".."@3f" */
extern int strncmp(const char*, const char*, unsigned long); extern char *strstr(const char*, const char*);
typedef struct { u64 vt; char nome[64]; } Com;
static char slots_nm[64][4];
static int http_metodo(u64 obj, int s); static void http_entrega(void); static void http_corpo_lido(void); static u64 http_novo(u64 vt);
static u64 com(const char *nome) {
    static u64 vt; static Com *o[64]; static int no;
    if (!pe.nmem) { vt = 0; no = 0; }
    if (!vt || !pe.com_vt) { no = 0; vt = pe.com_vt = alocar(64*8); for (int i = 0; i < 64; i++) { slots_nm[i][0] = '@'; slots_nm[i][1] = "0123456789abcdef"[i>>4]; slots_nm[i][2] = "0123456789abcdef"[i&15]; ((u64*)vt)[i] = API_BASE + 16*pe.napi; pe.api[pe.napi++] = slots_nm[i]; } }
    for (int i = 0; i < no; i++) if (!strcmp(o[i]->nome, nome)) return (u64)o[i];
    if (no >= 64) return 0; o[no] = (Com*)alocar(sizeof(Com)); o[no]->vt = vt; snprintf(o[no]->nome, 64, "%s", nome); return (u64)o[no++];
}
static u64 hstr(const unsigned short *s, unsigned n) {   /* HSTRING: flags,len,_,_,ptr */
    if (!n) return 0; u64 h = alocar(24 + (n+1)*2); unsigned short *d = (void*)(h+24); __builtin_memcpy(d, s, n*2); ((unsigned*)h)[1] = n; *(u64*)(h+16) = (u64)d; return h; }
static u64 hstr_a(const char *s) { unsigned short w[96]; int n = 0; for (; s[n] && n < 95; n++) w[n] = s[n]; return hstr(w, n); }
/* ---- chamadas de volta para o jogo (convencao x64) e eventos ---- */
#define RET_GUEST 997
static struct { u64 rsp, a, b, alvo; int tipo; } volta[32][4]; static int nvolta[32];
static void chamar_guest(u64 obj, int slot, u64 p1, u64 p2, int tipo, u64 alvo) {
    CPU *c = &pe.c; if (nvolta[cur] >= 4) { falhar("eventos aninhados demais", ""); return; }
    volta[cur][nvolta[cur]].rsp = c->r[4]; volta[cur][nvolta[cur]].a = c->r[1]; volta[cur][nvolta[cur]].b = c->r[2]; volta[cur][nvolta[cur]].alvo = alvo; volta[cur][nvolta[cur]].tipo = tipo; nvolta[cur]++;
    c->r[4] = (c->r[4] - 128) & ~15ULL; push(c, API_BASE + 16*RET_GUEST); c->r[1] = obj; c->r[2] = p1; c->r[8] = p2; c->ip = ((u64*)*(u64*)obj)[slot];
}
static void retorno_guest(void) {
    CPU *c = &pe.c; if (!nvolta[cur]) { falhar("retorno sem origem", ""); return; } int i = --nvolta[cur];
    c->r[4] = volta[cur][i].rsp;
    if (volta[cur][i].tipo == 0) sair(0);                                  /* depois do AddRef do add_ */
    else { c->r[1] = volta[cur][i].a; c->r[2] = volta[cur][i].b; c->ip = volta[cur][i].alvo; }   /* volta ao ProcessEvents */
}
#define NEV 32
static struct { u64 fn; int slot, entregue; } ev[NEV]; static int nev, n_eventos, n_process;
static void eventos_limpar(void) { nev = n_eventos = n_process = 0; __builtin_memset(nvolta, 0, sizeof nvolta); }
static void registrar_evento(u64 fn, int slot, u64 token) {
    if (token) *(u64*)token = 100 + nev;
    if (!fn || nev >= NEV) { sair(0); return; }
    ev[nev].fn = fn; ev[nev].slot = slot; ev[nev].entregue = 0; nev++;
    chamar_guest(fn, 1, 0, 0, 0, 0);   /* o jogo solta a referencia dele depois do add_ */
}
static int processar_eventos(u64 opcao) {   /* entrega ativacao da view (7), janela (24), tamanho (54), visibilidade (56) */
    static const int ordem[] = {7, 24, 56, 54}; n_process++;
    for (int k = 0; k < 4; k++) for (int i = 0; i < nev; i++) if (!ev[i].entregue && ev[i].slot == ordem[k]) {
        ev[i].entregue = 1; n_eventos++; u64 quem = com(ordem[k] == 7 ? "CoreApplicationView" : "CoreWindow");
        u64 args = com(ordem[k] == 56 ? "ArgsVisivel" : ordem[k] == 54 ? "ArgsTamanho" : "ArgsAtivado");
        chamar_guest(ev[i].fn, 3, quem, args, 1, pe.c.ip); return 1; }
    if ((opcao & 0xffffffff) == 3) { tds[cur].acorda = clock_gettime_nsec_np(4) + 4000000; return 2; }
    sair(0); return 1;
}
#define APP_RET "@app"
static void app_passo(void) {   /* Run: CreateView, Initialize, SetWindow, Load, Run */
    CPU *c = &pe.c; int p = pe.app_passo++;
    if (p == 1) pe.view = *(u64*)pe.view_out;
    if (p >= 5 || (p && !pe.view)) { snprintf(pe.msg, sizeof pe.msg, "o jogo saiu de CoreApplication::Run no passo %d", p); pe.vivo = 0; return; }
    static const int slot[] = {6, 6, 7, 8, 9}; u64 obj = p ? pe.view : pe.fonte;
    c->r[1] = obj; c->r[2] = p == 0 ? pe.view_out : p == 1 ? com("CoreApplicationView") : p == 2 ? com("CoreWindow") : 0;
    c->r[4] = (u64)(pe.pilha + 120000) & ~15ULL; push(c, pe.app_ret); c->ip = ((u64*)*(u64*)obj)[slot[p]];
}
static int winrt_api(const char *nm) {
    CPU *c = &pe.c; u64 a = c->r[1], b = c->r[2], d = c->r[8], e = c->r[9], *sp = (u64*)c->r[4], r = 0;
#define E(s) !strcmp(nm, s)
    if (E(APP_RET)) { app_passo(); return 1; }
    else if (E("@entrega")) { http_entrega(); return 1; }
    else if (E("@corpo")) { http_corpo_lido(); return 1; }
    else if (E("CoTaskMemAlloc")) r = alocar(a);
    else if (E("CoTaskMemFree")) liberar(a);
    else if (E("WindowsCreateStringReference")) { if (b) { unsigned *h = (void*)d; h[0] = 1; h[1] = b; *(u64*)(d+16) = a; } *(u64*)e = b ? d : 0; }
    else if (E("WindowsCreateString")) *(u64*)d = hstr((void*)a, b);
    else if (E("WindowsDuplicateString")) *(u64*)b = a ? hstr((void*)*(u64*)(a+16), ((unsigned*)a)[1]) : 0;
    else if (E("WindowsDeleteString")) ;
    else if (E("WindowsGetStringRawBuffer")) { if (b) *(unsigned*)b = a ? ((unsigned*)a)[1] : 0; static unsigned short z; r = a ? *(u64*)(a+16) : (u64)&z; }
    else if (E("WindowsIsStringEmpty")) r = !a || !((unsigned*)a)[1];
    else if (E("WindowsCompareStringOrdinal")) { const unsigned short *x = a ? (void*)*(u64*)(a+16) : 0, *y = b ? (void*)*(u64*)(b+16) : 0; unsigned lx = a ? ((unsigned*)a)[1] : 0, ly = b ? ((unsigned*)b)[1] : 0, k = 0; while (k < lx && k < ly && x[k] == y[k]) k++; int q = k < lx && k < ly ? x[k]-y[k] : (int)lx-(int)ly; *(int*)d = q < 0 ? -1 : q > 0; }
    else if (E("CoCreateInstance") && (*(unsigned*)a & ~3u) != 0x88d96a08) { if (sp[5]) *(u64*)sp[5] = 0; r = 0x80040154; }   /* so existe o XMLHTTP; o resto: classe nao registrada */
    else if (E("CoCreateInstance")) { com("http"); *(u64*)sp[5] = http_novo(pe.com_vt); if (!*(u64*)sp[5]) r = 0x8007000e; }
    else if (E("CoInitializeEx") || E("CoUninitialize")) ;
    else if (E("RoGetActivationFactory")) { char n[64]; curto(a ? (void*)*(u64*)(a+16) : 0, n); n[63] = 0; snprintf(pe.winrt, sizeof pe.winrt, "%s", n); *(u64*)d = com(n); }
    else if (E("CoCreateFreeThreadedMarshaler")) *(u64*)b = com("marshaler");
    else if (E("CoGetApartmentType")) { *(int*)a = 1; *(int*)b = 0; }
    else if (E("RoGetApartmentIdentifier") || E("CoGetContextToken")) *(u64*)a = 1;
    else if (E("RoRegisterForApartmentShutdown") || E("GetRestrictedErrorInfo") || E("SetWasapiThreadAffinityMask")) ;
    else if (nm[0] == '@') {
        Com *o = (void*)a; const char *n = o->nome; int s = (nm[1] <= '9' ? nm[1]-'0' : nm[1]-'a'+10)*16 + (nm[2] <= '9' ? nm[2]-'0' : nm[2]-'a'+10);
        snprintf(pe.winrt, sizeof pe.winrt, "%s metodo %d", n, s);
        if ((!strcmp(n, "http") || !strcmp(n, "stream")) && http_metodo(a, s)) return 1;
        else if (s == 0) {   /* QueryInterface */
            unsigned g = *(unsigned*)b; const char *i = g == 0x0aacf7a4 ? "ICoreApplication" : g == 0x42a6a529 ? "GpuPolicy" : g == 0x9ff3799e ? "Recursos" : g == 0x1ada0e3e ? "Imersivo" : g == 0xcf86461d ? "Exit" : 0;
            if (g == 3) { *(u64*)d = 0; r = 0x80004002; } else *(u64*)d = i ? com(i) : a; }
        else if (s <= 2) r = 1;
        else if (!strcmp(n, "CoreApplicationView") && s == 7) { registrar_evento(b, 7, d); return 1; }
        else if (!strcmp(n, "CoreWindow") && s >= 24 && !(s & 1)) { registrar_evento(b, s, d); return 1; }
        else if (!strcmp(n, "CoreDispatcher") && s == 7) { processar_eventos(b); return 1; }
        else if (!strcmp(n, "ArgsVisivel") && s == 6) *(u8*)b = 1;
        else if (!strcmp(n, "ArgsTamanho") && s == 6) { float *q = (void*)b; q[0] = 1280; q[1] = 720; }
        else if (!strncmp(n, "Args", 4) && (s == 6 || s == 7)) *(int*)b = 0;
        else if (!strcmp(n, "ICoreApplication") && s == 13) { pe.fonte = b; pe.view_out = alocar(8); pe.app_passo = 0; if (!pe.app_ret) { pe.app_ret = API_BASE + 16*pe.napi; pe.api[pe.napi++] = APP_RET; } app_passo(); return 1; }
        else if (!strcmp(n, "ICoreApplication") && (s == 7 || s == 9)) *(u64*)d = s;
        else if (!strcmp(n, "ICoreApplication") && s == 11) *(u64*)b = com("Properties");
        else if (!strcmp(n, "Windows.UI.Core.CoreWindow") && s == 6) *(u64*)b = com("CoreWindow");   /* GetForCurrentThread */
        else if (!strcmp(n, "CoreApplicationView") && s == 6) *(u64*)b = com("CoreWindow");
        else if (!strcmp(n, "CoreApplicationView") && s == 7) *(u64*)d = 1;
        else if (!strcmp(n, "CoreWindow") && s == 7) { float *q = (void*)b; q[0] = q[1] = 0; q[2] = 1280; q[3] = 720; }
        else if (!strcmp(n, "CoreWindow") && s == 9) *(u64*)b = com("CoreDispatcher");
        else if (!strcmp(n, "CoreWindow") && s == 17) *(u8*)b = 1;
        else if (!strcmp(n, "CoreWindow") && s >= 24 && !(s & 1)) *(u64*)d = s;
        else if (!strcmp(n, "CoreDispatcher") && s == 6) *(u8*)b = 1;
        else if (!strcmp(n, "Windows.ApplicationModel.Package") && s == 6) *(u64*)b = com("Package");
        else if (!strcmp(n, "Windows.Storage.ApplicationData") && s == 6) *(u64*)b = com("ApplicationData");
        else if (!strcmp(n, "Package") && s == 6) *(u64*)b = com("PackageId");
        else if (!strcmp(n, "Package") && s == 7) *(u64*)b = com("PastaDoJogo");
        else if (!strcmp(n, "ApplicationData") && s == 6) *(u64*)b = com("PastaLocal");
        else if (!strncmp(n, "Pasta", 5) && (s == 6 || s == 7)) *(u64*)b = hstr_a(n[5] == 'D' ? "C:\\game" : "C:\\save");
        else if (!strcmp(n, "PackageId") && s == 7) { unsigned short *v = (void*)b; v[0] = 1; v[1] = 464; v[2] = 41; v[3] = 7334; }
        else if (!strcmp(n, "PackageId") && s == 8) *(int*)b = 9;
        else if (!strcmp(n, "PackageId")) *(u64*)b = hstr_a(s == 6 ? "roblox" : s == 10 ? "CN=ROBLOX" : "roblox_local");
        else if (strstr(n, "XboxLiveConfiguration") && s <= 8) *(u64*)b = hstr_a(s == 6 ? "342226876" : s == 7 ? "bab50100-e49a-4ce8-b16f-918d1465f7bc" : "RETAIL");
        else if (!strcmp(n, "Gamepad") && s == 7) *(unsigned*)b = 0;          /* lista de controles vazia */
        else if (!strcmp(n, "Gamepad") && s == 6) { *(u64*)d = 0; r = 0x8000000b; }
        else if (!strncmp(n, "Windows.", 8) && s == 6) { const char *p = n, *q = n; for (; *q; q++) if (*q == '.') p = q+1; *(u64*)b = com(p); }   /* GetDefault / GetForCurrentView */
    }
    else return 0;
    sair(r); return 1;
}
