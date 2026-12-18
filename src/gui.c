#include "gui.h"
#include "cracker.h"
#include "history.h"
#include <raylib.h>
#include <stdlib.h>
#include <string.h>

enum { W = 1120, H = 740, PAGE = 100, NORMAL, CLEAR_LOGS, SEARCH };
#define INK CLITERAL(Color){14, 23, 25, 255}
#define PANEL CLITERAL(Color){25, 38, 41, 255}
#define EDGE CLITERAL(Color){54, 72, 74, 255}
#define PAPER CLITERAL(Color){244, 237, 214, 255}
#define MUTED CLITERAL(Color){161, 181, 178, 255}
#define AMBER CLITERAL(Color){255, 194, 96, 255}
#define MINT CLITERAL(Color){109, 224, 192, 255}
#define ALERT CLITERAL(Color){255, 140, 119, 255}

static Font font;
static Vector2 mouse;
static int mode;
static bool interactive, hovering;
static const char *notice;
static double until;
static void notify(const char *msg) {
  notice = msg;
  until = GetTime() + 2;
}
static void label(const char *s, int x, int y, int size, Color col) {
  DrawTextEx(font, s, (Vector2){x, y}, size, 1, col);
}
static void center(const char *s, int x, int y, int size, Color col) {
  Vector2 v = MeasureTextEx(font, s, size, 1);
  label(s, x - v.x / 2, y - size / 2, size, col);
}
static void box(int x, int y, int w, int h, Color c) {
  DrawRectangleRounded((Rectangle){x, y, w, h}, 0.12f, 8, c);
}
static bool hot(int x, int y, int w, int h) {
  bool over =
      interactive && CheckCollisionPointRec(mouse, (Rectangle){x, y, w, h});
  hovering |= over;
  return over;
}
static bool button(const char *s, int x, int y, int w, Color c) {
  bool over = hot(x, y, w, 32);
  box(x, y, w, 32, over ? c : EDGE);
  center(s, x + w / 2, y + 16, 16, over ? INK : c);
  return over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}
void gui_init(void) {
  SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
  InitWindow(W, H, "Enigma M3");
  SetWindowMinSize(840, 555);
  SetTargetFPS(60);
  SetExitKey(KEY_NULL);
  const char *file = "assets/LiberationMono-Bold.ttf";
  if (!FileExists(file))
    file = TextFormat("%sassets/LiberationMono-Bold.ttf",
                      GetApplicationDirectory());
  font = LoadFontEx(file, 48, NULL, 0);
  SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
}
void gui_cleanup(void) {
  UnloadFont(font);
  CloseWindow();
}

static void tape(const Tape *t, size_t offset, int y, const char *title,
                 Color color, const char *path) {
  size_t end = tape_end(t, offset), start = end > PAGE ? end - PAGE : 0;
  box(676, y, 412, 202, PANEL);
  DrawRectangle(676, y + 20, 4, 22, color);
  label(title, 697, y + 18, 21, color);
  label(TextFormat("%zu", t->length), 787, y + 20, 17, MUTED);
  if (button("Copy", 920, y + 13, 66, color)) {
    if (t->length) {
      SetClipboardText(t->text);
      notify("Copied all letters");
    } else
      notify("History is empty");
  }
  if (button("Log", 994, y + 13, 72, PAPER)) {
#if defined(__APPLE__)
    system(path[0] == 'i' ? "open input.log" : "open output.log");
#else
    system(path[0] == 'i' ? "xdg-open input.log &" : "xdg-open output.log &");
#endif
  }
  DrawLine(697, y + 55, 1066, y + 55, EDGE);
  if (!end)
    label(offset ? "No letters on this page" : "Waiting for input...", 697,
          y + 74, 18, MUTED);
  for (size_t i = start; i < end; i++) {
    int k = i - start, col = k % 20;
    label((char[]){t->text[i], 0}, 697 + col * 16 + col / 5 * 14,
          y + 67 + k / 20 * 25, 22, color);
  }
}

static void rotors(EnigmaMachine *m) {
  box(32, 92, 620, 150, PANEL);
  label("ROTORS", 54, 112, 18, MUTED);
  label(TextFormat("Start  %c%c%c", 'A' + m->startPositions[0],
                   'A' + m->startPositions[1], 'A' + m->startPositions[2]),
        54, 147, 19, PAPER);
  label("Click to step", 54, 186, 16, MUTED);
  label("Right to reverse", 54, 206, 16, MUTED);
  for (int i = 0; i < 3; i++) {
    int x = 237 + i * 136;
    Rotor *r = &m->rotors[i];
    bool over = hot(x, 109, 116, 114);
    box(x, 109, 116, 114, over ? MINT : EDGE);
    box(x + 2, 111, 112, 110, INK);
    center(TextFormat("%s  /  %02d", m->rotorNames[i], m->ringSettings[i]),
           x + 58, 129, 16, MUTED);
    for (int j = 0; j < 9; j++)
      DrawRectangle(x + 87, 150 + j * 7, 14, 3, j == 4 ? AMBER : EDGE);
    box(x + 14, 146, 62, 66, PAPER);
    center(TextFormat("%c", rotorGetPositionLetter(r)), x + 45, 178, 54, INK);
    if (over && IsMouseButtonPressed(0))
      rotorStep(r);
    if (over && IsMouseButtonPressed(1))
      rotorSetPosition(r, r->currentPosition - 1);
  }
}

static char keyboard(EnigmaMachine *m, char last, char out, char *plug) {
  const char *rows[] = {"QWERTZUIO", "ASDFGHJK", "PYXCVBNML"};
  char clicked = 0;
  box(32, 258, 620, 416, PANEL);
  label("LAMPBOARD", 54, 274, 17, MUTED);
  label("KEYBOARD", 54, 477, 17, MUTED);
  DrawLine(54, 465, 630, 465, EDGE);
  for (int row = 0; row < 3; row++)
    for (int i = 0; rows[row][i]; i++) {
      char c = rows[row][i], s[] = {c, 0};
      int x = 86 + i * 64 + (row == 1 ? 32 : 0), y = 323 + row * 54;
      bool lit = c == out;
      if (lit)
        DrawCircleGradient(x, y, 39, AMBER, Fade(AMBER, 0));
      DrawCircle(x, y, 22, lit ? PAPER : EDGE);
      DrawCircle(x, y, 20, lit ? AMBER : INK);
      center(s, x, y, 23, lit ? INK : MUTED);
      y += 201;
      bool over = hot(x - 26, y - 22, 52, 44);
      bool selected = c == last || c == *plug;
      box(x - 26, y - 20, 52, 46, INK);
      box(x - 26, y - 22, 52, 44, selected ? MINT : over ? PAPER : EDGE);
      center(s, x, y, 24, selected || over ? INK : PAPER);
      if (m->plugboard.map[c - 'A'] != c - 'A')
        DrawCircle(x + 18, y - 14, 3, AMBER);
      if (over && IsMouseButtonPressed(0))
        clicked = c;
      if (over && IsMouseButtonPressed(1)) {
        if (!*plug)
          *plug = c;
        else {
          if (c != *plug && !addPlugPairToMachine(m, *plug, c))
            notify("Pair unavailable");
          *plug = 0;
        }
      }
    }
  return clicked;
}

static void plugs(EnigmaMachine *m, char plug) {
  box(676, 566, 412, 108, PANEL);
  label("PLUGBOARD", 696, 578, 17, MUTED);
  label(plug ? TextFormat("%c + select another key", plug)
             : "Right-click two keys",
        836, 578, 16, MINT);
  int n = 0;
  for (int i = 0; i < 26; i++) {
    int j = m->plugboard.map[i];
    if (j <= i)
      continue;
    int x = 696 + n % 5 * 76, y = 603 + n / 5 * 33;
    if (button(TextFormat("%c %c", 'A' + i, 'A' + j), x, y, 66, AMBER))
      removePlugPairFromMachine(m, 'A' + i);
    n++;
  }
  if (!n)
    label("No pairs connected", 696, 618, 18, PAPER);
}

static void dialog(History *h, EnigmaMachine *m) {
  static char crib[31];
  static bool failed;
  interactive = true;
  DrawRectangle(0, 0, W, H, Fade(INK, 0.88f));
  box(300, 248, 520, 244, PANEL);
  bool clear = mode == CLEAR_LOGS;
  label(clear ? "Clear both logs?" : "Rotor search", 328, 274, 26,
        clear ? ALERT : AMBER);
  label(clear ? "This deletes all input and output letters."
              : "Enter 3 to 30 expected plaintext letters.",
        328, 319, 17, PAPER);
  if (!clear) {
    int n = strlen(crib);
    for (int c; (c = GetCharPressed());) {
      if (c >= 'a' && c <= 'z')
        c -= 32;
      if (c >= 'A' && c <= 'Z' && n < 30) {
        crib[n++] = c;
        crib[n] = 0;
        failed = false;
      }
    }
    if (IsKeyPressed(KEY_BACKSPACE) && n)
      crib[--n] = 0;
    box(328, 350, 464, 42, INK);
    label(crib, 338, 360, 21, MINT);
    if (failed)
      label("No match found.", 328, 398, 16, ALERT);
  }
  if (button("Cancel", 328, 433, 122, PAPER) || IsKeyPressed(KEY_ESCAPE)) {
    mode = NORMAL;
    failed = false;
  } else if (clear && button("Clear both", 646, 433, 146, ALERT)) {
    history_clear(h);
    mode = NORMAL;
  } else if (!clear &&
             (button("Search", 646, 433, 146, AMBER) ||
              IsKeyPressed(KEY_ENTER)) &&
             strlen(crib) >= 3 && h->output.length) {
    CrackerStatus status = {.ciphertext = h->output.text, .crib = crib};
    crack_code(&status);
    failed = !status.success;
    if (!failed) {
      *m = createEnigmaMachine();
      setRotorOrder(m, (const char *[]){status.found_rotor_names[0],
                                        status.found_rotor_names[1],
                                        status.found_rotor_names[2]});
      setStartPositions(m, status.found_start_pos);
      mode = NORMAL;
      notify("Match applied");
    }
  }
}
void gui_run(EnigmaMachine *m) {
  History h;
  history_open(&h);
  char last = 0, out = 0, plug = 0;
  mode = NORMAL;
  while (!WindowShouldClose()) {
    int w = GetScreenWidth(), height = GetScreenHeight();
    float scale = (float)w / W;
    if (scale * H > height)
      scale = (float)height / H;
    Camera2D camera = {
        .zoom = scale,
        .offset = {(w - W * scale) / 2, (height - H * scale) / 2}};
    mouse = GetScreenToWorld2D(GetMousePosition(), camera);
    hovering = false;
    interactive = mode == NORMAL;
    if (interactive && IsKeyPressed(KEY_ESCAPE))
      break;
    if (interactive) {
      int delta = (int)GetMouseWheelMove() * 20;
      if (IsKeyPressed(KEY_PAGE_UP))
        delta = PAGE;
      if (IsKeyPressed(KEY_PAGE_DOWN))
        delta = -PAGE;
      history_scroll(&h, delta, PAGE);
      for (int c; (c = GetCharPressed());) {
        char result = history_type(&h, m, c);
        if (result) {
          out = result;
          last = c >= 'a' ? c - 32 : c;
        }
      }
    }
    BeginDrawing();
    ClearBackground(INK);
    BeginMode2D(camera);
    for (int i = 0; i < 3; i++)
      DrawRectangle(32 + i * 11, 25 + i * 4, 7, 34 - i * 4, MINT);
    label("ENIGMA", 83, 17, 42, PAPER);
    label("M3", 257, 17, 42, MINT);
    label("ROTOR CIPHER   /   UKW-B", 367, 34, 17, MUTED);
    if (button("Reset rotors", 766, 26, 156, PAPER) ||
        (interactive && IsKeyPressed(KEY_BACKSPACE))) {
      resetMachine(m);
      last = out = plug = 0;
    }
    if (button("Rotor search", 934, 26, 154, AMBER)) {
      if (h.output.length)
        mode = SEARCH;
      else
        notify("Enter a message first");
    }
    DrawLine(32, 75, 1088, 75, EDGE);
    rotors(m);
    char key = keyboard(m, last, out, &plug);
    if (key && !h.error) {
      last = key;
      out = history_type(&h, m, key);
    }
    plugs(m, plug);
    tape(&h.input, h.offset, 92, "INPUT", MINT, "input.log");
    tape(&h.output, h.offset, 308, "OUTPUT", AMBER, "output.log");
    if (button("Older", 676, 522, 86, PAPER))
      history_scroll(&h, PAGE, PAGE);
    if (button("Newer", 770, 522, 86, PAPER))
      history_scroll(&h, -PAGE, PAGE);
    if (button("Latest", 864, 522, 92, MINT))
      h.offset = 0;
    if (button("Clear...", 964, 522, 124, ALERT))
      mode = CLEAR_LOGS;
    if (h.error)
      label("Log error. Check file access and restart.", 32, 698, 18, ALERT);
    else if (GetTime() < until)
      label(notice, 32, 698, 18, MINT);
    else
      label("A-Z  Type     Backspace  Reset     Esc  Exit", 32, 698, 17, MUTED);
    DrawCircle(684, 708, 5, h.offset ? AMBER : MINT);
    label(h.offset ? TextFormat("%zu letters back", h.offset) : "Live history",
          700, 698, 17, PAPER);
    if (last)
      label(TextFormat("%c  ->  %c", last, out), 978, 694, 22, AMBER);
    if (mode != NORMAL) {
      bool clearing = mode == CLEAR_LOGS;
      dialog(&h, m);
      if (clearing && !h.input.length)
        last = out = 0;
    }
    SetMouseCursor(hovering ? MOUSE_CURSOR_POINTING_HAND
                            : MOUSE_CURSOR_DEFAULT);
    EndMode2D();
    EndDrawing();
  }
  history_close(&h);
}
