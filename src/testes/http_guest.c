/* "jogo" de mentira: callbacks e o corpo do POST, compilados para x86-64 e rodados no emulador */
typedef unsigned long long u64;
typedef struct { u64 *vt; u64 status, erro, n, fim; char txt[64]; } Cb;
#define M __attribute__((ms_abi))
typedef M u64 (*Ler)(void*, void*, u64, unsigned*);
M u64 cab(Cb *c, void *x, u64 st) { c->status = st; return 0; }
M u64 nada(Cb *c) { return 0; }
M u64 resp(Cb *c, void *x, void *s) { unsigned got = 0; ((Ler)(*(u64**)s)[3])(s, c->txt, 63, &got); c->n = got; c->fim = 1; return 0; }
M u64 falhou(Cb *c, void *x, u64 hr) { c->erro = hr; c->fim = 1; return 0; }
M u64 ler(void *s, char *o, u64 n, unsigned *got) { for (u64 i = 0; i < n; i++) o[i] = 'a' + i; *got = n; return 0; }
