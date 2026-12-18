#include "ui.h"
#include "history.h"
#include <ncurses.h>

void ui_init(void) {
  initscr();
  raw();
  keypad(stdscr, TRUE);
  noecho();
  curs_set(0);
  if (has_colors()) {
    start_color();
    use_default_colors();
    init_pair(1, COLOR_CYAN, -1);
    init_pair(2, COLOR_YELLOW, -1);
  }
}
void ui_cleanup(void) { endwin(); }

static void tape(const Tape *t, size_t offset, int y, int x, int color,
                 const char *name) {
  size_t end = tape_end(t, offset);
  attron(COLOR_PAIR(color) | A_BOLD);
  mvprintw(y, x, "%-6s %zu", name, t->length);
  size_t start = end > 50 ? end - 50 : 0;
  for (size_t i = start; i < end; i++) {
    int k = i - start;
    mvaddch(y + 1 + k / 25, x + k % 25 + k % 25 / 5, t->text[i]);
  }
  if (!end)
    mvaddstr(y + 1, x, "--");
  attroff(COLOR_PAIR(color) | A_BOLD);
}

void ui_run(EnigmaMachine *m) {
  History h;
  history_open(&h);
  char last = 0, out = 0;
  bool confirm = false;
  const char *rows[] = {"QWERTZUIO", "ASDFGHJK", "PYXCVBNML"};
  while (1) {
    erase();
    int x = (COLS - 70) / 2, y = (LINES - 21) / 2;
    if (COLS < 70 || LINES < 21)
      mvaddstr(0, 0, "Resize to 70 x 21 or press Esc.");
    else {
      attron(A_BOLD | COLOR_PAIR(1));
      mvaddstr(y, x, "ENIGMA  M3     /     UKW-B");
      attroff(A_BOLD | COLOR_PAIR(1));
      for (int i = 0; i < 3; i++)
        mvprintw(y + 2, x + 12 * i, "%s [%c] %02d", m->rotorNames[i],
                 rotorGetPositionLetter(&m->rotors[i]), m->ringSettings[i]);
      mvaddstr(y + 2, x + 40, "PLUGBOARD");
      int n = 0;
      for (int i = 0; i < 26; i++)
        if (m->plugboard.map[i] > i) {
          mvprintw(y + 3 + n / 5, x + 40 + n % 5 * 5, "%c%c", 'A' + i,
                   'A' + m->plugboard.map[i]);
          n++;
        }
      if (!n)
        mvaddstr(y + 3, x + 40, "--");
      for (int b = 0; b < 2; b++)
        for (int r = 0; r < 3; r++)
          for (int i = 0; rows[r][i]; i++) {
            char c = rows[r][i];
            bool on = c == (b ? last : out);
            if (on)
              attron(A_REVERSE | A_BOLD);
            mvprintw(y + 5 + b * 4 + r, x + i * 4 + (r == 1 ? 2 : 0),
                     b ? "[%c]" : "(%c)", c);
            if (on)
              attroff(A_REVERSE | A_BOLD);
          }
      mvprintw(y + 7, x + 40, "History   %zu letters back", h.offset);
      mvaddstr(y + 9, x + 40, "PgUp / PgDn   Browse");
      mvaddstr(y + 10, x + 40, "End           Latest");
      mvhline(y + 12, x, ACS_HLINE, 69);
      tape(&h.input, h.offset, y + 13, x, 1, "INPUT");
      tape(&h.output, h.offset, y + 13, x + 40, 2, "OUTPUT");
      mvhline(y + 16, x, ACS_HLINE, 69);
      mvaddstr(
          y + 18, x,
          "A-Z  Type     |  Reset rotors     F2  Clear logs     Esc  Exit");
      if (confirm)
        mvaddstr(y + 20, x,
                 "Delete both logs?  Y to confirm / any other key to cancel");
      else if (h.error)
        mvaddstr(y + 20, x, "Log error. Check file access and restart.");
    }
    int ch = getch();
    if (ch == KEY_RESIZE)
      continue;
    if (confirm) {
      if (ch == 'Y' || ch == 'y') {
        history_clear(&h);
        last = out = 0;
      }
      confirm = false;
      continue;
    }
    if (ch == 27 || ch == 3)
      break;
    if (COLS < 70 || LINES < 21)
      continue;
    if (ch == KEY_F(2))
      confirm = true;
    else if (ch == KEY_PPAGE)
      history_scroll(&h, 50, 50);
    else if (ch == KEY_NPAGE)
      history_scroll(&h, -50, 50);
    else if (ch == KEY_END)
      h.offset = 0;
    else if (ch == '|' || ch == KEY_BACKSPACE || ch == 127) {
      resetMachine(m);
      last = out = 0;
    } else {
      char result = history_type(&h, m, ch);
      if (result) {
        last = ch >= 'a' ? ch - 32 : ch;
        out = result;
      }
    }
  }
  history_close(&h);
}
