# Included by the shared root Makefile. A newer SDK may supply the same
# module. The copy here lets Land keep its published SDK/plant pair.
KILIX_DUEL_DIR ?= $(if $(wildcard $(KILIX_GAME_SDK_DIR)/kilix-duel/include/kilix_duel_floor.h),$(KILIX_GAME_SDK_DIR)/kilix-duel,modules/kilix-duel)
KILIX_DUEL_BUILD_DIR := $(abspath build/cabinet/duel)
include $(KILIX_DUEL_DIR)/mk/kilix-duel.mk

KC_FLAGS := $(KILIX_GAME_KIT_CPPFLAGS) $(KILIX_ASSETS_CPPFLAGS) \
	$(KILIX_DUEL_CPPFLAGS) -Icabinet
KC_GAME := build/cabinet/controller.o build/cabinet/letter.o build/cabinet/canvas.o build/cabinet/mix.o
KC_HOST := build/cabinet/host.o
KC_LIBS := $(KILIX_DUEL_LIB) $(KILIX_ASSETS_LIB) $(KILIX_GAME_KIT_LIB)
KC_DEPS := $(KC_GAME) $(KC_HOST) build/cabinet/cast.o build/cabinet/test-terminal.o \
	build/cabinet/test-canvas.o build/cabinet/test-input.o build/cabinet/record.o

build/cabinet/%.o: cabinet/%.c
	@mkdir -p $(@D)
	$(CC) $(KC_FLAGS) $(CFLAGS) -c -o $@ $<

build/cabinet/test-terminal.o build/cabinet/test-canvas.o build/cabinet/test-input.o: CFLAGS += -UNDEBUG
build/cabinet/test-input: build/cabinet/test-input.o $(KC_HOST) $(KC_GAME) build/cabinet/cast.o $(KC_LIBS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

build/cabinet/test-canvas: build/cabinet/test-canvas.o build/cabinet/canvas.o \
		build/cabinet/cast.o build/cabinet/letter.o $(KC_LIBS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

.PHONY: cabinet-test
cabinet-test: build/cabinet/test-canvas build/cabinet/test-input duel-test
	build/cabinet/test-input
	build/cabinet/test-canvas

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
build/cabinet/test-terminal: build/cabinet/test-terminal.o $(KILIX_GAME_KIT_TEST_LIB) $(KILIX_GAME_KIT_LIB)
	$(CC) $(CFLAGS) -o $@ $^ $(KILIX_GAME_KIT_LDLIBS) -lutil

.PHONY: duel-test
duel-test: $(KILIX_DUEL_LIB)
	$(MAKE) -C $(KILIX_DUEL_DIR) test KILIX_DUEL_BUILD_DIR="$(KILIX_DUEL_BUILD_DIR)"

-include $(KC_DEPS:.o=.d)
FFMPEG ?= ffmpeg

# The game supplies the match recording, this recipe encodes it.
.PHONY: fighter-video wrestling-video boxing-video
fighter-video wrestling-video boxing-video: SHELL := /bin/bash
fighter-video wrestling-video boxing-video:
	set -o pipefail; $< $(<D)/showcase.s16le | $(FFMPEG) -loglevel error -y \
		-f rawvideo -pixel_format rgba -video_size 960x540 -framerate 60 -i - \
		-an -c:v libx264 -preset fast -crf 18 -threads 4 -pix_fmt yuv420p $(<D)/picture.mp4
	$(FFMPEG) -loglevel error -y -i $(<D)/picture.mp4 \
		-f s16le -ar 44100 -ac 2 -i $(<D)/showcase.s16le \
		-c:v copy -c:a aac -b:a 160k -movflags +faststart $(<D)/kilix-$(@:-video=).mp4
	$(RM) $(<D)/showcase.s16le $(<D)/picture.mp4

.PHONY: arcade-dist
arcade-dist: kilix-fighter kilix-wrestling kilix-boxing
	$(PYTHON) fighter/tools/check.py
	$(PYTHON) wrestling/tools/check.py
	$(PYTHON) boxing/tools/check.py
	sh cabinet/package.sh "$(KILIX_GAME_KIT_ROOT)" "$(KILIX_ASSETS_ROOT)" "$(KILIX_DUEL_ROOT)"
