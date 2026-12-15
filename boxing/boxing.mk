KB_FLAGS := $(KC_FLAGS) -Iboxing/src
KB_SIM := build/cabinet/cast.o build/boxing/roster.o build/boxing/bout.o \
	build/boxing/cpu.o build/boxing/score.o
KB_GAME := $(KB_SIM) $(KC_GAME) build/boxing/gym.o build/boxing/game.o build/boxing/replay.o \
	build/boxing/records.o build/boxing/sound.o build/boxing/menus.o \
	build/boxing/draw.o build/boxing/training.o build/boxing/school.o build/boxing/preview.o
KB_DEPS := $(KB_GAME) build/boxing/main.o build/boxing/test-bout.o \
	build/boxing/test-game.o build/boxing/test-balance.o build/boxing/showcase.o

all: kilix-boxing
boxing: kilix-boxing
kilix-boxing: build/boxing/main.o $(KC_HOST) $(KB_GAME) $(KC_LIBS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

build/boxing/%.o: boxing/src/%.c
	@mkdir -p $(@D)
	$(CC) $(KB_FLAGS) $(CFLAGS) -c -o $@ $<

build/boxing/test-%.o: boxing/tests/%.c
	@mkdir -p $(@D)
	$(CC) $(KB_FLAGS) $(CFLAGS) -UNDEBUG -c -o $@ $<

build/boxing/test-bout: build/boxing/test-bout.o $(KB_SIM) $(KILIX_DUEL_LIB)
	$(CC) $(CFLAGS) -o $@ $^

build/boxing/test-balance: build/boxing/test-balance.o $(KB_SIM) $(KILIX_DUEL_LIB)
	$(CC) $(CFLAGS) -o $@ $^

build/boxing/test-game: build/boxing/test-game.o $(KB_GAME) $(KC_LIBS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

build/boxing/showcase: build/boxing/showcase.o build/cabinet/record.o $(KB_GAME) $(KC_LIBS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

build/boxing/showcase.o: boxing/tools/showcase.c
	@mkdir -p $(@D)
	$(CC) $(KB_FLAGS) $(CFLAGS) -c -o $@ $<

boxing-video: build/boxing/showcase
KB_REPEATS ?= 12
boxing-balance: build/boxing/test-balance
	$< $(KB_REPEATS)

boxing-test: cabinet-test kilix-boxing build/boxing/test-bout build/boxing/test-game \
		build/boxing/test-balance build/cabinet/test-terminal
	$(PYTHON) boxing/tools/check.py
	PYTHONPATH="$(KILIX_GAME_SDK_DIR)/kilix-game-tools/src" $(PYTHON) -m kilix_game_tools \
		validate-graphics assets/boxing/manifest.json --root assets/boxing
	build/boxing/test-bout
	build/boxing/test-balance 1
	build/boxing/test-game
	build/cabinet/test-terminal ./kilix-boxing
	./kilix-boxing --headless 1800
	$(MAKE) boxing-preview

boxing-preview: kilix-boxing
	mkdir -p build/boxing/preview
	./kilix-boxing --render-test build/boxing/preview

test: boxing-test
.PHONY: boxing boxing-preview boxing-test boxing-balance
-include $(KB_DEPS:.o=.d)
