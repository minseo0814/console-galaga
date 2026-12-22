/* 웹 화면이 읽어 갈 상태만 내보낸다. 규칙은 game.c 그대로다. */
#include "game.h"
static Game g;
static int out[8 + (1 + MAX_SHOTS + MAX_FOE_SHOTS + MAX_ENEMIES) * 3];
static int n;
static void add(int kind, const Body *b) { if (b->alive) { out[8 + n * 3] = kind; out[9 + n * 3] = b->x; out[10 + n * 3] = b->y; n++; } }
__attribute__((export_name("init"))) void web_init(unsigned seed) { game_init(&g, seed); }
__attribute__((export_name("step"))) int *web_step(int keys) {
    game_update(&g, keys);
    n = 0;
    add(0, &g.ship);
    for (int i = 0; i < MAX_SHOTS; i++) add(1, &g.shots[i]);
    for (int i = 0; i < MAX_FOE_SHOTS; i++) add(2, &g.foe_shots[i]);
    for (int i = 0; i < MAX_ENEMIES; i++) add(3 + g.enemies[i].row, &g.enemies[i].b);
    out[0] = (int)g.phase; out[1] = g.score; out[2] = g.wave; out[3] = g.lives;
    out[4] = g.invulnerable; out[5] = n; out[6] = g.fired; out[7] = g.hits;
    return out;
}
