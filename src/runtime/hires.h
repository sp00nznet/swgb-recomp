/* High resolution and widescreen (hires.c). */
#pragma once
#include <stdint.h>

extern int swgb_res_w, swgb_res_h;   /* the remaster's game size; 0: the game's own */

/* A size the remaster can run the game at: 800x600, or 1024x720 and up. */
int swgb_res_valid(int w, int h);

/* The F10 menu's choice (0x0: the game's own), from the next game; and the
 * size the next game will have. */
void swgb_res_next(int w, int h);
void swgb_res_chosen(int* w, int* h);
