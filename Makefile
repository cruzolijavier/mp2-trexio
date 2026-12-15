# make              -> builds bin/mp2
# make test         -> both parts of the tests:
# make test-results -> part 1, does it solve the exercise (energies, symmetry)
# make test-checks  -> part 2, does it refuse bad data (Fock, denominators, broken files)
# make memcheck     -> valgrind on water and on the part 1 unit tests
# TREXIO not in /usr/local:  make TREXIO_PREFIX=/path/to/trexio  (make clean first)

TREXIO_PREFIX ?= /usr/local
CFLAGS ?= -O2 -g
# kept out of CFLAGS so that "make CFLAGS=..." does not remove them
WARN := -std=c99 -Wall -Wextra -pedantic
INC  := -Isrc -I$(TREXIO_PREFIX)/include
# -ltrexio after the objects; rpath so that LD_LIBRARY_PATH is not needed
LIBS := -L$(TREXIO_PREFIX)/lib -Wl,-rpath,$(TREXIO_PREFIX)/lib -ltrexio -lm

OBJ   := build/utils.o build/system.o build/eri.o build/energy.o

.PHONY: all test test-results test-checks memcheck clean

all: bin/mp2

build/%.o: src/%.c src/*.h
	@mkdir -p build
	$(CC) $(WARN) $(INC) $(CFLAGS) -c $< -o $@

bin/mp2: build/main.o $(OBJ)
	@mkdir -p bin
	$(CC) $(LDFLAGS) $^ $(LIBS) -o $@

bin/test_results: tests/results/test_results.c $(OBJ) src/*.h
	@mkdir -p bin
	$(CC) $(WARN) $(INC) $(CFLAGS) $(LDFLAGS) $< $(OBJ) $(LIBS) -o $@

bin/test_checks: tests/checks/test_checks.c $(OBJ) src/*.h
	@mkdir -p bin
	$(CC) $(WARN) $(INC) $(CFLAGS) $(LDFLAGS) $< $(OBJ) $(LIBS) -o $@

test: test-results test-checks

test-results: bin/mp2 bin/test_results
	./bin/test_results
	bash tests/results/run_energies.sh ./bin/mp2

test-checks: bin/mp2 bin/test_checks
	./bin/test_checks
	bash tests/checks/run_errors.sh ./bin/mp2

VALGRIND := valgrind --leak-check=full --errors-for-leak-kinds=definite --error-exitcode=1

memcheck: bin/mp2 bin/test_results
	$(VALGRIND) ./bin/mp2 data/h2o.h5
	$(VALGRIND) ./bin/test_results

clean:
	rm -rf build bin
