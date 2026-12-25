static int vfs_api(const char *nm) {
    CPU *c = &pe.c; u64 a = c->r[1], b = c->r[2], d = c->r[8], e = c->r[9], *sp = (u64*)c->r[4], r = 1; char w[256], t[256];
#define E(s) !strcmp(nm, s)
    int k = (a >= HF && a < HF + 4*256 && ab[(a-HF)/4].usado) ? (int)((a-HF)/4) : -1; Arq *f = k >= 0 && ab[k].a >= 0 ? &vfs_tab[ab[k].a] : 0;
    if (E("CreateFileW") || E("CreateFile2")) {
        curto((void*)a, w); norm(w, t); int i = arq_achar(t), disp = E("CreateFile2") ? (int)e : (int)sp[5];
        if (i < 0 && disp == 3) { snprintf(arq_falta, sizeof arq_falta, "%.119s", t); r = ~0ULL; }
        else { int h = 0; while (h < 256 && ab[h].usado) h++; if (h == 256) r = ~0ULL; else { ab[h].usado = 1; ab[h].a = i; ab[h].pos = 0; r = HF + 4*h; if (i >= 0) snprintf(arq_ok, sizeof arq_ok, "%.119s", t); } } }
    else if (E("GetFileAttributesW") || E("GetFileAttributesExW")) {
        curto((void*)a, w); norm(w, t); int i = arq_achar(t), dir = i < 0 && arq_pasta(t);
        if (i < 0 && !dir) { snprintf(arq_falta, sizeof arq_falta, "%.119s", t); r = E("GetFileAttributesW") ? 0xffffffff : 0; }
        else if (E("GetFileAttributesW")) r = dir ? 0x10 : 0x80;
        else { unsigned *o = (void*)d; __builtin_memset(o, 0, 36); o[0] = dir ? 0x10 : 0x80; o[8] = dir ? 0 : vfs_tab[i].n; } }
    else if (E("GetFullPathNameW")) { const unsigned short *p = (void*)a; unsigned short o[520]; int n = 0, i = 0;
        if (!(p[0] && p[1] == ':')) { const char *pre = "C:\\game\\"; while (pre[n]) { o[n] = pre[n]; n++; } while (p[i] == '.' && (p[i+1] == '\\' || p[i+1] == '/')) i += 2; while (p[i] == '\\' || p[i] == '/') i++; }
        while (p[i] && n < 519) o[n++] = p[i] == '/' ? '\\' : p[i], i++; o[n] = 0;
        if ((b & 0xffffffff) <= n) r = n + 1; else { __builtin_memcpy((void*)d, o, (n+1)*2); r = n; if (e) { int q = n; while (q && o[q-1] != '\\') q--; *(u64*)e = o[q] ? d + 2*q : 0; } } }
    else if (E("GetCurrentDirectoryW") || E("GetTempPathW")) { const char *p = E("GetTempPathW") ? "C:\\save\\" : "C:\\game"; int n = 0; while (p[n]) n++; if (a > n) { unsigned short *o = (void*)b; for (int i = 0; i <= n; i++) o[i] = p[i]; r = n; } else r = n + 1; }
    else if (E("CreateDirectoryW")) { curto((void*)a, w); norm(w, t); if (!arq_pasta(t) && ncri < 64) snprintf(criadas[ncri++], 200, "%s", t); }
    else if (k < 0) return 0;
    else if (E("ReadFile")) { u64 pos = e || !sp[5] ? ab[k].pos : *(unsigned*)(sp[5]+16); u64 q = d & 0xffffffff; if (e) { pos = ab[k].pos; if (sp[5]) pos = *(unsigned*)(sp[5]+16); }
        u64 resto = f && pos < f->n ? f->n - pos : 0; if (q > resto) q = resto; if (q) __builtin_memcpy((void*)b, f->d + pos, q); ab[k].pos = pos + q; if (e) *(unsigned*)e = q; }
    else if (E("WriteFile")) { if (e) *(unsigned*)e = d; }
    else if (E("GetFileSizeEx")) *(u64*)b = f ? f->n : 0; else if (E("GetFileSize")) { r = f ? f->n : 0; if (b) *(unsigned*)b = 0; }
    else if (E("SetFilePointerEx") || E("SetFilePointer")) { int ex = E("SetFilePointerEx"), m = ex ? e : e; long long off = ex ? (long long)b : (int)b; u64 base = m == 1 ? ab[k].pos : m == 2 ? (f ? f->n : 0) : 0; ab[k].pos = base + off; if (ex) { if (d) *(u64*)d = ab[k].pos; } else r = ab[k].pos; }
    else if (E("GetFileType")) r = 1;
    else if (E("GetFileInformationByHandleEx") && b == 1) { u64 *o = (void*)d; o[0] = o[1] = f ? f->n : 0; o[2] = 1; }
    else if (E("CloseHandle")) ab[k].usado = 0;
    else return 0;
    sair(r); return 1;
}
