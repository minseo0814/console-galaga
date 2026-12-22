#ifndef GAME_H
#define GAME_H
/* 게임 규칙만 담은 모듈. 화면과 키보드를 전혀 모르므로 콘솔, 웹, 테스트가 같은 코드를 쓴다. */
#define FIELD_W 80
#define FIELD_H 24
#define FX 256                 /* 좌표는 1/256칸 고정소수점 */
#define TICKS_PER_SEC 30
#define MAX_SHOTS 10           /* 2023년 과제의 ownBullets[10] */
#define MAX_FOE_SHOTS 12
#define ENEMY_ROWS 3
#define ENEMY_COLS 8
#define MAX_ENEMIES (ENEMY_ROWS * ENEMY_COLS)
#define LAST_WAVE 3

enum { KEY_LEFT = 1, KEY_RIGHT = 2, KEY_UP = 4, KEY_DOWN = 8, KEY_FIRE = 16, KEY_START = 32 };
typedef enum { PHASE_READY, PHASE_PLAY, PHASE_CLEAR, PHASE_OVER } Phase;
typedef enum { ENEMY_FORMATION, ENEMY_DIVE } EnemyMode;

typedef struct { int x, y, prev_x, prev_y, alive; } Body;
typedef struct { Body b; EnemyMode mode; int home_x, home_y, dive_x, dive_tick, row; } Enemy;
typedef struct {
    Phase phase;
    Body ship, shots[MAX_SHOTS], foe_shots[MAX_FOE_SHOTS];
    Enemy enemies[MAX_ENEMIES];
    int sway, sway_dir, cooldown, invulnerable, lives, score, wave, fired, hits;
    unsigned seed, tick;
} Game;

void game_init(Game *g, unsigned seed);
void game_start(Game *g);
void game_update(Game *g, int keys);
int  bodies_hit(const Body *a, const Body *b, int half_w, int half_h);
int  enemies_left(const Game *g);
#endif
