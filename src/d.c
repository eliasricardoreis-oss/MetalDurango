__declspec(dllexport) float escala(int t) { return (t % 60) / 59.0f; }
int __stdcall DllMain(void *h, unsigned long r, void *p) { return 1; }
