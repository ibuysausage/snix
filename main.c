// TODO: make ncurses not look like trash

#include <menu.h>
#include <ncurses.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define ARRAY_SIZE(a) (sizeof(a) / sizeof(a[0]))

char *choices[] = {
  "Update", "Rebuild", "Update & Rebuild", "Clean", "Exit",
};

int main(void)
{
  WINDOW *listwin;
  ITEM **items;
  ITEM *cur;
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
  menu_opts_off(menu, O_SHOWDESC);
  set_menu_win(menu, listwin);
  set_menu_sub(menu, derwin(listwin, 10, 10, 1, 1));
  post_menu(menu);
  wrefresh(listwin);

  bool asking = true;
  do
    {
      buf = getch();
      switch(buf)
        {
        case KEY_DOWN:
          menu_driver(menu, REQ_DOWN_ITEM);
          break;
        case KEY_UP:
          menu_driver(menu, REQ_UP_ITEM);
          break;
        case 10:
          cur = current_item(menu);
          const char *curName = item_name(cur);

          int status;
          if(strcmp(curName, "Rebuild") == 0)
            {
              pid_t cleanPid = fork();

              if(cleanPid == -1)
                {
                  return 1;
                }
              else if(cleanPid == 0)
                {
                  execlp("just", "just", "-f", "/etc/nixos/Justfile",
                         "switch");
                  perror("just switch");
                  _exit(1);
                }
              else
                {
                  asking = false;
                  unpost_menu(menu);
                  free_menu(menu);
                  for(int i = 0; i < n_choices; ++i)
                    free_item(items[i]);
                  endwin();

                  waitpid(cleanPid, &status, 0);
                  if(WIFEXITED(status))
                    printf("just switch exited with %d\n",
                           WEXITSTATUS(status));
                }
            }
          else if(strcmp(curName, "Update") == 0)
            {
              pid_t cleanPid = fork();

              if(cleanPid == -1)
                {
                  return 1;
                }
              else if(cleanPid == 0)
                {
                  execlp("just", "just", "-f", "/etc/nixos/Justfile",
                         "flake-lock");
                  perror("just flake-lock");
                  _exit(1);
                }
              else
                {
                  asking = false;
                  unpost_menu(menu);
                  free_menu(menu);
                  for(int i = 0; i < n_choices; ++i)
                    free_item(items[i]);
                  endwin();

                  waitpid(cleanPid, &status, 0);
                  if(WIFEXITED(status))
                    printf("just flake-lock exited with %d\n",
                           WEXITSTATUS(status));
                }
            }
          else if(strcmp(curName, "Update & Rebuild") == 0)
            {
              pid_t cleanPid = fork();

              if(cleanPid == -1)
                {
                  return 1;
                }
              else if(cleanPid == 0)
                {
                  execlp("just", "just", "-f", "/etc/nixos/Justfile",
                         "flake-lock");
                  perror("just flake-lock");
                  _exit(1);
                }
              else
                {
                  asking = false;
                  unpost_menu(menu);
                  free_menu(menu);
                  for(int i = 0; i < n_choices; ++i)
                    free_item(items[i]);
                  endwin();

                  waitpid(cleanPid, &status, 0);
                  if(WIFEXITED(status))
                    printf("just flake-lock exited with %d\n",
                           WEXITSTATUS(status));
                }

              pid_t pid2 = fork();

              if(pid2 == -1)
                {
                  return 1;
                }
              else if(pid2 == 0)
                {
                  execlp("just", "just", "-f", "/etc/nixos/Justfile",
                         "switch");
                  perror("just switch");
                  _exit(1);
                }
              else
                {
                  asking = false;

                  waitpid(pid2, &status, 0);
                  if(WIFEXITED(status))
                    printf("just switch exited with %d\n",
                           WEXITSTATUS(status));
                }
            }
          else if(strcmp(curName, "Clean") == 0)
            {
              pid_t cleanPid = fork();

              if(cleanPid == -1)
                {
                  return 1;
                }
              else if(cleanPid == 0)
                {
                  execlp("nix-reaper", "nix-reaper", "clean");
                  perror("nix-reaper");
                  _exit(1);
                }
              else
                {
                  asking = false;
                  unpost_menu(menu);
                  free_menu(menu);
                  for(int i = 0; i < n_choices; ++i)
                    free_item(items[i]);
                  endwin();

                  waitpid(cleanPid, &status, 0);
                  if(WIFEXITED(status))
                    printf("nix-reaper exited with %d\n", WEXITSTATUS(status));
                }
            }
          else if(strcmp(curName, "Exit") == 0)
            {
              asking = false;
            }
          break;
        }
      wrefresh(listwin);
    }
  while(asking);

  endwin();
  return 0;
}
