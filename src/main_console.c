#include <stdio.h>
#include <string.h>
#include <time.h>
#include "screen.h"

static void put_cell(int x, int y, char c) { printf("\x1b[%d;%dH%c", y + 1, x + 1, c); }

#ifdef _WIN32
#include <windows.h>
#include <conio.h>
static DWORD old_mode;
static void term_open(void) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    GetConsoleMode(h, &old_mode);
    SetConsoleMode(h, old_mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
}
static void term_close(void) { SetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), old_mode); }
static void wait_tick(void) { Sleep(1000 / TICKS_PER_SEC); }
static int down(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }
static int read_keys(int *quit) {
    int k = 0;
    while (_kbhit()) { int c = _getch(); if (c == 'q' || c == 'Q') *quit = 1; if (c == '\r') k |= KEY_START; }
    if (GetForegroundWindow() != GetConsoleWindow() && GetConsoleWindow() && IsWindowVisible(GetConsoleWindow())) return k;
    if (down('A') || down(VK_LEFT))  k |= KEY_LEFT;
    if (down('D') || down(VK_RIGHT)) k |= KEY_RIGHT;
    if (down('W') || down(VK_UP))    k |= KEY_UP;
    if (down('S') || down(VK_DOWN))  k |= KEY_DOWN;
    if (down(VK_SPACE))              k |= KEY_FIRE;
    return k;
}
#else
#include <termios.h>
#include <unistd.h>
static struct termios old_term;
static void term_open(void) {
    struct termios t;
    tcgetattr(0, &old_term);
    t = old_term;
    t.c_lflag &= (tcflag_t)~(ICANON | ECHO);
    t.c_cc[VMIN] = 0;
    t.c_cc[VTIME] = 0;
    tcsetattr(0, TCSANOW, &t);
}
static void term_close(void) { tcsetattr(0, TCSANOW, &old_term); }
static void wait_tick(void) { struct timespec t = {0, 1000000000L / TICKS_PER_SEC}; nanosleep(&t, NULL); }
/* 터미널은 키를 뗀 순간을 알려주지 않으므로 누른 키를 잠시 유지한다. */
static int read_keys(int *quit) {
    static int hold[5];
    static const int bit[5] = {KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN, KEY_FIRE};
    int k = 0;
    char c;
    while (read(0, &c, 1) == 1) {
        if (c == 27) { char s[2]; if (read(0, s, 2) == 2 && s[0] == '[') c = s[1] == 'D' ? 'a' : s[1] == 'C' ? 'd' : s[1] == 'A' ? 'w' : 's'; }
        if (c == 'a' || c == 'A') { hold[0] = 9; hold[1] = 0; }
        if (c == 'd' || c == 'D') { hold[1] = 9; hold[0] = 0; }
        if (c == 'w' || c == 'W') { hold[2] = 9; hold[3] = 0; }
        if (c == 's' || c == 'S') { hold[3] = 9; hold[2] = 0; }
        if (c == ' ') hold[4] = 9;
        if (c == '\n' || c == '\r') k |= KEY_START;
        if (c == 'q' || c == 'Q') *quit = 1;
    }
    for (int i = 0; i < 5; i++) if (hold[i] > 0) { hold[i]--; k |= bit[i]; }
    return k;
}
#endif

int main(void) {
    static Screen before, after;
    Game g;
    int quit = 0;
    game_init(&g, (unsigned)time(NULL));
    memset(before.cell, ' ', sizeof before.cell);
    term_open();
    printf("\x1b[2J\x1b[?25l");
    while (!quit) {
        game_update(&g, read_keys(&quit));
        screen_compose(&after, &g);
        screen_diff(&before, &after, put_cell);
        before = after;
        fflush(stdout);
        wait_tick();
    }
    printf("\x1b[?25h\x1b[%d;1H\n", SCREEN_H_ROWS);
    term_close();
    return 0;
}
