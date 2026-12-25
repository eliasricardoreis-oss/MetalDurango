/* IXMLHTTPRequest2 com rede de verdade. O host (app.m) faz o pedido; a resposta volta
   para o jogo por callbacks chamados numa thread emulada propria. */
enum { H_LIVRE, H_ABERTO, H_ENVIANDO, H_PRONTO, H_ENTREGANDO, H_FIM };
typedef struct { int estado, status, erro, passo, tid; u64 obj, stream, cb, rsp;
    char met[12], url[2048], cab[4096], hresp[4096]; u8 *corpo, *resp; u64 ncorpo, nresp, lido; void *tarefa; } Req;
#define NREQ 16
static char http_fim[96]; static Req reqs[NREQ]; static int th_http = -1; static u64 ret_entrega, ret_corpo;
static void host_http(Req *r); static void host_http_cancelar(Req *r);
#ifndef HOST_HTTP
static void host_http(Req *r) { r->erro = 1; r->estado = H_PRONTO; }
static void host_http_cancelar(Req *r) {}
#endif
static void http_limpar(void) { for (int i = 0; i < NREQ; i++) host_http_cancelar(&reqs[i]); __builtin_memset(reqs, 0, sizeof reqs); th_http = -1; ret_entrega = ret_corpo = 0; }
static void utf8(u64 p, char *o, int max) {
    const unsigned short *w = (void*)p; int n = 0;
    for (; w && *w && n < max - 4; w++) { unsigned c = *w;
        if (c >= 0xd800 && c < 0xdc00 && w[1] >= 0xdc00) c = 0x10000 + ((c - 0xd800) << 10) + (*++w - 0xdc00);
        if (c < 0x80) o[n++] = c; else if (c < 0x800) { o[n++] = 0xc0 | c >> 6; o[n++] = 0x80 | (c & 63); }
        else { if (c >= 0x10000) { o[n++] = 0xf0 | c >> 18; o[n++] = 0x80 | ((c >> 12) & 63); } else o[n++] = 0xe0 | c >> 12; o[n++] = 0x80 | ((c >> 6) & 63); o[n++] = 0x80 | (c & 63); } }
    o[n] = 0;
}
static u64 largo(const char *s, int n) { u64 p = alocar((n + 1) * 2); if (p) for (int i = 0; i < n; i++) ((unsigned short*)p)[i] = (u8)s[i]; return p; }
static int igual(const char *a, const char *b, int n) { for (int i = 0; i < n; i++) if ((a[i] | 32) != (b[i] | 32)) return 0; return 1; }
static u64 novo_ret(const char *nm) { u64 v = API_BASE + 16*pe.napi; pe.api[pe.napi++] = nm; return v; }
/* chama codigo do jogo; o retorno cai em 'volta'. 'topo' e a pilha a preservar */
static void chamar_jogo(u64 fn, u64 a, u64 b, u64 d, u64 e, u64 topo, u64 volta) {
    CPU *c = &pe.c; c->r[1] = a; c->r[2] = b; c->r[8] = d; c->r[9] = e; c->r[4] = (topo - 48) & ~15ULL; push(c, volta); c->ip = fn; }
#define VT(o, s) (((u64*)*(u64*)(o))[s])
static void http_despachar(void) {   /* uma entrega por vez, sempre na mesma thread */
    if (th_http >= 0 && tds[th_http].vivo) return;
    for (int i = 0; i < NREQ; i++) { Req *r = &reqs[i]; if (r->estado != H_PRONTO) continue;
        if (!ret_entrega) ret_entrega = novo_ret("@entrega");
        if (th_http < 0) { if (!criar_thread(ret_entrega, 0, 0)) return; th_http = nth - 1; }
        else { Th *t = &tds[th_http]; __builtin_memset(&t->c, 0, sizeof t->c); t->c.teb = (u64)t->teb; t->c.xcr0 = 7; t->c.r[4] = ((u64)t->pilha + (1<<20) - 64) & ~15ULL; push(&t->c, API_BASE + 16*FIM_THREAD); t->c.ip = ret_entrega; t->vivo = 1; t->acorda = 0; if (cur == th_http) pe.c = t->c; }
        r->estado = H_ENTREGANDO; r->passo = 0; r->rsp = 0; r->tid = tds[th_http].id; return; }
}
static void http_entrega(void) {   /* OnHeadersAvailable, OnDataReceived, OnResponseReceived | OnError */
    CPU *c = &pe.c; Req *r = 0; for (int i = 0; i < NREQ; i++) if (reqs[i].estado == H_ENTREGANDO && reqs[i].tid == tds[cur].id) r = &reqs[i];
    if (!r) { sair(0); return; }
    if (!r->rsp) r->rsp = c->r[4]; else c->r[4] = r->rsp;
    int p = r->passo++;
    if (!p) snprintf(http_fim, sizeof http_fim, r->erro ? "FALHOU (sem resposta)" : "status %d, %llu bytes", r->status, r->nresp);
    if (r->erro && p == 0) chamar_jogo(VT(r->cb, 7), r->cb, r->obj, 0x80072ee7, 0, r->rsp, ret_entrega);
    else if (!r->erro && p == 0) chamar_jogo(VT(r->cb, 4), r->cb, r->obj, r->status, largo("OK", r->status == 200 ? 2 : 0), r->rsp, ret_entrega);
    else if (!r->erro && p < 3) chamar_jogo(VT(r->cb, p == 1 ? 5 : 6), r->cb, r->obj, r->stream, 0, r->rsp, ret_entrega);
    else { r->estado = H_FIM; int u = strlen(http_fim); snprintf(http_fim + u, sizeof http_fim - u, ", entregue"); sair(0); }
}
static u64 http_novo(u64 vt) {
    Req *r = 0; for (int i = 0; i < NREQ && !r; i++) if (reqs[i].estado == H_LIVRE) r = &reqs[i];
    for (int i = 0; i < NREQ && !r; i++) if (reqs[i].estado == H_FIM) r = &reqs[i];
    if (!r) return 0; host_http_cancelar(r); __builtin_memset(r, 0, sizeof *r);
    r->obj = alocar(72); r->stream = alocar(72); if (!r->obj || !r->stream) return 0;
    *(u64*)r->obj = *(u64*)r->stream = vt; __builtin_memcpy((void*)(r->obj + 8), "http", 5); __builtin_memcpy((void*)(r->stream + 8), "stream", 7);
    r->estado = H_ABERTO; return r->obj;
}
static void http_enviar(Req *r) { r->estado = H_ENVIANDO; snprintf(pe.url, sizeof pe.url, "%s %s", r->met, r->url); host_http(r); }
static void http_corpo_lido(void) {   /* voltou do Read() do corpo do POST */
    for (int i = 0; i < NREQ; i++) { Req *r = &reqs[i]; if (r->estado == H_ABERTO && r->tid == tds[cur].id && r->corpo) {
        r->ncorpo = *(unsigned*)(r->corpo + r->ncorpo); pe.c.r[4] = r->rsp; r->tid = 0; http_enviar(r); break; } }
    sair(0);
}
/* metodos dos objetos "http" e "stream". 0 = nao tratado aqui */
static int http_metodo(u64 obj, int s) {
    CPU *c = &pe.c; u64 b = c->r[2], d = c->r[8], e = c->r[9], res = 0; Req *r = 0; int fluxo = 0;
    if (s < 3) return 0;
    for (int i = 0; i < NREQ; i++) if (reqs[i].estado) { if (reqs[i].obj == obj) r = &reqs[i]; else if (reqs[i].stream == obj) r = &reqs[i], fluxo = 1; }
    if (!r) return 0;
    if (fluxo) {   /* ISequentialStream::Read */
        if (s != 3) return 0; u64 n = r->nresp - r->lido; if (n > (d & 0xffffffff)) n = d & 0xffffffff;
        __builtin_memcpy((void*)b, r->resp + r->lido, n); r->lido += n; if (e) *(unsigned*)e = n; res = n == (d & 0xffffffff) ? 0 : 1; }
    else if (s == 3) { utf8(b, r->met, sizeof r->met); utf8(d, r->url, sizeof r->url); r->cb = e; }   /* Open */
    else if (s == 4) {   /* Send(corpo, tamanho) */
        if (b && d && d < (16u << 20)) { u64 buf = alocar(d + 8); if (buf) { r->corpo = (u8*)buf; r->ncorpo = d; r->tid = tds[cur].id; r->rsp = c->r[4];
            if (!ret_corpo) ret_corpo = novo_ret("@corpo");
            chamar_jogo(VT(b, 3), b, buf, d, buf + d, r->rsp, ret_corpo); return 1; } }
        http_enviar(r); }
    else if (s == 5) { host_http_cancelar(r); r->estado = H_FIM; }   /* Abort */
    else if (s == 9) { char k[128], v[1024]; utf8(b, k, sizeof k); utf8(d, v, sizeof v); int u = strlen(r->cab); snprintf(r->cab + u, sizeof r->cab - u, "%s: %s\n", k, v); }
    else if (s == 10) *(u64*)b = largo(r->hresp, strlen(r->hresp));
    else if (s == 12) { char k[128]; utf8(b, k, sizeof k); int nk = strlen(k); *(u64*)d = 0; res = 0x80070490;
        for (char *l = r->hresp; *l;) { char *f = l; while (*f && *f != '\r' && *f != '\n') f++;
            if (f - l > nk && l[nk] == ':' && igual(l, k, nk)) { char *v = l + nk + 1; while (*v == ' ') v++; *(u64*)d = largo(v, f - v); res = 0; break; }
            for (l = f; *l == '\r' || *l == '\n'; l++); } }
    sair(res); return 1;   /* SetCookie, SetCustomStream, SetProperty: S_OK (cookies ficam com o iOS) */
}
