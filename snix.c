// TODO: make actuall menu padding not space char.
/* NOTE:
 * Math works like
 * divide x by 2 so starting is in middle
 * x is div by 2 then subtracted by half of the width to offset it to left so it is centered
 * not just starting in center.
 */

#include <ini.h>
#include <menu.h>
#include <ncurses.h>
#include <panel.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define ARRAY_SIZE(a) (sizeof(a) / sizeof(a[0]))
#define MATCH(s, n) strcmp(section, s) == 0 && strcmp(name, n) == 0
#define GREEN 1

typedef struct configuration
{
  const char *iniNixDir;
} configuration;

int runCmd(char *argv[], const char *dir);
static int handler(void *user, const char *section, const char *name, const char *value);

int main(int argc, char *argv[])
{
  char *version = "v0982921";
  if(argc > 1)
    {
      if(strcmp(argv[1], "-v") == 0 || strcmp(argv[1], "--version") == 0)
        printf("snix, %s\n", version);
      else
        printf("Usage:  snix [tags]\n"
               "  --version/-v  print version\n");
      return 0;
    }

  WINDOW *mainWin;
  ITEM **items;
  ITEM *cur;
  MENU *menu;
  FILE *config;
  configuration loadedIni;
  int n_choices, i, buf;
  int y, x, menuHeight, menuWidth;

  bool asking = true;

  char *nixDir = getenv("NIX_DIR");
  char hostname[50];
  gethostname(hostname, sizeof(hostname));

  char *choices[] = {
    " Update Flake ",
    " Rebuild System ",
    " Clean ",
    " Exit ",
  };

  // Calc final width of options.
  int choiceCount = sizeof(choices) / sizeof(choices[0]);
  int maxlen = 0;
  for(int i = 0; i < choiceCount; ++i)
    {
      int len = strlen(choices[i]);
      if(len > maxlen) maxlen = len;
    }
  menuWidth = maxlen;
  menuHeight = choiceCount;

  initscr();
  start_color();
  use_default_colors();
  init_pair(1, COLOR_GREEN, -1);

  cbreak();
  noecho();
  keypad(stdscr, TRUE);

  set_escdelay(0);
  curs_set(0);
  getmaxyx(stdscr, y, x);

  border(0, 0, 0, 0, 0, 0, 0, 0);
  refresh();

  if(nixDir == NULL)
    {
      struct stat st;
      char buf1[50];
      char buf2[50];
      snprintf(buf1, sizeof(buf1), "%s/.config", getenv("HOME"));
      snprintf(buf2, sizeof(buf2), "%s/.config/snix", getenv("HOME"));
      if(stat(buf1, &st) == -1) mkdir(buf1, 0700);
      if(stat(buf2, &st) == -1) mkdir(buf2, 0700);

      char configPath[100];
      snprintf(configPath, sizeof(configPath), "%s/config.ini", buf2);
      if(access(configPath, F_OK) == 0)
        {
          ini_parse(configPath, handler, &loadedIni);
          nixDir = (char *)loadedIni.iniNixDir;
        }
      else
        {
          int pHeight = 3;
          int pWidth = x / 3;
          int pStartY = y / 2 - pHeight / 2;
          int pStartX = x / 2 - pWidth / 2;

          char nixDirBuf[200];
          const char *dirPrompt = "NixOS config directory [/etc/nixos]:";

          WINDOW *dirPromptWin = newwin(pHeight, pWidth, pStartY, pStartX);
          wborder(dirPromptWin, 0, 0, 0, 0, 0, 0, 0, 0);
          wrefresh(dirPromptWin);

          mvprintw(pStartY - 1, x / 2 - (strlen(dirPrompt) / 2), "%s", dirPrompt);
          refresh();

          echo();
          curs_set(1);
          mvwgetstr(dirPromptWin, 1, 1, nixDirBuf);
          curs_set(0);
          noecho();

          if(nixDirBuf[0] == '\0') strcpy(nixDirBuf, "/etc/nixos");
          nixDir = nixDirBuf;

          config = fopen(configPath, "w");
          fprintf(config, "[general]\nnixDir = %s", nixDir);
          fclose(config);

          move(pStartY - 1, x / 2 - (strlen(dirPrompt)));
          clrtoeol();
          border(0, 0, 0, 0, 0, 0, 0, 0);
          refresh();

          wclear(dirPromptWin);
          wrefresh(dirPromptWin);
          delwin(dirPromptWin);
        }
    }

  char flakePath[100];
  snprintf(flakePath, sizeof(flakePath), "%s#%s", nixDir, hostname);

  char *cleanCmd[] = { "nix-reaper", "clean", NULL };
  char *rebuildCmd[] = { "sudo", "nixos-rebuild", "switch", "--flake", flakePath, "--print-build-logs", NULL };
  char *updateCmd1[] = { "nix", "flake", "update", NULL };
  char *updateCmd2[] = { "git", "add", "flake.lock", NULL };
  char *updateCmd3[] = { "git", "commit", "-m", "Update flake.lock", NULL };

  // Print screen dimensions
  char buf2[100];
  snprintf(buf2, sizeof(buf2), "%dx%d", x, y);
  int buf2len = strlen(buf2);
  mvprintw(1, (x - buf2len) / 2, "%s", buf2);

  int mainWinWidth = x / 6;

  // Main select window init
  mainWin = newwin(y, mainWinWidth, 0, 0);
  wborder(mainWin, 0, 0, 0, 0, 0, 0, 0, 0);
  keypad(mainWin, TRUE);

  wattron(mainWin, A_STANDOUT);
  mvwprintw(mainWin, y - 2, 2, " ESC - exit ");
  wattroff(mainWin, A_STANDOUT);

  // Menu init
  n_choices = ARRAY_SIZE(choices);
  items = (ITEM **)calloc(n_choices + 1, sizeof(ITEM *));
  for(i = 0; i < n_choices; ++i)
    items[i] = new_item(choices[i], "");

  items[n_choices] = (ITEM *)NULL;
  menu = new_menu((ITEM **)items);

  menu_opts_off(menu, O_SHOWDESC);
  set_menu_win(menu, mainWin);
  set_menu_sub(menu, derwin(mainWin, menuHeight, menuWidth, 1, 2));
  set_menu_mark(menu, "");

  post_menu(menu);
  wrefresh(mainWin);

  // Cmd panel & win init
  int cmdWinHeight = y / 5;
  int cmdWinStartX = x / 4;
  int panelStartPos[] = { 0, 1, 2 };

  WINDOW *cmdWin[choiceCount - 1];
  PANEL *cmdPan[choiceCount - 1];

  for(int i = 0; i < choiceCount - 1; ++i)
    {
      cmdWin[i] = newwin(cmdWinHeight, cmdWinStartX, panelStartPos[i], mainWinWidth);
      wborder(cmdWin[i], 0, 0, 0, 0, 0, 0, 0, 0);
      cmdPan[i] = new_panel(cmdWin[i]);
      set_item_userptr(items[i], cmdPan[i]);
      hide_panel(cmdPan[i]);
    }

  // Print cmd to panels
  char buf1[100];
  snprintf(buf1, sizeof(buf1), "%s#%s", nixDir, hostname);

  for(int i = 0; i < choiceCount - 1; ++i)
    wattron(cmdWin[i], COLOR_PAIR(GREEN));
  mvwprintw(cmdWin[0], 1, 1, "nix flake update");
  mvwprintw(cmdWin[0], 2, 1, "git add %s/flake.lock", nixDir);
  mvwprintw(cmdWin[0], 3, 1, "git -C %s commit -m 'Update flake.lock'", nixDir);
  mvwprintw(cmdWin[1], 1, 1, "sudo nixos-rebuild --flake %s --print-build-logs", buf1);
  mvwprintw(cmdWin[2], 1, 1, "nix-reaper clean");
  for(int i = 0; i < choiceCount - 1; ++i)
    wattroff(cmdWin[i], COLOR_PAIR(GREEN));

  update_panels();
  doupdate();

  // Menu logic
  // All panels are hidden by default.
  // on every item change panel is hidden to prevent multiple showing.
  do
    {
      show_panel(item_userptr(current_item(menu)));
      update_panels();
      doupdate();

      buf = getch();
      switch(buf)
        {
        case KEY_DOWN:
          hide_panel(item_userptr(current_item(menu)));
          menu_driver(menu, REQ_DOWN_ITEM);
          break;
        case KEY_UP:
          hide_panel(item_userptr(current_item(menu)));
          menu_driver(menu, REQ_UP_ITEM);
          break;
        case 27:
          unpost_menu(menu);
          free_menu(menu);
          for(int i = 0; i < n_choices; ++i)
            free_item(items[i]);

          for(int i = 0; i < choiceCount - 1; ++i)
            {
              del_panel(cmdPan[i]);
              delwin(cmdWin[i]);
              delwin(mainWin);
            }

          asking = false;
          break;
        case 10:
          cur = current_item(menu);
          const char *curName = item_name(cur);

          unpost_menu(menu);
          free_menu(menu);
          for(int i = 0; i < n_choices; ++i)
            free_item(items[i]);

          for(int i = 0; i < choiceCount - 1; ++i)
            {
              del_panel(cmdPan[i]);
              delwin(cmdWin[i]);
              delwin(mainWin);
            }
          endwin();
          asking = false;

          if(strcmp(curName, " Update Flake ") == 0)
            {
              runCmd(updateCmd1, nixDir);
              runCmd(updateCmd2, nixDir);
              runCmd(updateCmd3, nixDir);
            }
          else if(strcmp(curName, " Rebuild System ") == 0)
            runCmd(rebuildCmd, nixDir);

          else if(strcmp(curName, " Clean ") == 0)
            runCmd(cleanCmd, nixDir);

          break;
        }
      wrefresh(mainWin);
    }
  while(asking);

  endwin();
  return 0;
}

pid_t runCmd(char *argv[], const char *dir)
{
  int status;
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
  else
    {
      waitpid(pidBuf, &status, 0);
      if(WIFEXITED(status)) printf("%s exited with %d\n", argv[0], WEXITSTATUS(status));
    }

  return pidBuf;
}

static int handler(void *user, const char *section, const char *name,
                   const char *value)
{
  configuration *pconfig = (configuration *)user;
  if(MATCH("general", "nixDir"))
    {
      pconfig->iniNixDir = strdup(value);
    }
  else
    {
      return 0; /* unknown section/name, error */
    }
  return 1;
}
