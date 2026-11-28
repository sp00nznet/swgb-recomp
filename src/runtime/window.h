/* window.c: the game on pcrecomp's presenter; and what it needs of host.c. */
#pragma once

void swgb_window_start(void);          /* a windowed run: before the game makes its window */
int  swgb_to_frame(int* x, int* y);    /* a client point -> the game's; 0 with no presenter */
int  swgb_to_client(int* x, int* y);   /* the game's point -> a client point that maps back */

void swgb_game_key(int vk, int down);  /* host.c: a key to the game's window procedure alone */
void swgb_pad_hold(int vk, int on);    /* host.c: a key or button held for the game's polls */
