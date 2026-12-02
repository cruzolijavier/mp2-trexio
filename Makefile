# Makefile for the MP2 / TREXIO homework
#
#   make                 build bin/mp2
#   make test            build and run the whole test suite
#   make memcheck        run the program under valgrind on the water molecule
#   make clean           remove build products
#
# If TREXIO is not installed in /usr/local, override the prefix:
#   make TREXIO_PREFIX=$HOME/.local

TREXIO_PREFIX ?= /usr/local

CC      ?= gcc
CFLAGS  ?= -O2 -g
CFLAGS  += -std=c99 -Wall -Wextra -pedantic
CPPFLAGS += -I$(TREXIO_PREFIX)/include -Isrc
LDFLAGS  += -L$(TREXIO_PREFIX)/lib -Wl,-rpath,$(TREXIO_PREFIX)/lib
LDLIBS   += -ltrexio -lm

BUILD_DIR := build
BIN_DIR   := bin

LIB_SRC := src/utils.c src/system.c src/eri.c src/energy.c
LIB_OBJ := $(LIB_SRC:src/%.c=$(BUILD_DIR)/%.o)
MAIN_OBJ := $(BUILD_DIR)/main.o

PROGRAM     := $(BIN_DIR)/mp2
UNIT_TESTS  := $(BIN_DIR)/test_eri_symmetry

.PHONY: all test unit-test regression-test memcheck clean

all: $(PROGRAM)

$(PROGRAM): $(LIB_OBJ) $(MAIN_OBJ) | $(BIN_DIR)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(BUILD_DIR)/%.o: src/%.c $(wildcard src/*.h) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BIN_DIR)/test_eri_symmetry: tests/test_eri_symmetry.c $(LIB_OBJ) | $(BIN_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(BUILD_DIR) $(BIN_DIR):
	mkdir -p $@

test: unit-test regression-test

unit-test: $(UNIT_TESTS)
	./$(BIN_DIR)/test_eri_symmetry

regression-test: $(PROGRAM)
	bash ./tests/run_tests.sh ./$(PROGRAM)

memcheck: $(PROGRAM)
	valgrind --leak-check=full --error-exitcode=1 ./$(PROGRAM) data/h2o.h5

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR) test-results
