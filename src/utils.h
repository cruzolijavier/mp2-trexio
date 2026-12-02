#ifndef MP2_UTILS_H
#define MP2_UTILS_H

#include <stddef.h>
#include <trexio.h>

// calloc that stops the program if it fails
void *xcalloc(size_t n, size_t size, const char *what);

// a * b, stops the program if the product does not fit in a size_t
size_t checked_mul(size_t a, size_t b, const char *what);

// stop the program if a TREXIO call failed
// (errors stop the program with exit(EXIT_FAILURE): this is a short command-line
// tool, so the operating system releases the memory and the file; see README)
void trexio_check(trexio_exit_code rc, const char *what);

#endif
