/**
 * @file utils.h
 * @brief Small helpers: checked memory allocation and TREXIO error handling.
 */
#ifndef MP2_UTILS_H
#define MP2_UTILS_H

#include <stddef.h>
#include <trexio.h>

/**
 * Allocate @p n elements of @p size bytes, initialised to zero.
 * Aborts the program with a message if the allocation fails.
 */
void *xcalloc(size_t n, size_t size, const char *what);

/**
 * Abort with an informative message if @p rc is not TREXIO_SUCCESS.
 * @param rc    Return code of a TREXIO function.
 * @param what  Short description of the operation that was attempted.
 */
void trexio_check(trexio_exit_code rc, const char *what);

#endif /* MP2_UTILS_H */
