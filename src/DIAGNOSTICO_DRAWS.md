# Diagnóstico do contador draws (v19)

O contador `draw` em `app.m` não é um contador de frames nem de chamadas Metal. Ele é incrementado em `desenhar()` (`d3d.h`) quando o XboxClient chama um dos métodos D3D11.X de desenho (Draw, DrawIndexed, DrawInstanced ou DrawIndexedInstanced). Portanto, não se deve forçar esse número para sair de zero: isso esconderia que o jogo ainda não enviou comandos de desenho.

## Instrumentação adicionada

A tela de diagnóstico agora mostra:
- `initX`: quantas vezes `D3D11XCreateDeviceX` foi chamado;
- `calls`: total de chamadas COM D3D;
- `dev`, `ctx`, `swap`, `res`: chamadas por tipo de objeto D3D;
- `present`, `clear`, `draw` e `ignorados`: operações gráficas separadas.

## Como interpretar

- `initX=0` e `calls=0`: o jogo ainda não chegou à criação do dispositivo D3D11.X. Investigar o fluxo WinRT/CoreWindow e a exceção/ponteiro nulo anterior.
- `initX>0`, `dev>0`, `ctx=0`: dispositivo foi criado, mas o jogo não chamou métodos do contexto; verificar inicialização do renderer e layout/vtable D3D11.X.
- `ctx>0`, `draw=0`: o contexto está sendo usado, mas nenhum slot de Draw mapeado foi chamado. O campo `ultimo D3D` mostra a última função reconhecida; ampliar o mapeamento de slots D3D11.X com base no slot real observado.
- `draw>0`, `ignorados>0`: chamadas de desenho chegaram, mas faltam estado/recursos (render target, VS/PS, topologia, buffers ou pipeline). A linha de erro GPU mostra o primeiro motivo recente.
- `draw>0`, `ignorados=0`, `present=0`: o jogo submeteu draws, mas ainda não apresentou o backbuffer.

## Validação desta alteração

`testes/d3d_host.c` compilou e terminou com `OK`. `testes/xbox_host.c` compilou, mas terminou com falha de execução (status 11/segmentation fault) neste ambiente; não declarar o teste Xbox como aprovado. O IPA não foi compilado aqui: o build requer o toolchain iOS/LLVM/ld64.lld e as dependências descritas em `build.sh`.
