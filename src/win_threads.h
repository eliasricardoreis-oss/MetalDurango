/* threads do Windows por escalonador cooperativo: cada uma tem CPU, pilha, TEB e TLS proprios.
   Roda tudo numa thread do iOS, entao nao ha corrida dentro do emulador. */
#define MAXT 32
#define FIM_THREAD 998
typedef struct { CPU c; int vivo, susp, id; u64 tls[128], vtls[64], acorda, prazo; unsigned cvn; u8 *teb, *pilha; } Th;
typedef struct { int tipo, manual, n, max, dono, rec; } Obj_;   /* 1 evento 2 semaforo 3 mutex 4 thread */
static Th tds[MAXT]; static int nth, cur; static Obj_ ob[1024]; static int nob = 1;
#define HB 0x700000ULL
