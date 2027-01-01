CC := gcc
CFLAGS := -std=c99 -Wall -Wextra -Werror -g -DINI_STOP_ON_FIRST_ERROR=1 $(shell pkg-config --cflags ncurses panel menu inih)
LDLIBS := $(shell pkg-config --libs ncurses panel menu inih)

TARGETS := snix

.PHONY: clean

all: $(TARGETS)

clean:
	rm -rf $(TARGETS)

snix: snix.c
	$(CC) -o $@ $^ $(CFLAGS) $(LDLIBS)
