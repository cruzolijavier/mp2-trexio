# make          -> builds bin/mp2
# make test     -> runs bin/mp2 on the molecules and on broken files
# make memcheck -> valgrind on water
# TREXIO not in /usr/local:  make TREXIO_PREFIX=/path/to/trexio  (make clean first)

TREXIO_PREFIX ?= /usr/local
CFLAGS ?= -O2 -g
# kept out of CFLAGS so that "make CFLAGS=..." does not remove them
WARN := -std=c99 -Wall -Wextra -pedantic
INC  := -Isrc -I$(TREXIO_PREFIX)/include
# -ltrexio after the objects; rpath so that LD_LIBRARY_PATH is not needed
LIBS := -L$(TREXIO_PREFIX)/lib -Wl,-rpath,$(TREXIO_PREFIX)/lib -ltrexio -lm

OBJ   := build/utils.o build/system.o build/eri.o build/energy.o

.PHONY: all test memcheck clean

all: bin/mp2

build/%.o: src/%.c src/*.h
	@mkdir -p build
	$(CC) $(WARN) $(INC) $(CFLAGS) -c $< -o $@

bin/mp2: build/main.o $(OBJ)
	@mkdir -p bin
	$(CC) $(LDFLAGS) $^ $(LIBS) -o $@

test: bin/mp2
	bash tests/run_tests.sh

VALGRIND := valgrind --leak-check=full --errors-for-leak-kinds=definite --error-exitcode=1

memcheck: bin/mp2
	$(VALGRIND) ./bin/mp2 data/h2o.h5

clean:
	rm -rf build bin
