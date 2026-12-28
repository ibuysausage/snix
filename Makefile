CC := gcc
CFLAGS := -std=c99 -Wall -Wextra -Werror -g $(shell pkg-config --cflags ncurses panel menu)
LDLIBS := $(shell pkg-config --libs ncurses panel menu)

TARGETS := snix

.PHONY: clean

all: $(TARGETS)

clean:
	rm -rf $(TARGETS)

snix: snix.c
	$(CC) -o $@ $^ $(CFLAGS) $(LDLIBS)
