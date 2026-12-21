#include <ncurses.h>
#include <panel.h>

int main(void) {
  initscr();
  printw("LOLLLL");
  getch();
  endwin();
  return 0;
}
