#include <windows.h>
static CRITICAL_SECTION cs; static volatile long total; static DWORD slot;
static DWORD WINAPI f(void *p) { TlsSetValue(slot, p); for (int i = 0; i < 2000; i++) { EnterCriticalSection(&cs); total++; LeaveCriticalSection(&cs); }
    Sleep(5); SetEvent((HANDLE)TlsGetValue(slot)); return 0; }
void start(void) { HANDLE ev[4], h[4]; slot = TlsAlloc(); InitializeCriticalSection(&cs);
    for (int i = 0; i < 4; i++) { ev[i] = CreateEventA(0, 1, 0, 0); h[i] = CreateThread(0, 0, f, ev[i], 0, 0); }
    WaitForMultipleObjects(4, ev, TRUE, INFINITE); WaitForMultipleObjects(4, h, TRUE, INFINITE);
    ExitProcess(total == 8000 ? 42 : 1); }
