/* APIs do kernelx usadas no boot da CRT. Devolve 1 se respondeu. */
extern char *strrchr(const char*, int);
static unsigned short wcmd[] = {'X','b','o','x','C','l','i','e','n','t','.','e','x','e',0}, wvazio[2];
static int curto(const unsigned short *w, char *o) { int i = 0; for (; w && w[i] && i < 255; i++) o[i] = w[i] < 128 ? w[i] : '?'; o[i] = 0; return i; }
static u64 base_de(const char *n) { const char *s = strrchr(n, '\\'); if (s) n = s+1; for (int i = 0; i < pe.nmod; i++) if (!strcasecmp(pe.mod[i].nome, n)) return (u64)pe.mod[i].img; return 0; }
static int th_id(void) { return tds[cur].id; }
#include "vfs.c"
static int win_api(const char *nm) {
    if (vfs_api(nm)) return 1;
    CPU *c = &pe.c; u64 a = c->r[1], b = c->r[2], d = c->r[8], e = c->r[9], *sp = (u64*)c->r[4], r = 1; char t[256];
#define E(s) !strcmp(nm, s)
    if (E("GetStartupInfoW")) { __builtin_memset((void*)a, 0, 104); *(unsigned*)a = 104; }
    else if (E("GetStdHandle")) r = 0x100 + (a & 3); else if (E("GetFileType")) r = 2;
    else if (E("GetCommandLineW")) r = (u64)wcmd; else if (E("GetCommandLineA")) r = (u64)"XboxClient.exe";
    else if (E("GetEnvironmentStringsW")) r = (u64)wvazio; else if (E("FreeEnvironmentStringsW")) ;
    else if (E("GetACP") || E("GetOEMCP")) r = 65001; else if (E("IsValidCodePage")) ;
    else if (E("GetCPInfo")) { __builtin_memset((void*)b, 0, 20); *(unsigned*)b = 1; }
    else if (E("MultiByteToWideChar")) { const u8 *s = (const u8*)d; int n = (int)e, m = (int)sp[6]; unsigned short *o = (void*)sp[5]; if (n < 0) n = strlen((const char*)s)+1; r = n; if (m) { r = n < m ? n : m; for (u64 i = 0; i < r; i++) o[i] = s[i]; } }
    else if (E("WideCharToMultiByte")) { const unsigned short *s = (void*)d; int n = (int)e, m = (int)sp[6]; char *o = (void*)sp[5]; if (n < 0) { for (n = 0; s[n]; n++); n++; } r = n; if (m) { r = n < m ? n : m; for (u64 i = 0; i < r; i++) o[i] = s[i] < 128 ? s[i] : '?'; } }
    else if (E("GetModuleHandleW") || E("LoadLibraryW") || E("LoadLibraryExW")) { if (!a) r = (u64)pe.mod[0].img; else { curto((void*)a, t); r = base_de(t); } }
    else if (E("GetModuleHandleExW")) *(u64*)d = (u64)pe.mod[0].img;
    else if (E("GetProcAddress")) { r = 0; for (int i = 0; b >> 16 && i < pe.nmod; i++) if ((u64)pe.mod[i].img == a) r = exportado(&pe.mod[i], (char*)b, 0); }
    else if (E("GetModuleFileNameW")) { __builtin_memcpy((void*)b, wcmd, sizeof wcmd); r = 14; }
    else if (E("GetModuleFileNameA")) { __builtin_memcpy((void*)b, "XboxClient.exe", 15); r = 14; }
    else if (E("HeapSize")) r = d ? ((u64*)d)[-2] : 0; else if (E("HeapSetInformation")) ;
    else if (E("HeapFree") || E("free")) liberar(E("free") ? a : d);
    else if (E("VirtualProtect")) { if (e) *(unsigned*)e = 4; }
    else if (E("InitializeSListHead")) __builtin_memset((void*)a, 0, 16);
    else if (E("RtlPcToFileHeader")) { r = 0; for (int i = 0; i < pe.nmod; i++) if (a >= (u64)pe.mod[i].img && a < (u64)pe.mod[i].img + pe.mod[i].tam) r = (u64)pe.mod[i].img; *(u64*)b = r; }
    else if (E("RoInitialize")) r = 0;
    else if (E("DisableThreadLibraryCalls")) ;
    else if (E("RaiseException")) { if (a != 0x406d1388) { snprintf(t, sizeof t, "0x%llx (excecoes ainda nao tratadas)", a); falhar("o jogo lancou excecao", t); return 1; } }
    else if (E("OpenEventA") || E("SetThreadPriority")) r = E("SetThreadPriority"); else if (E("CloseHandle")) ;
    else if (E("GetSystemTimeAsFileTime") || E("GetSystemTimePreciseAsFileTime")) *(u64*)a = 134000000000000000ULL + clock_gettime_nsec_np(4)/100;
    else if (E("GetUserDefaultLocaleName") || E("GetSystemDefaultLocaleName")) { r = 6; if (a && b >= 6) { unsigned short *w = (void*)a; for (int i = 0; i < 6; i++) w[i] = "en-US"[i]; } else r = 0; }
    else if (nm[0] == 'A' && (nm[1] == 'c' && nm[2] == 'p' || nm[1] == 'p' && nm[2] == 'u')) r = 0x80004005;   /* AcpHal: audio do Xbox, nao existe aqui */
    else if (nm[0] == 'E' && nm[1] == 't' && nm[2] == 'x') r = 0;   /* EtwPlus: telemetria do Xbox */
    else if (E("GetUserGeoID")) r = 244;   /* EUA, combinando com o en-US abaixo */
    else if (E("GetGeoInfoW")) { if (b != 4) r = 0; else { r = 3; if (d && e >= 3) { unsigned short *w = (void*)d; w[0] = 'U'; w[1] = 'S'; w[2] = 0; } } }   /* so GEO_ISO2 */
    else if (E("GetUserDefaultGeoName")) { r = 3; if (a && b >= 3) { unsigned short *w = (void*)a; w[0] = 'U'; w[1] = 'S'; w[2] = 0; } }
    else if (E("GetLocaleInfoEx")) { if (b & 0x20000000) { if (d) *(unsigned*)d = 0; r = 2; } else { if (d && e >= 6) { unsigned short *w = (void*)d; for (int i = 0; i < 6; i++) w[i] = "en-US"[i]; } r = 6; } }
    else if (E("BCryptOpenAlgorithmProvider")) { const unsigned short *n = (void*)b; int alg = !n ? 0 : n[0] == 'M' ? 1 : n[3] == '1' ? 2 : n[3] == '2' ? 3 : 0; *(u64*)a = 0xB000 | alg | (e & 8 ? 16 : 0); r = 0; }
    else if (E("BCryptCreateHash")) { int i = 0; while (i < 63 && hashes[i].usado) i++; Hash *h = &hashes[i]; free(h->d); __builtin_memset(h, 0, sizeof *h); h->alg = a & 15; h->hmac = a >> 4 & 1; h->usado = 1;
        const u8 *k = (const u8*)sp[5]; u64 nk = sp[6] & 0xffffffff; if (k && nk > 64) resumo(h->alg, k, nk, h->chave); else if (k) __builtin_memcpy(h->chave, k, nk);
        *(u64*)b = 0xB100 + i; r = h->alg ? 0 : 0xc0000225; }
    else if (E("BCryptHashData")) { if (a - 0xB100 < 64) hash_juntar(&hashes[a - 0xB100], (const u8*)b, d & 0xffffffff); r = 0; }
    else if (E("BCryptFinishHash")) { r = 0xc0000008; if (a - 0xB100 < 64) { u8 o[32]; unsigned k = hash_fim(&hashes[a - 0xB100], o); __builtin_memcpy((void*)b, o, k < (unsigned)d ? k : (unsigned)d); r = 0; } }
    else if (E("BCryptDestroyHash")) { if (a - 0xB100 < 64) hashes[a - 0xB100].usado = 0; r = 0; }
    else if (E("BCryptCloseAlgorithmProvider")) r = 0;
    else if (E("GetFileAttributesW") || E("GetFileAttributesA")) r = 0xffffffff; else if (E("GetFileAttributesExW") || E("CreateDirectoryW")) r = E("CreateDirectoryW");
    else if (E("CreateFileW") || E("CreateFile2") || E("FindFirstFileExW")) r = ~0ULL;
    else if (E("DuplicateHandle")) *(u64*)e = (b == (u64)-2 && th_id() >= 1000) ? HB + 4*(th_id()-1000) : b; else if (E("IsProcessorFeaturePresent")) r = a != 23;
    else if (E("OutputDebugStringA") || E("OutputDebugStringW")) ;
    else if (E("InitOnceExecuteOnce")) { u64 *o = (void*)a; if (!*o) { *o = 1; c->r[1] = a; c->r[2] = d; c->r[8] = e; c->ip = b; return 1; } }   /* o retorno de fn volta a quem chamou */
    else if (E("CoCreateGuid")) { static u64 s = 0x9e3779b97f4a7c15ULL; u64 *g = (void*)a; for (int i = 0; i < 2; i++) { s ^= s << 13; s ^= s >> 7; s ^= s << 17; g[i] = s ^ clock_gettime_nsec_np(4); } r = 0; }
    else if (E("BCryptGenRandom")) { extern void arc4random_buf(void*, unsigned long); arc4random_buf((void*)b, d & 0xffffffff); r = 0; }
    else if (E("GetSystemInfo") || E("GetNativeSystemInfo")) { unsigned *o = (void*)a; __builtin_memset(o, 0, 48); o[0] = 9; o[1] = 4096; o[8] = 6; o[10] = 65536; }
    else if (E("GlobalMemoryStatusEx")) { u64 *m = (void*)a; for (int i = 1; i < 8; i++) m[i] = 2ULL << 30; }
    else if (E("GetTimeZoneInformation")) { __builtin_memset((void*)a, 0, 172); r = 0; }
    else if (E("StringFromGUID2")) { const u8 *g = (void*)a; char s[48]; snprintf(s, 48, "{%08X-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}", *(unsigned*)g, *(unsigned short*)(g+4), *(unsigned short*)(g+6), g[8],g[9],g[10],g[11],g[12],g[13],g[14],g[15]); unsigned short *o = (void*)b; if ((d & 0xffffffff) < 39) r = 0; else { for (int i = 0; i < 39; i++) o[i] = s[i]; r = 39; } }
    else if (E("FindFirstFileW") || E("FindFirstFileExW")) r = ~0ULL;   /* listar pastas ainda nao existe */
    else if (E("FindClose") || E("FlushFileBuffers") || E("SetEndOfFile") || E("SetFileTime")) r = 1;
    else if (E("DeleteFileW") || E("RemoveDirectoryW")) r = 1;
    else if (E("GetSystemTime") || E("GetLocalTime")) { unsigned short *s = (void*)a; unsigned short v[8] = {2026, 12, 5, 25, 12, 0, 0, 0}; __builtin_memcpy(s, v, 16); }
    else if (E("SystemTimeToFileTime")) *(u64*)b = 134000000000000000ULL;
    else if (E("FileTimeToSystemTime")) { unsigned short v[8] = {2026, 12, 5, 25, 12, 0, 0, 0}; __builtin_memcpy((void*)b, v, 16); }
    else if (E("OpenThread")) { unsigned id = d; r = id >= 1000 ? HB + 4ULL*(id-1000) : 0; }
    else if (E("GetExitCodeThread")) *(unsigned*)b = 259;
    else return 0;
    sair(r); return 1;
}
