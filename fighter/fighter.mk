KF_FLAGS := $(KC_FLAGS) -Ifighter/src
KF_SIM := build/cabinet/cast.o build/fighter/bout.o build/fighter/cpu.o \
	build/fighter/moves.o
KF_GAME := $(KF_SIM) build/fighter/arcade.o build/fighter/input.o \
	build/fighter/records.o $(KC_GAME) build/fighter/arena.o \
	build/fighter/menus.o build/fighter/preview.o build/fighter/sound.o
KF_DEPS := $(KF_GAME) build/fighter/main.o build/fighter/test-combat.o \
	build/fighter/test-game.o build/fighter/test-balance.o

all: kilix-fighter
fighter: kilix-fighter
kilix-fighter: build/fighter/main.o $(KC_HOST) $(KF_GAME) $(KC_LIBS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

build/fighter/%.o: fighter/src/%.c
	@mkdir -p $(@D)
	$(CC) $(KF_FLAGS) $(CFLAGS) -c -o $@ $<

build/fighter/test-%.o: fighter/tests/%.c
	@mkdir -p $(@D)
	$(CC) $(KF_FLAGS) $(CFLAGS) -UNDEBUG -c -o $@ $<

build/fighter/test-combat: build/fighter/test-combat.o $(KF_SIM) $(KILIX_DUEL_LIB)
	$(CC) $(CFLAGS) -o $@ $^

build/fighter/test-game: build/fighter/test-game.o $(KF_GAME) $(KC_LIBS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

KF_REPEATS ?= 24
build/fighter/test-balance: build/fighter/test-balance.o $(KF_SIM) $(KILIX_DUEL_LIB)
	$(CC) $(CFLAGS) -o $@ $^

fighter-balance: build/fighter/test-balance
	build/fighter/test-balance $(KF_REPEATS)

fighter-test: cabinet-test kilix-fighter build/fighter/test-combat build/fighter/test-game build/cabinet/test-terminal
	$(PYTHON) fighter/tools/check.py
	PYTHONPATH="$(KILIX_GAME_SDK_DIR)/kilix-game-tools/src" $(PYTHON) -m kilix_game_tools \
		validate-graphics assets/fighter/manifest.json --root assets/fighter
	build/fighter/test-combat
	build/fighter/test-game
	build/cabinet/test-terminal ./kilix-fighter
	./kilix-fighter --headless 1800
	$(MAKE) fighter-preview

fighter-preview: kilix-fighter
	mkdir -p build/fighter/preview
	./kilix-fighter --render-test build/fighter/preview

test: fighter-test
.PHONY: fighter fighter-preview fighter-test fighter-balance
-include $(KF_DEPS:.o=.d)

# Optional gameplay capture. Only this target needs FFmpeg.
build/fighter/showcase.o: fighter/tools/showcase.c
	@mkdir -p $(@D)
	$(CC) $(KF_FLAGS) $(CFLAGS) -c -o $@ $<

build/fighter/showcase: build/fighter/showcase.o build/cabinet/record.o $(KF_GAME) $(KC_LIBS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

fighter-video: build/fighter/showcase

-include build/fighter/showcase.d
