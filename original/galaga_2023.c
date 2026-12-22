#include <stdio.h>
#include <conio.h>
#include <stdlib.h>
#include <time.h>
#include <Windows.h>

void gotoxy(int x, int y) {
    COORD coord;
    coord.X = x;
    coord.Y = y;
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}

char customGetch() {
    return _getch();
}

void clearScreen() {
    system("cls");
}

void delay(DWORD ms) {
    Sleep(ms);
}

struct Object {
    int x, y;
    int alive;
    int direction; // 추가: Enemy Ship의 이동 방향 (1 또는 -1)
};

void drawCharAt(int x, int y, char character) {
    gotoxy(x, y);
    putchar(character);
}

int main() {
    int screen_width = 80, screen_height = 25;
    char ship_char = 'O';

    struct Object ownShip = { 1, screen_height, 1 };
    struct Object ownBullets[10] = { 0 };
    struct Object enemyShips[5] = { 0 };

    int bulletSpeed = 100;

    srand((unsigned int)time(NULL));

    int enemyDirection = 1; // 1 for right, -1 for left

    while (1) {
        drawCharAt(ownShip.x, ownShip.y, ship_char);

        if (GetAsyncKeyState('W') & 0x8001 && ownShip.y > 1)
            ownShip.y--;
        else if (GetAsyncKeyState('S') & 0x8001 && ownShip.y < screen_height)
            ownShip.y++;
        else if (GetAsyncKeyState('A') & 0x8001 && ownShip.x > 1)
            ownShip.x--;
        else if (GetAsyncKeyState('D') & 0x8001 && ownShip.x < screen_width)
            ownShip.x++;
        else if (GetAsyncKeyState('Q') & 0x8001)
            return 0;
        else if (GetAsyncKeyState(' ') & 0x8001) {
            for (int i = 0; i < 10; i++) {
                if (!ownBullets[i].alive) {
                    ownBullets[i].x = ownShip.x;
                    ownBullets[i].y = ownShip.y - 1;
                    ownBullets[i].alive = 1;
                    break;
                }
            }
        }

        for (int i = 0; i < 10; i++) {
            if (ownBullets[i].alive) {
                drawCharAt(ownBullets[i].x, ownBullets[i].y, '|');

                ownBullets[i].y--;

                if (ownBullets[i].y <= 0)
                    ownBullets[i].alive = 0;
            }
        }

        // OwnBullet과 EnemyShip 충돌 검사
        for (int i = 0; i < 10; i++) {
            for (int j = 0; j < 5; j++) {
                if (ownBullets[i].alive && enemyShips[j].alive &&
                    ownBullets[i].x == enemyShips[j].x && ownBullets[i].y == enemyShips[j].y) {
                    ownBullets[i].alive = 0;
                    enemyShips[j].alive = 0;
                }
            }
        }

        for (int i = 0; i < 5; i++) {
            if (!enemyShips[i].alive) {
                enemyShips[i].x = rand() % screen_width + 1;
                enemyShips[i].y = 1;
                enemyShips[i].alive = 1;
                enemyShips[i].direction = enemyDirection;
            }

            drawCharAt(enemyShips[i].x, enemyShips[i].y, 'V');

            enemyShips[i].x += enemyShips[i].direction;

            if (enemyShips[i].x <= 0 || enemyShips[i].x >= screen_width) {
                enemyShips[i].x -= enemyShips[i].direction;
                enemyShips[i].y++;

                if (enemyShips[i].y >= screen_height) {
                    clearScreen();
                    printf("게임 종료\n");
                    return 0;
                }

                enemyShips[i].direction *= -1; // Change direction
            }
        }

        delay(bulletSpeed);

        clearScreen();
    }

    return 0;
}
