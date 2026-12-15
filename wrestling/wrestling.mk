KW_FLAGS := $(KC_FLAGS) -Iwrestling/src
KW_SIM := build/cabinet/cast.o build/wrestling/roster.o build/wrestling/mat.o \
	build/wrestling/moves.o build/wrestling/holds.o build/wrestling/cpu.o
KW_GAME := $(KW_SIM) $(KC_GAME) build/wrestling/tour.o build/wrestling/records.o \
	build/wrestling/ring.o build/wrestling/draw.o build/wrestling/menus.o \
	build/wrestling/sound.o build/wrestling/preview.o
KW_DEPS := $(KW_GAME) build/wrestling/main.o build/wrestling/test-mat.o \
	build/wrestling/test-game.o build/wrestling/test-balance.o build/wrestling/showcase.o

all: kilix-wrestling
wrestling: kilix-wrestling
kilix-wrestling: build/wrestling/main.o $(KC_HOST) $(KW_GAME) $(KC_LIBS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

build/wrestling/%.o: wrestling/src/%.c
	@mkdir -p $(@D)
	$(CC) $(KW_FLAGS) $(CFLAGS) -c -o $@ $<

build/wrestling/test-%.o: wrestling/tests/%.c
	@mkdir -p $(@D)
	$(CC) $(KW_FLAGS) $(CFLAGS) -UNDEBUG -c -o $@ $<

build/wrestling/test-mat: build/wrestling/test-mat.o $(KW_SIM) $(KILIX_DUEL_LIB)
	$(CC) $(CFLAGS) -o $@ $^

build/wrestling/test-game: build/wrestling/test-game.o $(KW_GAME) $(KC_LIBS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

build/wrestling/test-balance: build/wrestling/test-balance.o $(KW_SIM) $(KILIX_DUEL_LIB)
	$(CC) $(CFLAGS) -o $@ $^

KW_REPEATS ?= 12
wrestling-balance: build/wrestling/test-balance
	$< $(KW_REPEATS)

wrestling-test: cabinet-test kilix-wrestling build/wrestling/test-mat build/wrestling/test-game \
		build/wrestling/test-balance build/cabinet/test-terminal
	$(PYTHON) wrestling/tools/check.py
	PYTHONPATH="$(KILIX_GAME_SDK_DIR)/kilix-game-tools/src" $(PYTHON) -m kilix_game_tools \
		validate-graphics assets/wrestling/manifest.json --root assets/wrestling
	build/wrestling/test-mat
	build/wrestling/test-balance 1
	build/wrestling/test-balance --series
	build/wrestling/test-game
	build/cabinet/test-terminal ./kilix-wrestling
	./kilix-wrestling --headless 1800
	$(MAKE) wrestling-preview

wrestling-preview: kilix-wrestling
	mkdir -p build/wrestling/preview
	./kilix-wrestling --render-test build/wrestling/preview

test: wrestling-test
.PHONY: wrestling wrestling-preview wrestling-test wrestling-balance
-include $(KW_DEPS:.o=.d)

build/wrestling/showcase.o: wrestling/tools/showcase.c
	@mkdir -p $(@D)
	$(CC) $(KW_FLAGS) $(CFLAGS) -c -o $@ $<

build/wrestling/showcase: build/wrestling/showcase.o build/cabinet/record.o $(KW_GAME) $(KC_LIBS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

wrestling-video: build/wrestling/showcase
