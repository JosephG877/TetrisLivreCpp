# Makefile — Tetris SDL2  |  Linux / macOS
# Dependencias: libsdl2-dev libsdl2-mixer-dev libsdl2-ttf-dev
#   Ubuntu/Debian: sudo apt install libsdl2-dev libsdl2-mixer-dev libsdl2-ttf-dev
#   Fedora:        sudo dnf install SDL2-devel SDL2_mixer-devel SDL2_ttf-devel
#   Arch:          sudo pacman -S sdl2 sdl2_mixer sdl2_ttf

CXX      = g++
CXXFLAGS = -O2 -std=c++17 -Wall $(shell sdl2-config --cflags)
LDFLAGS  = $(shell sdl2-config --libs) -lSDL2_mixer -lSDL2_ttf
TARGET   = tetris
SRC      = tetris_sdl.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC) $(LDFLAGS)

clean:
	rm -f $(TARGET)

.PHONY: all clean
