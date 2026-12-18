#define _POSIX_C_SOURCE 200809L
#include "history.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static bool reserve(Tape *t) {
  if (t->length + 2 <= t->capacity)
    return true;
  size_t size = t->capacity ? 2 * t->capacity : 256;
  char *p = realloc(t->text, size);
  if (!p)
    return false;
  t->text = p;
  t->capacity = size;
  return true;
}
static void append(Tape *t, char c) {
  t->text[t->length++] = c;
  t->text[t->length] = 0;
}
static bool load(Tape *t, const char *path) {
  t->file = fopen(path, "a+");
  if (!t->file || !reserve(t))
    return false;
  rewind(t->file);
  t->text[0] = 0;
  char line[128];
  while (fgets(line, sizeof line, t->file)) {
    char *p = strrchr(line, ' ');
    if (p && p[1] >= 'A' && p[1] <= 'Z' && !p[2 + strspn(p + 2, "\r\n")]) {
      if (!reserve(t))
        return false;
      append(t, p[1]);
    }
  }
  return !ferror(t->file) && fseek(t->file, 0, SEEK_END) == 0;
}
void history_open(History *h) {
  *h = (History){0};
  bool a = load(&h->input, "input.log");
  bool b = load(&h->output, "output.log");
  h->error = !a || !b;
}
void history_close(History *h) {
  if (h->input.file)
    fclose(h->input.file);
  if (h->output.file)
    fclose(h->output.file);
  free(h->input.text);
  free(h->output.text);
}
void history_clear(History *h) {
  if (!h->input.file || !h->output.file)
    return;
  if (ftruncate(fileno(h->input.file), 0) ||
      ftruncate(fileno(h->output.file), 0)) {
    history_close(h);
    history_open(h);
    h->error = true;
    return;
  }
  history_close(h);
  history_open(h);
}
static bool record(Tape *t, const char *stamp, char c) {
  return fprintf(t->file, "%s %c\n", stamp, c) > 0 && fflush(t->file) == 0;
}
char history_type(History *h, EnigmaMachine *m, int key) {
  if (key >= 'a' && key <= 'z')
    key -= 'a' - 'A';
  if (key < 'A' || key > 'Z' || h->error)
    return 0;
  if (!reserve(&h->input) || !reserve(&h->output)) {
    h->error = true;
    return 0;
  }
  time_t now = time(NULL);
  char stamp[32];
  strftime(stamp, sizeof stamp, "[%Y-%m-%d %H:%M:%S]", localtime(&now));
  char out = encryptChar(m, key);
  append(&h->input, key);
  append(&h->output, out);
  h->offset = 0;
  h->error = !record(&h->input, stamp, key) || !record(&h->output, stamp, out);
  return out;
}
size_t tape_end(const Tape *t, size_t offset) {
  return t->length > offset ? t->length - offset : 0;
}
void history_scroll(History *h, int delta, size_t page) {
  size_t n =
      h->input.length > h->output.length ? h->input.length : h->output.length;
  size_t max = n > page ? n - page : 0;
  if (delta < 0 && h->offset < (size_t)-delta)
    h->offset = 0;
  else
    h->offset += delta;
  if (h->offset > max)
    h->offset = max;
}
