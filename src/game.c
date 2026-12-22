#include "game.h"

static int abs_i(int v) { return v < 0 ? -v : v; }
static int min_i(int a, int b) { return a < b ? a : b; }
static int max_i(int a, int b) { return a > b ? a : b; }
static int clamp_i(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static unsigned next_random(Game *g) {
    g->seed = g->seed * 1664525u + 1013904223u;
    return g->seed >> 16;
}

/* 0~63을 한 바퀴로 보는 사인. 결과는 -256~256 */
static int wave_sin(int t) {
    static const int q[17] = {0,25,50,74,98,121,142,162,181,198,213,226,237,245,251,255,256};
    t &= 63;
    if (t < 16) return q[t];
    if (t < 32) return q[32 - t];
    if (t < 48) return -q[t - 32];
    return -q[64 - t];
}

static void place(Body *b, int x, int y) { b->x = b->prev_x = x; b->y = b->prev_y = y; b->alive = 1; }
static void move_to(Body *b, int x, int y) { b->prev_x = b->x; b->prev_y = b->y; b->x = x; b->y = y; }

static void clear_shots(Game *g) {
    for (int i = 0; i < MAX_SHOTS; i++) g->shots[i].alive = 0;
    for (int i = 0; i < MAX_FOE_SHOTS; i++) g->foe_shots[i].alive = 0;
}

static void spawn_wave(Game *g) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *e = &g->enemies[i];
        e->row = i / ENEMY_COLS;
        e->home_x = (12 + (i % ENEMY_COLS) * 8) * FX;
        e->home_y = (3 + e->row * 2) * FX;
        e->mode = ENEMY_FORMATION;
        e->dive_tick = e->dive_x = 0;
        place(&e->b, e->home_x, e->home_y);
    }
    g->sway = 0;
    g->sway_dir = 1;
    clear_shots(g);
}

static void place_ship(Game *g) {
    place(&g->ship, FIELD_W / 2 * FX, (FIELD_H - 2) * FX);
    g->invulnerable = 2 * TICKS_PER_SEC;
}

void game_init(Game *g, unsigned seed) {
    unsigned char *p = (unsigned char *)g;
    for (unsigned i = 0; i < sizeof *g; i++) p[i] = 0;
    g->seed = seed;
    g->lives = 3;
    g->wave = 1;
    g->phase = PHASE_READY;
    place_ship(g);
    spawn_wave(g);
}

void game_start(Game *g) {
    unsigned seed = next_random(g);
    game_init(g, seed);
    g->phase = PHASE_PLAY;
}

/* 이동과 발사를 따로 처리해 움직이면서 쏠 수 있다. */
static void move_ship(Game *g, int keys) {
    const int speed = 170;
    int x = g->ship.x, y = g->ship.y;
    if (keys & KEY_LEFT)  x -= speed;
    if (keys & KEY_RIGHT) x += speed;
    if (keys & KEY_UP)    y -= speed / 2;
    if (keys & KEY_DOWN)  y += speed / 2;
    move_to(&g->ship, clamp_i(x, 2 * FX, (FIELD_W - 3) * FX), clamp_i(y, (FIELD_H - 8) * FX, (FIELD_H - 2) * FX));
}

static void player_fire(Game *g, int keys) {
    for (int i = 0; i < MAX_SHOTS; i++) {
        Body *s = &g->shots[i];
        if (!s->alive) continue;
        move_to(s, s->x, s->y - FX);
        if (s->y < 0) s->alive = 0;
    }
    if (g->cooldown > 0) g->cooldown--;
    if (!(keys & KEY_FIRE) || g->cooldown) return;
    for (int i = 0; i < MAX_SHOTS; i++) {
        if (g->shots[i].alive) continue;
        place(&g->shots[i], g->ship.x, g->ship.y - FX);
        g->cooldown = 6;
        g->fired++;
        return;
    }
}

static void move_enemies(Game *g) {
    g->sway += g->sway_dir * (24 + g->wave * 8);
    if (abs_i(g->sway) > 8 * FX) g->sway_dir = g->sway > 0 ? -1 : 1;

    int divers = 0;
    for (int i = 0; i < MAX_ENEMIES; i++)
        divers += g->enemies[i].b.alive && g->enemies[i].mode == ENEMY_DIVE;

    if (divers < g->wave && g->tick % 45 == 0) {
        int start = (int)(next_random(g) % MAX_ENEMIES);
        for (int n = 0; n < MAX_ENEMIES; n++) {
            Enemy *e = &g->enemies[(start + n) % MAX_ENEMIES];
            if (!e->b.alive || e->mode == ENEMY_DIVE) continue;
            e->mode = ENEMY_DIVE;
            e->dive_tick = 0;
            e->dive_x = e->b.x;
            break;
        }
    }
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *e = &g->enemies[i];
        if (!e->b.alive) continue;
        if (e->mode == ENEMY_FORMATION) {
            move_to(&e->b, e->home_x + g->sway, e->home_y);
            continue;
        }
        e->dive_tick++;
        e->dive_x += clamp_i(g->ship.x - e->dive_x, -40, 40);          /* 플레이어 쪽으로 조금씩 휜다 */
        int x = clamp_i(e->dive_x + wave_sin(e->dive_tick) * 6, FX, (FIELD_W - 2) * FX);
        move_to(&e->b, x, e->b.y + 70 + g->wave * 14);
        if (e->b.y > FIELD_H * FX) {                                   /* 화면을 지나가면 대열로 복귀 */
            e->mode = ENEMY_FORMATION;
            place(&e->b, e->home_x + g->sway, e->home_y);
        }
    }
}

static void enemy_fire(Game *g) {
    for (int i = 0; i < MAX_FOE_SHOTS; i++) {
        Body *s = &g->foe_shots[i];
        if (!s->alive) continue;
        move_to(s, s->x, s->y + 110 + g->wave * 12);
        if (s->y > FIELD_H * FX) s->alive = 0;
    }
    if (g->tick % (unsigned)max_i(12, 34 - g->wave * 6)) return;
    int start = (int)(next_random(g) % MAX_ENEMIES);
    for (int n = 0; n < MAX_ENEMIES; n++) {
        const Enemy *e = &g->enemies[(start + n) % MAX_ENEMIES];
        if (!e->b.alive || e->b.y > (FIELD_H - 9) * FX) continue;
        for (int i = 0; i < MAX_FOE_SHOTS; i++)
            if (!g->foe_shots[i].alive) { place(&g->foe_shots[i], e->b.x, e->b.y + FX); return; }
        return;
    }
}

/* 한 틱 동안 두 물체가 지나간 구간을 비교한다. 현재 좌표만 비교하면 서로 엇갈릴 때 충돌을 놓친다. */
int bodies_hit(const Body *a, const Body *b, int half_w, int half_h) {
    int x0 = a->prev_x - b->prev_x, x1 = a->x - b->x;
    int y0 = a->prev_y - b->prev_y, y1 = a->y - b->y;
    return min_i(x0, x1) <= half_w && max_i(x0, x1) >= -half_w &&
           min_i(y0, y1) <= half_h && max_i(y0, y1) >= -half_h;
}

static void lose_life(Game *g) {
    clear_shots(g);
    if (--g->lives <= 0) { g->phase = PHASE_OVER; g->ship.alive = 0; return; }
    place_ship(g);
}

static void hit_check(Game *g) {
    for (int i = 0; i < MAX_SHOTS; i++)
        for (int j = 0; j < MAX_ENEMIES && g->shots[i].alive; j++) {
            Enemy *e = &g->enemies[j];
            if (!e->b.alive || !bodies_hit(&g->shots[i], &e->b, FX + FX / 2, FX / 2)) continue;
            g->shots[i].alive = e->b.alive = 0;
            g->hits++;
            g->score += (ENEMY_ROWS - e->row) * 50 * (e->mode == ENEMY_DIVE ? 2 : 1);
        }
    if (g->invulnerable > 0) { g->invulnerable--; return; }
    for (int i = 0; i < MAX_FOE_SHOTS; i++)
        if (g->foe_shots[i].alive && bodies_hit(&g->foe_shots[i], &g->ship, FX, FX / 2)) { lose_life(g); return; }
    for (int j = 0; j < MAX_ENEMIES; j++)
        if (g->enemies[j].b.alive && bodies_hit(&g->enemies[j].b, &g->ship, 2 * FX, FX / 2)) {
            g->enemies[j].b.alive = 0;
            lose_life(g);
            return;
        }
}

int enemies_left(const Game *g) {
    int n = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) n += g->enemies[i].b.alive;
    return n;
}

static void game_clear_check(Game *g) {
    if (g->phase != PHASE_PLAY || enemies_left(g)) return;
    if (g->wave == LAST_WAVE) { g->phase = PHASE_CLEAR; return; }
    g->wave++;
    spawn_wave(g);
}

void game_update(Game *g, int keys) {
    if (g->phase != PHASE_PLAY) {
        if (keys & KEY_START) game_start(g);
        return;
    }
    g->tick++;
    move_ship(g, keys);
    player_fire(g, keys);
    move_enemies(g);
    enemy_fire(g);
    hit_check(g);
    game_clear_check(g);
}
