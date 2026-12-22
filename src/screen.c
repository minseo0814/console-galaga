#include <stdio.h>
#include <string.h>
#include "screen.h"

static void put_text(Screen *s, int x, int y, const char *t) {
    for (; *t; t++, x++)
        if (x >= 0 && x < SCREEN_W && y >= 0 && y < SCREEN_H_ROWS) s->cell[y][x] = *t;
}

void screen_compose(Screen *s, const Game *g) {
    static const char *art[ENEMY_ROWS] = {"<W>", "{V}", "(v)"};
    char line[SCREEN_W + 1];
    memset(s->cell, ' ', sizeof s->cell);
    snprintf(line, sizeof line, " SCORE %05d   WAVE %d/%d   LIVES %d", g->score, g->wave, LAST_WAVE, g->lives);
    put_text(s, 0, 0, line);
    for (int i = 0; i < MAX_ENEMIES; i++)
        if (g->enemies[i].b.alive) put_text(s, g->enemies[i].b.x / FX - 1, g->enemies[i].b.y / FX + 1, art[g->enemies[i].row]);
    for (int i = 0; i < MAX_FOE_SHOTS; i++)
        if (g->foe_shots[i].alive) put_text(s, g->foe_shots[i].x / FX, g->foe_shots[i].y / FX + 1, "*");
    for (int i = 0; i < MAX_SHOTS; i++)
        if (g->shots[i].alive) put_text(s, g->shots[i].x / FX, g->shots[i].y / FX + 1, "|");
    if (g->ship.alive && (g->invulnerable / 4) % 2 == 0) put_text(s, g->ship.x / FX - 1, g->ship.y / FX + 1, "<O>");
    if (g->phase == PHASE_READY) put_text(s, 24, 13, "ENTER: START   SPACE: FIRE   Q: QUIT");
    if (g->phase == PHASE_CLEAR) put_text(s, 26, 13, "GAME CLEAR   ENTER: AGAIN");
    if (g->phase == PHASE_OVER)  put_text(s, 27, 13, "GAME OVER   ENTER: AGAIN");
}

/* 달라진 칸만 다시 그린다. 화면 전체를 지우지 않으므로 깜빡임이 없다. */
int screen_diff(const Screen *before, const Screen *after, void (*put)(int, int, char)) {
    int n = 0;
    for (int y = 0; y < SCREEN_H_ROWS; y++)
        for (int x = 0; x < SCREEN_W; x++)
            if (before->cell[y][x] != after->cell[y][x]) { n++; if (put) put(x, y, after->cell[y][x]); }
    return n;
}
