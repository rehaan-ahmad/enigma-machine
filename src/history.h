#pragma once
#include "enigma.h"

typedef struct {
  char *text;
  size_t length, capacity;
  FILE *file;
} Tape;

typedef struct {
  Tape input, output;
  size_t offset;
  bool error;
} History;

void history_open(History *h);
void history_close(History *h);
void history_clear(History *h);
char history_type(History *h, EnigmaMachine *machine, int key);
void history_scroll(History *h, int delta, size_t page);
size_t tape_end(const Tape *t, size_t offset);
