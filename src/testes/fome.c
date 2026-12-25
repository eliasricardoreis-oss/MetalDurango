/* 4 threads esperando um evento + thread principal so calculando (como o print: parse das configuracoes) */
#include <windows.h>
static HANDLE ev; static DWORD WINAPI w(void *p) { WaitForMultipleObjectsEx(1, &ev, 0, INFINITE, 0); return 0; }
void start(void) { ev = CreateEventA(0, 1, 0, 0); for (int i = 0; i < 4; i++) CreateThread(0, 0, w, 0, 0, 0);
    volatile unsigned x = 0; for (unsigned i = 0; i < 20000000; i++) x += i; SetEvent(ev); ExitProcess(42); }
