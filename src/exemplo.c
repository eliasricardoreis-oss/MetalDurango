#include <windows.h>
void start(void) {
    unsigned *px = VirtualAlloc(0, 240*320*4, MEM_COMMIT, PAGE_READWRITE); HDC dc = GetDC(0);
    BITMAPINFO bi = {{40, 240, -320, 1, 32}};
    int x = 20, y = 40, dx = 3, dy = 4;
    for (int t = 0;; t++) {
        for (int j = 0; j < 320; j++) for (int i = 0; i < 240; i++) px[j*240+i] = (((i + t*2) ^ (j + t)) & 127) | (j/3 << 8);
        for (int j = 0; j < 40; j++) for (int i = 0; i < 40; i++) px[(y+j)*240+x+i] = 0xffcc00;
        x += dx; y += dy; if (x <= 3 || x >= 196) dx = -dx; if (y <= 4 || y >= 275) dy = -dy;
        StretchDIBits(dc, 0, 0, 240, 320, 0, 0, 240, 320, px, &bi, 0, SRCCOPY); Sleep(16);
    }
}
