/*
 * window.c -- Galactic Battlegrounds on pcrecomp's presenter (runtime/present,
 * pcrecomp's docs/PRESENT.md). softdd hands each frame to present_show, which
 * takes the game's own window over at the first: resizable, per-monitor DPI
 * aware, the picture scaled on the GPU and letterboxed, its mouse mapped back
 * to the game's pixels, and
 *
 *   F12          scaling: sharp-bilinear, smooth, CRT, nearest, integer
 *   F9           color: natural or vivid
 *   Alt+Enter    borderless fullscreen and back (F11 stays the game's clock)
 *   F10          the settings menu: first the game's own menu (its F10), then
 *                the presenter's, then this file's (the resolution, the LAN host)
 *
 * The rest of this file is the pad. host.c keeps the game from undoing the
 * window (its own moves, sizes and styles for it are ignored) and takes the
 * presenter's keys out of the game's message loop. --headless and --classic
 * leave all of it out: softdd draws as it did.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "present/present.h"
#include "present/present_int.h"   /* present_fit: where the picture is, for the pad and scripted clicks */
#include "softdd.h"
#include "softdd_int.h"
#include "hires.h"
#include "window.h"

/* ---- where the picture is ----------------------------------------------- */

/* The picture's place in the client area, as the presenter draws it; 0 while
 * the presenter has no window. fw, fh: the game's size. */
static int picture(present_rect* r, int* fw, int* fh) {
    DD* d = softdd_dd();
    int cw, ch;
    present_frame f;
    if (!g_present_owns_window || !d || d->w <= 0 || d->h <= 0) return 0;
    present_client(&cw, &ch);
    memset(&f, 0, sizeof f);
    f.w = *fw = d->w;
    f.h = *fh = d->h;
    present_fit(cw, ch, &f, g_present.scale, r);
    return r->right > r->left && r->bottom > r->top;
}

int swgb_to_frame(int* x, int* y) {   /* a client point -> the game's, held to the picture */
    present_rect r;
    int fw, fh;
    if (!picture(&r, &fw, &fh)) return 0;
    int px = (int)((long long)(*x - r.left) * fw / (r.right - r.left));
    int py = (int)((long long)(*y - r.top) * fh / (r.bottom - r.top));
    *x = px < 0 ? 0 : px >= fw ? fw - 1 : px;
    *y = py < 0 ? 0 : py >= fh ? fh - 1 : py;
    return 1;
}

int swgb_to_client(int* x, int* y) {   /* the game's point -> a client point that maps back to it */
    present_rect r;
    int fw, fh;
    if (!picture(&r, &fw, &fh)) return 0;
    *x = r.left + (int)(((long long)*x * (r.right - r.left) + fw - 1) / fw);
    *y = r.top + (int)(((long long)*y * (r.bottom - r.top) + fh - 1) / fh);
    return 1;
}

/* ---- the F10 menu: the game's items ------------------------------------- */

enum { ID_RES = 0x100, ID_LAN = 0x180 };
#ifndef SWGB_CC
static const int k_sizes[][2] = {
    { 0, 0 },           /* the game's own (Options, Screen Size) */
    { 1024, 768 }, { 1280, 1024 }, { 1366, 768 }, { 1600, 900 }, { 1920, 1080 },
    { 2560, 1080 }, { 2560, 1440 }, { 3440, 1440 }, { 3840, 2160 },
    { -1, -1 },         /* the screen's */
};
#define NSIZES (int)(sizeof k_sizes / sizeof k_sizes[0])

static void size_of(int i, int* w, int* h) {
    *w = k_sizes[i][0], *h = k_sizes[i][1];
    if (*w < 0) *w = GetSystemMetrics(SM_CXSCREEN), *h = GetSystemMetrics(SM_CYSCREEN);
}
#endif

static void swgb_menu(void* mv) {
    HMENU m = (HMENU)mv;
    char label[96];
#ifndef SWGB_CC
    HMENU res = CreatePopupMenu();
    int cw, ch;
    swgb_res_chosen(&cw, &ch);
    for (int i = 0; i < NSIZES; i++) {
        int w, h;
        size_of(i, &w, &h);
        if (!k_sizes[i][0]) strcpy(label, "The game's own (Options, Screen Size)");
        else if (k_sizes[i][0] < 0) sprintf(label, "The screen's: %dx%d", w, h);
        else sprintf(label, "%dx%d%s", w, h, w * 3 == h * 4 || w * 4 == h * 5 ? "" : "  widescreen");
        if (k_sizes[i][0] && !swgb_res_valid(w, h)) continue;
        AppendMenuA(res, MF_STRING | (w == cw && h == ch ? MF_CHECKED : 0), ID_RES + i, label);
    }
    AppendMenuA(m, MF_POPUP, (UINT_PTR)res, "Resolution (from the next game)");
#endif
    const char* host = getenv("PCRECOMP_DPLAY_HOST");
    snprintf(label, sizeof label, "LAN host: %s...", host && *host ? host : "the LAN only");
    AppendMenuA(m, MF_STRING, ID_LAN, label);
}

/* A one-line question in a dialog made in memory: the LAN host. */
static char g_answer[128];

static INT_PTR CALLBACK ask_proc(HWND d, UINT m, WPARAM w, LPARAM l) {
    (void)l;
    if (m == WM_INITDIALOG) { SetDlgItemTextA(d, 100, g_answer); return TRUE; }
    if (m == WM_COMMAND && (LOWORD(w) == IDOK || LOWORD(w) == IDCANCEL)) {
        if (LOWORD(w) == IDOK) GetDlgItemTextA(d, 100, g_answer, sizeof g_answer);
        EndDialog(d, LOWORD(w));
        return TRUE;
    }
    return FALSE;
}

static WORD* dlg_text(WORD* p, const char* s) {
    while ((*p++ = (WORD)(unsigned char)*s++)) ;
    return p;
}

static WORD* dlg_item(WORD* p, DWORD style, short x, short y, short cx, short cy, WORD id, WORD cls, const char* text) {
    DLGITEMTEMPLATE* it = (DLGITEMTEMPLATE*)(((uintptr_t)p + 3) & ~(uintptr_t)3);   /* items are DWORD-aligned */
    it->style = style | WS_CHILD | WS_VISIBLE;
    it->dwExtendedStyle = 0;
    it->x = x, it->y = y, it->cx = cx, it->cy = cy, it->id = id;
    p = (WORD*)(it + 1);
    *p++ = 0xFFFF, *p++ = cls;   /* 0x80 button, 0x81 edit, 0x82 static */
    p = dlg_text(p, text);
    *p++ = 0;                    /* no creation data */
    return p;
}

static int ask_lan_host(void) {
    static DWORD t[512];
    DLGTEMPLATE* d = (DLGTEMPLATE*)t;
    d->style = DS_MODALFRAME | DS_CENTER | DS_SETFONT | WS_POPUP | WS_CAPTION | WS_SYSMENU;
    d->dwExtendedStyle = 0, d->cdit = 4, d->x = d->y = 0, d->cx = 230, d->cy = 74;
    WORD* p = (WORD*)(d + 1);
    *p++ = 0, *p++ = 0;   /* no menu, the dialog class */
    p = dlg_text(p, "LAN host");
    *p++ = 9;
    p = dlg_text(p, "Segoe UI");
    p = dlg_item(p, SS_LEFT, 7, 7, 216, 20, 0xFFFF, 0x82,
                 "Where else to look for LAN games, besides the LAN's broadcast: addresses, comma-separated (empty: the LAN only).");
    p = dlg_item(p, ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP, 7, 31, 216, 13, 100, 0x81, "");
    p = dlg_item(p, BS_DEFPUSHBUTTON | WS_TABSTOP, 119, 52, 50, 14, IDOK, 0x80, "OK");
    p = dlg_item(p, BS_PUSHBUTTON | WS_TABSTOP, 173, 52, 50, 14, IDCANCEL, 0x80, "Cancel");
    const char* host = getenv("PCRECOMP_DPLAY_HOST");
    lstrcpynA(g_answer, host ? host : "", sizeof g_answer);
    return DialogBoxIndirectParamA(GetModuleHandleA(NULL), d, (HWND)present_window(), ask_proc, 0) == IDOK;
}

static void swgb_command(int id) {
#ifndef SWGB_CC
    if (id >= ID_RES && id < ID_RES + NSIZES) {
        int w, h;
        char v[32];
        size_of(id - ID_RES, &w, &h);
        if (!k_sizes[id - ID_RES][0]) strcpy(v, "game");
        else if (k_sizes[id - ID_RES][0] < 0) strcpy(v, "screen");
        else sprintf(v, "%dx%d", w, h);
        swgb_res_next(w, h);
        present_ini_set("swgb", "resolution", v);
        fprintf(stderr, "[window] resolution %s, from the next game\n", v);
        return;
    }
#endif
    if (id == ID_LAN && ask_lan_host()) {
        _putenv_s("PCRECOMP_DPLAY_HOST", g_answer);   /* dplay32 reads it at each search */
        present_ini_set("swgb", "lan_host", g_answer);
        fprintf(stderr, "[window] LAN host \"%s\"\n", g_answer);
    }
}

/* The settings menu's first item, the game's own menu: its F10, to the game
 * alone (the presenter's procedure would take it for its own menu). */
static void swgb_key(int sc, int down) {
    if (sc == 0x44) swgb_game_key(VK_F10, down);
}

present_hooks present_title = {
#ifdef SWGB_CC
    .name = "Star Wars Galactic Battlegrounds: Clone Campaigns (recompiled)",
    .ini = "swgbccrecomp.ini",
#else
    .name = "Star Wars Galactic Battlegrounds (recompiled)",
    .ini = "swgbrecomp.ini",        /* the host's settings too, whatever the program's name */
#endif
    .section = "swgb",
    .scale = PRESENT_SHARP,
    .game_keys = PRESENT_KEY_F11,   /* the game's clock */
    .menu_key = 0x44,               /* F10: the game's menu */
    .menu_label = "Game menu (the game's F10)",
    .key = swgb_key,
    .menu = swgb_menu,
    .command = swgb_command,
};

/* ---- the pad ------------------------------------------------------------- */

/* An Xbox controller, read by the presenter while the window is in front:
 *
 *   left stick          the pointer (faster the further it is pushed)
 *   A, B                left and right button (select; move, attack)
 *   right stick, D-pad  scroll the map (the arrow keys)
 *   X, Y, LB, Start     by controller.ini: next idle worker (.), next idle
 *                       soldier (,), the command center (H), Esc
 *
 * The pointer is Windows' own, moved over the picture, so the mouse and the
 * pad share it. Off with the menu's "Xbox controller" or --no-pad. */
static const char k_pad_ini[] =
"; Star Wars: Galactic Battlegrounds recompiled -- Xbox controller.\r\n"
"; The left stick is the pointer, A and B are the mouse buttons, the right stick\r\n"
"; and the D-pad scroll the map: those are set in the game, not here. Each input\r\n"
"; below presses a key, so it does whatever that key does in the game. Delete\r\n"
"; this file to get these back.\r\n"
";\r\n"
"; Keys: a letter or digit, SPACE CTRL SHIFT ALT TAB ENTER ESCAPE BACKSPACE,\r\n"
"; UPARROW DOWNARROW LEFTARROW RIGHTARROW, F1-F12, INS DEL HOME END PGUP PGDN,\r\n"
"; [ ] SEMICOLON ' , . / - = `, or NONE.\r\n"
"\r\n"
"x = .              ; the next idle worker\r\n"
"y = ,              ; the next idle soldier\r\n"
"lb = H             ; the command center\r\n"
"rb = NONE\r\n"
"lt = NONE\r\n"
"rt = NONE\r\n"
"start = ESCAPE\r\n"
"back = NONE\r\n"
"left_stick = NONE\r\n"
"right_stick = NONE\r\n"
"a = NONE           ; the left button\r\n"
"b = NONE           ; the right button\r\n"
"dpad_up = NONE     ; the D-pad scrolls\r\n"
"dpad_down = NONE\r\n"
"dpad_left = NONE\r\n"
"dpad_right = NONE\r\n"
"stick_up = NONE    ; the left stick is the pointer\r\n"
"stick_down = NONE\r\n"
"stick_left = NONE\r\n"
"stick_right = NONE\r\n"
"\r\n"
"stick_deadzone = 0.30  ; 0..1 of the stick's travel that is ignored\r\n"
"trigger_press = 60     ; 0..255 of a trigger's travel that counts as pressed\r\n";

static void pad_button(HWND w, UINT down_msg, int vk, int on, int x, int y) {
    swgb_pad_hold(vk, on);
    PostMessageA(w, on ? down_msg : down_msg + 1, on ? (vk == VK_LBUTTON ? MK_LBUTTON : MK_RBUTTON) : 0, MAKELPARAM(x, y));
}

/* Once a frame, from softdd. */
static void pad_tick(const uint8_t* bits, int w, int h, int pitch, long frame) {
    static unsigned prev;
    static float carry_x, carry_y;
    present_pad g;
    present_rect r;
    int fw, fh;
    (void)bits, (void)w, (void)h, (void)pitch, (void)frame;
    HWND wnd = (HWND)present_window();
    int on = present_pad_on && present_pad_read(&g);
    if (!on) memset(&g, 0, sizeof g);
    if (!on && !prev) return;
    unsigned b = g.buttons;

    /* scrolling: the right stick or the D-pad, held as the arrow keys */
    swgb_pad_hold(VK_UP, (b & PRESENT_PAD_UP) || g.ry < -0.5f);
    swgb_pad_hold(VK_DOWN, (b & PRESENT_PAD_DOWN) || g.ry > 0.5f);
    swgb_pad_hold(VK_LEFT, (b & PRESENT_PAD_LEFT) || g.rx < -0.5f);
    swgb_pad_hold(VK_RIGHT, (b & PRESENT_PAD_RIGHT) || g.rx > 0.5f);

    if (!wnd || !picture(&r, &fw, &fh)) { prev = b; return; }
    POINT c;
    GetCursorPos(&c);
    ScreenToClient(wnd, &c);
    /* the pointer: a dead zone, then a speed growing with the square of the
     * push, up to the picture's width in about half a second */
    float mag = sqrtf(g.lx * g.lx + g.ly * g.ly);
    if (mag > 0.24f) {
        float k = (mag - 0.24f) / 0.76f, v = 1.0f + k * k * (r.right - r.left) / 30.0f;
        carry_x += g.lx / mag * k * v, carry_y += g.ly / mag * k * v;
        int dx = (int)carry_x, dy = (int)carry_y;
        carry_x -= dx, carry_y -= dy;
        c.x += dx, c.y += dy;
        c.x = c.x < r.left ? r.left : c.x >= r.right ? r.right - 1 : c.x;
        c.y = c.y < r.top ? r.top : c.y >= r.bottom ? r.bottom - 1 : c.y;
        POINT s = c;
        ClientToScreen(wnd, &s);
        SetCursorPos(s.x, s.y);
        if (b & (PRESENT_PAD_A | PRESENT_PAD_B))   /* a drag: the box selection */
            PostMessageA(wnd, WM_MOUSEMOVE, (b & PRESENT_PAD_A ? MK_LBUTTON : 0) | (b & PRESENT_PAD_B ? MK_RBUTTON : 0),
                         MAKELPARAM(c.x, c.y));
    }
    if ((b ^ prev) & PRESENT_PAD_A) pad_button(wnd, WM_LBUTTONDOWN, VK_LBUTTON, (b & PRESENT_PAD_A) != 0, c.x, c.y);
    if ((b ^ prev) & PRESENT_PAD_B) pad_button(wnd, WM_RBUTTONDOWN, VK_RBUTTON, (b & PRESENT_PAD_B) != 0, c.x, c.y);
    prev = b;
}

/* The presenter for a windowed run: before the game makes its window (and
 * after present_dpi_aware). The first window takes the shape of the size the
 * game will play at. */
void swgb_window_start(void) {
#ifndef SWGB_CC
    int w, h;
    swgb_res_chosen(&w, &h);
    if (w > 0 && h > 0) present_title.shape_w = w, present_title.shape_h = h;
#endif
    present_pad_keys(k_pad_ini);
    softdd_on_present = pad_tick;
    softdd_presenter = 1;
}
