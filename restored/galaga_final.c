/*
 * 갤러그 최종 과제 복원본
 *
 * 2023년 12월에 제출한 최종 코드는 남아 있지 않다. 이 파일은 최종 보고서의 함수 구성과
 * 13주차 코드(original/galaga_2023.c)를 바탕으로 2026년 12월에 AI(Claude)와 다시 작성했다.
 */
#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include <windows.h>

#define SCREEN_WIDTH 80
#define SCREEN_HEIGHT 24
#define PLAYER_BULLETS 10
#define ENEMY_BULLETS 5
#define ENEMIES 15

struct Object {
    int x, y;
    int alive;
    int direction;
};

struct Object ownShip = { SCREEN_WIDTH / 2, SCREEN_HEIGHT - 2, 1, 0 };
struct Object ownBullets[PLAYER_BULLETS];
struct Object enemyShips[ENEMIES];
struct Object enemyBullets[ENEMY_BULLETS];
int frame = 0;

void gotoxy(int x, int y) {
    COORD coord;
    coord.X = (SHORT)x;
    coord.Y = (SHORT)y;
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}

void drawCharAt(int x, int y, char character) {
    gotoxy(x, y);
    putchar(character);
}

int isPressed(int key) {
    return (GetAsyncKeyState(key) & 0x8000) != 0;
}

void initGame(void) {
    for (int i = 0; i < ENEMIES; i++) {
        enemyShips[i].x = 10 + (i % 5) * 12;
        enemyShips[i].y = 2 + (i / 5) * 2;
        enemyShips[i].alive = 1;
        enemyShips[i].direction = 1;
    }
}

void movePlayer(void) {
    drawCharAt(ownShip.x, ownShip.y, ' ');
    if (isPressed('A') && ownShip.x > 1) ownShip.x--;
    if (isPressed('D') && ownShip.x < SCREEN_WIDTH - 2) ownShip.x++;
    if (isPressed('W') && ownShip.y > SCREEN_HEIGHT / 2) ownShip.y--;
    if (isPressed('S') && ownShip.y < SCREEN_HEIGHT - 2) ownShip.y++;
}

/* 플레이어 총알 발사와 이동 */
void Playerfire(void) {
    for (int i = 0; i < PLAYER_BULLETS; i++) {
        if (!ownBullets[i].alive) continue;
        drawCharAt(ownBullets[i].x, ownBullets[i].y, ' ');
        ownBullets[i].y--;
        if (ownBullets[i].y <= 0) ownBullets[i].alive = 0;
    }
    if (!isPressed(VK_SPACE) || frame % 4 != 0) return;
    for (int i = 0; i < PLAYER_BULLETS; i++) {
        if (ownBullets[i].alive) continue;
        ownBullets[i].x = ownShip.x;
        ownBullets[i].y = ownShip.y - 1;
        ownBullets[i].alive = 1;
        break;
    }
}

/* 적의 이동. 바닥까지 내려오면 1을 돌려준다. */
int enemy(void) {
    if (frame % 3 != 0) return 0;
    for (int i = 0; i < ENEMIES; i++) {
        if (!enemyShips[i].alive) continue;
        drawCharAt(enemyShips[i].x, enemyShips[i].y, ' ');
        int next = enemyShips[i].x + enemyShips[i].direction;
        if (next < 1 || next > SCREEN_WIDTH - 2) {
            enemyShips[i].direction *= -1;
            enemyShips[i].y++;
        } else {
            enemyShips[i].x = next;
        }
        if (enemyShips[i].y >= SCREEN_HEIGHT - 2) return 1;
    }
    return 0;
}

/* 플레이어 총알과 적의 충돌. 총알이 움직인 뒤와 적이 움직인 뒤에 각각 부른다. */
void Hitcheck(void) {
    for (int i = 0; i < PLAYER_BULLETS; i++) {
        for (int j = 0; j < ENEMIES; j++) {
            if (ownBullets[i].alive && enemyShips[j].alive &&
                ownBullets[i].x == enemyShips[j].x && ownBullets[i].y == enemyShips[j].y) {
                ownBullets[i].alive = 0;
                enemyShips[j].alive = 0;
                drawCharAt(enemyShips[j].x, enemyShips[j].y, ' ');
            }
        }
    }
}

/* 적의 총알 발사와 이동. 플레이어가 맞으면 1을 돌려준다. */
int Enemyfire(void) {
    for (int i = 0; i < ENEMY_BULLETS; i++) {
        if (!enemyBullets[i].alive) continue;
        if (enemyBullets[i].x == ownShip.x && enemyBullets[i].y == ownShip.y) return 1;
        if (frame % 2 != 0) continue;
        drawCharAt(enemyBullets[i].x, enemyBullets[i].y, ' ');
        enemyBullets[i].y++;
        if (enemyBullets[i].y >= SCREEN_HEIGHT) enemyBullets[i].alive = 0;
        else if (enemyBullets[i].x == ownShip.x && enemyBullets[i].y == ownShip.y) return 1;
    }
    if (frame % 15 != 0) return 0;

    /* 플레이어와 가로로 가장 가까운 적이 쏜다. */
    int shooter = -1, best = SCREEN_WIDTH;
    for (int i = 0; i < ENEMIES; i++) {
        int distance = enemyShips[i].x - ownShip.x;
        if (distance < 0) distance = -distance;
        if (enemyShips[i].alive && distance < best) { best = distance; shooter = i; }
    }
    for (int i = 0; i < ENEMY_BULLETS && shooter >= 0; i++) {
        if (enemyBullets[i].alive) continue;
        enemyBullets[i].x = enemyShips[shooter].x;
        enemyBullets[i].y = enemyShips[shooter].y + 1;
        enemyBullets[i].alive = 1;
        break;
    }
    return 0;
}

/* 남은 적이 없으면 1 */
int GameClearCheck(void) {
    for (int i = 0; i < ENEMIES; i++)
        if (enemyShips[i].alive) return 0;
    return 1;
}

void drawAll(void) {
    for (int i = 0; i < ENEMIES; i++)
        if (enemyShips[i].alive) drawCharAt(enemyShips[i].x, enemyShips[i].y, 'V');
    for (int i = 0; i < PLAYER_BULLETS; i++)
        if (ownBullets[i].alive) drawCharAt(ownBullets[i].x, ownBullets[i].y, '|');
    for (int i = 0; i < ENEMY_BULLETS; i++)
        if (enemyBullets[i].alive) drawCharAt(enemyBullets[i].x, enemyBullets[i].y, '*');
    drawCharAt(ownShip.x, ownShip.y, 'O');
    fflush(stdout);
}

int main(void) {
    const char *result = "QUIT";
    CONSOLE_CURSOR_INFO cursor = { 1, FALSE };
    SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &cursor);
    system("cls");
    initGame();

    while (!isPressed('Q')) {
        frame++;
        movePlayer();
        Playerfire();
        Hitcheck();
        int reached = enemy();
        Hitcheck();
        if (reached || Enemyfire()) { result = "GAME OVER"; break; }
        if (GameClearCheck()) { result = "GAME CLEAR"; break; }
        drawAll();
        Sleep(40);
    }

    gotoxy(SCREEN_WIDTH / 2 - 5, SCREEN_HEIGHT / 2);
    printf("%s", result);
    gotoxy(0, SCREEN_HEIGHT);
    cursor.bVisible = TRUE;
    SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &cursor);
    while (_kbhit()) _getch();
    _getch();
    return 0;
}
