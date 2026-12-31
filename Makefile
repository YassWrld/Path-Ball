ifeq ($(OS),Windows_NT)
ifeq ($(MSYSTEM),)
# Native Windows (cmd / PowerShell)
all: clean build run

current_date := $(shell powershell Get-Date -Format "-dd-MM-HH-mm-ss")

sdlPath ?= C:\dev\SDL2
src := src/*.c
linkers = -lmingw32 -lSDL2main -lSDL2 -lSDL2_ttf -lSDL2_image -lSDL2_mixer
includes = -I include -I $(sdlPath)\include -I $(sdlPath)\include\SDL2
libs = -L $(sdlPath)\lib
flags := -Wall -std=c17 -Werror -pedantic -mwindows
resources := assets\windows\resources.res

build:
	gcc $(src) $(resources) $(includes) $(libs) $(linkers) $(flags) -o "bin/game.exe"

test-unit:
	gcc tests/test_logic.c $(filter-out src/main.c, $(wildcard src/*.c)) $(includes) $(libs) $(linkers) -Wall -std=c17 -Werror -pedantic -o "bin/test_logic.exe"
	@set PATH=bin;%PATH% && .\bin\test_logic.exe

run:
	@echo Run started...
	.\bin\game.exe

testBuild:
	gcc $(src) $(resources) $(includes) $(libs) $(linkers) $(flags) -o "bin/game${current_date}.exe"

testRun:
	@echo Run started...
	./bin/game${current_date}.exe

test: testBuild testRun
exes := $(wildcard bin/*.exe)

runAll:
	@echo Run started...
	cmd /c "for %x in ($(exes)) do start %x"

clean:
	@echo Clean started...
	del bin\*.exe

commands:
	@echo "make build - compiles the game"
	@echo "make run - runs the game"
	@echo "make clean - removes the executable"

files := $(wildcard src/*.c)

webs:
	emcc $(files) -o web/static/game.html -I include -s USE_SDL=2 -s USE_SDL_IMAGE=2 -s SDL2_IMAGE_FORMATS='["png"]' -s USE_SDL_TTF=2 -s USE_SDL_MIXER=2 -sINITIAL_MEMORY=83886080 --preload-file assets

else
# MSYS2 MinGW-w64 (used locally with MSYS2 and in Windows CI/CD)
CC ?= gcc
SRC_FILES := $(wildcard src/*.c)
RESOURCES := assets/windows/resources.res
TARGET := bin/game.exe

CFLAGS := -Iinclude -std=c17 -Wall -O2 -mwindows $(shell sdl2-config --cflags)
LDFLAGS := $(shell sdl2-config --libs) -lSDL2_image -lSDL2_ttf -lSDL2_mixer -lm

.PHONY: all build run clean test-unit

all: build

build: $(TARGET)

$(TARGET): $(SRC_FILES) $(RESOURCES)
	@mkdir -p bin
	$(CC) $(SRC_FILES) $(RESOURCES) -o $@ $(CFLAGS) $(LDFLAGS)

test-unit:
	@mkdir -p bin
	$(CC) tests/test_logic.c $(filter-out src/main.c, $(wildcard src/*.c)) -o bin/test_logic.exe $(filter-out -mwindows,$(CFLAGS)) $(LDFLAGS)
	./bin/test_logic.exe

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
endif

else
# Linux and macOS
CC ?= gcc
SRC_DIR := src
INCLUDE_DIR := include
BIN_DIR := bin

SRC_FILES := $(wildcard $(SRC_DIR)/*.c)
OBJ_FILES := $(patsubst $(SRC_DIR)/%.c, $(BIN_DIR)/%.o, $(SRC_FILES))

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
BREW_PREFIX := $(shell command -v brew >/dev/null 2>&1 && brew --prefix)
ifneq ($(BREW_PREFIX),)
EXTRA_CFLAGS := -I$(BREW_PREFIX)/include
EXTRA_LDFLAGS := -L$(BREW_PREFIX)/lib
endif
endif

SDL_CFLAGS := $(shell sdl2-config --cflags)
SDL_LDFLAGS := $(shell sdl2-config --libs)

CFLAGS := -I$(INCLUDE_DIR) -std=c17 -Wall -O2 $(EXTRA_CFLAGS) $(SDL_CFLAGS)
LDFLAGS := $(EXTRA_LDFLAGS) $(SDL_LDFLAGS) -lSDL2_mixer -lSDL2_ttf -lSDL2_image -lm

TARGET := $(BIN_DIR)/game

.PHONY: all build run clean test-unit

all: build

build: $(TARGET)

$(TARGET): $(OBJ_FILES)
	@mkdir -p $(BIN_DIR)
	$(CC) $^ -o $@ $(LDFLAGS)

test-unit:
	@mkdir -p $(BIN_DIR)
	$(CC) tests/test_logic.c $(filter-out src/main.c, $(wildcard src/*.c)) -o $(BIN_DIR)/test_logic $(CFLAGS) $(LDFLAGS)
	./$(BIN_DIR)/test_logic

$(BIN_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BIN_DIR)/*.o $(TARGET)
endif
