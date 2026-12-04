#include "utils.h"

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

// stops the program with a message if a TREXIO call failed
void trexio_check(trexio_exit_code rc, const char *what)
{
  if (rc != TREXIO_SUCCESS) {
    fprintf(stderr, "TREXIO error while %s: %s\n", what,
            trexio_string_of_error(rc));
    exit(EXIT_FAILURE);
  }
}
