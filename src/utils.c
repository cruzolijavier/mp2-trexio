#include "utils.h"

#include <stdio.h>
#include <stdlib.h>

void *xcalloc(size_t n, size_t size, const char *what)
{
  void *ptr = calloc(n, size);
  if (ptr == NULL && n > 0 && size > 0) {
    fprintf(stderr, "Error: memory allocation failed for %s\n", what);
    exit(EXIT_FAILURE);
  }
  return ptr;
}

void trexio_check(trexio_exit_code rc, const char *what)
{
  if (rc != TREXIO_SUCCESS) {
    fprintf(stderr, "TREXIO error while %s: %s\n", what,
            trexio_string_of_error(rc));
    exit(EXIT_FAILURE);
  }
}
