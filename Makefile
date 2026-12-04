# make           -> builds bin/mp2
# make test      -> unit tests + regression tests on the 6 molecules
# make memcheck  -> valgrind on water and on test_energy
# TREXIO not in /usr/local:  make TREXIO_PREFIX=/path/to/trexio  (make clean first)

TREXIO_PREFIX ?= /usr/local
CFLAGS ?= -O2 -g
# kept out of CFLAGS so that "make CFLAGS=..." does not remove them
WARN := -std=c99 -Wall -Wextra -pedantic
INC  := -Isrc -I$(TREXIO_PREFIX)/include
# -ltrexio after the objects; rpath so that LD_LIBRARY_PATH is not needed
LIBS := -L$(TREXIO_PREFIX)/lib -Wl,-rpath,$(TREXIO_PREFIX)/lib -ltrexio -lm

OBJ   := build/utils.o build/system.o build/eri.o build/energy.o
TESTS := bin/test_eri_symmetry bin/test_energy

.PHONY: all test memcheck clean

all: bin/mp2

build/%.o: src/%.c src/*.h
	@mkdir -p build
	$(CC) $(WARN) $(INC) $(CFLAGS) -c $< -o $@

bin/mp2: build/main.o $(OBJ)
	@mkdir -p bin
	$(CC) $(LDFLAGS) $^ $(LIBS) -o $@

bin/test_%: tests/test_%.c $(OBJ) src/*.h
	@mkdir -p bin
	$(CC) $(WARN) $(INC) $(CFLAGS) $(LDFLAGS) $< $(OBJ) $(LIBS) -o $@

test: bin/mp2 $(TESTS)
	./bin/test_eri_symmetry
	./bin/test_energy
	bash tests/run_tests.sh ./bin/mp2

VALGRIND := valgrind --leak-check=full --errors-for-leak-kinds=definite --error-exitcode=1

memcheck: bin/mp2 bin/test_energy
	$(VALGRIND) ./bin/mp2 data/h2o.h5
	$(VALGRIND) ./bin/test_energy

clean:
	rm -rf build bin
