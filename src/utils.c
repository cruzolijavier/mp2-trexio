#include "utils.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

// reserves memory filled with zeros. Stops the program if there is no memory
void *xcalloc(size_t n, size_t size, const char *what)
{
  void *ptr = calloc(n, size);
  if (ptr == NULL && n > 0 && size > 0) {
    fprintf(stderr, "Error: memory allocation failed for %s\n", what);
    exit(EXIT_FAILURE);
  }
  return ptr;
}

// multiplies two sizes; stops the program if the result would overflow
// (a too large size would wrap around and calloc would then "succeed")
size_t checked_mul(size_t a, size_t b, const char *what)
{
  if (a != 0 && b > SIZE_MAX / a) {
    fprintf(stderr, "Error: the size of %s is too large\n", what);
    exit(EXIT_FAILURE);
  }
  return a * b;
}

// stops the program with a message if a TREXIO call failed
void trexio_check(trexio_exit_code rc, const char *what)
{
  if (rc != TREXIO_SUCCESS) {
    fprintf(stderr, "TREXIO error while %s: %s\n", what,
            trexio_string_of_error(rc));
    exit(EXIT_FAILURE);
  }
}
