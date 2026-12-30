// TODO: make ncurses not look like trash

#include <menu.h>
#include <ncurses.h>
#include <stdbool.h>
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

int runCmd(char *argv[], const char *dir);

int main(void)
{
  WINDOW *listwin;
  ITEM **items;
  ITEM *cur;
  MENU *menu;
  int n_choices, i, buf;
  bool asking = true;
  const char *nixosDir = "/etc/nixos";
  char *cleanCmd[] = { "nix-reaper", "clean", NULL };
  char *rebuildCmd[] = { "just", "-f", "/etc/nixos/Justfile", "switch", NULL };
  char *updateCmd1[] = { "nix", "flake", "update", NULL };
  char *updateCmd2[] = { "git", "add", "flake.lock", NULL };
  char *updateCmd3[] = { "git", "commit", "-m", "Update flake.lock", NULL };

  initscr();

  cbreak();
  noecho();
  keypad(stdscr, TRUE);
  curs_set(0);

  listwin = newwin(30, 80, 5, 10);
  keypad(listwin, TRUE);
  set_escdelay(0);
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
  set_menu_sub(menu, derwin(listwin, 20, 20, 1, 1));
  post_menu(menu);
  wrefresh(listwin);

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
        case 27:
          unpost_menu(menu);
          free_menu(menu);
          for(int i = 0; i < n_choices; ++i)
            free_item(items[i]);
          asking = false;
          break;
        case 10:
          cur = current_item(menu);
          const char *curName = item_name(cur);

          int status;
          if(strcmp(curName, "Rebuild") == 0)
            {
              unpost_menu(menu);
              free_menu(menu);
              for(int i = 0; i < n_choices; ++i)
                free_item(items[i]);
              endwin();
              asking = false;

              pid_t cmdPid = runCmd(rebuildCmd, nixosDir);

              waitpid(cmdPid, &status, 0);
              if(WIFEXITED(status))
                printf("just exited with %d\n", WEXITSTATUS(status));
            }
          else if(strcmp(curName, "Update") == 0)
            {
              unpost_menu(menu);
              free_menu(menu);
              for(int i = 0; i < n_choices; ++i)
                free_item(items[i]);
              endwin();
              asking = false;

              pid_t cmdPid1 = runCmd(updateCmd1, nixosDir);

              waitpid(cmdPid1, &status, 0);
              if(WIFEXITED(status))
                printf("nix flake update exited with %d\n",
                       WEXITSTATUS(status));

              pid_t cmdPid2 = runCmd(updateCmd2, nixosDir);
              waitpid(cmdPid2, &status, 0);
              if(WIFEXITED(status))
                printf("git exited with %d\n", WEXITSTATUS(status));

              pid_t cmdPid3 = runCmd(updateCmd3, nixosDir);
              waitpid(cmdPid3, &status, 0);
              if(WIFEXITED(status))
                printf("git exited with %d\n", WEXITSTATUS(status));
            }
          else if(strcmp(curName, "Update & Rebuild") == 0)
            {
              unpost_menu(menu);
              free_menu(menu);
              for(int i = 0; i < n_choices; ++i)
                free_item(items[i]);
              endwin();
              asking = false;

              pid_t cmdPid1 = runCmd(updateCmd1, nixosDir);

              waitpid(cmdPid1, &status, 0);
              if(WIFEXITED(status))
                printf("nix flake update exited with %d\n",
                       WEXITSTATUS(status));

              pid_t cmdPid2 = runCmd(updateCmd2, nixosDir);
              waitpid(cmdPid2, &status, 0);
              if(WIFEXITED(status))
                printf("git exited with %d\n", WEXITSTATUS(status));

              pid_t cmdPid3 = runCmd(updateCmd3, nixosDir);
              waitpid(cmdPid3, &status, 0);
              if(WIFEXITED(status))
                printf("git exited with %d\n", WEXITSTATUS(status));

              pid_t cmdPid = runCmd(rebuildCmd, nixosDir);

              waitpid(cmdPid, &status, 0);
              if(WIFEXITED(status))
                printf("just exited with %d\n", WEXITSTATUS(status));
            }
          else if(strcmp(curName, "Clean") == 0)
            {
              unpost_menu(menu);
              free_menu(menu);
              for(int i = 0; i < n_choices; ++i)
                free_item(items[i]);
              endwin();
              asking = false;

              pid_t cmdPid = runCmd(cleanCmd, nixosDir);

              waitpid(cmdPid, &status, 0);
              if(WIFEXITED(status))
                printf("nix-reaper exited with %d\n", WEXITSTATUS(status));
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

pid_t runCmd(char *argv[], const char *dir)
{
  pid_t pidBuf = fork();
  if(pidBuf == -1)
    {
      exit(127);
    }
  else if(pidBuf == 0)
    {
      if(chdir(dir) != 0)
        {
          perror("chdir");
          _exit(127);
        }
      execvp(argv[0], argv);
      perror(argv[0]);
      _exit(127);
    }

  return pidBuf;
}
