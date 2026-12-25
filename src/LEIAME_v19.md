# Onde parou (v19)
Testado no Linux com o XboxClient.exe real (HTTP falso, sem Metal). Ainda nao desenha (draws=0).

Parada atual: exe+1a066b, ponteiro nulo (mov rax,[rdi]). O jogo chama o metodo do slot 7 (+0x38) de um objeto
e recebe nulo com sucesso. Provavelmente um metodo WinRT vazio em win_winrt.c (nao confirmado).

Falta: excecoes C++; AES, pclmulqdq e vpermd (testes/vex.c).

## Rodar o jogo no PC
gcc -g -O2 -w testes/roblox_run.c -o run -lm
./run <pasta do pacote, a que tem Mount e EmbeddedXvd> 100000
