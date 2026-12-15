CC ?= cc
CFLAGS ?= -O2 -g -Wall -Wextra -Wconversion -Wpedantic -Werror
.DEFAULT_GOAL := all
include mk/kilix-duel.mk
CHECK := $(KILIX_DUEL_BUILD_DIR)/check

.PHONY: all test sanitize clean
all: $(KILIX_DUEL_LIB)
$(CHECK): tests/check.c $(KILIX_DUEL_LIB)
	$(CC) $(CFLAGS) -std=c11 $(KILIX_DUEL_CPPFLAGS) -o $@ $^
test: $(CHECK)
	$(CHECK)
sanitize:
	$(MAKE) test KILIX_DUEL_BUILD_DIR=$(CURDIR)/build/san CC=clang \
		CFLAGS="-g -O1 -Wall -Wextra -fsanitize=address,undefined"
clean:
	$(RM) -r build
