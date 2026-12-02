#ifndef MP2_UTILS_H
#define MP2_UTILS_H

#include <stddef.h>
#include <trexio.h>

// calloc that stops the program if it fails
void *xcalloc(size_t n, size_t size, const char *what);   // calloc function that reserves zeroed memory

// stop the program if a TREXIO call failed
void trexio_check(trexio_exit_code rc, const char *what);

#endif
