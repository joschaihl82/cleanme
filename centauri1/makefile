### Makefile for SDL2 + OpenGL OBJ viewer

# Makefile for building the SDL2/OpenGL OBJ viewer (main.c)
# Usage:
#  - Linux/macOS: make
#  - Windows (MinGW on MSYS2): make PLATFORM=mingw
#  - Clean: make clean
#  - Run: make run

# Detect platform; override with `make PLATFORM=mingw` for Windows MinGW
PLATFORM ?= unix

# Compiler and flags
CC	  ?= cc
CFLAGS  ?= -g -O2 -Wall -Wextra -std=c99
LDFLAGS ?= -g

# SDL2/OpenGL linkage per platform
ifeq ($(PLATFORM),unix)
	# Linux/macOS: use sdl2-config if available
	SDL2_CFLAGS := $(shell sdl2-config --cflags 2>/dev/null)
	SDL2_LIBS   := $(shell sdl2-config --libs 2>/dev/null)
	# Fallback if sdl2-config not present (adjust paths if needed)
	ifeq ($(SDL2_LIBS),)
		SDL2_CFLAGS := 
		SDL2_LIBS   := -lSDL2
	endif

	# OpenGL libs
	ifeq ($(shell uname),Darwin)
		# macOS: use framework OpenGL
		OPENGL_LIBS := -framework OpenGL
	else
		# Linux
		OPENGL_LIBS := -lGL -lGLU
	endif

	LIBS := $(SDL2_LIBS) $(OPENGL_LIBS) -lm
	CFLAGS += $(SDL2_CFLAGS)
	EXE := viewer
endif

ifeq ($(PLATFORM),mingw)
	# MinGW (Windows): assumes SDL2 is installed via MSYS2 (pacman -S mingw-w64-x86_64-SDL2)
	CC	  := gcc
	OPENGL_LIBS := -lopengl32
	SDL2_LIBS   := -lSDL2
	LIBS := $(SDL2_LIBS) $(OPENGL_LIBS) -lm
	EXE := viewer.exe
endif

SRC := centauri.c
OBJ := $(SRC:.c=.o)

.PHONY: all run clean debug release

all: $(EXE)

$(EXE): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS) $(LIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: $(EXE)
	./$(EXE)

debug:
	$(MAKE) CFLAGS="$(CFLAGS) -g -O0" all

release:
	$(MAKE) CFLAGS="$(CFLAGS) -O3" all

clean:
	$(RM) $(OBJ) $(EXE)
	
