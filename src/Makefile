CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c11
BIN_DIR = ../bin
SOURCES = $(wildcard *.c)
PROGRAMS = $(SOURCES:%.c=$(BIN_DIR)/%)

.PHONY: all clean

all: $(PROGRAMS)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(BIN_DIR)/%: %.c | $(BIN_DIR)
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -rf $(BIN_DIR)
