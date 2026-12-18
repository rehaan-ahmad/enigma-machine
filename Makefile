CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 -g
LIBS = -lncurses

# GUI Support Check
HAS_RAYLIB := $(shell pkg-config --exists raylib && echo 1 || echo 0)
ifeq ($(HAS_RAYLIB),1)
    RAYLIB_LIBS = $(shell pkg-config --libs raylib)
    RAYLIB_CFLAGS = $(shell pkg-config --cflags raylib)
    GUI_SRC = src/gui.c
    CFLAGS += -DHAS_GUI
else
    # Only include GUI if explicitly requested or if headers might be in non-standard paths
    # For now, let's make it optional to allow testing core logic
    RAYLIB_LIBS = 
    GUI_SRC = 
endif

SRC = src/history.c src/main.c src/enigma.c src/rotor.c src/reflector.c src/plugboard.c src/preset.c src/cJSON.c src/ui.c src/cracker.c $(GUI_SRC)
OBJ = $(SRC:.c=.o)

enigma: $(OBJ)
	$(CC) $(OBJ) -o enigma $(LIBS) $(RAYLIB_LIBS)

%.o: %.c
	$(CC) $(CFLAGS) $(RAYLIB_CFLAGS) -MMD -MP -c $< -o $@

clean:
	rm -f src/*.o src/*.d enigma

test: enigma
	./enigma --test
	@set -e; tmp=$$(mktemp -d); trap 'rm -rf "$$tmp"' EXIT; \
	$(CC) $(CFLAGS) -Isrc tests/history.c src/history.o src/enigma.o src/rotor.o src/reflector.o src/plugboard.o -o "$$tmp/test"; \
	cd "$$tmp" && ./test

.PHONY: clean test

-include $(OBJ:.o=.d)
