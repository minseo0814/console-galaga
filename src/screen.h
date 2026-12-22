#ifndef SCREEN_H
#define SCREEN_H
#include "game.h"
#define SCREEN_W FIELD_W
#define SCREEN_H_ROWS (FIELD_H + 2)
typedef struct { char cell[SCREEN_H_ROWS][SCREEN_W]; } Screen;
void screen_compose(Screen *s, const Game *g);
int  screen_diff(const Screen *before, const Screen *after, void (*put)(int x, int y, char c));
#endif
