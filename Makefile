CC := gcc
CFLAGS := -std=c99 -Wall -Wextra -Werror -g $(shell pkg-config --cflags ncurses)
LDLIBS := $(shell pkg-config --libs ncurses)

TARGETS := main

.PHONY: clean

all: $(TARGETS)

clean:
	rm -rf $(TARGETS)

main: main.c
	$(CC) -o $@ $^ $(CFLAGS) $(LDLIBS)
