# Run from repository root: make -f pc/Makefile
CC ?= gcc
PYTHON ?= python3
SDL_CFLAGS ?= $(shell pkg-config --cflags sdl2)
SDL_LIBS ?= $(shell pkg-config --libs sdl2)
CFLAGS ?= -O2 -std=gnu11 -Wall
EXE ?= pc/dist/ZombieArcade
FILES = source/main.c source/audio.c pc/platform.c pc/audio_backend.c pc/music_data.S
.PHONY: all assets smoke clean
all: assets
	$(CC) $(CFLAGS) -DZA_PC -Ipc/include -Ipc/generated $(SDL_CFLAGS) $(FILES) $(SDL_LIBS) -lm -o "$(EXE)"
assets:
	$(PYTHON) pc/pack_assets.py
	cp assets/AUDIO_SOURCES.md pc/dist/
	cp pc/PC_README.txt pc/dist/
smoke:
	SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ZA_PC_SMOKE=1 "$(EXE)"
clean:
	rm -rf pc/generated pc/dist source/audio_assets.h
