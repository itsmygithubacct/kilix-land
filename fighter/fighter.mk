# Included by the shared root Makefile. A newer SDK may supply the same
# module. The copy here lets Land keep its published SDK/plant pair.
KILIX_DUEL_DIR ?= $(if $(wildcard $(KILIX_GAME_SDK_DIR)/kilix-duel/mk/kilix-duel.mk),$(KILIX_GAME_SDK_DIR)/kilix-duel,modules/kilix-duel)
KILIX_DUEL_BUILD_DIR := $(abspath build/fighter/duel)
include $(KILIX_DUEL_DIR)/mk/kilix-duel.mk

KF_FLAGS := $(KILIX_GAME_KIT_CPPFLAGS) $(KILIX_ASSETS_CPPFLAGS) \
	$(KILIX_DUEL_CPPFLAGS) -Ifighter/src
KF_SIM := build/fighter/cast.o build/fighter/bout.o build/fighter/cpu.o \
	build/fighter/moves.o
KF_GAME := $(KF_SIM) build/fighter/arcade.o build/fighter/input.o \
	build/fighter/records.o build/fighter/paint.o build/fighter/letter.o build/fighter/arena.o \
	build/fighter/menus.o build/fighter/preview.o build/fighter/sound.o
KF_LIBS := $(KILIX_DUEL_LIB) $(KILIX_ASSETS_LIB) $(KILIX_GAME_KIT_LIB)
KF_DEPS := $(KF_GAME) build/fighter/main.o build/fighter/test-combat.o \
	build/fighter/test-game.o build/fighter/test-balance.o build/fighter/test-terminal.o

all: kilix-fighter
fighter: kilix-fighter
kilix-fighter: build/fighter/main.o $(KF_GAME) $(KF_LIBS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

build/fighter/%.o: fighter/src/%.c
	@mkdir -p $(@D)
	$(CC) $(KF_FLAGS) $(CFLAGS) -c -o $@ $<

build/fighter/test-%.o: fighter/tests/%.c
	@mkdir -p $(@D)
	$(CC) $(KF_FLAGS) $(CFLAGS) -UNDEBUG -c -o $@ $<

build/fighter/test-combat: build/fighter/test-combat.o $(KF_SIM) $(KILIX_DUEL_LIB)
	$(CC) $(CFLAGS) -o $@ $^

build/fighter/test-game: build/fighter/test-game.o $(KF_GAME) $(KF_LIBS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

KF_REPEATS ?= 24
build/fighter/test-balance: build/fighter/test-balance.o $(KF_SIM) $(KILIX_DUEL_LIB)
	$(CC) $(CFLAGS) -o $@ $^

fighter-balance: build/fighter/test-balance
	build/fighter/test-balance $(KF_REPEATS)

# The SDK currently pinned by the conservatory predates the exported
# test archive path. Keep it out of normal game links.
ifndef KILIX_GAME_KIT_TEST_LIB
KILIX_GAME_KIT_TEST_LIB := $(KILIX_GAME_KIT_BUILD_DIR)/libkilix-game-test.a
$(KILIX_GAME_KIT_TEST_LIB): $(KILIX_GAME_KIT_ROOT)/Makefile \
		$(KILIX_GAME_KIT_ROOT)/src/kilix_game_test.c \
		$(KILIX_GAME_KIT_ROOT)/include/kilix_game_test.h
	$(MAKE) -C $(KILIX_GAME_KIT_ROOT) \
		BUILD_DIR=$(KILIX_GAME_KIT_BUILD_DIR) $(KILIX_GAME_KIT_TEST_LIB)
endif
build/fighter/test-terminal: build/fighter/test-terminal.o $(KILIX_GAME_KIT_TEST_LIB) $(KILIX_GAME_KIT_LIB)
	$(CC) $(CFLAGS) -o $@ $^ $(KILIX_GAME_KIT_LDLIBS) -lutil

fighter-test: kilix-fighter build/fighter/test-combat build/fighter/test-game build/fighter/test-terminal
	$(MAKE) -C $(KILIX_DUEL_DIR) test KILIX_DUEL_BUILD_DIR="$(KILIX_DUEL_BUILD_DIR)"
	$(PYTHON) fighter/tools/check.py
	PYTHONPATH="$(KILIX_GAME_SDK_DIR)/kilix-game-tools/src" $(PYTHON) -m kilix_game_tools \
		validate-graphics assets/fighter/manifest.json --root assets/fighter
	build/fighter/test-combat
	build/fighter/test-game
	build/fighter/test-terminal
	./kilix-fighter --headless 1800
	$(MAKE) fighter-preview

fighter-preview: kilix-fighter
	mkdir -p build/fighter/preview
	./kilix-fighter --render-test build/fighter/preview

test: fighter-test
.PHONY: fighter fighter-preview fighter-test fighter-balance
-include $(KF_DEPS:.o=.d)

# Optional gameplay capture. Only this target needs FFmpeg.
FFMPEG ?= ffmpeg
build/fighter/showcase.o: fighter/tools/showcase.c
	@mkdir -p $(@D)
	$(CC) $(KF_FLAGS) $(CFLAGS) -c -o $@ $<

build/fighter/showcase: build/fighter/showcase.o $(KF_GAME) $(KF_LIBS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: fighter-video
fighter-video: SHELL := /bin/bash
fighter-video: build/fighter/showcase
	set -o pipefail; $< build/fighter/showcase.s16le | $(FFMPEG) -loglevel error -y \
		-f rawvideo -pixel_format rgba -video_size 960x540 -framerate 60 -i - \
		-an -c:v libx264 -preset fast -crf 18 -threads 4 -pix_fmt yuv420p build/fighter/picture.mp4
	$(FFMPEG) -loglevel error -y -i build/fighter/picture.mp4 \
		-f s16le -ar 44100 -ac 2 -i build/fighter/showcase.s16le \
		-c:v copy -c:a aac -b:a 160k -movflags +faststart build/fighter/kilix-fighter.mp4
	$(RM) build/fighter/showcase.s16le build/fighter/picture.mp4

-include build/fighter/showcase.d
