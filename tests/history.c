#include "history.h"
#include <assert.h>
#include <string.h>

int main(void) {
  History h;
  EnigmaMachine m = createEnigmaMachine();
  FILE *file = fopen("input.log", "w");
  assert(file);
  fputs("invalid\n[2026-01-01 00:00:00] Q\n", file);
  fclose(file);
  history_open(&h);
  assert(!h.error && !strcmp(h.input.text, "Q") && !h.output.length);
  assert(!history_type(&h, &m, '!'));
  for (int i = 0; i < 5; i++)
    assert(history_type(&h, &m, 'a') == "BDZGO"[i]);
  resetMachine(&m);
  assert(!strcmp(h.input.text, "QAAAAA"));
  history_close(&h);
  history_open(&h);
  assert(!strcmp(h.output.text, "BDZGO"));
  for (int i = 0; i < 1500; i++)
    assert(history_type(&h, &m, 'B'));
  history_scroll(&h, 2000, 100);
  assert(h.offset == 1406);
  history_scroll(&h, -2000, 100);
  assert(!h.offset);
  history_close(&h);
  history_open(&h);
  assert(h.input.length == 1506 && h.output.length == 1505);
  history_clear(&h);
  assert(!h.error && !h.input.length && !h.output.length);
  history_close(&h);
  history_open(&h);
  assert(!h.input.length && !h.output.length);
  assert(history_type(&h, &m, 'Z'));
  history_close(&h);
  puts("History tests passed.");
}
