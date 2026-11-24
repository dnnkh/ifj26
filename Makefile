CC      := gcc
CFLAGS  := -Wall -Wextra -Wpedantic -std=c11 -Iinclude -Isrc/generator -g
TARGET  := compiler

SRCS    := $(wildcard src/*.c) $(wildcard src/parser/*.c) $(wildcard src/generator/*.c)
OBJS    := $(patsubst src/%.c,build/%.o,$(SRCS))
HEADERS := $(wildcard include/*.h) $(wildcard src/parser/*.h) $(wildcard src/generator/*.h)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $^ -o $@

build/%.o: src/%.c $(HEADERS) | build
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

build:
	mkdir -p build

clean:
	rm -rf build $(TARGET)
