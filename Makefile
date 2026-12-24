CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=c99
BUILD := build
SOURCES := src/main.c src/mine.c src/visual.c src/audio.c
SDL_CFLAGS ?= $(shell pkg-config --cflags sdl2 2>/dev/null)
SDL_LIBS ?= $(shell pkg-config --libs sdl2 2>/dev/null)
.PHONY: desktop test test-assets assets handheld clean
desktop:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) $(SOURCES) -o $(BUILD)/gold-miner $(SDL_LIBS) -lm
test:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) src/mine.c tests/mine_test.c -o $(BUILD)/mine-test -lm
	./$(BUILD)/mine-test
test-assets:
	node tests/assets_test.cjs
	node tests/preview_test.cjs
assets:
	node scripts/generate-audio.cjs
handheld:
	test -n "$(CROSS_COMPILE)"
	mkdir -p "$(BUILD)/Brick Miner.pak/assets"
	$(CROSS_COMPILE)gcc $(CFLAGS) -I$(PREFIX)/include/SDL2 -I$(PREFIX)/include $(shell pkg-config --cflags sdl2 2>/dev/null) $(SOURCES) -o "$(BUILD)/Brick Miner.pak/gold-miner" -L$(PREFIX)/lib -L$(PREFIX)/lib/$(CROSS_TRIPLE) $(shell pkg-config --libs sdl2 2>/dev/null || echo -lSDL2) -lm
	cp pak/launch.sh "$(BUILD)/Brick Miner.pak/launch.sh"
	cp -R assets/sounds "$(BUILD)/Brick Miner.pak/assets/"
	chmod +x "$(BUILD)/Brick Miner.pak/launch.sh" "$(BUILD)/Brick Miner.pak/gold-miner"
clean:
	rm -rf $(BUILD)
