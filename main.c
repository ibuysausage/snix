#include <menu.h>
#include <ncurses.h>
#include <stdlib.h>

#define ARRAY_SIZE(a) (sizeof(a) / sizeof(a[0]))

char *choices[] = {
  "Choice 1",
  "Coice 2",
  "Choice 3",
};

int main(void)
{
  WINDOW *listwin;
  ITEM **items;
  MENU *menu;
  int n_choices, i, buf;

  initscr();

  cbreak();
  noecho();
  keypad(stdscr, TRUE);
  curs_set(0);

  listwin = newwin(30, 80, 5, 10);
  keypad(listwin, TRUE);
  wborder(listwin, 0, 0, 0, 0, 0, 0, 0, 0);
  border(0, 0, 0, 0, 0, 0, 0, 0);

  refresh();
  wrefresh(listwin);

  n_choices = ARRAY_SIZE(choices);
  items = (ITEM **)calloc(n_choices + 1, sizeof(ITEM *));
  for(i = 0; i < n_choices; ++i)
    items[i] = new_item(choices[i], "1");

  items[n_choices] = (ITEM *)NULL;
  menu = new_menu((ITEM **)items);
  set_menu_win(menu, listwin);
  set_menu_sub(menu, derwin(listwin, 10, 10, 1, 1));
  post_menu(menu);
  wrefresh(listwin);

  while((buf = getch()))
    {
      switch(buf)
        {
        case KEY_DOWN:
          menu_driver(menu, REQ_DOWN_ITEM);
          break;
        case KEY_UP:
          menu_driver(menu, REQ_UP_ITEM);
          break;
        }
      wrefresh(listwin);
    }

  unpost_menu(menu);
  free_menu(menu);
  for(int i = 0; i < n_choices; ++i)
    free_item(items[i]);

  getch();
  endwin();
  return 0;
}
