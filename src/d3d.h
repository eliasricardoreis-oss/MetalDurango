/* D3D11/DXGI (subconjunto de um menu 2D). Aqui fica o estado; quem desenha e o host (Metal). */
enum { K_DEV, K_CTX, K_SWAP, K_RES, K_DXGI };
#include "era.h"
#define NS 320   /* o contexto do Xbox One passa de 270 metodos */
enum { T_BUF = 1, T_TEX, T_VS, T_PS, T_LAYOUT, T_SAMPLER, T_BLEND, T_OUTRO };
typedef struct { u64 vt; unsigned tipo, ver, hver, ruim, w, h, fmt, n; u64 dados, tam; void *gpu; } Obj;
typedef struct { unsigned fmt, slot, off, reg; } Elem;
typedef struct { Obj *rt, *vs, *ps, *layout, *ib, *blend, *vb[8], *vcb[4], *pcb[4], *tex[4], *samp[4];
    unsigned stride[8], voff[8], ibfmt, iboff, topo; float vp[6]; unsigned cont, ini; int base, indexado; unsigned ninst, vcbo[4], pcbo[4]; } Estado;
static unsigned n_draw_ignorado, n_present, n_clear; static unsigned n_d3d_calls, n_d3d_dev_calls, n_d3d_ctx_calls, n_d3d_swap_calls, n_d3d_res_calls; static unsigned n_d3d_xcreate; static char d3d_ult[64]; static u64 fence_seq, era_rasc, era_ce;
static Estado est; static u64 d3d_vt[5], d_dev, d_ctx, d_back; static unsigned n_draw;
static void gpu_desenhar(Estado *e); static void gpu_limpar(Obj *rt, const float *cor); static void gpu_apresentar(Obj *bb);
#ifndef HOST_GPU
static void gpu_desenhar(Estado *e) {} static void gpu_limpar(Obj *r, const float *c) {} static void gpu_apresentar(Obj *b) {}
#endif
static void d3d_limpar(void) { __builtin_memset(&est, 0, sizeof est); __builtin_memset(d3d_vt, 0, sizeof d3d_vt); d_dev = d_ctx = d_back = 0; n_draw = n_draw_ignorado = n_present = n_clear = 0; n_d3d_calls = n_d3d_dev_calls = n_d3d_ctx_calls = n_d3d_swap_calls = n_d3d_res_calls = n_d3d_xcreate = 0; fence_seq = era_rasc = era_ce = 0; d3d_ult[0] = 0; }
static u64 d3d_obj(int k, int tipo) {
    if (!d3d_vt[k]) { u64 *v = (u64*)alocar(NS*8); for (int s = 0; s < NS; s++) v[s] = API_BASE + 16*(COM + k*NS + s); d3d_vt[k] = (u64)v; }
    Obj *o = (Obj*)alocar(sizeof(Obj)); o->vt = d3d_vt[k]; o->tipo = tipo; return (u64)o;
}
static u64 d3d_dados(Obj *o, u64 n, const void *ini) { o->tam = n; o->dados = alocar(n ? n : 1); if (o->dados && ini) __builtin_memcpy((void*)o->dados, ini, n); o->ver = 1; return o->dados; }
static int bpp(unsigned f) { return f == 61 || f == 65 ? 1 : f == 2 ? 16 : f == 10 ? 8 : 4; }
/* Contexto do Xbox One: o jogo escreve direto na memoria do objeto (funcoes inline do XDK).
   Layout de ID3D11DeviceContextData do WinDurango: batch em 64..96, flags sujos em 360, topologia 368,
   input layout 376, VS 384, PS 392, m_OutOfLineFlags 912, copia da tabela de metodos em 976. */
static void era_reiniciar_lote(void) { if (!era_rasc) return; u64 *c = (u64*)d_ctx;
    c[8] = era_rasc; c[9] = era_rasc + (1<<20) - 8192; c[10] = era_ce; c[11] = c[12] = era_ce + (1<<20) - 8192; }
static void d3d_base(void) {
    if (d_dev) return; d_dev = d3d_obj(K_DEV, 0); d_ctx = d3d_obj(K_CTX, 0);
    if (!pe.era) return;
    u64 vt = *(u64*)d_ctx; d_ctx = alocar(976 + NS*8 + 4096); era_rasc = alocar(1<<20); era_ce = alocar(1<<20);
    if (!d_ctx || !era_rasc || !era_ce) return;
    *(u64*)d_ctx = vt; *(u64*)(d_ctx+16) = d_dev; *(u8*)(d_ctx+912) = 1; __builtin_memcpy((void*)(d_ctx+976), (void*)vt, NS*8); era_reiniciar_lote();
}
static u64 d3d_swap(unsigned w, unsigned h) {
    d3d_base(); pe.larg = w && w <= 4096 ? w : 1280; pe.alt = h && h <= 4096 ? h : 720;
    d_back = d3d_obj(K_RES, T_TEX); Obj *b = (Obj*)d_back; b->w = pe.larg; b->h = pe.alt; b->fmt = 87; return d3d_obj(K_SWAP, 0);
}
static unsigned tam_fmt(unsigned f) { return f == 2 ? 16 : f == 6 ? 12 : f == 16 || f == 10 || f == 13 || f == 14 ? 8 : 4; }
static void layout(Obj *o, const u8 *d, unsigned n, const u8 *dxbc) {   /* casa semantica com registrador pela ISGN */
    const unsigned *h = (const unsigned*)dxbc; const u8 *sg = 0; for (unsigned i = 0; i < h[7]; i++) if (!__builtin_memcmp(dxbc + h[8+i], "ISGN", 4)) sg = dxbc + h[8+i] + 8;
    if (!sg || n > 16) return; Elem *e = (Elem*)d3d_dados(o, n*sizeof(Elem), 0); unsigned fim[8] = {0};
    for (unsigned i = 0; i < n; i++, d += 32) { const char *nm = (const char*)*(const u64*)d; unsigned si = le(d+8,4), f = le(d+12,4), sl = le(d+16,4) & 7, off = le(d+20,4);
        if (off == ~0u) off = fim[sl]; fim[sl] = off + tam_fmt(f); e[i] = (Elem){f, sl, off, ~0u};
        for (unsigned k = 0; k < le(sg,4); k++) { const u8 *s = sg + 8 + 24*k; if (le(s+4,4) == si && !strcasecmp((const char*)sg + le(s,4), nm)) e[i].reg = le(s+16,4); } }
    o->n = n;
}
static void ligar(Obj **d, int max, u64 ini, u64 n, u64 arr) { for (u64 i = 0; i < n && ini + i < (u64)max; i++) d[ini+i] = arr ? (Obj*)((u64*)arr)[i] : 0; }
static int do_tipo(u64 p, int tipo) { return p && ((Obj*)p)->vt == d3d_vt[K_RES] && ((Obj*)p)->tipo == tipo; }
static void era_ler_inline(void) {
    unsigned flags = *(unsigned*)(d_ctx+360); if (!flags) return; *(unsigned*)(d_ctx+360) = 0;
    u64 t = *(u64*)(d_ctx+368), l = *(u64*)(d_ctx+376), v = *(u64*)(d_ctx+384), p = *(u64*)(d_ctx+392);
    static const u64 topo[6] = {0, 0x000003ffc0009e00ULL, 0x000005ffc0009e00ULL, 0x000007ffc0009e00ULL, 0x000009ffc0009e00ULL, 0x00000dffc0009e00ULL};
    for (int i = 1; i < 6; i++) if (t == topo[i]) est.topo = i;
    if (do_tipo(l, T_LAYOUT)) est.layout = (Obj*)l; if (do_tipo(v, T_VS)) est.vs = (Obj*)v; if (do_tipo(p, T_PS)) est.ps = (Obj*)p;
}
static void desenhar(int indexado, unsigned cont, unsigned ini, int base, unsigned ninst) {
    if (pe.era) era_ler_inline(); est.indexado = indexado; est.cont = cont; est.ini = ini; est.base = base; est.ninst = ninst ? ninst : 1; n_draw++; gpu_desenhar(&est);
}
static void ligar_fixo(Obj **d, int max, u64 slot, u64 obj) { if (slot < (u64)max) d[slot] = (Obj*)obj; }
static void colocar(u64 obj, u64 end) { Obj *o = (Obj*)obj; if (o && end) { o->dados = end; o->ver++; } }   /* "placement": os dados moram no endereco dado */
/* metodos que so existem no Xbox. Devolve 1 se tratou (resultado em *r) */
static int era_contexto_ext(const char *n, u64 a, u64 b, u64 d, u64 e5, u64 *r) {
#define N(x) !strcmp(n, x)
    if (N("InsertFence")) *r = ++fence_seq;
    else if (N("PSSetFastConstantBuffer") || N("PSSetPlacementConstantBuffer")) { ligar_fixo(est.pcb, 4, a, b); if (n[5] == 'P') colocar(b, d); if (a < 4) est.pcbo[a] = 0; }
    else if (N("VSSetFastConstantBuffer") || N("VSSetPlacementConstantBuffer")) { ligar_fixo(est.vcb, 4, a, b); if (n[5] == 'P') colocar(b, d); if (a < 4) est.vcbo[a] = 0; }
    else if (N("PSSetFastShaderResource") || N("PSSetPlacementShaderResource")) { ligar_fixo(est.tex, 4, a, b); if (n[5] == 'P') colocar(b, d); }
    else if (N("PSSetFastSampler")) ligar_fixo(est.samp, 4, a, b);
    else if (N("IASetFastVertexBuffer")) { ligar_fixo(est.vb, 8, a, b); if (a < 8) { est.stride[a] = d; est.voff[a] = 0; } }
    else if (N("IASetPlacementVertexBuffer")) { ligar_fixo(est.vb, 8, a, b); colocar(b, d); if (a < 8) { est.stride[a] = e5; est.voff[a] = 0; } }
    else if (N("IASetFastIndexBuffer") || N("IASetPlacementIndexBuffer")) { est.ib = (Obj*)b; est.ibfmt = a ? 42 : 57; est.iboff = 0; if (n[5] == 'P') colocar(b, d); }
    else if (!strncmp(n, "PIX", 3) || !strncmp(n, "Flush", 5) || !strncmp(n, "Remap", 5) || !strncmp(n, "Insert", 6) || !strncmp(n, "Discard", 7) || !strncmp(n, "Begin", 5) || !strncmp(n, "End", 3)
          || !strncmp(n, "Set", 3) || !strncmp(n, "HSSet", 5) || !strncmp(n, "DSSet", 5) || !strncmp(n, "CSSet", 5) || !strncmp(n, "GSSet", 5) || !strncmp(n, "VSSet", 5) || !strncmp(n, "GpuSend", 7)
          || N("Suspend") || N("Resume") || N("CSEnableAutomaticGpuFlush") || N("StartCounters") || N("StopCounters") || N("SampleCounters") || N("ClearView") || N("SwapDeviceContextState") || N("TiledResourceBarrier")) ;
    else return 0;
    return 1;
#undef N
}
static int d3d_metodo(int k, int s) {   /* 1 = apresentou um quadro */
    CPU *c = &pe.c; n_d3d_calls++; if (k == K_DEV) n_d3d_dev_calls++; else if (k == K_CTX) n_d3d_ctx_calls++; else if (k == K_SWAP) n_d3d_swap_calls++; else if (k == K_RES) n_d3d_res_calls++; u64 eu = c->r[1], a = c->r[2], b = c->r[8], d = c->r[9], *sp = (u64*)c->r[4], r = 0; int parar = 0; Obj *o = (Obj*)eu;
    static const char *nk[] = {"device", "contexto", "swapchain", "recurso", "dxgi"};
    const int s_original = s; snprintf(d3d_ult, sizeof d3d_ult, "%s %d", nk[k], s);
    if (pe.era && k == K_CTX && s >= 3) {            /* tabela do Xbox: 6 metodos de DeviceChild e sem IASetPrimitiveTopology */
        int i = s - 9;
        if (i < 0) { sair(0); return 0; }
        if (i < 107) s = i < 17 ? i + 7 : i + 8;
        else { const char *n = i - 107 < N_ERA_CTX_EXT ? era_ctx_ext[i-107] : "?"; u64 rr = 0; snprintf(d3d_ult, sizeof d3d_ult, "%s", n);
            if (!strcmp(n, "UpdateSubresource1")) s = 48;
            else if (!strcmp(n, "CopySubresourceRegion1")) s = 46;
            else if (!strcmp(n, "VSSetConstantBuffers1") || !strcmp(n, "PSSetConstantBuffers1")) { int ps = n[0] == 'P'; const unsigned *first = (const unsigned*)sp[5];
                ligar(ps ? est.pcb : est.vcb, 4, a, b, d); for (u64 j = 0; j < b && a+j < 4; j++) (ps ? est.pcbo : est.vcbo)[a+j] = first ? first[j]*16 : 0; sair(0); return 0; }
            else if (era_contexto_ext(n, a, b, d, sp[5], &rr)) { sair(rr); return 0; }
            else { falhar("D3D11.X ainda nao existe: contexto", n); sair(0); return 0; } } }
    if (pe.era && k == K_DEV) {
        if (s == 37) { sair(0); return 0; }          /* SetPrivateDataInterfaceGraphics */
        if (s >= 44) { const char *n = s - 44 < N_ERA_DEV_EXT ? era_dev_ext[s-44] : "?"; snprintf(d3d_ult, sizeof d3d_ult, "%s", n);
            if (!strcmp(n, "IsFencePending") || !strcmp(n, "IsResourcePending") || !strncmp(n, "Set", 3)) r = 0;
            else if (!strcmp(n, "GetImmediateContext1") || !strcmp(n, "GetImmediateContext2")) escrever(a, d_ctx);
            else if (!strcmp(n, "CreatePlacementBuffer")) { u64 q = d3d_obj(K_RES, T_BUF); Obj *x = (Obj*)q; x->tam = *(unsigned*)a; x->dados = b; x->ver = 1; escrever(d, q); }
            else if (!strcmp(n, "CreatePlacementTexture2D")) { const unsigned *t = (const unsigned*)a; u64 q = d3d_obj(K_RES, T_TEX); Obj *x = (Obj*)q; x->w = t[0]; x->h = t[1]; x->fmt = t[4]; x->dados = sp[5]; x->ver = 1; escrever(sp[6], q); }
            else { falhar("D3D11.X ainda nao existe: device", n); r = 0x80004001; }
            sair(r); return 0; }
        if (s > 37) s--; }
    if (pe.era && k == K_RES && s == 13) s = 10;     /* GetDesc de recurso no Xbox */
    else if (pe.era && k == K_RES && s > 2) { sair(0); return 0; }
    if (s == 0) { unsigned g = *(unsigned*)a; u64 q = eu;
        if (k == K_DEV && (g == 0x54ec77fa || g == 0x77db970f)) { q = d3d_obj(K_DXGI, 1); }
        escrever(b, q); }
    else if (s <= 2) r = 1;
    else if (k == K_DXGI) {
        if (s == 6) escrever(b, d3d_obj(K_DXGI, o->tipo + 1));                       /* GetParent */
        else if (o->tipo == 1 && s == 7) escrever(a, d3d_obj(K_DXGI, 2));            /* GetAdapter */
        else if (o->tipo == 3 && s == 16) { const unsigned *sd = (const unsigned*)d; escrever(sp[6], d3d_swap(sd[0], sd[1])); }
        else if (o->tipo == 2 && s == 8) { u8 *q = (u8*)a; __builtin_memset(q, 0, 304); for (int i = 0; i < 12; i++) ((unsigned short*)q)[i] = "MetalDurango"[i];   /* IDXGIAdapter::GetDesc */
            *(unsigned*)(q+256) = 0x1002; *(u64*)(q+272) = 1ULL << 30; *(u64*)(q+288) = 2ULL << 30; }
        else if ((o->tipo == 3 && s == 8) || s == 12) ;                              /* MakeWindowAssociation, SetMaximumFrameLatency */
        else goto falta; }
    else if (k == K_SWAP) {
        if (s == 8 || s == 22) { n_present++; gpu_apresentar((Obj*)d_back); era_reiniciar_lote(); parar = 1; }
        else if (s == 9) escrever(d, d_back);
        else if (s == 13) { if (b) ((Obj*)d_back)->w = pe.larg = b; if (d) ((Obj*)d_back)->h = pe.alt = d; ((Obj*)d_back)->ver++; }
        else goto falta; }
    else if (k == K_RES) {
        if (s == 10 && o->tipo == T_TEX) { unsigned *t = (unsigned*)a; __builtin_memset(t, 0, 44); t[0] = o->w; t[1] = o->h; t[2] = t[3] = t[5] = 1; t[4] = o->fmt; t[8] = 0x28; }
        else goto falta; }
    else if (k == K_DEV) {
        if (s == 3) { u64 q = d3d_obj(K_RES, T_BUF); d3d_dados((Obj*)q, *(unsigned*)a, b ? (void*)*(u64*)b : 0); escrever(d, q); }
        else if (s == 5) { const unsigned *t = (const unsigned*)a; u64 q = d3d_obj(K_RES, T_TEX); Obj *x = (Obj*)q; x->w = t[0]; x->h = t[1]; x->fmt = t[4];
            if (x->w > 8192 || x->h > 8192) r = 0x80070057; else { u64 linha = (u64)x->w * bpp(x->fmt), p = d3d_dados(x, linha * x->h, 0);
                if (b && p && !(x->fmt >= 70 && x->fmt <= 84)) for (unsigned y = 0; y < x->h; y++) __builtin_memcpy((void*)(p + y*linha), (u8*)*(u64*)b + (u64)y * *(unsigned*)(b+8), linha);
                escrever(d, q); } }
        else if (s == 7 || s == 9 || s == 10) escrever(d, a);                        /* a view e o proprio recurso */
        else if (s == 11) { u64 q = d3d_obj(K_RES, T_LAYOUT); layout((Obj*)q, (u8*)a, b, (u8*)d); escrever(sp[6], q); }
        else if (s == 6) { const unsigned *t = (const unsigned*)a; u64 q = d3d_obj(K_RES, T_OUTRO); Obj *x = (Obj*)q; x->w = t[0]; x->h = t[1]; x->fmt = t[4]; u64 n = (u64)t[0]*t[1]*t[2]*bpp(t[4]);   /* Texture3D: so memoria */
            if (n > (64u<<20)) r = 0x80070057; else { d3d_dados(x, n, 0); escrever(d, q); } }
        else if (s == 13 || (s >= 16 && s <= 18)) escrever(sp[5], d3d_obj(K_RES, T_OUTRO));   /* shaders GS/HS/DS/CS: criados, nunca executados */
        else if (s == 12 || s == 15) { u64 q = d3d_obj(K_RES, s == 12 ? T_VS : T_PS); d3d_dados((Obj*)q, b, (void*)a); escrever(sp[5], q); }
        else if (s >= 20 && s <= 24) { u64 q = d3d_obj(K_RES, s == 20 ? T_BLEND : s == 23 ? T_SAMPLER : T_OUTRO); if (s == 20 || s == 23) d3d_dados((Obj*)q, s == 20 ? 40 : 52, (void*)a); escrever(b, q); }
        else if (s == 29) escrever(b, 0x7fffffff);
        else if (s == 30) *(unsigned*)d = b == 1;
        else if (s == 33) { r = 0x80070057; }
        else if (s == 37) r = 0xb000;
        else if (s == 40) escrever(a, d_ctx);
        else goto falta; }
    else {
        if (s == 7) { ligar(est.vcb, 4, a, b, d); for (u64 j = 0; j < b && a+j < 4; j++) est.vcbo[a+j] = 0; } else if (s == 16) { ligar(est.pcb, 4, a, b, d); for (u64 j = 0; j < b && a+j < 4; j++) est.pcbo[a+j] = 0; }
        else if (s == 8) ligar(est.tex, 4, a, b, d); else if (s == 10) ligar(est.samp, 4, a, b, d);
        else if (s == 9) { est.ps = (Obj*)a; if (pe.era) *(u64*)(d_ctx+392) = a; } else if (s == 11) { est.vs = (Obj*)a; if (pe.era) *(u64*)(d_ctx+384) = a; } else if (s == 17) { est.layout = (Obj*)a; if (pe.era) *(u64*)(d_ctx+376) = a; }
        else if (s == 12) { if (pe.era) desenhar(1, a >> 32, (unsigned)a, (int)b, 1); else desenhar(1, a, b, (int)d, 1); }
        else if (s == 13) desenhar(0, a, b, 0, 1);
        else if (s == 20) { if (pe.era) desenhar(1, a >> 32, (unsigned)a, (int)b, d); else desenhar(1, a, d, (int)sp[5], b); }
        else if (s == 21) { if (pe.era) desenhar(0, a, (unsigned)b, 0, d); else desenhar(0, a, d, 0, b); }
        else if (s == 14) { Obj *x = (Obj*)a; u64 *m = (u64*)sp[6]; if (!x || !x->dados) r = 0x80070057; else { m[0] = x->dados; unsigned l = x->w ? x->w * bpp(x->fmt) : x->tam; ((unsigned*)m)[2] = l; ((unsigned*)m)[3] = x->w ? l * x->h : x->tam; } }
        else if (s == 15) { if (a) ((Obj*)a)->ver++; }
        else if (s == 18) { ligar(est.vb, 8, a, b, d); for (u64 i = 0; i < b && a+i < 8; i++) { est.stride[a+i] = ((unsigned*)sp[5])[i]; est.voff[a+i] = ((unsigned*)sp[6])[i]; } }
        else if (s == 19) { est.ib = (Obj*)a; est.ibfmt = pe.era && (b & 0xffffffff) < 2 ? (b & 1 ? 42 : 57) : b; est.iboff = d; }
        else if (s == 24) est.topo = a;
        else if (s == 27 || s == 28) ;                                               /* Begin/End de query */
        else if (s == 29) { if (b && d) __builtin_memset((void*)b, 0, d & 0xffffffff); }
        else if (s == 33) est.rt = (a & 0xffffffff) && b ? (Obj*)*(u64*)b : 0;
        else if (s == 35) est.blend = (Obj*)a;
        else if (s == 44) { if (a && b) __builtin_memcpy(est.vp, (void*)b, 24); }
        else if (s == 47) { Obj *x = (Obj*)a, *y = (Obj*)b; if (x && y && x->dados && y->dados) { __builtin_memcpy((void*)x->dados, (void*)y->dados, x->tam < y->tam ? x->tam : y->tam); x->ver++; } }
        else if (s == 48) { Obj *x = (Obj*)a; const unsigned *box = (const unsigned*)d; const u8 *src = (const u8*)sp[5]; unsigned pitch = sp[6];
            if (x && x->tipo == T_BUF) { u64 i = box ? box[0] : 0, f = box ? box[3] : x->tam; if (i <= f && f <= x->tam) __builtin_memcpy((void*)(x->dados + i), src, f - i); x->ver++; }
            else if (x && x->dados && !b) { unsigned x0 = box ? box[0] : 0, y0 = box ? box[1] : 0, x1 = box ? box[3] : x->w, y1 = box ? box[4] : x->h, z = bpp(x->fmt);
                if (x1 <= x->w && y1 <= x->h && x0 < x1 && !(x->fmt >= 70 && x->fmt <= 84)) for (unsigned y = y0; y < y1; y++) __builtin_memcpy((void*)(x->dados + ((u64)y*x->w + x0)*z), src + (u64)(y-y0)*pitch, (x1-x0)*z); x->ver++; } }
        else if (s == 50) { n_clear++; if (a) gpu_limpar((Obj*)a, (const float*)b); }
        else if (s == 110) __builtin_memset(&est, 0, sizeof est);
        else if (s == 22 || s == 23 || s == 25 || s == 26 || s == 31 || s == 32 || s == 36 || s == 37 || s == 43 || s == 45 || s == 46 || s == 52 || s == 53 || (s >= 59 && s <= 72) || s == 111) ;
        else goto falta; }
    sair(r); return parar;
falta: { char t[64]; snprintf(t, sizeof t, "%s metodo %d%s", nk[k], s_original, pe.era ? " (xbox)" : ""); falhar("D3D11 ainda nao existe:", t); sair(0); return 0; }
}
