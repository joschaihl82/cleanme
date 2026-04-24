# Makefile for building centauri.c (SDL2 + OpenGL)
# Usage:
#  - make			# build release
#  - make debug	  # build with debug symbols
#  - make asan	   # build with AddressSanitizer
#  - make run		# run the built executable
#  - make clean	  # remove artifacts
#
# Platform override:
#  - Linux/macOS: make
#  - Windows (MSYS2/MinGW): make PLATFORM=mingw

PLATFORM ?= unix

# Default executable name
ifeq ($(PLATFORM),mingw)
  EXE := viewer.exe
else
  EXE := viewer
endif

SRC := centauri.c
OBJ := $(SRC:.c=.o)

# Base compiler/flags
ifeq ($(PLATFORM),mingw)
  CC	  ?= gcc
  CFLAGS  ?= -O2 -Wall -Wextra -std=c99
  OPENGL_LIBS := -lopengl32
  SDL2_LIBS   := -lSDL2
  SDL2_CFLAGS :=
  LIBS := $(SDL2_LIBS) $(OPENGL_LIBS) -lm
else
  CC	  ?= cc
  CFLAGS  ?= -O2 -Wall -Wextra -std=c99
  # Try sdl2-config for flags; fallback to -lSDL2
  SDL2_CFLAGS := $(shell sdl2-config --cflags 2>/dev/null)
  SDL2_LIBS   := $(shell sdl2-config --libs 2>/dev/null)
  ifeq ($(SDL2_LIBS),)
	SDL2_CFLAGS :=
	SDL2_LIBS   := -lSDL2
  endif
  # OpenGL per UNIX platform
  UNAME_S := $(shell uname)
  ifeq ($(UNAME_S),Darwin)
	OPENGL_LIBS := -framework OpenGL
  else
	OPENGL_LIBS := -lGL -lGLU
  endif
  LIBS := $(SDL2_LIBS) $(OPENGL_LIBS) -lm
endif

# Default target
.PHONY: all
all: $(EXE)

# Link
$(EXE): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

# Compile object
%.o: %.c
	$(CC) $(CFLAGS) $(SDL2_CFLAGS) -c $< -o $@

# Convenience targets
.PHONY: run clean debug release asan
run: $(EXE)
	./$(EXE)

clean:
	$(RM) $(OBJ) $(EXE)

debug:
	$(MAKE) CFLAGS="$(CFLAGS) -g -O0" all

release:
	$(MAKE) CFLAGS="$(CFLAGS) -O3" all

# AddressSanitizer build (Linux/macOS and MinGW with GCC/Clang)
asan:
	$(MAKE) CFLAGS="$(CFLAGS) -g -O1 -fsanitize=address -fno-omit-frame-pointer" LDFLAGS="$(LDFLAGS) -fsanitize=address" all

