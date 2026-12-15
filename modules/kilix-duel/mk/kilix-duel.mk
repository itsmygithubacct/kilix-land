ifndef KILIX_DUEL_MK_INCLUDED
KILIX_DUEL_MK_INCLUDED := 1
KILIX_DUEL_DEFAULT_GOAL := $(.DEFAULT_GOAL)
KILIX_DUEL_ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/..)
KILIX_DUEL_BUILD_DIR ?= $(KILIX_DUEL_ROOT)/build
KILIX_DUEL_LIB := $(KILIX_DUEL_BUILD_DIR)/libkilix-duel.a
KILIX_DUEL_CPPFLAGS := -I$(KILIX_DUEL_ROOT)/include

$(KILIX_DUEL_BUILD_DIR)/%.o: $(KILIX_DUEL_ROOT)/src/%.c \
        $(KILIX_DUEL_ROOT)/include/kilix_duel.h \
        $(KILIX_DUEL_ROOT)/include/kilix_duel_floor.h
	mkdir -p $(@D)
	$(CC) $(CFLAGS) $(KILIX_DUEL_CPPFLAGS) -std=c11 -c -o $@ $<

$(KILIX_DUEL_LIB): $(KILIX_DUEL_BUILD_DIR)/kilix_duel.o \
                   $(KILIX_DUEL_BUILD_DIR)/kilix_duel_floor.o
	$(AR) rcs $@ $^

.DEFAULT_GOAL := $(KILIX_DUEL_DEFAULT_GOAL)
endif
