# make           -> builds bin/mp2
# make test      -> unit tests + the 6 molecules
# make memcheck  -> valgrind on water and on the unit tests
# if TREXIO is not in /usr/local: export TREXIO_PREFIX=/path/to/trexio
# (run make clean after changing it)

TREXIO_PREFIX ?= /usr/local

CFLAGS  ?= -O2 -g
# always on, even if CFLAGS is given in the command line
WARNINGS := -std=c99 -Wall -Wextra -pedantic -Wshadow -Wconversion
# flags we always need are kept apart, so that CPPFLAGS/LDFLAGS/LDLIBS given
# in the command line (e.g. make CPPFLAGS=-DNDEBUG) do not remove them
TREXIO_INC    := -Isrc -I$(TREXIO_PREFIX)/include
TREXIO_LIB    := -L$(TREXIO_PREFIX)/lib -Wl,-rpath,$(TREXIO_PREFIX)/lib
TREXIO_LDLIBS := -ltrexio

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
	$(CC) $(LDFLAGS) $(TREXIO_LIB) $^ $(TREXIO_LDLIBS) $(LDLIBS) -o $@

# -MMD -MP: the compiler writes build/*.d with the headers each .c uses
$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(TREXIO_INC) $(CPPFLAGS) $(WARNINGS) $(CFLAGS) -MMD -MP -c $< -o $@

-include $(wildcard $(BUILD_DIR)/*.d)

$(BIN_DIR)/test_eri_symmetry: tests/test_eri_symmetry.c $(wildcard src/*.h) \
                              $(BUILD_DIR)/eri.o $(BUILD_DIR)/utils.o | $(BIN_DIR)
	$(CC) $(TREXIO_INC) $(CPPFLAGS) $(WARNINGS) $(CFLAGS) $(LDFLAGS) $(TREXIO_LIB) \
	      $(filter %.c %.o,$^) $(TREXIO_LDLIBS) $(LDLIBS) -lm -o $@

$(BIN_DIR)/test_energy: tests/test_energy.c $(wildcard src/*.h) $(LIB_OBJ) | $(BIN_DIR)
	$(CC) $(TREXIO_INC) $(CPPFLAGS) $(WARNINGS) $(CFLAGS) $(LDFLAGS) $(TREXIO_LIB) \
	      $(filter %.c %.o,$^) $(TREXIO_LDLIBS) $(LDLIBS) -lm -o $@

$(BUILD_DIR) $(BIN_DIR):
	mkdir -p $@

test: unit-test regression-test

unit-test: $(UNIT_TESTS)
	./$(BIN_DIR)/test_eri_symmetry
	./$(BIN_DIR)/test_energy

regression-test: $(PROGRAM)
	bash ./tests/run_tests.sh ./$(PROGRAM)

memcheck: $(PROGRAM) $(BIN_DIR)/test_energy
	valgrind --leak-check=full --errors-for-leak-kinds=definite --error-exitcode=1 ./$(PROGRAM) data/h2o.h5
	valgrind --leak-check=full --errors-for-leak-kinds=definite --error-exitcode=1 ./$(BIN_DIR)/test_energy

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR) test-results outputs
