CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
ZIG ?= zig

game: src/game.c src/screen.c src/main_console.c
	$(CC) $(CFLAGS) -D_POSIX_C_SOURCE=200809L -o $@ $^

test: src/game.c src/screen.c tests/test_game.c
	$(CC) $(CFLAGS) -O1 -g -fsanitize=address,undefined -o test_game $^
	./test_game

web/game.wasm: src/game.c src/web.c
	$(ZIG) cc -std=c11 -target wasm32-freestanding -Oz -nostdlib -Wl,--no-entry -Wl,--strip-all -o $@ $^

clean:
	rm -f game test_game game.exe
.PHONY: test clean
