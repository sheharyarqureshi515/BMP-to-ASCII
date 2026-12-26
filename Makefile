CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
PYTHON ?= python3
TARGET = bmp_to_ascii
SOURCES = src/main.c

ifeq ($(OS),Windows_NT)
    TARGET := $(TARGET).exe
endif

.PHONY: all run test clean

all: $(TARGET)

$(TARGET): $(SOURCES)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) $(LDFLAGS) -o $@

run: $(TARGET)
	./$(TARGET)

test: $(TARGET)
	$(PYTHON) -m unittest discover -s tests -v

clean:
	$(RM) $(TARGET)
