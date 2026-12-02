# make           -> builds bin/mp2
# make test      -> unit tests + the 6 molecules
# make memcheck  -> valgrind on water
# if TREXIO is not in /usr/local: export TREXIO_PREFIX=/path/to/trexio
# (run make clean after changing it)

TREXIO_PREFIX ?= /usr/local

CFLAGS  ?= -O2 -g
# always on, even if CFLAGS is given in the command line
WARNINGS := -std=c99 -Wall -Wextra -pedantic
CPPFLAGS += -I$(TREXIO_PREFIX)/include -Isrc
LDFLAGS  += -L$(TREXIO_PREFIX)/lib -Wl,-rpath,$(TREXIO_PREFIX)/lib
LDLIBS   += -ltrexio

BUILD_DIR := build
BIN_DIR   := bin

LIB_SRC := src/utils.c src/system.c src/eri.c src/energy.c
LIB_OBJ := $(LIB_SRC:src/%.c=$(BUILD_DIR)/%.o)
MAIN_OBJ := $(BUILD_DIR)/main.o

PROGRAM     := $(BIN_DIR)/mp2
UNIT_TESTS  := $(BIN_DIR)/test_eri_symmetry $(BIN_DIR)/test_energy

.PHONY: all test unit-test regression-test memcheck clean

all: $(PROGRAM)

$(PROGRAM): $(LIB_OBJ) $(MAIN_OBJ) | $(BIN_DIR)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(BUILD_DIR)/%.o: src/%.c $(wildcard src/*.h) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(WARNINGS) $(CFLAGS) -c $< -o $@

$(BIN_DIR)/test_eri_symmetry: tests/test_eri_symmetry.c $(BUILD_DIR)/eri.o $(BUILD_DIR)/utils.o | $(BIN_DIR)
	$(CC) $(CPPFLAGS) $(WARNINGS) $(CFLAGS) $(LDFLAGS) $^ $(LDLIBS) -lm -o $@

$(BIN_DIR)/test_energy: tests/test_energy.c $(LIB_OBJ) | $(BIN_DIR)
	$(CC) $(CPPFLAGS) $(WARNINGS) $(CFLAGS) $(LDFLAGS) $^ $(LDLIBS) -lm -o $@

$(BUILD_DIR) $(BIN_DIR):
	mkdir -p $@

test: unit-test regression-test

unit-test: $(UNIT_TESTS)
	./$(BIN_DIR)/test_eri_symmetry
	./$(BIN_DIR)/test_energy

regression-test: $(PROGRAM)
	bash ./tests/run_tests.sh ./$(PROGRAM)

memcheck: $(PROGRAM)
	valgrind --leak-check=full --error-exitcode=1 ./$(PROGRAM) data/h2o.h5

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR) test-results
