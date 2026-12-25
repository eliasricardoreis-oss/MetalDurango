/* Imita o boot de um jogo do Xbox One: CoreApplication::Run -> Activated -> D3D11.X -> draws. */
typedef unsigned long long u64; typedef unsigned int u32; typedef unsigned short u16;
__declspec(dllimport) int RoGetActivationFactory(void *s, const void *iid, void **out);
__declspec(dllimport) int WindowsCreateString(const u16 *s, u32 n, void **out);
__declspec(dllimport) void ExitProcess(u32 c);
__declspec(dllimport) int D3D11CreateDevice(void*,int,void*,u32,void*,u32,u32,void**,u32*,void**);
#define VT(o,i) ((*(void***)(o))[i])
static int ativado, refs;
static int h_qi(void *t, const void *r, void **o) { *o = t; return 0; }
static u32 h_add(void *t) { return ++refs; } static u32 h_rel(void *t) { return --refs; }
static int h_invoke(void *t, void *s, void *a) { ativado++; return 0; }
static void *h_vt[] = {h_qi, h_add, h_rel, h_invoke}; static void *handler = h_vt;
static void *view_app, *janela, *disp;
static void desenhar(void) {
    void *dev = 0, *ctx = 0, *ctx2 = 0, *vs = 0, *ps = 0, *buf = 0; u32 fl;
    D3D11CreateDevice(0, 1, 0, 0, 0, 0, 7, &dev, &fl, &ctx);
    ((void(*)(void*,void**))VT(dev,41))(dev, &ctx2);                    /* GetImmediateContext no Xbox */
    if (ctx2 != ctx) ExitProcess(2);
    static u32 code[4] = {1,2,3,4}; static u32 bd[6] = {64};
    ((int(*)(void*,void*,u64,void*,void**))VT(dev,12))(dev, code, 16, 0, &vs);
    ((int(*)(void*,void*,u64,void*,void**))VT(dev,15))(dev, code, 16, 0, &ps);
    ((int(*)(void*,void*,void*,void**))VT(dev,3))(dev, bd, 0, &buf);
    void *rtv = 0; ((int(*)(void*,void*,void*,void**))VT(dev,9))(dev, buf, 0, &rtv);
    char *c = ctx;
    ((void(*)(void*,void*,void*,u32))VT(ctx,9+4))(ctx, vs, 0, 0);       /* VSSetShader */
    *(void**)(c+392) = ps; *(u64*)(c+368) = 0x000009ffc0009e00ULL; *(u32*)(c+360) |= 0x121 | 0x46;   /* inline: PS e topologia */
    if (!*(u64*)(c+64)) ExitProcess(3);
    **(u32**)(c+64) = 7;                                                /* escrita no lote */
    for (int i = 0; i < 3; i++) {
        ((void(*)(void*,u32,u32))VT(ctx,9+6))(ctx, 3, 0);              /* Draw */
        ((void(*)(void*,u64,int))VT(ctx,9+5))(ctx, (u64)6 << 32, 0);   /* DrawIndexed empacotado */
    }
    u64 (*fence)(void*, u32) = VT(ctx, 9+107+19+6+16); if (!fence(ctx, 0)) ExitProcess(4);   /* InsertFence */
    ((void(*)(void*,u32))VT(ctx,9+102))(ctx, 0);                        /* ClearState */
}
static int v_qi(void *t, const void *r, void **o) { *o = t; return 0; }
static u32 v_add(void *t) { return 1; } static u32 v_rel(void *t) { return 1; }
static int v_nada(void *t, void *x) { return 0; }
static int v_init(void *t, void *view) { view_app = view; long long tok; ((int(*)(void*,void*,long long*))VT(view,7))(view, &handler, &tok); return 0; }
static int v_janela(void *t, void *w) { janela = w; return 0; }
static int v_run(void *t) {
    ((int(*)(void*,void**))VT(janela,9))(janela, &disp);
    for (int i = 0; i < 100 && !ativado; i++) ((int(*)(void*,int))VT(disp,7))(disp, 1);
    if (!ativado || refs < 1) ExitProcess(5);
    desenhar(); ExitProcess(42); return 0;
}
static void *v_vt[] = {v_qi, v_add, v_rel, 0,0,0, v_init, v_janela, v_nada, v_run, v_nada}; static void *view = v_vt;
static int s_create(void *t, void **o) { *o = &view; return 0; }
static void *s_vt[] = {v_qi, v_add, v_rel, 0,0,0, s_create}; static void *source = s_vt;
void start(void) {
    static const u16 nome[] = L"Windows.ApplicationModel.Core.CoreApplication"; void *h, *app;
    WindowsCreateString(nome, sizeof nome / 2 - 1, &h);
    static const u32 iid[4] = {0x0aacf7a4}; RoGetActivationFactory(h, iid, &app);
    void *core; ((int(*)(void*,const void*,void**))VT(app,0))(app, iid, &core); ((int(*)(void*,void*))VT(core,13))(core, &source); ExitProcess(9);
}
