#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/screen.h"

static Body body(int x0, int y0, int x1, int y1) { Body b = {x1 * FX, y1 * FX, x0 * FX, y0 * FX, 1}; return b; }

/* 2023년 코드의 판정: 이동이 끝난 좌표가 같은 칸일 때만 충돌 */
static int hit_2023(const Body *a, const Body *b) { return a->x == b->x && a->y == b->y; }

static void test_crossing_is_detected(void) {
    Body shot = body(40, 11, 40, 10), enemy = body(40, 10, 40, 11);   /* 같은 틱에 자리를 맞바꿈 */
    assert(!hit_2023(&shot, &enemy));
    assert(bodies_hit(&shot, &enemy, FX / 2, FX / 2));
}
static void test_far_objects_do_not_hit(void) {
    Body shot = body(40, 11, 40, 10), enemy = body(44, 10, 44, 10);
    assert(!bodies_hit(&shot, &enemy, FX, FX / 2));
}
static void test_move_and_fire_together(void) {
    Game g; game_init(&g, 1); game_start(&g);
    int x = g.ship.x; game_update(&g, KEY_LEFT | KEY_FIRE);
    assert(g.ship.x < x && g.fired == 1);
}
static void test_shot_limit(void) {
    Game g; game_init(&g, 1); game_start(&g);
    for (int t = 0; t < 300; t++) {
        game_update(&g, KEY_FIRE);
        int n = 0; for (int i = 0; i < MAX_SHOTS; i++) n += g.shots[i].alive;
        assert(n <= MAX_SHOTS);
    }
}
static void test_ship_stays_inside(void) {
    const int keys[] = {KEY_LEFT | KEY_UP, KEY_RIGHT | KEY_DOWN};
    for (int k = 0; k < 2; k++) {
        Game g; game_init(&g, 2); game_start(&g); g.lives = 1000;
        for (int t = 0; t < 600; t++) { game_update(&g, keys[k]); assert(g.ship.x >= 0 && g.ship.x < FIELD_W * FX && g.ship.y >= 0 && g.ship.y < FIELD_H * FX); }
    }
}
static void test_wave_and_clear(void) {
    Game g; game_init(&g, 3); game_start(&g);
    for (int w = 1; w <= LAST_WAVE; w++) {
        assert(g.phase == PHASE_PLAY && g.wave == w && enemies_left(&g) == MAX_ENEMIES);
        for (int i = 0; i < MAX_ENEMIES; i++) g.enemies[i].b.alive = 0;
        game_update(&g, 0);
    }
    assert(g.phase == PHASE_CLEAR);
}
static void test_game_over_and_restart(void) {
    Game g; game_init(&g, 4); game_start(&g);
    for (int t = 0; t < 200000 && g.phase == PHASE_PLAY; t++) game_update(&g, 0);
    assert(g.phase == PHASE_OVER && g.lives == 0);
    game_update(&g, KEY_START);
    assert(g.phase == PHASE_PLAY && g.lives == 3 && g.score == 0);
}
static void test_same_seed_same_result(void) {
    Game a, b; memset(&a, 0, sizeof a); memset(&b, 0, sizeof b);
    game_init(&a, 7); game_init(&b, 7); game_start(&a); game_start(&b);
    for (int t = 0; t < 3000; t++) { int k = (t / 20) % 3 == 0 ? KEY_LEFT | KEY_FIRE : KEY_RIGHT | KEY_FIRE; game_update(&a, k); game_update(&b, k); }
    assert(!memcmp(&a, &b, sizeof a));
}
/* 화면 갱신량: 전체 지우기와 달라진 칸만 그리기를 비교 */
static void report_redraw(void) {
    Game g; Screen before, after; long cells = 0; int frames = 0;
    game_init(&g, 11); game_start(&g); screen_compose(&before, &g);
    for (int t = 0; t < 1800; t++) {
        if (g.phase != PHASE_PLAY) game_start(&g);
        game_update(&g, (t / 40) % 2 ? KEY_LEFT | KEY_FIRE : KEY_RIGHT | KEY_FIRE);
        screen_compose(&after, &g); cells += screen_diff(&before, &after, 0); before = after; frames++;
    }
    printf("redraw: %.1f of %d cells per frame (%d frames)\n", (double)cells / frames, SCREEN_W * SCREEN_H_ROWS, frames);
}
int main(void) {
    test_crossing_is_detected(); test_far_objects_do_not_hit(); test_move_and_fire_together(); test_shot_limit();
    test_ship_stays_inside(); test_wave_and_clear(); test_game_over_and_restart(); test_same_seed_same_result();
    puts("8 tests passed"); report_redraw();
    return 0;
}
