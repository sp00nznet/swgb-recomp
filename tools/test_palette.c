/* Standalone Windows test. See docs/testing.md. No game files or display. */
#define WIN32_LEAN_AND_MEAN
#define CINTERFACE
#include <windows.h>
#include <ddraw.h>
#include <stdio.h>
#include "softdd.h"
#include "present/present.h"

int swgb_res_w, swgb_res_h;
int present_show(void* hwnd, const present_frame* frame) { return 0; }

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "Failed: %s\n", #expr); return 1; } } while (0)

static int color_is(IDirectDrawSurface* s, int r, int g, int b) {
    RGBQUAD color;
    HDC dc;
    if (s->lpVtbl->GetDC(s, &dc) != DD_OK) return 0;
    UINT n = GetDIBColorTable(dc, 43, 1, &color);
    s->lpVtbl->ReleaseDC(s, dc);
    return n == 1 && color.rgbRed == r && color.rgbGreen == g && color.rgbBlue == b;
}

int main(void) {
    IDirectDraw* dd;
    IDirectDrawSurface *front, *back;
    IDirectDrawPalette* pal;
    PALETTEENTRY entries[256] = {0};
    DDSURFACEDESC d = {0};
    softdd_headless = 1;
    CHECK(softdd_create((void**)&dd) == DD_OK);
    CHECK(dd->lpVtbl->SetDisplayMode(dd, 800, 600, 8) == DD_OK);
    d.dwSize = sizeof d;
    d.dwFlags = DDSD_CAPS;
    d.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
    CHECK(dd->lpVtbl->CreateSurface(dd, &d, &front, NULL) == DD_OK);
    d.dwFlags |= DDSD_WIDTH | DDSD_HEIGHT;
    d.dwWidth = d.dwHeight = 8;
    d.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
    CHECK(dd->lpVtbl->CreateSurface(dd, &d, &back, NULL) == DD_OK);
    CHECK(color_is(back, 43, 43, 43));
    entries[43] = (PALETTEENTRY){17, 74, 220, 0};
    CHECK(dd->lpVtbl->CreatePalette(dd, DDPCAPS_8BIT, entries, &pal, NULL) == DD_OK);
    CHECK(front->lpVtbl->SetPalette(front, pal) == DD_OK);
    CHECK(color_is(back, 17, 74, 220));
    CHECK(front->lpVtbl->SetPalette(front, NULL) == DD_OK);
    CHECK(color_is(back, 43, 43, 43));
    pal->lpVtbl->Release(pal);
    back->lpVtbl->Release(back);
    front->lpVtbl->Release(front);
    dd->lpVtbl->Release(dd);
    puts("PASS: palette attach and detach on an existing 8-bit surface");
    return 0;
}
