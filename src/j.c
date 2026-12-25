#define COBJMACROS
#include <d3d11.h>
__declspec(dllimport) float escala(int t);
static const GUID tex2d = {0x6f15aaf2,0xd208,0x4e89,{0x9a,0xb4,0x48,0x95,0x35,0xd3,0x4f,0x9c}};
void start(void) {
    DXGI_SWAP_CHAIN_DESC sd = {{320, 568}}; IDXGISwapChain *sc; ID3D11Device *dev; ID3D11DeviceContext *ctx; ID3D11Texture2D *bb; ID3D11RenderTargetView *rt;
    D3D11CreateDeviceAndSwapChain(0, 1, 0, 0, 0, 0, 7, &sd, &sc, &dev, 0, &ctx);
    IDXGISwapChain_GetBuffer(sc, 0, &tex2d, (void**)&bb); ID3D11Device_CreateRenderTargetView(dev, (ID3D11Resource*)bb, 0, &rt);
    for (int t = 0;; t++) { float c[4] = { escala(t), 0.2f, 1.0f - escala(t), 1 }; ID3D11DeviceContext_ClearRenderTargetView(ctx, rt, c); IDXGISwapChain_Present(sc, 1, 0); Sleep(16); }
}
