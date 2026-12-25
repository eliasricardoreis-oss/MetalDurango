# MetalDurango — diagnóstico integrado

Este pacote reúne a instrumentação D3D11.X, o relatório de interpretação, o BAT de limpeza/envio e um workflow GitHub Actions.

## O que foi corrigido/adicionado nesta revisão

- Contadores separados para entrada D3D11.X (`initX`), chamadas COM e categorias `dev/ctx/swap/res`.
- A tela do app expõe esses contadores junto de `present`, `clear`, `draw` e `ignorados`.
- Script `scripts/diagnostico.sh` compila e executa o teste D3D host e compila o teste Xbox host; não tenta executar o teste Xbox sem um guest válido.
- Workflow `.github/workflows/metal-durango-ci.yml` executa os diagnósticos em push, pull request e manualmente, e publica os relatórios como artifacts.
- `LIMPAR_E_ENVIAR.bat` remove apenas diretórios de build conhecidos, confere o remote, pede confirmação e só então faz commit/push.

## Limites conhecidos — não declarar como resolvidos

- O teste `testes/d3d_host.c` passou anteriormente (`OK`).
- O teste `testes/xbox_host.c` compilou, mas a execução anterior terminou com segmentation fault (status 11). Esta revisão não mascara esse defeito nem declara o boot Xbox/Roblox corrigido.
- `draw=0` continua sendo um sinal real de que nenhuma chamada Draw mapeada chegou ao contador; não é corrigido artificialmente.
- O workflow Ubuntu valida testes host. Ele não produz IPA assinado nem substitui Xcode/iOS SDK.
- Este pacote é baseado no snapshot v19 disponibilizado nesta conversa. O `main` público do GitHub apresenta uma árvore mais recente/diferente; sem conseguir clonar essa árvore nesta sessão, não é seguro afirmar que este pacote já foi integrado ao `main` atual.

## Uso

1. Extraia o ZIP em uma pasta de trabalho separada.
2. Revise `git diff` antes de copiar para o clone atual.
3. Copie `.github/workflows`, `scripts`, `LIMPAR_E_ENVIAR.bat`, `DIAGNOSTICO_E_STATUS.md` e a instrumentação de `src` para a árvore correta, resolvendo diferenças antes do commit.
4. No clone do repositório, execute `LIMPAR_E_ENVIAR.bat` e confirme somente depois de revisar `git status`.

O BAT não apaga fontes e não faz `git clean -fdx`.
