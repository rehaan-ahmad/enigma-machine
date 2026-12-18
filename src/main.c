#include "enigma.h"
#include "ui.h"
#ifdef HAS_GUI
#include "gui.h"
#endif
#include "preset.h"
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void print_usage(const char *progname) {
  printf("Usage: %s [options]\n", progname);
  printf("Online simulator: https://enigma-machine-ten.vercel.app/\n");
  printf("Options:\n");
  printf("  -h, --help               Show this help message\n");
  printf("  -e, --encrypt <text>     Encrypt/decrypt the provided text\n");
  printf("  -p, --preset <name>      Load machine settings from a preset\n");
  printf("  -t, --test               Run internal logic tests\n");
  printf(
      "  -g, --gui                Launch graphical user interface (default)\n");
  printf("  --tui                    Launch terminal user interface\n");
  printf("\nUse a terminal for interactive mode. Pipe text for batch mode.\n");
}

static int run_tests(void) {
  EnigmaMachine m = createEnigmaMachine();
  char text[6];
  encryptString(&m, "AAAAA", text);
  printf("AAAAA -> %s (expected BDZGO)\n", text);
  if (strcmp(text, "BDZGO"))
    return 1;
  resetMachine(&m);
  encryptString(&m, text, text);
  if (strcmp(text, "AAAAA"))
    return 1;
  setStartPositions(&m, (int[]){0, 3, 21});
  encryptChar(&m, 'A');
  if (strcmp(getRotorPositions(&m), "AEW"))
    return 1;
  encryptChar(&m, 'A');
  if (strcmp(getRotorPositions(&m), "BFX"))
    return 1;
  puts("Cipher and double-step tests passed.");
  return 0;
}

int main(int argc, char *argv[]) {
  int opt;
  char *encrypt_text = NULL;
  char *preset_name = NULL;
  int run_t = 0;
  int force_gui = 0;
  int force_tui = 0;

  static struct option long_options[] = {
      {"help", no_argument, 0, 'h'},
      {"encrypt", required_argument, 0, 'e'},
      {"preset", required_argument, 0, 'p'},
      {"test", no_argument, 0, 't'},
      {"gui", no_argument, 0, 'g'},
      {"tui", no_argument, 0, 1000}, // No short opt for TUI
      {0, 0, 0, 0}};

  while ((opt = getopt_long(argc, argv, "he:p:tg", long_options, NULL)) != -1) {
    switch (opt) {
    case 'h':
      print_usage(argv[0]);
      return 0;
    case 'e':
      encrypt_text = optarg;
      break;
    case 'p':
      preset_name = optarg;
      break;
    case 't':
      run_t = 1;
      break;
    case 'g':
      force_gui = 1;
      break;
    case 1000:
      force_tui = 1;
      break;
    default:
      print_usage(argv[0]);
      return 1;
    }
  }

  if (run_t)
    return run_tests();
  EnigmaMachine machine = createEnigmaMachine();

  // Load preset if requested
  if (preset_name) {
    if (!preset_load(&machine, preset_name)) {
      fprintf(stderr, "Error: Could not load preset '%s'\n", preset_name);
      return 1;
    }
  }

  if (encrypt_text) {
    encryptString(&machine, encrypt_text, encrypt_text);
    puts(encrypt_text);
  } else if (!force_gui && !force_tui && !isatty(STDIN_FILENO)) {
    int c, last = '\n';
    while ((c = getchar()) != EOF) {
      putchar(c >= 'A' && c <= 'Z' ? encryptChar(&machine, c) : c);
      last = c;
    }
    if (last != '\n')
      putchar('\n');
    return ferror(stdin) || ferror(stdout);
  } else {
#ifdef HAS_GUI
    if (!force_tui) {
      gui_init();
      gui_run(&machine);
      gui_cleanup();
      return 0;
    }
#else
    if (force_gui) {
      fprintf(stderr, "GUI support is unavailable. Build with raylib.\n");
      return 1;
    }
#endif
    ui_init();
    ui_run(&machine);
    ui_cleanup();
  }
  return 0;
}
