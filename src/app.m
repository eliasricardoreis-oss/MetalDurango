#define HOST_HTTP
#define HOST_GPU
#include "msl.h"
#include "vs.h"
#include "ps.h"
/* registro ao vivo: ultimas chamadas do jogo ao Windows (repeticoes seguidas viram xN) */
static const char *vivo_n[14]; static unsigned vivo_q[14], vivo_i;
static void anotar(const char *n) { if (vivo_i && vivo_n[(vivo_i-1)%14] == n) { vivo_q[(vivo_i-1)%14]++; return; } vivo_n[vivo_i%14] = n; vivo_q[vivo_i%14] = 1; vivo_i++; }
#define TRACE(x) anotar(x)
/* acesso invalido do jogo: volta para o app em vez de fechar */
extern int sigsetjmp(int*, int); extern void siglongjmp(int*, int); extern void (*signal(int, void (*)(int)))(int);
static int salto[64]; static void caiu(int s) { siglongjmp(salto, s); }
#include "cpu.h"
#include "guest.h"
#include "pe.h"
typedef struct { double x, y, w, h; } Rect; typedef struct { double r, g, b, a; } Cor;
struct R { unsigned long x, y, z, w, h, d; }; struct VP { double x, y, w, h, n, f; };
@interface Z
- (id)componentsSeparatedByString:(id)s; - (id)objectAtIndex:(unsigned long)i; - (const char*)UTF8String;
- (_Bool)hasPrefix:(id)s; - (id)substringFromIndex:(unsigned long)i; - (id)initWithBase64EncodedString:(id)s options:(unsigned long)o; - (const void*)bytes; - (unsigned long)length;
+ (id)requestWithURL:(id)u; - (void)setHTTPMethod:(id)m; - (void)addValue:(id)v forHTTPHeaderField:(id)k; - (void)setHTTPBody:(id)d; + (id)dataWithBytes:(const void*)b length:(unsigned long)n;
+ (id)defaultSessionConfiguration; + (id)sessionWithConfiguration:(id)c delegate:(id)d delegateQueue:(id)q; + (id)mainQueue; - (id)dataTaskWithRequest:(id)r; - (void)resume; - (void)cancel; - (void)appendData:(id)d;
- (id)response; - (long)statusCode; - (id)allHeaderFields; - (id)allKeys; - (unsigned long)count; - (id)objectForKey:(id)k;
- (id)body; - (_Bool)isEqualToString:(id)s; - (void)setText:(id)t; - (void)setTextColor:(id)c; - (void)setNumberOfLines:(long)n; + (id)whiteColor;
+ (id)mainBundle; - (id)pathForResource:(id)n ofType:(id)t; + (id)stringWithContentsOfFile:(id)p encoding:(unsigned long)e error:(id*)err; + (id)URLWithString:(id)s;
+ (id)alloc; + (id)new;
- (id)init; - (id)initWithFrame:(Rect)r; - (id)initWithFrame:(Rect)r configuration:(id)c; - (id)initWithFrame:(Rect)r device:(id)d;
- (Rect)bounds; + (id)mainScreen; - (id)userContentController; - (void)addScriptMessageHandler:(id)h name:(id)n;
+ (id)stringWithUTF8String:(const char*)s; - (void)loadHTMLString:(id)h baseURL:(id)u;
- (void)setView:(id)v; - (id)view; - (void)addSubview:(id)v; - (void)removeFromSuperview; - (void)setAutoresizingMask:(unsigned long)m;
+ (id)systemFontOfSize:(double)s; - (void)setFont:(id)f;
- (void)setRootViewController:(id)v; - (void)makeKeyAndVisible; - (void)setDelegate:(id)d;
+ (id)buttonWithType:(long)t; - (void)setTitle:(id)t forState:(unsigned long)s; - (void)setFrame:(Rect)r; - (void)addTarget:(id)t action:(SEL)a forControlEvents:(unsigned long)e;
- (id)newCommandQueue; - (id)newLibraryWithSource:(id)s options:(id)o error:(id*)e; - (id)newFunctionWithName:(id)n; - (id)localizedDescription;
- (id)attributes; - (id)layouts; - (id)objectAtIndexedSubscript:(unsigned long)i; - (void)setBufferIndex:(unsigned long)i; - (void)setFormat:(unsigned long)f; - (void)setOffset:(unsigned long)o; - (void)setStride:(unsigned long)s;
- (id)retain; - (void)release; - (id)newBufferWithBytes:(const void*)b length:(unsigned long)n options:(unsigned long)o; - (void)setVertexBuffer:(id)b offset:(unsigned long)o atIndex:(unsigned long)i; - (void)setFragmentBytes:(const void*)b length:(unsigned long)n atIndex:(unsigned long)i; - (void)setFragmentBuffer:(id)b offset:(unsigned long)o atIndex:(unsigned long)i;
- (void)setStepFunction:(unsigned long)f; - (void)setUsage:(unsigned long)u; - (void)setTexture:(id)t; - (void)setLoadAction:(unsigned long)a; - (void)setStoreAction:(unsigned long)a; + (id)renderPassDescriptor; - (void)setViewport:(struct VP)v;
- (void)setMinFilter:(unsigned long)f; - (void)setMagFilter:(unsigned long)f; - (void)setSAddressMode:(unsigned long)m; - (void)setTAddressMode:(unsigned long)m;
- (void)setBlendingEnabled:(_Bool)b; - (void)setSourceRGBBlendFactor:(unsigned long)f; - (void)setDestinationRGBBlendFactor:(unsigned long)f; - (void)setRgbBlendOperation:(unsigned long)f; - (void)setSourceAlphaBlendFactor:(unsigned long)f; - (void)setDestinationAlphaBlendFactor:(unsigned long)f; - (void)setAlphaBlendOperation:(unsigned long)f;
- (void)drawIndexedPrimitives:(unsigned long)t indexCount:(unsigned long)c indexType:(unsigned long)y indexBuffer:(id)b indexBufferOffset:(unsigned long)o instanceCount:(unsigned long)n baseVertex:(long)v baseInstance:(unsigned long)i;
- (void)setVertexFunction:(id)f; - (void)setFragmentFunction:(id)f; - (void)setVertexDescriptor:(id)d; - (id)colorAttachments; - (void)setPixelFormat:(unsigned long)f;
- (id)newRenderPipelineStateWithDescriptor:(id)d error:(id*)e; - (id)newTextureWithDescriptor:(id)d; + (id)texture2DDescriptorWithPixelFormat:(unsigned long)f width:(unsigned long)w height:(unsigned long)h mipmapped:(_Bool)m;
- (void)replaceRegion:(struct R)r mipmapLevel:(unsigned long)l withBytes:(const void*)b bytesPerRow:(unsigned long)n; - (id)newSamplerStateWithDescriptor:(id)d;
- (void)setClearColor:(Cor)c; - (id)currentRenderPassDescriptor; - (id)currentDrawable; - (id)commandBuffer; - (id)renderCommandEncoderWithDescriptor:(id)d;
- (void)setRenderPipelineState:(id)p; - (void)setVertexBytes:(const void*)b length:(unsigned long)n atIndex:(unsigned long)i; - (void)setFragmentTexture:(id)t atIndex:(unsigned long)i; - (void)setFragmentSamplerState:(id)s atIndex:(unsigned long)i;
- (void)drawPrimitives:(unsigned long)t vertexStart:(unsigned long)s vertexCount:(unsigned long)n; - (void)drawPrimitives:(unsigned long)t vertexStart:(unsigned long)s vertexCount:(unsigned long)n instanceCount:(unsigned long)i; - (void)endEncoding; - (void)presentDrawable:(id)d; - (void)commit;
@end
extern id objc_getClass(const char*); extern id objc_allocateClassPair(id, const char*, unsigned long); extern void objc_registerClassPair(id);
extern _Bool class_addMethod(id, SEL, void*, const char*); extern SEL sel_registerName(const char*);
extern id MTLCreateSystemDefaultDevice(void); extern int UIApplicationMain(int, char**, id, id);
#define C(n) ((id)objc_getClass(#n))
#define S(s) [C(NSString) stringWithUTF8String:s]
static id janela, raiz, eu, dev, fila, pipe_, tex, samp, mview, rotulo;
static int modo_x86, quadros; static CPU cpu;
extern int snprintf(char*, unsigned long, const char*, ...);
static void aviso(const char *t, id err) {   /* mostra o erro na tela */
    id b = [C(UIButton) buttonWithType:1]; [b setFrame:(Rect){20, 140, 320, 60}]; [b setTitle:err ? [err localizedDescription] : S(t) forState:0];
    [b addTarget:b action:sel_registerName("removeFromSuperview") forControlEvents:64]; [raiz addSubview:b];
}
static int preparar(void) {
    if (pipe_) return 1;
    dev = MTLCreateSystemDefaultDevice(); fila = [dev newCommandQueue]; id err = 0, f[2];
    for (int i = 0; i < 2; i++) { const char *src = traduzir(i ? ps_dxbc : vs_dxbc, !i); if (!src) { aviso("Shader nao suportado", 0); return 0; }
        id lib = [dev newLibraryWithSource:S(src) options:0 error:&err]; if (!lib) { aviso("MSL", err); return 0; }
        f[i] = [lib newFunctionWithName:S(i ? "pmain" : "vmain")]; }
    id vd = [C(MTLVertexDescriptor) new]; int fmt[3] = {30, 31, 29}, off[3] = {0, 12, 28};
    for (int i = 0; i < 3; i++) { id a = [[vd attributes] objectAtIndexedSubscript:i]; [a setFormat:fmt[i]]; [a setOffset:off[i]]; }
    [[[vd layouts] objectAtIndexedSubscript:0] setStride:36];
    id d = [C(MTLRenderPipelineDescriptor) new]; [d setVertexFunction:f[0]]; [d setFragmentFunction:f[1]]; [d setVertexDescriptor:vd];
    [[[d colorAttachments] objectAtIndexedSubscript:0] setPixelFormat:80];
    pipe_ = [dev newRenderPipelineStateWithDescriptor:d error:&err]; if (!pipe_) { aviso("pipeline", err); return 0; }
    tex = [dev newTextureWithDescriptor:[C(MTLTextureDescriptor) texture2DDescriptorWithPixelFormat:70 width:2 height:2 mipmapped:0]];
    unsigned px[4] = {0xffffffff, 0xff808080, 0xff808080, 0xffffffff}; [tex replaceRegion:(struct R){0,0,0,2,2,1} mipmapLevel:0 withBytes:px bytesPerRow:8];
    samp = [dev newSamplerStateWithDescriptor:[C(MTLSamplerDescriptor) new]]; return 1;
}
static id pipe2, tela_tex; static int modo_exe, tw, th, cont;
static int preparar_blit(void) {
    if (pipe2) return 1; id err = 0;
    id lib = [dev newLibraryWithSource:S("#include <metal_stdlib>\nusing namespace metal;struct O{float4 p [[position]];float2 uv;};"
      "vertex O bv(uint i [[vertex_id]],constant float2 &k [[buffer(0)]]){float2 q=float2(i&1,i>>1);O o;o.p=float4((q*2-1)*k*float2(1,-1),0,1);o.uv=q;return o;}"
      "fragment float4 bf(O o [[stage_in]],texture2d<float> t [[texture(0)]]){constexpr sampler s(filter::nearest);return float4(t.sample(s,o.uv).rgb,1);}") options:0 error:&err];
    if (!lib) { aviso("MSL", err); return 0; }
    id d = [C(MTLRenderPipelineDescriptor) new]; [d setVertexFunction:[lib newFunctionWithName:S("bv")]]; [d setFragmentFunction:[lib newFunctionWithName:S("bf")]];
    [[[d colorAttachments] objectAtIndexedSubscript:0] setPixelFormat:80];
    pipe2 = [dev newRenderPipelineStateWithDescriptor:d error:&err]; if (!pipe2) aviso("pipeline", err); return pipe2 != 0;
}
/* rede: NSURLSession com callbacks na fila principal (mesma thread do emulador, sem corrida) */
static id sessao, dados[NREQ];
static void host_http(Req *r) {
    if (!sessao) sessao = [C(NSURLSession) sessionWithConfiguration:[C(NSURLSessionConfiguration) defaultSessionConfiguration] delegate:eu delegateQueue:[C(NSOperationQueue) mainQueue]];
    id url = [C(NSURL) URLWithString:S(r->url)]; if (!url) { r->erro = 1; r->estado = H_PRONTO; return; }
    id q = [C(NSMutableURLRequest) requestWithURL:url]; [q setHTTPMethod:S(r->met)];
    for (char *l = r->cab; *l;) { char *f = l; while (*f && *f != '\n') f++; char *p = l; while (p < f && *p != ':') p++;
        if (p < f) { char k[128], v[1024]; snprintf(k, sizeof k, "%.*s", (int)(p - l), l); snprintf(v, sizeof v, "%.*s", (int)(f - p - 2), p + 2); [q addValue:S(v) forHTTPHeaderField:S(k)]; }
        l = *f ? f + 1 : f; }
    if (r->corpo) [q setHTTPBody:[C(NSData) dataWithBytes:r->corpo length:r->ncorpo]];
    int i = r - reqs; dados[i] = [C(NSMutableData) new]; r->tarefa = (void*)[sessao dataTaskWithRequest:q]; [(id)r->tarefa resume];
}
static void host_http_cancelar(Req *r) { if (r->tarefa) { [(id)r->tarefa cancel]; r->tarefa = 0; } }
static Req *da_tarefa(id t) { for (int i = 0; i < NREQ; i++) if (reqs[i].tarefa == (void*)t && reqs[i].estado == H_ENVIANDO) return &reqs[i]; return 0; }
static void chegou(id self, SEL c, id s, id t, id d) { Req *r = da_tarefa(t); if (r) [dados[r - reqs] appendData:d]; }
static void terminou(id self, SEL c, id s, id t, id erro) {
    Req *r = da_tarefa(t); if (!r) return; id resp = [t response]; r->tarefa = 0; r->erro = erro || !resp; r->estado = H_PRONTO;
    if (r->erro) return;
    r->status = [resp statusCode]; r->resp = (u8*)[dados[r - reqs] bytes]; r->nresp = [dados[r - reqs] length];
    id h = [resp allHeaderFields], ks = [h allKeys]; int u = 0;
    for (unsigned long i = 0; i < [ks count] && u < (int)sizeof r->hresp - 1; i++) { id k = [ks objectAtIndex:i]; u += snprintf(r->hresp + u, sizeof r->hresp - u, "%s: %s\r\n", [k UTF8String], [[h objectForKey:k] UTF8String]); }
}
/* ---- Metal para o d3d.h ---- */
static id quadro_cb, passe, alvo_passe, pipes[64], samp_padrao, branco; static struct { Obj *v, *p, *l, *b; unsigned long f, s[8]; } chave[64]; static int npipe; static char erro_gpu[200];
static unsigned long fmt_tex(unsigned f) { return f == 87 || f == 88 ? 80 : f == 91 ? 81 : f == 29 ? 71 : f == 61 ? 10 : f == 65 ? 1 : f == 10 ? 115 : f == 2 ? 125 : 70; }
static unsigned long fmt_vert(unsigned f) { switch (f) { case 2: return 31; case 6: return 30; case 16: return 29; case 41: return 28; case 28: return 9; case 87: return 42; case 30: return 3; case 37: return 22; case 13: return 24; case 14: return 18; case 10: return 27; case 34: return 25; default: return 9; } }
static id textura(Obj *o) {
    if (!o->gpu || (o->tipo == T_TEX && !o->dados && o->hver != o->ver)) {
        id d = [C(MTLTextureDescriptor) texture2DDescriptorWithPixelFormat:fmt_tex(o->fmt) width:o->w height:o->h mipmapped:0]; [d setUsage:5]; [(id)o->gpu release]; o->gpu = (void*)[dev newTextureWithDescriptor:d]; o->hver = o->dados ? 0 : o->ver; }
    if (o->dados && o->hver != o->ver) { if (!(o->fmt >= 70 && o->fmt <= 84)) [(id)o->gpu replaceRegion:(struct R){0,0,0,o->w,o->h,1} mipmapLevel:0 withBytes:(void*)o->dados bytesPerRow:o->w * bpp(o->fmt)]; o->hver = o->ver; }
    return (id)o->gpu;
}
static void fim_passe(void) { if (passe) { [passe endEncoding]; [passe release]; passe = 0; alvo_passe = 0; } }
static void abrir_passe(Obj *rt, const float *cor) {
    id t = textura(rt); if (passe && alvo_passe == t && !cor) return; fim_passe(); if (!quadro_cb) quadro_cb = [[fila commandBuffer] retain];
    id d = [C(MTLRenderPassDescriptor) renderPassDescriptor], a = [[d colorAttachments] objectAtIndexedSubscript:0]; [a setTexture:t]; [a setLoadAction:cor ? 2 : 1]; [a setStoreAction:1];
    if (cor) [a setClearColor:(Cor){cor[0], cor[1], cor[2], cor[3]}]; passe = [[quadro_cb renderCommandEncoderWithDescriptor:d] retain]; alvo_passe = t;
}
static void gpu_limpar(Obj *rt, const float *cor) { if (rt->tipo == T_TEX && rt->w) abrir_passe(rt, cor); }
static id funcao(Obj *o, int vs) {
    if (o->gpu || o->ruim) return (id)o->gpu; const char *src = traduzir((void*)o->dados, vs); id err = 0;
    if (!src) { o->ruim = 1; snprintf(erro_gpu, sizeof erro_gpu, "shader %s com instrucao nao traduzida", vs ? "de vertice" : "de pixel"); return 0; }
    id lib = [dev newLibraryWithSource:S(src) options:0 error:&err];
    if (!lib) { o->ruim = 1; snprintf(erro_gpu, sizeof erro_gpu, "MSL: %.180s", [[err localizedDescription] UTF8String]); return 0; }
    o->gpu = (void*)[lib newFunctionWithName:S(vs ? "vmain" : "pmain")]; return (id)o->gpu;
}
static id pipeline(Estado *e, unsigned long formato) {
    int i = 0; for (; i < npipe; i++) if (chave[i].v == e->vs && chave[i].p == e->ps && chave[i].l == e->layout && chave[i].b == e->blend && chave[i].f == formato) { int k = 0; while (k < 8 && chave[i].s[k] == e->stride[k]) k++; if (k == 8) return pipes[i]; }
    id fv = funcao(e->vs, 1), fp = funcao(e->ps, 0); if (!fv || !fp) return 0;
    id d = [C(MTLRenderPipelineDescriptor) new]; [d setVertexFunction:fv]; [d setFragmentFunction:fp];
    if (e->layout && e->layout->n) { id vd = [C(MTLVertexDescriptor) new]; Elem *el = (Elem*)e->layout->dados;
        for (unsigned k = 0; k < e->layout->n; k++) if (el[k].reg < 16) { id a = [[vd attributes] objectAtIndexedSubscript:el[k].reg]; [a setFormat:fmt_vert(el[k].fmt)]; [a setOffset:el[k].off]; [a setBufferIndex:8 + el[k].slot];
            id l = [[vd layouts] objectAtIndexedSubscript:8 + el[k].slot]; if (e->stride[el[k].slot]) [l setStride:e->stride[el[k].slot]]; else { [l setStride:16]; [l setStepFunction:0]; } }
        [d setVertexDescriptor:vd]; }
    id ca = [[d colorAttachments] objectAtIndexedSubscript:0]; [ca setPixelFormat:formato];
    if (e->blend && ((unsigned*)e->blend->dados)[2]) { const unsigned *b = (const unsigned*)e->blend->dados; static const int m[] = {1,0,1,2,3,4,5,8,9,6,7}; static const int op[] = {0,0,1,2,3,4};
#define F(x) m[(x) <= 10 ? (x) : 1]
        [ca setBlendingEnabled:1]; [ca setSourceRGBBlendFactor:F(b[3])]; [ca setDestinationRGBBlendFactor:F(b[4])]; [ca setRgbBlendOperation:op[b[5] % 6]]; [ca setSourceAlphaBlendFactor:F(b[6])]; [ca setDestinationAlphaBlendFactor:F(b[7])]; [ca setAlphaBlendOperation:op[b[8] % 6]]; }
    id err = 0, p = [dev newRenderPipelineStateWithDescriptor:d error:&err]; [d release];
    if (!p) { snprintf(erro_gpu, sizeof erro_gpu, "pipeline: %.180s", [[err localizedDescription] UTF8String]); return 0; }
    if (npipe < 64) { chave[npipe].v = e->vs; chave[npipe].p = e->ps; chave[npipe].l = e->layout; chave[npipe].b = e->blend; chave[npipe].f = formato; for (int k = 0; k < 8; k++) chave[npipe].s[k] = e->stride[k]; pipes[npipe++] = p; }
    return p;
}
static void gpu_desenhar(Estado *e) {
    const char *falta = !e->rt || e->rt->tipo != T_TEX ? "sem render target" : !e->vs ? "sem vertex shader" : !e->ps ? "sem pixel shader" : e->topo < 1 || e->topo > 5 ? "topologia desconhecida" : 0;
    if (falta) { n_draw_ignorado++; snprintf(erro_gpu, sizeof erro_gpu, "draw ignorado: %s", falta); return; } if (!e->cont) return;
    id p = pipeline(e, fmt_tex(e->rt->fmt)); if (!p) return; abrir_passe(e->rt, 0); [passe setRenderPipelineState:p];
    if (e->vp[2] > 0 && e->vp[3] > 0) [passe setViewport:(struct VP){e->vp[0], e->vp[1], e->vp[2], e->vp[3], e->vp[4], e->vp[5]}];
    for (int i = 0; i < 8; i++) if (e->vb[i] && e->voff[i] < e->vb[i]->tam) { id b = [dev newBufferWithBytes:(void*)(e->vb[i]->dados + e->voff[i]) length:e->vb[i]->tam - e->voff[i] options:0]; [passe setVertexBuffer:b offset:0 atIndex:8+i]; [b release]; }
    static const float zero[1024]; static unsigned char tmp_cb[4096];
    for (int i = 0; i < 4; i++) for (int ps = 0; ps < 2; ps++) { Obj *o = ps ? e->pcb[i] : e->vcb[i];
        unsigned off = ps ? e->pcbo[i] : e->vcbo[i]; if (o && off >= o->tam) off = 0;
        if (o && o->tam - off > 4096) { id b = [dev newBufferWithBytes:(void*)(o->dados + off) length:o->tam - off options:0]; if (ps) [passe setFragmentBuffer:b offset:0 atIndex:i+1]; else [passe setVertexBuffer:b offset:0 atIndex:i+1]; [b release]; }
        else { const void *d = zero; unsigned long n = 4096; if (o && o->dados) { __builtin_memset(tmp_cb, 0, 4096); __builtin_memcpy(tmp_cb, (void*)(o->dados + off), o->tam - off); d = tmp_cb; } if (ps) [passe setFragmentBytes:d length:n atIndex:i+1]; else [passe setVertexBytes:d length:n atIndex:i+1]; } }
    if (!samp_padrao) { samp_padrao = [dev newSamplerStateWithDescriptor:[C(MTLSamplerDescriptor) new]]; branco = [dev newTextureWithDescriptor:[C(MTLTextureDescriptor) texture2DDescriptorWithPixelFormat:70 width:1 height:1 mipmapped:0]]; unsigned w = ~0u; [branco replaceRegion:(struct R){0,0,0,1,1,1} mipmapLevel:0 withBytes:&w bytesPerRow:4]; }
    for (int i = 0; i < 4; i++) { Obj *t = e->tex[i], *s = e->samp[i];
        [passe setFragmentTexture:t && t->tipo == T_TEX && t->w ? textura(t) : branco atIndex:i];
        if (s && !s->gpu) { const unsigned *q = (const unsigned*)s->dados; id d = [C(MTLSamplerDescriptor) new]; [d setMinFilter:q[0] != 0]; [d setMagFilter:q[0] != 0]; [d setSAddressMode:q[1] == 1 ? 2 : q[1] == 2 ? 3 : 0]; [d setTAddressMode:q[2] == 1 ? 2 : q[2] == 2 ? 3 : 0]; s->gpu = (void*)[dev newSamplerStateWithDescriptor:d]; [d release]; }
        [passe setFragmentSamplerState:s ? (id)s->gpu : samp_padrao atIndex:i]; }
    static const int topo[] = {0,0,1,2,3,4};
    if (!e->indexado) [passe drawPrimitives:topo[e->topo] vertexStart:e->ini vertexCount:e->cont instanceCount:e->ninst];
    else if (e->ib && e->iboff < e->ib->tam) { id b = [dev newBufferWithBytes:(void*)(e->ib->dados + e->iboff) length:e->ib->tam - e->iboff options:0];
        [passe drawIndexedPrimitives:topo[e->topo] indexCount:e->cont indexType:e->ibfmt == 42 indexBuffer:b indexBufferOffset:e->ini * (e->ibfmt == 42 ? 4 : 2) instanceCount:e->ninst baseVertex:e->base baseInstance:0]; [b release]; }
}
static id quadro_pronto;
static void gpu_apresentar(Obj *bb) { quadro_pronto = textura(bb); fim_passe(); if (quadro_cb) { [quadro_cb commit]; [quadro_cb release]; quadro_cb = 0; } }
static void desenha_exe(id view) {
    if (pe.vivo) { int sinal = sigsetjmp(salto, 1);
        if (!sinal) { signal(11, caiu); signal(10, caiu); signal(8, caiu); rodar(); }   /* roda o .exe ate ele apresentar um quadro */
        else { u64 ip = pe.c.ip; int m = 0; while (m < pe.nmod && !(ip >= (u64)pe.mod[m].img && ip < (u64)pe.mod[m].img + pe.mod[m].tam)) m++;
            snprintf(pe.msg, sizeof pe.msg, "acesso invalido (sinal %d) em %s+0x%llx", sinal, m < pe.nmod ? pe.mod[m].nome : "?", m < pe.nmod ? ip - (u64)pe.mod[m].img : ip); pe.vivo = 0; cont = 0; }
        signal(11, 0); signal(10, 0); signal(8, 0); }
    static u64 ant_n, ant_t; static unsigned mips; u64 agora = clock_gettime_nsec_np(4); if (agora - ant_t > 1000000000ULL) { mips = total_instr >= ant_n ? (total_instr - ant_n) * 1000 / (agora - ant_t) : 0; ant_n = total_instr; ant_t = agora; }
    if (!(cont++ % 6)) { char t[2400], md[200] = "", th_[500] = ""; for (int i = 1, u = 0; i < pe.nmod && u < 180; i++) u += snprintf(md+u, sizeof md-u, "%s ", pe.mod[i].nome);
        for (int i = 0, u = 0; i < nth && u < 460; i++) if (tds[i].vivo) { u64 ip = i == cur ? pe.c.ip : tds[i].c.ip; if (ip >= API_BASE && (ip-API_BASE)/16 < (u64)pe.napi) u += snprintf(th_+u, sizeof th_-u, "%d:%s ", i, pe.api[(ip-API_BASE)/16]); else { int m = 0; while (m < pe.nmod && !(ip >= (u64)pe.mod[m].img && ip < (u64)pe.mod[m].img + pe.mod[m].tam)) m++; u += snprintf(th_+u, sizeof th_-u, "%d:%s+%llx%s ", i, m < pe.nmod ? pe.mod[m].nome : "?", m < pe.nmod ? ip - (u64)pe.mod[m].img : ip, tds[i].acorda > agora ? "(dormindo)" : tds[i].susp ? "(suspensa)" : ""); } }
        int u = snprintf(t, sizeof t, "%s: %llu milhoes de instrucoes (%u milhoes/s)\nD3D11 %s | initX %u calls %u [dev %u ctx %u swap %u res %u]\npresent %u  clear %u  draw %u (ignorados %u)\nultimo D3D: %s\neventos: ProcessEvents %d, registrados %d, entregues %d\nWinRT: %s\nHTTP: %s\nresposta: %s\nthreads: %s\n%s",
            pe.vivo ? "rodando" : "parou", total_instr/1000000, mips, !d_dev ? "device ainda nao criado" : pe.era ? "Xbox (d3d11_x)" : "PC", n_d3d_xcreate, n_d3d_calls, n_d3d_dev_calls, n_d3d_ctx_calls, n_d3d_swap_calls, n_d3d_res_calls, n_present, n_clear, n_draw, n_draw_ignorado, d3d_ult, n_process, nev, n_eventos, pe.winrt, pe.url, http_fim, th_, erro_gpu);
        if (!pe.vivo && u < (int)sizeof t) snprintf(t+u, sizeof t-u, "\n%s\nDLLs: %s\nAPIs que faltam (%d): %.300s", pe.msg, pe.nmod > 1 ? md : "NENHUMA", pe.nfalta, pe.faltam);
        static char tudo[3600]; int w = snprintf(tudo, sizeof tudo, "%s%s%s\nagora (mais recente primeiro):\n", pe.vivo ? "" : "PAROU: ", pe.vivo ? "" : pe.msg, pe.vivo ? "" : "\n");
        for (unsigned k = 0; k < 14 && k < vivo_i && w < 900; k++) { unsigned j = (vivo_i-1-k) % 14; w += snprintf(tudo+w, sizeof tudo - w, "  %s x%u\n", vivo_n[j], vivo_q[j]); }
        w += snprintf(tudo+w, sizeof tudo - w, "arquivos: %d\n  aberto: %s\n  faltou: %s\n", nvfs, arq_ok, arq_falta);
        snprintf(tudo+w, sizeof tudo - w, "\n%s", t); [rotulo setText:S(tudo)]; }
    if (pe.tela && (pe.larg != tw || pe.alt != th)) { tw = pe.larg; th = pe.alt; tela_tex = [dev newTextureWithDescriptor:[C(MTLTextureDescriptor) texture2DDescriptorWithPixelFormat:80 width:tw height:th mipmapped:0]]; }
    if (pe.tela) [tela_tex replaceRegion:(struct R){0,0,0,tw,th,1} mipmapLevel:0 withBytes:pe.tela bytesPerRow:tw*4];
    id pass = [view currentRenderPassDescriptor], dr = [view currentDrawable]; if (!pass || !dr) return;
    id cb = [fila commandBuffer], e = [cb renderCommandEncoderWithDescriptor:pass];
    id img = quadro_pronto ? quadro_pronto : tela_tex; if (img) { Rect r = [view bounds]; float prop = (float)tw/th, asp = r.w/r.h, k[2] = {1, 1}; if (prop > asp) k[1] = asp/prop; else k[0] = prop/asp;
        [e setRenderPipelineState:pipe2]; [e setVertexBytes:k length:8 atIndex:0]; [e setFragmentTexture:img atIndex:0]; [e drawPrimitives:4 vertexStart:0 vertexCount:4]; }
    [e endEncoding]; [cb presentDrawable:dr]; [cb commit];
}
static void desenha(id self, SEL c, id view) {
    if (modo_exe) { desenha_exe(view); return; }
    static const float v[] = { -.8f,-.8f,.5f, 1,0,0,1, 0,1,  0,.8f,.5f, 0,1,0,1, .5f,0,  .8f,-.8f,.5f, 0,0,1,1, 1,1 };
    static const float m[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    id pass = [view currentRenderPassDescriptor], dr = [view currentDrawable]; if (!pass || !dr) return;
    static float cubo[36*9]; int n = 0;
    if (modo_x86) {                                  /* os vertices saem do codigo x86-64 emulado */
        static int q[36*4]; u64 antes = cpu.n; n = executar_x86(&cpu, guest_bin, q, quadros);
        Rect r = [view bounds]; float asp = r.w / r.h;
        for (int i = 0; i < n; i++) { float *o = cubo + i*9; o[0] = q[i*4]/65536.f*.8f; o[1] = q[i*4+1]/65536.f*.8f*asp; o[2] = q[i*4+2]/65536.f;
            for (int k = 0; k < 3; k++) o[3+k] = ((q[i*4+3] >> (8*k)) & 255) / 255.f; o[6] = 1; o[7] = o[8] = 0; }
        if (!(quadros++ % 30)) { char t[160]; snprintf(t, sizeof t, n < 0 ? "emulador parou (%x)" : "x86-64 emulado no iPhone\n%d instrucoes por quadro", n < 0 ? cpu.erro : (int)(cpu.n - antes)); [rotulo setText:S(t)]; }
    }
    id cb = [fila commandBuffer], e = [cb renderCommandEncoderWithDescriptor:pass];
    [e setRenderPipelineState:pipe_]; if (modo_x86 && n > 0) [e setVertexBytes:cubo length:n*36 atIndex:0]; else [e setVertexBytes:v length:sizeof v atIndex:0]; [e setVertexBytes:m length:64 atIndex:1];
    [e setFragmentTexture:tex atIndex:0]; [e setFragmentSamplerState:samp atIndex:0];
    [e drawPrimitives:3 vertexStart:0 vertexCount:modo_x86 ? (n > 0 ? n : 0) : 3]; [e endEncoding]; [cb presentDrawable:dr]; [cb commit];
}
static void tamanho(id self, SEL c, id view, double w, double h) {}
static void fechar(id self, SEL c, id botao) { [mview removeFromSuperview]; mview = 0; fechar_pe(); arq_limpar(); tela_tex = 0; tw = th = 0; quadro_pronto = 0; npipe = 0; erro_gpu[0] = 0; fim_passe(); [quadro_cb release]; quadro_cb = 0; }
static void recebeu(id self, SEL c, id uc, id msg) {
    if (mview) return;
    if ([[msg body] hasPrefix:S("dll:")]) {                 /* dll:nome:base64 */
        id p = [[msg body] componentsSeparatedByString:S(":")]; id dd = [[C(NSData) alloc] initWithBase64EncodedString:[p objectAtIndex:2] options:0];
        guardar_dll([[p objectAtIndex:1] UTF8String], [dd bytes], [dd length]); return; }
    if ([[msg body] hasPrefix:S("arq:")]) {                 /* arq:caminho:base64 */
        id p = [[msg body] componentsSeparatedByString:S(":")]; id dd = [[C(NSData) alloc] initWithBase64EncodedString:[p objectAtIndex:2] options:0];
        arq_guardar([[p objectAtIndex:1] UTF8String], [dd bytes], [dd length]); [dd release]; return; }
    if (!preparar()) return;
    modo_x86 = [[msg body] isEqualToString:S("x86")]; modo_exe = [[msg body] hasPrefix:S("exe:")]; cont = 0; vivo_i = 0;
    if (modo_exe) { if (!preparar_blit()) return; id dados = [[C(NSData) alloc] initWithBase64EncodedString:[[msg body] substringFromIndex:4] options:0]; carregar([dados bytes], [dados length]); soltar_dlls(); }
    mview = [[C(MTKView) alloc] initWithFrame:[raiz bounds] device:dev]; [mview setAutoresizingMask:18];
    [mview setClearColor:(Cor){.1, .1, .15, 1}]; [mview setDelegate:eu];
    id b = [C(UIButton) buttonWithType:1]; [b setFrame:(Rect){20, 60, 100, 44}]; [b setTitle:S("Fechar") forState:0];
    [b addTarget:eu action:sel_registerName("fechar:") forControlEvents:64]; [mview addSubview:b];
    rotulo = [[C(UILabel) alloc] initWithFrame:(Rect){12, 108, [raiz bounds].w - 24, [raiz bounds].h - 130}]; [rotulo setNumberOfLines:0]; [rotulo setFont:[C(UIFont) systemFontOfSize:11]]; [rotulo setTextColor:[C(UIColor) whiteColor]]; [mview addSubview:rotulo]; [raiz addSubview:mview];
}
static _Bool abriu(id self, SEL c, id app, id opts) {
    eu = self; Rect r = [[C(UIScreen) mainScreen] bounds];
    janela = [[C(UIWindow) alloc] initWithFrame:r]; id vc = [[C(UIViewController) alloc] init];
    raiz = [[C(UIView) alloc] initWithFrame:r];
    id cfg = [C(WKWebViewConfiguration) new]; [[cfg userContentController] addScriptMessageHandler:self name:S("md")];
    id web = [[C(WKWebView) alloc] initWithFrame:r configuration:cfg]; [web setAutoresizingMask:18];
    id pagina = [C(NSString) stringWithContentsOfFile:[[C(NSBundle) mainBundle] pathForResource:S("ui") ofType:S("html")] encoding:4 error:0];
    [web loadHTMLString:pagina baseURL:[C(NSURL) URLWithString:S("https://metaldurango.local/")]]; [raiz addSubview:web];
    [vc setView:raiz]; [janela setRootViewController:vc]; [janela makeKeyAndVisible]; return 1;
}
int main(int argc, char **argv) {
    id d = objc_allocateClassPair(C(UIResponder), "Delegado", 0);
    class_addMethod(d, sel_registerName("application:didFinishLaunchingWithOptions:"), (void*)abriu, "B@:@@");
    class_addMethod(d, sel_registerName("userContentController:didReceiveScriptMessage:"), (void*)recebeu, "v@:@@");
    class_addMethod(d, sel_registerName("drawInMTKView:"), (void*)desenha, "v@:@");
    class_addMethod(d, sel_registerName("mtkView:drawableSizeWillChange:"), (void*)tamanho, "v@:@{CGSize=dd}");
    class_addMethod(d, sel_registerName("fechar:"), (void*)fechar, "v@:@");
    class_addMethod(d, sel_registerName("URLSession:dataTask:didReceiveData:"), (void*)chegou, "v@:@@@");
    class_addMethod(d, sel_registerName("URLSession:task:didCompleteWithError:"), (void*)terminou, "v@:@@@");
    objc_registerClassPair(d); return UIApplicationMain(argc, argv, 0, S("Delegado"));
}
