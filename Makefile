# Makefile - Prototipo RPG (C++ / Raylib)  -  Linux
CXX      ?= g++
TARGET   := rpg
SRC      := $(wildcard src/*.cpp)
OBJ      := $(SRC:src/%.cpp=build/%.o)

CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -MMD -MP
# Usa o pkg-config quando a Raylib foi instalada com .pc; senão, flags padrão do Linux.
RL_CFLAGS := $(shell pkg-config --cflags raylib 2>/dev/null)
RL_LIBS   := $(shell pkg-config --libs raylib 2>/dev/null || echo -lraylib)
ifeq ($(RL_LIBS),)
  RL_LIBS := -lraylib
endif
LDLIBS   := $(RL_LIBS) -lGL -lm -lpthread -ldl -lrt -lX11

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $^ -o $@ $(LDLIBS)

build/%.o: src/%.cpp | build
	$(CXX) $(CXXFLAGS) $(RL_CFLAGS) -c $< -o $@

build:
	mkdir -p build

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf build $(TARGET)

-include $(OBJ:.o=.d)
.PHONY: all run clean
