CC := gcc
CFLAGS := -std=c99 -Wall -Wextra -Werror -g $(shell pkg-config --cflags ncurses panel menu)
LDLIBS := $(shell pkg-config --libs ncurses panel menu)

TARGETS := main

.PHONY: clean

all: $(TARGETS)

clean:
	rm -rf $(TARGETS)

main: main.c
	$(CC) -o $@ $^ $(CFLAGS) $(LDLIBS)
