# MetalDurango 0.13: draw preso em 0

## Causas encontradas
1. O jogo importa `d3d11_x.dll` (Xbox One), mas os métodos eram numerados como no D3D11 de PC.
2. `add_Activated` e afins devolviam um token e nunca chamavam o jogo.

## Corrigido
- Layout D3D11.X (XDK >= 13346, conforme o WinDurango): contexto, device, draws com argumentos
  em 64 bits, métodos só do Xbox (fence, Fast/Placement, *1), topologia/VS/PS escritos direto na memória.
- Eventos Activated, visibilidade e tamanho entregues por `CoreDispatcher::ProcessEvents`.
- `DrawInstanced`/`DrawIndexedInstanced`; `D3D11XCreateDeviceX`, `DXGIXPresentArray`, `Present1`.
- Diagnóstico na tela.

## Testado
`testes/xbox_guest.c` (programa imitando o boot): v12 sai sem desenhar, 0.13 faz 6 draws.
Não testado: o jogo real, o Metal no aparelho.

## Limites
XDK mais antigo usa outro layout. Texturas em "tile mode" do Xbox podem aparecer embaralhadas.

## 0.14
- Corrigido: com threads em espera, a thread principal recebia só algumas fatias por quadro (`testes/fome.c`: 40 s -> 1,9 s).
- Removida a consulta de relógio a cada instrução.
- Tela mostra instruções totais e por segundo, resultado do HTTP e endereço de cada thread.
