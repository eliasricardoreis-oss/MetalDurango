/* arquivos do pacote em memoria (content, shaders, ExtraContent, PlatformContent) */
#define NVFS 8192
#define HF 0x800000ULL
typedef struct { char *nome; u8 *d; u64 n; } Arq;
static Arq vfs_tab[NVFS]; static int nvfs; static struct { int a, usado; u64 pos; } ab[256];
static char arq_falta[120], arq_ok[120];
static void norm(const char *s, char *o) {   /* minusculas, '/', sem C:/game/ */
    int i = 0; for (; s[i] && i < 255; i++) { char c = s[i]; o[i] = c == '\\' ? '/' : c >= 'A' && c <= 'Z' ? c + 32 : c; } o[i] = 0;
    char *p = o; if (!strncmp(p, "//?/", 4)) p += 4; if (!strncmp(p, "c:/game", 7)) p += 7; while (*p == '/' || (p[0] == '.' && p[1] == '/')) p += *p == '/' ? 1 : 2;
    int k = 0; for (; *p; p++) if (!(*p == '/' && p[1] == '/')) o[k++] = *p; while (k && o[k-1] == '/') k--; o[k] = 0;
    for (int x = 0; o[x]; x++) if (o[x] == '/' && o[x+1] == '.' && o[x+2] == '.' && (o[x+3] == '/' || !o[x+3])) {   /* resolve pasta/.. */
        int ini = x; while (ini && o[ini-1] != '/') ini--; int r = x + 3; if (o[r] == '/' && !ini) r++; if (ini && !o[r]) ini--; int w = ini; while (o[r]) o[w++] = o[r++]; o[w] = 0; x = -1; }
}
static void arq_limpar(void) { for (int i = 0; i < nvfs; i++) { free(vfs_tab[i].nome); free(vfs_tab[i].d); } nvfs = 0; __builtin_memset(ab, 0, sizeof ab); arq_ok[0] = arq_falta[0] = 0; }
static void arq_guardar(const char *nome, const void *d, u64 n) {
    if (nvfs >= NVFS) return; char t[256]; norm(nome, t); int l = 0; while (t[l]) l++; Arq *a = &vfs_tab[nvfs];
    a->nome = calloc(1, l+1); a->d = calloc(1, n ? n : 1); if (!a->nome || !a->d) return; __builtin_memcpy(a->nome, t, l); __builtin_memcpy(a->d, d, n); a->n = n; nvfs++; }
static int arq_achar(const char *t) { for (int i = 0; i < nvfs; i++) if (!strcmp(vfs_tab[i].nome, t)) return i; return -1; }
static char criadas[64][200]; static int ncri;
static int arq_pasta(const char *t) { if (!strcmp(t, "c:") || !strcmp(t, "d:") || !strcmp(t, "c:/save")) return 1; for (int i = 0; i < ncri; i++) if (!strcmp(criadas[i], t)) return 1; int l = 0; while (t[l]) l++; if (!l) return nvfs > 0; for (int i = 0; i < nvfs; i++) if (!strncmp(vfs_tab[i].nome, t, l) && vfs_tab[i].nome[l] == '/') return 1; return 0; }
