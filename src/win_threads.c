static Obj_ *obj_de(u64 h) { u64 i = (h - HB)/4; return h >= HB && i < (u64)nob ? &ob[i] : 0; }
static u64 novo_obj(int tipo, int manual, int n, int max) { if (nob >= 1024) return 0; ob[nob] = (Obj_){tipo, manual, n, max, 0, 0}; return HB + 4*nob++; }
static u8 *novo_teb(u64 *vtls) { u64 *t = (u64*)alocar(0x2000); if (!t) return 0; t[0x30/8] = (u64)t; t[0x58/8] = (u64)vtls; t[0x60/8] = (u64)t + 0x1000; t[0x1010/8] = (u64)pe.mod[0].img; return (u8*)t; }
static u64 criar_thread(u64 ini, u64 arg, int susp) {
    if (nth >= MAXT) return 0; Th *t = &tds[nth]; __builtin_memset(t, 0, sizeof *t);
    for (int i = 0; i < pe.ntls; i++) { u64 b = alocar(pe.tlsz[i] + 16); if (!b) return 0; __builtin_memcpy((void*)b, pe.tlsini[i], pe.tlsn[i]); t->vtls[i] = b; }
    t->pilha = (u8*)alocar(1 << 20); t->teb = novo_teb(t->vtls); if (!t->pilha || !t->teb) return 0;
    u64 h = novo_obj(4, 1, 0, 1); if (!h) return 0; t->id = (h - HB)/4 + 1000; t->vivo = 1; t->susp = susp;
    t->c.teb = (u64)t->teb; t->c.xcr0 = 7; t->c.r[1] = arg; t->c.r[4] = ((u64)t->pilha + (1<<20) - 64) & ~15ULL; push(&t->c, API_BASE + 16*FIM_THREAD); t->c.ip = ini;
    nth++; return h;
}
static void fim_thread(void) { tds[cur].vivo = 0; for (int i = 1; i < nob; i++) if (ob[i].tipo == 4 && i + 1000 == tds[cur].id) ob[i].n = 1; }
static int pronto(Obj_ *o) { return !o || (o->tipo == 3 ? !o->dono || o->dono == tds[cur].id : o->n > 0); }
static void tomar(Obj_ *o) { if (!o) return; if (o->tipo == 3) { o->dono = tds[cur].id; o->rec++; } else if (o->tipo == 2) o->n--; else if (o->tipo == 1 && !o->manual) o->n = 0; }
/* devolve 0: nao e daqui; 1: respondida; 2: a thread cede a vez (se ip nao andou, a API repete) */
static int threads_api(const char *nm) {
    CPU *c = &pe.c; u64 a = c->r[1], b = c->r[2], d = c->r[8], e = c->r[9], *sp = (u64*)c->r[4], r = 1; Th *t = &tds[cur]; u64 agora = clock_gettime_nsec_np(4);
#define E(s) !strcmp(nm, s)
    if (E("CreateThread") || E("_beginthreadex")) { r = criar_thread(d, e, (sp[5] & 4) != 0); if (r && sp[6]) *(unsigned*)sp[6] = tds[nth-1].id; }
    else if (E("ResumeThread")) { int id = (a - HB)/4 + 1000; r = 0; for (int i = 0; i < nth; i++) if (tds[i].id == id) { r = tds[i].susp; tds[i].susp = 0; } }
    else if (E("ExitThread") || E("_endthreadex")) { fim_thread(); return 2; }
    else if (E("GetCurrentThreadId")) r = t->id;
    else if (E("Sleep") || E("SleepEx")) { t->acorda = agora + (a & 0xffffffff)*1000000ULL; sair(0); return 2; }
    else if (E("TlsAlloc") || E("FlsAlloc")) { static int n = 1; r = n < 128 ? n++ : 0xffffffff; }
    else if (E("TlsSetValue") || E("FlsSetValue")) t->tls[a & 127] = b;
    else if (E("TlsGetValue") || E("FlsGetValue")) r = t->tls[a & 127];
    else if (E("CreateEventExW")) r = novo_obj(1, d & 1, (d & 2) != 0, 1);
    else if (E("CreateSemaphoreExW")) r = novo_obj(2, 0, (int)b, (int)d);
    else if (E("CreateEventA") || E("CreateEventW")) r = novo_obj(1, b != 0, d != 0, 1);
    else if (E("CreateSemaphoreA") || E("CreateSemaphoreW")) r = novo_obj(2, 0, (int)b, (int)d);
    else if (E("CreateMutexA") || E("CreateMutexW")) { r = novo_obj(3, 0, 0, 1); if (b) tomar(obj_de(r)); }
    else if (E("SetEvent") || E("ResetEvent")) { Obj_ *o = obj_de(a); if (o) o->n = nm[0] == 'S'; else r = 0; }
    else if (E("ReleaseSemaphore")) { Obj_ *o = obj_de(a); if (!o || o->n + (int)b > o->max) r = 0; else { if (d) *(int*)d = o->n; o->n += (int)b; } }
    else if (E("ReleaseMutex")) { Obj_ *o = obj_de(a); if (!o || o->dono != t->id) r = 0; else if (!--o->rec) o->dono = 0; }
    else if (E("WaitForSingleObject") || E("WaitForSingleObjectEx") || E("WaitForMultipleObjects") || E("WaitForMultipleObjectsEx")) {
        int multi = nm[7] == 'M', n = multi ? (int)a : 1, todos = multi && d; const u64 *h = multi ? (const u64*)b : &a; unsigned ms = multi ? e : b;
        if (n < 1 || n > 64) r = 0xffffffff;
        else { int ok = 0, qual = -1; for (int i = 0; i < n; i++) if (pronto(obj_de(h[i]))) { ok++; if (qual < 0) qual = i; }
            if (todos ? ok == n : ok) { if (todos) { for (int i = 0; i < n; i++) tomar(obj_de(h[i])); r = 0; } else { tomar(obj_de(h[qual])); r = qual; } }
            else if (ms != 0xffffffff && (!ms || (t->prazo && agora >= t->prazo))) r = 258;
            else { if (!t->prazo && ms != 0xffffffff) t->prazo = agora + ms*1000000ULL; return 2; } }
        t->prazo = 0; }
    else if (E("InitializeCriticalSection") || E("InitializeCriticalSectionEx") || E("InitializeCriticalSectionAndSpinCount") || E("InitializeSRWLock")) *(u64*)a = 0;
    else if (E("DeleteCriticalSection")) ;
    else if (E("EnterCriticalSection") || E("TryEnterCriticalSection") || E("AcquireSRWLockExclusive")) {
        unsigned *cs = (unsigned*)a;   /* dono, contagem */
        if (cs[0] && cs[0] != (unsigned)t->id) { if (nm[0] != 'T') return 2; r = 0; } else { cs[0] = t->id; cs[1]++; } }
    else if (E("LeaveCriticalSection") || E("ReleaseSRWLockExclusive")) { unsigned *cs = (unsigned*)a; if (cs[1] && !--cs[1]) cs[0] = 0; }
    else if (E("InitializeConditionVariable")) *(u64*)a = 0;
    else if (E("WakeConditionVariable") || E("WakeAllConditionVariable")) ;
    else if (E("SleepConditionVariableCS") || E("SleepConditionVariableSRW")) {   /* despertar espurio e permitido */
        unsigned *cs = (unsigned*)b;
        if (!t->cvn) { t->cvn = cs[1]; cs[0] = cs[1] = 0; t->acorda = agora + 1000000; return 2; }
        if (cs[0]) return 2; cs[0] = t->id; cs[1] = t->cvn; t->cvn = 0; }
    else if (E("TryAcquireSRWLockShared") || E("TryAcquireSRWLockExclusive") || E("AcquireSRWLockShared")) {   /* compartilhado tratado como exclusivo recursivo */
        unsigned *cs = (unsigned*)a; if (cs[0] && cs[0] != (unsigned)t->id) { if (nm[0] != 'T') return 2; r = 0; } else { cs[0] = t->id; cs[1]++; } }
    else if (E("ReleaseSRWLockShared")) { unsigned *cs = (unsigned*)a; if (cs[1] && !--cs[1]) cs[0] = 0; }
    else return 0;
    sair(r); return 1;
}
static int trocar_thread(void) {   /* proxima thread que pode rodar */
    tds[cur].c = pe.c; u64 agora = clock_gettime_nsec_np(4);
    for (int k = 1; k <= nth; k++) { int i = (cur + k) % nth; if (tds[i].vivo && !tds[i].susp && tds[i].acorda <= agora) { cur = i; pe.c = tds[i].c; tds[i].acorda = 0; return 1; } }
    return 0;
}
